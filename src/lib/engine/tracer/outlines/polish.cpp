#include "polish.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <numeric>
#include <optional>
#include <span>
#include <utility>

#include "joins.hpp"
#include "nudge.hpp"
#include "progress.hpp"
#include "proposals.hpp"

namespace {

using Pieces = Redraw::Pieces;

// Simplest first: an outline that was replaced only changes again for something even better.
const Proposal FOR_ARTWORK[] = {
    Round::Kind::Circle,
    Round::Kind::Ellipse,
    // Shapes so small that their corners are lost: any wobble will do, but four or three sides.
    Redraw{.pieces = Pieces::Lines, .wobble = 1e3, .fewest_pieces = 4, .longest = 60},
    Redraw{.pieces = Pieces::Lines, .wobble = 1e3, .fewest_pieces = 3, .longest = 60},
    Redraw{.pieces = Pieces::Lines, .wobble = .1},
    Redraw{.pieces = Pieces::Lines, .wobble = .25},
    Redraw{.pieces = Pieces::Lines, .wobble = .5},
    Redraw{.pieces = Pieces::Mixed, .wobble = .1},
    Redraw{.pieces = Pieces::Mixed, .wobble = .25},
    Redraw{.pieces = Pieces::Mixed, .wobble = .5},
    Redraw{.pieces = Pieces::Curves, .wobble = .1, .curve_tolerance = .2},
    Redraw{.pieces = Pieces::Curves, .wobble = .1, .curve_tolerance = .4},
};
// A photo has thousands of outlines and few true shapes, so there the list is short.
const Proposal FOR_PHOTO[] = {
    Round::Kind::Circle,
    Round::Kind::Ellipse,
    Redraw{.pieces = Pieces::Lines, .wobble = .25},
    Redraw{.pieces = Pieces::Mixed, .wobble = .25},
    Redraw{.pieces = Pieces::Curves, .wobble = .1, .curve_tolerance = .4},
};

constexpr f64 TINY_AREA = 16;    // pixels: a region whose color its pixels hardly show
constexpr f64 BESIDE = 3.5;      // pixels from an outline, clear of its own blur
constexpr int CLEAR_OF_EDGES = 1;
constexpr f64 MOST_UNEVEN = 16;  // times what the picture itself varies there
// How far a pixel on a clean edge is off, as a part of the edge's contrast. No renderer covers
// pixels exactly: Cairo and resvg are off by 2 to 4 percent, and browsers by more on curves.
constexpr f64 INEXACT_EDGE = .03;

using Pixels = std::vector<i32>;

f64 squared_sum(const Pixels &pixels, const std::vector<Rgb> &error) {
  f64 sum = 0;
  for (i32 p : pixels) {
    for (int c = 0; c < CHANNELS; c++) sum += static_cast<f64>(error[p][c]) * error[p][c];
  }
  return sum;
}

// The Bayesian information criterion: lower is better. Every parameter has to earn its place, and
// `noise` is the squared error a pixel is expected to have.
f64 information_cost(f64 error, std::size_t pixels, int parameters, f64 noise) {
  return error / noise + parameters * std::log(static_cast<f64>(pixels));
}

// Calls visit(x, y) for the pixel at the crossing and those next to it.
template <class Visit>
void each_pixel_around(Size size, Crossing at, int reach, Visit visit) {
  for (int y = std::max(0, at.row - reach); y <= std::min(size.height - 1, at.row + reach); y++) {
    for (int x = std::max(0, at.column - reach); x <= std::min(size.width - 1, at.column + reach);
         x++) {
      visit(x, y);
    }
  }
}

// Marks every outline that crosses another. They may touch, but an SVG cannot fill what lies
// between crossed borders.
Mask find_crossed(Size size, const Drawing &drawing, std::size_t outlines) {
  const auto &[points, edges] = drawing.mesh;
  std::vector<std::pair<i32, i32>> visits;  // pixel, edge
  for (std::size_t i = 0; i < edges.size(); i++) {
    if (edges[i].sides.is_frame()) continue;
    i32 last = -1;
    each_crossing(points[edges[i].from], points[edges[i].to], [&](Crossing at) {
      i32 pixel = static_cast<i32>(
          size.at(clamp(at.column, 0, size.width - 1), clamp(at.row, 0, size.height - 1)));
      if (pixel != last) visits.push_back({pixel, static_cast<i32>(i)});
      last = pixel;
    });
  }
  std::sort(visits.begin(), visits.end());

  auto side = [](Point a, Point b, Point c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
  };
  auto opposite = [](f64 a, f64 b) {
    constexpr f64 TOUCHING = 1e-9;
    return (a > TOUCHING && b < -TOUCHING) || (a < -TOUCHING && b > TOUCHING);
  };
  Mask crossed(outlines);
  for (std::size_t a = 0; a < visits.size(); a++) {
    for (std::size_t b = a + 1; b < visits.size() && visits[b].first == visits[a].first; b++) {
      i32 i = visits[a].second, j = visits[b].second;
      Point p = points[edges[i].from], q = points[edges[i].to];
      Point u = points[edges[j].from], v = points[edges[j].to];
      if (opposite(side(p, q, u), side(p, q, v)) && opposite(side(u, v, p), side(u, v, q))) {
        crossed[drawing.places[i].outline] = crossed[drawing.places[j].outline] = 1;
      }
    }
  }
  return crossed;
}

class Polisher {
 public:
  Polisher(Network &network, Rendering &rendering, const Slants &slants,
           const OutlineOptions &options)
      : network_(network),
        rendering_(rendering),
        picture_(std::move(rendering.wanted)),
        slants_(slants),
        options_(options),
        count_(network.outlines.size()),
        last_seen_(rendering.size().pixels()) {}

