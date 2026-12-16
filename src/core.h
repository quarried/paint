#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;
typedef struct { float x, y; } V;
typedef struct { float a, b, c, d, e, f; } M;
typedef struct { int x0, y0, x1, y1; } R;
typedef struct { u32 *p; int w, h; R clip; } Surf;
enum { PX = 6 };
typedef struct { u8 kind; u32 c[2]; M g; u8 n, at[PX]; u32 cx[PX]; } Paint;
enum { P_NONE, P_SOLID, P_LINEAR, P_RADIAL };

#define PREVIOUS_NAME "PaintTM"
#define PROJECT_PATH "Paint/project.paint"
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CL(x, a, b) MIN(MAX(x, a), b)
#define FR(i, n) for (int i = 0; i < (n); i++)
#define RGBA(r, g, b, a) ((u32)(r) | (u32)(g) << 8 | (u32)(b) << 16 | (u32)(a) << 24)
#define CH(c, i) ((c) >> 8 * (i) & 255)
#define ID ((M){1, 0, 0, 1, 0, 0})
#define LEN(a) ((int)(sizeof(a) / sizeof *(a)))

#include "memory.h"

enum { TS = 64 };
typedef struct { int rc; u32 px[TS * TS]; } Tile;
typedef struct { float x, y, ix, iy, ox, oy, w; u8 brk; } Node;
enum { S_PATH, S_TEXT, S_SYM };
enum { TF_BOLD=1, TF_ITALIC=2, TF_UNDER=4, TF_STRIKE=8, TF_CAPS=16, TF_SMALL=32, TF_SUP=64, TF_SUB=128 };
enum { T_SAMPLES=128 };
typedef struct { float len,offset; u32 closed,reverse; V p[T_SAMPLES+1]; } TypeCurve;
typedef struct { float sx,sy,shift,word,bend,indent,gap; u8 flags; } TypeStyle;
typedef struct { u8 cap,join,n; float limit,offset,dash[8]; u8 placement,profile,head,tail; float headscale,tailscale; } LineStyle;
typedef struct {
  u8 kind, closed, sel, nonzero, pathop; Node *n; int nn;
  Paint fill, line; float width;
  u32 runs[16]; TypeCurve *curve; char *text; float size, track, leading; u32 font; u8 align; TypeStyle type;
  int sym, sf; u8 loop;
  M m; float alpha; u32 tint;
  float blur, glow, shadow; u32 fxcol;
  LineStyle stroke;
} Shape;
enum { T_MAX=8192 };
static const char *t_str(const Shape *s) { return s->text?s->text:""; }
static char *t_copy(const char *p,int n) {
  if (n<=0 || n>T_MAX) return 0;
  char *r=malloc(n+1);
  if (r) memcpy(r,p,n),r[n]=0;
  return r;
}
static void t_splice(Shape *,int,int,int);
static void t_assign(Shape *s,const char *p) {
  char *r=t_copy(p,(int)strlen(p));
  if (r || !*p) {
    const char *old=t_str(s);
    int a=0,b=strlen(old),c=strlen(p);
    while(a<b && old[a]==p[a])a++;
    while(a && (old[a]&192)==128)a--;
    while(b>a && c>a && old[b-1]==p[c-1])b--,c--;
    while((old[b]&192)==128 && (p[c]&192)==128)b++,c++;
    t_splice(s,a,b,c-a),free(s->text),s->text=r;
  }
}
static void shape_free(Shape *s) { free(s->n),free(s->text),free(s->curve); }
typedef struct { int rc; Tile **t; Shape *s; int ns; u32 serial; } Cel;
enum { TW_NONE, TW_MOTION, TW_SHAPE };
enum { ACT_NONE, ACT_STOP, ACT_GOTO };
typedef struct { int f; Cel *c; M m; float alpha, ease; int spin; u8 tween, act; int arg; } Key;
enum { L_RASTER, L_VECTOR, L_FOLDER };
enum { B_NORMAL, B_MULTIPLY, B_SCREEN, B_OVERLAY, B_LUMI, B_SHADE, B_LUMISHADE, B_DARKEN, B_LIGHTEN, B_DIFF, B_HARD, B_SOFT, B_HUE, B_SAT, B_COLOR, B_DODGE, B_BURN, B_EXCLUDE, B_SUB, B_DIVIDE, B_LIGHT, B_VIVID, B_PIN, B_HMIX, B_DARKER, B_LIGHTER, B_PASS, B_N };
#include "layerstyle.h"
enum { FX_LIMIT=32 };
typedef struct { u8 n,x[16],y[16]; } ToneCurve;
typedef union { ToneCurve curve[4]; int16_t m[4][4]; int8_t ink[9][4]; float weights[25]; } Tone;
enum { FA_IMAGE=1,FA_PALETTE,FA_TEXTURE,FA_MASK };
typedef struct { int rc,kind,w,h; M m; u32 serial,p[]; } FxAsset;
typedef struct { u8 kind,mute,blend; u16 pattern; float v[3],mix; Paint ink; Tone data; V point; FxAsset *asset,*mask; } Adjust;
typedef struct { char name[24]; u8 kind, blend, op, vis, lock, alock, clip, src, depth, open, mhide, medit, nfx; Key *k; int nk; u8 *mask; Adjust *fx; LayerStyle *style; Key path; u8 phide,pedit,pinvert,pdensity; float pfeather; } Layer;
static void fx_apply_layer(void);

