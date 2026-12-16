typedef float F4 __attribute__((vector_size(16))); typedef int I4 __attribute__((vector_size(16))); typedef u8 B4 __attribute__((vector_size(4)));
typedef float Pen __attribute__((vector_size(32)));
enum { PEN_X, PEN_Y, PEN_P, PEN_DWELL, PEN_TILT, PEN_LEAN, PEN_TWIST };
#define R_PUSH(p,n,...) (((n)&((n)-1) || resize_array(&(p),(n)?2u*(n):1,sizeof *(p))) && ((p)[(n)++]=(__VA_ARGS__),1))
#define RR(r, g) ((R){(r).x0 - (g), (r).y0 - (g), (r).x1 + (g), (r).y1 + (g)})
#define CANVAS ((R){0, 0, D.w, D.h})
enum { O_NONE, O_STROKE, O_SEL, O_GRAD, O_PICK, O_XF, O_FILT, O_FILL };
static struct {
  int k, tool, mods, ctx[3], stale;
  Doc back;
  Cel *src, *c; M m, mi;
  V p0, p1, q[4], q0[4]; int h; R box, last; u32 *img, *sim;
  u8 *draft; int cap; u32 stamp;
  const u8 *under;
} r_op;
static void r_flush(void); static int r_insert(int at, Layer l); static Layer r_layer(int kind, int depth);

static inline F4 r_all(float a) { return (F4){a, a, a, a}; }
static inline F4 r_in(u32 c) { B4 b; memcpy(&b, &c, 4); return __builtin_convertvector(b, F4); }
static inline F4 r_pick(I4 m, F4 a, F4 b) { return (F4)((m & (I4)a) | (~m & (I4)b)); }
static inline F4 r_min(F4 a, F4 b) { return r_pick(a < b, a, b); }
static inline F4 r_max(F4 a, F4 b) { return r_pick(a > b, a, b); }
static inline u32 r_out(F4 v) { B4 b = __builtin_convertvector(__builtin_convertvector(r_min(r_max(v, r_all(0)), r_all(255)) + .5f, I4), B4); u32 c; memcpy(&c, &b, 4); return c; }
static inline float r_hi(F4 v) { return MAX(v[0], MAX(v[1], v[2])); }
static inline float r_lo(F4 v) { return MIN(v[0], MIN(v[1], v[2])); }
static inline float r_lum(F4 v) { return v[0] * .299f + v[1] * .587f + v[2] * .114f; }
static inline int r_div(int a, int b) { return (a >= 0 ? a : a - b + 1) / b; }
static void *r_dup(const void *p, size_t n) { void *q=p&&n?malloc(n):0; return q?memcpy(q,p,n):0; }
static int r_int(M m) { return fabsf(m.a - 1) + fabsf(m.b) + fabsf(m.c) + fabsf(m.d - 1) + fabsf(m.e - roundf(m.e)) + fabsf(m.f - roundf(m.f)) < 1e-4f; }
static R r_vbox(const V *p, int n) {
  V a = p[0], b = a; FR(i, n) a.x = MIN(a.x, p[i].x), a.y = MIN(a.y, p[i].y), b.x = MAX(b.x, p[i].x), b.y = MAX(b.y, p[i].y);
  return (R){(int)floorf(CL(a.x, -1e6f, 1e6f)), (int)floorf(CL(a.y, -1e6f, 1e6f)), (int)ceilf(CL(b.x, -1e6f, 1e6f)), (int)ceilf(CL(b.y, -1e6f, 1e6f))};
}
static R r_bbox(M m, R r) { V p[4] = {app(m, (V){r.x0, r.y0}), app(m, (V){r.x1, r.y0}), app(m, (V){r.x1, r.y1}), app(m, (V){r.x0, r.y1})}; return r_vbox(p, 4); }

static int r_ntile, r_has;
static u32 r_epoch;
#define GRID(c) ((u32)(uintptr_t)(c)->t[-1])
static Tile **r_grid(void) { Tile **t = calloc(TW * TH + 1, sizeof *t); if(!t)return 0; t[0] = (Tile *)(uintptr_t)(TW | TH << 16); return t + 1; }
static void r_drop(Tile *t) { if (t && !--t->rc) free(t), r_ntile--; }
static Tile *r_ref(Tile *t) { if (t) t->rc++; return t; }
static Cel *cel_new(void) {
  Cel *c=calloc(1,sizeof *c);
  if(!c || !(c->t=r_grid()))return free(c),(Cel *)0;
  return c->serial=++r_epoch,c->rc=1,c;
}
static void cel_free(Cel *c) {
  if (!c || --c->rc) return;
  u32 g = GRID(c); FR(i, (int)((g & 65535) * (g >> 16))) r_drop(c->t[i]);
  FR(i, c->ns) shape_free(c->s+i);
  free(c->t - 1), free(c->s), free(c);
}
static Shape f_dup(const Shape *s) { Shape d=*s;
  d.n=r_dup(s->n,sizeof(Node)*d.nn);if(!d.n)d.nn=0;
  if (s->curve) d.curve=r_dup(s->curve,sizeof *s->curve);
  if (s->text) d.text=t_copy(s->text,(int)strlen(s->text));
  return d; }
static int r_shapes(Cel *c,const Cel *o) {
  if(!c)return 0;
  c->ns=o->ns,c->s=o->ns?malloc(sizeof(Shape)*o->ns):0;
  if(!c->s)c->ns=0;
  FR(i,c->ns){
    Shape *s=c->s+i;*s=f_dup(o->s+i);
    if(s->nn!=o->s[i].nn || (o->s[i].curve && !s->curve) || (*t_str(o->s+i)&&!s->text))return c->ns=i+1,0;
  }
  return c->ns==o->ns;
}
static Cel *r_clone(const Cel *o) {
  Cel *c = cel_new(); if(!c)return 0; int w = GRID(o) & 65535, h = GRID(o) >> 16;
  FR(y, MIN(h, TH)) FR(x, MIN(w, TW)) c->t[y * TW + x] = r_ref(o->t[y * w + x]);
  if(!r_shapes(c,o))return cel_free(c),(Cel *)0;
  return c;
}
static Cel *cel_ref(Cel *c) { if (c && GRID(c) != (u32)(TW | TH << 16)) return r_clone(c); if (c) c->rc++; return c; }
static Cel *cel_own(Key *k) {
  if (!k->c) k->c = cel_new();
  else if (k->c->rc > 1 || GRID(k->c) != (u32)(TW | TH << 16)) { Cel *o=k->c,*c=r_clone(o); if(!c)return 0; k->c=c,cel_free(o); }
  return k->c;
}
static u32 *tile_own(Cel *c, int tx, int ty) {
  if(!c || (u32)tx>=(GRID(c)&65535) || (u32)ty>=GRID(c)>>16)return io_limit(),(u32 *)0;
  c->serial=++r_epoch;
  Tile **p = c->t + ty * (GRID(c) & 65535) + tx, *o = *p;
  if (o && o->rc == 1) return o->px;
  Tile *t = o ? malloc(sizeof *t) : calloc(1, sizeof *t);
  if(!t)return 0;
  if (o) memcpy(t->px, o->px, sizeof t->px), o->rc--;
  return t->rc = 1, r_ntile++, *p = t, t->px;
}

#define SELH(s) ((int *)(s) - 4)
static int r_serial;
static u8 *r_mask(const u8 *from) { size_t n = (size_t)D.w * D.h; int *h = from ? malloc(16 + n) : calloc(16 + n, 1); if(!h)return 0; h[0] = 1, h[1] = ++r_serial; if (from) memcpy(h + 4, from, n); return (u8 *)(h + 4); }
static void r_unmask(u8 *s) { if (s && !--*SELH(s)) free(SELH(s)); }

enum { R_UNDO = 100, R_TILES = 49152 };
static u32 r_seq, r_saved;
static int doc_modified(void) { return D.rev != r_saved; }
static Doc r_h[R_UNDO]; static int r_pos, r_top;
static int fx_assetkind(const Adjust *q) {
  int k=q->kind;
  if(k==F_TEXTURIZER)return FA_TEXTURE;
  if(k==F_PALETTEMAP || (k==F_FLOYD && q->v[2]>.5f))return FA_PALETTE;
  return k==F_DISPLACE || k==F_LAYERALPHA || k==F_PASTEALPHA || k==F_MATCHCOLOUR?FA_IMAGE:0;
}
static size_t fx_assetbytes(int kind,int w,int h) { return (size_t)w*h*(kind==FA_MASK?1:4); }
static FxAsset *fx_asset(int kind,int w,int h,M m) {
  if(w<=0 || h<=0 || w>PIX_MAX/h)return 0;
  FxAsset *p=malloc(sizeof *p+fx_assetbytes(kind,w,h));
  if(p)*p=(FxAsset){1,kind,w,h,m,++r_epoch};
  return p;
}
static FxAsset *fx_ref(FxAsset *p) { if(p)p->rc++;return p; }
static void fx_unref(FxAsset *p) { if(p && !--p->rc)free(p); }
static void fx_release(Adjust *a,int n) { if(a)FR(i,n)fx_unref(a[i].asset),fx_unref(a[i].mask); }
static void fx_free(Adjust *a,int n) { fx_release(a,n),free(a); }
static void fx_copy(Adjust *dst,const Adjust *a,int n) {
  FR(i,n)dst[i]=a[i],fx_ref(dst[i].asset),fx_ref(dst[i].mask);
}
static Adjust *fx_dup(const Adjust *a,int n) {
  Adjust *p=n?malloc(n*sizeof *a):0;
  if(p)fx_copy(p,a,n);
  return p;
}
static Layer r_lcopy(const Layer *o) { Layer l = *o; if(l.path.c)l.path.c->rc++; if (l.mask) ++*SELH(l.mask); if(o->style)l.style=r_dup(o->style,sizeof *o->style); l.fx=fx_dup(o->fx,l.nfx); l.k = r_dup(o->k, sizeof(Key) * o->nk); if(!l.k)l.nk=0;if(!l.fx)l.nfx=0; FR(i, l.nk) if (l.k[i].c) l.k[i].c->rc++; return l; }
static void r_lfree(Layer *l) { cel_free(l->path.c),l->path.c=0; free(l->style),l->style=0,fx_free(l->fx,l->nfx),l->fx=0,l->nfx=0,r_unmask(l->mask), l->mask = 0; FR(i, l->nk) cel_free(l->k[i].c); free(l->k), l->k = 0, l->nk = 0; }
static void doc_free(Doc *d) {
  if (d->timing && !--d->timing->rc) free(d->timing);
  FR(i, d->ns) { FR(j, d->s[i].nl) r_lfree(d->s[i].l + j); free(d->s[i].l); }
  free(d->s), r_unmask(d->sel), *d = (Doc){0};
}
static Doc doc_copy(Doc *o) {
  Doc d = *o; d.s = r_dup(o->s, sizeof(Sym) * o->ns);
  if(!d.s)return (Doc){0};
  if(d.timing)d.timing->rc++;
  if(d.sel)++*SELH(d.sel);
  FR(i,d.ns) {
    Sym *s=d.s+i;
    s->l=r_dup(s->l,sizeof(Layer)*s->nl);
    if(s->nl && !s->l) {d.ns=i;doc_free(&d);return d;}
    FR(j,s->nl) {
      Layer old=s->l[j],l=s->l[j]=r_lcopy(&old);
      if(l.nk!=old.nk || l.nfx!=old.nfx || (old.style && !l.style)) {d.ns=i+1;s->nl=j+1;doc_free(&d);return d;}
    }
  }
  return d;
}
static Doc r_snapshot(void) {
  memcpy(D.name,A.file,sizeof D.name);
  Doc d=doc_copy(&D);
  if(d.s)D.rev=++r_seq,hist_capture();
  return d;
}
static void r_record(Doc d) {
  if(!d.s)return;
  while (r_top > r_pos) doc_free(r_h + --r_top);
  while (r_pos && (r_pos == R_UNDO || (r_ntile > R_TILES && r_pos > 2))) doc_free(r_h), memmove(r_h, r_h + 1, sizeof *r_h * --r_pos);
  r_h[r_pos++] = d, r_top = r_pos;
}
static void undo_push(void) { ras_commit(),r_record(r_snapshot()); }
static int r_start(Doc *back) {
  ras_commit();
  if(io_begin(0) && (*back=r_snapshot()).s)return 1;
  return io_end(),toast("Not enough memory to edit"),0;
}
static int r_finish(Doc back) {
  int ok=io_end();
  if(ok)r_record(back);
  else doc_free(&D),D=back,f_gen++,toast("Not enough memory. Edit cancelled");
  return dirty_all(),ok;
}
static void r_travel(int to) {
  if(to==r_pos || (unsigned)to>(unsigned)r_top)return;
  f_finish();
  int step=to>r_pos?1:-1;
  Doc next=r_h[to-(step>0)];
  memcpy(D.name,A.file,sizeof D.name);
  if(step>0)memmove(r_h+r_pos+1,r_h+r_pos,(to-r_pos-1)*sizeof D);
  else memmove(r_h+to,r_h+to+1,(r_pos-to-1)*sizeof D);
  r_h[r_pos-(step<0)]=D,r_pos=to,D=next,memcpy(A.file,D.name,sizeof D.name);
  f_gen++,r_has=0,A.play=A.source_set=0,A.sym=MIN(A.sym,D.ns-1),dirty_all();
}
static void undo(void) { if (r_op.k) ras_cancel(); else r_travel(r_pos-1); }
static void redo(void) { if (r_op.k) ras_commit(); r_travel(r_pos+1); }
static void r_rollback(void) { doc_free(&D), D = r_h[--r_pos], r_top = r_pos, f_gen++, dirty_all(); }

static int doc_new(int w,int h) {
  if(!z_dim(w,h))return toast("Canvas too large"),0;
  ras_commit();
  Doc old=D;
  D=(Doc){.w=w,.h=h,.fps=24,.bg=~0u,.s=calloc(1,sizeof(Sym)),.ns=1};
  if(!D.s || !r_insert(0,r_layer(L_RASTER,0))) {
    if(D.s)doc_free(&D);
    return D=old,toast("Not enough memory for a new canvas"),0;
  }
  doc_free(&old),A.source_set=0,A.sym_c=(V){w*.5f,h*.5f};
  return strcpy(CS.name,"Scene 1"),CS.nf=1,dirty_all(),1;
}

static Key *key_at(Layer *l, int f) { int a = 0, b = l->nk; while (a < b) { int m = (a + b) / 2; if (l->k[m].f <= f) a = m + 1; else b = m; } return a ? l->k + a - 1 : 0; }
static int r_canedit(int mask) {
  if (D.lay < 0 || D.lay >= CS.nl || (!mask && LY.kind == L_FOLDER)) return 0;
  for (int i = D.lay, d = 999; i < CS.nl; i++) if (CS.l[i].depth < d) { d = CS.l[i].depth; if (!CS.l[i].vis || CS.l[i].lock) return 0; }
  return 1;
}
static int r_editable(void) { return r_canedit(0); }
static int r_canfill(void) { return r_canedit(LY.medit && LY.mask) && (LY.kind!=L_VECTOR || (LY.medit && LY.mask)); }
static Key *key_cur(void) {
  if (!r_editable()) return 0;
  Key *k = key_at(&LY, D.f);
  if(!k) {
    if(!GROW(LY.k,LY.nk))return 0;
    memmove(LY.k+1,LY.k,sizeof(Key)*LY.nk++),k=LY.k,*k=(Key){.m=ID,.alpha=1};
  }
  if (!k->c) k->c = cel_new();
  return k;
}

static F4 r_setlum(F4 c, float l) {
  c += l - r_lum(c); float n = r_lo(c), x = r_hi(c);
  if (n < 0) c = l + (c - l) * (l / (l - n));
  return x > 1 ? l + (c - l) * ((1 - l) / (x - l)) : c;
}
static F4 r_setsat(F4 c, float s) { float n = r_lo(c), x = r_hi(c); return x > n ? (c - n) * (s / (x - n)) : r_all(0); }
static inline F4 r_compose(F4 B,F4 S,int mode,int lock) {
    F4 X;float a=S[3],b=B[3],ab=a*b;
    F4 k=B*(1-a);
    switch (mode) {
    case B_NORMAL: X = k + S * b; break;
    case B_MULTIPLY: X = k + S * B; break;
    case B_SCREEN: X = B + S * b - S * B; break;
    case B_OVERLAY: X = k + r_pick(2 * B < b, 2 * S * B, ab - 2 * (b - B) * (a - S)); break;
    case B_HARD: X = k + r_pick(2 * S < a, 2 * S * B, ab - 2 * (b - B) * (a - S)); break;
    case B_LUMI: X = k + r_min(r_all(ab), B*a + S*b); break;
    case B_SHADE: X = k + r_max(r_all(0), B*a + S*b - ab); break;
    case B_LUMISHADE: X = k + r_max(r_all(0), r_min(r_all(ab), B*a + b*(2*S - a))); break;
    case B_EXCLUDE: X = B + S*b - 2*S*B; break;
    case B_SUB: X = k + r_max(r_all(0), B*a - S*b); break;
    case B_PIN: X = k + r_pick(2*S < a, r_min(B*a, 2*S*b), r_max(B*a, b*(2*S - a))); break;
    case B_HMIX: X = k + r_pick((B*a + S*b > ab + 1e-7f) | (B >= b), r_all(ab), r_all(0)); break;
    case B_DARKER: case B_LIGHTER: {
      int lighter = r_lum(B) * a < r_lum(S) * b;
      X = k + (lighter == (mode == B_LIGHTER) ? S*b : B*a);
    } break;
    case B_DARKEN: X = k + r_min(S * b, B * a); break;
    case B_LIGHTEN: X = k + r_max(S * b, B * a); break;
    case B_DIFF: X = k + r_max(S * b, B * a) - r_min(S * b, B * a); break;
    default: {
      F4 s1 = S / a, b1 = B / MAX(b, 1e-6f);
      F4 v;
      if (mode == B_DODGE || mode == B_DIVIDE) v = r_min(r_all(1), b1 / r_max(mode == B_DIVIDE ? s1 : 1 - s1, r_all(1e-7f)));
      else if (mode == B_BURN) v = 1 - r_min(r_all(1), (1 - b1) / r_max(s1, r_all(1e-7f)));
      else if (mode == B_VIVID) {
        v = r_pick(2*s1 < 1, 1 - r_min(r_all(1), (1-b1) / r_max(2*s1, r_all(1e-7f))), r_min(r_all(1), b1 / r_max(2*(1-s1), r_all(1e-7f))));
        v = r_pick((S <= 0) | (S >= a), s1, v);
      }
      else if (mode == B_SOFT) {
        F4 g = {sqrtf(b1[0]), sqrtf(b1[1]), sqrtf(b1[2]), 1};
        g = r_pick(b1 < .25f, ((16*b1-12)*b1+4)*b1, g);
        v = b1 + (2*s1-1) * r_pick(s1 < .5f, b1*(1-b1), g-b1);
      } else if (mode == B_LIGHT) v = r_setlum(b1, r_lum(s1));
      else v = r_setlum(mode == B_HUE ? r_setsat(s1, r_hi(b1) - r_lo(b1)) : mode == B_SAT ? r_setsat(b1, r_hi(s1) - r_lo(s1)) : s1, r_lum(b1));
      X = k + ab * v;
    } }
    if (!lock) X += S * (1 - b);
    X[3]=lock?b:a+b-ab;
    return X;
}
static void r_blend(u32 *restrict d,const u32 *restrict s,int n,int op,int mode,int lock) {
  if(op<=0)return;
  if(mode==B_PASS)mode=0;
  if(!mode && !lock) {
    if(op>254)FR(i,n)d[i]=over(d[i],s[i]);
    else FR(i,n)d[i]=over(d[i],scale8(s[i],op));
    return;
  }
  FR(i,n)if(s[i]>>24)d[i]=r_out(r_compose(r_in(d[i])*(1/255.f),r_in(s[i])*(op/65025.f),mode,lock)*255);
}