  void run() {
    {
      Drawing drawing = draw_now();
      remove_shading(drawing);
      rendering_.compare(drawing.mesh);
      for (int i = 0; i < 3; i++) rendering_.improve_and_compare(drawing.mesh);
      rendering_.estimate_blur(drawing.mesh, BlurSearch::Everywhere);
      rendering_.compare(drawing.mesh);
      uneven_ = measure_unevenness(drawing);
      crossed_at_first_ = find_crossed(rendering_.size(), drawing, count_);
    }
    settle(5);
    {
      Drawing drawing = draw_now();
      rendering_.compare(drawing.mesh);
      rendering_.estimate_blur(drawing.mesh, BlurSearch::Nearby);
      remove_shading(drawing);
    }
    simplify();
    remove_shading(draw_now());
    if (options_.kind == PictureKind::Artwork) join_segments();
    settle(2);
    Drawing drawing = draw_now();
    rendering_.compare(drawing.mesh);
    for (int i = 0; i < 4; i++) rendering_.improve_and_compare(drawing.mesh);
  }

 private:
  Drawing draw_now() const { return draw(network_.outlines, network_.nodes); }
  Drawing draw_and_compare(const std::vector<Outline> &outlines) {
    Drawing drawing = draw(outlines, network_.nodes);
    rendering_.compare(drawing.mesh);
    return drawing;
  }

  void remove_shading(const Drawing &drawing) {
    ::remove_shading(picture_, drawing.mesh, slants_, rendering_);
  }

  // Per outline, how uneven the picture is just beside it, clear of every edge. In a gradient or a
  // texture that is noise too.
  std::vector<f64> measure_unevenness(const Drawing &drawing) const {
    const Size size = rendering_.size();
    const auto &[points, edges] = drawing.mesh;
    Mask near_edge(size.pixels());
    for (const Edge &edge : edges) {
      each_crossing(points[edge.from], points[edge.to], [&](Crossing at) {
        each_pixel_around(size, at, CLEAR_OF_EDGES,
                          [&](int x, int y) { near_edge[size.at(x, y)] = 1; });
      });
    }

    // How far the drawing is off at a pixel. A wrong color is not unevenness: the picture itself
    // has to vary there.
    auto unevenness_at = [&](int x, int y) {
      const Rgb &error = rendering_.error()[size.at(x, y)];
      f64 off = 0, varies = 0;
      for (int c = 0; c < CHANNELS; c++) {
        off += error[c] * error[c];
        f32 low = picture_[size.at(x, y)][c], high = low;
        for (int v = std::max(y - 1, 0); v <= std::min(size.height - 1, y + 1); v++) {
          for (int u = std::max(x - 1, 0); u <= std::min(size.width - 1, x + 1); u++) {
            low = std::min(low, picture_[size.at(u, v)][c]);
            high = std::max(high, picture_[size.at(u, v)][c]);
          }
        }
        varies += (high - low) * (high - low);
      }
      return std::min(off, MOST_UNEVEN * varies);
    };

    std::vector<f64> uneven(count_), samples;
    for (std::size_t q = 0; q < count_; q++) {
      samples.clear();
      std::size_t places = 0;
      for (std::size_t i = drawing.first[q]; i < drawing.first[q + 1]; i++) {
        Point a = points[edges[i].from], b = points[edges[i].to];
        Point middle = (a + b) * .5, along = unit(b - a);
        for (int side : {-1, 1}) {
          places++;
          int x = static_cast<int>(std::floor(middle.x - side * BESIDE * along.y));
          int y = static_cast<int>(std::floor(middle.y + side * BESIDE * along.x));
          if (!size.contains(x, y) || near_edge[size.at(x, y)]) continue;
          samples.push_back(unevenness_at(x, y));
        }
      }
      if (samples.size() * 4 < places || samples.size() < 4) continue;
      auto median = samples.begin() + samples.size() / 2;
      std::nth_element(samples.begin(), median, samples.end());
      uneven[q] = *median;
    }
    return uneven;
  }

