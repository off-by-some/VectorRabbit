// Bitmap in, SVG out.
//   1  find the shapes: pixels merge while a border costs more than the colours it keeps apart
//   2  turn the borders between them into one planar map
//   3  move the borders until a drawing of the map looks like the picture
//   4  fit curves
//   5  measure the curves against the original pixels, and simplify where those pixels agree
//   6  shade, take out the backdrop of see-through colours, and write
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>
using std::vector; using std::min; using std::max;
typedef int32_t i32; typedef float f32; typedef double f64;

#ifdef __wasm__
#define EXPORT(n) extern "C" __attribute__((export_name(n)))
extern "C" __attribute__((import_module("env"), import_name("progress"))) void progress(int stage, double frac);
#else
#define EXPORT(n) extern "C"
static void progress(int, double) {}
#endif

static const f64 EPS = 0.08, SIGMA = 8.0, MAX_MOVE = 2.0, TOL = 0.12, PRICE = 37.0, PER_REGION = 8.0;
static const f64 WT = 64.0, WS = 0.6, BETA = 90.0;
static int REACH = 2, NEAR = 4; static const int ITERS = 12;
// Compression noise: the loudest it is believed to be, how much of it a photo admits to,
// and how many times louder than the noise a colour difference has to be to count in full.
static const f64 MAX_NOISE = 0.15, PHOTO_NOISE = 0.15; static const f32 CLEAR = 6 * 6;

static int W, H, K;                 // working width, height, region count
static vector<f32> rgb, img;        // working image: sRGB 0-255 and CIELAB
static vector<i32> lab;             // region label per pixel
static std::string svg;

// ------------------------------------------------------------------- colour
static f32 LIN[4097], CBR[16386];
static void init_tables() {
  if (LIN[4096] > 0) return;
  for (int i = 0; i <= 4096; i++) { f64 c = i / 4096.0; LIN[i] = c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4); }
  for (int i = 0; i <= 16385; i++) { f64 q = i / 16384.0; CBR[i] = q > 0.008856 ? cbrt(q) : 7.787 * q + 16.0 / 116; }
}
static inline f32 lin(f32 v) { v = min(max(v, 0.f), 255.f) * (4096.f / 255.f); int i = min((int)v, 4095); return LIN[i] + (v - i) * (LIN[i + 1] - LIN[i]); }
static inline f32 cbr(f32 q) { q *= 16384.f; int i = min((int)q, 16384); return CBR[i] + (q - i) * (CBR[i + 1] - CBR[i]); }
static inline void to_lab(f32 r, f32 g, f32 b, f32 *o) {
  f32 R = lin(r), G = lin(g), B = lin(b);
  f32 x = cbr((0.412453f * R + 0.357580f * G + 0.180423f * B) / 0.950456f);
  f32 y = cbr(0.212671f * R + 0.715160f * G + 0.072169f * B);
  f32 z = cbr((0.019334f * R + 0.119193f * G + 0.950227f * B) / 1.088754f);
  o[0] = 116 * y - 16; o[1] = 500 * (x - y); o[2] = 200 * (y - z);
}

// ----------------------------------------------------------------- resizing
struct Tap { int first, n; vector<f32> w; };
static vector<Tap> taps(int src, int dst) {        // cubic when enlarging, area mean when shrinking
  vector<Tap> t(dst); f64 s = (f64)src / dst;
  for (int i = 0; i < dst; i++) {
    Tap &q = t[i];
    if (s <= 1) {
      f64 c = (i + 0.5) * s - 0.5; int b = (int)floor(c); f64 f = c - b; const f64 A = -0.75;
      f64 w[4]; w[0] = ((A * (f + 1) - 5 * A) * (f + 1) + 8 * A) * (f + 1) - 4 * A;
      w[1] = ((A + 2) * f - (A + 3)) * f * f + 1; f64 g = 1 - f; w[2] = ((A + 2) * g - (A + 3)) * g * g + 1; w[3] = 1 - w[0] - w[1] - w[2];
      q.first = b - 1; q.n = 4; for (f64 v : w) q.w.push_back(v);
    } else {
      f64 a = i * s, b = (i + 1) * s; q.first = (int)floor(a); q.n = min(src, (int)ceil(b - 1e-9)) - q.first;
      for (int j = 0; j < q.n; j++) q.w.push_back((min(b, q.first + j + 1.0) - max(a, (f64)q.first + j)) / s);
    }
  }
  return t;
}
static vector<f32> resize(const vector<f32> &in, int w, int h, int ch, int W2, int H2) {
  vector<f32> tmp((size_t)W2 * h * ch), out((size_t)W2 * H2 * ch); auto tx = taps(w, W2), ty = taps(h, H2);
  for (int y = 0; y < h; y++) for (int x = 0; x < W2; x++) { const Tap &t = tx[x];
    for (int c = 0; c < ch; c++) { f32 s = 0; for (int j = 0; j < t.n; j++) s += t.w[j] * in[((size_t)y * w + min(max(t.first + j, 0), w - 1)) * ch + c]; tmp[((size_t)y * W2 + x) * ch + c] = s; } }
  size_t row = (size_t)W2 * ch;
  for (int y = 0; y < H2; y++) { f32 *o = &out[y * row]; const Tap &t = ty[y];
    for (int j = 0; j < t.n; j++) { const f32 *p = &tmp[min(max(t.first + j, 0), h - 1) * row]; f32 k = t.w[j]; for (size_t i = 0; i < row; i++) o[i] += k * p[i]; } }
  return out;
}