typedef struct { char name[24]; Layer *l; int nl, nf; } Sym;
typedef struct { int rc,n; u8 data[]; } TimelineMeta;
typedef struct { int first,last,dir,repeat; u32 color; char name[64]; } TimelineTag;
static int timeline_valid(const u8 *,int);
static double timeline_seconds(int f), timeline_elapsed(int f);
static u32 timeline_plays(void);
static void timeline_splice(int at,int delta);
static int timeline_tags(void), timeline_tag(int i, TimelineTag *out), timeline_set_tag(int i, const TimelineTag *tag), timeline_set_ms(int f,int ms);
typedef struct { int w, h; float fps; u32 bg; Sym *s; int ns, cur, lay, f; u8 *sel; u32 rev; char name[96]; TimelineMeta *timing; struct {u16 icon; char name[46];} step; } Doc;
#define TW ((D.w + TS - 1) / TS)
#define TH ((D.h + TS - 1) / TS)

enum { T_PENCIL, T_AIR, T_BRUSH, T_WATER, T_MARKER, T_BLUR, T_ERASER, T_SELPEN, T_SELERASE,
  T_BUCKET, T_GRAD, T_PICK, T_WAND, T_LASSO, T_RECTSEL, T_MOVE,
  T_ARROW, T_SUBSEL, T_WIDTH, T_PEN, T_LINE, T_RECT, T_OVAL, T_STAR, T_VPENCIL, T_VBRUSH, T_TEXT, T_INK,
  T_HAND, T_ZOOM, T_ROTATE, T_STAMP, T_CLONE, T_HEAL, T_DODGE, T_BURN, T_N };