static Surf r_surf(int w,int h) {
  w=MAX(w,1),h=MAX(h,1);
  if(w>MEM_MAX/4/h)return io_limit(),(Surf){0};
  u32 *p=calloc((size_t)w*h,4);
  return p?(Surf){p,w,h,{0,0,w,h}}:(Surf){0};
}
static R r_clip(const Surf *s) { return isect(s->clip, (R){0, 0, s->w, s->h}); }
static struct { u32 *p; size_t cap; } *r_pool; static int r_npool, r_open;
static Surf r_push(int w, int h) {
  int k=r_open++;
  if(w<=0 || h<=0)return (Surf){0};
  if(k>r_npool || w>MEM_MAX/4/h)return io_limit(),(Surf){0};
  if(k==r_npool) {
    if(!GROW(r_pool,r_npool))return (Surf){0};
    memset(r_pool+r_npool++,0,sizeof *r_pool);
  }
  size_t n=(size_t)w*h;
  if(n>r_pool[k].cap) {
    if(!resize_array(&r_pool[k].p,n,4))return (Surf){0};
    r_pool[k].cap=n;
  }
  return (Surf){memset(r_pool[k].p,0,n*4),w,h,{0,0,w,h}};
}
static Surf r_tmp(const Surf *o, M *m) { R c = r_clip(o); *m = mul((M){1, 0, 0, 1, -c.x0, -c.y0}, *m); return r_push(c.x1 - c.x0, c.y1 - c.y0); }
static void r_put(Surf *t, Surf *o, int op, int mode, int lock) { R c = r_clip(o); if(t->p && o->p)for (int y = c.y0; y < c.y1; y++) r_blend(o->p + (size_t)y * o->w + c.x0, t->p + (size_t)(y - c.y0) * t->w, c.x1 - c.x0, op, mode, lock); r_open--; }
static void r_tiles(const Cel *c, int dx, int dy, int op, int mode, int lock, Surf *o) {
  if(!c || !o->p)return;
  int gw = GRID(c) & 65535; R b = isect(r_clip(o), (R){dx, dy, dx + gw * TS, dy + (int)(GRID(c) >> 16) * TS});
  for (int y = b.y0; y < b.y1; y++) for (int x = b.x0, e; x < b.x1; x = e) {
    int tx = (x - dx) / TS; const Tile *t = c->t[(y - dy) / TS * gw + tx]; e = MIN(b.x1, dx + (tx + 1) * TS);
    if (t) r_blend(o->p + (size_t)y * o->w + x, t->px + (y - dy) % TS * TS + (x - dx) % TS, e - x, op, mode, lock);
  }
}
static u32 *r_flat(const Cel *c, R b) { Surf s = r_surf(b.x1 - b.x0, b.y1 - b.y0); return r_tiles(c, -b.x0, -b.y0, 255, 0, 0, &s), s.p; }
static void r_stamp(Cel *c, const Surf *s, int X, int Y, int op, int mode, int lock) {
  if(!s->p || !c || X>=D.w || Y>=D.h || X<=-s->w || Y<=-s->h)return;
  R b = isect(CANVAS, (R){X, Y, X + s->w, Y + s->h});
  for (int y = b.y0; y < b.y1; y++) for (int x = b.x0, e; x < b.x1; x = e) {
    const u32 *p = s->p + (size_t)(y - Y) * s->w + x - X; u32 any = 0; e = MIN(b.x1, (x / TS + 1) * TS);
    FR(i, e - x) any |= p[i];
    if(any) {
      u32 *d=tile_own(c,x/TS,y/TS); if(!d)return;
      r_blend(d+y%TS*TS+x%TS,p,e-x,op,mode,lock);
    }
  }
}
static void cel_blit(Cel *c, const Img *m, int x, int y) {
  if(!c || !m->p || !z_dim(m->w,m->h) || !io_ok())return;
  if(x>=D.w || y>=D.h || x<=-m->w || y<=-m->h)return;
  int X=MIN(x+m->w,D.w),Y=MIN(y+m->h,D.h);
  for(int j=MAX(0,y),v;j<Y;j=v) {
    v=MIN(Y,(j/TS+1)*TS);
    for(int i=MAX(0,x),u;i<X;i=u) {
      u=MIN(X,(i/TS+1)*TS);
      Tile *old=c->t[j/TS*TW+i/TS];
      u32 *d=0;
      for(int k=j;k<v;k++) {
        const u32 *q=m->p+(size_t)(k-y)*m->w+(i-x);
        if(!d) {
          u32 a=0;FR(l,u-i)a|=q[l];if(!(a>>24))continue;
          if(!(d=tile_own(c,i/TS,j/TS)))return;
        }
        u32 *r=d+k%TS*TS+i%TS;
        if(old) {FR(l,u-i)r[l]=over(r[l],premul(q[l]));}
        else {FR(l,u-i)r[l]=premul(q[l]);}
      }
    }
  }
}
static R r_bounds(const Cel *c) {
  R b = {0}; int gw = GRID(c) & 65535;
  FR(i, gw * (int)(GRID(c) >> 16)) if (c->t[i]) {
    int X = i % gw * TS, Y = i / gw * TS;
    if (!empty(b) && X >= b.x0 && Y >= b.y0 && X + TS <= b.x1 && Y + TS <= b.y1) continue;
    FR(y, TS) { const u32 *p = c->t[i]->px + y * TS; int l = 0, r = TS; while (l < r && !p[l]) l++; while (r > l && !p[r - 1]) r--; if (l < r) b = join(b, (R){X + l, Y + y, X + r, Y + y + 1}); }
  }
  return b;
}
static inline F4 r_texel(const u32 *s, int w, float u, float v) {
  int i = (int)u, j = (int)v; const u32 *p = s + (size_t)j * w + i; if (!(p[0] | p[1] | p[w] | p[w + 1])) return r_all(0);
  u -= i, v -= j; return (r_in(p[0]) * (1 - u) + r_in(p[1]) * u) * (1 - v) + (r_in(p[w]) * (1 - u) + r_in(p[w + 1]) * u) * v;
}
static u32 *r_halve(const u32 *s, int *pw, int *ph, int a, int c) {
  int w = *pw, h = *ph, W = *pw = ((w + a) >> a) + 2, H = *ph = ((h + c) >> c) + 2; u32 *t = calloc((size_t)W * H, 4); float k = 1.f / ((1 + a) * (1 + c));
  if(!t)return 0;
  FR(y, H - 2) FR(x, W - 2) { F4 v = r_all(0); for (int j = y << c; j < MIN(h, (y + 1) << c); j++) for (int i = x << a; i < MIN(w, (x + 1) << a); i++) v += r_in(s[(size_t)j * w + i]); t[(size_t)(y + 1) * W + x + 1] = r_out(v * k); }
  return t;
}
static void r_warp(const u32 *s, int w, int h, const float *hm, float sx, float sy, float alpha, Surf *o, R b) {
  float q[9]; u32 *own = 0, *t; memcpy(q, hm, sizeof q), b = isect(b, r_clip(o));
  for (int a, c; a = sx > 1.5f && w > 8, c = sy > 1.5f && h > 8, a || c; sx /= 1 + a, sy /= 1 + c) {
    FR(i, 3) q[i] = q[i] / (1 + a) + q[6 + i], q[3 + i] = q[3 + i] / (1 + c) + q[6 + i];
    t = r_halve(s, &w, &h, a, c), free(own), s = own = t; if(!t)return;
  }
  for (int y = b.y0; y < b.y1; y++) for (int x = b.x0; x < b.x1; x++) {
    float X = x + .5f, Y = y + .5f, z = q[6] * X + q[7] * Y + q[8], u, v; u32 *d = o->p + (size_t)y * o->w + x;
    if (z > 1e-6f && (u = (q[0] * X + q[1] * Y + q[2]) / z - .5f) >= 0 && (v = (q[3] * X + q[4] * Y + q[5]) / z - .5f) >= 0 && u < w - 1 && v < h - 1) *d = over(*d, r_out(r_texel(s, w, u, v) * alpha));
  }
  free(own);
}
static struct { const Layer *layer; int n,failed,on,at; u32 rev; Adjust fx[FX_LIMIT]; } fx_stage;
static Layer fx_prior;
static const Layer *fx_compare;
static const Adjust *fx_view(const Layer *l,int *n) {
  if(fx_compare==l)return *n=fx_prior.nfx,fx_prior.fx;
  if(fx_stage.layer==l)return *n=fx_stage.n,fx_stage.fx;
  return *n=l->nfx,l->fx;
}
static int fx_pointwise(int k);
static int fx_any(const Adjust *q,int n,int spatial) {
  FR(i,n)if(!q[i].mute && q[i].mix>0 && (!spatial || q[i].mask || !fx_pointwise(q[i].kind)))return 1;
  return 0;
}
static int fx_active(const Layer *l) { int n;const Adjust *q=fx_view(l,&n);return fx_any(q,n,0); }
static int fx_spatial(const Layer *l) { int n;const Adjust *q=fx_view(l,&n);return fx_any(q,n,1); }
static Cel *fx_resolve(Layer *,int,int,float,const Cel *,const Adjust *,int);
static void fx_run(const Adjust *q,int n,u32 *p,int w,int h,int x,int y);
static void r_adjusted(const Cel *c,M m,float alpha,int mode,int lock,Surf *o,const Adjust *fx,int n) {
  int dx=(int)roundf(CL(m.e,-1e7f,1e7f)),dy=(int)roundf(CL(m.f,-1e7f,1e7f)),op=(int)(alpha*255+.5f);
  if(!n)return r_tiles(c,dx,dy,op,mode,lock,o);
  int gw=GRID(c)&65535,gh=GRID(c)>>16;
  R b=isect(r_clip(o),(R){dx,dy,dx+gw*TS,dy+gh*TS});
  for(int y=b.y0,h;y<b.y1;y+=h) {
    int v=y-dy;
    h=MIN(b.y1-y,TS-v%TS);
    for(int x=b.x0,w;x<b.x1;x+=w) {
      int u=x-dx;
      w=MIN(b.x1-x,TS-u%TS);
      const Tile *t=c->t[v/TS*gw+u/TS];if(!t)continue;
      u32 px[TS*TS];
      FR(i,h)memcpy(px+i*w,t->px+(v%TS+i)*TS+u%TS,w*4);
      fx_run(fx,n,px,w,h,u,v);
      FR(i,h)r_blend(o->p+(y+i)*o->w+x,px+i*w,w,op,mode,lock);
    }
  }
}
static void r_draw(Cel *c, M m, float alpha, Surf *o,const Adjust *fx,int n) {
  if(r_int(m))return r_adjusted(c,m,alpha,0,0,o,fx,n);
  M i = inv(m); float sx = hypotf(i.a, i.c), sy = hypotf(i.b, i.d); R u = {0}, clip = r_clip(o); int gw = GRID(c) & 65535;
  if (!isfinite(sx+sy) || sx+sy>1e7f || i.a*i.d==i.b*i.c || empty(clip))return;
  FR(j, gw * (int)(GRID(c) >> 16)) if (c->t[j]) u = join(u, (R){j % gw * TS, j / gw * TS, j % gw * TS + TS, j / gw * TS + TS});
  u = isect(u, RR(r_bbox(i, clip), 4 + 4 * (int)MAX(sx, sy))); if (empty(u)) return;
  R b = RR(u, 1); Surf s = r_push(b.x1 - b.x0, b.y1 - b.y0); r_tiles(c, -b.x0, -b.y0, 255, 0, 0, &s);
  if(!s.p){r_open--;return;}
  if(n)fx_run(fx,n,s.p,s.w,s.h,b.x0,b.y0);
  r_warp(s.p, s.w, s.h, (float[]){i.a, i.c, i.e - b.x0, i.b, i.d, i.f - b.y0, 0, 0, 1}, sx, sy, alpha, o, r_bbox(m, b)), r_open--;
}
static void cel_draw(Cel *c, M m, float alpha, Surf *o) { r_draw(c,m,alpha,o,0,0); }

static int r_onion;
static void r_stack(Layer *L, int lo, int hi, float f, M m, Surf *o);
static void r_isolated(Cel *c,M m,float a,int mode,int lock,Surf *o) {
  if(r_int(m))return r_adjusted(c,m,a,mode,lock,o,0,0);
  if(!mode && !lock)return cel_draw(c,m,a,o);
  Surf t=r_tmp(o,&m);
  if(t.p)cel_draw(c,m,1,&t);
  r_put(&t,o,(int)(a*255+.5f),mode,lock);
}
static void r_base(Layer *L, int lo, int j, float f, M m, int op, int mode, int lock, Surf *o) {
  Layer *l = L + j; Cel *c; M k, m0 = m; float a;
  int n; const Adjust *fx=fx_view(l,&n);
  if(l->kind==L_FOLDER && fx_any(fx,n,0)) {
    c=fx_resolve(L,lo,j,f,0,fx,n);
    if(c)return r_isolated(c,m,op/255.f,mode,lock,o);
  }
  if(l->kind==L_FOLDER) { Surf t=r_tmp(o,&m); r_stack(L,lo,j,f,m,&t),r_put(&t,o,op,mode,lock);return; }
  if (r_onion && l->nk > 1) for (int n = r_onion, g = n; n; n--) FR(side, 2) {
    if(A.onion_side && A.onion_side!=1+side)continue;
    int f2 = D.f + (side ? n : -n); Key *q = key_at(l, f2); if (f2 < 0 || f2 >= CS.nf || !q || (q == key_at(l, D.f) && !q->tween)) continue;
    M tm = m0; Surf t = r_tmp(o, &tm); u32 tint = side ? 0xff40b020 : 0xff3030f0;
    r_onion = 0, r_base(L, lo, j, f2, tm, 255, 0, 0, &t), r_onion = g;
    FR(i, t.w * t.h) if (t.p[i]) t.p[i] = mix(t.p[i], scale8(tint, t.p[i] >> 24), 170);
    r_put(&t, o, (A.onion_alpha?A.onion_alpha:140) * (g - n + 1) / g, 0, 0);
  }
  if (!key_eval(l, f, &c, &k, &a)) return;
  int live = !c->t; FR(i, c->ns) live |= c->s[i].kind == S_SYM;
  m = mul(m, k), a *= op / 255.f;
  if(n && fx_any(fx,n,!live && !c->ns)) {
    Cel *filtered=fx_resolve(L,lo,j,f,c,fx,n);
    if(filtered)return r_isolated(filtered,m,a,mode,lock,o);
    n=0;
  }
  if(!live && r_int(m))return r_adjusted(c,m,a,mode,lock,o,fx,n);
  int iso = mode || lock || (c->ns && a<1); Surf t = iso ? r_tmp(o, &m) : *o;
  if (c->ns) shapes_draw(c->s, c->ns, m, 1, f - key_at(l, (int)f)->f, &t); else r_draw(c,m,a,&t,fx,n);
  if (iso) r_put(&t, o, c->ns?(int)(a*255+.5f):255, mode, lock);
}
static int path_clip(const Layer *,M,Surf *,u8 *);
static int r_maskval(const u8 *a, V v, int w, int h) {
  if (!(v.x >= 0 && v.y >= 0 && v.x < w && v.y < h)) return 0;
  float x = MAX(0, v.x - .5f), y = MAX(0, v.y - .5f); int i = (int)x, j = (int)y, n = i + 1 < w, m = j + 1 < h ? w : 0;
  a += (size_t)j * w + i, x -= i, y -= j;
  return (int)((*a + (a[n] - *a) * x) * (1 - y) + (a[m] + (a[m + n] - a[m]) * x) * y + .5f);
}
static void r_content(Layer *L, int lo, int j, float f, M m, int op, int mode, int lock, Surf *o) {
  int path=L[j].path.c && !L[j].phide && L[j].pdensity;
  const u8 *mask = L[j].mhide ? 0 : L[j].mask;
  if (L[j].kind == L_FOLDER && mode == B_PASS && !lock && !fx_active(L+j)) {
    if (!mask && op == 255) return r_stack(L, lo, j, f, m, o);
    R c = r_clip(o); Surf t = r_tmp(o, &m); M k = inv(m);
    FR(y, t.h) memcpy(t.p + y*t.w, o->p + (c.y0+y)*o->w + c.x0, 4*t.w);
    r_stack(L, lo, j, f, m, &t);
    FR(y, t.h) FR(x, t.w) {
      int a = mask ? (op * r_maskval(mask, app(k, (V){x+.5f,y+.5f}), D.w,D.h) + 127)/255 : op;
      u32 *p = o->p + (c.y0+y)*o->w + c.x0 + x; *p = mix(*p, t.p[y*t.w+x], a);
    }
    r_open--; return;
  }
  if (!mask && !path) return r_base(L, lo, j, f, m, op, mode, lock, o);
  Surf t = r_tmp(o, &m); M k = inv(m); r_base(L, lo, j, f, m, 255, 0, 0, &t);
  if(path && t.p)path_clip(L+j,m,&t,0);
  if(!mask || !t.p)return r_put(&t,o,op,mode,lock);
  int dx = (int)roundf(CL(k.e, -1e7f, 1e7f)), dy = (int)roundf(CL(k.f, -1e7f, 1e7f));
  if (r_int(k) && dx >= 0 && dy >= 0 && dx <= D.w - t.w && dy <= D.h - t.h) {
    FR(y, t.h) { u32 *p = t.p + y * t.w; const u8 *a = mask + (dy + y) * D.w + dx; FR(x, t.w) p[x] = scale8(p[x], a[x]); }
  } else FR(y, t.h) FR(x, t.w) { u32 *p = t.p + y * t.w + x; if (*p) *p = scale8(*p, r_maskval(mask, app(k, (V){x + .5f, y + .5f}), D.w, D.h)); }
  r_put(&t, o, op, mode, lock);
}
static int r_next(Layer *L, int i, int hi, int depth) { while (i < hi - 1 && L[i].depth > depth) i++; return i; }
#include "layerfx.h"
static void r_stack(Layer *L, int lo, int hi, float f, M m, Surf *o) {
  if(!o->p || !io_ok())return;
  int dep = hi > lo ? L[hi - 1].depth : 0;
  for (int i = lo, j, e, q; i < hi; i = e) {
    j = r_next(L, i, hi, dep), e = j + 1;
    while (e < hi && L[q = r_next(L, e, hi, dep)].clip) e = q + 1;
    Layer *l = L + j; if (!l->vis || !l->op) continue;
    if (e == j + 1) { r_item(L, i, j, f, m, l->op, l->blend, 0, o); continue; }
    const LayerStyle *style=ls_view(l);
    if(style && !style->mute) { ls_draw(L,i,j,e,f,m,l->op,l->blend,0,o,style);continue; }
    M k = m; Surf t = r_tmp(o, &k); r_clipped(L,i,j,e,f,k,&t);
    r_put(&t, o, l->op, l->blend, 0);
  }
}
static void render_sym(int s, float f, M m, float alpha, Surf *o) {
  static int depth; int on = r_onion;
  if (s < 0 || s >= D.ns || depth > 7 || alpha <= 0 || empty(r_clip(o))) return;
  int iso = s || alpha < 1;
  Surf t = iso ? r_tmp(o, &m) : *o;
  depth++, r_onion = 0, r_stack(D.s[s].l, 0, D.s[s].nl, f, m, &t), r_onion = on, depth--;
  if (iso) r_put(&t, o, (int)(alpha * 255 + .5f), 0, 0);
}

static u32 *r_cv; static u8 *r_dt; static int r_cw, r_ch, r_edits, r_rev;
static u32 r_contentgen;
static void r_damage(R r) {
  r_edits++,ui_dirty();
  if(r_cw!=D.w || r_ch!=D.h || empty(r=isect(r,CANVAS)))return;
  for(int y=r.y0/TS;y<=(r.y1-1)/TS;y++)memset(r_dt+y*TW+r.x0/TS,1,(r.x1-1)/TS-r.x0/TS+1);
}
static void dirty(R r) {
  r_contentgen++;
  if(D.s && (unsigned)D.cur<(unsigned)D.ns && (unsigned)D.lay<(unsigned)CS.nl) {
    if(fx_spatial(&LY)) {
      if(r_op.c)r_op.c->serial=++r_epoch;
      r=CANVAS;
    }
    if(LY.depth)for(int i=D.lay+1,depth=LY.depth;i<CS.nl && depth;i++)
      if(CS.l[i].depth<depth){depth=CS.l[i].depth;if(fx_active(CS.l+i)){r=CANVAS;break;}}
  }
  r_damage(r);
}
static void dirty_all(void) { dirty(CANVAS); }
static int r_refining;
static int r_tint(void) { return !r_refining && (A.tool == T_SELPEN || A.tool == T_SELERASE); }
static const u32 *r_composite(void (*report)(R)) {
  static int edits,was[9]; int now[9] = {D.w, D.h, D.cur, D.f, (int)D.bg, A.play ? 0 : A.onion, r_tint(),A.onion_alpha,A.onion_side}, live = 0, any = 0;
  if (r_op.k && (r_op.ctx[0] != D.cur || r_op.ctx[1] != D.lay || r_op.ctx[2] != D.f)) ras_commit();
  r_flush();
  if(r_cw!=D.w || r_ch!=D.h) {
    if(!resize_array(&r_dt,TW*TH,1) || !resize_array(&r_cv,(size_t)D.w*D.h,4)) {
      if(r_cw!=-1)toast("Not enough memory for the canvas view");
      return r_cw=r_ch=-1,(const u32 *)0;
    }
    r_cw=D.w,r_ch=D.h,was[0]=0;
  }
  R box={0};
  if(memcmp(was,now,sizeof was))memcpy(was,now,sizeof was),box=CANVAS,any=TW*TH;
  else {
    if(edits==r_edits)return r_cv;
    FR(i,TW*TH)if(r_dt[i])any++,box=join(box,(R){i%TW*TS,i/TW*TS,i%TW*TS+TS,i/TW*TS+TS});
  }
  edits=r_edits;
  if(!any)return r_cv;
  live=any==TW*TH;
  static R bounds[16];
  int pad[33]={0},ng=0;
  FR(i,CS.nl) {
    Layer *l=CS.l+i;
    if(!live) {
      Key *k=key_at(l,D.f);
      live=fx_active(l) || (k && (k->tween || !r_int(k->m))) || now[5];
      if(k && k->c && !live)FR(j,k->c->ns)if(k->c->s[j].kind==S_SYM){live=1;break;}
    }
    const LayerStyle *s=ls_view(l);
    if(!s || s->mute)continue;
    int d=MIN(CS.l[i].depth,32),n=ls_pad(s,1);
    if(ls_gradient(s)) {
      R a=ls_bounds(CS.l,i,D.f);
      if(ng>=LEN(bounds))box=CANVAS;
      else {
        if(memcmp(bounds+ng,&a,sizeof a))box=join(box,join(a,bounds[ng]));
        bounds[ng++]=a;
      }
    }
    live=1,pad[d]=MAX(pad[d],n);
  }
  FR(i,33)if(pad[i])box=RR(box,pad[i]);
  FR(i,live?1:TW*TH)if(live || r_dt[i]) {
    R r=box;
    if(!live) {
      int x=i%TW,y=i/TW;
      while(i+1<(y+1)*TW && r_dt[i+1])i++;
      r=(R){x*TS,y*TS,(i%TW+1)*TS,(y+1)*TS};
    }
    Surf o={r_cv,D.w,D.h,isect(CANVAS,r)};
    if(report)report(o.clip);
    u32 bg=premul(D.bg);
    for (int y = o.clip.y0; y < o.clip.y1; y++) for (int x = o.clip.x0; x < o.clip.x1; x++) r_cv[(size_t)y * D.w + x] = bg;
    r_onion = now[5], r_stack(CS.l, 0, CS.nl, D.f, ID, &o), r_onion = 0;
    if (now[6] && D.sel) for (int y = o.clip.y0; y < o.clip.y1; y++) for (int x = o.clip.x0; x < o.clip.x1; x++) { u32 *p = r_cv + (size_t)y * D.w + x; *p = over(*p, scale8(0x80802010, D.sel[(size_t)y * D.w + x])); }
  }
  return r_rev++,memset(r_dt,0,TW*TH),r_cv;
}
static const u32 *composite(void) { return r_composite(0); }