// --------------------------------------------------------------- 1. segment
struct Stat { vector<f32> n, m; };                 // pixel count and mean colour per region
static bool is_photo;
static f64 hiss;                                   // the noise beside an edge, as a part of its contrast
static vector<f32> loud;                           // per pixel: how far noise alone may move its colour, squared
// Sliding maximum over 2r+1 pixels along both axes (van Herk).
static void spread(vector<f32> &v, int r) {
  vector<f32> a, b, l; auto line = [&](f32 *p, int n, size_t st) { int k = 2 * r + 1, m = n + 2 * r; l.assign(m, -1e30f); for (int i = 0; i < n; i++) l[i + r] = p[i * st]; a = l; b = l;
    for (int i = 1; i < m; i++) if (i % k) a[i] = max(a[i], a[i - 1]); for (int i = m - 2; i >= 0; i--) if ((i + 1) % k) b[i] = max(b[i], b[i + 1]); for (int i = 0; i < n; i++) p[i * st] = max(b[i], a[i + k - 1]); };
  for (int y = 0; y < H; y++) line(&v[(size_t)y * W], W, 1); for (int x = 0; x < W; x++) line(&v[x], H, W);
}
static vector<f32> contrast(f64 reach) {           // colour range around every pixel
  size_t N = (size_t)W * H; int r = max(1, (int)lround(reach)); vector<f32> o(N), hi(N), lo(N);
  for (int c = 0; c < 3; c++) { for (size_t i = 0; i < N; i++) { hi[i] = img[i * 3 + c]; lo[i] = -hi[i]; } spread(hi, r); spread(lo, r); for (size_t i = 0; i < N; i++) { f32 d = hi[i] + lo[i]; o[i] += d * d; } }
  for (f32 &v : o) v = sqrtf(v); return o;
}
// Compression leaves faint rings beside every edge: the stronger the edge, the louder the rings.
// How loud is measured on the picture itself, where it is flat but close to an edge. A clean
// picture measures zero, and nothing below changes for it. In a photo much of what sounds like
// noise is texture, so there most of it is believed.
static void listen(f64 z, bool photo) {
  size_t N = (size_t)W * H; vector<f32> far = contrast(8 * z), q; { vector<f32> near = contrast(2 * z); for (size_t i = 0; i < N; i += 7) if (far[i] > 20 && near[i] < .35f * far[i]) q.push_back(near[i] / far[i]); }
  f64 noise = 0; if (q.size() > 100) { auto m = q.begin() + q.size() / 2; std::nth_element(q.begin(), m, q.end()); noise = min((f64)*m, MAX_NOISE); } if (photo) noise *= PHOTO_NOISE; is_photo = photo; hiss = noise / 3;   // from its range to its spread
  for (f32 &v : far) v = noise * noise * v * v; loud.swap(far);
}
static inline f32 say(f32 noise2) { return 1 / (1 + noise2); }
// How much of a squared colour difference no noise could explain, 0 to 1.
static inline f32 beyond(f32 d2, f32 noise2) { f32 t = d2 / (d2 + CLEAR * noise2 + 1e-9f); t *= t; return t * t; }
// What a pixel's colour difference proves. Many pixels together can prove a faint shape, a few only a strong one.
static inline f32 proof(f32 d2, f32 noise2) { return d2 * max(say(noise2), beyond(d2, noise2)); }
struct Heard { vector<f32> w, l; };                // per region: its pixels' total say, and their average noise
static Heard heard() {
  if (K == W * H) { Heard h; h.l = loud; h.w = loud; for (f32 &v : h.w) v = say(v); return h; }
  vector<f64> w(K), l(K), n(K); for (size_t p = 0; p < lab.size(); p++) { i32 i = lab[p]; w[i] += say(loud[p]); l[i] += loud[p]; n[i]++; }
  Heard h; h.w.assign(w.begin(), w.end()); h.l.resize(K); for (i32 i = 0; i < K; i++) h.l[i] = l[i] / max(n[i], 1.); return h;
}
static Stat stats(const vector<f32> &im) {
  if (K == W * H) { Stat r; r.n.assign(K, 1); r.m = im; return r; }          // one region per pixel
  vector<f64> s((size_t)K * 3); Stat r; r.n.assign(K, 0); r.m.resize((size_t)K * 3); vector<i32> n(K);
  for (size_t p = 0; p < lab.size(); p++) { i32 l = lab[p]; n[l]++; for (int c = 0; c < 3; c++) s[(size_t)l * 3 + c] += im[p * 3 + c]; }
  for (i32 i = 0; i < K; i++) { r.n[i] = n[i]; for (int c = 0; c < 3; c++) r.m[(size_t)i * 3 + c] = s[(size_t)i * 3 + c] / max(n[i], 1); }
  return r;
}
struct Edges { vector<i32> a, b, L; };
// Bucket edges by lower id, then fold duplicates with a marker array: O(edges).
static void collapse(Edges &e, i32 k) {
  size_t m = e.a.size(); vector<i32> at(k + 1);
  for (size_t i = 0; i < m; i++) { if (e.a[i] > e.b[i]) std::swap(e.a[i], e.b[i]); at[e.a[i] + 1]++; }
  for (i32 i = 0; i < k; i++) at[i + 1] += at[i];
  vector<i32> b(m), L(m); { vector<i32> pos(at.begin(), at.end() - 1); for (size_t i = 0; i < m; i++) { i32 p = pos[e.a[i]]++; b[p] = e.b[i]; L[p] = e.L[i]; } }
  vector<i32> seen(k, -1); size_t o = 0;
  for (i32 i = 0; i < k; i++) { size_t s = o;
    for (i32 p = at[i]; p < at[i + 1]; p++) { i32 j = b[p], q = seen[j]; if (q >= (i32)s && (size_t)q < o) e.L[q] += L[p]; else { seen[j] = o; e.a[o] = i; e.b[o] = j; e.L[o] = L[p]; o++; } } }
  e.a.resize(o); e.b.resize(o); e.L.resize(o);
}
static Edges adjacency() {
  Edges e; size_t c = 0;
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t p = (size_t)y * W + x; c += (x + 1 < W && lab[p] != lab[p + 1]) + (y + 1 < H && lab[p] != lab[p + W]); }
  e.a.reserve(c); e.b.reserve(c); e.L.assign(c, 1);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t p = (size_t)y * W + x; i32 l = lab[p];
    if (x + 1 < W && l != lab[p + 1]) { e.a.push_back(min(l, lab[p + 1])); e.b.push_back(max(l, lab[p + 1])); }
    if (y + 1 < H && l != lab[p + W]) { e.a.push_back(min(l, lab[p + W])); e.b.push_back(max(l, lab[p + W])); } }
  if (K < W * H) collapse(e, K);
  return e;
}
// Fuse moves: greedy descent on sum |I-c|^2 + lam (boundary + PER_REGION * regions).
// Mean colours that listen to the quiet pixels.
static Stat clear_stats() {
  if (K == W * H) return stats(img);
  Stat r = stats(img); vector<f64> s((size_t)K * 3), n(K); for (size_t p = 0; p < lab.size(); p++) { i32 l = lab[p]; f64 w = say(loud[p]); n[l] += w; for (int c = 0; c < 3; c++) s[(size_t)l * 3 + c] += w * img[p * 3 + c]; }
  for (i32 i = 0; i < K; i++) for (int c = 0; c < 3; c++) r.m[(size_t)i * 3 + c] = s[(size_t)i * 3 + c] / max(n[i], 1e-9); return r;
}
static void merge_regions(const vector<f64> &lams, f64 p0, f64 p1, bool finish = false) {
  Edges e = adjacency(); Stat s = clear_stats(); Heard h = heard(); i32 k = K; vector<i32> total(k); for (i32 i = 0; i < k; i++) total[i] = i;
  vector<i32> best, neu; vector<f32> bg; size_t li = 0;
  for (f64 lam : lams) { progress(1, p0 + (p1 - p0) * li++ / lams.size());
    for (int it = 0; finish || it < 60; it++) {
      best.assign(k, -1); bg.assign(k, 1.f); f32 il = 1 / lam; const f32 *m = s.m.data(), *n = s.n.data();
      for (size_t q = 0; q < e.a.size(); q++) { i32 i = e.a[q], j = e.b[q]; const f32 *u = m + (size_t)i * 3, *v = m + (size_t)j * 3;
        f32 d0 = u[0] - v[0], d1 = u[1] - v[1], d2 = u[2] - v[2];
        f32 dd = d0 * d0 + d1 * d1 + d2 * d2, a = n[i], b = n[j], u1 = h.w[i], u2 = h.w[j];
        f32 g = dd * max(a * b / (a + b) * beyond(dd, (b * h.l[i] + a * h.l[j]) / (a + b)), u1 * u2 / (u1 + u2)) * il / (e.L[q] + (f32)PER_REGION);
        if (g < bg[i] || (g == bg[i] && best[i] >= 0 && (j ^ i) < (best[i] ^ i))) { bg[i] = g; best[i] = j; }
        if (g < bg[j] || (g == bg[j] && best[j] >= 0 && (i ^ j) < (best[j] ^ j))) { bg[j] = g; best[j] = i; } }
      neu.assign(k, 0); i32 nk = 0, merged = 0;    // merge mutual best pairs only
      for (i32 i = 0; i < k; i++) { i32 j = best[i]; bool ok = j >= 0 && best[j] == i;
        if (ok && j < i) { i32 r = neu[i] = neu[j]; f32 a = h.w[r], b = h.w[i], t = b / (a + b); h.w[r] = a + b; h.l[r] = (h.l[r] * s.n[r] + h.l[i] * s.n[i]) / (s.n[r] + s.n[i]); s.n[r] += s.n[i]; for (int c = 0; c < 3; c++) s.m[(size_t)r * 3 + c] += t * (s.m[(size_t)i * 3 + c] - s.m[(size_t)r * 3 + c]); merged++; }
        else { i32 r = neu[i] = nk++; s.n[r] = s.n[i]; h.w[r] = h.w[i]; h.l[r] = h.l[i]; for (int c = 0; c < 3; c++) s.m[(size_t)r * 3 + c] = s.m[(size_t)i * 3 + c]; } }
      if (!merged) break;
      k = nk; size_t o = 0;
      for (size_t q = 0; q < e.a.size(); q++) { i32 i = neu[e.a[q]], j = neu[e.b[q]]; if (i != j) { e.a[o] = i; e.b[o] = j; e.L[o++] = e.L[q]; } }
      e.a.resize(o); e.b.resize(o); e.L.resize(o); collapse(e, k);
      for (i32 &t : total) t = neu[t];
      // Crumbs around one big shape merge one at a time, so only the last pass waits for them all.
      if (!finish && merged < 0.01 * k) break;
    } }
  for (i32 &l : lab) l = total[l];
  K = k;
}
static vector<f64> geom(f64 a, f64 b, int n) { vector<f64> v(n); for (int i = 0; i < n; i++) v[i] = a * pow(b / a, n > 1 ? (f64)i / (n - 1) : 0); return v; }
// Make every label one 4-connected component, numbered in reading order.
static void relabel() {
  size_t N = lab.size(); vector<i32> par(N);
  auto find = [&](i32 a) { while (par[a] != a) a = par[a] = par[par[a]]; return a; };
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { i32 p = y * W + x; par[p] = p;
    if (x && lab[p - 1] == lab[p]) par[p] = find(p - 1);
    if (y && lab[p - W] == lab[p]) { i32 a = find(p), b = find(p - W); if (a < b) par[b] = a; else par[a] = b; } }
  K = 0; for (size_t p = 0; p < N; p++) { i32 r = find(p); lab[p] = r == (i32)p ? K++ : lab[r]; }
}
static void grow(const vector<f32> &mean) {        // unlabelled pixels join the closest-coloured neighbour
  vector<i32> open; for (size_t p = 0; p < lab.size(); p++) if (lab[p] < 0) open.push_back(p);
  vector<std::pair<i32, i32>> todo;
  while (!open.empty()) { todo.clear(); size_t o = 0;
    for (i32 p : open) { int x = p % W, y = p / W; f32 bd = 1e30f; i32 bl = -1;
      auto tryp = [&](i32 q) { i32 l = lab[q]; if (l < 0) return; f32 d = 0; for (int c = 0; c < 3; c++) { f32 t = img[(size_t)p * 3 + c] - mean[(size_t)l * 3 + c]; d += t * t; } if (d < bd) { bd = d; bl = l; } };
      if (x + 1 < W) tryp(p + 1); if (y + 1 < H) tryp(p + W); if (x) tryp(p - 1); if (y) tryp(p - W);
      if (bl >= 0) todo.push_back({p, bl}); else open[o++] = p; }
    if (todo.empty()) return; open.resize(o); for (auto &t : todo) lab[t.first] = t.second; }
}
// Least error any edge placement could leave at pixel (x, y), using larger regions only.
static f32 unexplained(int x, int y, const vector<f32> &mean, const vector<f32> &size) {
  i32 me = lab[(size_t)y * W + x], ids[21]; int n = 0;
  for (int dy = -REACH; dy <= REACH; dy++) for (int dx = -REACH; dx <= REACH; dx++) { int yy = y + dy, xx = x + dx;
    if (dy * dy + dx * dx > REACH * REACH || yy < 0 || yy >= H || xx < 0 || xx >= W) continue;
    i32 l = lab[(size_t)yy * W + xx]; if (l == me || size[l] <= size[me]) continue;
    int i = 0; while (i < n && ids[i] != l) i++; if (i == n) ids[n++] = l; }
  const f32 *v = &rgb[((size_t)y * W + x) * 3]; const f32 *p = &img[((size_t)y * W + x) * 3]; f32 best = 1e6f, q[3];
  for (int i = 0; i < n; i++) for (int j = i; j < n; j++) { if (j == i && n > 1) continue;   // pairs include their end points
    const f32 *a = &mean[(size_t)ids[i] * 3], *b = &mean[(size_t)ids[j] * 3]; f32 num = 0, den = 0;
    for (int c = 0; c < 3; c++) { f32 d = b[c] - a[c]; num += (v[c] - a[c]) * d; den += d * d; }
    f32 t = den > 0 ? min(max(num / den, 0.f), 1.f) : 0; to_lab(a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1]), a[2] + t * (b[2] - a[2]), q);
    f32 e = (p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2]); if (e < best) best = e; }
  return best;
}
// A thin region survives only if "it is just a blended edge" costs more than the shape does.
static void dissolve_blends(f64 lam) {
  for (int it = 0; it < 4; it++) {
    Stat s = stats(img), c = stats(rgb); vector<f32> per(K);
    { Edges e = adjacency(); for (size_t q = 0; q < e.a.size(); q++) { per[e.a[q]] += e.L[q]; per[e.b[q]] += e.L[q]; } }
    vector<uint8_t> thin(K), kill(K); bool any = false; vector<f64> gain(K);
    for (i32 i = 0; i < K; i++) any |= thin[i] = 2 * s.n[i] / max(per[i], 1.f) < 2 * REACH;
    if (!any) break;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t p = (size_t)y * W + x; i32 l = lab[p]; if (!thin[l]) continue;
      f32 e1 = 0; for (int k = 0; k < 3; k++) { f32 d = img[p * 3 + k] - s.m[(size_t)l * 3 + k]; e1 += d * d; } gain[l] += proof(unexplained(x, y, c.m, c.n), loud[p]) - proof(e1, loud[p]); }
    i32 big = 0; for (i32 i = 1; i < K; i++) if (s.n[i] > s.n[big]) big = i;
    any = false; for (i32 i = 0; i < K; i++) if (i != big && thin[i] && gain[i] <= lam * (per[i] / 2 + PER_REGION)) any = kill[i] = 1;
    if (!any) break;
    for (i32 &l : lab) if (kill[l]) l = -1;
    grow(s.m); relabel();
  }
}
// Swap moves: boundary pixels move to the neighbour with least colour error + local boundary.
struct Ink { f32 lab[3], rgb[3]; int alpha; };     // one palette colour
static vector<Ink> inks;                           // empty: unlimited colours
static vector<uint8_t> own;                        // palette entry of each region; inks.size() marks see-through areas
static void group_by_ink();
static void refine_labels(bool limited = false) {
  static const int WIDE[9] = {1, 2, 3, 4, 4, 4, 3, 2, 1}, SLIM[5] = {1, 2, 2, 2, 1}, *HW = NEAR == 4 ? WIDE : SLIM; vector<uint8_t> dirty(lab.size(), 1); Stat s; vector<std::pair<i32, i32>> ch;
  for (int pass = 0; pass < 25; pass++) { progress(1, 0.8 + 0.1 * pass / 25);
    if (pass % 5 == 0 && !(limited && pass)) { s = clear_stats(); std::fill(dirty.begin(), dirty.end(), 1);
      if (limited) for (i32 i = 0; i < K; i++) if (own[i] < inks.size()) memcpy(&s.m[(size_t)i * 3], inks[own[i]].lab, 12); }
    ch.clear();
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t p = (size_t)y * W + x; if (!dirty[p]) continue; dirty[p] = 0; i32 l0 = lab[p], cand[5] = {l0}; int n = 1;
      auto add = [&](i32 l) { for (int i = 0; i < n; i++) if (cand[i] == l) return; cand[n++] = l; };
      if (x + 1 < W) add(lab[p + 1]); if (y + 1 < H) add(lab[p + W]); if (x) add(lab[p - 1]); if (y) add(lab[p - W]);
      if (n == 1) continue;
      int same[5] = {0}, tot = 0;
      for (int v = max(0, y - NEAR); v <= min(H - 1, y + NEAR); v++) { int r = HW[v - y + NEAR], u0 = max(0, x - r), u1 = min(W - 1, x + r); tot += u1 - u0 + 1; const i32 *q = &lab[(size_t)v * W];
        for (int i = 0; i < n; i++) { int t = 0; for (int u = u0; u <= u1; u++) t += q[u] == cand[i]; same[i] += t; } }
      f32 best = 1e30f, beta = BETA; i32 bl = l0;
      // Palette colours lie far apart, so the border price grows with their contrast.
      if (limited) for (int i = 1; i < n; i++) { f32 q = 0; for (int c = 0; c < 3; c++) { f32 t = s.m[(size_t)cand[i] * 3 + c] - s.m[(size_t)l0 * 3 + c]; q += t * t; } beta = max(beta, 0.2f * q); }
      for (int i = 0; i < n; i++) { f32 d = 0; for (int c = 0; c < 3; c++) { f32 t = img[p * 3 + c] - s.m[(size_t)cand[i] * 3 + c]; d += t * t; } d = proof(d, loud[p]) + beta * (1.f - (f32)same[i] / tot); if (d < best) { best = d; bl = cand[i]; } }
      if (bl != l0) ch.push_back({(i32)p, bl}); }
    for (auto &c : ch) { lab[c.first] = c.second; int x = c.first % W, y = c.first / W; for (int v = max(0, y - NEAR); v <= min(H - 1, y + NEAR); v++) memset(&dirty[(size_t)v * W + max(0, x - NEAR)], 1, min(W - 1, x + NEAR) - max(0, x - NEAR) + 1); }
    if (ch.size() < 50) break;
  }
  if (limited) group_by_ink(); else relabel();
}
// Join neighbours that share a palette colour; every label is again one connected shape.
static void group_by_ink() {
  vector<uint8_t> px(lab.size()); for (size_t p = 0; p < px.size(); p++) lab[p] = px[p] = own[lab[p]];
  relabel(); own.resize(K); for (size_t p = 0; p < px.size(); p++) own[lab[p]] = px[p];
}
// Restrict the picture to the palette: nearest colour per region, then swap moves, then
// recolour moves that take a neighbour's colour when the border saved is worth the extra error.
static void limit_colors(f64 lam, const vector<uint8_t> &clear) {
  int n = inks.size(); Stat s = stats(img); own.assign(K, n);
  auto cost = [&](i32 i, int k) { f32 d = 0; for (int c = 0; c < 3; c++) { f32 t = s.m[(size_t)i * 3 + c] - inks[k].lab[c]; d += t * t; } return d; };
  for (i32 i = 0; i < K; i++) if (clear.empty() || !clear[i]) { f32 b = 1e30f; for (int k = 0; k < n; k++) { f32 d = cost(i, k); if (d < b) { b = d; own[i] = k; } } }
  group_by_ink(); refine_labels(true);
  for (int it = 0; it < 40; it++) {
    s = stats(img); Edges e = adjacency(); vector<f32> len((size_t)K * n), best(K, 1.f); vector<uint8_t> to(K), wait(K);
    for (size_t q = 0; q < e.a.size(); q++) { i32 i = e.a[q], j = e.b[q]; if (own[j] < n) len[(size_t)i * n + own[j]] += e.L[q]; if (own[i] < n) len[(size_t)j * n + own[i]] += e.L[q]; }
    for (i32 i = 0; i < K; i++) if (own[i] < n) for (int k = 0; k < n; k++) { f32 l = len[(size_t)i * n + k]; if (!l || k == own[i]) continue;
      f32 g = s.n[i] * (cost(i, k) - cost(i, own[i])) / (lam * (l + PER_REGION)); if (g < best[i]) { best[i] = g; to[i] = k; } }
    for (size_t q = 0; q < e.a.size(); q++) { i32 i = e.a[q], j = e.b[q]; if (best[i] < 1 && best[j] < 1) wait[best[i] <= best[j] ? j : i] = 1; }   // never move two neighbours at once
    bool any = false; for (i32 i = 0; i < K; i++) if (best[i] < 1 && !wait[i]) { own[i] = to[i]; any = true; }
    if (!any) break;
    group_by_ink();
  }
}
static void segment(f64 lam) {
  size_t N = (size_t)W * H; lab.resize(N); for (size_t i = 0; i < N; i++) lab[i] = i; K = N;
  merge_regions(geom(lam / 4096, lam / 8, 10), 0, 0.55); dissolve_blends(lam);
  merge_regions(geom(lam / 6, lam, 6), 0.65, 0.7); dissolve_blends(lam);
  refine_labels(); dissolve_blends(lam); merge_regions({lam}, 0.95, 1, true); relabel();
}