typedef struct {
  float size, minsize, dens, mindens, hard, blend, dilute, persist, space, tex; u8 psize, pdens;
  float angle, round, scatter, jsize, jangle, jround, jdens, jhue, jsat, jval, gscale, taperi, tapero;
  u8 follow, flip, count, wet, mode;
  u16 tip, grain;
  float tsize, tdens;
  u8 tool, pixel; char name[40];
} Brush;
typedef struct { int w, h; u8 *a; u32 *c; } Tip;
typedef struct { float press,plo,phi; } Pressure;
typedef struct { float y[3]; } Response;
enum { INK_FG,INK_BG,INK_GRAD,INK_TILE };
typedef struct { int kind,pattern,opacity,scale,angle,colour,smooth,local,x,y,radial; Paint ramp; } Fill;
enum { SEL_RECT,SEL_OVAL,SEL_ROUND,SEL_ROW,SEL_COLUMN,SEL_N };
typedef struct {
  int tool; u32 col[2]; Brush b[T_ERASER + 3]; int stab;
  Paint fill, line; float width; int sides; float inner, radius; float tsize, track, leading; u32 font; u8 align; TypeStyle type;
  int tol, gap, contig, alllay; float feather;
  int onion, play, loop, onion_side, onion_alpha; double t; int mods, sym;
  Brush fix[4]; int source_set; V source;
  int pixelperfect, wrap, shade, sheet_cols, sheet_gap, sheet_margin, sheet_col, sheet_scale, image_scale, embed;
  int quality; char file[96];
  float tilt, lean, twist;
  int sym_n, mirror, snap; V sym_c;
  float style_alpha, style_blur, style_glow, style_shadow; u32 style_fxcol; int taper,finger,devices;
  Pressure force; Response curve[2]; int sensor,lastpen;float raw;
  float press, plo, phi;
  LineStyle stroke;
  float edge; int outline;
  int marquee,ratio,centred,polygon,hardedge;
  float corner;
  Fill bucket;
} App;
enum { DEV_PEN=1,DEV_TOUCH=2,DEV_PRESSURE=4,DEV_TILT=8,DEV_TWIST=16,DEV_FORCE=32,DEV_ERASER=64 };
enum { MOD_SHIFT = 1, MOD_CTRL = 2, MOD_ALT = 4, MOD_PRECISE = 8 };
enum { K_BACK = 8, K_TAB = 9, K_ENTER = 13, K_ESC = 27, K_DEL = 127, K_LEFT = 256, K_RIGHT, K_UP, K_DOWN, K_HOME, K_END, K_PGUP, K_PGDN, K_F1 };
static Doc D; static App A; static u32 f_gen;
static Brush *tool_brush(int t) {
  if ((unsigned)t <= T_SELERASE) return A.b + t;
  if (t < T_CLONE || t > T_BURN) return A.b;
  Brush *b = A.fix+t-T_CLONE;
  if (!b->size) {
    *b = (Brush){.size=t>=T_DODGE?64:36,.dens=t>=T_DODGE?.4f:1,.mindens=.15f,.minsize=.3f,.psize=1,.pdens=1,.space=.1f,.hard=t==T_CLONE?.7f:.15f};
    strcpy(b->name,((const char *[]){"Clone","Heal","Dodge","Burn"})[t-T_CLONE]);
  }
  return b;
}
#define CS (D.s[D.cur])
#define LY (CS.l[D.lay])

