# nspGL — WebGL + HTML viewer for the TI-Nspire CX (Ndless)

nspGL opens `.html` files on the calculator, runs their JavaScript, and renders
WebGL 1.0, an **experimental WebGL 2 subset**, and basic 2D canvas in software. It is a single Ndless program
(`nspgl.tns`).

Compatibility targets:

- **Original TI-Nspire Clickpad/Touchpad (including CAS):** OS 3.9.0.463 with
  the matching classic Ndless installer. The monochrome LCD is 4-bit grayscale;
  nspGL converts its RGB565 render buffer to the calculator's native format.
- **Color TI-Nspire CX (non-II):** OS 4.5.5.79 with the matching CX Ndless build.
  The existing RGB565 display path is retained.

The classic Clickpad uses its legacy timer hardware rather than the CX SP804
timer. nspGL selects the correct display and timer paths at runtime. These are
compatibility targets; actual-device validation is still required for each OS
and hardware revision.

## What's inside

| Part | What it does |
|---|---|
| `src/js/qjs/` | QuickJS (ES2023 JavaScript engine: `let/const`, arrow functions, classes, typed arrays, modules, promises) |
| `src/js/prelude.js` | Mini browser runtime: DOM tree, events, `querySelector`, CSS cascade, timers, `requestAnimationFrame`, `fetch`/`XMLHttpRequest` for local files, `Image`, `localStorage` (in memory) |
| `src/gl/glsl_*.c` | GLSL ES 1.00 compiler with an experimental ES 3.00 subset: preprocessor (`#define`, function macros, `#if`), structs, arrays, loops, user functions (inlined), all common built-ins, `texture2D`/`textureCube` |
| `src/gl/sgl.c` | Software WebGL 1.0 and partial WebGL 2 state machine + rasterizer: clipping, perspective-correct varyings, depth test, blending, culling, points/lines, textures (nearest/bilinear, repeat/clamp/mirror, cube maps), framebuffers/renderbuffers, `readPixels` |
| `src/js/webgl_js.c` | Full `WebGLRenderingContext` API for JS (all WebGL 1 calls and constants) |
| `src/js/canvas2d.c` | Small `CanvasRenderingContext2D`: rects, paths, arcs, fill/stroke, text, `drawImage`, `get/putImageData`, transforms |
| `src/app/` | HTML parser, layout (text wrapping, headings, lists, tables, links, images, canvases, `position:absolute/fixed` overlays), browser UI |

## Installing

1. Install the Ndless release that matches the calculator hardware and OS.
   For an original Clickpad/Touchpad (including CAS) on OS 3.9.0.463, use
   `ndless_installer_3.9.0_classic_new.tns` and `ndless_resources.tns` from
   the classic Ndless package. Do not use the CX installer; CX models use the
   separate OS 3.9.1 release line. For a color CX on OS 4.5.5, use the matching
   CX installer.
2. Send `nspgl.tns` to the calculator (any folder; the `ndless` folder is fine).
3. Send your pages with a `.tns` suffix (use TiLP or TI-Nspire Computer Link;
   some versions of the Student Software refuse non-document `.tns` files), e.g. `cube.html.tns`. Scripts, images and
   other files a page loads also need `.tns`: `app.js.tns`, `tex.png.tns`.
   (TI-Nspire Computer Link / Student Software only transfers `.tns` files.)
4. Run `nspgl` once. It registers itself for `.html` and `.htm`, so afterwards
   you can open a page directly from the OS file browser.

Links and `src=` attributes are written normally in the HTML (`href="page2.html"`);
nspGL tries the name with `.tns` appended first, then the name as written.

## Keys