  // The squared error that a pixel near this outline is expected to have. It is the picture's own
  // noise: measured before any outline was drawn, and never by how badly an outline fits, or a bad
  // outline would excuse a worse one.
  f64 noise_at(std::size_t q) const {
    const auto [left, right] = network_.outlines[q].sides;
    f64 contrast = squared_distance(rendering_.colors[left], rendering_.colors[right]);
    // The edges in a photo were never drawn, and its texture counts already.
    f64 inexact = options_.kind == PictureKind::Photo ? 0 : INEXACT_EDGE;
    f64 share = options_.noise_share * options_.noise_share + inexact * inexact;
    return 1 + contrast * share + uneven_[q];
  }

  // Segments in a row, in a drawing of their outline with `size` of them. They may start at -1 and
  // go on past the end, which only means something if the outline is closed.
  struct Run {
    const Drawing &drawing;
    int first, count, size;

    bool has(int segment, bool closed) const {
      if (closed) return (segment - first + size) % size < count;
      return segment >= first && segment < first + count;
    }
  };

  // All pixels next to these parts of an outline.
  Pixels pixels_around(std::size_t q, std::initializer_list<Run> runs) {
    Pixels pixels;
    visit_++;
    const bool closed = network_.outlines[q].closed;
    for (const Run &run : runs) {
      const auto &[points, edges] = run.drawing.mesh;
      for (std::size_t i = run.drawing.first[q]; i < run.drawing.first[q + 1]; i++) {
        if (!run.has(run.drawing.places[i].segment, closed)) continue;
        each_crossing(points[edges[i].from], points[edges[i].to], [&](Crossing at) {
          each_pixel_around(rendering_.size(), at, 1, [&](int x, int y) {
            i32 p = static_cast<i32>(rendering_.size().at(x, y));
            if (last_seen_[p] == visit_) return;
            last_seen_[p] = visit_;
            pixels.push_back(p);
          });
        });
      }
    }
    return pixels;
  }
  // All pixels next to an outline in either of two drawings.
  Pixels pixels_around(std::size_t q, const Drawing &one, const Drawing &other) {
    constexpr int ALL = 1 << 30;
    return pixels_around(q, {{one, 0, ALL, ALL}, {other, 0, ALL, ALL}});
  }

  void align_all() {
    for (Outline &outline : network_.outlines) align_handles(outline, network_.nodes);
  }

  // Takes outlines back to what they were in `before`, with the nodes they hang on.
  class Undo {
   public:
    Undo(Network &network, const Network &before)
        : network_(network), before_(before), node_(network.nodes.size()) {}

    void take_back(std::size_t q) {
      any_ = true;
      Outline &outline = network_.outlines[q];
      outline = before_.outlines[q];
      if (!outline.closed) node_[outline.first_node] = node_[outline.last_node] = 1;
    }
    bool any() const { return any_; }
    void take_back_nodes() {
      for (std::size_t i = 0; i < node_.size(); i++) {
        if (node_[i]) network_.nodes[i] = before_.nodes[i];
      }
    }
    // The outlines that share those nodes.
    void take_back_neighbors() {
      for (std::size_t q = 0; q < network_.outlines.size(); q++) {
        Outline &outline = network_.outlines[q];
        if (outline.closed || !(node_[outline.first_node] || node_[outline.last_node])) continue;
        outline = before_.outlines[q];
      }
    }