static void dirty(R r);
static void dirty_all(void);
static Cel *cel_new(void); static Cel *cel_ref(Cel *); static void cel_free(Cel *);
static Cel *cel_own(Key *);
static u32 *tile_own(Cel *, int tx, int ty);
static int doc_new(int w, int h); static void doc_free(Doc *); static Doc doc_copy(Doc *);
static int hist_cmd;
static void hist_capture(void),hist_name(int icon,const char *title),tab_branch(Doc *src);
static void undo_push(void); static void undo(void); static void redo(void);
static Key *key_at(Layer *, int f);
static Key *key_cur(void);
static const u32 *composite(void);
static void render_sym(int sym, float f, M m, float alpha, Surf *);
static void cel_draw(Cel *, M m, float alpha, Surf *);
static void ras_down(float x, float y, float p), ras_move(float x, float y, float p), ras_up(void), ras_cancel(void);
static void ras_tick(double dt);
static void ras_overlay(void);
static void brush_stroke(Surf *, const Brush *, const V *pts, const float *pressure, int n, u32 col);
static int pen_active,i_mode,i_opened;
static void tb_store(const void *,int);
typedef struct {float z,rot; V c; int flip,fit,guides[2][16],ng[2],tf0,tag;} TabView;
static int tab_count(void), tab_index(void), tab_dirty(int i), tab_select(int i), tab_close(int i,int discard),tab_reopen(int run);
static const char *tab_name(int i);
static void tab_move(int from,int to), tab_duplicate(void),tab_new(int w,int h,float fps,u32 bg);
static void u_view(TabView *v,int restore);
static float pen_angle(float a);
static float pen_press(float p);
static int snap_fit(const V *in, int n, V **out, int *closed);
static void ras_commit(void);
static void lay_add(int kind), lay_del(void), lay_dup(void), lay_move(int from, int to), lay_merge(void), lay_flatten(void), lay_transfer(void), lay_clear(void), lay_rasterize(void);
enum { MASK_SET, MASK_EDIT, MASK_SELECT, MASK_INVERT, MASK_TOGGLE, MASK_DROP, MASK_APPLY };
static void lay_mask(int op);
static void sel_all(void), sel_none(void), sel_invert(void), sel_grow(int px), sel_from_layer(void);
static void pix_copy(int cut), pix_visible(int copy), pix_paste(void);
static void doc_resize(int w, int h, int scale), doc_flip(int vertical), doc_rot90(int dir), lay_flip(int vertical);
#include "filterlist.h"
#define FX_ENUM(k,...) k,
enum { F_HUE, F_BRIGHT, F_CURVE, F_BLUR, F_SHARP, F_INVERT, F_GRAY, F_LINEART, F_POSTER,
  F_LEVELS, F_AUTO, F_EXPOSE, F_BALANCE, F_VIBRANCE, F_THRESHOLD, F_GRADMAP, F_TINT, F_SEPIA,
  F_GRAIN, F_MOSAIC, F_HALFTONE, F_DITHER, F_MOTION, F_RADIAL, F_BLOOM, F_UNSHARP, F_MEDIAN,
  F_EDGES, F_EMBOSS, F_STROKE, F_SHADOW, F_SWIRL, F_RIPPLE, F_CA, F_VIGNETTE, EXTRA_FILTERS(FX_ENUM) F_N };
#undef FX_ENUM
_Static_assert(F_N<=256,"filter index");
static float r_curve(float x,float a,float b,float c) {
  return CL(x+(1-x)*x*2*(a*(1-x)*(1-x)*1.5f+b*x*(1-x)*4+c*x*x*1.5f),0.f,1.f);
}

static void shapes_draw(Shape *, int n, M m, float alpha, float symframe, Surf *);
static int shape_outline(const Shape *, float tol, V **pts, int **cnt);
static void vec_cache(Cel *);
static int key_eval(Layer *, float f, Cel **out, M *m, float *alpha);
static void f_finish(void);
static void vec_down(float x, float y, float p), vec_move(float x, float y, float p), vec_up(void), vec_cancel(void);
static void vec_tick(double dt);
static int vec_text(int codepoint), vec_key(int k, int mods);
static void vec_overlay(void);
enum {FS_INK=1,FS_FILL=2,FS_WIDTH=4,FS_STROKE=8,FS_FONT=16,FS_SIZE=32,FS_ALIGN=64,FS_SPACE=128,FS_LEAD=256,FS_EDGE=512,FS_TYPE=1024,FS_TYPERESET=2048};
static Shape *vec_sel(void);
static void vec_order(int d), vec_group(void), vec_break(void), vec_copy(int cut), vec_paste(void), vec_selall(int on), vec_smooth(void), vec_straighten(void), vec_align(int how);
static void tl_insert(void), tl_remove(void), tl_key(void), tl_blank(void), tl_clear(void), tl_copy(int cut), tl_paste(void), tl_reverse(void), tl_tween(int kind), tl_movekey(int lay, int from, int to);
static void tl_goto(int f), tl_play(int on), tl_tick(double dt);
static void sym_convert(void), sym_edit(int s), sym_place(int s, float x, float y), sym_del(int s);