// -------------------------------------------------------------- 2. topology
struct P2 { f64 x, y; };
static P2 operator+(P2 a, P2 b) { return {a.x + b.x, a.y + b.y}; }
static P2 operator-(P2 a, P2 b) { return {a.x - b.x, a.y - b.y}; }
static P2 operator*(P2 a, f64 s) { return {a.x * s, a.y * s}; }
static f64 dot(P2 a, P2 b) { return a.x * b.x + a.y * b.y; }
static P2 unit(P2 a) { return a * (1 / (hypot(a.x, a.y) + 1e-12)); }
struct Arc { i32 l, r; bool closed; vector<i32> v; };
struct Edge { i32 i, j, l, r; };
static vector<Arc> arcs; static vector<P2> V, fre; static vector<Edge> E; static vector<i32> T;
static void planar_map() {
  arcs.clear(); V.clear(); E.clear(); T.clear(); int cw = W + 1, chh = H + 1; vector<uint8_t> c((size_t)cw * chh);   // bit0 crack right, bit1 crack down, bit2 node
  auto L = [&](int x, int y) { return x < 0 || y < 0 || x >= W || y >= H ? -1 : lab[(size_t)y * W + x]; };
  auto at = [&](int x, int y) -> uint8_t & { return c[(size_t)y * cw + x]; };
  for (int y = 0; y < chh; y++) for (int x = 0; x < cw; x++) { if (x < W && L(x, y - 1) != L(x, y)) at(x, y) |= 1; if (y < H && L(x - 1, y) != L(x, y)) at(x, y) |= 2; }
  for (int y = 0; y < chh; y++) for (int x = 0; x < cw; x++) { int d = (at(x, y) & 1) + (at(x, y) >> 1 & 1) + (x ? at(x - 1, y) & 1 : 0) + (y ? at(x, y - 1) >> 1 & 1 : 0); if (d >= 3 || ((x == 0 || x == W) && (y == 0 || y == H))) at(x, y) |= 4; }
  static const int DX[4] = {1, 0, -1, 0}, DY[4] = {0, 1, 0, -1};
  auto take = [&](int x, int y, int d) { uint8_t *q; int b;
    if (d == 0) { if (x >= W) return false; q = &at(x, y); b = 1; } else if (d == 1) { if (y >= H) return false; q = &at(x, y); b = 2; }
    else if (d == 2) { if (!x) return false; q = &at(x - 1, y); b = 1; } else { if (!y) return false; q = &at(x, y - 1); b = 2; }
    if (!(*q & b)) return false; *q &= ~b; return true; };
  std::unordered_map<i32, i32> nid; auto node = [&](int x, int y) { auto r = nid.emplace(y * cw + x, (i32)V.size()); if (r.second) V.push_back({(f64)x, (f64)y}); return r.first->second; };
  vector<std::pair<int, int>> p;
  for (int loops = 0; loops < 2; loops++) for (int y0 = 0; y0 < chh; y0++) for (int x0 = 0; x0 < cw; x0++) { if (!(at(x0, y0) & (loops ? 3 : 4))) continue;
    for (int d0 = 0; d0 < 4; d0++) { if (!take(x0, y0, d0)) continue; Arc a; a.closed = loops;
      if (d0 == 0) { a.l = L(x0, y0 - 1); a.r = L(x0, y0); } else if (d0 == 1) { a.l = L(x0, y0); a.r = L(x0 - 1, y0); }
      else if (d0 == 2) { a.l = L(x0 - 1, y0); a.r = L(x0 - 1, y0 - 1); } else { a.l = L(x0 - 1, y0 - 1); a.r = L(x0, y0 - 1); }
      int x = x0 + DX[d0], y = y0 + DY[d0]; p.clear(); p.push_back({x0, y0}); p.push_back({x, y});
      while (!(at(x, y) & 4) && !(x == x0 && y == y0)) { int d = 0; while (d < 4 && !take(x, y, d)) d++; if (d == 4) break; x += DX[d]; y += DY[d]; p.push_back({x, y}); }
      int m = p.size() - 1; auto mid = [&](int i) { V.push_back({(p[i].first + p[i + 1].first) / 2.0, (p[i].second + p[i + 1].second) / 2.0}); a.v.push_back(V.size() - 1); };
      if (a.l < 0 || a.r < 0) { a.closed = false; i32 s = node(x0, y0); a.v = {s, node(x, y)}; }
      else if (loops) { for (int i = 0; i < m; i += m >= 12 ? 2 : 1) mid(i); a.v.push_back(a.v[0]); }
      else { i32 s = node(x0, y0), t = node(x, y); a.v.push_back(s); if (m >= 5) for (int i = 1; i < m - 1; i += 2) mid(i); else if (m >= 3) mid(m / 2); a.v.push_back(t); }
      arcs.push_back(std::move(a)); } }
  fre.resize(V.size()); for (size_t i = 0; i < V.size(); i++) fre[i] = {V[i].x == 0 || V[i].x == W ? 0. : 1., V[i].y == 0 || V[i].y == H ? 0. : 1.};
  for (auto &a : arcs) { size_t n = a.v.size(); for (size_t i = 0; i + 1 < n; i++) E.push_back({a.v[i], a.v[i + 1], a.l, a.r}); if (a.l < 0 || a.r < 0) continue;
    for (size_t i = 0; i + 2 < n; i++) T.insert(T.end(), {a.v[i], a.v[i + 1], a.v[i + 2]}); if (a.closed) T.insert(T.end(), {a.v[n - 2], a.v[0], a.v[1]}); }
}

// ------------------------------------------- 3. differentiable rasterization
static vector<f32> R, res; static f64 psf; static vector<f64> C;
static inline f64 fl(f64 v) { return __builtin_floor(v); }
// Visit every pixel an edge crosses: f(t0, t1, x_mid, px, py).
template <class F> static inline void walk(P2 a, P2 b, F f) {
  f64 dx = b.x - a.x, dy = b.y - a.y, t = 0, ix = dx != 0 ? 1 / dx : 0, iy = dy != 0 ? 1 / dy : 0; const f64 e = 1e-10;
  for (int n = 0; t < 1 && n < 100000; n++) { f64 x = a.x + t * dx, y = a.y + t * dy, t1 = 1;
    if (dx > 0) t1 = min(t1, (fl(x + e) + 1 - a.x) * ix); else if (dx < 0) t1 = min(t1, (-fl(-(x - e)) - 1 - a.x) * ix);
    if (dy > 0) t1 = min(t1, (fl(y + e) + 1 - a.y) * iy); else if (dy < 0) t1 = min(t1, (-fl(-(y - e)) - 1 - a.y) * iy);
    t1 = max(t1, t + 1e-9); f64 tm = 0.5 * (t + t1), xm = a.x + tm * dx; f(t, t1, xm, (int)fl(xm), (int)fl(a.y + tm * dy)); t = t1; }
}
// Exact area coverage: each edge deposits its colour step, a running sum fills the rows.
static void rasterize(const vector<P2> &V, const vector<Edge> &E) {
  std::fill(R.begin(), R.end(), 0.f);
  for (const Edge &e : E) { P2 a = V[e.i], b = V[e.j]; if (a.y == b.y) continue; f64 dc[3], dy = b.y - a.y; for (int c = 0; c < 3; c++) dc[c] = (e.l >= 0 ? C[(size_t)e.l * 3 + c] : 0) - (e.r >= 0 ? C[(size_t)e.r * 3 + c] : 0);
    walk(a, b, [&](f64 t0, f64 t1, f64 xm, int px, int py) { if (py < 0 || py >= H || px >= W) return; f64 cv = (t1 - t0) * dy, fr = 1;
      if (px < 0) px = 0; else fr = 1 - (xm - px); f32 *o = &R[((size_t)py * W + px) * 3];
      for (int c = 0; c < 3; c++) { o[c] += dc[c] * cv * fr; if (px + 1 < W) o[c + 3] += dc[c] * cv * (1 - fr); } }); }
  for (int y = 0; y < H; y++) { f64 s0 = 0, s1 = 0, s2 = 0; f32 *o = &R[(size_t)y * W * 3]; for (int x = 0; x < W; x++, o += 3) { o[0] = s0 += o[0]; o[1] = s1 += o[1]; o[2] = s2 += o[2]; } }
}
// Gaussian with half-sample reflection; symmetric, so also its own adjoint.
// Rows pass through a small ring buffer, so it stays in cache and works in place.
static void blur(const vector<f32> &in, vector<f32> &out) {
  if (psf < 0.2) { if (&in != &out) memcpy(out.data(), in.data(), in.size() * 4); return; }
  int r = ((int)lround(psf * 8 + 1) | 1) / 2; vector<f32> k(r + 1); f64 s = 0; for (int i = 0; i <= r; i++) k[i] = exp(-0.5 * i * i / (psf * psf));
  while (r > 1 && k[r] < 1e-3f) r--; for (int i = 0; i <= r; i++) s += i ? 2 * k[i] : k[i]; for (f32 &v : k) v /= s;
  auto ref = [](int i, int n) { while (i < 0 || i >= n) i = i < 0 ? -1 - i : 2 * n - 1 - i; return i; };
  size_t row = (size_t)W * 3; int R1 = 2 * r + 1; vector<f32> line(row + 6 * r), ring(row * R1); int have = 0;
  for (int y = 0; y < H; y++) {
    for (; have < H && have <= y + r; have++) { const f32 *p = &in[have * row]; memcpy(&line[r * 3], p, row * 4);
      for (int i = 0; i < r; i++) for (int c = 0; c < 3; c++) { line[(r - 1 - i) * 3 + c] = p[ref(-1 - i, W) * 3 + c]; line[(r + W + i) * 3 + c] = p[ref(W + i, W) * 3 + c]; }
      f32 *__restrict o = &ring[(have % R1) * row]; const f32 *m = &line[r * 3]; f32 q = k[0]; for (size_t i = 0; i < row; i++) o[i] = q * m[i];
      for (int j = 1; j <= r; j++) { const f32 *u = m - 3 * j, *v = m + 3 * j; q = k[j]; for (size_t i = 0; i < row; i++) o[i] += q * (u[i] + v[i]); } }
    f32 *__restrict a = &out[y * row]; const f32 *m = &ring[(y % R1) * row]; f32 q = k[0]; for (size_t i = 0; i < row; i++) a[i] = q * m[i];
    for (int j = 1; j <= r; j++) { const f32 *u = &ring[(ref(y - j, H) % R1) * row], *v = &ring[(ref(y + j, H) % R1) * row]; q = k[j]; for (size_t i = 0; i < row; i++) a[i] += q * (u[i] + v[i]); } }
}
static bool adj;                                    // res already holds the adjoint (blurred) residual
static void adjoint() { if (!adj) blur(res, res); adj = true; }
static f64 residual() { adj = false; blur(R, res); f64 s = 0; for (int y = 0; y < H; y++) { f32 q = 0; size_t a = (size_t)y * W * 3; for (size_t i = a; i < a + W * 3; i++) { res[i] -= rgb[i]; q += res[i] * res[i]; } s += q; } return s; }
static void estimate_psf(const vector<P2> &V, const vector<Edge> &E, bool all) {  // maximum-likelihood blur radius
  rasterize(V, E); int c = lround(psf * 5), lo = all ? 0 : max(0, c - 1), hi = all ? 8 : min(8, c + 1), at = lo; f64 b = 1e300;
  for (int i = lo; i <= hi; i++) { psf = i * 0.2; f64 e = residual(); if (e < b) { b = e; at = i; } } psf = at * 0.2; }
static f64 value_grad(const vector<P2> &X, vector<P2> &G) {
  rasterize(X, E); f64 J = 0.5 * residual() / (SIGMA * SIGMA); adjoint(); std::fill(G.begin(), G.end(), P2{0, 0}); const f64 is = 1 / (SIGMA * SIGMA);
  for (const Edge &e : E) { if (e.l < 0 || e.r < 0) continue; P2 p = X[e.i], q = X[e.j]; f64 a = 0, b = 0, d[3]; for (int c = 0; c < 3; c++) d[c] = C[(size_t)e.l * 3 + c] - C[(size_t)e.r * 3 + c];
    walk(p, q, [&](f64 t0, f64 t1, f64, int px, int py) { if (px < 0 || px >= W || py < 0 || py >= H) return; const f32 *r = &res[((size_t)py * W + px) * 3]; f64 v = (r[0] * d[0] + r[1] * d[1] + r[2] * d[2]) * (t1 - t0), tm = 0.5 * (t0 + t1); a += v * (1 - tm); b += v * tm; });
    f64 dx = (q.x - p.x) * is, dy = (q.y - p.y) * is; G[e.i].x -= a * dy; G[e.i].y += a * dx; G[e.j].x -= b * dy; G[e.j].y += b * dx; }
  for (size_t q = 0; q < T.size(); q += 3) { i32 i = T[q], j = T[q + 1], k = T[q + 2]; P2 a = X[j] - X[i], b = X[k] - X[j]; f64 la = sqrt(dot(a, a) + 1e-4), lb = sqrt(dot(b, b) + 1e-4); P2 u = a * (1 / la), v = b * (1 / lb), d = v - u;
    f64 f = sqrt(dot(d, d) + EPS * EPS); J += WT * (f - EPS) + WS * (la - lb) * (la - lb); P2 g = d * (WT / f); f64 s = 2 * WS * (la - lb); P2 A = (g - u * dot(g, u)) * (-1 / la) + u * s, B = (g - v * dot(g, v)) * (1 / lb) - v * s;
    G[i] = G[i] - A; G[j] = G[j] + A - B; G[k] = G[k] + B; }
  for (size_t i = 0; i < G.size(); i++) { G[i].x *= fre[i].x; G[i].y *= fre[i].y; }
  return J;
}
// Exact integral of the residual over every region: closed-form colour step.
static vector<f64> areas, seenc;                    // seenc: what the pixels of each region look like on average
static void update_colors(const vector<P2> &V, const vector<Edge> &E) {
  adjoint(); vector<f64> g((size_t)K * 3); areas.assign(K, 0); vector<f32> &F = R;   // F: row prefix sums, exclusive
  for (int y = 0; y < H; y++) { f64 s[3] = {0, 0, 0}; size_t a = (size_t)y * W * 3; for (int x = 0; x < W; x++, a += 3) for (int c = 0; c < 3; c++) { F[a + c] = s[c]; s[c] += res[a + c]; } }
  for (const Edge &e : E) { P2 p = V[e.i], q = V[e.j]; if (p.y == q.y) continue; f64 dy = q.y - p.y, A = 0, S[3] = {0, 0, 0};
    walk(p, q, [&](f64 t0, f64 t1, f64 xm, int px, int py) { if (py < 0 || py >= H) return; px = min(max(px, 0), W - 1); f64 d = (t1 - t0) * dy; size_t o = ((size_t)py * W + px) * 3; A += xm * d; for (int c = 0; c < 3; c++) S[c] += (F[o + c] + (xm - px) * res[o + c]) * d; });
    if (e.l >= 0) { areas[e.l] -= A; for (int c = 0; c < 3; c++) g[(size_t)e.l * 3 + c] -= S[c]; } if (e.r >= 0) { areas[e.r] += A; for (int c = 0; c < 3; c++) g[(size_t)e.r * 3 + c] += S[c]; } }
  for (i32 i = 0; i < K; i++) for (int c = 0; c < 3; c++) { f64 &v = C[(size_t)i * 3 + c]; f64 q = seenc.size() ? .25 : 0; v = min(max(v - (g[(size_t)i * 3 + c] + (q ? q * (v - seenc[(size_t)i * 3 + c]) : 0)) / (max(areas[i], q ? .5 : 1.) + q), 0.), 255.); }
}
static f64 vdot(const vector<P2> &a, const vector<P2> &b) { f64 s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i].x * b[i].x + a[i].y * b[i].y; return s; }
// Polak-Ribiere conjugate gradients with a Newton (secant) line search.
static void optimize(int iters) {
  size_t n = V.size(); vector<P2> V0 = V, g(n), gn(n), z(n), zn(n), d(n), Vn(n); vector<f64> M(n); vector<f32> mag(2 * n);
  rasterize(V, E); residual(); for (int i = 0; i < 4; i++) { update_colors(V, E); rasterize(V, E); residual(); } estimate_psf(V, E, true);
  auto pre = [&] { std::fill(M.begin(), M.end(), 4 * WT + 4 * WS); for (const Edge &e : E) { if (e.l < 0 || e.r < 0) continue; f64 s = 0; for (int c = 0; c < 3; c++) { f64 q = C[(size_t)e.l * 3 + c] - C[(size_t)e.r * 3 + c]; s += q * q; } P2 q = V[e.i] - V[e.j]; s *= 0.5 * hypot(q.x, q.y) / (SIGMA * SIGMA); M[e.i] += s; M[e.j] += s; } for (f64 &m : M) m = 1 / m; };
  auto scale = [&](vector<P2> &o, const vector<P2> &a, f64 s) { for (size_t i = 0; i < n; i++) o[i] = a[i] * s; }; auto apply = [&](vector<P2> &o, const vector<P2> &a) { for (size_t i = 0; i < n; i++) o[i] = a[i] * M[i]; };
  pre(); f64 J = value_grad(V, g); apply(z, g); scale(d, z, -1); f64 gz = vdot(g, z), alpha = 0.5;
  auto cl = [](f64 v, f64 m) { return min(max(v, -m), m); };
  for (int it = 1; it <= iters; it++) { progress(2, (f64)it / iters); f64 slope = vdot(g, d); if (slope >= 0) { scale(d, z, -1); slope = -gz; }
    for (size_t i = 0; i < n; i++) { mag[2 * i] = fabs(d[i].x); mag[2 * i + 1] = fabs(d[i].y); } size_t q = (size_t)(0.999 * (2 * n - 1)); std::nth_element(mag.begin(), mag.begin() + q, mag.end());
    f64 step = min(alpha, 0.35 / max((f64)mag[q], 1e-12)), nw = 0, Jn = 0; bool ok = false;
    for (int t = 0; t < 6; t++) { for (size_t i = 0; i < n; i++) { Vn[i].x = V0[i].x + cl(V[i].x + cl(step * d[i].x, 0.5) - V0[i].x, MAX_MOVE); Vn[i].y = V0[i].y + cl(V[i].y + cl(step * d[i].y, 0.5) - V0[i].y, MAX_MOVE); }
      Jn = value_grad(Vn, gn); f64 sn = vdot(gn, d); nw = sn > slope ? step * slope / (slope - sn) : 2 * step; if (Jn <= J) { ok = true; break; } step = min(max(nw, 0.1 * step), 0.5 * step); }
    if (!ok) { scale(d, z, -1); alpha = step; if (step < 1e-4) break; continue; }
    alpha = min(max(nw, 0.25 * step), 3 * step); std::swap(V, Vn); J = Jn;
    if (it % 5 == 0) { update_colors(V, E); if (it % 10 == 0) estimate_psf(V, E, false); if (it == iters) break; pre(); J = value_grad(V, g); apply(z, g); scale(d, z, -1); gz = vdot(g, z); }
    else { apply(zn, gn); f64 b = max(0., (vdot(gn, zn) - vdot(g, zn)) / gz); std::swap(g, gn); std::swap(z, zn); gz = vdot(g, z); for (size_t i = 0; i < n; i++) d[i] = d[i] * b - z[i]; } }
}

