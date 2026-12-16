#define OBJECT_FILTERS(Y) \
  Y(F_ALPHACUT,"Alpha threshold","Object/Masks",0,{"Threshold",0,255,128,'n'},{"Softness",0,100},{"Strength",0,100,100}) \
  Y(F_FEATHER,"Feather object","Object",0,{"Radius",0,60,4,'r'},{"Strength",0,100,100},{"Inside only",0,1,0,'b'}) \
  Y(F_SHIFTEDGE,"Shift edge","Object",0,{"Distance",-64,64,3,'p'},{"Softness",0,24,0,'r'},{"Strength",0,100,100}) \
  Y(F_STICKER,"Sticker outline","Object",0,{"Size",1,96,6,'p'},{"Gap",0,48,2,'p'},{"Softness",0,24,0,'r'}) \
  Y(F_INSHADOW,"Inner shadow","Object",0,{"Distance",0,96,5,'p'},{"Angle",-180,180,45,'d'},{"Radius",0,60,5,'r'}) \
  Y(F_LONGSHADOW,"Long shadow","Object",0,{"Length",1,384,36,'p'},{"Angle",-180,180,45,'d'},{"Fade",0,100,25}) \
  Y(F_BEVEL,"Bevel object","Object",0,{"Width",1,64,6,'p'},{"Light angle",-180,180,-135,'d'},{"Depth",0,100,65}) \
  Y(F_REFLECT,"Reflection","Object",0,{"Height",1,100,65},{"Gap",0,160,4,'p'},{"Opacity",0,100,55}) \
  Y(F_WALPHA,"White to alpha","Colour/Transparency",0,{"Tolerance",0,100},{"Recover ink",0,100,100},{"Strength",0,100,100}) \
  Y(F_BALPHA,"Black to alpha","Colour/Transparency",0,{"Tolerance",0,100},{"Recover ink",0,100,100},{"Strength",0,100,100}) \
  Y(F_KEYCOLOUR,"Colour key","Colour/Transparency",0,{"Tolerance",0,100,8},{"Softness",0,100,24},{"Remove spill",0,100,100}) \
  Y(F_DEFRINGE,"Defringe","Cleanup",0,{"Width",1,48,3,'p'},{"Core alpha",1,255,240,'n'},{"Strength",0,100,100}) \
  Y(F_AAEDGE,"Anti-alias edges","Cleanup",0,{"Strength",0,100,75},{"Threshold",0,255,32,'n'}) \
  Y(F_ISLANDS,"Remove specks","Cleanup",0,{"Max pixels",1,2048,12,'n'},{"Min alpha",1,255,1,'n'},{"Connect corners",0,1,1,'b'}) \
  Y(F_DUST,"Dust and scratches","Cleanup",0,{"Radius",1,6,2,'p'},{"Threshold",0,255,24,'n'},{"Strength",0,100,100}) \
  Y(F_MINIMUM,"Minimum","Cleanup",0,{"Radius",1,64,1,'p'},{"Strength",0,100,100},{"Include alpha",0,1,0,'b'}) \
  Y(F_MAXIMUM,"Maximum","Cleanup",0,{"Radius",1,64,1,'p'},{"Strength",0,100,100},{"Include alpha",0,1,0,'b'})