static int tip_pick(int,int,float,float,float,float,u32);
static const Tip *tip_get(int id), *grain_get(int id);
static void lib_pattern(R,Fill*),l_capture(int);
static int tip_add(const u8 *a, const u32 *c, int w, int h), grain_add(const u8 *a, int w, int h);
static void brushes_init(void);

enum { LB_BRUSH, LB_COLOR, LB_GRAD, LB_GRAIN, LB_STYLE, LB_CANVAS, LB_N };
typedef struct { char name[40], group[24]; u8 kind, user; int first, n; } Set;
typedef struct { u32 c; char name[28]; } Color;
typedef struct { Paint p; char name[28]; } Grad;
typedef struct { Paint fill, line; float width, alpha, blur, glow, shadow; u32 fxcol; char name[28]; } Style;
typedef struct { int w, h; float fps; u32 bg; char name[40]; } Canvas;
typedef struct { int id; char name[28]; } Grain;
static struct { Set *set; int ns; Brush *brush; Color *color; Grad *grad; Grain *grain; Style *style; Canvas *canvas; int n[LB_N]; } L;
static int set_new(int kind, const char *group, const char *name, int user);
static void lib_add(int kind, const void *item);
static void lib_init(void);
static void lib_use(int kind, int i);
static int lib_palette(const Color **), lib_nearest(u32),lib_fixed(const FxAsset *,u32);
static void lib_pixel(R);
static u32 lib_shade(u32,int);
static void lib_panel(int kind, R r);
static int lib_load(const u8 *, int n); static void lib_save(void);

static void colors_init(void);

typedef struct { u8 *p; int n, cap; } Buf;
typedef struct { const u8 *p; int n, i, err; } Rd;
typedef struct { u32 *p; int w, h; } Img;
static int z_dim(int, int);
static void lib_quantize(Img,int), ras_quantize(int);
static int doc_slice(int w,int h,int gap,int margin,int count,int by_col);
static void put(Buf *, const void *, int n), put8(Buf *, int), put16(Buf *, int), put32(Buf *, u32), put16b(Buf *, int), put32b(Buf *, u32), putfmt(Buf *, const char *, ...);
static int rd8(Rd *), rd16(Rd *), rd16b(Rd *); static u32 rd32(Rd *), rd32b(Rd *); static double rdf64b(Rd *); static const u8 *rdn(Rd *, int n);
static u32 crc(const void *, int n); static void md5(const void *, int n, u8 out[16]);
static u8 *unzlib(const u8 *, int n, int raw, int *out); static void zlib(Buf *, const u8 *, int n, int raw);
static u8 *unpackbits(const u8 *, int n, int want); static u8 *unlzw(const u8 *, int n, int bits, int msb, int *out);
static int zip_at(const u8 *z, int n, int i, char name[256], Rd *raw, int *method);
static u8 *zip_get(const u8 *z, int n, const char *name, int *out);
typedef struct { Buf b, dir; int n; } Zip;
static void zip_add(Zip *, const char *name, const void *, int n, int store), zip_end(Zip *);
static int png_read(const u8 *, int n, Img *), jpg_read(const u8 *, int n, Img *); static void png_write(Buf *, const Img *), jpg_write(Buf *, const Img *, int quality);
static const char *png_text(const u8 *, int n, const char *key, int *len);
static int xml_attr(const char *tag, const char *name, char *out, int cap);

enum { FM_OPEN = 1, FM_SAVE = 2, FM_PROJECT = 4, FM_IMAGE = 8, FM_ANIM = 16, FM_VECTOR = 32, FM_BRUSH = 64, FM_PALETTE = 128, FM_FONT = 256, FM_HOST = 512 };
typedef struct { const char *ext, *name; int flags; int (*load)(const char *name, const u8 *, int n); int (*save)(Buf *); } Fmt;

