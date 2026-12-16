# PaintTM

Draw, paint, edit paths and animate in the same document. Start in Essentials and switch workspaces from the toolbar. Press F1 to find or change a shortcut.

## Run

Open the release `index.html` locally or upload it to a static host. It contains the editor, brushes, palettes and codecs. Drawings stay on the device.

## Build

Run `make` to build the desktop app and `index.html`. Run `make clean` to remove generated files.

- `make install` builds and installs just the desktop app for your account. Find PaintTM in `~/Applications` on macOS, the apps menu on Linux, or Start on Windows. `make uninstall` removes it and leaves drawings and preferences alone.
- `make index.html` builds just the portable web app. `make pwa` also creates the offline site in `pwa/`.

Use GNU Make on macOS, Linux or MSYS2 on Windows. Desktop builds need Clang or GCC, pkg-config and SDL3. PaintTM uses ImageIO on macOS and can use SDL3_image on Linux. Web builds need Zig 0.16.0, gzip and base64. The offline site also needs a host C compiler.

Pushing a release tag builds and attaches only `index.html`. The build uses Zopfli for tighter compression when available.

**Help → Install or download** offers a portable HTML copy and a site ZIP. Neither contains your artwork. For offline navigation, extract the ZIP into its own folder on an HTTPS host or serve the contents of `pwa/` together. Visit once online, then install from the browser. On iPhone or iPad use **Share → Add to Home Screen**.

## Paint

- Use **View → Input settings** to test a pen or Force Touch. Choose **Calibrate**, vary your pressure up to a comfortable level, then lift. Force Touch starts at full output halfway through the range. Lower **Full at** for a lighter touch. Drag the ends of the graph to set the range and the three dots to shape the response. Right-click to straighten it. **More** shows both device profiles. Force and tilt depend on the hardware and browser.
- Open documents in tabs, place them as editable groups, or import flattened layers. Use a vector layer for adjustable paths, text and stamps. On a raster layer these tools paint pixels.
- Press **Shift+M** to cycle marquee shapes or **Shift+P** for a polygon lasso. Tap the first point or press Enter to close. Backspace removes one point. Use Shift to add and Alt or Option to subtract.
- **Shift+Delete** opens Fill. Choose a colour, gradient or repeating pattern. Drag the pattern preview to offset it. **Edit → Fill → Define pattern** captures the selected area. The bucket shares these settings. On a mask, foreground reveals and background hides.
- **Shift+E** refines a selection. Choose a mask or background to check its edges, press P to compare and R to reset. **Shift+A** restores a previous selection from this document’s undo history.
- On vector layers, use **Modify → Combine paths** for unions, cuts, intersections, exclusion and compound paths. **Edit paths** can turn strokes into shapes. Choose a node with Subselection to adjust its width.
- Double-click text to edit it on a vector layer. Drag to select, double-click a word, or use Shift and the arrow keys. Press Ctrl or Command with Enter to finish.
- Choose **Filter → Layer adjustments** to change a raster layer across all frames. Add steps with **+**, reorder them with the arrows and toggle each with the eye. Use **fx** on the layer to edit the stack. Ordinary filters can target a selection.
- Save a `.ptm` project for layers, masks, paths, symbols, selection and animation. Local recovery is best effort. Save a separate copy before clearing browser data.
- **File → Export** writes an exchange format. The Assets tab lets you choose a brush, set, palette or pattern without changing your drawing tools. Choose **Keep Paint project** or **ZIP with project** for an editable copy including hidden content. For public sharing, export a flattened PNG or JPEG with this option off.

## Exchange

Supported formats include PSD, PSB, SAI 1 and 2, Clip Studio, Procreate, Krita, OpenRaster, XCF, Aseprite, SVG, PDF, EPS, OpenDocument, TIFF, EXR, PNG, JPEG, WebP, GIF and APNG. Paint opens PDF-compatible Illustrator artwork and older PostScript drawings. Illustrator 7 export preserves visible paths and layers on the current frame, outlines text and flattens transparency with the layers below it. Some readers position radial gradients differently.

Export one Krita brush as a `.kpp` with embedded tips and textures or a full set as a `.bundle`. A GIMP `.gtp` references custom tips by name. Export the matching `.gbr` or `.gih` alongside it. A `.ptset` keeps Paint’s original presets.

The canvas uses 8-bit RGBA. Other editors’ effects, text, brushes and timelines may be approximated or rasterized. SAI linework and CLIP export are experimental. CLIP saves the current frame as raster layers, folders and masks. Availability of additional system codecs varies by device.