static const u32 r_none[TS * TS];
static M r_keymatrix(void) {
  Cel *c; float a; M m;
  if (key_eval(&LY,D.f,&c,&m,&a)) return m;
  Key *k=key_at(&LY,D.f); return k?k->m:ID;
}
static void r_matrix(void) { r_op.m = r_keymatrix(), r_op.mi = inv(r_op.m); }
static int r_begin(int kind, int vec) {
  if(D.lay<CS.nl && LY.pedit)return toast("Finish editing the vector mask first"),0;
  ras_commit();
  int mask=(kind==O_GRAD || kind==O_FILL) && LY.medit && LY.mask;
  if(!r_canedit(mask))return toast("This layer is locked, hidden or a folder"),0;
  if (LY.kind == L_VECTOR && !vec && !mask) return toast("This is a vector layer: rasterise it or pick a raster layer"), 0;
  u8 *copy=mask?r_mask(LY.mask):0;
  if(mask && !copy)return toast("Not enough memory to fill the mask"),0;
  r_op.back=r_snapshot();
  if(!r_op.back.s)return r_unmask(copy),toast("Not enough memory to edit"),0;
  r_op.k = kind, r_op.tool = A.tool, r_op.mods = A.mods, r_op.ctx[0] = D.cur, r_op.ctx[1] = D.lay, r_op.ctx[2] = D.f;
  if(mask) {
    r_op.under=LY.mask,r_unmask(LY.mask),LY.mask=copy,LY.mhide=0,r_op.m=r_op.mi=ID;
    return dirty_all(),1;
  }
  Key *k = key_cur();
  if(!k || !(r_op.src=cel_ref(k->c)) || !(r_op.c=cel_own(k)))return ras_cancel(),toast("Not enough memory to edit"),0;
  return r_matrix(),1;
}
static void r_restore(R b) {
  b = isect(b, CANVAS); if (empty(b)) return;
  if(r_op.under)return (void)memcpy(LY.mask,r_op.under,(size_t)D.w*D.h);
  r_op.c->serial=++r_epoch;
  for (int y = b.y0 / TS; y <= (b.y1 - 1) / TS; y++) for (int x = b.x0 / TS; x <= (b.x1 - 1) / TS; x++) { Tile **t = r_op.c->t + y * TW + x, *s = r_op.src->t[y * TW + x]; if (*t != s) r_drop(*t), *t = r_ref(s); }
}
static const u8 *r_cov_m(M m, const u8 *mask, int x, int y, int n, u8 *buf) {
  if (r_int(m)) {
    x += (int)roundf(m.e), y += (int)roundf(m.f);
    if (mask && x >= 0 && y >= 0 && y < D.h && x + n <= D.w) return mask + (size_t)y * D.w + x;
    FR(i, n) buf[i] = y < 0 || y >= D.h || x + i < 0 || x + i >= D.w ? 0 : mask ? mask[(size_t)y * D.w + x + i] : 255;
  } else FR(i, n) { V v = app(m, (V){x + i + .5f, y + .5f}); buf[i] = v.x < 0 || v.y < 0 || v.x >= D.w || v.y >= D.h ? 0 : mask ? mask[(size_t)v.y * D.w + (int)v.x] : 255; }
  return buf;
}
static const u8 *r_cov(const u8 *mask,int x,int y,int n,u8 *buf) { return r_cov_m(r_op.m,mask,x,y,n,buf); }
static int r_any(const void *p,int n) {
  const u8 *b=p;
  if(n>0 && b[0])return 1;
  while(n>=512) {
    u8 a=0;
    FR(i,512)a|=b[i];
    if(a)return 1;
    b+=512,n-=512;
  }
  u8 a=0;
  FR(i,n)a|=b[i];
  return a;
}
static Cel *r_lift(Cel *src, Cel *cut) {
  if(!D.sel && r_int(r_op.m) && !roundf(r_op.m.e) && !roundf(r_op.m.f) && !src->ns) {
    Cel *c=cel_ref(src);
    if(c && cut)FR(i,TW*TH)r_drop(cut->t[i]),cut->t[i]=0;
    return c;
  }
  Cel *c = cel_new(); u8 buf[TS];
  if(!c)return 0;
  FR(i, TW * TH) if (src->t[i]) {
    u32 *d = tile_own(c, i % TW, i / TW), *e = cut ? tile_own(cut, i % TW, i / TW) : 0;
    if(!d || (cut && !e))return cel_free(c),(Cel *)0;
    FR(y, TS) { const u8 *s = r_cov(D.sel, i % TW * TS, i / TW * TS + y, TS, buf); FR(x, TS) { int j = y * TS + x; d[j] = scale8(src->t[i]->px[j], s[x]); if (e) e[j] = scale8(e[j], 255 - s[x]); } }
  }
  return c;
}

static u8 *r_seltake(u8 *m) { if (!r_any(m, D.w * D.h)) r_unmask(m), m = 0; r_unmask(D.sel), D.sel = m; if (r_tint()) dirty_all(); return ui_dirty(), m; }
static void r_box(F4 *d, const F4 *s, int w, int h, float r) {
  int n = (int)r; float f = r - n, k = 1 / (2 * r + 1);
  FR(y, h) {
    const F4 *p = s + (size_t)y * w; F4 t = r_all(0); for (int i = -n; i <= n; i++) t += p[CL(i, 0, w - 1)];
    FR(x, w) { const F4 *a = p + MAX(x - n - 1, 0), *b = p + MIN(x + n + 1, w - 1); d[(size_t)x * h + y] = (t + (*a + *b) * f) * k, t += *b - p[MAX(x - n, 0)]; }
  }
}
static void r_gauss(F4 *p, F4 *t, int w, int h, float r, int passes) { FR(i, passes) r_box(t, p, w, h, r), r_box(p, t, h, w, r); }
static R r_maskbox(const u8 *m) {
  if(!m)return CANVAS;
  R b={D.w,D.h,0,0};
  FR(y,D.h) {
    const u8 *p=m+y*D.w;
    if(!*p && !r_any(p,D.w))continue;
    int x=0,e=D.w;
    while(x<b.x0 && !p[x])x++;
    while(e>b.x1 && !p[e-1])e--;
    b.x0=MIN(x,b.x0),b.x1=MAX(e,b.x1),b.y0=MIN(b.y0,y),b.y1=y+1;
  }
  return empty(b)?(R){0}:b;
}
static void r_maskrow(float *restrict d,const float *restrict p,int w,int n,float f,float k) {
  float t=0;
  for(int i=-n;i<=n;i++)t+=p[CL(i,0,w-1)];
  FR(x,w) {
    float b=p[MIN(x+n+1,w-1)];
    d[x]=(t+(p[MAX(x-n-1,0)]+b)*f)*k,t+=b-p[MAX(x-n,0)];
  }
}
static int r_pad(float r) { return r>0?3*((int)r+1)+1:0; }
static int r_soft(u8 *m,int stride,int w,int h,float r) {
  int n=(int)r,e=n+1;
  int rows=MIN(h,2*e+1),pitch=(w+3)&~3;
  float f=r-n,k=1/(2*r+1),*line=malloc(sizeof(float)*pitch*(3*(rows+1)+1));
  if(!line)return 0;
  FR(i,h+3*e)FR(pass,3) {
    int y=i-e*pass;
    if(y<0)break;
    float *sum=line+pitch*(1+pass*(rows+1)),*ring=sum+pitch;
    if(y<h) {
      if(!pass)FR(x,w)line[x]=m[y*stride+x];
      r_maskrow(ring+y%rows*pitch,line,w,n,f,k);
    }
    y-=e;
    if(y<0 || y>=h)continue;
    if(!y) {
      memset(sum,0,w*sizeof(float));
      for(int j=-n;j<=n;j++) {
        const float *p=ring+CL(j,0,h-1)*pitch;
        FR(x,w)sum[x]+=p[x];
      }
    }
    const float *a=ring+MAX(y-e,0)%rows*pitch,*b=ring+MIN(y+e,h-1)%rows*pitch,*c=ring+MAX(y-n,0)%rows*pitch;
    FR(x,w)line[x]=(sum[x]+(a[x]+b[x])*f)*k,sum[x]+=b[x]-c[x];
    if(pass==2)FR(x,w)m[y*stride+x]=(u8)(line[x]+.5f);
  }
  return free(line),1;
}
static int r_feather(u8 *m,float r) {
  R b=r_maskbox(m);
  if(empty(b) || r<=0)return 1;
  b=isect(RR(b,r_pad(r)),CANVAS);
  return r_soft(m+b.y0*D.w+b.x0,D.w,b.x1-b.x0,b.y1-b.y0,r);
}
static void r_select(u8 *m, int mods) {
  size_t n = (size_t)D.w * D.h; if (!m) return;
  undo_push(); const u8 *o = D.sel; int add = mods & MOD_SHIFT, sub = mods & MOD_ALT;
  if (o && add && sub) FR(i, (int)n) m[i] = MIN(m[i], o[i]); else if (o && add) FR(i, (int)n) m[i] = MAX(m[i], o[i]); else if (sub) FR(i, (int)n) m[i] = o ? MIN(o[i], 255 - m[i]) : 0;
  r_seltake(m);
}
static inline u8 r_near(const u8 *a,const u8 *u,const u8 *b,int l,int i,int r,u8 k,int diag) {
  u8 c=MAX(a[i]^k,MAX(a[l]^k,a[r]^k)),d=MAX(u[i]^k,b[i]^k);
  if(diag)d=MAX(d,MAX(MAX(u[l]^k,u[r]^k),MAX(b[l]^k,b[r]^k)));
  return MAX(c,d)^k;
}
static void r_extrema(u8 *restrict d,const u8 *a,const u8 *u,const u8 *b,int w,u8 k,int diag,int step) {
  for(int i=0;i<MIN(step,w);i++)d[i]=r_near(a,u,b,0,i,MIN(i+step,w-1),k,diag);
  if(diag)for(int i=step;i<w-step;i++)d[i]=r_near(a,u,b,i-step,i,i+step,k,1);
  else for(int i=step;i<w-step;i++)d[i]=r_near(a,u,b,i-step,i,i+step,k,0);
  for(int i=MAX(step,w-step);i<w;i++)d[i]=r_near(a,u,b,i-step,i,w-1,k,diag);
}
static int r_expand(u8 *m,int stride,int w,int h,int px,const u8 *lim) {
  int n=abs(px),box=n/2,cross=n-box;
  u8 *t=malloc(w*MIN(h,lim?2:cross+1));
  if(!t)return 0;
  for(int i=0;i<n;) {
    int diag=lim?i&1:i>=cross,step=lim?1:diag?MIN(n-i,2*(i-cross)+1):MIN(cross-i,MAX(1,i));
    int rows=MIN(h,step+1);
    FR(y,h) {
      u8 *d=t+(y%rows)*w;
      r_extrema(d,m+y*stride,m+MAX(0,y-step)*stride,m+MIN(h-1,y+step)*stride,w,px<0?255:0,diag,step);
      if(lim)FR(j,w)d[j]=MIN(d[j],lim[y*stride+j]);
      if(y>=step)memcpy(m+(y-step)*stride,t+(y-step)%rows*w,w);
    }
    for(int y=MAX(h-step,0);y<h;y++)memcpy(m+y*stride,t+y%rows*w,w);
    i+=step;
  }
  return free(t),1;
}
static int r_morph(u8 *m,int px,const u8 *lim) { return r_expand(m,D.w,D.w,D.h,px,lim); }
static void r_selop(int invert) {
  u8 *m=r_mask(0);
  if(!m)return toast("Not enough memory to change the selection");
  if(invert && D.sel)FR(i,D.w*D.h)m[i]=255-D.sel[i];
  else memset(m,255,D.w*D.h);
  undo_push(),r_seltake(m);
}
static void sel_all(void) { r_selop(0); }
static void sel_invert(void) { r_selop(1); }
static void sel_none(void) { if (D.sel) undo_push(), r_unmask(D.sel), D.sel = 0, dirty_all(); }
static void sel_grow(int px) {
  if(!D.sel)return;
  u8 *m=r_mask(D.sel);
  if(!m || !r_morph(m,px,0))return r_unmask(m),toast("Not enough memory to change the selection");
  undo_push(),r_seltake(m);
}
static u8 *r_previous(void) {
  for(int i=r_pos-1;i>=0;i--) {
    Doc *d=r_h+i;
    if(d->w==D.w && d->h==D.h && d->cur==D.cur && d->sel && d->sel!=D.sel)return d->sel;
  }
  return 0;
}
static void sel_restore(void) {
  u8 *m=r_previous();
  if(m)++*SELH(m),undo_push(),r_seltake(m);
}
typedef struct { int smooth,shift,border,contrast,opacity; float feather; } Refine;
static const Refine r_natural={.opacity=100};
static void r_margin(u8 *m,int stride,R b,int px) {
  if(b.x0>=px && b.y0>=px && b.x1<=D.w-px && b.y1<=D.h-px)return;
  int w=b.x1-b.x0;
  FR(y,b.y1-b.y0) {
    if(y+b.y0<px || y+b.y0>=D.h-px)memset(m,0,w);
    else {
      if(b.x0<px)memset(m,0,MIN(w,px-b.x0));
      if(b.x1>D.w-px) { int n=MIN(w,b.x1+px-D.w);memset(m+w-n,0,n); }
    }
    m+=stride;
  }
}
static void r_levels(u8 *p,int w,int h,float slope,float opacity) {
  u8 lut[256];
  FR(i,256)lut[i]=(u8)(CL((i-127.5f)*slope+127.5f,0,255)*opacity+.5f);
  FR(y,h) { FR(x,w)p[x]=lut[p[x]];p+=D.w; }
}
static int r_refine(u8 *m,R src,R *prev,Refine v) {
  float smooth=v.smooth*.6f,blur=v.feather*.6f;
  int pad=MAX(0,v.shift)+r_pad(smooth)+r_pad(blur)+1;
  R b=isect(RR(src,pad),CANVAS);
  int w=b.x1-b.x0,h=b.y1-b.y0;
  if(!m || empty(b))return 0;
  if(memcmp(prev,&b,sizeof b))for(int y=prev->y0;y<prev->y1;y++)memset(m+y*D.w+prev->x0,0,prev->x1-prev->x0);
  *prev=b;
  for(int y=b.y0;y<b.y1;y++)memcpy(m+y*D.w+b.x0,D.sel+y*D.w+b.x0,w);
  u8 *p=m+b.y0*D.w+b.x0;
  if(smooth>0) {
    if(!r_soft(p,D.w,w,h,smooth))return 0;
    r_levels(p,w,h,MAX(2,v.smooth*2),1);
  }
  if(v.shift && !r_expand(p,D.w,w,h,v.shift,0))return 0;
  if(v.shift<0)r_margin(p,D.w,b,-v.shift);
  if(v.border) {
    u8 *t=malloc(w*h);
    if(!t)return 0;
    FR(y,h)memcpy(t+y*w,p+y*D.w,w);
    if(!r_expand(t,w,w,h,-v.border,0))return free(t),0;
    r_margin(t,w,b,v.border);
    FR(y,h)FR(x,w)p[y*D.w+x]-=t[y*w+x];
    free(t);
  }
  if(blur>0 && !r_soft(p,D.w,w,h,blur))return 0;
  if(v.contrast || v.opacity!=100)r_levels(p,w,h,v.contrast==100?255:100.f/(100-v.contrast),v.opacity*.01f);
  SELH(m)[1]=++r_serial;
  return 1;
}
static int r_block(int i) { int s = i; if (CS.l[i].kind == L_FOLDER) while (s && CS.l[s - 1].depth > CS.l[i].depth) s--; return s; }
static u32 *r_sample(int lay) {
  Surf s=r_surf(D.w,D.h);
  if(!s.p)return 0;
  if(lay<0)render_sym(D.cur,D.f,ID,1,&s);
  else r_item(CS.l,r_block(lay),lay,D.f,ID,255,0,0,&s);
  return s.p;
}
static void sel_from_layer(void) {
  u32 *s=r_sample(D.lay);
  u8 *m=r_mask(0);
  if(!m || !s)return free(s),r_unmask(m),toast("Not enough memory to select this layer");
  FR(i,D.w*D.h)m[i]=s[i]>>24;
  free(s),undo_push(),r_seltake(m);
}
static void r_polyfill(u8 *m,int stride,R b,const V *v,int n,int step) {
  int band=MAX(64,(1<<19)/(b.x1-b.x0+2));
  for(int y0=b.y0;y0<b.y1;y0+=band) {
    if(!cov_begin((R){b.x0,y0,b.x1,MIN(b.y1,y0+band)}))return;
    V p={v[n-1].x/step,v[n-1].y/step};
    FR(i,n) {
      V q={v[i].x/step,v[i].y/step};
      cov_line(p,q),p=q;
    }
    FR(y,cov.h) {
      const float *a=cov.a+y*(cov.w+2); float t=0; u8 *p=m+(y+y0-b.y0)*stride;
      FR(x,cov.w) {
        t+=a[x];float f=fabsf(t);
        if(f>2)f=fmodf(f,2);
        f=f>1?2-f:f,p[x]=A.hardedge?(f>=.5f?255:0):(u8)(f*255+.5f);
      }
    }
  }
}
static void r_corners(V *q, R b) { q[0] = (V){b.x0, b.y0}, q[1] = (V){b.x1, b.y0}, q[2] = (V){b.x1, b.y1}, q[3] = (V){b.x0, b.y1}; }
static R r_marquee(V a,V b) {
  if(A.marquee==SEL_ROW)return (R){0,(int)floorf(b.y),D.w,(int)floorf(b.y)+1};
  if(A.marquee==SEL_COLUMN)return (R){(int)floorf(b.x),0,(int)floorf(b.x)+1,D.h};
  float dx=b.x-a.x,dy=b.y-a.y;
  if(A.ratio) {
    float k=((float[]){0,1,4/3.f,3/2.f,16/9.f,3/4.f,2/3.f,9/16.f})[A.ratio];
    float h=MAX(fabsf(dx)/k,fabsf(dy));
    dx=copysignf(h*k,dx),dy=copysignf(h,dy);
  }
  int x=roundf(a.x),y=roundf(a.y),w=roundf(a.x+dx)-x,h=roundf(a.y+dy)-y;
  if(A.ratio==1)w=(int)copysignf(roundf(fabsf(dx)),dx),h=(int)copysignf(roundf(fabsf(dy)),dy);
  if(A.centred)return (R){x-abs(w),y-abs(h),x+abs(w),y+abs(h)};
  return (R){x+MIN(0,w),y+MIN(0,h),x+MAX(0,w),y+MAX(0,h)};
}
static V r_ring[2048];
static int r_boundary(R b) {
  if(empty(b))return 0;
  if(A.marquee!=SEL_OVAL && (A.marquee!=SEL_ROUND || !A.corner))return r_corners(r_ring,b),4;
  float x=(b.x1-b.x0)*.5f,y=(b.y1-b.y0)*.5f;
  if(A.marquee==SEL_ROUND)x=y=MIN(MIN(x,y),A.corner);
  int n=CL((int)ceilf(sqrtf(MAX(x,y))*2),4,511),p=n+1;
  FR(i,p) {
    float t=i*(1.57079632679f/n),c=i==n?0:cosf(t),s=i==n?1:sinf(t);
    float u=x*(1-c),v=y*(1-s);
    r_ring[i]=(V){b.x1-u,b.y1-v},r_ring[2*p-1-i]=(V){b.x0+u,b.y1-v};
    r_ring[2*p+i]=(V){b.x0+u,b.y0+v},r_ring[4*p-1-i]=(V){b.x1-u,b.y0+v};
  }
  return 4*p;
}