static int (*host_alpha)(const char *);
static int (*host_codec)(const char *, Buf *, const Img *, int);
static const Fmt *fmt_at(int i);
static const char *fmt_info(const Fmt *f);
static int lib_set(int);
static void lib_outinit(void),lib_outopts(R,const Fmt*),lib_outsave(int);
static int i_svg(const char *,int);
static int fmt_bundle(const Fmt *f);
static int file_open(const char *name, const u8 *, int n); static void file_save(int fmt),file_saveas(const char *name);
static void autosave(double), file_pick(int), doc_crop(void);
static int doc_modified(void), as_image(void);
static int i_ext(const char *, const char *); static void i_stem(char *, int, const char *);
static void doc_begin(int w, int h), doc_end(int ok);
static Layer *lay_new(int kind, const char *name);
static void cel_blit(Cel *, const Img *, int x, int y);
static int img_place(const char *name, Img *);

static void ov_line(V a, V b, int style);
static void ov_ants(const V *v,int n,int step,int snap);
static void ov_selection(int level);
static void ov_mark(M,V,V);
static void ov_handle(V p, int kind);
static V ov_px(void);
static int utf_write(char *s, u32 c) {
  if (c >= 0x110000 || (c >= 0xd800 && c <= 0xdfff)) c = 0xfffd;
  int n = c < 128 ? 1 : c < 2048 ? 2 : c < 65536 ? 3 : 4;
  for (int i = n; --i; c >>= 6) s[i] = 128 | (c & 63);
  return *s = n == 1 ? c : (0xff << (8-n)) | c, n;
}
static u32 utf_read(const char **s) {
  u32 v = (u8)**s; if (!v) return 0;
  (*s)++; if (v < 128) return v;
  if (v < 194 || v > 244) return 0xfffd;
  int k = v < 224 ? 1 : v < 240 ? 2 : 3; v &= 63 >> k;
  FR(i,k) { if ((**s & 192) != 128) return 0xfffd; v = v * 64 + (*(*s)++ & 63); }
  return v > 0x10ffff || (v >= 0xd800 && v <= 0xdfff) || (k == 2 && v < 2048) || (k == 3 && v < 65536) ? 0xfffd : v;
}
static int utf_step(const char *s, int i, int dir) {
  if (dir > 0) { if (s[i]) { i++; while ((s[i] & 192) == 128) i++; } }
  else if (i > 0) { i--; while (i && (s[i] & 192) == 128) i--; }
  return i;
}
static const char *font_names[1025] = {"Classic","Bold","Slanted","Script","Narrow","Wide","Mono"};
static int font_count = 7;
static u32 font_id(int), font_index(u32);
static int glyph(int ch, V *out, u8 *brk, int max, float *adv);
static void toast(const char *);
static void ui_dirty(void);
static int tool_cursor(int t);
static float *stamp_size(void);
static void stamp_fade(Surf *);
static void stamp_panel(R *), stamp_quick(R);
static void (*copy_text)(const char *), (*paste_text)(void);
static int (*offline_copy)(int);
static void app_licence(void);
typedef struct { u32 *p; int w, h; R d; int cursor, text, nd; R *rects; u32 *plane; R win; u32 token; } Frame;
enum { CUR_ARROW, CUR_HAND, CUR_CROSS, CUR_NONE, CUR_TEXT, CUR_MOVE, CUR_WE, CUR_NS };