#define WARP_FILTERS(Y) \
  Y(F_POLAR,"Polar coordinates","Distort/Geometry",0,{"Inverse",0,1,0,'b'},{"Rotation",-180,180,0,'d'},{"Radius",10,200,100}) \
  Y(F_SPHERE,"Spherize","Distort/Geometry",0,{"Amount",-100,100,70},{"Radius",1,100,95},{"Elongation",-100,100}) \
  Y(F_PINCH,"Pinch","Distort/Geometry",0,{"Amount",-100,100,60},{"Radius",1,100,90},{"Falloff",0,100,45}) \
  Y(F_LENS,"Lens correction","Distort/Geometry",0,{"Curvature",-100,100,25},{"Scale",25,200,100},{"Vertical",-100,100}) \
  Y(F_WAVE,"Wave","Distort",0,{"Amplitude",0,96,12,'r'},{"Wavelength",2,400,100,'p'},{"Angle",-180,180,0,'d'}) \
  Y(F_GLASS,"Glass","Distort/Glass",0,{"Distortion",0,64,13,'r'},{"Texture",2,96,12,'p'},{"Roughness",0,100,30}) \
  Y(F_OCEAN,"Ocean ripple","Distort",0,{"Height",0,64,12,'r'},{"Size",2,96,18,'p'},{"Wind",-180,180,15,'d'}) \
  Y(F_ZIGZAG,"Zigzag","Distort",0,{"Amount",-100,100,35},{"Ridges",1,32,6,'n'},{"Radius",1,100,90}) \
  Y(F_KALEIDO,"Kaleidoscope","Distort",0,{"Segments",2,32,7,'n'},{"Rotation",-180,180,0,'d'},{"Zoom",25,300,115}) \
  Y(F_DENT,"Dents","Distort",0,{"Amount",0,120,22,'r'},{"Size",4,300,75,'p'},{"Seed",0,100,42,'n'}) \
  Y(F_FROST,"Frosted glass","Distort/Glass",0,{"Radius",0,64,5,'r'},{"Blend",0,100,85},{"Seed",0,100,11,'n'}) \
  Y(F_TILEGLASS,"Tile reflection","Distort/Glass",0,{"Tile size",2,300,48,'p'},{"Curvature",-100,100,45},{"Angle",-180,180,25,'d'}) \
  Y(F_PERSPECTIVE,"Perspective","Distort/Geometry",0,{"Horizontal",-100,100,15},{"Vertical",-100,100,30},{"Scale",25,200,90}) \
  Y(F_FACET,"Crystallize","Pixelate",0,{"Size",2,96,14,'p'},{"Irregularity",0,100,80},{"Seed",0,100,22,'n'})
#define TEXTURE_FILTERS(Y) \
  Y(F_STAINED,"Stained glass","Texture",0,{"Cell size",4,96,22,'p'},{"Lead width",0,12,2,'p'},{"Light",0,100,55}) \
  Y(F_CRAQUELURE,"Craquelure","Texture",0,{"Crack spacing",4,96,18,'p'},{"Depth",0,100,58},{"Light angle",-180,180,35,'d'}) \
  Y(F_TILEMOSAIC,"Mosaic tiles","Texture",0,{"Tile size",4,96,16,'p'},{"Grout width",0,12,2,'p'},{"Relief",0,100,60}) \
  Y(F_PATCHWORK,"Patchwork","Texture",0,{"Patch size",4,96,12,'p'},{"Stitching",0,100,62},{"Relief",0,100,45}) \
  Y(F_WOVEN,"Woven canvas","Texture",0,{"Thread width",1,18,2,'p'},{"Relief",0,100,35},{"Angle",-180,180,0,'d'}) \
  Y(F_SANDSTONE,"Sandstone","Texture",0,{"Grain size",1,24,3,'p'},{"Relief",0,100,42},{"Light angle",-180,180,45,'d'}) \
  Y(F_COLOURSCREEN,"Colour halftone","Pixelate",0,{"Dot size",2,64,8,'p'},{"Angle",-180,180,15,'d'},{"Black ink",0,100,60}) \
  Y(F_MEZZOTINT,"Mezzotint","Pixelate",0,{"Grain",1,12,2,'p'},{"Line length",1,64,3,'p'},{"Colour",0,100,10}) \
  Y(F_SHATTER,"Shatter","Pixelate",0,{"Shard size",4,96,20,'p'},{"Distance",0,96,14,'r'},{"Seed",0,100,27,'n'}) \
  Y(F_HEXPIXEL,"Hexagonal pixels","Pixelate",0,{"Size",2,96,16,'p'},{"Gap",0,100,8},{"Angle",-180,180,0,'d'}) \
  Y(F_WINDBLAST,"Wind","Stylise",0,{"Length",1,160,36,'p'},{"Strength",0,100,65},{"From right",0,1,0,'b'}) \
  Y(F_DIFFUSION,"Diffuse","Stylise",0,{"Radius",1,24,4,'p'},{"Light bias",-100,100,0},{"Seed",0,100,23,'n'}) \
  Y(F_EXTRUDE,"Extrude","Stylise",0,{"Block size",2,96,14,'p'},{"Depth",0,96,28,'p'},{"Angle",-180,180,45,'d'}) \
  Y(F_TRACELEVEL,"Trace contour","Stylise/Edges",0,{"Level",0,255,128,'n'},{"Width",1,16,2,'p'},{"Upper",0,1,0,'b'}) \
  Y(F_SOLARISE,"Solarise","Stylise",0,{"Threshold",0,255,128,'n'},{"Strength",0,100,100},{"Colour",0,100,50})