typedef struct {
  u8 *m,*lim;
  u32 *p,key;
  const Cel *cel;
  int dx,dy,gw,gh,tol,edge,skip;
  const u8 *mask;
} Flood;
typedef struct { int x,e,y; } Span;
static inline const Tile *r_floodtile(const Flood *f,int x,int y) {
  if((unsigned)x>=f->gw*TS || (unsigned)y>=f->gh*TS)return 0;
  return f->cel->t[y/TS*f->gw+x/TS];
}
static inline u32 r_read(const Flood *f,int x,int y) {
  if(f->p)return f->p[y*D.w+x];
  if(f->mask)return f->mask[y*D.w+x];
  x-=f->dx,y-=f->dy;
  const Tile *t=r_floodtile(f,x,y);
  return t?t->px[y%TS*TS+x%TS]:0;
}
static inline int r_diff(u32 a,u32 b) {
  if(a==b)return 0;
  int d=0;
  FR(i,4) {
    int k=abs((int)CH(a,i)-(int)CH(b,i));
    d=MAX(d,k);
  }
  return d;
}
static inline int r_inside(Flood *f,int x,int y) {
  int i=y*D.w+x;
  if(f->m[i])return 0;
  if(f->lim)return f->lim[i];
  int d=r_diff(r_read(f,x,y),f->key);
  if(d<=f->tol)return 1;
  if(f->edge)f->m[i]=f->edge==1?255-d:255;
  return 0;
}
static inline int r_across(Flood *f,int x,int y,int dir) {
  while(x>=0 && x<D.w) {
    int n=(x-f->dx)&(TS-1);
    int len=dir<0?MIN(n+1,x+1):MIN(TS-n,D.w-x);
    if(f->skip && !r_floodtile(f,x-f->dx,y-f->dy))x+=dir*len;
    else FR(i,len) {
      if(!r_inside(f,x,y))return x;
      x+=dir;
    }
  }
  return x;
}
static Span r_span(Flood *f,int x,int y) {
  int e=r_across(f,x+1,y,1);
  x=r_across(f,x-1,y,-1)+1;
  memset(f->m+y*D.w+x,255,e-x);
  return (Span){x,e,y};
}
static int r_spread(Flood *f,int x,int y,R *box) {
  Span stack[128],*sp=stack;
  int cap=LEN(stack),n=1;
  stack[0]=r_span(f,x,y);
  R b={x,y,x+1,y+1};
  while(n) {
    Span a=sp[--n];
    b=join(b,((R){a.x,a.y,a.e,a.y+1}));
    for(int row=a.y-1;row<=a.y+1;row+=2)if(row>=0 && row<D.h) {
      int j=a.x;
      while(j<a.e) {
        u8 *line=f->m+row*D.w;
        if(line[j]) {
          u8 *q=memchr(line+j,0,a.e-j);
          if(!q)break;
          j=q-line;
        }
        if(!r_inside(f,j,row)){j++;continue;}
        if(n==cap) {
          Span *p=malloc(sizeof *sp*cap*2);
          if(!p){if(sp!=stack)free(sp);return 0;}
          memcpy(p,sp,sizeof *sp*cap);
          if(sp!=stack)free(sp);
          sp=p,cap*=2;
        }
        sp[n]=r_span(f,j,row),j=sp[n++].e;
      }
    }
  }
  if(sp!=stack)free(sp);
  *box=f->edge?isect(RR(b,1),CANVAS):b;
  return 1;
}
static void r_compare(u8 *restrict d,const u32 *restrict p,int n,u32 key,int tol) {
  if(!tol)FR(i,n)d[i]=p[i]==key?255:0;
  else FR(i,n)d[i]=r_diff(p[i],key)<=tol?255:0;
}
static void r_candidates(const Flood *f,u8 *ok) {
  if(f->p)return r_compare(ok,f->p,D.w*D.h,f->key,f->tol);
  if(f->mask) {
    FR(i,D.w*D.h)ok[i]=abs(f->mask[i]-(int)f->key)<=f->tol?255:0;
    return;
  }
  memset(ok,r_diff(0,f->key)<=f->tol?255:0,D.w*D.h);
  FR(y,f->gh)FR(x,f->gw) {
    const Tile *t=f->cel->t[y*f->gw+x];
    if(!t)continue;
    int dx=x*TS+f->dx,dy=y*TS+f->dy;
    R b=isect(CANVAS,((R){dx,dy,dx+TS,dy+TS}));
    if(!empty(b))for(int v=b.y0;v<b.y1;v++)
      r_compare(ok+v*D.w+b.x0,t->px+(v-dy)*TS+(b.x0-dx),b.x1-b.x0,f->key,f->tol);
  }
}
static int r_fringe(Flood *f,R b) {
  int w=b.x1-b.x0,h=b.y1-b.y0;
  u8 *t=malloc(w*2),*m=f->m+b.y0*D.w+b.x0;
  if(!t)return 0;
  FR(y,h) {
    u8 *d=t+(y&1)*w,*a=m+y*D.w;
    r_extrema(d,a,y?a-D.w:a,y+1<h?a+D.w:a,w,0,0,1);
    if(f->edge==1 && memcmp(d,a,w))
      FR(x,w)if(d[x] && !a[x])d[x]=255-r_diff(r_read(f,b.x0+x,b.y0+y),f->key);
    if(y)memcpy(a-D.w,t+(!(y&1))*w,w);
  }
  memcpy(m+(h-1)*D.w,t+((h-1)&1)*w,w);
  return free(t),1;
}
static u8 *r_flood(float fx,float fy,u32 *key,R *box) {
  int w=D.w,h=D.h,n=w*h,x=(int)fx,y=(int)fy,src=D.lay;
  if(fx<0 || fy<0 || x>=w || y>=h)return 0;
  FR(i,CS.nl)if(CS.l[i].src && CS.l[i].kind!=L_FOLDER)src=i;
  if(A.alllay)src=-1;
  Flood f={.tol=A.tol,.edge=A.hardedge?0:src==D.lay?1:2};
  Layer *l=src>=0?CS.l+src:0;
  M m;float a;Cel *c;
  if(src==D.lay && LY.medit && LY.mask)f.mask=LY.mask,f.edge=0;
  else if(l && l->kind==L_RASTER && (l->mhide || !l->mask) && (!l->path.c || l->phide) && !ls_view(l) && !l->nfx && !r_onion && fx_stage.layer!=l &&
     key_eval(l,D.f,&c,&m,&a) && c->t && a==1 && r_int(m)) {
    f.cel=c,f.gw=GRID(c)&65535,f.gh=GRID(c)>>16;
    f.dx=roundf(CL(m.e,-1e7f,1e7f)),f.dy=roundf(CL(m.f,-1e7f,1e7f));
  } else f.p=r_sample(src);
  u8 *ok=0,*lim=0;
  f.m=r_mask(0);
  if(!f.m || (!f.p && !f.cel && !f.mask))goto fail;
  f.key=*key=r_read(&f,x,y);
  int gap=A.contig?(A.gap+1)/2:0;
  f.skip=!gap && f.cel && r_diff(0,f.key)<=f.tol;
  if(gap || !A.contig) {
    ok=gap?malloc(n):f.m;
    if(!ok)goto fail;
    r_candidates(&f,ok);
    if(gap) {
      lim=malloc(n);
      if(!lim)goto fail;
      memcpy(lim,ok,n);
      if(!r_morph(lim,-gap,0))goto fail;
      f.lim=lim[y*w+x]?lim:ok;
    }
  }
  if(A.contig && !r_spread(&f,x,y,box))goto fail;
  if(ok) {
    if(lim) {
      if(f.lim==lim) {
        R r=isect(RR((*box),gap+1),CANVAS);
        int i=r.y0*w+r.x0;
        if(!r_expand(f.m+i,w,r.x1-r.x0,r.y1-r.y0,gap+1,ok+i))goto fail;
        *box=r;
      }
      free(lim),lim=0,free(ok);
    } else *box=CANVAS;
    ok=0;
    if(f.edge) {
      *box=isect(RR((*box),1),CANVAS);
      if(!r_fringe(&f,*box))goto fail;
    }
    if(!A.contig)*box=r_maskbox(f.m);
  }
  return free(f.p),f.m;
fail:
  if(ok!=f.m)free(ok);
  return free(lim),free(f.p),r_unmask(f.m),toast("Not enough memory to fill this area"),NULL;
}
static int r_full(const u8 *p,int n) {
  u8 a=255;
  FR(i,n)a&=p[i];
  return a==255;
}
static const Fill r_plain={.opacity=100,.scale=100,.pattern=37};
typedef struct {
  const Tip *tip;
  M g;
  int kind,smooth,pot,opaque;
  const u32 *rgba;
  float opacity;
  F4 ramp[257];
} Ink;
static Paint r_gradient(int mask) {
  return A.fill.kind>=P_LINEAR?A.fill:(Paint){.kind=P_LINEAR,.c={mask?~0u:A.col[0],mask?0xff000000:A.col[1]}};
}
static Paint r_paint(Fill f,R b,int mask) {
  u32 fg=mask?~0u:A.col[0],bg=mask?0xff000000:A.col[1];
  Paint p={.kind=P_SOLID,.c={f.kind==INK_BG?bg:fg,bg},.g=ID};
  if(f.kind<INK_GRAD)return p;
  float a=f.angle*.01745329252f,c=cosf(a),s=sinf(a);
  if(f.angle%90==0)c=roundf(c),s=roundf(s);
  if(f.kind==INK_TILE) {
    float k=MAX(f.scale,1)*.01f;
    p.g=(M){k*c,k*s,-k*s,k*c,f.x+(f.local?b.x0:0),f.y+(f.local?b.y0:0)};
  } else {
    p=f.ramp.kind>=P_LINEAR?f.ramp:f.ramp.kind?p:r_gradient(mask);
    p.kind=f.radial?P_RADIAL:P_LINEAR;
    float x=(b.x0+b.x1)*.5f,y=(b.y0+b.y1)*.5f,w=MAX(1,b.x1-b.x0-1),h=MAX(1,b.y1-b.y0-1);
    if(p.kind==P_LINEAR) {
      float d=w*fabsf(c)+h*fabsf(s);
      p.g=(M){d*c,d*s,-d*s,d*c,x-d*c*.5f,y-d*s*.5f};
    } else p.g=(M){w*.5f,0,0,h*.5f,x,y};
  }
  return p;
}
static inline F4 r_pm(F4 v) { float a=v[3]/255;v[3]=255;return v*a; }
static void r_ink(Ink *z,const Paint *p,Fill f,M m) {
  z->g=mul(inv(p->g),m),z->kind=p->kind,z->opacity=f.opacity*.01f;
  z->tip=f.kind==INK_TILE?grain_get(f.pattern):0;
  if(z->tip) {
    z->smooth=f.smooth && !r_int(z->g),z->rgba=f.colour?0:z->tip->c;
    int w=z->tip->w,h=z->tip->h;
    z->pot=!((w&(w-1)) | (h&(h-1)));
    z->opaque=!z->rgba && (!f.colour || (f.colour==1 && (p->c[0]&p->c[1])>>24==255));
    if(!z->rgba) {
      F4 fg=r_in(p->c[0]),bg=r_in(p->c[1]);
      FR(i,256) {
        float a=i/255.f; F4 c=fg;
        if(!f.colour)c=r_all(255-i),c[3]=255;
        else if(f.colour==1)c=bg+(fg-bg)*a;
        else c[3]*=a;
        z->ramp[i]=z->smooth?r_pm(c):c;
      }
    }
  } else {
    Paint flat=*p;
    flat.kind=MIN(p->kind,P_LINEAR);
    FR(i,p->kind>=P_LINEAR?257:1)z->ramp[i]=r_in(paint_at(&flat,ID,i/255.f,0));
  }
}
static inline F4 r_dye(const Ink *z,int i) {
  return z->rgba?r_in(z->rgba[i]):z->ramp[z->tip->a[i]];
}
static inline F4 r_linear(const Ink *z,int i) {
  return z->rgba?r_pm(r_in(z->rgba[i])):z->ramp[z->tip->a[i]];
}
static inline int r_mod(int a,int n) { int j=a%n;return j<0?j+n:j; }
static inline F4 r_inkat(const Ink *z,float x,float y) {
  V v=app(z->g,(V){x,y});
  if(z->tip) {
    int w=z->tip->w,h=z->tip->h;
    float a=v.x-.5f*z->smooth,b=v.y-.5f*z->smooth;
    if(!(fabsf(a)<2e9f && fabsf(b)<2e9f))return r_all(0);
    int u=(int)floorf(a),q=(int)floorf(b);
    int i=z->pot?u&(w-1):r_mod(u,w),j=z->pot?q&(h-1):r_mod(q,h);
    if(!z->smooth)return r_dye(z,j*w+i);
    a-=floorf(a),b-=floorf(b);
    int k=i+1==w?0:i+1,l=j+1==h?0:j+1;
    F4 c=(r_linear(z,j*w+i)*(1-a)+r_linear(z,j*w+k)*a)*(1-b)+
      (r_linear(z,l*w+i)*(1-a)+r_linear(z,l*w+k)*a)*b;
    if(z->opaque)return c[3]=255,c;
    float t=c[3];
    if(t>0)c*=255/t,c[3]=t;
    return c;
  }
  if(z->kind<P_LINEAR)return z->ramp[0];
  float t=z->kind==P_LINEAR?v.x:sqrtf(v.x*v.x+v.y*v.y);
  t=CL(t,0.f,1.f)*255;
  int k=(int)t;
  return z->ramp[k]+(z->ramp[k+1]-z->ramp[k])*(t-k);
}
static int r_covered(const u8 *m,int x,int y) {
  if(x<0 || y<0 || x>D.w-TS || y>D.h-TS)return 0;
  if(m || D.sel)FR(i,TS) {
    int j=(y+i)*D.w+x;
    if((m && !r_full(m+j,TS)) || (D.sel && !r_full(D.sel+j,TS)))return 0;
  }
  return 1;
}
static void r_applyfill(const u8 *mask,const Paint *p,u32 key,R box,Fill f) {
  if(empty(box))return;
  Ink z;r_ink(&z,p,f,r_op.m);
  if(r_op.under) {
    for(int y=box.y0;y<box.y1;y++)for(int x=box.x0;x<box.x1;x++) {
      int i=y*D.w+x;
      if((mask && !mask[i]) || (D.sel && !D.sel[i]))continue;
      F4 c=r_inkat(&z,x+.5f,y+.5f);
      float a=z.opacity*c[3]/255,o=r_op.under[i];
      if(mask)a*=mask[i]/255.f;
      if(D.sel)a*=D.sel[i]/255.f;
      LY.mask[i]=o+(r_lum(c)-o)*a+.5f;
    }
    return dirty(box);
  }
  R b=isect(r_bbox(r_op.mi,box),CANVAS);
  if(empty(b))return;
  F4 kc=r_in(key);
  u8 b0[TS],b1[TS],full[TS];
  memset(full,255,TS);
  int fast=!z.tip && p->kind==P_SOLID && p->c[0]>>24==255 && !LY.alock && f.opacity==100;
  int soft=mask && A.feather>0,repeat=z.tip && r_int(z.g) && fabsf(z.g.e)<1e8f && fabsf(z.g.f)<1e8f;
  enum { SLOTS=IMG_MAX/TS };
  struct { const Tile *from; Tile *to; } cache[SLOTS];
  int nx=0,ny=1;
  if(r_int(r_op.m) && fabsf(r_op.m.e)<1e8f && fabsf(r_op.m.f)<1e8f) {
    if(!z.tip) {
      if(p->kind==P_SOLID)nx=1;
      else if(p->kind==P_LINEAR && !z.g.c)nx=TW;
      else if(p->kind==P_LINEAR && !z.g.a)nx=1,ny=TH;
    } else if(repeat || (!z.g.c && !z.g.b && z.g.a==z.g.d && (z.g.a==.5f || z.g.a==.25f || z.g.a==.125f))) {
      int k=repeat?1:(int)(1/z.g.a),w=k*z.tip->w,h=k*z.tip->h;
      nx=w/MIN(TS,w&-w),ny=h/MIN(TS,h&-h);
    }
  }
  if(nx*ny>SLOTS)nx=0;
  if(nx)memset(cache,0,nx*ny*sizeof *cache);
  for(int ty=b.y0/TS;ty*TS<b.y1;ty++)for(int tx=b.x0/TS;tx*TS<b.x1;tx++) {
    int pos=ty*TW+tx;
    const Tile *t=r_op.src->t[pos];
    if(!t && LY.alock)continue;
    if(nx && tx*TS>=b.x0 && ty*TS>=b.y0 && (tx+1)*TS<=b.x1 && (ty+1)*TS<=b.y1 &&
       r_covered(mask,tx*TS+(int)roundf(r_op.m.e),ty*TS+(int)roundf(r_op.m.f))) {
      int i=ty%ny*nx+tx%nx;
      if(cache[i].to && (fast || cache[i].from==t)) {
        r_drop(r_op.c->t[pos]),r_op.c->t[pos]=r_ref(cache[i].to);
        continue;
      }
      tile_own(r_op.c,tx,ty),cache[i].to=r_op.c->t[pos],cache[i].from=t;
    }
    const u32 *in=t?t->px:r_none;
    u32 *out=0;
    int X=MAX(tx*TS,b.x0),w=MIN(tx*TS+TS,b.x1)-X;
    for(int y=MAX(ty*TS,b.y0);y<MIN(ty*TS+TS,b.y1);y++) {
      const u8 *m=r_cov(mask,X,y,w,b0);
      if(!r_any(m,w))continue;
      const u8 *s=D.sel?r_cov(D.sel,X,y,w,b1):full;
      if(D.sel && !r_any(s,w))continue;
      if(!out)out=tile_own(r_op.c,tx,ty);
      int j=y%TS*TS+X%TS;
      if(fast && r_full(m,w) && (!D.sel || r_full(s,w))) {
        FR(i,w)out[j+i]=p->c[0];
        continue;
      }
      int u=0,v=0;
      if(repeat)u=r_mod(X+(int)roundf(z.g.e),z.tip->w),v=r_mod(y+(int)roundf(z.g.f),z.tip->h)*z.tip->w;
      FR(i,w) {
        int h=u;
        if(repeat && ++u==z.tip->w)u=0;
        if(!m[i] || !s[i])continue;
        F4 o=r_in(in[j+i]),c=repeat?r_dye(&z,h+v):r_inkat(&z,X+i+.5f,y+.5f);
        float a=s[i]*c[3]*z.opacity/65025;
        c[3]=255;
        if(m[i]<255) {
          if(soft)a*=m[i]/255.f;
          else c=o+(c-kc)*(m[i]/255.f);
        }
        if(LY.alock)c=c*(o[3]/255),c[3]=o[3];
        out[j+i]=r_out(o+(c-o)*a);
      }
    }
  }
  dirty(box);
}
static void r_fill(const u8 *mask,const Paint *p,u32 key,R box) {
  r_applyfill(mask,p,key,D.sel?isect(box,r_maskbox(D.sel)):box,r_plain);
}
static void r_pour(Fill f,const u8 *mask,u32 key,R box) {
  if(D.sel)box=isect(box,r_maskbox(D.sel));
  Paint p=r_paint(f,box,!!r_op.under);
  r_applyfill(mask,&p,key,box,f);
}

typedef struct { _Alignas(16) float m[TS * TS]; float *g; F4 *c; R d; int pool,next; } Sk;
enum { SYM_MAX = 64 };
typedef struct {
  const Brush *b; const Tip *grain; Surf *out; R box; int tool, gw, gh, mix, buf, lock, n, nlog, nhand, nsnap, ncopy, redo, dx, dy, pending, failed; u32 seed, rng;
  Sk **t; Pen raw, sm, last, mid, pos, start, wait, *log, *hand, *snap; F4 ink, load[SYM_MAX]; M copy[SYM_MAX]; float k, ia, dist, len, ang, rest; V still, anchor, grab, cell, held, origin; u8 *sel, *mask;
} Stroke;
static Stroke sk; static Pen r_end0;
static Sk *r_spare[4][16]; static int r_nspare[4];

static float r_rnd(void) { sk.rng ^= sk.rng << 13, sk.rng ^= sk.rng >> 17, sk.rng ^= sk.rng << 5; return (sk.rng >> 8) / 16777216.f; }
static float r_jit(float amount) { return amount > 0 ? amount * r_rnd() : 0; }
static F4 r_hue(float turns) { float c = cosf(turns * 6.2831853f), s = sinf(turns * 6.2831853f) * .57735027f, t = (1 - c) / 3; return (F4){c + t, t - s, t + s, 0}; }
static F4 r_hsl(F4 v, F4 k, float sat, float light) {
  float hi = r_hi(v), lo = r_lo(v), g = (hi + lo) / 2; v = (F4){v[0] * k[0] + v[1] * k[1] + v[2] * k[2], v[0] * k[2] + v[1] * k[0] + v[2] * k[1], v[0] * k[1] + v[1] * k[2] + v[2] * k[0], 0};
  float h = r_hi(v), l = r_lo(v); if (h > l) v = (v - l) * ((hi - lo) / (h - l)) + lo;
  return r_max(r_all(0), r_min(r_all(255), (g + (v - g) * (1 + sat + MAX(sat, 0) * 2)) * (1 - fabsf(light)) + MAX(light, 0) * 255));
}

typedef struct { int id, sh, n, w[12], h[12], tw, th; float cx[12], cy[12]; u32 *p[12]; } Pyr;
static const Pyr *r_tip(int id, float size) {
  static Pyr cache[16]; static int next; const Tip *t = tip_get(id); int sh = 0; if (!t || !io_ok()) return 0;
  while (MAX(t->w, t->h) >> (sh + 1) >= MAX(size,1)) sh++;
  FR(i, LEN(cache)) if (cache[i].n && cache[i].id == id && cache[i].sh == sh) return cache + i;
  Pyr *y = cache + next++ % LEN(cache); FR(i, y->n) free(y->p[i]);
  int w = ((t->w - 1) >> sh) + 3, h = ((t->h - 1) >> sh) + 3; F4 *a = calloc((size_t)w * h, sizeof *a); float k = 1.f / (1 << sh);
  *y = (Pyr){id, sh, 1, {w}, {h}, t->w, t->h, {t->w * k / 2 + 1}, {t->h * k / 2 + 1}, {malloc((size_t)w * h * 4)}};
  if(!a || !y->p[0])return free(a),free(y->p[0]),y->n=0,(Pyr *)0;
  FR(j, t->h) FR(i, t->w) a[(size_t)((j >> sh) + 1) * w + (i >> sh) + 1] += t->c ? r_in(t->c[(size_t)j * t->w + i]) : r_all(t->a[(size_t)j * t->w + i]);
  FR(i, w * h) y->p[0][i] = r_out(a[i] * (k * k));
  free(a);
  while (y->n < LEN(y->p) && MAX(w,h)>6) {
    int n=y->n;
    if(!(y->p[n]=r_halve(y->p[n-1],&w,&h,1,1))) {
      FR(i,n)free(y->p[i]);
      y->n=0;return 0;
    }
    y->w[n]=w,y->h[n]=h,y->cx[n]=y->cx[n-1]/2+1,y->cy[n]=y->cy[n-1]/2+1,y->n++;
  }
  return y;
}