#ifdef __wasm__
#define API(n) __attribute__((export_name(#n)))
#define HOST(n) __attribute__((import_module("env"), import_name(#n))) extern
#else
#define API(n) static
#define HOST(n) static
#endif
HOST(host_save) void host_save(const char *name, const void *, int n);
HOST(host_open) void host_open(void);
HOST(host_store) void host_store(const char *key, const void *, int n);
API(app_init) void app_init(int w, int h, float scale);
API(app_resize) int app_resize(int w, int h, float scale);
API(app_ptr) void app_ptr(int ev, float x, float y, float p, int btn, int mods);
API(app_pen) void app_pen(float tx, float ty, float twist) {
  float x = tanf(CL(tx, -89.f, 89.f) * .0174533f), y = tanf(CL(ty, -89.f, 89.f) * .0174533f);
  A.tilt = atanf(hypotf(x, y)) * .63662f, A.lean = atan2f(y, x) * .159155f, A.twist = twist / 360;
}
API(app_wheel) void app_wheel(float x, float y, float dx, float dy, int mods);
API(app_pad) void app_pad(float x,float y,float zoom,float radians);
API(app_gest) void app_gest(float x, float y, float dx, float dy, float zoom, float rot);
API(app_key) void app_key(int k, int mods, int down);
API(app_text) void app_text(int codepoint);
API(app_file) int app_file(const char *name, const u8 *, int n);
API(app_frame) Frame *app_frame(double ms);

static inline M mul(M p, M q) { return (M){p.a * q.a + p.c * q.b, p.b * q.a + p.d * q.b, p.a * q.c + p.c * q.d, p.b * q.c + p.d * q.d, p.a * q.e + p.c * q.f + p.e, p.b * q.e + p.d * q.f + p.f}; }
static inline V app(M m, V v) { return (V){m.a * v.x + m.c * v.y + m.e, m.b * v.x + m.d * v.y + m.f}; }
static inline M inv(M m) { float d = m.a * m.d - m.b * m.c; d = fabsf(d) < 1e-12f ? 0 : 1 / d; return (M){m.d * d, -m.b * d, -m.c * d, m.a * d, (m.c * m.f - m.d * m.e) * d, (m.b * m.e - m.a * m.f) * d}; }
static inline R isect(R a, R b) { return (R){MAX(a.x0, b.x0), MAX(a.y0, b.y0), MIN(a.x1, b.x1), MIN(a.y1, b.y1)}; }
static inline int empty(R r) { return r.x0 >= r.x1 || r.y0 >= r.y1; }
static inline R join(R a, R b) { return empty(a) ? b : empty(b) ? a : (R){MIN(a.x0, b.x0), MIN(a.y0, b.y0), MAX(a.x1, b.x1), MAX(a.y1, b.y1)}; }

static inline u32 scale8(u32 c, u32 a) { u32 t = (c & 0xff00ff) * a + 0x800080, u = (c >> 8 & 0xff00ff) * a + 0x800080; return ((t + (t >> 8 & 0xff00ff)) >> 8 & 0xff00ff) | ((u + (u >> 8 & 0xff00ff)) & 0xff00ff00); }
static inline u32 over(u32 d, u32 s) { return s + scale8(d, 255 - (s >> 24)); }
static inline u32 premul(u32 c) { return (scale8(c, c >> 24) & 0xffffff) | (c & 0xff000000); }
static inline u32 unpremul(u32 c) { u32 a = c >> 24; return a ? RGBA(MIN(255, (CH(c, 0) * 255 + a / 2) / a), MIN(255, (CH(c, 1) * 255 + a / 2) / a), MIN(255, (CH(c, 2) * 255 + a / 2) / a), a) : 0; }
static inline u32 mix(u32 a, u32 b, int t) { return scale8(a, 255 - t) + scale8(b, t); }

