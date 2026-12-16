# Paint

Draw, paint, edit paths and animate in the same document. Start in Essentials and switch workspaces from the toolbar. Press F1 to find or change a shortcut.

## Run

[Open Paint](https://computatorium.github.io/paint/), use the release `index.html` locally or upload it to a static host. It contains the editor, brushes, palettes and codecs. Drawings stay on the device.

## Build

Run `make` to build the desktop app and `index.html`. Run `make clean` to remove generated files.

- `make install` builds and installs just the desktop app for your account. Find Paint in `~/Applications` on macOS, the apps menu on Linux, or Start on Windows. `make uninstall` removes it and leaves drawings and preferences alone.
- `make index.html` builds just the portable web app. `make pwa` also creates the offline site in `pwa/`.

Use GNU Make on macOS, Linux or MSYS2 on Windows. Desktop builds need Clang or GCC, pkg-config and SDL3. macOS uses Core Text and ImageIO. Windows uses DirectWrite and WIC. Linux detects the development packages for Fontconfig, FreeType, HarfBuzz, FriBidi, SDL3_image, libheif, libjxl, OpenJPEG and Little CMS. Web builds need Zig 0.16.0, gzip and base64. The offline site also needs a host C compiler.

Pushing a release tag builds and attaches only `index.html`. The build uses Zopfli for tighter compression when available.

**Help → Install or download** offers a portable HTML copy and a site ZIP. Neither contains your artwork. For offline navigation, extract the ZIP into its own folder on an HTTPS host or serve the contents of `pwa/` together. Visit once online, then install from the browser. On iPhone or iPad use **Share → Add to Home Screen**.

## Paint

- The ribbon follows the current tool, selection, object or mask. Right-click a control for related actions. Double-click a slider to type an exact value.
- Use **Window** to open panels. Drag a title to dock, group or float a panel. Double-click a floating title to roll it up. Right-click a tab for placement options. **Lock panel positions** prevents accidental drags.
- **Window → Theme** follows the system with Aero blue in light mode and Graphite in dark mode. Choose a fixed theme, including Aero white, or open **Workspace settings** for UI scale, density and backdrop.
- Open **Window → History** with **Alt+H** or **Option+H**. Click a step to revisit it. Drawing from an earlier step replaces the later edits.
- Shift-click in **Timeline** to select a range. Copy, paste, reverse or play the selection. Duplicate or delete frames across all layers. Drag a key to move it, or hold Ctrl or Option to copy it.
- Open **View → Input settings** and choose **Calibrate**. For Force Touch, draw a light stroke, lift, then draw one comfortably firm stroke. For a pen, vary pressure within one stroke. The graph maps raw pressure to output. Drag the ends for the range or the inner points for the response. Right-click to straighten. **More** shows both profiles. Safari and the Mac app can use trackpad force when the device supplies it.
- Open documents in tabs, place them as editable groups, or import flattened layers. Use a vector layer for adjustable paths, text and stamps. On a raster layer these tools paint pixels.
- Press **Shift+M** to cycle marquee shapes or **Shift+P** for a polygon lasso. Tap the first point or press Enter to close. Backspace removes one point. Use Shift to add and Alt or Option to subtract.
- **Shift+Delete** opens Fill. Choose a colour, gradient or repeating pattern. Drag the pattern preview to offset it. **Edit → Fill → Define pattern** captures the selected area. The bucket shares these settings. On a mask, foreground reveals and background hides.
- **Shift+E** refines a selection. Choose a mask or background to check its edges, press P to compare and R to reset. **Shift+A** restores a previous selection from this document’s undo history.
- On vector layers, use **Modify → Combine paths** for unions, cuts, intersections, exclusion and compound paths. **Edit paths** can turn strokes into shapes. Choose a node with Subselection to adjust its width.
- Press **D** to draw a gradient. On a vector layer, drag inside a shape to fill it, then adjust its handles. Use **Shift+F** to vary stroke width along a path.
- Open **Modify → Line settings** for alignment, caps, joins, dashes, arrowheads and width profiles. Select a path and choose **Modify → Type on curve** to set text along a copy of the first contour.
- Double-click text to edit it on a vector layer. Drag to select, double-click a word, or use Shift and the arrow keys. Set tracking, leading, baseline, scale and character styles. Press Ctrl or Command with Enter to finish.
- Search the font picker by family or style, edit the sample or star a favourite. Nine bundled typefaces work offline. The interface and new text use Paint Sans, a subset of Fira Sans. Desktop builds find installed faces automatically. In a browser, use **Local fonts** when available, choose a folder or open individual TTF, OTF, TTC, OTC or WOFF files. Keep the original fonts to edit text on another device.
- **Layer → New layer from visible** copies the frame to a new layer and keeps the originals. Press Ctrl+Shift+Alt+E or Command+Shift+Option+E.
- Open **fx** in Layers. **Effects** holds bevels, strokes, glows, shadows, satin, overlays and blending ranges. **Filters** opens the same filters as the Filter menu. Tab switches between them. Each completed change is undoable. **Revert** restores the starting style. **Done** closes the panel. Right-click **fx** to copy the entire style to another layer.
- Choose **Layer → Path mask** to draw a mask or use selected paths. Adjust the outline with the node tool, then set density and feather in the ribbon. Path and pixel masks can coexist.
- Press **Alt+Shift+F** or open **Filter → Filter gallery**. Search, use arrow keys and press Enter to open settings. Pin favourites or right-click a preview to apply or reset it. In a filter, press **P** to compare, **R** to reset or **G** to browse. Drag on the canvas to place focus, zoom, lighting and flare centres.
- **Filter → Distort** includes Liquify, Grid warp, Vanishing point and Adaptive wide angle. They edit the current raster layer. Perspective planes and guides last until Apply or Cancel. Copy pixels in Paint before using Displace, Paste alpha or Match colour.
- **Canvas → Canvas size** resizes by pixels or percent. Choose nearest neighbour for pixel art or turn scaling off to crop or extend from any of nine anchors.
- **Canvas → Content-aware scale** resizes artwork within the canvas. Use a selection to protect a subject or favour removal.
- **Filter → Layer filters** works on raster layers, vector layers and folders across frames. Add filters with **+**. They run from top to bottom. Reorder with the arrows, switch individual filters off with the eye, or set their blend mode and opacity. Right-click a step to duplicate it.
- A selection becomes a saved mask for the new filter. Clear **Limit to selection** to remove it. Filters retain their palette, texture or source pixels in the project. Use the refresh control to capture a new reference. **Filter → Apply filters to pixels** bakes the result and rasterizes a vector layer or folder.
- **Save** reuses a location chosen in this tab when the system supports it and the file is unchanged on disk. **Save project as** chooses a new location. Browsers without a file picker download a copy.
- Save a `.paint` project for layers, masks, paths, symbols, selection and animation. Local recovery is best effort. Save a separate copy before clearing browser data.
- **File → Export** writes an exchange format. The Assets tab lets you choose a brush, set, palette or pattern without changing your drawing tools. Choose **Keep Paint project** or **ZIP with project** for an editable copy including hidden content. For public sharing, export a flattened PNG or JPEG with this option off.

## Exchange

Supported formats include PSD, PSB, SAI 1 and 2, Clip Studio, Procreate, Krita, OpenRaster, XCF, Aseprite, SVG, PDF, EPS, OpenDocument, TIFF, EXR, PNG, JPEG, WebP, GIF and APNG. Paint opens PDF-compatible Illustrator artwork and older PostScript drawings. Illustrator 7 export preserves visible paths and layers on the current frame, outlines text and flattens transparency with the layers below it. Some readers position radial gradients differently.

PSD and PSB support editable path masks, layer styles and horizontal point text with a matching font. Box text, warped type and unsupported character runs open as pixels. Paint keeps one instance of each style per layer. For animation, use Aseprite or Krita to exchange layered frames, or export GIF or APNG for playback. Keep a Paint project for editing character styles, text paths, custom brushes and effects.

Export one Krita brush as a `.kpp` with embedded tips and textures or a full set as a `.bundle`. Clip Studio brush and group exchange (`.sut`, `.sutg`) is experimental. A GIMP `.gtp` references custom tips by name. Export the matching `.gbr` or `.gih` alongside it. A `.ptset` keeps Paint’s original presets.

Krita exchange keeps static path layers when possible. Animation, masks or effects on a vector layer can turn it into image frames. Clone layers open as independent copies. OpenRaster exports the current frame.

The canvas uses 8-bit RGBA. Other editors’ effects, text, brushes and timelines may be approximated or rasterized. SAI linework and CLIP export are experimental. CLIP saves the current frame as raster layers, folders and masks. Availability of additional system codecs varies by device.