// ---------------------------------------------------------------- 4. curves
struct Bez { P2 p[4]; };
static f64 fit_one(const P2 *P, int n, P2 t1, P2 t2, Bez &B, int &at) {
  static vector<f64> u; u.assign(n, 0); for (int i = 1; i < n; i++) { P2 d = P[i] - P[i - 1]; u[i] = u[i - 1] + sqrt(dot(d, d)); } f64 L = u[n - 1]; P2 ch = P[n - 1] - P[0]; f64 cl = sqrt(dot(ch, ch)); B.p[0] = P[0]; B.p[3] = P[n - 1]; at = n / 2;
  if (n == 2 || L < 1e-9) { B.p[1] = P[0] + t1 * (cl / 3); B.p[2] = P[n - 1] + t2 * (cl / 3); return 0; }
  for (f64 &v : u) v /= L; f64 err = 0;
  for (int it = 0; it < 6; it++) { f64 a11 = 0, a12 = 0, a22 = 0, b1 = 0, b2 = 0, tt = dot(t1, t2);
    for (int i = 0; i < n; i++) { f64 s = u[i], v = 1 - s, q1 = 3 * s * v * v, q2 = 3 * s * s * v; P2 r = P[i] - (P[0] * (v * v * v + q1) + P[n - 1] * (s * s * s + q2)); a11 += q1 * q1; a22 += q2 * q2; a12 += q1 * q2 * tt; b1 += q1 * dot(r, t1); b2 += q2 * dot(r, t2); }
    f64 det = a11 * a22 - a12 * a12, a = 0, b = 0; if (fabs(det) > 1e-12 * a11 * a22) { a = (b1 * a22 - b2 * a12) / det; b = (b2 * a11 - b1 * a12) / det; }
    if (!(a > 0.02 * L && a < 1.2 * L && b > 0.02 * L && b < 1.2 * L)) a = b = L / 3;
    B.p[1] = P[0] + t1 * a; B.p[2] = P[n - 1] + t2 * b; err = 0; at = n / 2;
    for (int i = 1; i < n - 1; i++) { f64 s = u[i], v = 1 - s; const P2 *p = B.p; P2 q = p[0] * (v * v * v) + p[1] * (3 * s * v * v) + p[2] * (3 * s * s * v) + p[3] * (s * s * s), d1 = ((p[1] - p[0]) * (v * v) + (p[2] - p[1]) * (2 * s * v) + (p[3] - p[2]) * (s * s)) * 3., d2 = ((p[2] - p[1] * 2. + p[0]) * v + (p[3] - p[2] * 2. + p[1]) * s) * 6., r = q - P[i];
      f64 e = dot(r, r); if (e > err) { err = e; at = i; } f64 den = dot(d1, d1) + dot(r, d2); if (fabs(den) > 1e-12) u[i] = min(max(s - dot(r, d1) / den, 0.), 1.); } }
  return sqrt(err);
}
static void fit_smooth(const P2 *P, int n, P2 a, P2 b, f64 tol, vector<Bez> &out) {
  Bez B; int at; f64 e = fit_one(P, n, a, b, B, at); if (e <= tol || n <= 3) { out.push_back(B); return; }
  int i = min(max(at, 1), n - 2); P2 t = unit(P[min(i + 2, n - 1)] - P[max(i - 2, 0)]); fit_smooth(P, i + 1, a, t * -1., tol, out); fit_smooth(P + i, n - i, t, b, tol, out);
}
static vector<int> corners(const vector<P2> &P, bool closed) {
  int n = P.size(); vector<f64> a(n); const f64 ang = 52 * M_PI / 180;
  for (int i = 0; i < n; i++) { if (!closed && (i == 0 || i == n - 1)) continue; P2 d[2];
    for (int s = 0; s < 2; s++) { f64 acc = 0; int j = i; for (int q = 0; q < n; q++) { int k = j + (s ? 1 : -1); if (closed) k = (k + n - 1) % (n - 1); else if (k < 0 || k > n - 1) break; P2 e = P[k] - P[j]; acc += sqrt(dot(e, e)); j = k; if (acc >= 3.5) break; } d[s] = P[j] - P[i]; }
    a[i] = acos(min(max(-dot(d[0], d[1]) / (sqrt(dot(d[0], d[0]) * dot(d[1], d[1])) + 1e-12), -1.), 1.)); }
  vector<int> r; for (int i = 0; i < n; i++) { if (a[i] <= ang || (closed && i == n - 1)) continue; f64 m = 0; for (int s : {-2, -1, 1, 2}) m = max(m, a[closed ? (i + s + 2 * (n - 1)) % (n - 1) : min(max(i + s, 0), n - 1)]); if (a[i] >= m && !(r.size() && i - r.back() <= 2)) r.push_back(i); }
  return r;
}
static vector<vector<Bez>> curves;
static void fit_curves(f64 tol) {
  curves.assign(arcs.size(), {}); vector<P2> P;
  for (size_t q = 0; q < arcs.size(); q++) { Arc &a = arcs[q]; P.clear(); for (i32 v : a.v) P.push_back(V[v]); int n = P.size(); auto &out = curves[q]; if (n == 2) { out.push_back({{P[0], P[0], P[1], P[1]}}); continue; }
    vector<int> cs = corners(P, a.closed); bool ends = true; P2 f, l;
    if (a.closed) { if (cs.size()) { int c0 = cs[0]; vector<P2> r(P.begin() + c0, P.end() - 1); r.insert(r.end(), P.begin(), P.begin() + c0 + 1); P = r; for (int &c : cs) c -= c0; cs.erase(cs.begin()); ends = false; } else { f = unit(P[1] - P[n - 2]); l = f * -1.; } }
    else { f = unit(P[min(2, n - 1)] - P[0]); l = unit(P[max(n - 3, 0)] - P[n - 1]); }
    n = P.size(); cs.insert(cs.begin(), 0); cs.push_back(n - 1);
    for (size_t i = 0; i + 1 < cs.size(); i++) { int s = cs[i], e = cs[i + 1]; if (e <= s) continue; fit_smooth(&P[s], e - s + 1, s == 0 && ends ? f : unit(P[s + 1] - P[s]), e == n - 1 && ends ? l : unit(P[e - 1] - P[e]), tol, out); } }
}
static void flatten(vector<P2> &fV, vector<Edge> &fE) {
  for (size_t q = 0; q < arcs.size(); q++) for (Bez &b : curves[q]) { i32 o = fV.size(); for (int i = 0; i <= 8; i++) { f64 s = i / 8., v = 1 - s; fV.push_back(b.p[0] * (v * v * v) + b.p[1] * (3 * s * v * v) + b.p[2] * (3 * s * s * v) + b.p[3] * (s * s * s)); if (i) fE.push_back({o + i - 1, o + i, arcs[q].l, arcs[q].r}); } }
}

// ----------------------------------------------------------------- shading
struct Shade { bool on = false; f64 x0, y0, x1, y1; int a[3], b[3]; f64 oa = 1, ob = 1; };   // colours and opacity at both ends
static vector<f64> opacity; static const f64 UNSEEN = .01;   // per region; empty: nothing is see-through
static vector<Shade> fit_shading() {
  struct A { f64 n = 0, x = 0, y = 0, c[3] = {0}, xx = 1, xy = 0, yy = 1, bx[3] = {0}, by[3] = {0}, ax = 0, ay = 0, s[3] = {0}, lo = 1e300, hi = -1e300, el = 0, ef = 0; bool keep = false; }; vector<A> r(K); size_t N = lab.size(); vector<uint8_t> in(N, 1), ok(N);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t p = (size_t)y * W + x; if (x + 1 < W && lab[p] != lab[p + 1]) in[p] = in[p + 1] = 0; if (y + 1 < H && lab[p] != lab[p + W]) in[p] = in[p + W] = 0; }
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { bool o = true; for (int v = max(0, y - 1); v <= min(H - 1, y + 1) && o; v++) for (int u = max(0, x - 1); u <= min(W - 1, x + 1); u++) if (!in[(size_t)v * W + u]) { o = false; break; } ok[(size_t)y * W + x] = o; }
#define EACH for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t p = (size_t)y * W + x; A &a = r[lab[p]]; const f32 *I = &rgb[p * 3];
  for (size_t p = 0; p < N; p++) if (loud[p] > 1) ok[p] = 0;   // rings are not a gradient
  EACH if (!ok[p]) continue; a.n++; a.x += x + .5; a.y += y + .5; for (int c = 0; c < 3; c++) a.c[c] += I[c]; }
  for (A &a : r) { f64 n = max(a.n, 1.); a.x /= n; a.y /= n; for (f64 &c : a.c) c /= n; }
  EACH if (!ok[p]) continue; f64 u = x + .5 - a.x, v = y + .5 - a.y; a.xx += u * u; a.xy += u * v; a.yy += v * v; for (int c = 0; c < 3; c++) { f64 d = I[c] - a.c[c]; a.bx[c] += u * d; a.by[c] += v * d; } }
  for (A &a : r) { if (a.n < 16) continue;         // root = M^(1/2); top singular direction of root^-1 B
    f64 det = a.xx * a.yy - a.xy * a.xy, sd = sqrt(det), t = sqrt(a.xx + a.yy + 2 * sd), p = (a.xx + sd) / t, q = a.xy / t, s = (a.yy + sd) / t, id = 1 / (p * s - q * q), X[3], Y[3], g11 = 0, g12 = 0, g22 = 0;
    for (int c = 0; c < 3; c++) { X[c] = (s * a.bx[c] - q * a.by[c]) * id; Y[c] = (p * a.by[c] - q * a.bx[c]) * id; g11 += X[c] * X[c]; g12 += X[c] * Y[c]; g22 += Y[c] * Y[c]; }
    f64 th = 0.5 * atan2(2 * g12, g11 - g22), ux = cos(th), uy = sin(th), gain = 0; for (int c = 0; c < 3; c++) { a.s[c] = ux * X[c] + uy * Y[c]; gain += a.s[c] * a.s[c]; }
    a.ax = (s * ux - q * uy) * id; a.ay = (p * uy - q * ux) * id; a.keep = gain > log(a.n) * SIGMA * SIGMA; }
  EACH if (!ok[p] || !a.keep) continue; f64 t = (x + .5 - a.x) * a.ax + (y + .5 - a.y) * a.ay; a.lo = min(a.lo, t); a.hi = max(a.hi, t); }
  EACH if (!a.keep) continue; f64 t = min(max((x + .5 - a.x) * a.ax + (y + .5 - a.y) * a.ay, a.lo), a.hi); for (int c = 0; c < 3; c++) { f64 d = a.c[c] + t * a.s[c] - I[c], e = C[(size_t)lab[p] * 3 + c] - I[c]; a.el += d * d; a.ef += e * e; } }
#undef EACH
  vector<Shade> o(K); for (i32 i = 0; i < K; i++) { A &a = r[i]; f64 q = a.ax * a.ax + a.ay * a.ay; if (!a.keep || a.el >= a.ef || a.hi <= a.lo || q <= 0) continue; Shade &s = o[i]; int m = 0; s.x0 = a.x + a.ax / q * a.lo; s.y0 = a.y + a.ay / q * a.lo; s.x1 = a.x + a.ax / q * a.hi; s.y1 = a.y + a.ay / q * a.hi;
    for (int c = 0; c < 3; c++) { s.a[c] = min(max((int)lround(a.c[c] + a.lo * a.s[c]), 0), 255); s.b[c] = min(max((int)lround(a.c[c] + a.hi * a.s[c]), 0), 255); m = max(m, abs(s.a[c] - s.b[c])); } s.on = m >= 3; }
  return o;
}
// ------------------------------------------------------------ 5. what the pixels support
// The outlines so far are free-hand. Here they are measured against the original pixels, and a
// simpler outline (a line, a sharp corner, a circle, an ellipse) takes their place only when the
// pixels support it. Proposals may be careless: they are judged by the Bayesian information
// criterion on the pixels around them, so a shape that only looks round stays as it is.
struct Seg { bool line; f64 t1, a1, t2, a2; };      // cubic: angle and length of its two handles
struct Path { i32 n0, n1; bool closed, border; int round; vector<P2> k; vector<Seg> s; vector<uint8_t> smooth; f64 el[5]; i32 at; };   // round: 1 circle, 2 ellipse
static vector<P2> nodes; static P2 polar(f64 t) { return {cos(t), sin(t)}; }
static f64 angle(P2 a) { return atan2(a.y, a.x); }
static f64 wrap(f64 a) { return a - 2 * M_PI * floor(a / (2 * M_PI) + .5); }
static P2 knot(const Path &p, size_t i) { size_t n = p.s.size(); if (p.closed) return p.k[i % n]; return i == 0 ? nodes[p.n0] : i == n ? nodes[p.n1] : p.k[i]; }
static bool is_smooth(const Path &p, size_t i) { size_t n = p.s.size(); return p.closed ? p.smooth[i % n] : i > 0 && i < n && p.smooth[i]; }
// Handles that continue a straight line follow it.
static void lock(Path &p) { size_t n = p.s.size(); for (size_t i = 0; i < n; i++) { if (p.s[i].line) continue;
    if (is_smooth(p, i)) { size_t j = (i + n - 1) % n; if (p.s[j].line) p.s[i].t1 = angle(knot(p, j + 1) - knot(p, j)); else p.s[i].t1 = p.s[j].t2; }
    if (is_smooth(p, i + 1)) { size_t j = (i + 1) % n; if (p.s[j].line) p.s[i].t2 = angle(knot(p, j + 1) - knot(p, j)); } } }