   private:
    Network &network_;
    const Network &before_;
    Mask node_;
    bool any_ = false;
  };

  // Takes back whatever made outlines cross that did not cross at first. Returns whether it did.
  bool untangle(const Network &before) {
    constexpr int MOST_ROUNDS = 6, ROUNDS_ALONE = 2;
    bool changed = false;
    for (int round = 0; round < MOST_ROUNDS; round++) {
      Mask crossed = find_crossed(rendering_.size(), draw_now(), count_);
      Undo undo(network_, before);
      for (std::size_t q = 0; q < count_; q++) {
        if (crossed[q] && !crossed_at_first_[q]) undo.take_back(q);
      }
      if (!undo.any()) break;
      changed = true;
      undo.take_back_nodes();
      if (round >= ROUNDS_ALONE) undo.take_back_neighbors();
      align_all();
    }
    return changed;
  }

  // Moves outlines towards their pixels. Whatever does not end up closer goes back.
  void settle(int steps) {
    constexpr int MOST_ROUNDS = 3;
    const Network before = network_;
    const Drawing drawing_before = draw_and_compare(network_.outlines);
    const std::vector<Rgb> error_before = rendering_.error();
    for (int i = 0; i < steps; i++) {
      Drawing drawing = draw_and_compare(network_.outlines);
      if (i % 3 == 0) rendering_.improve_and_compare(drawing.mesh);
      rendering_.trace_error_back();
      nudge(network_, drawing, rendering_, slants_, nullptr);
    }
    for (int round = 0; round < MOST_ROUNDS; round++) {
      Drawing drawing = draw_and_compare(network_.outlines);
      Undo undo(network_, before);
      for (std::size_t q = 0; q < count_; q++) {
        if (network_.outlines[q].sides.is_frame()) continue;
        Pixels pixels = pixels_around(q, drawing_before, drawing);
        f64 now = squared_sum(pixels, rendering_.error()), was = squared_sum(pixels, error_before);
        if (now > was * 1.0001 + 1) undo.take_back(q);
      }
      if (!undo.any()) break;
      undo.take_back_nodes();
      align_all();
    }
    untangle(before);
  }

  // How far an outline is with its proposals.
  struct Progress {
    int parameters;          // of the outline it has now
    std::size_t next = 0;    // the first proposal it has not tried
    f64 cost = 1e300;        // the least information cost so far
    f64 per_parameter = 0;   // what each parameter costs at least
  };
  // A proposal being tried.
  struct Trial {
    int parameters;
    bool accepted = false;
    f64 cost_before = 0;  // of the outline it replaces
    Pixels pixels = {};   // that both were judged by
    bool retry = false;   // with fewer joins
  };

  // The next proposal for an outline that could still be an improvement.
  std::optional<Outline> next_proposal(const Outline &original, Progress &progress,
                                       std::span<const Proposal> proposals) const {
    while (progress.next < proposals.size()) {
      std::optional<Outline> proposed =
          propose(original, network_.nodes, proposals[progress.next++]);
      if (!proposed) continue;
      int parameters = count_parameters(*proposed);
      if (parameters * progress.per_parameter >= progress.cost) continue;
      if (options_.kind == PictureKind::Photo && parameters >= progress.parameters) continue;
      return proposed;
    }
    return {};
  }

  // The smaller of the two regions beside an outline. A proposal can change its color a lot.
  i32 smaller_side(std::size_t q, const std::vector<f64> &areas) const {
    const auto [left, right] = network_.outlines[q].sides;
    return areas[left] < areas[right] ? left : right;
  }