#define ART_FILTERS(Y) \
  Y(F_OILPAINT,"Oil painting","Artistic",0,{"Brush size",1,20,5,'p'},{"Blending",0,100,30},{"Relief",0,100,35}) \
  Y(F_CUTOUT,"Cutout","Artistic",0,{"Colours",2,24,8,'n'},{"Smoothing",0,14,3,'p'},{"Detail",0,100,40}) \
  Y(F_WATERCOLOUR,"Watercolour","Artistic",0,{"Spread",1,20,5,'p'},{"Pigment",0,100,55},{"Paper",0,100,35}) \
  Y(F_PALETTEKNIFE,"Palette knife","Artistic",0,{"Blade size",2,36,8,'p'},{"Angle",-90,90,-35,'d'},{"Relief",0,100,50}) \
  Y(F_SPONGE,"Sponge","Artistic",0,{"Pore size",1,18,4,'p'},{"Contrast",0,100,45},{"Absorption",0,100,60}) \
  Y(F_POINTILLISM,"Pointillism","Artistic",0,{"Dot size",2,36,7,'p'},{"Coverage",0,100,86},{"Variation",0,100,45}) \
  Y(F_COLOUREDPENCIL,"Coloured pencil","Artistic",0,{"Stroke length",2,36,12,'p'},{"Pressure",0,100,68},{"Paper",0,100,45}) \
  Y(F_POSTEREDGE,"Poster edges","Artistic",0,{"Levels",2,16,6,'n'},{"Thickness",1,7,2,'p'},{"Ink",0,100,68}) \
  Y(F_COMIC,"Comic print","Artistic",0,{"Screen size",2,24,6,'p'},{"Ink",0,100,74},{"Saturation",0,100,64}) \
  Y(F_NEON,"Neon glow","Artistic",0,{"Radius",1,36,8,'r'},{"Glow",0,100,65},{"Hue",-180,180,-155,'d'}) \
  Y(F_PENCILSKETCH,"Pencil sketch","Sketch",0,{"Tip size",1,16,4,'r'},{"Pressure",0,100,58},{"Shading",0,100,32}) \
  Y(F_INKSKETCH,"Ink sketch","Sketch",0,{"Outline",0,100,58},{"Colour",0,100,65},{"Detail",0,100,65}) \
  Y(F_CHARCOAL,"Chalk and charcoal","Sketch",0,{"Charcoal",0,100,60},{"Chalk",0,100,64},{"Grain",0,100,55}) \
  Y(F_LINOCUT,"Linocut","Sketch",0,{"Spacing",2,32,7,'p'},{"Ink",0,100,60},{"Angle",-90,90,-20,'d'}) \
  Y(F_PHOTOCOPY,"Photocopy","Sketch",0,{"Detail",0,100,60},{"Toner",0,100,58},{"Speckle",0,100,20}) \
  Y(F_TORN,"Torn edges","Sketch",0,{"Threshold",0,255,121,'n'},{"Roughness",0,100,55},{"Depth",0,100,50}) \
  Y(F_GRAPHICPEN,"Graphic pen","Sketch",0,{"Stroke length",2,36,12,'p'},{"Ink",0,100,54},{"Angle",-90,90,-45,'d'}) \
  Y(F_DRYBRUSH,"Dry brush","Artistic/Brush strokes",0,{"Brush size",1,20,5,'p'},{"Bristles",0,100,55},{"Texture",0,100,45}) \
  Y(F_CROSSHATCH,"Crosshatch","Artistic/Brush strokes",0,{"Spacing",2,24,5,'p'},{"Angle",-90,90,35,'d'},{"Strength",0,100,78}) \
  Y(F_ANGLED,"Angled strokes","Artistic/Brush strokes",0,{"Length",2,48,13,'p'},{"Angle",-90,90,45,'d'},{"Contrast",0,100,48}) \
  Y(F_SPRAYED,"Sprayed strokes","Artistic/Brush strokes",0,{"Length",2,48,12,'p'},{"Angle",-90,90,-45,'d'},{"Scatter",0,100,60}) \
  Y(F_SPATTER,"Spatter","Artistic/Brush strokes",0,{"Radius",1,36,8,'p'},{"Density",0,100,52},{"Smoothness",0,100,22}) \
  Y(F_SUMIE,"Sumi-e","Artistic/Brush strokes",0,{"Brush size",1,20,6,'p'},{"Ink",0,100,64},{"Wash",0,100,52}) \
  Y(F_ACCENTED,"Accented edges","Stylise/Edges",0,{"Width",1,18,3,'r'},{"Brightness",-100,100,60},{"Smoothness",0,100,25})