static Sk *r_sk(int tx, int ty) {
  Sk **p = sk.t + ty * sk.gw + tx, *s = *p; const Brush *b = sk.b; if (s) return s;
  int id = !!sk.buf + !!sk.grain*2;
  if (r_nspare[id]) s = r_spare[id][--r_nspare[id]];
  else {
    s = malloc(sizeof *s + TS*TS*((sk.buf ? sizeof(F4) : 0) + (sk.grain ? sizeof(float) : 0)));
    if(!s)return sk.failed=1,(Sk *)0;
    s->pool = id, s->c = sk.buf ? (F4 *)(s+1) : 0, s->g = sk.grain ? (float *)(s+1) + (sk.buf ? TS*TS*4 : 0) : 0;
  }
  *p = s, memset(s->m,0,sizeof s->m), s->d = (R){0};
  if (sk.mix) {
    const Tile *t = sk.out ? 0 : r_op.src->t[ty * sk.gw + tx]; if (t) FR(i, TS * TS) s->c[i] = r_in(t->px[i]);
    else if (!sk.out) memset(s->c,0,TS*TS*sizeof *s->c);
    if (sk.out) FR(y, MIN(TS, sk.out->h - ty * TS)) FR(x, MIN(TS, sk.out->w - tx * TS)) s->c[y * TS + x] = r_in(sk.out->p[(ty * TS + y) * sk.out->w + tx * TS + x]);
  } else if(s->c) memset(s->c,0,TS*TS*sizeof *s->c);
  if (sk.grain) {
    const Tip *g = sk.grain;
    float z = 1 / (b->gscale > 0 ? b->gscale : 1);
    int I[TS],J[TS];float U[TS];
    FR(x,TS) {
      float u=(tx*TS+x+sk.origin.x)*z;
      if(u<0)u-=floorf(u/g->w)*g->w;
      int i=(int)u;
      I[x]=i%g->w,J[x]=(i+1)%g->w,U[x]=b->pixel?0:u-i;
    }
    FR(y,TS) {
      float v=(ty*TS+y+sk.origin.y)*z;
      if(v<0)v-=floorf(v/g->h)*g->h;
      int j=(int)v;
      const u8 *a=g->a+j%g->h*g->w,*d=g->a+(j+1)%g->h*g->w;
      v=b->pixel?0:v-j;
      FR(x,TS) {
        float u=U[x];
        s->g[y*TS+x]=1-b->tex/255*((a[I[x]]*(1-u)+a[J[x]]*u)*(1-v)+(d[I[x]]*(1-u)+d[J[x]]*u)*v);
      }
    }
  }
  return s;
}
static Sk *r_touch(int tx,int ty,R d) {
  Sk *s=r_sk(tx,ty);
  if(!s)return 0;
  if(empty(s->d))s->next=sk.pending,sk.pending=ty*sk.gw+tx+1;
  s->d=join(s->d,d);
  return s;
}
static float r_rad(Pen p) {
  const Brush *b = sk.b; float len = 10*b->size*sk.k, cap = sk.len > 0 ? .5f*sk.len : len, t = b->taperi > 0 && sk.dist > 0 ? MIN(1, sk.dist / MIN(cap,b->taperi*len)) : 1;
  if (b->tapero > 0 && sk.len > 0) t *= CL((sk.len - sk.dist) / MIN(cap,b->tapero*len), 0.f, 1.f);
  t *= b->size * .5f * sk.k * (1 + 4 * b->tsize * p[PEN_TILT]) * (b->psize ? b->minsize + (1 - b->minsize) * p[PEN_P] : 1);
  return b->pixel ? MAX(1, roundf(2 * t)) / 2 : t;
}
static V r_cell(V c, float r) { float h = (int)(2 * r) & 1 ? .5f : 0; return (V){floorf(c.x + .5f - h) + h, floorf(c.y + .5f - h) + h}; }
static F4 r_under(float cx, float cy, float r) {
  F4 s = r_all(0); float n = 1e-6f, st = MAX(1, r / 8);
  int at[18],count=0;float xx[18];
  for(float x=-r;x<=r;x+=st) {
    int i=(int)floorf(cx+x);
    if(i>=sk.box.x0 && i<sk.box.x1)at[count]=i,xx[count++]=x*x;
  }
  for(float y=-r;y<=r;y+=st) {
    int Y=(int)floorf(cy+y);
    if(Y<sk.box.y0 || Y>=sk.box.y1)continue;
    int tile=-1;
    const F4 *row=0;
    FR(i,count) {
      float w=1-(xx[i]+y*y)/(r*r+.01f);
      if(w<=0)continue;
      int X=at[i];
      if(X/TS!=tile) {
        Sk *t=r_sk(X/TS,Y/TS);if(!t)return s;
        row=t->c+Y%TS*TS,tile=X/TS;
      }
      s+=row[X%TS]*w,n+=w;
    }
  }
  return s * (1 / n);
}
static void r_dab1(Pen p, float e, int copy) {
  const Brush *b = sk.b; int tool = sk.tool; M sym = sk.copy[copy]; float dia = 2 * r_rad(p), rr = dia / 2 * (1 - r_jit(b->jsize)), r = MAX(b->pixel ? roundf(2 * rr) / 2 : rr, .5f), R0 = r + .5f;
  V at = {p[PEN_X] + dia * b->scatter * (r_jit(b->scatter > 0) * 2 - 1), p[PEN_Y] + dia * b->scatter * (r_jit(b->scatter > 0) * 2 - 1)}; at = app(sym, at); if (b->pixel) at = r_cell(at, r); float cx = at.x, cy = at.y;
  if (b->pixel) rr = r;
  float dens = b->dens * (b->pdens ? b->mindens + (1 - b->mindens) * p[PEN_P] : 1) * (1 - .85f * b->tdens * p[PEN_TILT]) * (1 - r_jit(b->jdens)), cap = rr / r * (tool == T_MARKER ? dens : 1);
  int bristle = (tool == T_BRUSH || tool == T_WATER) && !b->scatter && ((b->tip >= 11 && b->tip <= 18) || b->tip == 26);
  float f = bristle ? (1 - powf(1 - .97f * dens, MIN(1.f, 10 * e))) * sk.ia :
    tool == T_MARKER ? 1 : (1 - powf(1 - MIN(dens, tool == T_AIR ? .97f : 1), (e + (1 - e) * MIN(1, b->scatter * 2)) * (tool == T_AIR ? 2.5f : 1))) * (sk.mix ? sk.ia : 1);
  float asp = MAX(.02f, (b->round > 0 ? b->round : 1) * (1 - r_jit(b->jround))), th = 6.2831853f * (b->angle + r_jit(b->jangle) - b->jangle / 2 + (b->follow == 1 ? sk.ang : b->follow == 2 ? p[PEN_LEAN] : b->follow == 3 ? p[PEN_TWIST] : 0)), c0 = cosf(th), s0 = sinf(th);
  float co = sym.a * c0 + sym.c * s0, si = sym.b * c0 + sym.d * s0, ox = sym.c * c0 - sym.a * s0, oy = sym.d * c0 - sym.b * s0;
  int tip = b->tip ? tip_pick(b->tip,sk.n-1,p[PEN_P],sk.ang,p[PEN_TILT],p[PEN_LEAN],sk.seed) : 0;
  const Pyr *T = tip ? r_tip(tip, b->size * sk.k) : 0; const u32 *tp = 0; float g = 1 / asp, ux = 0, uy = 0, vx = 0, vy = 0, tx0 = 0, ty0 = 0; int tw = 0, thh = 0;
  if(tip && !T){ sk.failed=1;return; }
  if (!b->pixel && !T && asp*r < .5f) cap *= 2*asp*r,g=2*r;
  if (T) {
    int l = 0, d = MAX(T->tw, T->th); while (l < T->n - 1 && d / (2 * r) / (1 << (T->sh + l)) > 1.5f) l++;
    float z = d / (2 * r) / (1 << (T->sh + l)), zx = b->flip && r_rnd() < .5f ? -z : z, zy = (b->flip && r_rnd() < .5f ? -z : z) * g; R0 = hypotf(T->tw, T->th) / d * r + 1;
    ux = co * zx, uy = si * zx, vx = ox * zy, vy = oy * zy, tp = T->p[l], tw = T->w[l], thh = T->h[l], tx0 = T->cx[l] - .5f, ty0 = T->cy[l] - .5f;
  }
  float qa = co * co + si * si * g * g, qb = co * si * (1 - g * g), qc = si * si + co * co * g * g, iw = 1 / (b->pixel ? 1 : MAX(sk.mix ? MIN(2, R0) : 1, r * (1 - b->hard)));
  F4 ink = sk.ink, hue = r_hue(0), mixc = r_all(0), *bl = 0; float sat = 0, lit = 0, bd = 0; int jc = b->jhue > 0 || b->jsat > 0 || b->jval > 0, stamp = sk.buf && T && tip_get(tip)->c;
  if (jc) {
    float range=b->jhue;
    if (range>1) {
      if (r_hi(ink)-r_lo(ink)<32) ink=(F4){255,59,112,sk.ink[3]};
      range-=1;
    }
    hue = r_hue(r_jit(range) - range/2), sat = r_jit(b->jsat) * 2 - b->jsat, lit = r_jit(b->jval) - b->jval / 2, ink = r_hsl(ink, hue, MIN(sat, sat / 3), lit), ink[3] = sk.ink[3];
  }
  float centerx = cx, centery = cy;
  int wrap = sk.out ? 0 : A.wrap;
  if (wrap&1) centerx -= floorf(cx/D.w)*D.w;
  if (wrap&2) centery -= floorf(cy/D.h)*D.h;
  int x0 = wrap&1 && centerx+R0 > D.w ? -1 : 0, x1 = wrap&1 && centerx-R0 < 0;
  int y0 = wrap&2 && centery+R0 > D.h ? -1 : 0, y1 = wrap&2 && centery-R0 < 0;
  for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) {
  cx = centerx+i*D.w, cy = centery+j*D.h;
  R q = isect((R){(int)floorf(cx - R0), (int)floorf(cy - R0), (int)ceilf(cx + R0) + 1, (int)ceilf(cy + R0) + 1}, sk.box), B = {0};
  if (empty(q)) continue;
  if (tool == T_BLUR) {
    float k = MAX(1, r * .12f); B = isect(RR(q, (int)k + 2), sk.box); int w = B.x1 - B.x0, h = B.y1 - B.y0; static F4 *wet; static size_t cap;
    size_t size=(size_t)w*h;
    if(size>cap) {
      if(!resize_array(&wet,size,2*sizeof(F4))){ sk.failed=1;return; }
      cap=size;
    }
    bl=wet;
    FR(y,h)for(int x=B.x0,n;x<B.x1;x+=n) {
      int Y=y+B.y0;
      Sk *t=r_sk(x/TS,Y/TS);if(!t)return;
      n=MIN(B.x1-x,TS-x%TS);
      memcpy(bl+(size_t)y*w+x-B.x0,t->c+Y%TS*TS+x%TS,sizeof(F4)*n);
    }
    r_gauss(bl, bl + w * h, w, h, k, 1);
  } else if (sk.mix && (tool==T_WATER || b->blend)) {
    F4 s = r_under(cx, cy, r);if(sk.failed)return; int wat = tool == T_WATER; float dil = wat ? 1 : b->dilute;
    F4 *load = sk.load + copy;
    *load = sk.n > 1 ? s + (*load - s) * powf(b->persist * .98f, e * 4) : s;
    float a = (*load)[3] / 255; F4 full = a > .004f ? *load / a : ink;
    bd = wat ? 1 : b->blend * (a + (1 - a) * dil), mixc = (full + (*load - full) * dil) * bd;
  }
  F4 col = ink * (1 - bd) + mixc;
  for (int ty = q.y0 / TS; ty <= (q.y1 - 1) / TS; ty++) for (int tx = q.x0 / TS; tx <= (q.x1 - 1) / TS; tx++) {
    R c = isect(q, (R){tx * TS, ty * TS, tx * TS + TS, ty * TS + TS}); Sk *s=r_touch(tx,ty,c);if(!s)return;
    for (int y = c.y0; y < c.y1; y++) {
      float dy = y + .5f - cy, v[TS], inc[TS], kb = qb * dy, hh = T ? R0 * R0 - dy * dy : kb * kb - qa * (qc * dy * dy - R0 * R0); F4 line[TS], *l = bl ? bl + (size_t)(y - B.y0) * (B.x1 - B.x0) - B.x0 : 0; if (hh <= 0) continue;
      hh = sqrtf(hh); int x0 = MAX(c.x0, (int)floorf(cx + (T ? -hh : (-kb - hh) / qa))), n = MIN(c.x1, (int)ceilf(cx + (T ? hh : (hh - kb) / qa))) - x0, o = y % TS * TS + x0 - tx * TS; if (n <= 0) continue;
      float *m = s->m + o, dx0 = x0 + .5f - cx; F4 *w = sk.buf ? s->c + o : 0; if (l) l += x0;
      if (T) {
        if(!stamp)FR(i,n) {
          float dx=dx0+i,u=tx0+ux*dx+uy*dy,t=ty0+vx*dx+vy*dy;
          v[i]=0;
          if(!(u>=0 && t>=0 && u<tw-1 && t<thh-1))continue;
          int X=(int)u,Y=(int)t;
          const u32 *a=tp+Y*tw+X;
          u-=X,t-=Y;
          float z=((a[0]>>24)*(1-u)+(a[1]>>24)*u)*(1-t)+((a[tw]>>24)*(1-u)+(a[tw+1]>>24)*u)*t;
          v[i]=z/255*cap;
        } else {
          l=line;
          FR(i, n) {
            float dx = dx0 + i, u = tx0 + ux * dx + uy * dy, t = ty0 + vx * dx + vy * dy; v[i] = 0; line[i] = r_all(0);
            if (!(u >= 0 && t >= 0 && u < tw - 1 && t < thh - 1)) continue;
            F4 a = r_texel(tp, tw, u, t); v[i] = a[3] / 255 * cap;
            a = a * (255 / MAX(a[3], 1)), a = jc ? r_hsl(a, hue, MIN(sat, sat / 3), lit) : a, a[3] = 255, line[i] = a * (1 - bd) + mixc;
          }
        }
      } else { float k1 = 2 * kb, k2 = qc * dy * dy; FR(i, n) { float dx = dx0 + i, u = (R0 - sqrtf((qa * dx + k1) * dx + k2)) * iw; u = CL(u, 0.f, 1.f), v[i] = u * u * (3 - 2 * u) * cap; } }
      if (sk.grain) { const float *G = s->g + o; FR(i, n) v[i] *= G[i]; }
      if (b->pixel) FR(i, n) v[i] = v[i] >= .4999f * cap ? cap : 0;
      if(!sk.buf && tool!=T_AIR) {
        FR(i,n)m[i]+=MAX(v[i]-m[i],0)*f;
        continue;
      }
      if (!sk.mix || b->wet || b->mode) {
        if (tool == T_AIR) FR(i, n) inc[i] = (1 - m[i]) * v[i] * f; else FR(i, n) { float d = v[i] - m[i]; inc[i] = MAX(d, 0) * f; }
        FR(i, n) m[i] += inc[i];
      }
      if (sk.mix) FR(i, n) w[i] += ((l ? l[i] : col) - w[i]) * (v[i] * f);
      else if (sk.buf) FR(i, n) w[i] += ((l ? l[i] : col) - w[i]) * MAX(v[i] * f, inc[i] / (m[i] + 1e-6f));
    }
  }
  }
}
static void r_dab(Pen p, float e) {
  if(sk.failed)return;
  u32 r=sk.rng;sk.n++;
  const Brush *b=sk.b;
  if(b->pixel && sk.tool==T_PENCIL && !sk.out && !sk.buf && !sk.grain && !b->tip && !b->scatter &&
     b->dens==1 && !b->pdens && !b->tdens && !b->jdens && !b->jsize && !b->jangle && !b->jround &&
     !A.wrap && sk.ncopy==1 && !memcmp(sk.copy,&ID,sizeof(M)) && r_rad(p)==.5f && e>0) {
    V c=r_cell((V){p[0],p[1]},.5f);
    int x=(int)floorf(c.x),y=(int)floorf(c.y);
    if((u32)x<(u32)D.w && (u32)y<(u32)D.h) {
      Sk *s=r_touch(x/TS,y/TS,(R){x,y,x+1,y+1});
      if(s)s->m[y%TS*TS+x%TS]=1;
    }
    return;
  }
  for(int i=0;i<sk.ncopy && !sk.failed;i++)sk.rng=r,r_dab1(p,e,i);
}
static void r_place(Pen p, float e) {
  if (!sk.b->pixel || sk.b->scatter > 0) { r_dab(p,e); return; }
  V c = r_cell((V){p[0], p[1]}, r_rad(p)), a = sk.cell, h = sk.held;
  if (sk.out || !A.pixelperfect || r_rad(p) > .5f) {
    if (!sk.n || c.x != h.x || c.y != h.y) r_dab(p,e);
    sk.cell = sk.held = c; return;
  }
  if (!sk.n) { sk.cell = sk.held = c, r_dab(p, e); return; }
  if (c.x == h.x && c.y == h.y) return;
  if ((h.x != a.x || h.y != a.y) && !(fabsf(c.x - a.x) == 1 && fabsf(c.y - a.y) == 1 && (h.x == a.x || h.y == a.y))) r_dab(sk.wait, e), sk.cell = h;
  sk.held = c, sk.wait = p;
}
static void r_settle(void) { if (sk.held.x != sk.cell.x || sk.held.y != sk.cell.y) r_dab(sk.wait, 1), sk.cell = sk.held; }
static void r_walk(Pen p) {
  if(sk.failed)return;
  const Brush *b = sk.b; if (p[PEN_DWELL] > 0) { Pen q = sk.pos; q[PEN_P] = p[PEN_P], r_place(q, p[PEN_DWELL]); return; }
  if (b->pixel && !b->scatter && b->space <= 1 && r_rad(p) <= .5f) {
    Pen a = sk.pos; float x = floorf(a[0]), y = floorf(a[1]), dx = floorf(p[0])-x, dy = floorf(p[1])-y;
    int n = (int)MAX(fabsf(dx),fabsf(dy));
    if (n) {
      sk.ang = atan2f(dy,dx)/6.2831853f;
      float st = hypotf(dx,dy)/n;
      for (int i = 1; i <= n && !sk.failed; i++) {
        float u = i/(float)n; Pen q = a+(p-a)*u;
        q[0] = x+floorf(dx*u+.5f)+.5f, q[1] = y+floorf(dy*u+.5f)+.5f, sk.dist += st, r_place(q,1);
      }
    }
    sk.pos = p; return;
  }
  while(!sk.failed) {
    float r = r_rad(b->pixel?p:sk.pos), st = MAX(b->pixel ? 1 : .5f, 2 * r * MAX(b->space, sk.tool == T_BLUR ? .15f : .02f)), e = MIN(1, st / MAX(1, 2 * r)), x = p[0] - sk.pos[0], y = p[1] - sk.pos[1], d = hypotf(x, y);
    if (d < st) return;
    sk.ang = atan2f(y, x) / 6.2831853f; if (!sk.n && b->taperi <= 0) r_place(sk.pos, e);
    Pen prev = sk.pos; sk.pos += (p - sk.pos) * (st / d), sk.dist += st;
    if (prev[0] == sk.pos[0] && prev[1] == sk.pos[1]) { sk.pos = p; return; }
    FR(i, MAX(1, b->count)) r_place(sk.pos, e);
  }
}
static void r_step(Pen p) {
  if(sk.failed)return;
  if(sk.b->tapero>0 && !R_PUSH(sk.log,sk.nlog,p))sk.failed=1;
  else r_walk(p);
}
static void r_feed(Pen p) {
  Pen a = sk.mid, b = sk.last, c = (b + p) * .5f; int n = 1 + (int)((hypotf(b[0] - a[0], b[1] - a[1]) + hypotf(c[0] - b[0], c[1] - b[1])) / 2);
  FR(i, n) { float t = (i + 1.f) / n, s = 1 - t; r_step(a * (s * s) + b * (2 * s * t) + c * (t * t)); }
  sk.mid = c, sk.last = p;
}
static void r_follow(Pen raw, float n) {
  float k = 1 / (1 + A.stab * A.stab * .25f); Pen o = sk.raw; int c = 1 + (int)n; sk.raw = raw;
  FR(i, c) sk.sm += (o + (raw - o) * ((i + 1.f) / c) - sk.sm) * k, r_feed(sk.sm);
}
static void r_skdrop(Sk **p) {
  Sk *s = *p; if (!s) return;
  int i = s->pool; if (r_nspare[i] < LEN(r_spare[0])) r_spare[i][r_nspare[i]++] = s; else free(s);
  *p = 0;
}
static void r_replay(const Pen *path, int n, float len) {
  if(sk.failed)return;
  sk.pending=0;
  FR(i,sk.gw*sk.gh)if(sk.t[i]) {
    int x=i%sk.gw,y=i/sk.gw;
    r_skdrop(sk.t+i);
    if(!r_touch(x,y,isect(sk.box,(R){x*TS,y*TS,x*TS+TS,y*TS+TS})))return;
  }
  sk.len = len, sk.dist = sk.n = 0, sk.pos = path[0], sk.rng = sk.seed; sk.cell = sk.held = (V){0, 0}; FR(i, n) r_walk(path[i]);
  if (!sk.n) r_place(sk.pos, 1);
  r_settle();
}
static void r_symmetry(void) {
  int n = CL(A.sym_n, 1, SYM_MAX / 2); sk.ncopy = 0; V o = A.sym_c;
  FR(i, n) FR(m, A.mirror ? 2 : 1) {
    float c = cosf(i * 6.2831853f / n), s = sinf(i * 6.2831853f / n), f = m ? -1 : 1;
    sk.copy[sk.ncopy++] = mul(r_op.mi, mul((M){c * f, s * f, -s, c, o.x - (c * f * o.x - s * o.y), o.y - (s * f * o.x + c * o.y)}, r_op.m));
  }
}
static u32 r_seed(float x,float y) {
  return (u32)(int)CL(x*64,-1e9f,1e9f)*2654435761u ^ ((u32)(int)CL(y*64,-1e9f,1e9f)*40503u+1);
}
static void r_skstart(const Brush *b, int tool, Surf *out, Pen s, float k, u32 col, V origin, u32 seed) {
  int sel = tool >= T_SELPEN, er = tool == T_ERASER; u8 *keep = sk.sel;
  sk = (Stroke){.b = b, .tool = tool, .out = out, .box = out ? r_clip(out) : CANVAS, .k = k, .sel = keep, .ncopy = 1, .copy[0] = ID, .still = {s[0], s[1]}, .seed=seed,.origin=origin};
  sk.gw = out ? (out->w + TS - 1) / TS : TW, sk.gh = out ? (out->h + TS - 1) / TS : TH, sk.t = calloc(sk.gw * sk.gh, sizeof *sk.t), sk.rng = sk.seed |= 1, sk.lock = !out && !sel && LY.alock, sk.grain = b->grain && b->tex > 0 ? grain_get(b->grain) : 0;
  sk.mix = tool == T_BRUSH || tool == T_WATER || tool == T_BLUR, sk.buf = sk.mix || (!sel && !er && (b->jhue > 0 || b->jsat > 0 || b->jval > 0 || (b->tip && tip_get(b->tip) && tip_get(b->tip)->c)));
  sk.ink = er ? r_all(0) : r_in(col | 0xff000000), sk.ia = er || tool == T_WATER || tool == T_BLUR ? 1 : (col >> 24) / 255.f, sk.raw = sk.sm = sk.last = sk.mid = sk.pos = sk.start = s;
  if(!sk.t || !io_ok() || (b->tapero>0 && !R_PUSH(sk.log,sk.nlog,s))) { sk.failed=1;return; }
  if (!out) r_symmetry();
  if (!b->follow && b->taperi <= 0) r_place(s, CL(b->space, .1f, 1.f));
}
static void r_skinit(const Brush *b, int tool, Surf *out, Pen s, float k, u32 col) { r_skstart(b,tool,out,s,k,col,(V){0},r_seed(s[0],s[1])); }
static void r_skdone(void) {
  if (sk.nsnap || sk.failed) return;
  if (sk.out || (A.stab && !sk.b->pixel)) r_feed(sk.raw), r_feed(sk.raw);
  if (sk.b->tapero > 0 && sk.dist > 0) {
    if (sk.n < 2 || sk.dist<=1) r_replay(&sk.start,1,0); else r_replay(sk.log,sk.nlog,sk.dist);
  }
  if (sk.n == 1 && !sk.dist && (sk.tool==T_PENCIL || (sk.tool==T_BRUSH && !sk.b->tip)) && !sk.b->scatter && !sk.b->pixel) r_replay(&sk.start,1,0);
  if (!sk.n) r_place(!sk.dist && sk.start[PEN_P]>sk.raw[PEN_P] ? sk.start:sk.raw,1);
  else if (!sk.out && sk.b->tapero <= 0 && sk.b->space <= .4f && !sk.b->scatter) {
    float d = hypotf(sk.pos[0]-sk.raw[0],sk.pos[1]-sk.raw[1]);
    float dia=MAX(1,2*r_rad(sk.raw)), e=MIN(1,d/dia);
    if (sk.dist>0 && (sk.tool==T_PENCIL || sk.tool==T_BRUSH) && !sk.b->pixel && !sk.b->follow && !sk.b->taperi && !sk.b->tip) e=MAX(e,1-MAX(sk.b->space,.1f)-sk.dist/dia);
    if(e>0) r_place(sk.raw,e);
  }
  r_settle();
}
static void r_skfree(void) { if(sk.t)FR(i, sk.gw * sk.gh) r_skdrop(sk.t + i); free(sk.t), free(sk.log), free(sk.hand), free(sk.snap), r_unmask(sk.sel), sk = (Stroke){0}; }
static F4 r_source(int x,int y) {
  if ((unsigned)x >= (u32)D.w || (unsigned)y >= (u32)D.h) return r_all(0);
  Tile *t = r_op.src->t[y/TS*TW+x/TS];
  return t ? r_in(t->px[y%TS*TS+x%TS]) : r_all(0);
}
static F4 r_retouch(int op,int x,int y,F4 a) {
  if (op >= T_DODGE) {
    float al = a[3]; F4 w = a*(1-a/MAX(1,al));
    return op == T_DODGE ? a+w : a-w;
  }
  int u = x+sk.dx, v = y+sk.dy;
  F4 b = r_source(u,v); if (b[3] == 0) return a;
  if (op == T_HEAL && a[3]) {
    F4 t = r_all(0), s = t;
    static const int8_t ring[][2] = {{9,0},{-9,0},{0,9},{0,-9},{6,6},{-6,-6},{-6,6},{6,-6},{3,1},{-3,-1},{1,-3},{-1,3}};
    float k = MAX(.25f,sk.b->size*.034f);
    FR(i,LEN(ring)) {
      int j = roundf(ring[i][0]*k), l = roundf(ring[i][1]*k);
      t += r_source(x+j,y+l), s += r_source(u+j,v+l);
    }
    if (s[3] && t[3]) {
      F4 c = (b/b[3]+t/t[3]-s/s[3])*a[3];
      return r_max(r_all(0),r_min(c,r_all(a[3])));
    }
  }
  return b+a*(1-b[3]/255.f);
}
static void r_skflush(void) {
  if(sk.failed)goto fail;
  if (sk.redo) {
    V a = sk.anchor, g = {sk.grab.x - a.x, sk.grab.y - a.y}, h = {sk.raw[0] - a.x, sk.raw[1] - a.y}; float q = MAX(g.x * g.x + g.y * g.y, 1e-3f), c = (g.x * h.x + g.y * h.y) / q, s = (g.x * h.y - g.y * h.x) / q, len = 0;
    Pen *path = malloc(sizeof(Pen) * sk.nsnap);if(!path)goto fail;
    FR(i, sk.nsnap) { Pen v = sk.snap[i]; float x = v[0] - a.x, y = v[1] - a.y; v[0] = a.x + c * x - s * y, v[1] = a.y + s * x + c * y, path[i] = v; if (i) len += hypotf(v[0] - path[i - 1][0], v[1] - path[i - 1][1]); }
    r_replay(path, sk.nsnap, len), free(path), sk.redo = 0;
  }
  if(sk.failed)goto fail;
  while(sk.pending) {
    int i=sk.pending-1;
    Sk *s=sk.t[i];sk.pending=s->next;
    R d = s->d; int tx = i % sk.gw, ty = i / sk.gw, er = sk.tool == T_ERASER, mode = er ? 0 : sk.b->mode, pitch = sk.out ? sk.out->w : TS; s->d = (R){0}; float W = sk.b->wet / 255.f; u8 buf[TS]; u32 row[TS];
    if (!sk.out) dirty(r_bbox(r_op.m, d));
    if (sk.sel) {
      u8 *dst = sk.mask ? sk.mask : D.sel;
      for (int y = d.y0; y < d.y1; y++) for (int x = d.x0; x < d.x1; x++) {
        size_t j = (size_t)y * D.w + x; float o = sk.sel[j], k = s->m[y % TS * TS + x % TS];
        if (sk.mask && D.sel) k *= D.sel[j] / 255.f;
        dst[j] = (u8)(o + ((sk.tool == T_SELPEN ? 255 : 0) - o) * k + .5f);
      }
      continue;
    }
    u32 *out = sk.out ? sk.out->p + (size_t)ty * TS * pitch + tx * TS : tile_own(r_op.c, tx, ty); const u32 *in = sk.out ? out : r_op.src->t[i] ? r_op.src->t[i]->px : r_none;
    if(!out)goto fail;
    int opaque=sk.out || (!D.sel && r_int(r_op.m) && !r_op.m.e && !r_op.m.f);
    if(opaque)memset(buf,255,TS);
    for (int y = d.y0; y < d.y1; y++) {
      const u8 *cv = opaque ? buf : r_cov(D.sel, d.x0, y, d.x1 - d.x0, buf); int a0 = d.x0 - tx * TS, n = d.x1 - d.x0; const float *m = s->m + y % TS * TS + a0; const F4 *w = sk.buf ? s->c + y % TS * TS + a0 : 0;
      const u32 *src = in + y % TS * pitch + a0; u32 *dst = out + y % TS * pitch + a0;
      if(opaque && sk.mix && !mode && !sk.lock && !W) {
        FR(x,n){ F4 a=r_in(src[x]);dst[x]=r_out(a+(w[x]-a)); }
        continue;
      }
      FR(x, n) {
        float k = cv[x] / 255.f, q = m[x]; F4 a = r_in(src[x]), t = sk.buf ? w[x] : sk.ink;
        if (!sk.out && r_op.tool >= T_CLONE && q > 0) t = r_retouch(r_op.tool,d.x0+x,y,a);
        else if (!sk.out && A.shade && sk.tool == T_PENCIL && sk.b->pixel) {
          u32 v = lib_shade(unpremul(src[x]),A.shade); t = r_in(premul((v&0xffffff)|(src[x]&0xff000000)));
        }
        if (!sk.mix) k *= sk.ia * (q + W * q * (1 - 1.6f * q));
        else if (W > 0) { float z = t[3]; t = t * (1 - 1.8f * W * q * (1 - q)), t[3] = z; }
        if (mode) { row[x] = r_out(t * (sk.mix ? q * k : k)); continue; }
        if (sk.lock) t = er ? a : t * (a[3] / MAX(t[3], .01f));
        dst[x] = r_out(a + (t - a) * k);
      }
      if (mode) { if (dst != src) memcpy(dst, src, 4 * n); r_blend(dst, row, n, 255, mode, sk.lock); }
    }
  }
  return;
fail:
  if(!sk.out)ras_cancel(),toast("Not enough memory. Stroke cancelled");
}
static float pen_knot(Response r,int j) { return j==0?0:j==4?1:j*.25f+r.y[j-1]; }
static float pen_curve(Pressure q,float p,int force) {
  float k=q.phi>q.plo?(p-q.plo)/(q.phi-q.plo):p;
  if(k<=0 || k>=1)return k>=1;
  Response r=A.curve[force];
  if(r.y[0] || r.y[1] || r.y[2]) {
    int j=MIN(3,(int)(k*4));
    float x=k*4-j,a=pen_knot(r,j),b=pen_knot(r,j+1),d=b-a;
    float l=j?a-pen_knot(r,j-1):d,h=j<3?pen_knot(r,j+2)-b:d;
    l=l>0?2*d*l/(d+l):0,h=h>0?2*d*h/(d+h):0;
    k=CL(a+x*(l+x*(3*d-2*l-h+x*(l+h-2*d))),a,b);
  }
  return q.press==1||q.press<=0?k:powf(k,q.press);
}
static float pen_press(float p) {
  if (A.sensor!=DEV_FORCE && A.sensor!=DEV_PEN) return p;
  int force=A.sensor==DEV_FORCE;
  return pen_curve(force?A.force:(Pressure){A.press,A.plo,A.phi},p,force);
}
static float pen_axis(float a,M i) {
  a=pen_angle(a);
  if (A.sensor!=DEV_PEN || (i.b==0&&i.c==0&&i.a==i.d&&i.a>0)) return a;
  float x=cosf(a*6.2831853f),y=sinf(a*6.2831853f);
  return atan2f(i.b*x+i.d*y,i.a*x+i.c*y)*.15915494f;
}
static Pen r_pen(float x, float y, float p) {
  V v = app(r_op.mi, (V){x, y}); v.x = CL(v.x,-1e6f,1e6f), v.y = CL(v.y,-1e6f,1e6f); float l = pen_axis(A.lean,r_op.mi), w = pen_axis(A.twist,r_op.mi); if (sk.t) l += roundf(sk.raw[PEN_LEAN] - l), w += roundf(sk.raw[PEN_TWIST] - w);
  return (Pen){v.x, v.y, pen_press(p), 0, A.tilt, l, w};
}
static V r_sub(V a, V b) { return (V){a.x - b.x, a.y - b.y}; }
static float r_dist(V a, V b) { return hypotf(a.x - b.x, a.y - b.y); }
static float r_turn(V a, V b) { return atan2f(a.x * b.y - a.y * b.x, a.x * b.x + a.y * b.y); }
static float r_off(V p, V a, V b) { V d = r_sub(b, a), q = r_sub(p, a); float l = d.x * d.x + d.y * d.y, t = l > 0 ? CL((q.x * d.x + q.y * d.y) / l, 0.f, 1.f) : 0; return hypotf(q.x - d.x * t, q.y - d.y * t); }
static float r_square(float a) { float q = roundf(a / 1.5707963f) * 1.5707963f; return fabsf(a - q) < .14f ? q : a; }
static int snap_fit(const V *in, int n, V **out, int *closed) {
  enum { N = 64 }; V p[N], *o, c = {0, 0}; float len = 0, at = 0, size = 0, sharp = 0, I[3] = {0}, area = 0, err = 0; int v[N], m = 0; u8 corner[N] = {0};
  for (int i = 1; i < n; i++) len += r_dist(in[i], in[i - 1]);
  if (len < 1e-3f) return 0;
  for (int i = 0, j = 1; i < N; i++) {
    float want = len * i / (N - 1), d; while (j < n - 1 && at + r_dist(in[j], in[j - 1]) < want) at += r_dist(in[j], in[j - 1]), j++;
    d = r_dist(in[j], in[j - 1]), d = d > 0 ? CL((want - at) / d, 0.f, 1.f) : 0, p[i] = (V){in[j - 1].x + (in[j].x - in[j - 1].x) * d, in[j - 1].y + (in[j].y - in[j - 1].y) * d};
  }
  int far = 0; FR(i, N) if (r_dist(p[i], p[0]) > size) size = r_dist(p[far = i], p[0]);
  *closed = r_dist(p[0], p[N - 1]) < .12f * len, *out = o = malloc(sizeof(V) * N);
  if(!o)return *closed=-1,0;
  if (!*closed) {
    FR(i, N) err = MAX(err, r_off(p[i], p[0], p[N - 1]));
    if (err < .06f * size && r_dist(p[0], p[N - 1]) > .85f * len) return o[0] = p[0], o[1] = p[N - 1], 2;
  }
  corner[0] = corner[N - 1] = corner[far] = 1;
  for (int more = 1; more;) {
    more = 0; for (int a = 0, b = 1; b < N; b++) if (corner[b]) {
      int k = 0; float d = .07f * size; for (int i = a + 1; i < b; i++) if (r_off(p[i], p[a], p[b]) > d) d = r_off(p[k = i], p[a], p[b]);
      if (k) corner[k] = more = 1;
      a = b;
    }
  }
  FR(i, N - *closed) if (corner[i]) v[m++] = i;
  for (int i = !*closed; m > 2 && i < m - !*closed;) if (r_off(p[v[i]], p[v[(i + m - 1) % m]], p[v[(i + 1) % m]]) < .07f * size) memmove(v + i, v + i + 1, sizeof *v * (--m - i)), i = !*closed; else i++;
  int inner = *closed ? m : m - 2, wrap = N - 1; for (int i = !*closed; i < m - !*closed; i++) {
    V a = p[v[(i + m - 1) % m]], b = p[v[i]], d = p[v[(i + 1) % m]], l = p[*closed ? (v[i] + wrap - 4) % wrap : MAX(v[i] - 4, 0)], r = p[*closed ? (v[i] + 4) % wrap : MIN(v[i] + 4, N - 1)];
    sharp += r_turn(r_sub(b, l), r_sub(r, b)) / r_turn(r_sub(b, a), r_sub(d, b)) / inner;
  }
  int poly = m > 2 && m < 9 && sharp > .8f;
  if (poly && *closed && m == 4) {
    float th = r_square(atan2f(p[v[1]].y - p[v[0]].y, p[v[1]].x - p[v[0]].x)), co = cosf(th), si = sinf(th), w = 0, h = 0, skew = 0;
    FR(i, 4) c.x += p[v[i]].x / 4, c.y += p[v[i]].y / 4, skew = MAX(skew, fabsf(fabsf(r_turn(r_sub(p[v[(i + 1) % 4]], p[v[i]]), r_sub(p[v[(i + 2) % 4]], p[v[(i + 1) % 4]]))) - 1.5707963f));
    FR(i, 4) { V d = r_sub(p[v[i]], c); w += fabsf(d.x * co + d.y * si) / 4, h += fabsf(d.y * co - d.x * si) / 4; }
    if (fabsf(w - h) < .08f * (w + h)) w = h = (w + h) / 2;
    if (skew < .4f) { FR(i, 4) { V d = r_sub(p[v[i]], c); float x = d.x * co + d.y * si < 0 ? -w : w, y = d.y * co - d.x * si < 0 ? -h : h; o[i] = (V){c.x + x * co - y * si, c.y + x * si + y * co}; } return 4; }
  }
  if (poly) { FR(i, m) o[i] = p[v[i]]; return m; }
  c = (V){0, 0}, err = 0;
  if (*closed) {
    FR(pass, 2) { V k = c; FR(i, N) {
      V a = r_sub(p[i], k), b = r_sub(p[(i + 1) % N], k); float x = a.x * b.y - a.y * b.x;
      if (!pass) area += x / 2, c.x += (a.x + b.x) * x / 6, c.y += (a.y + b.y) * x / 6;
      else I[0] += x * (a.x * a.x + a.x * b.x + b.x * b.x) / 12, I[1] += x * (a.y * a.y + a.y * b.y + b.y * b.y) / 12, I[2] += x * (a.x * b.y + 2 * a.x * a.y + 2 * b.x * b.y + b.x * a.y) / 24;
    } if (!pass) { if (fabsf(area) < 1e-3f) return free(o), 0; c.x /= area, c.y /= area; } }
    float xx = I[0] / area, yy = I[1] / area, xy = I[2] / area, th = .5f * atan2f(2 * xy, xx - yy), s = hypotf((xx - yy) / 2, xy), w = 2 * sqrtf((xx + yy) / 2 + s), h = 2 * sqrtf(MAX((xx + yy) / 2 - s, 1e-3f));
    if (h > .86f * w) w = h = (w + h) / 2; else th = r_square(th);
    float co = cosf(th), si = sinf(th), t0 = 0; FR(i, N) { V d = r_sub(p[i], c); float x = (d.x * co + d.y * si) / w, y = (d.y * co - d.x * si) / h; if (!i) t0 = atan2f(y, x); err += fabsf(hypotf(x, y) - 1) / N; }
    if (err > .13f) return free(o), 0;
    FR(i, N) { float t = t0 + i * (area < 0 ? -6.2831853f : 6.2831853f) / N, x = w * cosf(t), y = h * sinf(t); o[i] = (V){c.x + x * co - y * si, c.y + x * si + y * co}; }
    return N;
  }
  float z[3] = {0}; FR(i, N) c.x += p[i].x / N, c.y += p[i].y / N;
  FR(i, N) { V d = r_sub(p[i], c); float q = d.x * d.x + d.y * d.y; I[0] += d.x * d.x, I[1] += d.y * d.y, I[2] += d.x * d.y, z[0] += q * d.x / 2, z[1] += q * d.y / 2, z[2] += q / N; }
  float det = I[0] * I[1] - I[2] * I[2]; if (fabsf(det) < 1e-6f) return free(o), 0;
  V k = {(z[0] * I[1] - z[1] * I[2]) / det, (z[1] * I[0] - z[0] * I[2]) / det}; float rad = sqrtf(k.x * k.x + k.y * k.y + z[2]), sweep = 0; c.x += k.x, c.y += k.y;
  FR(i, N) { err += fabsf(r_dist(p[i], c) - rad) / N; if (i) sweep += r_turn(r_sub(p[i - 1], c), r_sub(p[i], c)); }
  if (err > .03f * size) return free(o), 0;
  FR(i, N) { V d = r_sub(p[0], c); float t = atan2f(d.y, d.x) + sweep * i / (N - 1); o[i] = (V){c.x + rad * cosf(t), c.y + rad * sinf(t)}; }
  return N;
}
static void r_snap(void) {
  if(sk.failed)return;
  V *in = malloc(sizeof(V) * sk.nhand), *fit = 0, c = {0, 0}; float len = 0, fl = 0, at = 0, done = 0; int closed=0,n;
  if(!in){sk.failed=1;return;}
  FR(i, sk.nhand) in[i] = (V){sk.hand[i][0], sk.hand[i][1]};
  for (int i = 1; i < sk.nhand; i++) len += r_dist(in[i], in[i - 1]);
  if (len > 30 * ov_px().x * sk.k && (n = snap_fit(in, sk.nhand, &fit, &closed))) {
    FR(i, n - !closed) fl += r_dist(fit[(i + 1) % n], fit[i]);
    for (int i = 0, j = 1; i < n - !closed; i++) {
      V a = fit[i], b = fit[(i + 1) % n]; float d = r_dist(a, b); int steps = 1 + (int)(d / 2); c.x += a.x / n, c.y += a.y / n;
      FR(s, steps + 1) {
        float t = (float)s / steps, want = (done + d * t) / fl * len; while (j < sk.nhand - 1 && at + r_dist(in[j], in[j - 1]) < want) at += r_dist(in[j], in[j - 1]), j++;
        float u = r_dist(in[j], in[j - 1]); u = u > 0 ? CL((want - at) / u, 0.f, 1.f) : 0; Pen q = sk.hand[j - 1] * (1 - u) + sk.hand[j] * u; q[0] = a.x + (b.x - a.x) * t, q[1] = a.y + (b.y - a.y) * t; if(!R_PUSH(sk.snap,sk.nsnap,q)){sk.failed=1;free(in);free(fit);return;}
      }
      done += d;
    }
    sk.anchor = closed ? c : fit[0], sk.grab = (V){sk.raw[0], sk.raw[1]}, sk.redo = 1;
  }
  if(closed<0)sk.failed=1;
  free(in), free(fit);
}
static void r_skmove(Pen q) {
  if(sk.failed)return;
  float px = ov_px().x * sk.k, d = hypotf(q[0] - sk.raw[0], q[1] - sk.raw[1]); V v = {q[0], q[1]};
  if (r_dist(v, sk.still) > 3 * px) sk.still = v, sk.rest = 0;
  if (!sk.dist && q[PEN_P]>=sk.start[PEN_P] && hypotf(q[0]-sk.start[0],q[1]-sk.start[1]) < .5f) {
    Pen tap=q; tap[0]=sk.start[0],tap[1]=sk.start[1];
    if(memcmp(&tap,&sk.start,sizeof tap)) {
      sk.start=tap;
      if(sk.nlog) sk.log[0]=tap;
      if(sk.n==1 && sk.tool!=T_AIR && sk.tool!=T_WATER && sk.tool!=T_BLUR && !sk.b->pixel && !sk.b->scatter) r_replay(&sk.start,1,0);
    }
  }
  if (d < .001f) {
    for(int i=PEN_P;i<=PEN_TWIST;i++)sk.raw[i]=sk.sm[i]=sk.pos[i]=q[i];
    return;
  }
  if (sk.nsnap) { sk.raw = q, sk.redo = 1; return; }
  if (A.snap && !R_PUSH(sk.hand, sk.nhand, q))sk.failed=1;
  if (A.stab && !sk.b->pixel) r_follow(q,d/(2*px)); else sk.raw = sk.sm = q, r_step(q);
}
static void r_skdown(float x, float y, float p) {
  int t = A.tool, mask = t <= T_ERASER && LY.medit && LY.mask;
  if (mask && !r_canedit(1)) return toast("This layer is locked or hidden");
  if ((t == T_CLONE || t == T_HEAL) && (!A.source_set || (A.mods&MOD_ALT))) {
    if (x>=0 && x<D.w && y>=0 && y<D.h) A.source = (V){x,y},A.source_set = 1,ui_dirty();
    return;
  }
  if (!mask && (t < T_SELPEN || t >= T_CLONE)) { if (!r_begin(O_STROKE, 0)) return; } else {
    r_op.back=r_snapshot();
    if(!r_op.back.s)return toast("Not enough memory to edit");
    if (mask) sk.sel = LY.mask, LY.mask = r_mask(sk.sel), LY.mhide = 0;
    else sk.sel = D.sel ? D.sel : r_mask(0), D.sel = sk.sel?r_mask(sk.sel):0;
    r_op.k = O_STROKE, r_op.m = r_op.mi = ID, r_op.ctx[0] = D.cur, r_op.ctx[1] = D.lay, r_op.ctx[2] = D.f;
    if(!(mask?LY.mask:D.sel))return ras_cancel(),toast("Not enough memory to edit");
  }
  Pen q = r_pen(x, y, p), s = A.mods & MOD_SHIFT && r_has ? r_end0 : q; s[PEN_P] = q[PEN_P];
  r_skinit(tool_brush(t), t >= T_CLONE ? T_PENCIL : mask ? t == T_ERASER ? T_SELERASE : T_SELPEN : t, 0, s, sqrtf(fabsf(r_op.mi.a * r_op.mi.d - r_op.mi.b * r_op.mi.c)), t >= T_CLONE ? ~0u : A.col[0]);
  if (t == T_CLONE || t == T_HEAL) {
    V u = app(r_op.mi,A.source);
    sk.dx = floorf(u.x)-floorf(q[0]), sk.dy = floorf(u.y)-floorf(q[1]);
  }
  if (mask) sk.mask = LY.mask;
  if (s[0] != q[0] || s[1] != q[1]) sk.mid = sk.last = sk.raw = sk.sm = q, r_step(q); else if (A.snap && !R_PUSH(sk.hand, sk.nhand, q))sk.failed=1;
}
static void brush_stroke(Surf *o, const Brush *b, const V *pts, const float *pressure, int n, u32 col) {
  Stroke keep = sk; Brush t = *b; t.size = MIN(t.size, o->h * .4f); if (n < 1) return;
  sk.sel = 0, r_skinit(&t, MIN(b->tool, T_ERASER), o, (Pen){pts[0].x, pts[0].y, pressure[0]}, 1, col);
  for (int i = 1; i < n; i++) sk.raw = (Pen){pts[i].x, pts[i].y, pressure[i]}, r_feed(sk.raw);
  r_skdone(), r_skflush(), r_skfree(), sk = keep;
}