  // Every round tries one proposal for each outline, all at the same time.
  void simplify() {
    const std::span<const Proposal> proposals =
        options_.kind == PictureKind::Photo ? std::span<const Proposal>(FOR_PHOTO) : FOR_ARTWORK;
    const std::vector<Outline> original = network_.outlines;
    std::vector<Progress> progress;
    for (const Outline &outline : original) progress.push_back({count_parameters(outline)});

    Drawing drawing = draw_and_compare(network_.outlines);
    for (std::size_t round = 0; round < proposals.size(); round++) {
      report(Stage::CheckingEdges, .1 + .8 * round / proposals.size());
      std::vector<Outline> trials = network_.outlines;
      std::vector<std::optional<Trial>> trial(count_);
      bool any = false;
      for (std::size_t q = 0; q < count_; q++) {
        std::optional<Outline> proposed = next_proposal(original[q], progress[q], proposals);
        if (!proposed) continue;
        trial[q] = Trial{count_parameters(*proposed)};
        trials[q] = *std::move(proposed);
        any = true;
      }
      if (!any) break;

      const std::vector<Rgb> error_before = rendering_.error();
      const std::vector<f64> areas_before = rendering_.areas;
      std::vector<Paint> colors_before = rendering_.colors;
      // The color of a tiny region was fitted to its old outline, and would hold back a better one.
      for (std::size_t q = 0; q < count_; q++) {
        if (!trial[q]) continue;
        i32 region = smaller_side(q, areas_before);
        if (areas_before[region] < TINY_AREA) {
          rendering_.colors[region] = rendering_.expected[region];
        }
      }
      settle_trials(trials, trial);
      judge(drawing, draw_and_compare(trials), error_before, trial, progress);

      const std::vector<Paint> colors_tried =
          std::exchange(rendering_.colors, std::move(colors_before));
      for (std::size_t q = 0; q < count_; q++) {
        if (!trial[q] || !trial[q]->accepted) continue;
        i32 region = smaller_side(q, areas_before);
        rendering_.colors[region] = colors_tried[region];
      }
      rendering_.areas = areas_before;
      drawing = accept(std::move(trials), trial);
      for (std::size_t q = 0; q < count_; q++) {
        if (trial[q] && trial[q]->accepted) progress[q].parameters = trial[q]->parameters;
      }
    }
  }

  // What is known about an outline while its segments are joined.
  struct Joining {
    struct Key {  // the knots at both ends, and what it becomes
      i32 from, to;
      Join::Into into;
      bool operator==(const Key &) const = default;
    };

    std::vector<i32> names;    // per knot, and they stay when other knots go
    std::vector<Key> refused;
    std::vector<Join> trying;  // in the next round, if the last one settled that
    Joined joined;

    Key key(const Join &join, bool closed) const {
      const std::size_t end = join.first + join.count, size = names.size();
      return {names[join.first], end < size || closed ? names[end % size] : -1, join.into};
    }
    bool is_refused(const Key &key) const {
      return std::find(refused.begin(), refused.end(), key) != refused.end();
    }
  };

  // The joins to try next: the best ones that leave a segment between each other, so that the
  // pixels say something about each alone.
  std::vector<Join> choose_joins(const Outline &outline, const Joining &joining) const {
    const int size = static_cast<int>(joining.names.size());
    const int parameters = count_parameters(outline);
    std::vector<Join> chosen;
    Mask taken(size);
    for (const Join &join : find_joins(outline, network_.nodes)) {
      if (joining.is_refused(joining.key(join, outline.closed))) continue;
      const int first = static_cast<int>(join.first) - 1;
      const int count = std::min(static_cast<int>(join.reach()) + 1, size);
      auto each_near = [&](auto visit) {
        for (int i = first; i < first + count; i++) {
          if (outline.closed || (i >= 0 && i < size)) visit(taken[(i + size) % size]);
        }
      };
      bool is_free = true;
      each_near([&](std::uint8_t is_taken) { is_free = is_free && !is_taken; });
      if (!is_free || parameters_with(outline, join) > parameters) continue;
      each_near([](std::uint8_t &is_taken) { is_taken = 1; });
      chosen.push_back(join);
    }
    return chosen;
  }
  int parameters_with(const Outline &outline, const Join &join) const {
    return count_parameters(apply_joins(outline, network_.nodes, {join}).outline);
  }