| Key | Action |
|---|---|
| arrows | scroll (or sent to the page as `ArrowUp`... when it listens for keys; then use `ctrl`+up/down to scroll) |
| `tab` | jump between links/buttons; `enter` follows |
| touchpad models only | moves a mouse cursor; click = `mousedown/up/click` + pointer events |
| Clickpad | use the arrow keys to navigate; `enter` activates the focused link/button (the Clickpad has no pointer surface) |
| letters, digits, `space`, `enter`, `del`(Backspace), `shift`, `ctrl` | delivered to JS as `KeyboardEvent`s with standard `key`/`code`/`keyCode` |
| `esc` | back / close page |
| `menu` | Back, Reload, 3D quality, fullscreen canvas, FPS counter, console, open file, quit |
| `doc` | JavaScript console (errors, `console.log`) |
| `on` | emergency stop (interrupts runaway scripts, quits) |

A red **!** in the corner means the page logged an error — open the console.

## Performance notes

The original Clickpad/CX family uses an ARM9 with no FPU and no GPU; every
pixel runs your fragment shader in an interpreter. On the monochrome Clickpad,
the display conversion is applied only at presentation time, so the renderer
and its RGB565 framebuffer remain shared with color CX builds. nspGL renders
WebGL canvases at a reduced
internal resolution (menu → *3D quality*, default 50 %, i.e. 160×120 for a
full-screen canvas) and scales up. It runs the CPU at 150 MHz while open.
`gl_FragCoord`, `drawingBufferWidth` and `viewport` keep using the canvas's
CSS-pixel size, so pages don't need changes.

Measured cost per frame (ARM926 instruction counts under emulation, default
50 % quality; real frame rates depend on cache behaviour, expect roughly these):

| Demo | Instructions/frame | Expected speed |
|---|---|---|
| `cube.html` (vertex colors) | ~5 M | ~15–25 fps |
| `texture.html` (bilinear texture) | ~9 M | ~10–15 fps |
| `lit.html` (lit torus, 400 triangles) | ~14 M | ~7–9 fps |
| three.js Phong cube | ~38 M | ~3 fps |
| three.js PBR scene (`three/std.html`) | ~60–100 M | ~1–2 fps |
| `plasma.html` (6 trig calls per pixel) | ~97 M | ~1 fps |
| `raymarch.html` | ~200 M | <1 fps |

Page start-up: ~0.2 s for small pages; three.js (600 KB of JS) takes ~3–4 s to
parse, and its first frame another 2–3 s while it compiles shaders.

Tips for fast pages: small canvases, simple fragment shaders (do work per
vertex), avoid `discard`, prefer `drawElements` with shared vertices.

## Limits

- No network: only local files (bare module imports like `import 'three'` won't
  resolve; vendor the library and import it by relative path).
- WebGL 2 is partial; see the compatibility table below. No stencil buffer or implicit mip selection,
  `dFdx/dFdy/fwidth` return 0, no `gl_FragDepth`, no antialiasing.
- CSS support is basic (colors, display, fonts, text-align, margin/padding, simple
  absolute/fixed positioning). No flexbox/grid layout beyond centering.
- No audio/video, no WebAssembly.

## Experimental WebGL 2

`canvas.getContext('webgl2')` now creates a distinct `WebGL2RenderingContext`.
This is **not a conformant or complete WebGL 2 implementation**. It is intended
for small, locally supplied pages that use the supported subset. Unmodified
WebGL 2 engines such as modern three.js may require features it does not have.
`gl.nspglExperimental === true` identifies this implementation. Context selection
is permanent: a canvas already using WebGL 1 cannot also return WebGL 2 (or 2D).