#define PHOTO_FILTERS(Y) \
  Y(F_SHLIGHT,"Shadows and highlights","Light and tone",0,{"Shadows",-100,100,35},{"Highlights",-100,100,20},{"Radius",0,60,14,'r'}) \
  Y(F_CLARITY,"Clarity","Light and tone",0,{"Amount",-100,100,40},{"Radius",1,60,12,'r'},{"Midtones",0,100,65}) \
  Y(F_HIGHPASS,"High pass","Detail",0,{"Radius",0,60,3,'r'},{"Contrast",0,100,25},{"Colour",0,100,100}) \
  Y(F_EDGESHARP,"Sharpen edges","Detail",0,{"Amount",0,100,50},{"Radius",1,8,1,'p'},{"Threshold",0,255,14,'n'}) \
  Y(F_DENOISE,"Reduce noise","Detail/Noise",0,{"Strength",0,100,80},{"Range",1,100,28},{"Radius",1,4,2,'p'}) \
  Y(F_PORTRAIT,"Soften portrait","Photo",0,{"Softness",0,100,55},{"Warmth",-100,100,18},{"Radius",0,60,5,'r'}) \
  Y(F_REDEYE,"Red eye removal","Photo",0,{"Tolerance",0,100,48},{"Darken",0,100,30},{"Strength",0,100,100}) \
  Y(F_WHITEBAL,"White balance","Photo",0,{"Warmth",-100,100,20},{"Tint",-100,100,0},{"Keep light",0,1,1,'b'}) \
  Y(F_PHOTO,"Photo filter","Photo",0,{"Density",0,100,35},{"Keep light",0,1,1,'b'}) \
  Y(F_SPLIT,"Split toning","Photo",0,{"Shadows",0,360,215,'d'},{"Highlights",0,360,38,'d'},{"Strength",0,100,35}) \
  Y(F_BLEACH,"Bleach bypass","Photo",0,{"Amount",0,100,68},{"Desaturate",0,100,55},{"Contrast",0,100,55}) \
  Y(F_CROSS,"Cross process","Photo",0,{"Amount",0,100,65},{"Contrast",-100,100,22},{"Cast",-100,100,35}) \
  Y(F_MIXGRAY,"Monochrome","Colour",0,{"Red",-200,200,40},{"Green",-200,200,45},{"Blue",-200,200,15}) \
  Y(F_HUERANGE,"Target hue","Colour",0,{"Hue",0,360,0,'d'},{"Saturation",-100,100,40},{"Lightness",-100,100,0}) \
  Y(F_DUO,"Duotone","Colour/Map",0,{"Balance",-100,100,0},{"Overlap",0,100,40},{"Amount",0,100,100}) \
  Y(F_FLARE,"Lens flare","Photo/Light",0,{"Brightness",0,100,54},{"Centre X",-100,100,-42},{"Centre Y",-100,100,-54}) \
  Y(F_RAYS,"Light rays","Photo/Light",0,{"Strength",0,100,60},{"Centre X",-100,100,0},{"Centre Y",-100,100,-60})
#define BLUR_FILTERS(Y) \
  Y(F_BOXBLUR,"Box blur","Blur",0,{"Radius",0,128,6,'p'}) \
  Y(F_SURFACE,"Surface blur","Blur",0,{"Radius",0,64,10,'p'},{"Threshold",1,255,30,'n'}) \
  Y(F_SMARTBLUR,"Smart blur","Blur",0,{"Radius",0,32,5,'p'},{"Threshold",1,255,26,'n'},{"Edges only",0,1,0,'b'}) \
  Y(F_LENSBLUR,"Lens blur","Blur/Focus",0,{"Radius",0,60,10,'p'},{"Blades",3,12,6,'n'},{"Highlights",0,100,35}) \
  Y(F_BOKEH,"Bokeh blur","Blur/Focus",0,{"Radius",0,60,12,'p'},{"Gamma",100,500,220},{"Highlights",0,100,15}) \
  Y(F_SHAPEBLUR,"Shape blur","Blur/Focus",0,{"Radius",0,48,14,'p'},{"Points",3,12,5,'n'},{"Inset",0,90,55}) \
  Y(F_SPINBLUR,"Spin blur","Blur/Movement",0,{"Angle",0,180,15,'d'},{"Centre X",-100,100},{"Centre Y",-100,100}) \
  Y(F_PATHBLUR,"Path blur","Blur/Movement",0,{"Length",0,128,36,'p'},{"Angle",-180,180,20,'d'},{"Bend",-100,100,45}) \
  Y(F_FRAGMENT,"Fragment blur","Blur/Movement",0,{"Distance",0,100,8,'p'},{"Fragments",2,16,4,'n'},{"Angle",-180,180,0,'d'}) \
  Y(F_SKETCHBLUR,"Sketch blur","Blur",0,{"Radius",0,48,9,'p'},{"Percentile",0,100,50},{"Smoothness",0,100,40}) \
  Y(F_FIELD,"Field blur","Blur/Focus",0,{"Near blur",0,48,0,'p'},{"Far blur",0,48,16,'p'},{"Angle",-180,180,-90,'d'}) \
  Y(F_IRIS,"Iris blur","Blur/Focus",0,{"Radius",0,48,14,'p'},{"Focus",0,90,28},{"Oval",-100,100,25}) \
  Y(F_TILT,"Tilt-shift","Blur/Focus",0,{"Radius",0,48,14,'p'},{"Focus",0,90,20},{"Angle",-180,180,0,'d'})