static P2 on_ellipse(const f64 *e, f64 u) { f64 c = cos(e[4]), s = sin(e[4]), x = e[2] * cos(u), y = e[3] * sin(u); return {e[0] + c * x - s * y, e[1] + s * x + c * y}; }
static void to_bez(const Path &p, vector<Bez> &o) {
  o.clear(); if (p.round) { int n = max(fabs(p.el[2]), fabs(p.el[3])) > 60 ? 8 : 4; f64 h = 4. / 3 * tan(M_PI / 2 / n) , c = cos(p.el[4]), s = sin(p.el[4]);
    auto tan_ = [&](f64 u) { f64 x = -p.el[2] * sin(u), y = p.el[3] * cos(u); return P2{c * x - s * y, s * x + c * y}; };
    for (int i = 0; i < n; i++) { f64 u = 2 * M_PI * i / n, v = 2 * M_PI * (i + 1) / n; P2 a = on_ellipse(p.el, u), b = on_ellipse(p.el, i + 1 == n ? 0 : v); o.push_back({{a, a + tan_(u) * h, b - tan_(v) * h, b}}); } return; }
  for (size_t i = 0; i < p.s.size(); i++) { P2 a = knot(p, i), b = knot(p, i + 1); const Seg &s = p.s[i]; if (s.line) o.push_back({{a, a, b, b}}); else o.push_back({{a, a + polar(s.t1) * s.a1, b - polar(s.t2) * s.a2, b}}); } }
static int params(const Path &p) { if (p.round) return p.round == 1 ? 3 : 5; size_t n = p.s.size(); int k = 0;
  for (size_t i = p.closed ? 0 : 1; i < n; i++) k += 2; for (size_t i = 0; i < n; i++) if (!p.s[i].line) { k += 2; k += !is_smooth(p, i); k += !(is_smooth(p, i + 1) && p.s[(i + 1) % n].line); } return k; }
