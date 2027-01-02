# VectorRabbit

<div align="center">

<p><img src="assets/docs/banner.svg" alt="VectorRabbit: a rabbit runs across a pixel meadow and turns it into smooth shapes" width="100%"></p>

<p>
<a href="https://github.com/off-by-some/VectorRabbit/actions/workflows/ci.yml"><img src="https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Foff-by-some.github.io%2FVectorRabbit%2Ftests.json&query=%24.numPassedTests&label=tests&suffix=%20passed&color=55AFA0&labelColor=20282D" alt="Number of passing tests"></a>
<a href="https://off-by-some.github.io/VectorRabbit/"><img src="https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Foff-by-some.github.io%2FVectorRabbit%2Fsize.json&query=%24.gzipped&label=bundle%20size&color=E9AF48&labelColor=20282D" alt="Bundle size, gzipped"></a>
<a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-F0665A?labelColor=20282D" alt="MIT license"></a>
</p>

**VectorRabbit** is a browser-based image tracer and SVG editor for converting PNG, JPG and WebP images into editable vector graphics. It reconstructs shapes, outlines and gradients using a C++ tracing engine compiled to WebAssembly. All processing takes place locally in the browser.

</div>

## Quick start

[Open VectorRabbit](https://off-by-some.github.io/VectorRabbit/) and choose, drop or paste an image.

Tracing starts automatically. Drag the divider to compare the original image with the traced SVG.
 
<p align="center">
  <img src="assets/docs/trace.png" alt="The Trace view comparing a 200 by 150 toucan bitmap with its reconstructed 45-shape SVG" width="100%">
</p>

The default settings work well for most illustrations. Adjust the detail and color settings if needed, then [group and merge shapes](#grouping-and-merging), [edit gradients](#editing-gradients), or [recolor and export the result](#editing-and-export).

### Grouping and merging

A single part of a drawing is often made up of several shapes that don't touch. The coral areas of the rabbit below, for example, are traced as separate regions because the pixels provide no explicit information about how they relate to one another.

Grouping allows you to establish those relationships in the editor.

<p align="center">
  <img src="assets/docs/grouping.gif" alt="Six rabbit shapes are grouped and merged into two. Changing the merged coral shape to teal recolors every coral area within the rabbit, while leaving the nearby flower unchanged." width="100%">
</p>

Within a group, VectorRabbit merges shapes with matching colors, even when they don't touch. In this example, the rabbit's five coral regions become a single editable shape. Changing its color affects every coral area of the rabbit without affecting the flower beside it.

Gradients merge in the same way. When something in front divides a shaded area, such as the stripe across a boat's hull, the pieces become one shape if a single gradient can show all of them without a visible change.

Merging preserves the appearance of the drawing while simplifying its underlying structure. Ungrouping restores the individual shapes.

Groups can also be hidden or nested within other groups. Visible groups are exported as SVG `<g>` elements, using their names as identifiers:

```svg
<g id="Rabbit">
  <path fill="#20282d" d="…" data-id="Rabbit"/>
  <path fill="#3f8f83" d="…" data-id="Rabbit"/>
</g>
```

This preserves the organization of the artwork outside VectorRabbit. Groups remain identifiable by name in Figma, Illustrator and Inkscape, and can be targeted through CSS and JavaScript when embedded in a web page.

### Editing gradients

VectorRabbit turns smooth shading it detects into gradients you can edit. Each shape has a single fill, which can be a solid color, a linear gradient or a radial gradient. Selecting a shape reveals its fill controls beside the editing tools, or above the colors on a phone.

The sail below starts with a solid color. After darkening it slightly, we can turn it into a gradient, change the other end to red and add a shade of yellow in between.

<p align="center">
  <img src="assets/docs/gradient-editing.gif" alt="A plain sail is made darker with the brightness bar, then turned into a gradient. Its second stop is changed to red, a yellow stop is added between them, and the gradient is tilted by dragging a handle on the picture. The sky's own gradient is then converted to a radial gradient, reversed and centered on the sun." width="100%">
</p>

For solid colors, the bar adjusts the brightness from black to white. Converting a solid color to a gradient preserves the original color at one end and adds a lighter or darker shade at the other. This second stop is selected automatically, so the next color you choose replaces it.

For gradients, the same bar shows the color and position of each stop. Dragging a stop changes its position, while selecting it allows you to change its color. **Add color** places a new stop in the largest gap between stops. You can also add one at a particular position by clicking directly on the bar.

A set of handles on the image itself controls how the gradient is drawn. For linear gradients, the two handles determine where the gradient begins and ends. Moving either one changes its length or direction. Radial gradients have a center and an outer edge and can be stretched into an ellipse.

Gradients recovered during tracing are editable in exactly the same way. The sky above, for example, is a single shape filled with a four-stop gradient running from navy to yellow. Converting it to a radial gradient, reversing its colors and centering it on the sun creates the appearance of a glow.

Throughout these changes, the sky remains a single shape with a single gradient. Linear and radial gradients are exported as standard SVG `<linearGradient>` and `<radialGradient>` elements, respectively.

Gradients also appear alongside solid colors in the Colors panel. Choosing a gradient applies it to the selected shapes. With nothing selected, choosing a gradient selects every shape that uses it.

### Saving and export

VectorRabbit saves your projects automatically in your browser as you work. You can return to a picture at any time or back up your projects to a file to continue editing them on another device.

<table width="100%">
  <tr>
    <td width="50%"><img src="assets/docs/edit.png" alt="The Edit view with the inner circle of the sun selected in the toucan illustration, and a bar to make its color darker or lighter" width="100%"></td>
    <td width="50%"><img src="assets/docs/export.png" alt="The Export view showing SVG, PNG, JPG and WebP options, output size controls and the option to copy SVG code" width="100%"></td>
  </tr>
</table>

When you're finished, you can download the illustration as an SVG or copy the SVG code directly to your clipboard. You can also render it as a PNG, JPG or WebP at a size of your choosing.

## Reconstructing the image

Raster images (such as PNG, JPG and WebP) represent a picture as a grid of pixels rather than a collection of geometric shapes. Conventional image scaling estimates new pixel values from this grid, while VectorRabbit attempts to reconstruct the underlying shapes and curves that produced it, looking for the simplest geometry that accounts for the pixels. The result can be edited and rendered at any resolution.

### Illustrations and photographs

The difference is particularly apparent in illustrations. Below, a 240 × 180 PNG is enlarged six times using FFmpeg's Lanczos scaler and compared with a VectorRabbit trace rendered at the same resolution.

<p align="center">
  <img src="assets/docs/compare-artwork.png" alt="A 240 by 180 rocket illustration enlarged six times. FFmpeg produces softer edges, while VectorRabbit reconstructs sharply defined shapes." width="100%">
</p>

Photographs present a different problem. Fine textures, such as fur, require considerably more geometry to approximate. The rocket can be represented by 48 shapes, whereas the photograph below produces 1,870 at maximum detail.

The 400 × 300 photograph below is traced in Photo mode with maximum detail and Best quality, then rendered at 4×. Although the trace preserves much of the cat's markings, eye detail and fur patterns, it takes on the appearance of an illustration. Conventional scaling remains better suited to preserving photographic texture.

<p align="center">
  <img src="assets/docs/compare-photo.webp" alt="A 400 by 300 photograph of a cat, with a four-times enlargement of the eye. FFmpeg preserves photographic texture, while VectorRabbit reconstructs the details as colored vector shapes." width="100%">
</p>

### Benchmark results

To quantify the difference, larger images were downsampled, enlarged again, and compared with their originals. The following chart shows the mean perceptual color difference for each method, including xBR, an FFmpeg filter designed to preserve edges. Lower values indicate a closer match to the original.

<p align="center">
  <img src="assets/docs/benchmark.svg" alt="Bar chart of mean CIEDE2000 color difference, where lower is closer to the original. Flat illustrations, 6×: VectorRabbit 0.05, Lanczos 0.66, xBR 0.49. Shaded illustration, 4×: VectorRabbit 0.21, Lanczos 0.61, xBR 0.49. Shaded illustration, 6×: VectorRabbit 0.59, Lanczos 0.85, xBR 0.60. Photograph, 2×: VectorRabbit 2.87, Lanczos 1.40, xBR 1.65." width="100%">
</p>

These tests illustrate the trade-off between reconstructing geometry and retaining photographic detail. Shaded illustrations also show why recovering gradients matters, and why the source resolution affects the result.

## How it works

The tracing engine uses Bayesian image vectorization to find a simple geometric representation that accounts for the observed pixels. The figure below follows an 80 × 60 image through the four main stages, using intermediate results from the tracer itself.

<p align="center">
  <img src="assets/docs/how-it-works.png" alt="An 80 by 60 image of a red triangle, yellow sun and green hill against a gradient sky. Segmentation identifies 10 regions, shading reduces them to 4 regions with 1 gradient, borders are refined, and outlines are fitted with lines and curves. The final SVG contains 4 shapes." width="100%">
</p>

1. **Segmentation** groups neighboring pixels into regions. Two regions are merged when the cost of keeping their shared border outweighs the color difference it preserves. The image is initially divided into 10 regions, including several bands of sky. The engine also estimates compression noise from the source image to avoid preserving artifacts as separate regions.
2. **Shading** tests whether adjacent regions are better represented by a continuous gradient. In this example, the bands of sky become a single gradient, reducing the segmentation to four regions.
3. **Borders** are refined at subpixel precision by rendering the current geometry and comparing it with the original image. Adjacent regions share a single boundary, so adjusting it doesn't introduce gaps between them.
4. **Outlines** are fitted to the refined borders using lines, curves, circles and ellipses. Geometry is simplified wherever the original pixels support it. The sun, for example, is represented by a circular outline with just four anchor points.

The shading and outline stages use the [Bayesian information criterion](https://en.wikipedia.org/wiki/Bayesian_information_criterion) to balance accuracy against complexity. Additional complexity is accepted only when it sufficiently improves the fit to the original image.

The result is an SVG with four shapes, each corresponding to a region of the original illustration, rather than a collection of paths following individual pixel boundaries.

## Reconstructing gradients

Shaded illustrations have distinct geometric boundaries, but color can vary continuously within them.

Grouping pixels by color alone can split a smooth gradient into many separate bands. The result may look similar to the original but be difficult to edit.

The sunset below initially traces to 102 shapes. VectorRabbit tests whether neighboring bands can be represented by a single linear or radial gradient. Merging the compatible regions reduces the result to 24 shapes.

<p align="center">
  <img src="assets/docs/gradients.png" alt="A traced sailboat at sunset from a 480 by 360 PNG, with outlines showing 102 shapes before gradient reconstruction and 24 afterward" width="100%">
</p>

The original sky has four gradient stops. The [traced SVG](assets/docs/sailboat.svg) also has four. It places the two in the middle within a tenth of a pixel of their original positions, and all four match the original sky's color at that point to within one 8-bit level.

A row of deliberately separate color swatches can look a lot like a gradient. VectorRabbit only joins those regions when a gradient provides a sufficiently better explanation of the pixels.

<p align="center">
  <img src="assets/docs/steps.png" alt="A gradient above twelve flat swatches in the same colors. The gradient is traced as one shape, and the swatches as twelve." width="100%">
</p>

That distinction depends on having enough pixel samples, which helps explain the difference between the 240 px and 320 px shaded illustrations in the [benchmark](#benchmark-results). Higher-resolution source images will generally produce better traces.

## Running locally

The entire application, including the tracing engine, builds into a single HTML file weighing about 326 KB when gzipped. You'll need [Node.js](https://nodejs.org) 24 to build it. The C++ compiler is installed through npm, so there's no separate toolchain to set up.

```sh
git clone https://github.com/off-by-some/VectorRabbit.git
cd VectorRabbit
npm ci
npm run dev
```

This starts a development server at [localhost:5173](http://localhost:5173).

To build a standalone copy, run `npm run build`. You'll find it at `dist/index.html`, which has no external dependencies and can be opened directly from disk.

Other development commands:

| Command             | Description                                      |
| ------------------- | ------------------------------------------------ |
| `npm test`          | Builds the page and runs the test suite          |
| `npm run verify`    | Checks types, linting and formatting             |
| `npm run fix`       | Fixes linting and formatting where possible      |
| `npm run storybook` | Serves the component library at `localhost:6006` |

The tracing engine lives in [`src/lib/engine/tracer`](src/lib/engine/tracer). The [`trace.hpp`](src/lib/engine/tracer/trace.hpp) header provides an overview of its modules.

## License

VectorRabbit is free and open source under the [MIT License](LICENSE).

---

<div align="center">

<strong>Pixels in. Vectors out.</strong>

  <sub>
    <a href="https://off-by-some.github.io/VectorRabbit/">Open the app</a>
    ·
    <a href="../../issues">Issues</a>
    ·
    <a href="LICENSE">MIT License</a>
  </sub>

</div>