#define RENDER_FILTERS(Y) \
  Y(F_CLOUDS,"Clouds","Render",0,{"Scale",4,512,112,'p'},{"Contrast",0,100,45},{"Seed",0,999,17,'n'}) \
  Y(F_DIFFCLOUDS,"Difference clouds","Render",0,{"Scale",4,512,94,'p'},{"Contrast",0,100,64},{"Seed",0,999,47,'n'}) \
  Y(F_FIBRES,"Fibres","Render/Patterns",0,{"Length",2,256,65,'p'},{"Variance",0,100,57},{"Seed",0,999,38,'n'}) \
  Y(F_WOOD,"Wood grain","Render/Patterns",0,{"Ring width",3,80,14,'p'},{"Knots",0,100,55},{"Seed",0,999,59,'n'}) \
  Y(F_MARBLE,"Marble","Render/Patterns",0,{"Scale",10,512,144,'p'},{"Veining",0,100,60},{"Seed",0,999,41,'n'}) \
  Y(F_SMOKE,"Smoke","Render",0,{"Scale",8,512,121,'p'},{"Turbulence",0,100,64},{"Seed",0,999,51,'n'}) \
  Y(F_FIRE,"Fire","Render",0,{"Height",1,100,75},{"Turbulence",0,100,62},{"Seed",0,999,89,'n'}) \
  Y(F_STARFIELD,"Star field","Render",0,{"Density",1,100,49},{"Nebula",0,100,65},{"Seed",0,999,12,'n'}) \
  Y(F_CELLS,"Cellular noise","Render/Patterns",0,{"Cell size",3,256,32,'p'},{"Edges",0,100,52},{"Seed",0,999,42,'n'}) \
  Y(F_PERLIN,"Seamless Perlin noise","Render/Patterns",0,{"Frequency",1,32,5,'n'},{"Detail",0,100,40},{"Seed",0,999,22,'n'}) \
  Y(F_MANDELBROT,"Mandelbrot","Render/Fractals",0,{"Zoom",0,100,24},{"Iterations",12,240,76,'n'},{"Hue",-180,180,0,'d'}) \
  Y(F_GRID,"Grid","Render/Patterns",0,{"Spacing",2,256,24,'p'},{"Line width",1,32,1,'p'},{"Angle",-90,90,0,'d'}) \
  Y(F_BRICKS,"Brickwork","Render/Patterns",0,{"Width",8,320,76,'p'},{"Mortar",1,32,4,'p'},{"Seed",0,999,26,'n'}) \
  Y(F_WEAVE,"Woven fabric","Render/Patterns",0,{"Thread width",2,64,8,'p'},{"Relief",0,100,70},{"Seed",0,999,71,'n'})