struct Tick { i32 path, seg; f64 t; };              // where on an outline a drawn edge lies
struct Drawing { vector<P2> v; vector<Edge> e; vector<Tick> at; };
static void draw(const vector<Path> &ps, Drawing &d) {
  d.v.clear(); d.e.clear(); d.at.clear();
  for (size_t q = 0; q < ps.size(); q++) { const Path &p = ps[q]; i32 l = arcs[q].l, r = arcs[q].r, o = d.v.size();
    auto put = [&](P2 v, i32 seg, f64 t) { d.v.push_back(v); if (seg >= 0) { i32 j = d.v.size() - 1; d.e.push_back({j - 1, j, l, r}); d.at.push_back({(i32)q, seg, t}); } };
    if (p.round) { f64 R = max(fabs(p.el[2]), fabs(p.el[3])); int n = min(max((int)ceil(2 * M_PI * R / min(1.5, sqrt(.06 * R))), 12), 4000); put(on_ellipse(p.el, 0), -1, 0); for (int i = 1; i <= n; i++) put(i == n ? d.v[o] : on_ellipse(p.el, 2 * M_PI * i / n), 0, 2 * M_PI * (i - .5) / n); continue; }
    put(knot(p, 0), -1, 0);
    for (size_t i = 0; i < p.s.size(); i++) { P2 a = knot(p, i), b = knot(p, i + 1); const Seg &s = p.s[i]; f64 L = hypot(b.x - a.x, b.y - a.y); if (!s.line) L = max(L, (L + s.a1 + s.a2) * .9); int n = p.border ? 1 : max((int)ceil(L / 1.2), s.line ? 1 : 5); n = min(n, 4000);
      P2 c1 = a + polar(s.t1) * s.a1, c2 = b - polar(s.t2) * s.a2;
      for (int j = 1; j <= n; j++) { f64 t = (f64)j / n, u = 1 - t; put(j == n ? b : s.line ? a * u + b * t : a * (u * u * u) + c1 * (3 * t * u * u) + c2 * (3 * t * t * u) + b * (t * t * t), i, t - .5 / n); } } }
}
// Shading inside the regions, so that a gradient is not mistaken for a misplaced edge.
static vector<f64> slope;   // slope: per region, a colour step per pixel in x and y
static inline f64 local(i32 r, P2 at, int c) { f64 v = C[(size_t)r * 3 + c]; if (slope.size()) { const f64 *s = &slope[(size_t)r * 9]; v += s[c] + at.x * s[3 + c] + at.y * s[6 + c]; } return v; }
static vector<f32> target;                          // the original pixels
static void relight(const Drawing &d) {             // rgb = the pixels without the shading
  rgb = target; if (slope.empty()) return; vector<f64> keep = C;
  for (int k = 0; k < 3; k++) { for (i32 r = 0; r < K; r++) for (int c = 0; c < 3; c++) C[(size_t)r * 3 + c] = slope[(size_t)r * 9 + k * 3 + c]; rasterize(d.v, d.e);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { f32 m = k == 0 ? 1 : k == 1 ? x + .5f : y + .5f; size_t p = ((size_t)y * W + x) * 3; for (int c = 0; c < 3; c++) rgb[p + c] -= R[p + c] * m; } }
  C = keep;
}
// One Gauss-Newton step on every outline at once. The residual under a drawn edge says how far it is from where the
// pixels want it; a sparse least-squares solve moves nodes, knots, handles and circles to agree.
struct Row { i32 i[14]; f32 v[14]; int n; f32 y, w; };
static void step(vector<Path> &ps, const Drawing &d, const vector<uint8_t> *only = 0) {
  i32 m = 0; vector<i32> nat(nodes.size()); for (i32 &v : nat) { v = m; m += 2; } for (Path &p : ps) { p.at = m; m += p.round ? 5 : p.border ? 0 : 2 * p.s.size() + 4 * p.s.size(); }
  vector<Row> rows; rows.reserve(d.e.size());
  for (size_t q = 0; q < d.e.size(); q++) { const Edge &e = d.e[q]; if (e.l < 0 || e.r < 0 || (only && !(*only)[d.at[q].path])) continue; P2 a = d.v[e.i], b = d.v[e.j]; f64 len = hypot(b.x - a.x, b.y - a.y); if (len < 1e-6) continue; P2 mid = (a + b) * .5, nrm = {-(b.y - a.y) / len, (b.x - a.x) / len};
    f64 dc[3], dd = 0, s = 0; for (int c = 0; c < 3; c++) { dc[c] = local(e.l, mid, c) - local(e.r, mid, c); dd += dc[c] * dc[c]; } if (dd < 27) continue;   // an edge nobody can see tells nothing
    walk(a, b, [&](f64 t0, f64 t1, f64, int px, int py) { if (px < 0 || px >= W || py < 0 || py >= H) return; const f32 *r = &res[((size_t)py * W + px) * 3]; s += (r[0] * dc[0] + r[1] * dc[1] + r[2] * dc[2]) * (t1 - t0); });
    Row w; w.n = 0; w.w = dd * len; w.y = min(max(-s / dd, -1.), 1.); auto add = [&](i32 i, f64 v) { w.i[w.n] = i; w.v[w.n++] = v; };
    const Tick &k = d.at[q]; const Path &p = ps[k.path];
    if (p.round) { f64 c = cos(p.el[4]), sn = sin(p.el[4]), u = k.t, cu = cos(u), su = sin(u); add(p.at, nrm.x); add(p.at + 1, nrm.y); f64 gx = (c * nrm.x + sn * nrm.y) * cu, gy = (-sn * nrm.x + c * nrm.y) * su;
      if (p.round == 1) add(p.at + 2, gx + gy * (p.el[3] < 0 ? -1 : 1)); else { add(p.at + 2, gx); add(p.at + 3, gy); f64 x = p.el[2] * cu, y = p.el[3] * su; add(p.at + 4, nrm.x * (-sn * x - c * y) + nrm.y * (c * x - sn * y)); } }
    else { size_t n = p.s.size(), i = k.seg; auto kn = [&](size_t j, f64 g) { if (p.closed) j %= n; bool node = !p.closed && (j == 0 || j == n); i32 id = node ? nat[j ? p.n1 : p.n0] : p.at + 2 * (i32)j; P2 f = node ? fre[j ? p.n1 : p.n0] : P2{1, 1}; if (f.x) add(id, g * nrm.x); if (f.y) add(id + 1, g * nrm.y); };
      const Seg &s = p.s[i]; f64 t = k.t, v = 1 - t; if (s.line) { kn(i, v); kn(i + 1, t); }
      else { f64 b0 = v * v * v, b1 = 3 * t * v * v, b2 = 3 * t * t * v, b3 = t * t * t; kn(i, b0 + b1); kn(i + 1, b2 + b3); P2 d1 = polar(s.t1), d2 = polar(s.t2); i32 h = p.at + 2 * n;
        add(h + 4 * i + 1, b1 * dot(d1, nrm)); add(h + 4 * i + 3, -b2 * dot(d2, nrm)); f64 g1 = b1 * s.a1 * dot({-d1.y, d1.x}, nrm), g2 = -b2 * s.a2 * dot({-d2.y, d2.x}, nrm);
        // an angle: its own, shared with the curve before, or that of a neighbouring line
        auto turn = [&](size_t j, size_t slot, f64 g) { if (is_smooth(p, slot ? i + 1 : i) && p.s[j].line) { P2 a = knot(p, j), b = knot(p, j + 1), z = b - a; f64 l2 = max(dot(z, z), 1e-6); f64 gx = -z.y / l2 * g, gy = z.x / l2 * g; for (int e = 0; e < 2; e++) { size_t w0 = j + e; f64 sg = e ? 1 : -1; if (p.closed) w0 %= n; bool node = !p.closed && (w0 == 0 || w0 == n); if (node) continue; add(p.at + 2 * (i32)w0, sg * gx); add(p.at + 2 * (i32)w0 + 1, sg * gy); } }
          else if (!slot && is_smooth(p, i)) add(h + 4 * (i32)j + 2, g); else add(h + 4 * (i32)i + (slot ? 2 : 0), g); };
        turn((i + n - 1) % n, 0, g1); turn((i + 1) % n, 1, g2); } }
    rows.push_back(w); }
  // conjugate gradients on the normal equations, every column scaled to unit length, lightly damped
  vector<f64> sc(m), x(m), r(m), z(m), s(m); for (Row &w : rows) for (int i = 0; i < w.n; i++) sc[w.i[i]] += w.w * w.v[i] * w.v[i]; for (f64 &v : sc) v = v > 1e-3 ? 1 / sqrt(v) : 0;
  for (Row &w : rows) { for (int i = 0; i < w.n; i++) { w.v[i] *= sc[w.i[i]]; r[w.i[i]] += w.w * w.v[i] * w.y; } } s = r; f64 rr = 0; for (f64 v : r) rr += v * v; const f64 mu = 1e-3, r0 = rr;
  for (int it = 0; it < (only ? 12 : 25) && rr > 1e-5 * r0 && rr > 0; it++) { std::fill(z.begin(), z.end(), 0); for (Row &w : rows) { f64 t = 0; for (int i = 0; i < w.n; i++) t += w.v[i] * s[w.i[i]]; t *= w.w; for (int i = 0; i < w.n; i++) z[w.i[i]] += w.v[i] * t; }
    f64 sz = 0; for (i32 i = 0; i < m; i++) { z[i] += mu * s[i]; sz += s[i] * z[i]; } f64 al = rr / sz, n2 = 0; for (i32 i = 0; i < m; i++) { x[i] += al * s[i]; r[i] -= al * z[i]; n2 += r[i] * r[i]; } f64 be = n2 / rr; rr = n2; for (i32 i = 0; i < m; i++) s[i] = r[i] + be * s[i]; }
  for (i32 i = 0; i < m; i++) x[i] *= sc[i]; auto cl = [](f64 v, f64 a) { return min(max(v, -a), a); }; auto mv = [&](P2 &p, i32 i) { f64 l = hypot(x[i], x[i + 1]), f = l > .7 ? .7 / l : 1; p.x += x[i] * f; p.y += x[i + 1] * f; };
  for (size_t i = 0; i < nodes.size(); i++) { mv(nodes[i], nat[i]); nodes[i].x = min(max(nodes[i].x, 0.), (f64)W); nodes[i].y = min(max(nodes[i].y, 0.), (f64)H); }
  for (Path &p : ps) { if (p.border) continue; if (p.round) { P2 c = {p.el[0], p.el[1]}; mv(c, p.at); p.el[0] = c.x; p.el[1] = c.y; f64 sg = p.el[3] < 0 ? -1 : 1; if (p.round == 1) { p.el[2] = max(p.el[2] + cl(x[p.at + 2], .7), .2); p.el[3] = sg * p.el[2]; } else { p.el[2] = max(p.el[2] + cl(x[p.at + 2], .7), .2); f64 y = p.el[3] + cl(x[p.at + 3], .7); p.el[3] = sg * max(sg * y, .2); p.el[4] += cl(x[p.at + 4], .2); } continue; }
    size_t n = p.s.size(); for (size_t j = p.closed ? 0 : 1; j < n; j++) mv(p.k[j], p.at + 2 * j);
    for (size_t i = 0; i < n; i++) if (!p.s[i].line) { Seg &s = p.s[i]; i32 h = p.at + 2 * n + 4 * i; P2 ch = knot(p, i + 1) - knot(p, i); f64 L = max(hypot(ch.x, ch.y), .05); s.t1 += cl(x[h], .3); s.a1 = min(max(s.a1 + cl(x[h + 1], .3 * L), .02 * L), 1.5 * L); s.t2 += cl(x[h + 2], .3); s.a2 = min(max(s.a2 + cl(x[h + 3], .3 * L), .02 * L), 1.5 * L); }
    lock(p); }
}
static Seg seg_of(const Bez &b) { P2 u = b.p[1] - b.p[0], v = b.p[3] - b.p[2], ch = b.p[3] - b.p[0]; f64 t = angle(ch); return {false, dot(u, u) > 1e-12 ? angle(u) : t, max(hypot(u.x, u.y), 1e-3), dot(v, v) > 1e-12 ? angle(v) : t, max(hypot(v.x, v.y), 1e-3)}; }
static void from_bez(const vector<Bez> &b, Path &p) {
  p.k.clear(); p.s.clear(); p.round = 0; size_t n = b.size(); p.smooth.assign(n, 0); for (const Bez &z : b) { p.k.push_back(z.p[0]); P2 u = z.p[1] - z.p[0], v = z.p[3] - z.p[2]; Seg s = seg_of(z); s.line = dot(u, u) + dot(v, v) < 1e-12; p.s.push_back(s); }
  for (size_t i = p.closed ? 0 : 1; i < n; i++) { const Seg &a = p.s[(i + n - 1) % n], &c = p.s[i]; p.smooth[i] = !a.line && !c.line && fabs(wrap(c.t1 - a.t2)) < .05; }
}
// Straight pieces along a chain of points: neighbours merge, cheapest first, while one line still fits both.
struct Piece { int a, b; f64 sse; P2 c, d; };       // points a..b, their centre and direction
static vector<Piece> straights(const vector<P2> &P, bool closed, f64 sd, int least = 3) {
  int n = P.size() - 1; vector<f64> S((size_t)(2 * n + 2) * 5); for (int i = 0; i <= 2 * n; i++) { P2 q = P[i % n == 0 && i == n && !closed ? n : i % n] - P[0]; if (!closed && i <= n) q = P[i] - P[0]; f64 *a = &S[(size_t)i * 5]; f64 v[5] = {q.x, q.y, q.x * q.x, q.x * q.y, q.y * q.y}; for (int k = 0; k < 5; k++) a[5 + k] = a[k] + v[k]; }
  auto fit = [&](int a, int b) { Piece p{a, b, 0, {0, 0}, {1, 0}}; f64 m = b - a + 1, v[5]; for (int k = 0; k < 5; k++) v[k] = (S[(size_t)(b + 1) * 5 + k] - S[(size_t)a * 5 + k]) / m; f64 xx = v[2] - v[0] * v[0], xy = v[3] - v[0] * v[1], yy = v[4] - v[1] * v[1], th = .5 * atan2(2 * xy, xx - yy); p.c = P2{v[0], v[1]} + P[0]; p.d = polar(th);
    P2 ch = P[b % n == 0 && b == n && !closed ? n : (closed ? b % n : b)] - P[closed ? a % n : a]; if (dot(ch, p.d) < 0) p.d = p.d * -1.; f64 tr = (xx + yy) / 2; p.sse = max(0., tr - sqrt(max(0., (xx - yy) * (xx - yy) / 4 + xy * xy))) * m; return p; };
  f64 len = 0; for (int i = 0; i < n; i++) len += hypot(P[i + 1].x - P[i].x, P[i + 1].y - P[i].y); f64 st = len / n, stop = 8 * sd * sd / st;
  vector<Piece> q; for (int i = 0; i < n; i++) q.push_back(fit(i, i + 1)); int m = q.size(); vector<int> nx(m), pv(m), ver(m); for (int i = 0; i < m; i++) { nx[i] = i + 1 < m ? i + 1 : closed ? 0 : -1; pv[i] = i ? i - 1 : closed ? m - 1 : -1; }
  struct H { f64 c; int i, vi, vj; bool operator<(const H &o) const { return c > o.c; } }; vector<H> h; auto push = [&](int i) { int j = nx[i]; if (j < 0 || j == i) return; int b = q[j].b; if (b <= q[i].a) b += n; if (b - q[i].a > n) return; Piece u = fit(q[i].a, b); f64 c = u.sse - q[i].sse - q[j].sse; if (c < stop) { h.push_back({c, i, ver[i], ver[j]}); std::push_heap(h.begin(), h.end()); } };
  for (int i = 0; i < m; i++) push(i); int left = m;
  while (h.size() && left > (closed ? least : 1)) { std::pop_heap(h.begin(), h.end()); H t = h.back(); h.pop_back(); int i = t.i, j = ver[i] < 0 ? -1 : nx[i]; if (j < 0 || ver[i] != t.vi || ver[j] != t.vj) continue; int b = q[j].b; if (b <= q[i].a) b += n; q[i] = fit(q[i].a, b); ver[j] = -1; ver[i] += 1 << 1; nx[i] = nx[j]; if (nx[i] >= 0) pv[nx[i]] = i; left--; push(i); if (pv[i] >= 0) push(pv[i]); }
  vector<Piece> o; int s0 = 0; while (ver[s0] < 0) s0++; for (int i = s0, c = 0; i >= 0 && c < left; i = nx[i], c++) o.push_back(q[i]); return o;
}
static bool cross_at(const Piece &a, const Piece &b, P2 near, f64 reach, P2 &o) { f64 d = a.d.x * b.d.y - a.d.y * b.d.x; if (fabs(d) < .08) return false; P2 w = b.c - a.c; f64 t = (w.x * b.d.y - w.y * b.d.x) / d; o = a.c + a.d * t; return hypot(o.x - near.x, o.y - near.y) < reach; }
// A simpler version of an outline. kind 0-2: straight lines, from strict to loose; 3-5: the same, but curves where the
// pieces are short; 6-7: fewer curves; 8: circle; 9: ellipse; 10-11: four or three sides, for small shapes.
static bool propose(const Path &cur, int kind, Path &o) {
  if (cur.border) return false; o = cur; vector<Bez> bz; to_bez(cur, bz); vector<P2> fine; if (bz.empty()) return false; fine.push_back(bz[0].p[0]); for (Bez &b : bz) { P2 z = b.p[3] - b.p[0]; int m = max(8, (int)(hypot(z.x, z.y) * 2)); for (int i = 1; i <= m; i++) { f64 t = (f64)i / m, u = 1 - t; fine.push_back(b.p[0] * (u * u * u) + b.p[1] * (3 * t * u * u) + b.p[2] * (3 * t * t * u) + b.p[3] * (t * t * t)); } }
  f64 L = 0; for (size_t i = 1; i < fine.size(); i++) L += hypot(fine[i].x - fine[i - 1].x, fine[i].y - fine[i - 1].y); if (L < 2) return false;
  if (kind == 8 || kind == 9) { if (!cur.closed) return false; f64 A = 0, cx = 0, cy = 0; P2 z = fine[0]; for (size_t i = 0; i + 1 < fine.size(); i++) { P2 a = fine[i] - z, b = fine[i + 1] - z; f64 c = a.x * b.y - a.y * b.x; A += c / 2; cx += (a.x + b.x) * c / 6; cy += (a.y + b.y) * c / 6; } if (fabs(A) < 1) return false; cx /= A; cy /= A; f64 xx = 0, xy = 0, yy = 0;
    for (size_t i = 0; i + 1 < fine.size(); i++) { P2 a = fine[i] - z - P2{cx, cy}, b = fine[i + 1] - z - P2{cx, cy}; f64 c = a.x * b.y - a.y * b.x; xx += c * (a.x * a.x + a.x * b.x + b.x * b.x) / 12; yy += c * (a.y * a.y + a.y * b.y + b.y * b.y) / 12; xy += c * (a.x * b.y + 2 * a.x * a.y + 2 * b.x * b.y + b.x * a.y) / 24; }
    xx /= A; xy /= A; yy /= A; f64 sg = A < 0 ? -1 : 1, tr = (xx + yy) / 2, df = sqrt(max(0., (xx - yy) * (xx - yy) / 4 + xy * xy)), r = sqrt(fabs(A) / M_PI); o.k.clear(); o.s.clear(); o.smooth.clear(); o.round = kind == 8 ? 1 : 2; f64 e[5] = {cx + z.x, cy + z.y, r, sg * r, 0}; if (kind == 9) { e[2] = 2 * sqrt(tr + df); e[3] = sg * 2 * sqrt(max(tr - df, .01)); e[4] = .5 * atan2(2 * xy, xx - yy); } memcpy(o.el, e, sizeof e); return true; }
  if (cur.round || (kind >= 10 && (!cur.closed || L > 60))) return false;
  int n = min(max((int)lround(L / min(max(L / 64, .25), 1.)), 4), 20000); vector<P2> P(1, fine[0]); { f64 at = 0; size_t j = 1; for (int i = 1; i < n; i++) { f64 want = L * i / n; for (;;) { f64 d = hypot(fine[j].x - fine[j - 1].x, fine[j].y - fine[j - 1].y); if (at + d >= want || j + 1 >= fine.size()) { f64 t = d > 0 ? (want - at) / d : 0; P.push_back(fine[j - 1] + (fine[j] - fine[j - 1]) * min(t, 1.)); break; } at += d; j++; } } P.push_back(fine.back()); }
  f64 st = L / n; auto near = [&](int i) { return P[cur.closed ? i % n : i]; };
  vector<Piece> q = straights(P, cur.closed, kind >= 10 ? 1e3 : kind >= 6 ? .1 : kind % 3 == 0 ? .1 : kind % 3 == 1 ? .25 : .5, kind == 10 ? 4 : 3); int m = q.size(); vector<uint8_t> line(m, kind < 3 || kind >= 10); auto turn = [&](int i) { return fabs(wrap(angle(q[(i + 1) % m].d) - angle(q[i].d))); };
  if (kind >= 3 && kind < 10) for (int i = 0; i < m; i++) { f64 li = q[i].b - q[i].a, a = 1e9, b = 1e9; if (i || cur.closed) a = q[(i + m - 1) % m].b - q[(i + m - 1) % m].a; if (i + 1 < m || cur.closed) b = q[(i + 1) % m].b - q[(i + 1) % m].a; bool ca = (i || cur.closed) && turn((i + m - 1) % m) > .6, cb = (i + 1 < m || cur.closed) && turn(i) > .6; line[i] = kind < 6 && li * st > 3 && (li > 2.5 * min(a, b) || (ca && cb) || ((ca || cb) && li > 1.5 * min(a, b)) || (a > 1e8 && b > 1e8)); }
  // knots sit where neighbouring pieces meet
  vector<P2> K0(m + 1); vector<uint8_t> corner(m + 1, 0); for (int i = 0; i <= m; i++) { if (!cur.closed && (i == 0 || i == m)) { K0[i] = i ? P[n] : P[0]; continue; } const Piece &a = q[(i + m - 1) % m], &b = q[i % m]; P2 z = near(b.a); corner[i] = turn((i + m - 1) % m) > (line[(i + m - 1) % m] && line[i % m] ? 0 : .6); P2 x; K0[i] = z; if ((line[(i + m - 1) % m] && line[i % m]) || corner[i]) if (cross_at(a, b, z, 3, x)) K0[i] = x; }
  o.k.clear(); o.s.clear(); o.smooth.clear(); auto add = [&](P2 k, Seg s, bool sm) { o.k.push_back(k); o.s.push_back(s); o.smooth.push_back(sm); };
  int s0 = 0; if (cur.closed) { while (s0 < m && !corner[s0] && !line[s0]) s0++; if (s0 == m) s0 = 0; }
  bool any_line = false; for (int c = 0; c < m;) { int i = (s0 + c) % m; if (line[i]) { P2 z = K0[i]; bool sm = !corner[i] && (c || cur.closed) && !line[(i + m - 1) % m]; add(z, {true, 0, 0, 0, 0}, sm); any_line = true; c++; continue; }
    int e = c; vector<P2> run; do { const Piece &u = q[(s0 + e) % m]; for (int j = u.a; j < u.b; j++) run.push_back(near(j)); e++; } while (e < m && !line[(s0 + e) % m] && !corner[(s0 + e) % m]); int l = (s0 + e - 1) % m; run.push_back(near(q[l].b)); run[0] = K0[i]; run.back() = K0[l + 1]; if (cur.closed && l + 1 == m) run.back() = K0[0]; if (run.size() < 2) { c = e; continue; }
    bool js = (c || cur.closed) && !corner[i], je = !corner[(l + 1) % (cur.closed ? m : m + 1)] && (cur.closed || l + 1 < m); int r = run.size(); int pi = (i + m - 1) % m, ni = (l + 1) % m; bool whole = cur.closed && e - c == m && !corner[i];
    P2 t1 = js && line[pi] ? q[pi].d : whole ? unit(run[1] - run[r - 2]) : unit(run[min(2, r - 1)] - run[0]), t2 = je && line[ni] ? q[ni].d * -1. : whole ? t1 * -1. : unit(run[max(r - 3, 0)] - run[r - 1]); vector<Bez> bb; fit_smooth(run.data(), r, t1, t2, kind == 7 ? .4 : kind == 6 ? .2 : .12, bb);
    for (size_t j = 0; j < bb.size(); j++) add(bb[j].p[0], seg_of(bb[j]), j ? true : js && (line[pi] || whole)); c = e; }
  if (kind >= 3 && kind < 6 && !any_line) return false; if (!cur.closed && o.smooth.size()) o.smooth[0] = 0; if (cur.closed && o.s.size() < (any_line && (kind < 3 || kind >= 10) ? 3u : 1u)) return false; lock(o); return o.s.size() > 0;
}
static vector<i32> seen; static i32 mark;
static void around(const Drawing &d, const vector<size_t> &from, size_t q, vector<i32> &o) {   // adds the pixels near outline q
  for (size_t i = from[q]; i < from[q + 1]; i++) { const Edge &e = d.e[i]; walk(d.v[e.i], d.v[e.j], [&](f64, f64, f64, int px, int py) { for (int y = max(0, py - 1); y <= min(H - 1, py + 1); y++) for (int x = max(0, px - 1); x <= min(W - 1, px + 1); x++) { i32 p = y * W + x; if (seen[p] != mark) { seen[p] = mark; o.push_back(p); } } }); } }