static V r_mid(V a, V b) { return (V){(a.x + b.x) / 2, (a.y + b.y) / 2}; }
static V r_handle(const V *q, int i) { return i < 4 ? q[i] : r_mid(q[i - 4], q[(i - 3) % 4]); }
static void r_quad(const u32 *img, const V *p, Surf *o, V at) {
  int w = r_op.box.x1 - r_op.box.x0, h = r_op.box.y1 - r_op.box.y0; V q[4]; FR(i, 4) q[i] = (V){p[i].x - at.x, p[i].y - at.y};
  float ax = q[1].x - q[2].x, ay = q[1].y - q[2].y, bx = q[3].x - q[2].x, by = q[3].y - q[2].y, sx = q[0].x - q[3].x - ax, sy = q[0].y - q[3].y - ay, dn = ax * by - bx * ay, n[9];
  if (fabsf(dn) < 1e-3f) return;
  float g = (sx * by - bx * sy) / dn, k = (ax * sy - sx * ay) / dn;
  float c[3][3] = {{q[1].x - q[0].x + g * q[1].x, q[1].y - q[0].y + g * q[1].y, g}, {q[3].x - q[0].x + k * q[3].x, q[3].y - q[0].y + k * q[3].y, k}, {q[0].x, q[0].y, 1}};
  FR(i, 9) { const float *u = c[(i / 3 + 1) % 3], *v = c[(i / 3 + 2) % 3]; n[i] = u[(i + 1) % 3] * v[(i + 2) % 3] - u[(i + 2) % 3] * v[(i + 1) % 3]; }
  V m = r_mid(q[0], q[2]); float z = n[6] * m.x + n[7] * m.y + n[8] < 0 ? -1 : 1; FR(i, 9) n[i] *= z;
  FR(i, 3) n[i] = n[i] * w + n[6 + i], n[3 + i] = n[3 + i] * h + n[6 + i];
  r_warp(img, w + 2, h + 2, n, 2 * w / (hypotf(q[1].x - q[0].x, q[1].y - q[0].y) + hypotf(bx, by) + .01f), 2 * h / (hypotf(q[3].x - q[0].x, q[3].y - q[0].y) + hypotf(ax, ay) + .01f), 1, o, RR(r_vbox(q, 4), 1));
}
static int r_float(void) {
  if (!r_begin(O_XF, 1)) return 0;
  R *b = &r_op.box;
  if (LY.kind == L_VECTOR) *b = r_bounds(r_op.src);
  else {
    Cel *f=r_lift(r_op.src,r_op.c);
    if(!f)return ras_cancel(),toast("Not enough memory to transform"),0;
    *b=r_bounds(f);
    if(empty(*b))return cel_free(f),ras_cancel(),toast("Nothing to transform here"),0;
    int w = b->x1 - b->x0 + 2, h = b->y1 - b->y0 + 2; Key *k = key_cur(); u8 t[TS];
    r_op.img = r_flat(f, RR(*b, 1)), cel_free(f), cel_free(r_op.src), r_op.src = cel_ref(k->c), r_op.c = cel_own(k);
    if(!r_op.img || !r_op.src || !r_op.c || (D.sel && !(r_op.sim=calloc((size_t)w*h,4))))return ras_cancel(),toast("Not enough memory to transform"),0;
    if (D.sel) { FR(y, h - 2) for (int x = 0, n; x < w - 2; x += n) { n = MIN(TS, w - 2 - x); const u8 *s = r_cov(D.sel, b->x0 + x, b->y0 + y, n, t); FR(i, n) r_op.sim[(size_t)(y + 1) * w + x + 1 + i] = (u32)s[i] << 24; } }
  }
  if (empty(*b)) return ras_cancel(), toast("Nothing to transform here"), 0;
  return r_corners(r_op.q, *b), r_op.stale = 1;
}
static void r_xfdraw(void) {
  const V *q = r_op.q; R b = r_op.box, n = isect(CANVAS, RR(r_vbox(q, 4), 1));
  if (!r_op.img) {
    float w = b.x1 - b.x0, h = b.y1 - b.y0; M a = mul((M){(q[1].x - q[0].x) / w, (q[1].y - q[0].y) / w, (q[3].x - q[0].x) / h, (q[3].y - q[0].y) / h, q[0].x, q[0].y}, (M){1, 0, 0, 1, -b.x0, -b.y0});
    FR(i, r_op.c->ns) r_op.c->s[i].m = mul(a, r_op.src->s[i].m);
    vec_cache(r_op.c), dirty_all(); return;
  }
  r_restore(r_op.last), dirty(r_bbox(r_op.m, r_op.last)), r_op.last = n; if (empty(n)) return;
  Surf s = r_surf(n.x1 - n.x0, n.y1 - n.y0); r_quad(r_op.img, q, &s, (V){n.x0, n.y0}), r_stamp(r_op.c, &s, n.x0, n.y0, 255, 0, 0), free(s.p), dirty(r_bbox(r_op.m, n));
}
static void r_xfdown(V p) {
  float tol = 9 * ov_px().x * ov_px().y * hypotf(r_op.mi.a, r_op.mi.b), in = 0; r_op.h = -1;
  FR(i, 8) { V h = r_handle(r_op.q, i); if (hypotf(h.x - p.x, h.y - p.y) < tol) { r_op.h = i; break; } }
  FR(i, 4) { V a = r_op.q[i], b = r_op.q[(i + 1) % 4]; if ((a.y > p.y) != (b.y > p.y) && p.x < a.x + (b.x - a.x) * (p.y - a.y) / (b.y - a.y)) in = !in; }
  if (r_op.h < 0) r_op.h = in ? 8 : 9;
  r_op.p0 = p, memcpy(r_op.q0, r_op.q, sizeof r_op.q);
}
static void r_xfdrag(V p) {
  V *q = r_op.q, *o = r_op.q0, a = r_op.p0, d = {p.x - a.x, p.y - a.y}, t = r_handle(o, 4), r = r_handle(o, 5), b = r_handle(o, 6), l = r_handle(o, 7), c = r_mid(t, b); int h = r_op.h; M T = ID;
  if (h == 8) { if (A.mods & MOD_SHIFT) *(fabsf(d.x) > fabsf(d.y) ? &d.y : &d.x) = 0; T.e = roundf(d.x), T.f = roundf(d.y); }
  else if (h == 9) {
    float w = atan2f(p.y - c.y, p.x - c.x) - atan2f(a.y - c.y, a.x - c.x); if (A.mods & MOD_SHIFT) w = roundf(w * 3.8197186f) / 3.8197186f;
    T = mul((M){cosf(w), sinf(w), -sinf(w), cosf(w), c.x, c.y}, (M){1, 0, 0, 1, -c.x, -c.y});
  } else if (A.mods & MOD_CTRL) {
    memcpy(q, o, sizeof r_op.q); FR(i, 1 + (h > 3)) q[(h + i) % 4].x += d.x, q[(h + i) % 4].y += d.y;
    r_op.stale = 1; return;
  } else {
    static const signed char H[8][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}, {0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    M B = {(r.x - l.x) / 2, (r.y - l.y) / 2, (b.x - t.x) / 2, (b.y - t.y) / 2, c.x, c.y}, I = inv(B); V u = app(I, p), v = app(I, a), z = {A.mods & MOD_ALT ? 0 : -H[h][0], A.mods & MOD_ALT ? 0 : -H[h][1]};
    float sx = H[h][0] ? (u.x - z.x) / (v.x - z.x) : 1, sy = H[h][1] ? (u.y - z.y) / (v.y - z.y) : 1;
    if (A.mods & MOD_SHIFT) sx = sy = fabsf(sx - 1) > fabsf(sy - 1) ? sx : sy;
    if (fabsf(sx) < .002f) sx = .002f;
    if (fabsf(sy) < .002f) sy = .002f;
    T = mul(mul(B, (M){sx, 0, 0, sy, z.x * (1 - sx), z.y * (1 - sy)}), I);
  }
  FR(i, 4) q[i] = app(T, o[i]);
  r_op.stale = 1;
}

static struct { Cel *c,*source; M m; int n; Adjust fx[FX_LIMIT]; } r_cb;
#include "effects.h"
#include "fxstack.h"
static V *r_pts; static int r_npt;
static void r_addpoint(V p) {
  if(!(r_npt&(r_npt-1)) && !GROW(r_pts,2*r_npt+1))return;
  r_pts[r_npt++]=p;
}
static void r_flush(void) {
  if (r_op.k == O_STROKE) r_skflush();
  if (!r_op.stale) return;
  r_op.stale = 0;
  if (r_op.k == O_XF) r_xfdraw();
  if (r_op.k == O_GRAD) {
    V a = r_op.p0, b = r_op.p1; float x = b.x - a.x, y = b.y - a.y; if (x * x + y * y < 1) return;
    Paint p=r_gradient(!!r_op.under); p.g = (M){x, y, -y, x, a.x, a.y}, r_fill(0,&p,0,CANVAS);
  }
}
static void r_end(void) {
  int tiles = TW * TH;
  if(r_op.back.s) {
    if(hist_cmd && (r_op.k==O_FILT || r_op.k==O_FILL))hist_capture();
    r_record(r_op.back);
  }
  r_skfree();
  if (r_op.c) FR(i, tiles) { Tile *t = r_op.c->t[i]; if (t && t->rc == 1 && !r_any(t->px, sizeof t->px)) r_drop(t), r_op.c->t[i] = 0; }
  cel_free(r_op.src), free(r_op.img), free(r_op.sim), free(r_op.draft), memset(&r_op, 0, sizeof r_op), r_npt = 0, ui_dirty();
}
static void r_solid(int bg) {
  Fill f=r_plain;
  f.kind=bg?INK_BG:INK_FG;
  if(r_begin(O_FILL,0))r_pour(f,0,0,CANVAS),r_end();
}
static int r_polygon(void) { return r_op.k==O_SEL && r_op.h; }
static void r_polyback(void) {
  if(r_npt<=1)return ras_cancel();
  r_op.p1=r_pts[--r_npt-1],ui_dirty();
}
static R r_contour(const V **v,int *n,int hover) {
  if(r_op.tool==T_LASSO) {
    *n=r_npt;
    if(hover && r_polygon() && memcmp(r_pts+r_npt-1,&r_op.p1,sizeof(V)))r_pts[(*n)++]=r_op.p1;
    *v=r_pts;
    return r_vbox(r_pts,*n);
  }
  R b=r_marquee(r_op.p0,r_op.p1);
  *n=r_boundary(b),*v=r_ring;
  return b;
}
static int r_patch(u8 *m,int stride,R b,R shape,const V *v,int n,int step,float f) {
  R r=step==1?isect(shape,b):b;
  if(empty(r))return 1;
  u8 *p=m+(r.y0-b.y0)*stride+r.x0-b.x0;
  if(step==1 && v==r_ring && n==4)FR(y,r.y1-r.y0)memset(p+y*stride,255,r.x1-r.x0);
  else r_polyfill(p,stride,r,v,n,step);
  return !f || r_soft(m,stride,b.x1-b.x0,b.y1-b.y0,f/step);
}
static void r_seldone(void) {
  if(r_polygon() && r_npt<3)return r_end();
  int mods=r_op.mods,n;
  const V *v;
  R shape=isect(r_contour(&v,&n,0),CANVAS);
  u8 *m=r_mask(0);
  if(!m)return r_end(),toast("Not enough memory to select this area");
  if(!empty(shape) && n>=3) {
    float f=A.feather*.6f;
    R b=isect(RR(shape,r_pad(f)),CANVAS);
    if(!r_patch(m+b.y0*D.w+b.x0,D.w,b,shape,v,n,1,f))return r_end(),r_unmask(m),toast("Not enough memory to feather this selection");
  }
  r_end();
  if(r_any(m,D.w*D.h))r_select(m,mods);
  else { r_unmask(m);if(!(mods&(MOD_SHIFT|MOD_ALT)))sel_none(); }
}
static void ras_commit(void) {
  if (!r_op.k) return;
  if(r_op.k==O_SEL)return r_seldone();
  if(r_op.k==O_STROKE) {
    r_skdone(),r_skflush();
    if(!r_op.k)return;
    r_end0=sk.raw,r_has=1;
  } else r_flush();
  if (sk.sel && !sk.mask) {
    if(!r_any(D.sel,D.w*D.h))r_unmask(D.sel),D.sel=0;
    else SELH(D.sel)[1]=++r_serial;
  }
  if (r_op.sim) {
    V q[4]; FR(i, 4) q[i] = app(r_op.m, r_op.q[i]);
    Surf s=r_surf(D.w,D.h);u8 *m=r_mask(0);
    if(!m || !s.p)return r_unmask(m),free(s.p),ras_cancel(),toast("Not enough memory to transform the selection");
    r_quad(r_op.sim, q, &s, (V){0}); FR(i, D.w * D.h) m[i] = s.p[i] >> 24;
    free(s.p), r_seltake(m);
  }
  r_end();
}
static void ras_cancel(void) {
  Doc d=r_op.back;
  if(r_op.k)r_op.back.s=0,r_end();
  if(d.s)doc_free(&D),D=d,f_gen++,dirty_all();
}
static void r_pickup(float x,float y) { if(x>=0 && y>=0 && x<D.w && y<D.h) { const u32 *p=composite();if(!p)return;u32 c=p[(size_t)y * D.w + (int)x]; if (c >> 24) A.col[0] = unpremul(c) | 0xff000000; ui_dirty(); } }
static void ras_down(float x, float y, float p) {
  int t=A.tool; V v={x,y};
  if(r_polygon() && t==T_LASSO && A.polygon) {
    V unit=ov_px();
    if(r_npt>=3 && hypotf(x-r_pts->x,y-r_pts->y)<unit.x*unit.y*6)return r_seldone();
    r_addpoint(v),r_op.p1=v,ui_dirty();
    return;
  }
  if (r_op.k != O_XF || t != T_MOVE) ras_commit();
  if (t == T_PICK || (A.mods & MOD_ALT && t <= T_GRAD && t != T_SELPEN && t != T_SELERASE)) { r_op.k = O_PICK, r_op.ctx[0] = D.cur, r_op.ctx[1] = D.lay, r_op.ctx[2] = D.f, r_pickup(x, y); return; }
  if (t <= T_SELERASE || t >= T_CLONE) r_skdown(x, y, p);
  else if (t == T_BUCKET || t == T_WAND) {
    R box={0};u32 key=0;if(t==T_BUCKET && !r_canedit(LY.medit && LY.mask))return toast("This layer is locked, hidden or a folder");
    u8 *m=r_flood(x,y,&key,&box);
    if(m && A.feather>0) {
      float f=A.feather*.6f;
      if(!r_feather(m,f))return r_unmask(m),toast("Not enough memory to feather this area");
      box=isect(RR(box,r_pad(f)),CANVAS);
    }
    if(t==T_WAND)r_select(m,A.mods);
    else {
      if(m && r_begin(O_FILL,0))r_pour(A.bucket,m,key,box),r_end();
      r_unmask(m);
    }
  } else if (t == T_GRAD) { if (r_begin(O_GRAD, 0)) r_op.p0 = r_op.p1 = v; }
  else if (t == T_LASSO || t == T_RECTSEL) {
    r_op.k=O_SEL,r_op.tool=t,r_op.mods=A.mods,r_op.h=t==T_LASSO && A.polygon;
    r_op.ctx[0]=D.cur,r_op.ctx[1]=D.lay,r_op.ctx[2]=D.f;
    r_op.p0=r_op.p1=v,r_npt=0;
    r_addpoint(v);
  }
  else if (t == T_MOVE && (r_op.k || r_float())) r_xfdown(app(r_op.mi, v));
}
static void ras_move(float x, float y, float p) {
  V v = {x, y}; ui_dirty();
  switch (r_op.k) {
  case O_STROKE: r_skmove(r_pen(x, y, p)); break;
  case O_PICK: r_pickup(x, y); break;
  case O_GRAD: if (A.mods & MOD_SHIFT) { float dx = x - r_op.p0.x, dy = y - r_op.p0.y, a = roundf(atan2f(dy, dx) * 1.2732395f) / 1.2732395f, d = hypotf(dx, dy); v = (V){r_op.p0.x + cosf(a) * d, r_op.p0.y + sinf(a) * d}; } r_op.p1 = v, r_op.stale = 1; break;
  case O_SEL:
    r_op.p1=v;
    if(r_polygon())r_pts[r_npt-1]=v;
    else if(r_op.tool==T_LASSO && hypotf(v.x-r_pts[r_npt-1].x,v.y-r_pts[r_npt-1].y)>.7f*ov_px().x)r_addpoint(v);
    break;
  case O_XF: if (r_op.h >= 0) r_xfdrag(app(r_op.mi, v));
  }
}
static void ras_up(void) {
  if (r_op.k == O_XF) { r_op.h = -1; return; }
  if (r_op.k == O_SEL) {
    if(!r_polygon())r_seldone();
    return;
  }
  ras_commit();
}
static void ras_tick(double dt) {
  if (r_op.k != O_STROKE) return;
  if (A.snap && !sk.nsnap && sk.nhand > 3 && (sk.rest += (float)dt) > .5f) r_snap(), sk.rest = -1e9f;
  if (sk.nsnap) { if (sk.redo) ui_dirty(); return; }
  int before=sk.n;
  if (A.stab && !sk.b->pixel && hypotf(sk.sm[0] - sk.raw[0], sk.sm[1] - sk.raw[1]) > .3f * ov_px().x * sk.k) { sk.sm += (sk.raw-sk.sm)*(1-expf(-(float)dt*150/(1+.5f*A.stab))); r_feed(sk.sm); }
  if (sk.tool == T_AIR) { Pen p = sk.sm; p[PEN_DWELL] = (float)dt * 2, r_step(p); }
  if (before!=sk.n) ui_dirty();
}

static V *r_ol; static int r_nol; static R r_olb;
static int r_order(const void *a,const void *b) {
  V p=r_ol[*(const int *)a],q=r_ol[*(const int *)b];
  return (int)(p.y==q.y?p.x-q.x:p.y-q.y);
}
static void r_sequence(void) {
  int n=r_nol,*idx=malloc(sizeof(int)*2*n),*link=idx+n;
  V *v=malloc(sizeof(V)*n);
  FR(i,n)idx[i]=i;
  qsort(idx,n,sizeof *idx,r_order);
  FR(i,n)link[idx[i]]=idx[i^1];
  int k=0;
  FR(i,n)for(int j=i;link[j]>=0;) {
    v[k++]=r_ol[j],v[k++]=r_ol[j^1];
    int next=link[j^1];
    link[j]=link[j^1]=-1,j=next;
  }
  free(idx),free(r_ol),r_ol=v;
}
static void r_outline(void) {
  static int ser; if (ser == SELH(D.sel)[1]) return;
  ser=SELH(D.sel)[1],r_nol=0,r_olb=r_maskbox(D.sel);
  if(empty(r_olb))return;
  int w=D.w,*vs=malloc(sizeof(int)*(w+1)); u8 *none=calloc(w,1);
  for(int y=r_olb.y0;y<=r_olb.y1;y++) {
    const u8 *a = y ? D.sel + (size_t)(y - 1) * w : none, *b = y < D.h ? D.sel + (size_t)y * w : none; if (!memcmp(a, b, w)) continue;
    for (int x = r_olb.x0, h = -1; x <= r_olb.x1; x++) {
      if(r_nol>=4096) { r_nol=-1;goto done; }
      int a0 = x && a[x - 1] > 127, a1 = x < w && a[x] > 127, b0 = x && b[x - 1] > 127, b1 = x < w && b[x] > 127;
      if (a0 != a1 && b0 == b1) { V p = {x, vs[x]}, q = {x, y}; R_PUSH(r_ol, r_nol, p); R_PUSH(r_ol, r_nol, q); }
      if (a0 == a1 && b0 != b1) vs[x] = y;
      if (a1 != b1 && h < 0) h = x;
      if (a1 == b1 && h >= 0) { V p = {h, y}, q = {x, y}; R_PUSH(r_ol, r_nol, p); R_PUSH(r_ol, r_nol, q); h = -1; }
    }
  }
  if(r_nol)r_sequence();
done:
  free(vs), free(none);
}
static void r_guides(void) {
  int n = MAX(A.sym_n, 1), rays = A.mirror ? 2 * n : n > 1 ? n : 0; V c = A.sym_c; if (A.tool > T_SELERASE || !rays) return;
  FR(i, rays) {
    float a = 6.2831853f * i / rays, x = sinf(a), y = -cosf(a), t = 1e9f; if (fabsf(x) > 1e-4f) t = ((x > 0 ? D.w : 0) - c.x) / x;
    if (fabsf(y) > 1e-4f) t = MIN(t, ((y > 0 ? D.h : 0) - c.y) / y);
    ov_line(c, (V){c.x + x * t, c.y + y * t}, 0);
  }
  ov_handle(c, 1);
}
static void ras_overlay(void) {
  V q[4], a = r_op.p0, b = r_op.p1; int style = 2;
  if ((A.tool == T_CLONE || A.tool == T_HEAL) && A.source_set) {
    V p = sk.t ? app(r_op.m,(V){sk.raw[0]+sk.dx,sk.raw[1]+sk.dy}) : A.source; float k = ov_px().x*7;
    ov_line((V){p.x-k,p.y},(V){p.x+k,p.y},2), ov_line((V){p.x,p.y-k},(V){p.x,p.y+k},2);
  }
  if (r_op.k == O_XF && A.tool != T_MOVE) ras_commit();
  if(r_op.k==O_SEL) {
    int n;const V *v;
    r_contour(&v,&n,1);
    ov_ants(v,n,1,v==r_ring && n==4);
    if(r_polygon())FR(i,r_npt)ov_handle(r_pts[i],i==0);
  }
  r_guides();
  if (r_op.k == O_GRAD) ov_line(a, b, 2), ov_handle(a, 1), ov_handle(b, 3);
  if(D.sel && r_op.k!=O_XF && !r_tint() && (r_op.k!=O_SEL || (r_op.mods&(MOD_SHIFT|MOD_ALT)))) {
    r_outline();
    if(r_nol<=0 && !empty(r_olb))ov_selection(r_nol?128:1);
    else ov_ants(r_ol,r_nol,2,1);
  }
  if (A.tool != T_MOVE || D.lay >= CS.nl) return;
  if (r_op.k == O_XF) memcpy(q, r_op.q, sizeof q); else {
    static int was[6]; static R box; int now[6] = {r_edits, D.cur, D.lay, D.f, D.sel ? SELH(D.sel)[1] : 0, 1}; Key *k = key_at(&LY, D.f); r_matrix(), style = 0;
    if (memcmp(was, now, sizeof was)) memcpy(was, now, sizeof was), box = k && k->c && r_editable() ? r_bounds(k->c) : (R){0}, box = D.sel ? isect(box, r_bbox(r_op.mi, r_olb)) : box;
    if (empty(box)) return;
    r_corners(q, box);
  }
  FR(i, 4) ov_line(app(r_op.m, q[i]), app(r_op.m, q[(i + 1) % 4]), style);
  FR(i, 8) ov_handle(app(r_op.m, r_handle(q, i)), 0);
}

static void (*r_clipboard)(Cel *, M);
static void (*r_request)(void);
static int r_insert(int at,Layer l) {
  if((l.kind!=L_FOLDER && !l.nk) || !GROW(CS.l,CS.nl))return r_lfree(&l),0;
  memmove(CS.l+at+1,CS.l+at,sizeof(Layer)*(CS.nl++-at)),CS.l[at]=l,D.lay=at;
  return 1;
}
static int r_addcopy(int at,Layer l) {
  Doc back=r_snapshot();
  if(!back.s)r_lfree(&l);
  else if(r_insert(at,l))return r_record(back),dirty_all(),1;
  else D.rev=back.rev,doc_free(&back);
  return toast("Not enough memory for a new layer"),0;
}
static void pix_visible(int copy) {
  ras_commit(),f_finish();
  io_begin(0);
  Surf s=r_surf(D.w,D.h);
  Cel *c=cel_new();
  if(s.p && c) {
    u32 bg=copy?premul(D.bg):0;
    if(bg)FR(i,D.w*D.h)s.p[i]=bg;
    render_sym(D.cur,D.f,ID,1,&s);
    if(copy && D.sel)FR(i,D.w*D.h)s.p[i]=scale8(s.p[i],D.sel[i]);
    if(io_ok())r_stamp(c,&s,0,0,255,0,0);
  }
  free(s.p);
  if(!io_end() || !c)return cel_free(c),toast("Not enough memory to copy the visible layers");
  if(copy) {
    cel_free(r_cb.c),cel_free(r_cb.source),fx_release(r_cb.fx,r_cb.n),r_cb=(__typeof__(r_cb)){.c=c,.m=ID};
    if(r_clipboard)r_clipboard(c,ID);
  } else {
    Layer l=r_layer(L_RASTER,0);
    if(!l.k)return cel_free(c),toast("Not enough memory for a new layer");
    cel_free(l.k->c),l.k->c=c,l.k->f=D.f;
    strcpy(l.name,"Visible layers"),r_addcopy(CS.nl,l);
  }
}
static void pix_copy(int cut) {
  if(cut?!r_begin(O_FILT,0):(ras_commit(),D.lay>=CS.nl || LY.kind==L_FOLDER))return;
  if(!cut)r_matrix();
  Key *k=key_at(&LY,D.f);
  if(!k || !k->c) {if(cut)ras_cancel();return;}
  Cel *c=r_lift(cut?r_op.src:k->c,cut?r_op.c:0);
  if(!c) {
    if(cut)ras_cancel();
    return toast("Not enough memory to copy this selection");
  }
  Cel *pixels=LY.nfx?fx_chain(c,LY.fx,LY.nfx):c;
  if(!pixels) {
    cel_free(c);
    if(cut)ras_cancel();
    return toast("Not enough memory to copy this layer");
  }
  cel_free(r_cb.c),cel_free(r_cb.source),fx_release(r_cb.fx,r_cb.n);
  r_cb.c=pixels,r_cb.source=LY.nfx?c:0,r_cb.m=r_op.m;
  fx_copy(r_cb.fx,LY.fx,r_cb.n=LY.nfx);
  if(cut)dirty_all(),r_end();
  if(r_clipboard)r_clipboard(pixels,r_cb.m);
}
static void r_paste(void) {
  if(!r_cb.c)return toast("No picture to paste");
  ras_commit();
  Layer l=r_layer(L_RASTER,LY.depth);
  if(l.k)cel_free(l.k->c),l.k->c=cel_ref(r_cb.source?r_cb.source:r_cb.c),l.k->m=r_cb.m;
  if(r_cb.n)l.fx=fx_dup(r_cb.fx,r_cb.n),l.nfx=r_cb.n;
  if(!l.k || !l.k->c || (l.nfx && !l.fx))return r_lfree(&l),toast("Not enough memory to paste");
  r_addcopy(D.lay+1,l);
}
static void pix_paste(void) { if (r_request) r_request(); else r_paste(); }

static void r_remove(int s, int e) { for (int i = s; i < e; i++) r_lfree(CS.l + i); memmove(CS.l + s, CS.l + e, sizeof(Layer) * (CS.nl - e)), CS.nl -= e - s; }
static Layer r_layer(int kind, int depth) {
  Layer l = {.kind = kind, .op = 255, .vis = 1, .depth = depth, .open = 1};
  for (int n = 1, used = 1; used; n++) { snprintf(l.name, sizeof l.name, "%s %d", ((const char *[]){"Layer", "Vector", "Folder"})[kind], n), used = 0; FR(i, CS.nl) used |= !strcmp(CS.l[i].name, l.name); }
  if(kind!=L_FOLDER && (l.k=malloc(sizeof(Key)))) {
    *l.k=(Key){.c=cel_new(),.m=ID,.alpha=1};
    if(l.k->c)l.nk=1;else free(l.k),l.k=0;
  }
  return l;
}
static void lay_add(int kind) { ras_commit(),r_addcopy(CS.nl?D.lay+1:0,r_layer(kind,CS.nl?LY.depth:0)); }
static void lay_del(void) {
  Doc back;if(!r_start(&back))return;
  int s=r_block(D.lay),e=D.lay+1;
  if(e-s!=CS.nl || r_insert(CS.nl,r_layer(L_RASTER,0)))r_remove(s,e),D.lay=MAX(0,s-1);
  r_finish(back);
}
static void lay_dup(void) {
  Doc back;if(!r_start(&back))return;
  int s=r_block(D.lay),n=D.lay+1-s;
  FR(i,n) {
    Layer l=r_lcopy(CS.l+s+i);
    if(i==n-1)l.name[sizeof l.name-6]=0,strcat(l.name," copy");
    if(!r_insert(s+n+i,l) || !io_ok())break;
  }
  r_finish(back);
}
static void lay_move(int from, int to) {
  int s = r_block(from), n = from + 1 - s, g = to > from ? to + 1 - n : to, nl = CS.nl - n, d; if (to < 0 || to >= CS.nl || (to >= s && to <= from)) return;
  Doc back;if(!r_start(&back))return;
  Layer *L=CS.l,*t=r_dup(L+s,sizeof(Layer)*n);
  if(!t){r_finish(back);return;}
  memmove(L + s, L + s + n, sizeof(Layer) * (nl - s));
  d = g < nl ? L[g].depth + (L[g].kind == L_FOLDER) : 0;
  for (int j = g; j < nl; j++) if (L[j].kind == L_FOLDER && !L[j].open) { int b = j; while (b && L[b - 1].depth > L[j].depth) b--; if (b < g || b == j) { if (to > from && b < g) g = j + 1, d = g < nl ? L[g].depth + (L[g].kind == L_FOLDER) : 0; else if (b <= g) g = b, d = L[j].depth; } }
  memmove(L + g + n, L + g, sizeof(Layer) * (nl - g)); int dd = d - t[n - 1].depth; FR(i, n) t[i].depth += dd;
  memcpy(L+g,t,sizeof(Layer)*n),free(t),D.lay=g+n-1,r_finish(back);
}
static void r_collapse(int lo,int hi,int base,int apply) {
  Doc back;if(!r_start(&back))return;
  Layer *b=base<0?0:CS.l+base,p=b?*b:r_layer(L_RASTER,0),r=p;
  int one=r_next(CS.l,lo,hi,CS.l[hi-1].depth)==hi-1;
  r.kind=L_RASTER,r.k=0,r.nk=0,r.vis=1,r.mask=0,r.path=(Key){0},r.phide=r.pinvert=r.pdensity=r.pedit=r.mhide=r.medit=0,r.pfeather=0,r.style=0,r.fx=0,r.nfx=0;
  if(!one)r.op=255;
  if(!b)r_lfree(&p);
  else {
    b->blend=b->clip=0,b->vis=1;
    if(one)b->op=255;
    if(apply)b->style=0;
    if(apply==3)b->mask=0,b->path.c=0;
    if(apply==1)b->path.c=0,b->mhide=0;
    if(apply==2)b->mask=0,b->phide=0;
  }
  Surf s=r_surf(D.w,D.h);
  for(int f=0;f<CS.nf && io_ok();f++) {
    int cut=!f;
    for(int i=lo;i<hi && !cut;i++) {
      Key *k=key_at(CS.l+i,f);
      if(!k)continue;
      cut=k->f==f || k->tween;
      if(k->c)FR(j,k->c->ns)cut|=k->c->s[j].kind==S_SYM;
    }
    if(!cut)continue;
    if(f)memset(s.p,0,(size_t)D.w*D.h*4);
    r_stack(CS.l,lo,hi,f,ID,&s);
    if(!io_ok() || !GROW(r.k,r.nk))break;
    Cel *c=cel_new();
    if(!c)break;
    r.k[r.nk++]=(Key){.f=f,.c=c,.m=ID,.alpha=1};
    r_stamp(c,&s,0,0,255,0,0);
  }
  free(s.p);
  if(b)*b=p;
  if(!r.nk)io_limit();
  if(!io_ok())r_lfree(&r);
  else {
    if(apply)r.style=b->style,b->style=0;
    if(apply==3)r.vis=b->vis,r.blend=b->blend==B_PASS?0:b->blend;
    if(apply==2 || apply==3)r.mask=b->mask,b->mask=0,r.mhide=b->mhide,r.medit=b->medit;
    if(apply==1 || apply==3)r.path=b->path,b->path.c=0,r.pedit=b->pedit,r.pinvert=b->pinvert,r.phide=b->phide,r.pdensity=b->pdensity,r.pfeather=b->pfeather;
    r_lfree(CS.l+lo),r_remove(lo+1,hi),CS.l[lo]=r,D.lay=lo;
  }
  r_finish(back);
}
static void fx_apply_layer(void) {
  if(!LY.nfx || LY.lock)return;
  if(LY.kind!=L_RASTER)return r_collapse(r_block(D.lay),D.lay+1,D.lay,3);
  Doc back;if(!r_start(&back))return;
  const Key *before=back.s[D.cur].l[D.lay].k;
  FR(i,LY.nk) {
    Key *k=LY.k+i;
    if(!k->c)continue;
    Cel *c=i && before[i-1].c==k->c?cel_ref(k[-1].c):fx_chain(k->c,LY.fx,LY.nfx);
    if(!c){io_limit();break;}
    cel_free(k->c),k->c=c;
  }
  if(io_ok())fx_free(LY.fx,LY.nfx),LY.fx=0,LY.nfx=0;
  r_finish(back);
}
static void lay_merge(void) {
  int s=r_block(D.lay),e=D.lay+1;
  if(LY.kind==L_FOLDER)return r_collapse(s,e,e-1,0);
  if(!s || CS.l[s-1].depth!=LY.depth)return toast("No layer below to merge with");
  r_collapse(r_block(s-1),e,s-1,0);
}
static void lay_flatten(void) { r_collapse(0,CS.nl,-1,0); }
static void lay_rasterize(void) { if(LY.kind!=L_RASTER)r_collapse(r_block(D.lay),D.lay+1,D.lay,0); }
static void r_applymask(int path) { r_collapse(r_block(D.lay),D.lay+1,D.lay,1+path); }
static void lay_mask(int op) {
  ras_commit();
  if (op != MASK_SET && !LY.mask) return;
  if(LY.pedit && (op==MASK_EDIT || op==MASK_SET))f_finish(),LY.pedit=0;
  if (op == MASK_EDIT) {
    LY.medit ^= 1;
    if (LY.medit && LY.mhide) undo_push(), LY.mhide = 0, dirty_all();
  } else {
    if (op != MASK_SELECT && LY.lock) return toast("Unlock this layer first");
    if(op==MASK_APPLY)return r_applymask(0);
    Doc back;if(!r_start(&back))return;
    if (op == MASK_SET) {
      r_unmask(LY.mask), LY.mask = r_mask(D.sel), LY.mhide = 0, LY.medit = 1;
      if (!LY.mask) {r_finish(back);return;}
      if (!D.sel) memset(LY.mask, 255, D.w * D.h);
      else r_unmask(D.sel), D.sel = 0;
    } else if(op==MASK_SELECT) {u8 *p=r_mask(LY.mask);if(p)r_seltake(p);}
    else if(op==MASK_INVERT) {u8 *p=r_mask(0);if(!p){r_finish(back);return;} FR(i, D.w * D.h) p[i] = 255 - LY.mask[i]; r_unmask(LY.mask), LY.mask = p; }
    else if (op == MASK_TOGGLE) { LY.mhide ^= 1; if (LY.mhide) LY.medit = 0; }
    else if (op == MASK_DROP) r_unmask(LY.mask), LY.mask = 0, LY.medit = LY.mhide = 0;
    if(!r_finish(back))return;
  }
  if (op == MASK_EDIT || op == MASK_SET) toast(LY.medit ? "Editing mask. Erase to hide, paint to reveal" : "Editing layer");
  ui_dirty();
}
static void lay_transfer(void) {
  int at = D.lay, lo = at - 1; if (lo < 0 || CS.l[lo].kind != L_RASTER || CS.l[lo].depth != LY.depth || !r_editable()) { toast("No raster layer below to transfer to"); return; }
  if(CS.l[lo].lock || !CS.l[lo].vis)return toast("Unlock and show the layer below first");
  Doc back;if(!r_start(&back))return;
  D.lay=lo;Key *k=key_cur();D.lay=at;
  if(k) {
    Surf s=r_surf(D.w,D.h);
    if(s.p)r_item(CS.l,at,at,D.f,inv(k->m),255,0,0,&s),r_stamp(cel_own(k),&s,0,0,LY.op,LY.blend,LY.clip || CS.l[lo].alock);
    free(s.p);
    if(io_ok() && (k=key_cur()))cel_free(k->c),k->c=cel_new();
  } else io_limit();
  r_finish(back);
}
static void lay_clear(void) {
  if (!r_begin(O_FILT, 1)) return;
  if(LY.kind==L_VECTOR || !D.sel) {
    Key *k=key_cur();Cel *c=cel_new();
    if(!c || !k)return cel_free(c),ras_cancel(),toast("Not enough memory to clear this layer");
    r_op.c=0,cel_free(k->c),k->c=c;
  } else {
    Cel *c=r_lift(r_op.src,r_op.c);
    if(!c)return ras_cancel(),toast("Not enough memory to clear this selection");
    cel_free(c);
  }
  dirty_all(), r_end();
}

#include "resize.h"
static void r_ortho(Cel *dst,const Cel *src,M f,int w,int h) {
  int a=f.a,b=f.b,c=f.c,d=f.d,x0=f.e-(a+c<0),y0=f.f-(b+d<0),gw=GRID(src)&65535;
  FR(i,gw*(int)(GRID(src)>>16))if(src->t[i]) {
    int X=i%gw*TS,Y=i/gw*TS;
    if(a==1 && d==1 && X+TS<=w && Y+TS<=h && !((X+x0)%TS || (Y+y0)%TS) && X+x0>=0 && Y+y0>=0 && X+x0+TS<=D.w && Y+y0+TS<=D.h) {
      dst->t[(Y+y0)/TS*TW+(X+x0)/TS]=r_ref(src->t[i]);continue;
    }
    const u32 *px=src->t[i]->px;u32 *t=0;int prev=-1;
    FR(j,MIN(TS,h-Y)) {
      int x=a*X+c*(Y+j)+x0,y=b*X+d*(Y+j)+y0;
      FR(k,MIN(TS,w-X)) {
        u32 v=px[j*TS+k];
        if(v && (u32)x<(u32)D.w && (u32)y<(u32)D.h) {
          int p=y/TS*TW+x/TS;
          if(p!=prev && !(t=tile_own(dst,x/TS,y/TS)))return;
          t[y%TS*TS+x%TS]=v,prev=p;
        }
        x+=a,y+=b;
      }
    }
  }
}
static void r_xfkey(Key *k,M f,int syms,int w,int h) {
  if(!k || !io_ok())return;
  Cel *o=k->c,*c;M fi=inv(f);
  k->m=mul(mul(f,k->m),fi);
  if(!o || !(c=cel_new()))return;
  if(o->ns) {
    if(!r_shapes(c,o))return cel_free(c),(void)io_limit();
    FR(i,c->ns) {
      Shape *s=c->s+i;
      s->m=mul(f,s->m);
      if(syms && s->kind==S_SYM)s->m=mul(s->m,fi);
    }
    vec_cache(c);
  } else if(!f.b && !f.c && f.a>0 && f.d>0 && (f.a!=1 || f.d!=1)) {
    if(!image_rescale(c,o,w,h))io_limit();
  } else r_ortho(c,o,f,w,h);
  k->c=c,cel_free(o);
}
static void r_xfpath(Layer *l,M f) {
  if(!l->path.c)return;
  Cel *c=cel_own(&l->path);
  if(c)FR(i,c->ns)c->s[i].m=mul(f,c->s[i].m);
}
static void r_warpmask(u8 *m,const u8 *a,int w,int h,M f) {
  if(!f.b && !f.c && !f.e && !f.f && (f.a!=1 || f.d!=1) && f.a==(float)D.w/w && f.d==(float)D.h/h) {
    if(!image_rescale_mask(m,a,w,h))io_limit();
    return;
  }
  M k=inv(f);
  FR(y,D.h)FR(x,D.w)m[y*D.w+x]=r_maskval(a,app(k,(V){x+.5f,y+.5f}),w,h);
}
static void r_xfmask(u8 **a,int w,int h,M f) {
  if(!*a)return;
  u8 *m=r_mask(0);if(!m)return;
  r_warpmask(m,*a,w,h,f),r_unmask(*a),*a=m;
}
static void r_xffilters(Layer *l,int w,int h,M f) {
  FR(i,l->nfx) {
    if(!io_ok())return;
    Adjust *q=l->fx+i;
    int focus=fx_focus(q->kind);
    if(focus) {
      V c=focus==1?q->point:(V){.5f+.5f*q->v[1],.5f+.5f*q->v[2]};
      c=app(f,(V){c.x*w,c.y*h});
      c=(V){fx_sat(c.x/D.w),fx_sat(c.y/D.h)};
      if(focus==1)q->point=c;else q->v[1]=c.x*2-1,q->v[2]=c.y*2-1;
    }
    FxAsset *a=q->mask;
    if(a) {
      FxAsset *b=fx_asset(FA_MASK,D.w,D.h,ID);if(!b)return;
      M t=mul(f,(M){(float)w/a->w,0,0,(float)h/a->h});
      r_warpmask((u8 *)b->p,(const u8 *)a->p,a->w,a->h,t);
      fx_unref(a),q->mask=b;
    }
    a=q->asset;
    if(a && (q->kind==F_LAYERALPHA || (q->kind==F_PASTEALPHA && q->v[2]<=.5f))) {
      FxAsset *b=fx_asset(FA_IMAGE,D.w,D.h,ID);if(!b)return;
      M t=inv(mul(f,a->m));
      FR(y,D.h)FR(x,D.w) {
        V p=app(t,(V){x+.5f,y+.5f});
        b->p[y*D.w+x]=p.x>=0 && p.y>=0 && p.x<a->w && p.y<a->h?a->p[(int)p.y*a->w+(int)p.x]:0;
      }
      fx_unref(a),q->asset=b;
    }
  }
}
static void r_xfdoc(int w, int h, M f) {
  if (!z_dim(w, h)) return toast("Canvas too large");
  int x=D.w,y=D.h;
  if(x==w && y==h && r_int(f) && !f.e && !f.f)return;
  Doc back;if(!r_start(&back))return;
  D.w=w,D.h=h,r_xfmask(&D.sel,x,y,f);
  for(int i=0;i<D.ns && io_ok();i++)for(int j=0;j<D.s[i].nl && io_ok();j++) {
    Layer *l=D.s[i].l+j;
    r_xfmask(&l->mask,x,y,f),r_xfpath(l,f),r_xffilters(l,x,y,f);
    for(int k=0;k<l->nk && io_ok();k++)r_xfkey(l->k+k,f,1,x,y);
  }
  if((uint64_t)w*h*4>io_left() && (r_cw!=w || r_ch!=h))io_limit();
  if(r_finish(back))r_has=0,A.sym_c=app(f,A.sym_c);
}
static void doc_resize(int w,int h,int scale) {
  w=CL(w,1,IMG_MAX),h=CL(h,1,IMG_MAX);
  r_xfdoc(w,h,image_resize_matrix(w,h,scale));
}
static void doc_flip(int vert) { r_xfdoc(D.w, D.h, vert ? (M){1, 0, 0, -1, 0, D.h} : (M){-1, 0, 0, 1, D.w, 0}); }
static void doc_rot90(int dir) { r_xfdoc(D.h, D.w, dir > 0 ? (M){0, 1, -1, 0, D.h, 0} : (M){0, -1, 1, 0, 0, D.w}); }
static void lay_flip(int vert) {
  Doc back;if(!r_editable() || !r_start(&back))return;
  M m=vert?(M){1,0,0,-1,0,D.h}:(M){-1,0,0,1,D.w,0};
  r_xfkey(key_cur(),m,0,D.w,D.h),r_xfmask(&LY.mask,D.w,D.h,m),r_xfpath(&LY,m),r_xffilters(&LY,D.w,D.h,m),r_finish(back);
}
static void doc_crop(void) {
  if (!D.sel) return;
  R b = {D.w, D.h, 0, 0};
  FR(y, D.h) FR(x, D.w) if (D.sel[(size_t)y * D.w + x]) b.x0 = MIN(x, b.x0), b.x1 = MAX(x + 1, b.x1), b.y0 = MIN(y, b.y0), b.y1 = y + 1;
  if (!empty(b)) r_xfdoc(b.x1 - b.x0, b.y1 - b.y0, (M){1, 0, 0, 1, -b.x0, -b.y0});
}
static void ras_quantize(int mode) {
  if (!lib_palette(0) || !r_begin(O_FILT,0)) return;
  R r = r_bounds(r_op.src);
  if (empty(r)) { ras_cancel(); return; }
  Img m = {r_flat(r_op.src,r),r.x1-r.x0,r.y1-r.y0};
  if (!m.p) { ras_cancel(); return; }
  FR(i,m.w*m.h) m.p[i] = unpremul(m.p[i]);
  lib_quantize(m,mode);
  for (int y = r.y0; y < r.y1; y++) for (int x = r.x0, n; x < r.x1; x += n) {
    n = MIN(TS-x%TS,r.x1-x);
    if (!r_op.src->t[y/TS*TW+x/TS]) continue;
    u8 b[TS]; const u8 *sel = r_cov(D.sel,x,y,n,b);
    if (!r_any(sel,n)) continue;
    u32 *dst = tile_own(r_op.c,x/TS,y/TS) + y%TS*TS+x%TS;
    const u32 *src = m.p + (y-r.y0)*m.w + x-r.x0;
    FR(i,n) dst[i] = mix(dst[i],premul(src[i]),sel[i]);
  }
  free(m.p),dirty(r_bbox(r_op.m,r)),r_end();
}

#include "seams.h"