#define EDGE_FILTERS(Y) \
  Y(F_GLOWEDGE,"Glowing edges","Stylise/Edges",0,{"Width",1,16,2,'p'},{"Brightness",0,100,55},{"Smooth",0,12,1,'r'}) \
  Y(F_DIFFGLOW,"Diffuse glow","Photo/Light",0,{"Grain",0,100,25},{"Glow",0,100,55},{"Clear",0,100,45}) \
  Y(F_TONEOUT,"Tonal outline","Stylise/Edges",0,{"Thickness",1,16,2,'p'},{"Intensity",0,100,60},{"Colour",0,100,0}) \
  Y(F_RELIEF,"Relief","Stylise",0,{"Angle",-180,180,45,'d'},{"Depth",0,100,50},{"Distance",1,16,2,'p'}) \
  Y(F_DIREC,"Directional edge detect","Stylise/Edges",0,{"Angle",-180,180,45,'d'},{"Strength",0,100,60},{"Colour",0,100,75}) \
  Y(F_PGLOW,"Photo glow","Photo/Light",0,{"Radius",0,60,8,'r'},{"Brightness",-100,100,10},{"Contrast",-100,100,20}) \
  Y(F_DEINTER,"De-interlace","Photo/Video",0,{"Keep even",0,1,0,'b'},{"Interpolate",0,1,1,'b'}) \
  Y(F_NTSC,"NTSC colours","Photo/Video",0,{"Strength",0,100,100})
#define DETAIL_FILTERS(Y) \
  Y(F_AVERAGE,"Average","Blur",0,{"Amount",0,100,100}) \
  Y(F_DESPECKLE,"Despeckle","Detail/Noise",0,{"Strength",0,100,85},{"Threshold",1,100,25,'n'},{"Passes",1,4,1,'n'}) \
  Y(F_SMARTSHARP,"Smart sharpen","Detail",0,{"Amount",0,300,100},{"Radius",0,6,1.2f,'r'},{"Reduce noise",0,100,12}) \
  Y(F_GAUSSNOISE,"Add Gaussian noise","Detail/Noise",0,{"Amount",0,100,10},{"Colour",0,100},{"Coverage",0,100,100}) \
  Y(F_UNINOISE,"Add uniform noise","Detail/Noise",0,{"Amount",0,100,12},{"Colour",0,100},{"Coverage",0,100,100}) \
  Y(F_IMPULSE,"Salt and pepper","Detail/Noise",0,{"Coverage",0,100,4},{"Salt",0,100,50},{"Strength",0,100,100}) \
  Y(F_SHOTNOISE,"Shot noise","Detail/Noise",0,{"Amount",0,100,24},{"Colour",0,100,40},{"Coverage",0,100,100})
#define SAMPLE_FILTERS(Y) \
  Y(F_OFFSET,"Offset","Distort",0,{"Horizontal",-4096,4096,32,'p'},{"Vertical",-4096,4096,0,'p'},{"Edges",0,2,0,'w'}) \
  Y(F_DISPLACE,"Displace","Distort",0,{"Red (X)",-256,256,24,'r'},{"Green (Y)",-256,256,24,'r'},{"Edges",0,2,0,'w'}) \
  Y(F_SHEAR,"Shear","Distort/Geometry",0,{"Amount",-100,100,100},{"Vertical",0,1,0,'b'},{"Edges",0,2,0,'w'}) \
  Y(F_POLARINV,"Polar inversion","Distort/Geometry",0,{"Amount",-100,100,100},{"Radius",1,200,100},{"Rotation",-180,180,0,'d'}) \
  Y(F_STRAIGHTEN,"Straighten","Distort/Geometry",0,{"Angle",-45,45,2,'d'},{"Auto-scale",0,1,1,'b'},{"Extra zoom",0,100}) \
  Y(F_TILES,"Tiles","Stylise",0,{"Tile size",2,256,32,'p'},{"Offset",0,100,36},{"Seed",0,100,17,'n'}) \
  Y(F_FACETCOLOUR,"Facet","Pixelate",0,{"Size",2,64,12,'p'},{"Tolerance",0,100,18},{"Strength",0,100,100}) \
  Y(F_SEAMS,"Blend seams","Texture",0,{"Horizontal",0,50,15},{"Vertical",0,50,15},{"Strength",0,100,100})