| Feature | Implemented path |
|---|---|
| Contexts and VAOs | Separate WebGL 1/2 selection, VAO state, ownership/deletion validation. |
| Instancing | Array/indexed instancing, divisors, vertex and instance IDs. Fixed-index primitive restart splits indexed strips/fans. |
| Buffer transfers | Copy/readback, typed-array element slices, pixel pack/unpack buffers and pixel-store row/image strides/skips. |
| Textures | Normalized RGBA8 storage, R8/RG8/RGB8/RGBA8 immutable allocation, 2D/cube/3D/array uploads and subuploads, mip-chain generation. Per-allocation memory is bounded; oversized allocations report out-of-memory. |
| Sampling | 2D/cube/3D/array `texture`, explicit `textureLod`, integer-coordinate `texelFetch`, `textureSize`; nearest/bilinear and 3D trilinear filtering, independent sampler objects. Implicit derivative-based mip selection and fractional mip-level blending are not implemented. |
| Framebuffers | Four normalized color attachments, four fragment outputs, separate read/draw bindings, `readBuffer`/`drawBuffers`, mip/layer attachments, color/depth blits, per-output float clears. |
| Uniform blocks | std140 layout for supported scalar/vector/matrix/array/struct members, named/anonymous block instances, indexed base/range binding, reflection and draw-time buffer loading. Block-instance arrays and row-major layout are not implemented. |
| Matrices | Six non-square types and uniform upload methods, rectangular multiplication, constructors, transpose, determinant and inverse. |
| Transform feedback | Float/int outputs, interleaved/separate capture, primitive assembly before clipping, pause/resume, instancing, range checks, rasterizer discard, primitives-written queries. Exact 32-bit integer capture is limited by the float shader interpreter. |
| Queries and sync | Samples-passed queries; primitives-written queries; immediately signaled fences for this synchronous CPU renderer. |

This is still **not full WebGL 2**. Remaining blockers include exact 32-bit signed/
unsigned GLSL arithmetic and bit operations, integer attributes/texture/render-target
formats, depth textures/shadow samplers, multisample rendering and resolves, a real
stencil pipeline, derivatives/implicit LOD, complete GLSL ES 3.00 syntax and built-ins,
complete error validation and object-lifetime semantics, and remaining WebGL 2 API
overloads. Not every WebGL 2 minimum limit or format requirement is met.
Do not use successful context creation as evidence that an arbitrary WebGL 2 engine
will run. The Khronos WebGL conformance suite has **not** been passed.

Unsupported methods remain absent rather than pretending to succeed. Some inherited
WebGL 1 functions still have the limitations listed above. Shader integers use the
existing float interpreter, so exact integer arithmetic is limited by float precision.
Buffer sizes/offsets use signed 32-bit integers. Buffer deletion detaches references
from saved VAOs as well as the current one; deferred lifetime of buffers in unbound
VAOs is not implemented. The calculator startup, stack, timing and LCD paths are
unchanged.

Run `make test-webgl2` (with the host build dependencies below). It runs the native
renderer checks and six real DOM/QuickJS integration pages, with pixel readback for
instancing, textures/MRT/blits, UBO layout, matrices, transform feedback, and image/nullable-object review regressions. Tests
cover invalid ranges, short uploads, oversized offsets, immutable texture redefinition,
and deleted/cross-context objects on the new paths. `samples/webgl2.html` is a small
standalone instancing demo. Test/sample pages can be transferred with `.tns` appended.

Host tests do not establish calculator compatibility or FPS. The checked-in
`nspgl.tns` is an older binary and does **not** contain these source changes; rebuild
with the Ndless SDK before testing on a calculator.

## Building

Requirements: Ndless SDK on `PATH` (`nspire-gcc`, `nspire-ld`, `genzehn`, `make-prg`), Python 3 with Pillow
(font generation), `stb_image.h` (`STB=/path/to/stb`).

```sh
make          # -> nspgl.tns
make host     # -> build/nspgl-host, headless desktop harness for testing
```

Host harness:
`NSPGL_FRAMES=60 NSPGL_SHOTS=10,59 NSPGL_OUT=/tmp ./build/nspgl-host samples/cube.html`
writes PPM screenshots; `NSPGL_KEYS=5:tab,6:enter` presses keys at given frames.

## License

nspGL code: MIT. QuickJS: MIT (see `src/js/qjs/LICENSE`). Fonts: DejaVu (Bitstream Vera license).
stb_image: public domain / MIT.