  // Segments in a row become one wherever the pixels have nothing against it. All joins of a round
  // are drawn together, and each is judged by the pixels around it. When some fail, the others are
  // tried once more without them.
  void join_segments() {
    constexpr int MOST_ROUNDS = 12;
    std::vector<Joining> joining(count_);
    Mask done(count_);
    for (std::size_t q = 0; q < count_; q++) {
      const Outline &outline = network_.outlines[q];
      const Chain *chain = std::get_if<Chain>(&outline.shape);
      done[q] = !chain || outline.sides.is_frame();
      if (done[q]) continue;
      joining[q].names.resize(chain->segments.size());
      std::iota(joining[q].names.begin(), joining[q].names.end(), 0);
    }

    Drawing drawing = draw_and_compare(network_.outlines);
    for (int round = 0; round < MOST_ROUNDS; round++) {
      if (round && !slants_.empty()) {
        // Shading was taken out along the borders of the last round, and would hold them there.
        remove_shading(drawing);
        rendering_.compare(drawing.mesh);
      }
      std::vector<Outline> trials = network_.outlines;
      std::vector<std::optional<Trial>> trial(count_);
      bool any = false;
      for (std::size_t q = 0; q < count_; q++) {
        if (done[q]) continue;
        const Outline &outline = network_.outlines[q];
        auto &[names, refused, trying, joined] = joining[q];
        if (trying.empty()) trying = choose_joins(outline, joining[q]);
        done[q] = trying.empty();
        if (done[q]) continue;
        joined = apply_joins(outline, network_.nodes, trying);
        trials[q] = joined.outline;
        trial[q] = Trial{count_parameters(trials[q])};
        any = true;
      }
      if (!any) break;

      const std::vector<Rgb> error_before = rendering_.error();
      const std::vector<Paint> colors_before = rendering_.colors;
      const std::vector<f64> areas_before = rendering_.areas;
      settle_trials(trials, trial);
      const Drawing tried = draw_and_compare(trials);
      for (std::size_t q = 0; q < count_; q++) {
        if (trial[q]) judge_joins(q, drawing, tried, error_before, *trial[q], joining[q]);
      }
      rendering_.colors = colors_before;
      rendering_.areas = areas_before;

      drawing = accept(std::move(trials), trial);
      for (std::size_t q = 0; q < count_; q++) {
        if (trial[q]) finish_round(q, *trial[q], joining[q]);
      }
    }
  }

  // Refuses the joins that make the pixels around them worse than they are worth. If that leaves
  // others, these are for the next round. Otherwise the outline is judged as a whole.
  void judge_joins(std::size_t q, const Drawing &now, const Drawing &tried,
                   const std::vector<Rgb> &error_now, Trial &trial, Joining &joining) {
    const Outline &outline = network_.outlines[q];
    const int parameters = count_parameters(outline);
    Pixels pixels = pixels_around(q, now, tried);
    const f64 noise = noise_at(q), per_parameter = std::log(static_cast<f64>(pixels.size()));
    const int size = static_cast<int>(joining.names.size());
    const int new_size = static_cast<int>(joining.joined.kept.size());

    std::vector<Join> passed;
    for (std::size_t j = 0; j < joining.trying.size(); j++) {
      const Join &join = joining.trying[j];
      const int reach = static_cast<int>(join.reach());
      const int new_reach = join.into == Join::Into::SmoothKnot ? 1 : 2;
      const Pixels near = pixels_around(
          q, {{now, static_cast<int>(join.first) - 1, reach + 1, size},
              {tried, static_cast<int>(joining.joined.where[j]) - 1, new_reach + 1, new_size}});
      f64 worse = squared_sum(near, rendering_.error()) - squared_sum(near, error_now);
      if (worse / noise < (parameters - parameters_with(outline, join)) * per_parameter) {
        passed.push_back(join);
      } else {
        joining.refused.push_back(joining.key(join, outline.closed));
      }
    }
    if (passed.size() < joining.trying.size()) {
      joining.trying = std::move(passed);
      trial.retry = true;
      return;
    }
    trial.cost_before =
        information_cost(squared_sum(pixels, error_now), pixels.size(), parameters, noise);
    f64 cost = information_cost(squared_sum(pixels, rendering_.error()), pixels.size(),
                                trial.parameters, noise);
    trial.accepted = cost < trial.cost_before;
    trial.pixels = std::move(pixels);
  }

  void finish_round(std::size_t q, const Trial &trial, Joining &joining) {
    if (trial.retry) return;
    const Outline &outline = network_.outlines[q];
    auto &[names, refused, trying, joined] = joining;
    // Accepted joins are taken back as well, when they made outlines cross.
    if (trial.accepted && std::get<Chain>(outline.shape).segments.size() == joined.kept.size()) {
      std::vector<i32> kept;
      for (std::size_t knot : joined.kept) kept.push_back(names[knot]);
      names = std::move(kept);
    } else {
      for (const Join &join : trying) refused.push_back(joining.key(join, outline.closed));
    }
    trying.clear();
  }