#define MATERIAL_FILTERS(Y) \
  Y(F_JULIA,"Julia fractal","Render/Fractals",0,{"Zoom",0,100,4},{"Real",-100,100,-78,'n'},{"Imaginary",-100,100,14,'n'}) \
  Y(F_TURBULENCE,"Turbulence","Render",0,{"Scale",4,512,104,'p'},{"Roughness",0,100,63},{"Seed",0,999,18,'n'}) \
  Y(F_POINTLIGHT,"Point light","Render/Lighting",0,{"Radius",1,200,82},{"Intensity",0,200,118},{"Relief",-100,100,46}) \
  Y(F_DIRLIGHT,"Directional light","Render/Lighting",0,{"Angle",-180,180,-135,'d'},{"Elevation",1,90,40,'d'},{"Relief",-100,100,50}) \
  Y(F_SPOTLIGHT,"Spotlight","Render/Lighting",0,{"Angle",-180,180,38,'d'},{"Cone",5,85,41,'d'},{"Relief",-100,100,48}) \
  Y(F_TEXTURIZER,"Texturizer","Texture",0,{"Scale",10,500,100},{"Relief",-100,100,44},{"Angle",-180,180,-135,'d'}) \
  Y(F_SOFTGRAIN,"Soft grain","Texture/Grain",0,{"Intensity",0,100,42},{"Contrast",0,100,25},{"Seed",0,999,38,'n'}) \
  Y(F_SPRINKLES,"Sprinkles","Texture/Grain",0,{"Intensity",0,100,49},{"Contrast",0,100,38},{"Seed",0,999,57,'n'}) \
  Y(F_CLUMPGRAIN,"Clumped grain","Texture/Grain",0,{"Intensity",0,100,52},{"Contrast",0,100,31},{"Seed",0,999,71,'n'}) \
  Y(F_CONTRASTGRAIN,"Contrasty grain","Texture/Grain",0,{"Intensity",0,100,38},{"Contrast",0,100,55},{"Seed",0,999,81,'n'}) \
  Y(F_LARGEGRAIN,"Enlarged grain","Texture/Grain",0,{"Intensity",0,100,53},{"Size",2,64,7,'p'},{"Seed",0,999,62,'n'}) \
  Y(F_STIPPLE,"Stippled grain","Texture/Grain",0,{"Intensity",0,100,65},{"Contrast",0,100,66},{"Seed",0,999,54,'n'}) \
  Y(F_HGRAIN,"Horizontal grain","Texture/Grain",0,{"Intensity",0,100,43},{"Length",2,200,58,'p'},{"Seed",0,999,20,'n'}) \
  Y(F_VGRAIN,"Vertical grain","Texture/Grain",0,{"Intensity",0,100,43},{"Length",2,200,58,'p'},{"Seed",0,999,20,'n'}) \
  Y(F_SPECKLE,"Speckled grain","Texture/Grain",0,{"Intensity",0,100,46},{"Contrast",0,100,50},{"Seed",0,999,93,'n'})
#define PRINT_FILTERS(Y) \
  Y(F_PLASTIC,"Plastic wrap","Artistic",0,{"Highlight",0,100,67},{"Detail",0,100,64},{"Smoothness",0,100,32}) \
  Y(F_DAUBS,"Paint daubs","Artistic",0,{"Brush size",2,40,9,'p'},{"Sharpness",0,100,55},{"Brush",0,3,2,'j'}) \
  Y(F_PASTELS,"Rough pastels","Artistic",0,{"Stroke length",2,36,10,'p'},{"Relief",0,100,46},{"Texture",0,3,0,'t'}) \
  Y(F_FRESCO,"Fresco","Artistic",0,{"Brush size",2,32,8,'p'},{"Detail",0,100,58},{"Texture",0,100,42}) \
  Y(F_SMUDGE,"Smudge stick","Artistic",0,{"Length",1,36,9,'p'},{"Pressure",0,100,62},{"Angle",-90,90,-42,'d'}) \
  Y(F_UNDERPAINT,"Underpainting","Artistic",0,{"Brush size",1,24,6,'p'},{"Coverage",0,100,65},{"Texture",0,3,1,'t'}) \
  Y(F_DARKSTROKES,"Dark strokes","Artistic/Brush strokes",0,{"Balance",0,100,52},{"Dark ink",0,100,55},{"Light ink",0,100,46}) \
  Y(F_INKOUTLINES,"Ink outlines","Stylise/Edges",0,{"Stroke length",1,16,4,'p'},{"Dark ink",0,100,68},{"Light ink",0,100,44}) \
  Y(F_CHROME,"Chrome","Sketch",0,{"Detail",0,100,48},{"Smoothness",0,100,34},{"Polish",0,100,77}) \
  Y(F_BASRELIEF,"Bas relief","Sketch",0,{"Depth",0,100,58},{"Smoothness",0,100,40},{"Light angle",-180,180,-45,'d'}) \
  Y(F_COAL,"Charcoal","Sketch",0,{"Width",1,16,4,'p'},{"Detail",0,100,55},{"Pressure",0,100,53}) \
  Y(F_STAMP,"Stamp","Sketch",0,{"Balance",0,100,50},{"Smoothness",0,100,40},{"Wear",0,100,18}) \
  Y(F_HALFPAT,"Halftone pattern","Sketch",0,{"Size",2,48,7,'p'},{"Contrast",0,100,68},{"Pattern",0,2,1,'h'}) \
  Y(F_CONTE,"Conté crayon","Sketch",0,{"Dark ink",0,100,65},{"Light ink",0,100,58},{"Texture",0,3,3,'t'}) \
  Y(F_NOTEPAPER,"Note paper","Sketch",0,{"Balance",0,100,50},{"Grain",0,100,46},{"Relief",0,100,55}) \
  Y(F_PLASTER,"Plaster","Sketch",0,{"Balance",0,100,52},{"Smoothness",0,100,45},{"Light angle",-180,180,-36,'d'}) \
  Y(F_RETICULATION,"Reticulation","Sketch",0,{"Cell size",1,18,4,'p'},{"Dark ink",0,100,64},{"Light ink",0,100,60}) \
  Y(F_WATERPAPER,"Water paper","Sketch",0,{"Fibre length",1,40,12,'p'},{"Brightness",0,100,55},{"Contrast",0,100,54})