static struct { float *a; int cap, w, h; R b; } cov;
static int cov_begin(R box) {
  int64_t w=(int64_t)box.x1-box.x0,h=(int64_t)box.y1-box.y0;
  cov.b=(R){0},cov.w=cov.h=0;
  if(w<=0 || h<=0)return 0;
  if(w>MEM_MAX/4 || h>(MEM_MAX/4-1)/(w+2))return io_limit();
  int n=(w+2)*h+1;
  if(n>cov.cap) {
    if(!resize_array(&cov.a,n,sizeof *cov.a))return 0;
    cov.cap=n;
  }
  cov.b=box,cov.w=w,cov.h=h;
  return memset(cov.a,0,(size_t)n*sizeof *cov.a),1;
}
static void cov_line(V p, V q) {
  float s = 1; p.x -= cov.b.x0, q.x -= cov.b.x0, p.y -= cov.b.y0, q.y -= cov.b.y0;
  if(!cov.h || p.y==q.y)return;
  if (p.y > q.y) { V t = p; p = q, q = t, s = -1; }
  float k = (q.x - p.x) / (q.y - p.y), x = p.y < 0 ? p.x - p.y * k : p.x;
  for (int y = MAX(0, (int)p.y), e = MIN(cov.h, (int)ceilf(q.y)); y < e; y++) {
    float *r = cov.a + y * (cov.w + 2), dy = MIN(y + 1.f, q.y) - MAX((float)y, p.y), xn = x + k * dy, d = s * dy;
    float a = CL(MIN(x, xn), 0, cov.w), b = CL(MAX(x, xn), 0, cov.w); x = xn;
    int i = (int)a, j = (int)ceilf(b);
    if (j <= i + 1) { float m = (a + b) / 2 - i; r[i] += d * (1 - m), r[i + 1] += d * m; continue; }
    float v = 1 / (b - a), f = 1 - (a - i), a0 = v * f * f / 2, g = b - j + 1, am = v * g * g / 2;
    r[i] += d * a0;
    if (j == i + 2) r[i + 1] += d * (1 - a0 - am);
    else { float a1 = v * (1.5f - (a - i)); r[i + 1] += d * (a1 - a0); for (int l = i + 2; l < j - 1; l++) r[l] += d * v; r[j - 1] += d * (1 - (a1 + (j - i - 3) * v) - am); }
    r[j] += d * am;
  }
}
static inline u32 paint_at(const Paint *p, M gi, float x, float y) {
  if (p->kind < P_LINEAR) return p->c[0];
  V v = app(gi, (V){x, y}); float t = p->kind == P_LINEAR ? v.x : sqrtf(v.x * v.x + v.y * v.y);
  int i = 0; float k = CL(t, 0.f, 1.f) * 255; while (i < p->n && k > p->at[i]) i++;
  int a = i ? p->at[i - 1] : 0, b = i < p->n ? p->at[i] : 255;
  u32 x0 = i ? p->cx[i - 1] : p->c[0], x1 = i < p->n ? p->cx[i] : p->c[1], c = 0;
  float w = b > a ? (k - a) / (b - a) : 1.f;
  FR(j,4) c |= (u32)(CH(x0,j) + ((int)CH(x1,j) - (int)CH(x0,j)) * w + .5f) << (j*8);
  return c;
}
static void cov_end(Surf *s, const Paint *p, M m, float alpha, int evenodd) {
  if(!s->p || !cov.h)return;
  R r = isect(isect(cov.b, s->clip), (R){0, 0, s->w, s->h}); M gi = inv(mul(m, p->g)); u32 c = premul(p->c[0]);
  if (p->kind) for (int y = r.y0; y < r.y1; y++) {
    float *a = cov.a + (y - cov.b.y0) * (cov.w + 2), t = 0; u32 *d = s->p + (size_t)y * s->w;
    for (int x = cov.b.x0; x < r.x1; x++) {
      t += *a++; if (x < r.x0) continue;
      float v = fabsf(t); if (evenodd) v = fmodf(v, 2), v = v > 1 ? 2 - v : v;
      int k = (int)(MIN(v, 1) * alpha * 255 + .5f); if (k <= 0) continue;
      if (p->kind >= P_LINEAR) c = premul(paint_at(p, gi, x + .5f, y + .5f));
      d[x] = over(d[x], k > 254 ? c : scale8(c, k));
    }
  }
}