static vector<size_t> starts(const Drawing &d, size_t n); static vector<f64> uneven;
static void listen_beside(const Drawing &d, size_t n) {
  vector<uint8_t> busy((size_t)W * H); for (const Edge &e : d.e) walk(d.v[e.i], d.v[e.j], [&](f64, f64, f64, int px, int py) { for (int y = max(0, py - 1); y <= min(H - 1, py + 1); y++) for (int x = max(0, px - 1); x <= min(W - 1, px + 1); x++) busy[(size_t)y * W + x] = 1; });
  uneven.assign(n, 0); auto f = starts(d, n); vector<f64> s; for (size_t q = 0; q < n; q++) { s.clear(); size_t all = 0; for (size_t i = f[q]; i < f[q + 1]; i++) { P2 a = d.v[d.e[i].i], b = d.v[d.e[i].j], m = (a + b) * .5, u = unit(b - a); for (int side = -1; side < 2; side += 2) { all++; int x = (int)fl(m.x - side * 3.5 * u.y), y = (int)fl(m.y + side * 3.5 * u.x); if (x < 0 || y < 0 || x >= W || y >= H || busy[(size_t)y * W + x]) continue; const f32 *p = &res[((size_t)y * W + x) * 3], *t = &target[((size_t)y * W + x) * 3]; f64 off = 0, wide = 0; for (int c = 0; c < 3; c++) { off += p[c] * p[c]; f32 lo = t[c], hi = t[c]; for (int v = max(-y, -1); v <= min(H - 1 - y, 1); v++) for (int u = max(-x, -1); u <= min(W - 1 - x, 1); u++) { f32 k = t[(v * W + u) * 3 + c]; lo = min(lo, k); hi = max(hi, k); } wide += (hi - lo) * (hi - lo); }
        s.push_back(min(off, 16 * wide)); } }    // a wrong colour is not unevenness: the picture itself has to vary here
    if (s.size() * 4 < all || s.size() < 4) continue; std::nth_element(s.begin(), s.begin() + s.size() / 2, s.end()); uneven[q] = s[s.size() / 2]; }
}
static vector<size_t> starts(const Drawing &d, size_t n) { vector<size_t> f(n + 1); size_t j = 0; for (size_t q = 0; q <= n; q++) { while (j < d.at.size() && d.at[j].path < (i32)q) j++; f[q] = j; } return f; }
static f64 energy(const vector<i32> &px, const vector<f32> &r) { f64 s = 0; for (i32 p : px) for (int c = 0; c < 3; c++) s += (f64)r[(size_t)p * 3 + c] * r[(size_t)p * 3 + c]; return s; }
// Bayesian information criterion, in squared colour levels. The noise is the picture's own: measured before any outline
// was drawn, and never by how badly an outline fits, or a bad outline would excuse a worse one.
// In a gradient or a texture it includes how uneven the picture is just beside this very outline, clear of every edge.
static f64 noise_at(size_t q) { i32 l = arcs[q].l, r = arcs[q].r; f64 d = 0; for (int c = 0; c < 3; c++) { f64 t = C[(size_t)l * 3 + c] - C[(size_t)r * 3 + c]; d += t * t; } return 1 + d * hiss * hiss + uneven[q]; }
static f64 bic(f64 e, size_t n, int k, f64 noise2) { return e / noise2 + k * log((f64)n); }
// Outlines may touch but never cross: an SVG cannot fill what lies between crossed borders. Marks every outline that does.
static bool crossings(const vector<Path> &ps, Drawing &d, vector<uint8_t> &bad) {
  draw(ps, d); bad.assign(ps.size(), 0); vector<std::pair<i32, i32>> cell; for (size_t i = 0; i < d.e.size(); i++) if (d.e[i].l >= 0 && d.e[i].r >= 0) { i32 last = -1; walk(d.v[d.e[i].i], d.v[d.e[i].j], [&](f64, f64, f64, int px, int py) { i32 c = min(max(py, 0), H - 1) * W + min(max(px, 0), W - 1); if (c != last) cell.push_back({c, (i32)i}); last = c; }); }
  std::sort(cell.begin(), cell.end()); bool any = false; auto side = [](P2 a, P2 b, P2 c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); };
  for (size_t a = 0; a < cell.size(); a++) for (size_t b = a + 1; b < cell.size() && cell[b].first == cell[a].first; b++) { i32 i = cell[a].second, j = cell[b].second; const Edge &e = d.e[i], &f = d.e[j]; P2 p = d.v[e.i], q = d.v[e.j], u = d.v[f.i], v = d.v[f.j];
      const f64 z = 1e-9; f64 s1 = side(p, q, u), s2 = side(p, q, v), s3 = side(u, v, p), s4 = side(u, v, q); if (((s1 > z && s2 < -z) || (s1 < -z && s2 > z)) && ((s3 > z && s4 < -z) || (s3 < -z && s4 > z))) bad[d.at[i].path] = bad[d.at[j].path] = any = true; }
  return any;
}
// Takes back whatever made outlines cross that did not cross before.
static bool untangle(vector<Path> &now, const vector<Path> &was, const vector<P2> &nwas, const vector<uint8_t> &before) {
  Drawing d; vector<uint8_t> bad; bool did = false; for (int it = 0; it < 6 && crossings(now, d, bad); it++) { bool any = false; vector<uint8_t> node(nodes.size());
    for (size_t q = 0; q < now.size(); q++) if (bad[q] && !before[q]) { any = did = true; now[q] = was[q]; if (!now[q].closed) node[now[q].n0] = node[now[q].n1] = 1; } if (!any) break;
    for (size_t i = 0; i < nodes.size(); i++) if (node[i]) nodes[i] = nwas[i]; if (it >= 2) for (Path &p : now) if (!p.closed && (node[p.n0] || node[p.n1])) p = was[&p - &now[0]]; for (Path &p : now) lock(p); }
  return did;
}
static void polish(vector<Path> &cur) {
  size_t n = cur.size(); Drawing d, t; seen.assign((size_t)W * H, 0); mark = 0; auto look = [&](const vector<Path> &p, Drawing &q) { draw(p, q); rasterize(q.v, q.e); residual(); };
  vector<uint8_t> before; Drawing d0;
  // Moves outlines towards their pixels. Whatever does not end up closer goes back.
  auto settle = [&](vector<Path> &p, Drawing &q, int its) { vector<Path> was = p; vector<P2> nwas = nodes; look(p, d0); vector<f32> old = res; for (int i = 0; i < its; i++) { look(p, q); if (i % 3 == 0) { update_colors(q.v, q.e); rasterize(q.v, q.e); residual(); } adjoint(); step(p, q); }
    for (int again = 0; again < 3; again++) { look(p, q); auto f0 = starts(d0, n), f1 = starts(q, n); vector<uint8_t> node(nodes.size()); bool any = false; vector<i32> px;
      for (size_t k = 0; k < n; k++) { if (p[k].border) continue; px.clear(); mark++; around(d0, f0, k, px); around(q, f1, k, px); if (energy(px, res) <= energy(px, old) * 1.0001 + 1) continue; any = true; p[k] = was[k]; if (!p[k].closed) node[p[k].n0] = node[p[k].n1] = 1; }
      if (!any) break; for (size_t k = 0; k < nodes.size(); k++) if (node[k]) nodes[k] = nwas[k]; for (Path &k : p) lock(k); }
    untangle(p, was, nwas, before); };
  look(cur, d); relight(d); rasterize(d.v, d.e); residual(); for (int i = 0; i < 3; i++) { update_colors(d.v, d.e); rasterize(d.v, d.e); residual(); } estimate_psf(d.v, d.e, true); rasterize(d.v, d.e); residual(); listen_beside(d, n);
  crossings(cur, d, before); settle(cur, d, 5); look(cur, d); estimate_psf(d.v, d.e, false); relight(d);
  // a photo has thousands of outlines and few true shapes, so there the list is short
  static const vector<int> ART = {8, 9, 10, 11, 0, 1, 2, 3, 4, 5, 6, 7}, PHOTO = {8, 9, 1, 4, 7}; const vector<int> &ORDER = is_photo ? PHOTO : ART; const int kinds = ORDER.size(); vector<P2> hold; vector<int> size(n), wish(n), turn(n) /* how far each outline is through its list */; for (size_t q = 0; q < n; q++) size[q] = params(cur[q]); const vector<Path> base = cur; vector<f64> cost(n, 1e300), least(n, 0);
  bool stale = false; for (int round = 0; round < kinds; round++) { progress(3, .1 + .8 * round / kinds); if (!round || stale) look(cur, d); stale = false; vector<f32> old = res; vector<Path> trial = cur;  vector<uint8_t> tried(n); bool any = false; for (size_t q = 0; q < n; q++) { Path o; while (turn[q] < kinds) { int kind = ORDER[turn[q]++]; if (!propose(base[q], kind, o)) continue; wish[q] = params(o); if (wish[q] * least[q] >= cost[q] || (is_photo && wish[q] >= size[q])) continue; trial[q] = std::move(o); tried[q] = any = true; break; } } if (!any) break;
    hold = nodes; auto move = [&](vector<Path> &p, Drawing &q, int its) { for (int i = 0; i < its; i++) { look(p, q); if (i % 2 == 1) { update_colors(q.v, q.e); rasterize(q.v, q.e); residual(); } adjoint(); step(p, q, &tried); nodes = hold; for (size_t z = 0; z < n; z++) if (tried[z] && p[z].s.size()) lock(p[z]); } };
    vector<f64> C1 = C; auto inner = [&](size_t q) { i32 l = arcs[q].l, r = arcs[q].r; return areas[l] < areas[r] ? l : r; }; auto lend = [&](vector<f64> &to, const vector<f64> &from, size_t q) { memcpy(&to[(size_t)inner(q) * 3], &from[(size_t)inner(q) * 3], 24); };
    for (size_t q = 0; q < n; q++) if (tried[q] && areas[inner(q)] < 16) lend(C, seenc, q); vector<f64> A1 = areas; move(trial, t, 3); for (size_t q = 0; q < n; q++) if (!tried[q]) trial[q] = cur[q]; look(trial, t); auto f0 = starts(d, n), f1 = starts(t, n); vector<i32> px; vector<f64> was(n); vector<uint8_t> took(n); vector<vector<i32>> bands(n);
    for (size_t q = 0; q < n; q++) { if (!tried[q]) continue; px.clear(); mark++; around(d, f0, q, px); around(t, f1, q, px); if (px.empty()) continue; f64 s2 = noise_at(q), a = bic(energy(px, old), px.size(), size[q], s2), b = bic(energy(px, res), px.size(), wish[q], s2); cost[q] = min(a, b); least[q] = log((f64)px.size()); if (b < a) { took[q] = 1; was[q] = a; bands[q] = px; } }
    vector<Path> next = cur; areas = A1; std::swap(C, C1); for (size_t q = 0; q < n; q++) if (took[q]) lend(C, C1, q); for (size_t q = 0; q < n; q++) if (took[q]) next[q] = trial[q]; for (int again = 0; again < 3; again++) { look(next, t); bool bad = false; for (size_t q = 0; q < n; q++) if (took[q] && bic(energy(bands[q], res), bands[q].size(), wish[q], noise_at(q)) >= was[q]) { next[q] = cur[q]; took[q] = 0; bad = true; } if (!bad) break; } if (untangle(next, cur, nodes, before)) stale = true; else std::swap(d, t);
    for (size_t q = 0; q < n; q++) { if (took[q]) { size[q] = wish[q]; } } cur.swap(next); }
  look(cur, d); relight(d); settle(cur, d, 2); look(cur, d); for (int i = 0; i < 4; i++) { update_colors(d.v, d.e); rasterize(d.v, d.e); residual(); }
}

// ------------------------------------------------------------------- 6. SVG
static const int FINE = 100; struct Q2 { i32 x, y; };   // hundredths of a pixel
static void num(std::string &o, i32 v, bool first) { if (v < 0) { o += '-'; v = -v; } else if (!first) o += ' '; if (v >= FINE || v == 0) o += std::to_string(v / FINE); if (v % FINE) { o += '.'; o += char('0' + v / 10 % 10); if (v % 10) o += char('0' + v % 10); } }
static void hex(std::string &o, const int *c) { char b[8]; snprintf(b, 8, "#%02x%02x%02x", c[0], c[1], c[2]); if (b[1] == b[2] && b[3] == b[4] && b[5] == b[6]) { b[2] = b[3]; b[3] = b[5]; b[4] = 0; } o += b; }
static void put_seg(std::string &o, Q2 a, Q2 b, Q2 c, Q2 e) { f64 dx = e.x - a.x, dy = e.y - a.y, n = hypot(dx, dy); f64 dev = n == 0 ? 0 : max(fabs(dx * (b.y - a.y) - dy * (b.x - a.x)), fabs(dx * (c.y - a.y) - dy * (c.x - a.x))) / n;
  if (n > 0 && dev < 2) { o += 'l'; num(o, e.x - a.x, true); num(o, e.y - a.y, false); } else if (n > 0 || b.x != a.x || b.y != a.y) { o += 'c'; num(o, b.x - a.x, true); num(o, b.y - a.y, false); num(o, c.x - a.x, false); num(o, c.y - a.y, false); num(o, e.x - a.x, false); num(o, e.y - a.y, false); } }
// With a palette, shapes are written colour by colour, each colour in a group of its own.
static void write_svg(const vector<Shade> &sh, int w0, int h0, const vector<uint8_t> &hidden) {
  size_t A = arcs.size(); vector<vector<Q2>> Q(A); vector<std::string> fwd(A); vector<vector<std::pair<i32, bool>>> inc(K);
  for (size_t i = 0; i < A; i++) { for (Bez &b : curves[i]) { for (P2 p : b.p) Q[i].push_back({(i32)lround(p.x * FINE), (i32)lround(p.y * FINE)}); size_t n = Q[i].size(); put_seg(fwd[i], Q[i][n - 4], Q[i][n - 3], Q[i][n - 2], Q[i][n - 1]); } if (arcs[i].r >= 0) inc[arcs[i].r].push_back({(i32)i, false}); if (arcs[i].l >= 0) inc[arcs[i].l].push_back({(i32)i, true}); }
  vector<i32> ord(K), rank(K); for (i32 i = 0; i < K; i++) ord[i] = i; vector<f64> total(inks.size() + 1); if (inks.size()) for (i32 i = 0; i < K; i++) total[own[i]] += areas[i];
  std::stable_sort(ord.begin(), ord.end(), [&](i32 a, i32 b) { if (inks.size() && own[a] != own[b]) return total[own[a]] != total[own[b]] ? total[own[a]] > total[own[b]] : own[a] < own[b]; return areas[a] > areas[b]; }); for (i32 i = 0; i < K; i++) rank[ord[i]] = i;
  std::string defs, under, body, d, col; auto key = [](Q2 q) { return (int64_t)q.x << 32 | (uint32_t)q.y; }; char buf[400]; int group = -1;
  auto seen = [&](i32 r) { return (inks.empty() ? 1. : own[r] < inks.size() ? inks[own[r]].alpha / 255. : 0.) * (sh[r].on || opacity.empty() ? 1. : opacity[r]); }; auto solid = [&](i32 r) { return seen(r) == 1 && (!sh[r].on || (sh[r].oa == 1 && sh[r].ob == 1)); };
  for (i32 r : ord) { if (hidden.size() && hidden[r]) continue; if (inks.size() && own[r] != group) { body += group < 0 ? "<g>\n" : "</g>\n<g>\n"; group = own[r]; } auto &I = inc[r]; std::unordered_map<int64_t, vector<int>> at; for (int i = 0; i < (int)I.size(); i++) at[key(I[i].second ? Q[I[i].first].back() : Q[I[i].first][0])].push_back(i);
    d.clear(); vector<uint8_t> used(I.size());
    for (size_t s = 0; s < I.size(); s++) { if (used[s]) continue; Q2 st = I[s].second ? Q[I[s].first].back() : Q[I[s].first][0], cur = st; int nx = s; d += 'M'; num(d, st.x, true); num(d, st.y, false);
      while (nx >= 0) { used[nx] = 1; auto &q = Q[I[nx].first]; if (I[nx].second) { for (int j = (int)q.size() - 4; j >= 0; j -= 4) put_seg(d, q[j + 3], q[j + 2], q[j + 1], q[j]); cur = q[0]; } else { d += fwd[I[nx].first]; cur = q.back(); }
        if (cur.x == st.x && cur.y == st.y) break; nx = -1; auto f = at.find(key(cur)); if (f != at.end()) { auto &v = f->second; while (v.size() && used[v.back()]) v.pop_back(); if (v.size()) nx = v.back(); } }
      d += 'z'; }
    col.clear(); if (sh[r].on) { const Shade &s = sh[r]; std::string a, b; auto faint = [](f64 o) { char t[40] = ""; if (o < 1) snprintf(t, 40, " stop-opacity=\"%.3g\"", o); return std::string(t); }; hex(a, s.a); hex(b, s.b); snprintf(buf, 400, "<linearGradient id=\"g%d\" x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" gradientUnits=\"userSpaceOnUse\"><stop stop-color=\"%s\"%s/><stop offset=\"1\" stop-color=\"%s\"%s/></linearGradient>\n", r, s.x0, s.y0, s.x1, s.y1, a.c_str(), faint(s.oa).c_str(), b.c_str(), faint(s.ob).c_str()); defs += buf; col = "url(#g" + std::to_string(r) + ")"; }
    else { int c[3]; for (int i = 0; i < 3; i++) c[i] = lround(C[(size_t)r * 3 + i]); hex(col, c); }
    body += "<path fill=\"" + col + "\" d=\"" + d + "\""; if (seen(r) < 1) { snprintf(buf, 400, " fill-opacity=\"%.3g\"", seen(r)); body += buf; } body += "/>\n"; d.clear();
    for (auto &p : I) { Arc &a = arcs[p.first]; if (a.l < 0 || a.r < 0) continue; i32 o = p.second ? a.r : a.l; if (rank[o] <= rank[r] || (hidden.size() && hidden[o]) || !solid(r) || !solid(o)) continue; d += 'M'; num(d, Q[p.first][0].x, true); num(d, Q[p.first][0].y, false); d += fwd[p.first]; }
    if (d.size()) under += "<path stroke=\"" + col + "\" d=\"" + d + "\"/>\n"; }
  snprintf(buf, 400, "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %d %d\" width=\"%d\" height=\"%d\" preserveAspectRatio=\"none\">\n<defs>\n", W, H, w0, h0); svg = buf; svg.reserve(svg.size() + defs.size() + under.size() + body.size() + 200); svg += defs; snprintf(buf, 400, "</defs>\n<g fill=\"none\" stroke-width=\"%.3g\">\n", 1.5 * max(1., (f64)W / w0)); svg += buf; svg += under; svg += "</g>\n"; svg += body; if (group >= 0) svg += "</g>\n"; svg += "</svg>\n";
}