#define MAP_FILTERS(Y) \
  Y(F_GRAYALPHA,"Grey to alpha","Colour/Transparency",0,{"Strength",0,100,100},{"Invert",0,1,0,'b'},{"Use ink",0,1,0,'b'}) \
  Y(F_ALPHAGRAY,"Alpha to grey","Colour/Transparency",0,{"Strength",0,100,100},{"Invert",0,1,0,'b'}) \
  Y(F_PASTEALPHA,"Paste alpha","Object/Masks",0,{"Use luminance",0,1,0,'b'},{"Invert",0,1,0,'b'},{"Fit to layer",0,1,1,'b'}) \
  Y(F_LAYERALPHA,"Mask from layer below","Object/Masks",0,{"Strength",0,100,100},{"Use luminance",0,1,1,'b'},{"Invert",0,1,0,'b'}) \
  Y(F_MATCHCOLOUR,"Match colour","Colour/Map",0,{"Amount",0,100,100},{"Contrast",0,100,100},{"Layer below",0,1,0,'b'}) \
  Y(F_REPLACE,"Replace colour","Colour/Map",0,{"Tolerance",0,100,18},{"Softness",0,100,12},{"Keep light",0,1,1,'b'}) \
  Y(F_CMY,"Selective inks","Colour",0,{"Cyan",-100,100,20},{"Magenta",-100,100,0},{"Yellow",-100,100,0}) \
  Y(F_PALETTEMAP,"Palette map","Colour/Map",0,{"Amount",0,100,100},{"By lightness",0,1,0,'b'},{"Reverse",0,1,0,'b'}) \
  Y(F_FLOYD,"Floyd-Steinberg","Colour/Map",0,{"Levels",2,32,2,'n'},{"Diffusion",0,100,100},{"Use palette",0,1,0,'b'})
#define SPECIAL_FILTERS(Y) \
  Y(F_CUSTOM,"Custom kernel","Detail",0,{"Scale",-999,999,1,'f'},{"Offset",-255,255,0,'n'},{"Edges",0,2,1,'w'}) \
  Y(F_CURVES,"Curves","Light and tone",0,{0}) \
  Y(F_SELCOLOR,"Selective colour","Colour",0,{"Relative",0,1,1,'b'}) \
  Y(F_MIXER,"Channel mixer","Colour",0,{"Monochrome",0,1,0,'b'},{"Preserve luminosity",0,1,0,'b'})
#define EXTRA_FILTERS(Y) OBJECT_FILTERS(Y) WARP_FILTERS(Y) TEXTURE_FILTERS(Y) ART_FILTERS(Y) PHOTO_FILTERS(Y) BLUR_FILTERS(Y) RENDER_FILTERS(Y) EDGE_FILTERS(Y) DETAIL_FILTERS(Y) SAMPLE_FILTERS(Y) MATERIAL_FILTERS(Y) PRINT_FILTERS(Y) MAP_FILTERS(Y) SPECIAL_FILTERS(Y)
#define FX_FAMILIES(X) X(obj,F_MAXIMUM) X(warp,F_FACET) X(texture,F_SOLARISE) X(art,F_ACCENTED) X(photo,F_RAYS) X(blur,F_TILT) X(render,F_WEAVE) X(edge,F_NTSC) X(detail,F_SHOTNOISE) X(sample,F_SEAMS) X(material,F_SPECKLE) X(print,F_WATERPAPER) X(map,F_FLOYD)