  // Moves the proposals towards their pixels, while everything else stays where it is.
  void settle_trials(std::vector<Outline> &trials, const std::vector<std::optional<Trial>> &trial) {
    constexpr int STEPS = 3;
    Mask tried(count_);
    for (std::size_t q = 0; q < count_; q++) tried[q] = trial[q].has_value();
    Network moving{trials, network_.nodes, network_.node_freedom};
    for (int i = 0; i < STEPS; i++) {
      Drawing drawing = draw_and_compare(moving.outlines);
      if (i % 2 == 1) rendering_.improve_and_compare(drawing.mesh);
      rendering_.trace_error_back();
      nudge(moving, drawing, rendering_, slants_, &tried);
      moving.nodes = network_.nodes;
      for (std::size_t q = 0; q < count_; q++) {
        if (tried[q]) align_handles(moving.outlines[q], moving.nodes);
      }
    }
    for (std::size_t q = 0; q < count_; q++) {
      if (tried[q]) trials[q] = std::move(moving.outlines[q]);
    }
  }

  // Accepts the proposals that explain their pixels better than the outline there is now.
  void judge(const Drawing &now, const Drawing &tried, const std::vector<Rgb> &error_now,
             std::vector<std::optional<Trial>> &trial, std::vector<Progress> &progress) {
    for (std::size_t q = 0; q < count_; q++) {
      if (!trial[q]) continue;
      Pixels pixels = pixels_around(q, now, tried);
      if (pixels.empty()) continue;
      const f64 noise = noise_at(q);
      f64 cost_now = information_cost(squared_sum(pixels, error_now), pixels.size(),
                                      progress[q].parameters, noise);
      f64 cost_tried = information_cost(squared_sum(pixels, rendering_.error()), pixels.size(),
                                        trial[q]->parameters, noise);
      progress[q].cost = std::min(cost_now, cost_tried);
      progress[q].per_parameter = std::log(static_cast<f64>(pixels.size()));
      if (cost_tried >= cost_now) continue;
      trial[q]->accepted = true;
      trial[q]->cost_before = cost_now;
      trial[q]->pixels = std::move(pixels);
    }
  }

  // Puts the accepted proposals in place. Each was judged with its neighbors trying something too,
  // so they are judged once more together. Returns the drawing that was compared last.
  Drawing accept(std::vector<Outline> trials, std::vector<std::optional<Trial>> &trial) {
    constexpr int MOST_ROUNDS = 3;
    const Network before = network_;
    for (std::size_t q = 0; q < count_; q++) {
      if (trial[q] && trial[q]->accepted) network_.outlines[q] = std::move(trials[q]);
    }
    Drawing drawing;
    for (int round = 0; round < MOST_ROUNDS; round++) {
      drawing = draw_and_compare(network_.outlines);
      bool any_worse = false;
      for (std::size_t q = 0; q < count_; q++) {
        if (!trial[q] || !trial[q]->accepted) continue;
        f64 cost = information_cost(squared_sum(trial[q]->pixels, rendering_.error()),
                                    trial[q]->pixels.size(), trial[q]->parameters, noise_at(q));
        if (cost < trial[q]->cost_before) continue;
        network_.outlines[q] = before.outlines[q];
        trial[q]->accepted = false;
        any_worse = true;
      }
      if (!any_worse) break;
    }
    return untangle(before) ? draw_and_compare(network_.outlines) : std::move(drawing);
  }

  Network &network_;
  Rendering &rendering_;
  const std::vector<Rgb> picture_;  // as it is, while rendering_.wanted goes without shading
  const Slants &slants_;
  const OutlineOptions options_;
  const std::size_t count_;     // of outlines
  std::vector<f64> uneven_;     // per outline
  Mask crossed_at_first_;       // per outline
  std::vector<i32> last_seen_;  // per pixel: the visit that last came by
  i32 visit_ = 0;
};

}  // namespace

void polish(Network &network, Rendering &rendering, const Slants &slants,
            const OutlineOptions &options) {
  Polisher(network, rendering, slants, options).run();
}