// ------------------------------------------------------------------- driver
static vector<uint8_t> input, palette; static vector<i32> base;   // base: labels of the unlimited segmentation
EXPORT("input_ptr") uint8_t *input_ptr(int bytes) { input.assign(bytes, 0); return input.data(); }
// Optional inputs, set before run(): RGBA palette entries, and labels saved from an
// earlier run on the same picture and settings, which skip the search for shapes.
EXPORT("palette_ptr") uint8_t *palette_ptr(int colors) { palette.assign((size_t)min(max(colors, 0), 64) * 4, 0); return palette.data(); }
EXPORT("labels_ptr") i32 *labels_ptr(int count) { base.assign(count, 0); return base.data(); }
EXPORT("labels") i32 *labels() { return base.data(); }
EXPORT("labels_len") int labels_len() { return base.size(); }
EXPORT("svg_ptr") const char *svg_ptr() { return svg.data(); }
EXPORT("svg_len") int svg_len() { return svg.size(); }
EXPORT("run") int run(int w, int h, f64 detail, f64 max_pixels, int photo) {
  init_tables(); progress(0, 0); size_t N = (size_t)w * h; f64 room = max_pixels / N, z = room >= 4 ? 2 : room >= .8 ? 1 : sqrt(room);   // whole numbers, so that equal shapes come out equal
  W = max(1, (int)lround(w * z)); H = max(1, (int)lround(h * z));
  vector<f32> px(N * 3), al; bool clear = false; for (size_t i = 0; i < N; i++) { for (int c = 0; c < 3; c++) px[i * 3 + c] = input[i * 4 + c]; clear |= input[i * 4 + 3] < 255; }
  f64 back[3] = {0, 0, 0}; vector<f32> al0;
  if (clear) { al.resize(N); size_t solid = 0; for (size_t i = 0; i < N; i++) { al[i] = input[i * 4 + 3] / 255.f; solid += al[i] > .5; }    // see-through areas get the primary colour least like the picture
    f64 far[8]; std::fill(far, far + 8, 1e300); size_t st = max<size_t>(1, solid / 5000), q = 0; for (size_t i = 0; i < N; i++) if (al[i] > .5 && q++ % st == 0) for (int k = 0; k < 8; k++) { f64 d = 0; for (int c = 0; c < 3; c++) { f64 t = px[i * 3 + c] - (k >> (2 - c) & 1) * 255.; d += t * t; } far[k] = min(far[k], d); }
    int k = solid ? std::max_element(far, far + 8) - far : 0; for (int c = 0; c < 3; c++) back[c] = (k >> (2 - c) & 1) * 255.; al0 = al; for (size_t i = 0; i < N; i++) for (int c = 0; c < 3; c++) px[i * 3 + c] = px[i * 3 + c] * al[i] + (k >> (2 - c) & 1) * 255.f * (1 - al[i]); al = resize(al, w, h, 1, W, H); }
  vector<uint8_t>().swap(input); rgb = resize(px, w, h, 3, W, H); if (z >= 1) target = px; vector<f32>().swap(px); for (f32 &v : rgb) v = min(max(v, 0.f), 255.f);
  size_t M = (size_t)W * H; img.resize(M * 3); for (size_t i = 0; i < M; i++) to_lab(rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2], &img[i * 3]);
  bool big = z > 1.5; REACH = big ? 2 : 1; NEAR = big ? 4 : 2;   // the same in the original's pixels, enlarged or not
  f64 lam = PRICE * z / (detail * detail); listen(z, photo);
  if (base.size() == M) { lab = base; K = 1 + *std::max_element(lab.begin(), lab.end()); } else { segment(lam); base = lab; }
  vector<uint8_t> hidden; if (clear) { vector<f64> a(K), c(K); for (size_t i = 0; i < M; i++) { a[lab[i]] += al[i]; c[lab[i]]++; } hidden.resize(K); for (i32 i = 0; i < K; i++) { a[i] /= max(c[i], 1.); hidden[i] = a[i] < (palette.size() ? .1 : UNSEEN); }
    // a palette is matched against the colours themselves, not their mix with the backdrop
    if (palette.size()) for (size_t i = 0; i < M; i++) if (a[lab[i]] < .99 && al[i] > .05) { f32 q[3]; for (int c = 0; c < 3; c++) q[c] = min(max((rgb[i * 3 + c] - (1 - al[i]) * back[c]) / al[i], 0.), 255.); to_lab(q[0], q[1], q[2], &img[i * 3]); } }
  inks.clear(); for (size_t i = 0; i < palette.size(); i += 4) { Ink k; for (int c = 0; c < 3; c++) k.rgb[c] = palette[i + c]; to_lab(k.rgb[0], k.rgb[1], k.rgb[2], k.lab); k.alpha = palette[i + 3]; inks.push_back(k); }
  if (inks.size()) { progress(4, 0); limit_colors(lam, hidden); hidden.assign(K, 0); for (i32 i = 0; i < K; i++) hidden[i] = own[i] == inks.size() || !inks[own[i]].alpha; }
  vector<f32>().swap(img); progress(2, 0);
  planar_map(); Stat s = stats(rgb); C.assign(s.m.begin(), s.m.end()); seenc.clear();
  R.resize(M * 3); res.resize(M * 3); psf = 0; optimize(ITERS); progress(3, 0);
  // How see-through every region is, and for a gradient, how see-through at either end.
  vector<f64> A0; if (clear) { vector<f64> n(K); A0.assign(K, 0); for (size_t i = 0; i < M; i++) { A0[lab[i]] += al[i]; n[lab[i]]++; } for (i32 i = 0; i < K; i++) A0[i] /= max(n[i], 1.); }
  fit_curves(TOL * z); vector<Shade> sh = inks.size() ? vector<Shade>(K) : fit_shading();
  if (clear) { struct F { f64 n = 0, t = 0, a = 0, tt = 0, ta = 0; }; vector<F> f(K); for (int y = 1; y + 1 < H; y++) for (int x = 1; x + 1 < W; x++) { size_t p = (size_t)y * W + x; i32 i = lab[p]; if (!sh[i].on || lab[p - 1] != i || lab[p + 1] != i || lab[p - W] != i || lab[p + W] != i) continue; Shade &q = sh[i]; f64 dx = q.x1 - q.x0, dy = q.y1 - q.y0, t = ((x + .5 - q.x0) * dx + (y + .5 - q.y0) * dy) / (dx * dx + dy * dy); F &g = f[i]; g.n++; g.t += t; g.a += al[p]; g.tt += t * t; g.ta += t * al[p]; }
    for (i32 i = 0; i < K; i++) if (sh[i].on) { F &g = f[i]; f64 d = g.n * g.tt - g.t * g.t, k = d > 1e-9 ? (g.n * g.ta - g.t * g.a) / d : 0, a = g.n ? (g.a - k * g.t) / g.n : 1; sh[i].oa = min(max(a, 0.), 1.); sh[i].ob = min(max(a + k, 0.), 1.); } }
  if (z < 1) { target = rgb; w = W; h = H; al0 = al; }
  vector<f64> look((size_t)K * 3); { vector<f64> n(K); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { i32 i = lab[(size_t)y * W + x]; const f32 *o = &target[((size_t)(y * h / H) * w + x * w / W) * 3]; n[i]++; for (int c = 0; c < 3; c++) look[(size_t)i * 3 + c] += o[c]; } for (i32 i = 0; i < K; i++) for (int c = 0; c < 3; c++) look[(size_t)i * 3 + c] /= max(n[i], 1.); }
  f64 kx = (f64)w / W, ky = (f64)h / H; auto fit = [&](P2 &p) { p.x *= kx; p.y *= ky; }; W = w; H = h; size_t small = (size_t)W * H * 3; R.resize(small); res.resize(small);
  slope.clear(); bool shaded = false; for (Shade &q : sh) if (q.on) { q.x0 *= kx; q.x1 *= kx; q.y0 *= ky; q.y1 *= ky; shaded = true; }
  if (shaded) { slope.assign((size_t)K * 9, 0); for (i32 i = 0; i < K; i++) if (sh[i].on) { Shade &q = sh[i]; f64 dx = q.x1 - q.x0, dy = q.y1 - q.y0, l = dx * dx + dy * dy; for (int c = 0; c < 3; c++) { f64 g = (q.b[c] - q.a[c]) / l, *o = &slope[(size_t)i * 9]; o[3 + c] = g * dx; o[6 + c] = g * dy; o[c] = q.a[c] - C[(size_t)i * 3 + c] - g * (q.x0 * dx + q.y0 * dy); } } }
  seenc = look; vector<f64> C0 = C; vector<Path> ps(arcs.size()); { std::unordered_map<i32, i32> id; vector<P2> f; nodes.clear(); auto node = [&](i32 v) { auto t = id.emplace(v, (i32)nodes.size()); if (t.second) { P2 p = V[v]; fit(p); nodes.push_back(p); f.push_back(fre[v]); } return t.first->second; };
    for (size_t q = 0; q < arcs.size(); q++) { Path &p = ps[q]; Arc &a = arcs[q]; p.closed = a.closed; p.border = a.l < 0 || a.r < 0; for (Bez &b : curves[q]) for (P2 &v : b.p) fit(v); p.n0 = p.n1 = -1; if (!a.closed) { p.n0 = node(a.v[0]); p.n1 = node(a.v.back()); } from_bez(curves[q], p); lock(p); } fre = f; }
  polish(ps); for (size_t q = 0; q < ps.size(); q++) to_bez(ps[q], curves[q]);
  for (i32 i = 0; i < K; i++) if (sh[i].on) for (int c = 0; c < 3; c++) { f64 m = C[(size_t)i * 3 + c] - C0[(size_t)i * 3 + c]; sh[i].a[c] = min(max((int)lround(sh[i].a[c] + m), 0), 255); sh[i].b[c] = min(max((int)lround(sh[i].b[c] + m), 0), 255); }
  opacity.clear(); if (clear) {                    // the same solve once more, for opacity; then take the backdrop out of the colours
    vector<f64> P = C; Drawing d; draw(ps, d); rgb.resize(small); for (size_t i = 0; i < al0.size(); i++) for (int c = 0; c < 3; c++) rgb[i * 3 + c] = al0[i] * 255; for (i32 i = 0; i < K; i++) for (int c = 0; c < 3; c++) C[(size_t)i * 3 + c] = A0[i] * 255; seenc = C;
    for (int i = 0; i < 8; i++) { rasterize(d.v, d.e); residual(); update_colors(d.v, d.e); } opacity.resize(K); for (i32 i = 0; i < K; i++) opacity[i] = C[(size_t)i * 3] / 255; C = P;
    for (i32 i = 0; i < K; i++) { f64 a = max(opacity[i], UNSEEN); opacity[i] = round(opacity[i] * 100) / 100; for (int c = 0; c < 3; c++) { f64 &v = C[(size_t)i * 3 + c]; v = min(max((v - (1 - a) * back[c]) / a, 0.), 255.); }
      if (sh[i].on) { Shade &q = sh[i];  for (int c = 0; c < 3; c++) { f64 u = q.a[c] - (1 - q.oa) * back[c], v = q.b[c] - (1 - q.ob) * back[c], m = (u * q.oa + v * q.ob) / max(q.oa * q.oa + q.ob * q.ob, 1e-6), l = .02;   // a faint end hardly shows its colour, so it leans on the other
        q.a[c] = min(max((int)lround((u + l * m) / (q.oa + l)), 0), 255); q.b[c] = min(max((int)lround((v + l * m) / (q.ob + l)), 0), 255); } q.oa = round(q.oa * 100) / 100; q.ob = round(q.ob * 100) / 100; } } }
  for (auto *v : {&R, &res}) vector<f32>().swap(*v); progress(3, .95);
  // Outlines were fitted with the picture's own colours, which keeps edges true; now paint with the palette's.
  if (inks.size()) for (i32 i = 0; i < K; i++) if (own[i] < inks.size()) for (int c = 0; c < 3; c++) C[(size_t)i * 3 + c] = inks[own[i]].rgb[c];
  write_svg(sh, w, h, hidden);
  for (auto *v : {&rgb, &loud}) vector<f32>().swap(*v); vector<i32>().swap(lab); int k = 0; for (i32 i = 0; i < K; i++) k += !(hidden.size() && hidden[i]); progress(3, 1); return k;
}
