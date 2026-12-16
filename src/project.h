static const Layer j_paper = {.name = "Paper", .op = 255, .vis = 1, .lock = 1};
#define J_LO (D.bg >> 24 ? -1 : 0)
#define J_LAY(i) ((i) < 0 ? &j_paper : CS.l + (i))
static int j_full(void) { return !io_ok() || !D.s || r_ntile > MEM_MAX / (int)sizeof(Tile) || CS.nl > 9999; }
static Layer *j_lay(int kind, const char *name, int depth, int blend, int op, int vis) {
  Layer *l = lay_new(kind, name); if(!l)return 0; int n = (int)strlen(l->name), i = n; while (i && (l->name[i - 1] & 0xc0) == 0x80) i--;
  if (i-- && (u8)l->name[i] >= 0xc0 && n - i < ((u8)l->name[i] < 0xe0 ? 2 : (u8)l->name[i] < 0xf0 ? 3 : 4)) l->name[i] = 0;
  return l->depth = CL(depth, 0, 99), l->blend = blend, l->op = CL(op, 0, 255), l->vis = !!vis, l;
}
static Img j_paint(int i, int f, int *x, int *y, int raw) {
  Layer *l=i<0?0:CS.l+i;
  const LayerStyle *style=l && raw!=2?ls_view(l):0;
  if (style && style->mute) style=0;
  int from=i;
  if(l && l->kind==L_FOLDER && l->nfx)while(from>0 && CS.l[from-1].depth>l->depth)from--;
  R b=!l || l->nfx?CANVAS:l->kind==L_FOLDER?(R){0}:f_rect(f_laybox(l,f,0));
  if (style && !empty(b)) { int pad=ls_pad(style,1); b=RR(b,pad); }
  b=isect(CANVAS,b);
  if (empty(b)) b = (R){0, 0, 1, 1};
  Surf s = r_surf(b.x1 - b.x0, b.y1 - b.y0); *x = b.x0, *y = b.y0;
  if (!s.p) return (Img){0};
  if (i < 0) { FR(j, s.w * s.h) s.p[j] = D.bg; }
  else if (l->kind != L_FOLDER || l->nfx) {
    M m={1,0,0,1,-b.x0,-b.y0};
    if (raw==1 && style && l->kind!=L_FOLDER) {
      Layer copy=*l; copy.mask=0;
      ls_draw(&copy,0,0,1,f,m,255,0,0,&s,style);
    } else {
      (raw ? r_base : r_item)(CS.l,from,i,f,m,255,0,0,&s);
      if (raw==1 && l->path.c && !l->phide) path_clip(l,m,&s,0);
    }
    FR(j, s.w * s.h) s.p[j] = unpremul(s.p[j]);
  }
  return (Img){s.p, s.w, s.h};
}
static Img j_img(int i, int f, int *x, int *y) { return j_paint(i, f, x, y, 0); }
static int j_finish(int ok, u32 bg, int active) {
  if(!D.s || !io_ok())return doc_end(0),0;
  int n=CS.nl;
  Layer *l = CS.l; ok = ok && CS.nl && !j_full(); D.bg = bg;
  if (ok && !bg && !strcmp(l->name, "Paper") && l->kind == L_RASTER && l->vis && !l->depth && l->nk == 1 && !l->mask && !l->style && l->lock && l->op == 255 && !l->blend) {
    Cel *c = l->k->c; u32 p = c->t[0] ? *c->t[0]->px : 0; int same = !!p; FR(y, D.h) for (int x = 0; same && x < D.w; x++) { Tile *t = c->t[y / TS * TW + x / TS]; same = t && t->px[y % TS * TS + x % TS] == p; }
    if (same && CS.nl > 1) D.bg = unpremul(p), cel_free(c), free(l->k), memmove(l, l + 1, sizeof *l * --CS.nl);
  }
  D.lay = CS.nl - 1; while (D.lay > 0 && (CS.l[D.lay].kind == L_FOLDER || !CS.l[D.lay].vis)) D.lay--;
  if (active>0 && active<=n) D.lay=MAX(0,active-1-(n-CS.nl));
  return doc_end(ok), ok && io_ok();
}
static int j_end(int ok,u32 bg) { return j_finish(ok,bg,0); }
static int j_done(int ok) { return j_end(ok, 0); }
typedef struct { u16 tag, off; u8 size, type; float max; } JF;
typedef struct { int cel, at; u32 tile; } JRef;
typedef struct { const Tile *t; u32 id; int at, n, mask; } JTile;
typedef struct { Doc d; Buf b, meta, tail, e; struct JMap { struct { uintptr_t k; int v; } *s; int n, cap; } m; int i, row; } JGen;
typedef struct { int layer; LayerStyle s; } JStyle;
typedef struct { int kind,w,h; M m; FxAsset *p; } JAsset;
typedef struct { const u8 *p; int n; Tile *t; } JC;
enum { J_DOC, J_SYM, J_LAYER, J_KEY, J_CEL, J_SHAPE, J_NODE, J_REF, J_APP, J_FX, J_STYLE, J_EFFECT, J_ASSET, J_N, J_VER = 1, J_COST = 32, J_STRIP = 131072, J_TEXT=0x74786554, J_CURVE=0x68746150 };
#define JF(T, tag, m, max) {tag, offsetof(T, m), sizeof ((T *)0)->m, _Generic(((T *)0)->m, float: 1, float *: 1, M: 1, char *: 2, default: 0), max}
#define JP(t, m) JF(Shape, t, m.kind, P_RADIAL), JF(Shape, t + 1, m.c, 0), JF(Shape, t + 2, m.g, 1e6), JF(Shape, t + 3, m.n, PX), JF(Shape, t + 4, m.at, 0), JF(Shape, t + 5, m.cx, 0)
static const struct { int size; const void *def; const JF *f; } j_tab[J_N] = {
  {sizeof(Doc), &(const Doc){.fps = 24, .bg = ~0u}, (const JF[]){JF(Doc, 1, w, IMG_MAX), JF(Doc, 2, h, IMG_MAX), JF(Doc, 3, fps, 1000), JF(Doc, 4, bg, 0), JF(Doc, 5, cur, 1e6), JF(Doc, 6, lay, 1e6), JF(Doc, 7, f, 1e6), {0}}},
  {sizeof(Sym), &(const Sym){.nf = 1}, (const JF[]){JF(Sym, 1, name, 0), JF(Sym, 2, nl, 1e6), JF(Sym, 3, nf, 1e6), {0}}},
  {sizeof(Layer), &(const Layer){.op = 255, .vis = 1, .open = 1}, (const JF[]){JF(Layer, 1, name, 0), JF(Layer, 2, kind, L_FOLDER), JF(Layer, 3, blend, B_N - 1), JF(Layer, 4, op, 0), JF(Layer, 5, vis, 1), JF(Layer, 6, lock, 1),
    JF(Layer, 7, alock, 1), JF(Layer, 8, clip, 1), JF(Layer, 9, src, 1), JF(Layer, 10, depth, 99), JF(Layer, 11, open, 1), JF(Layer, 12, nk, 1e6), JF(Layer, 13, mhide, 1), JF(Layer, 14, medit, 1), JF(Layer,15,nfx,FX_LIMIT),
    {17,offsetof(Layer,path.c),4,0,0},JF(Layer,18,phide,1),JF(Layer,19,pinvert,1),JF(Layer,20,pdensity,100),JF(Layer,21,pfeather,250), {0}}},
  {sizeof(Key), &(const Key){.m = ID, .alpha = 1}, (const JF[]){JF(Key, 1, f, 1e6), {2, offsetof(Key, c), 4, 0, 0}, JF(Key, 3, m, 1e6), JF(Key, 4, alpha, 1), JF(Key, 5, ease, 1), JF(Key, 6, spin, 0), JF(Key, 7, tween, TW_SHAPE), JF(Key, 8, act, ACT_GOTO), JF(Key, 9, arg, 1e6), {0}}},
  {sizeof(Cel), &(const Cel){0}, (const JF[]){JF(Cel, 1, ns, 1e6), {0}}},
  {sizeof(Shape), &(const Shape){.m = ID, .alpha = 1}, (const JF[]){JF(Shape, 1, kind, S_SYM), JF(Shape, 2, closed, 1), JF(Shape, 3, sel, 1), JF(Shape, 4, nn, 1 << 24), JP(5, fill), JP(11, line), JF(Shape, 17, width, 1e5), {18,offsetof(Shape,text),128,3}, JF(Shape, 19, size, 1e5),
    JF(Shape, 20, sym, 1e6), JF(Shape, 21, sf, 1e6), JF(Shape, 22, loop, 0), JF(Shape, 23, m, 1e6), JF(Shape, 24, alpha, 1), JF(Shape, 25, tint, 0), JF(Shape, 26, blur, 1e4), JF(Shape, 27, glow, 1e4), JF(Shape, 28, shadow, 1e4), JF(Shape, 29, fxcol, 0), JF(Shape,30,font,0), JF(Shape,31,align,2), JF(Shape,32,track,2), JF(Shape,33,leading,8), JF(Shape,34,nonzero,1),JF(Shape,90,pathop,3),
    JF(Shape,60,type.flags,0), JF(Shape,61,type.sx,5), JF(Shape,62,type.sy,5), JF(Shape,63,type.shift,4), JF(Shape,64,type.word,4), JF(Shape,65,type.bend,4), JF(Shape,66,runs,0), JF(Shape,67,type.indent,8), JF(Shape,68,type.gap,8),
     JF(Shape,70,stroke.placement,2), JF(Shape,71,stroke.profile,5), JF(Shape,72,stroke.head,5), JF(Shape,73,stroke.tail,5), JF(Shape,74,stroke.headscale,3), JF(Shape,75,stroke.tailscale,3),
    JF(Shape,35,stroke.cap,2), JF(Shape,36,stroke.join,2), JF(Shape,37,stroke.n,8), JF(Shape,38,stroke.limit,1e4), JF(Shape,39,stroke.offset,1e6), JF(Shape,40,stroke.dash,1e6), {0}}},
  {sizeof(Node), &(const Node){.w = 1}, (const JF[]){JF(Node, 1, x, 1e6), JF(Node, 2, y, 1e6), JF(Node, 3, ix, 1e6), JF(Node, 4, iy, 1e6), JF(Node, 5, ox, 1e6), JF(Node, 6, oy, 1e6), JF(Node, 7, w, 1), JF(Node, 8, brk, 1), {0}}},
  {sizeof(JRef), &(const JRef){0}, (const JF[]){JF(JRef, 1, cel, 0), JF(JRef, 2, at, 0), JF(JRef, 3, tile, 0), {0}}},
  {sizeof(App), &(const App){0}, (const JF[]){JF(App, 1, file, 0), {0}}},
  {sizeof(Adjust), &(const Adjust){.mix=1,.point={.5f,.5f}}, (const JF[]){JF(Adjust,1,kind,F_N-1),JF(Adjust,2,mute,1),JF(Adjust,3,v,1e6),JF(Adjust,4,mix,1),
    JF(Adjust,5,ink.c,0),JF(Adjust,6,ink.n,PX),JF(Adjust,7,ink.at,0),JF(Adjust,8,ink.cx,0),JF(Adjust,9,data,0),JF(Adjust,10,pattern,0),
    JF(Adjust,11,point.x,1),JF(Adjust,12,point.y,1),JF(Adjust,13,ink.kind,P_RADIAL),JF(Adjust,14,ink.g,1e6),{15,offsetof(Adjust,asset),4},{16,offsetof(Adjust,mask),4},JF(Adjust,17,blend,B_PASS-1),{0}}},
  {sizeof(JStyle), &(const JStyle){0}, (const JF[]){JF(JStyle,1,layer,65535),JF(JStyle,2,s.mute,1),JF(JStyle,3,s.fill,0),
    JF(JStyle,4,s.channel,3),JF(JStyle,5,s.lo,0),JF(JStyle,6,s.hi,0),JF(JStyle,7,s.under_lo,0),JF(JStyle,8,s.under_hi,0),
    JF(JStyle,9,s.feather,0),{10,offsetof(JStyle,s.tile),128},{11,offsetof(JStyle,s.tile)+128,128},{0}}},
#define JE(t,m,max) JF(LayerEffect,t,m,max)
  {sizeof(LayerEffect), &(const LayerEffect){0}, (const JF[]){JE(1,on,1),JE(2,mode,B_N-1),JE(3,op,0),JE(4,mode2,B_N-1),JE(5,op2,0),
    JE(6,type,4),JE(7,contour,5),JE(8,pattern,8),JE(9,reverse,1),JE(10,noise,100),JE(11,spread,100),JE(12,soften,16),JE(13,texture,100),
    JE(14,technique,2),JE(15,paint,2),JE(16,range,100),JE(17,shape,5),JE(18,color,0),JE(19,color2,0),JE(20,size,1e5),JE(21,distance,1e5),
    JE(22,angle,1e5),JE(23,altitude,360),JE(24,depth,1e5),JE(25,scale,1e5),JE(26,ink.n,PX),JE(27,ink.at,0),JE(28,ink.cx,0),JE(29,ink.kind,P_RADIAL),JE(30,ink.c,0),JE(31,ink.g,1e6),{0}}},
#undef JE
  {sizeof(JAsset), &(const JAsset){.m=ID}, (const JF[]){JF(JAsset,1,kind,FA_MASK),JF(JAsset,2,w,IMG_MAX),JF(JAsset,3,h,IMG_MAX),JF(JAsset,4,m,1e6),{0}}},
};
static JGen j_new, j_old; static u32 j_serial, j_saved; static int j_lost, j_error;

static int j_slot(const struct JMap *m,uintptr_t k) {
  int i=(int)((uint64_t)k*0x9e3779b97f4a7c15u>>32)&(m->cap-1);
  while(m->s[i].k && m->s[i].k!=k)i=(i+1)&(m->cap-1);
  return i;
}
static int j_get(const struct JMap *m,uintptr_t k) { return m->n?m->s[j_slot(m,k)].v:0; }
static int *j_at(struct JMap *m,uintptr_t k) {
  if(!k)return 0;
  if(m->n>=m->cap/2) {
    struct JMap o=*m;
    int n=MAX(64,o.cap*2);
    void *p=calloc(n,sizeof *m->s);if(!p)return 0;
    m->s=p,m->cap=n;
    FR(i,o.cap)if(o.s[i].k)m->s[j_slot(m,o.s[i].k)]=o.s[i];
    free(o.s);
  }
  int i=j_slot(m,k);
  m->n+=!m->s[i].k,m->s[i].k=k;
  return &m->s[i].v;
}
static int j_open(Buf *b, const char *type) { return put32b(b, 0), put(b, type, 4), b->n; }
static void j_close(Buf *b, int at) { if (b->cap < 0 || at < 8 || at > b->n) return; int n = b->n - at; FR(i, 4) b->p[at - 8 + i] = n >> (24 - 8 * i); put32b(b, crc(b->p + at - 4, n + 4)); }
static void j_chunk(Buf *b, const char *type, const Buf *c) { int at = j_open(b, type); put(b, c->p, c->n), j_close(b, at); }
static void j_row(Buf *b, int id, const void *rows, int n) {
  const JF *f=j_tab[id].f;int size=0,col=1;
  if(id==J_SHAPE) FR(i,n) {
    int k=(int)strlen(t_str((const Shape *)rows+i));
    if (k>=127) { col=128;break; }
    col=MAX(col,k+1);
  }
  for(;f->size;f++) {
    uint64_t len=4+(uint64_t)n*(f->type==3?col:f->size);
    if(len>MEM_MAX/8-size){b->cap=-1;io_limit();return;}
    size+=(int)len;
  }
  put32(b, id), put32(b, n), put32(b, size);
  for (f = j_tab[id].f; f->size; f++) {
    int width=f->type==3?col:f->size;
    put16(b,f->tag),put16(b,width);
    FR(i, n) {
      const u8 *p = (const u8 *)rows + (size_t)i * j_tab[id].size + f->off;
      if (f->type==3) p=(const u8 *)t_str((const Shape *)rows+i);
      int len=f->type>=2?(int)strlen((const char *)p):f->size;
      if (len>=width && f->type>=2) { len=width-1; while(len&&(p[len]&192)==128)len--; }
      put(b,p,len),put(b,0,width-len);
    }
  }
  if(id==J_SHAPE)FR(i,n) {
    const TypeCurve *c=((const Shape *)rows)[i].curve;
    if(c)put32(b,J_CURVE),put32(b,i),put32(b,sizeof *c),put(b,c,sizeof *c);
  }
  if(col==128) FR(i,n) {
    const char *s=t_str((const Shape *)rows+i);
    int k=(int)strlen(s);
    if(k>=128)put32(b,J_TEXT),put32(b,i),put32(b,k),put(b,s,k);
  }
}
static void j_clear(Buf *t) {
  Shape *s=(Shape *)t[J_SHAPE].p;
  FR(i,t[J_SHAPE].n) free(s[i].text),free(s[i].curve);
  FR(i,t[J_ASSET].n)fx_unref(((JAsset *)t[J_ASSET].p)[i].p);
  FR(i,J_N) free(t[i].p),t[i]=(Buf){0};
}
static int j_rows(Rd *r, Buf *t) {
  size_t budget = MEM_MAX / 4;
  while (!r->err && r->i < r->n) {
    u32 id = rd32(r), n = rd32(r), size = rd32(r); Rd q = {rdn(r, (int)size), (int)size};
    if (!q.p) return 0;
    if(id==J_CURVE) {
      if(n>=(u32)t[J_SHAPE].n || size!=sizeof(TypeCurve) || size>budget)return 0;
      Shape *a=(Shape *)t[J_SHAPE].p+n;
      if(a->kind!=S_TEXT || a->curve || !(a->curve=r_dup(q.p,size)) || !t_validcurve(a->curve))return 0;
      budget-=size;
      continue;
    }
    if(id==J_TEXT) {
      if(n>=(u32)t[J_SHAPE].n || size>T_MAX || size<128 || memchr(q.p,0,size)) return 0;
      Shape *a=(Shape *)t[J_SHAPE].p+n;
      if(a->kind!=S_TEXT || strlen(t_str(a))>=128) return 0;
      free(a->text);
      if(!(a->text=t_copy((const char *)q.p,size)))return 0;
      continue;
    }
    if (id >= J_N) continue;
    int w = j_tab[id].size;
    if (t[id].p || n > size || n > budget / w) return 0;
    u8 *p = t[id].p = malloc(n * w + 1); if (!p) return 0;
    t[id].n = n, budget -= n * w; FR(i, (int)n) memcpy(p + i * w, j_tab[id].def, w);
    while (q.i < q.n) {
      int tag = rd16(&q), s = rd16(&q); const u8 *d = !s || (u64)s * n > size ? 0 : rdn(&q, s * n);
      if (!d || q.err) return 0;
      const JF *f = j_tab[id].f; while (f->size && f->tag != tag) f++;
      if (f->size) FR(i, (int)n) {
        if(f->type==3) {
          Shape *a=(Shape *)p+i;const char *t=(const char *)d+(size_t)i*s;
          if(a->text || s>128)return 0;
          int k=0;while(k<s && t[k]) k++;
          if(k && !(a->text=t_copy(t,k)))return 0;
          continue;
        }
        u8 *v = p + i * w + f->off; memcpy(v, d + (size_t)i * s, MIN(s, f->size));
        if (f->type == 2) v[f->size - 1] = 0;
        else if (f->type == 1) { FR(j, f->size / 4) { float x; memcpy(&x, v + 4 * j, 4); if (!(fabsf(x) <= f->max)) return 0; } }
        else if (f->max && (f->size == 1 ? *v : *(u32 *)v) > f->max) return 0;
      }
    }
  }
  return !r->err;
}
static void j_enc(Buf *b, const JTile *e) {
  u8 r[4][TS][TS]; const u8 *p = (const u8 *)e->t->px; const u32 *px = e->t->px; int at = j_open(b, "ptMT"), flat = !memcmp(px, px + 1, sizeof e->t->px - 4);
  put32(b, e->id), put8(b, !flat);
  if (flat) put32(b, *px);
  else { FR(c, 4) FR(y, TS) FR(x, TS) { const u8 *q = p + (y * TS + x) * 4 + c; r[c][y][x] = *q - (x ? q[-4] : y ? q[-TS * 4] : 0); } zlib(b, r[0][0], sizeof r, 1); }
  j_close(b, at);
}
static int j_dec(u32 *px, const u8 *d, int n) {
  if(!px)return 0;
  if (n == 9 && !d[4]) { Rd r = {d, n, 5, 0}; u32 c = rd32(&r); FR(i, TS * TS) px[i] = c; return 1; }
  int k = 0; u8 *r = n > 5 && d[4] == 1 ? z_inflate(d + 5, n - 5, 1, &k, TS * TS * 4) : 0, *p = (u8 *)px; if (!r || k != TS * TS * 4) return free(r), 0;
  FR(c, 4) FR(y, TS) FR(x, TS) { u8 *q = p + (y * TS + x) * 4 + c; *q = r[(c * TS + y) * TS + x] + (x ? q[-4] : y ? q[-TS * 4] : 0); }
  return free(r), 1;
}
static void j_drop(JGen *g) { if (g->d.s) doc_free(&g->d); free(g->b.p), free(g->meta.p), free(g->tail.p), free(g->e.p), free(g->m.s), *g = (JGen){0}; }
static int j_abort(void) { return j_error = 1, j_drop(&j_new), 0; }
static void j_addmask(JGen *g, u8 *p, int id) {
  if (!p) return;
  int old = j_get(&j_old.m,(uintptr_t)p);
  JTile t = old ? ((JTile *)j_old.e.p)[old - 1] : (JTile){0};
  if (t.mask != id) t = (JTile){.t = (const Tile *)p, .mask = id};
  int *slot=j_at(&g->m,(uintptr_t)p);
  if(!slot){g->e.cap=-1;return;}
  put(&g->e,&t,sizeof t),*slot=g->e.n/(int)sizeof t;
}
static int j_assetvalid(int kind,int w,int h,M m) {
  return kind>=FA_IMAGE && kind<=FA_MASK && z_dim(w,h) && (kind!=FA_PALETTE || h==1) && (kind!=FA_MASK || !memcmp(&m,&ID,sizeof m));
}
static int j_fxrow(JGen *g,Buf *t,Adjust q) {
  FR(j,2) {
    FxAsset **slot=j?&q.mask:&q.asset,*a=*slot;
    if(j && !a)continue;
    if((j?FA_MASK:fx_assetkind(&q))!=(a?a->kind:0))return 0;
    if(!a)continue;
    int k=j_get(&g->m,(uintptr_t)a),id;
    if(k)id=-1-((JTile *)g->e.p)[k-1].mask;
    else {
      if(!j_assetvalid(a->kind,a->w,a->h,a->m))return 0;
      put(t+J_ASSET,&(JAsset){a->kind,a->w,a->h,a->m},sizeof(JAsset));
      if(t[J_ASSET].cap<0)return 0;
      id=t[J_ASSET].n/(int)sizeof(JAsset);
      j_addmask(g,(u8 *)a,-1-id);
      if(g->e.cap<0)return 0;
    }
    *slot=(FxAsset *)(uintptr_t)id;
  }
  return put(t+J_FX,&q,sizeof q),t[J_FX].cap>=0;
}
static int j_step(int budget) {
  JGen *g = &j_new; JTile *e = (JTile *)g->e.p; int n = g->e.n / (int)sizeof *e; if (!g->b.p) return 0;
  for (; budget > 0 && g->i < n; g->i++) {
    JTile *t = e + g->i; int at = g->b.n; if (g->b.cap < 0) return j_abort();
    if (t->n) put(&g->b, j_old.b.p + t->at, t->n), budget -= 1 + t->n / 4096;
    else if (t->mask) {
      if (!g->row) t->at = at;
      const FxAsset *v=t->mask < -1?(const FxAsset *)t->t:0;
      const u8 *src=v?(const u8 *)v->p:(const u8 *)t->t;
      int size=v?(int)fx_assetbytes(v->kind,v->w,v->h):g->d.w*g->d.h,k=MIN(J_STRIP,size-g->row),a=j_open(&g->b,v?"ptMA":"ptMM");
      put32(&g->b,v?-1-t->mask:t->mask),put32(&g->b,g->row),zlib(&g->b,src+g->row,k,1), j_close(&g->b, a), g->row += k, budget -= 6 * J_COST;
      if (g->row < size) { g->i--; continue; }
      at = t->at, g->row = 0;
    } else j_enc(&g->b, t), budget -= J_COST;
    t->at = at, t->n = g->b.n - at;
  }
  if (g->i < n) return 1;
  j_chunk(&g->b, "ptMD", &g->meta), put(&g->b, g->tail.p, g->tail.n);
  if (g->b.cap < 0) return j_abort();
  free(g->meta.p), free(g->tail.p), g->meta = g->tail = (Buf){0};
  return j_drop(&j_old), j_old = *g, *g = (JGen){0}, 0;
}
static int j_begin(int side) {
  if (j_new.b.p) j_drop(&j_new);
  j_error = 0;
  JGen *g = &j_new; Buf t[J_N] = {0}, raw = {0}, png = {0}; struct JMap cels = {0}; Doc *d = &g->d; *d = doc_copy(&D);if(!d->s)goto fail;
  memcpy(d->name,A.file,sizeof d->name),j_addmask(g, d->sel, -1);
  FR(i, d->ns) { Sym *s = d->s + i; put(t + J_SYM, s, sizeof *s); FR(j, s->nl) { Layer *l = s->l + j; put(t + J_LAYER, l, sizeof *l), j_addmask(g, l->mask, t[J_LAYER].n / (int)sizeof *l);
    if(l->style) {
      put(t+J_STYLE,&(JStyle){t[J_LAYER].n/(int)sizeof *l-1,*l->style},sizeof(JStyle));
      put(t+J_EFFECT,l->style->e,sizeof l->style->e);
    }
    FR(o,l->nfx)if(!j_fxrow(g,t,l->fx[o]))goto fail;
    FR(k, l->nk+!!l->path.c) {
    int path=k==l->nk; Key q = path?l->path:l->k[k]; Cel *c = q.c; int *v = c ? j_at(&cels, (uintptr_t)c) : 0;
    if((c && !v) || !io_ok())goto fail;
    if (c && !*v) {
      int ns = path || l->kind == L_VECTOR ? c->ns : 0;
      put(t + J_CEL, &(Cel){.ns = ns}, sizeof *c), *v = t[J_CEL].n / (int)sizeof *c, put(t + J_SHAPE, c->s, ns * (int)sizeof *c->s);
      FR(o, ns) put(t + J_NODE, c->s[o].n, c->s[o].nn * (int)sizeof(Node));
      int w = GRID(c) & 65535, h = GRID(c) >> 16; if (!ns) FR(o, w * h) if (c->t[o]) {
        int *e = j_at(&g->m, (uintptr_t)c->t[o]);if(!e)goto fail;
        if (!*e) { int old = j_get(&j_old.m,(uintptr_t)c->t[o]); JTile n = old ? ((JTile *)j_old.e.p)[old - 1] : (JTile){c->t[o], ++j_serial, 0, 0}; put(&g->e, &n, sizeof n); if (g->e.cap < 0) goto fail; *e = g->e.n / (int)sizeof n; }
        put(t + J_REF, &(JRef){*v - 1, o / w << 16 | o % w, ((JTile *)g->e.p)[*e - 1].id}, sizeof(JRef));
      }
    }
    q.c = (Cel *)(uintptr_t)(c ? *v : 0);
    if(path) { if(t[J_LAYER].cap<0)goto fail; ((Layer *)(t[J_LAYER].p+t[J_LAYER].n))[-1].path.c=q.c; }
    else put(t + J_KEY, &q, sizeof q);
  } } }
  if (g->e.cap < 0) goto fail;
  put(t + J_DOC, d, sizeof *d), put(t + J_APP, &A, sizeof A), put32(&raw, J_VER);
  FR(i, J_N) { if (t[i].cap < 0) goto fail; if(i>=J_STYLE && !t[i].n)continue; j_row(&raw, i, t[i].p, t[i].n / j_tab[i].size); free(t[i].p), t[i].p = 0; }
  if (raw.cap < 0 || raw.n > MEM_MAX / 8) goto fail;
  float k = MIN(1, (float)side / MAX(D.w, D.h)); Surf s = r_surf((int)(D.w * k), (int)(D.h * k));
  if(!s.p)goto fail;
  FR(i, s.w * s.h) s.p[i] = premul(D.bg);
  if (side > 1) render_sym(0, D.cur ? 0 : D.f, (M){(float)s.w / D.w, 0, 0, (float)s.h / D.h, 0, 0}, 1, &s);
  FR(i, s.w * s.h) s.p[i] = unpremul(s.p[i]);
  zlib(&g->meta, raw.p, raw.n, 0), png_write(&png, &(Img){s.p, s.w, s.h}), free(s.p);
  if (g->meta.cap < 0 || png.cap < 0 || png.n < 45) goto fail;
  put(&g->b, png.p, 33), put(&g->tail, png.p + 33, png.n - 33), j_chunk(&g->b, "ptMD", &g->meta);
  if (d->timing) j_chunk(&g->b,"ptML",&(Buf){d->timing->data,d->timing->n});
  if (g->b.cap < 0 || g->tail.cap < 0) goto fail;
  return free(raw.p), free(png.p), free(cels.s), 1;
fail:
  FR(i, J_N) free(t[i].p);
  return free(raw.p), free(png.p), free(cels.s), j_abort();
}
static int j_ptm_save(Buf *b) { if (!j_begin(1024)) return 0; while (j_step(1 << 20)) {} if (j_error) return 0; return put(b, j_old.b.p, j_old.b.n), b->cap >= 0; }

static int j_graph(int id, int depth, int *cost) {
  if (depth > 16 || id < 0 || id >= D.ns || cost[id] < 0) return 0;
  if (cost[id]) return depth + (cost[id] >> 20) <= 16 ? cost[id] & 0xfffff : 0;
  cost[id] = -1; int n = 1, h = 0;
  Sym *s = D.s + id;
  FR(i, s->nl) FR(j, s->l[i].nk) {
    Cel *c = s->l[i].k[j].c;
    FR(k, c->ns) if (c->s[k].kind == S_SYM) {
      int q = j_graph(c->s[k].sym, depth + 1, cost);
      if (!q || (n += q) > 1000000) return 0;
      h = MAX(h, 1 + (cost[c->s[k].sym] >> 20));
    }
  }
  return cost[id] = n | h << 20, n;
}
static int j_fxload(Buf *t,Buf strips) {
  JAsset *a=(JAsset *)t[J_ASSET].p;
  Adjust *fx=(Adjust *)t[J_FX].p;
  int n=t[J_ASSET].n,count=0,next=0;
  if(strips.cap<0)return 0;
  FR(i,t[J_FX].n) {
    Adjust *q=fx+i;
    if(!fx_datavalid(q) || q->mix<0 || q->point.x<0 || q->point.y<0)return 0;
    FR(j,3) {
      const UFParam *u=u_fadj[q->kind]+j;
      float v=q->v[j],unit=MAX(1,u->hi);
      if(!u->name) { if(!(fabsf(v)<=1))return 0;continue; }
      if(!(v>=u->lo/unit && v<=u->hi/unit))return 0;
      if((u->fmt=='b' || uf_modes(u->fmt)) && v!=roundf(v*unit)/unit)return 0;
    }
    if(q->kind==F_GRADMAP)q->ink.kind=P_LINEAR,q->ink.g=ID;
    FR(j,2) {
      uintptr_t id=(uintptr_t)(j?q->mask:q->asset);
      if(j && !id)continue;
      if(id>(uintptr_t)n || id>(uintptr_t)count+1 || (j?FA_MASK:fx_assetkind(q))!=(id?a[id-1].kind:0))return 0;
      if(id>(uintptr_t)count)count++;
    }
  }
  if(n!=count)return 0;
  FR(i,n) {
    JAsset *v=a+i;
    if(!j_assetvalid(v->kind,v->w,v->h,v->m))return 0;
    int bytes=(int)fx_assetbytes(v->kind,v->w,v->h);
    if((bytes+J_STRIP-1)/J_STRIP>(int)(strips.n/sizeof(JC))-next)return 0;
    v->p=fx_asset(v->kind,v->w,v->h,v->m);
    if(!v->p)return 0;
    for(int off=0;off<bytes;off+=J_STRIP) {
      JC c=((JC *)strips.p)[next++];
      Rd r={c.p,c.n};
      if(rd32(&r)!=(u32)i+1 || rd32(&r)!=(u32)off)return 0;
      int len=MIN(J_STRIP,bytes-off),got=0;
      u8 *p=z_inflate(c.p+8,c.n-8,1,&got,len);
      if(!p || got!=len)return free(p),0;
      memcpy((u8 *)v->p->p+off,p,len),free(p);
    }
  }
  if(next!=(int)(strips.n/sizeof(JC)))return 0;
  FR(i,t[J_FX].n) {
    if(fx[i].asset)fx[i].asset=a[(uintptr_t)fx[i].asset-1].p;
    if(fx[i].mask)fx[i].mask=a[(uintptr_t)fx[i].mask-1].p;
  }
  return 1;
}
static int j_take(const u8 *d, int n, int restore) {
  if (n < 53 || memcmp(d, "\211PNG\r\n\032\n", 8) || (memcmp(d + 37, "ptMD", 4) && !restore)) return 0;
  Buf list = {0}, masks = {0}, assets={0}, t[J_N] = {0}; struct JMap ids = {0};
  int ok = 0, lost = 0, k = 0, at[4] = {0}, meta = 0, nsel = 0, ntime=0; const u8 *sel = 0, *timing=0; int64_t work = 0;
  for (int i = 37; i < n - 8 && work < 8ll * n; i++) {
    const u8 *p = memchr(d + i, 'p', n - 8 - i); if (!p) break;
    i = (int)(p - d); if (p[1] != 't' || p[2] != 'M') continue;
    Rd r = {d, n, i - 4}; u32 size = rd32b(&r); if (size > (u32)(n - i - 8)) continue;
    r.i = i + 4 + size, work += size; if (crc(p, size + 4) != rd32b(&r)) continue;
    i += size + 11, p += 4;
    if (p[-1] == 'T' && size > 4 && size < 1 << 16) {
      JC c = {p, (int)size}; r.i = (int)(p - d); u32 id = rd32(&r);
      if (!id || ids.n >= MEM_MAX / (int)sizeof(Tile)) break;
      put(&list, &c, sizeof c); if (list.cap < 0) break;
      int *v=j_at(&ids,id);if(!v)break;
      *v=list.n/(int)sizeof c;
    } else if (p[-1]=='L' && size<=1u<<24) timing=p,ntime=size;
    else if (p[-1] == 'S') sel = p, nsel = size;
    else if(p[-1]=='A' && size>8 && size<J_STRIP*2)put(&assets,&(JC){p,(int)size},sizeof(JC));
    else if (p[-1] == 'M' && size > 8 && size < J_STRIP * 2 && masks.n < 1 << 21) put(&masks, &(JC){p, (int)size}, sizeof(JC));
    else if (p[-1] == 'D' && !meta) {
      j_clear(t);
      u8 *m = z_inflate(p, size, 0, &k, MEM_MAX / 8); Rd q = {m, k};
      meta = m && rd32(&q) == J_VER && j_rows(&q, t); free(m);
    }
  }
  Doc *doc = (Doc *)t[J_DOC].p; Sym *s = (Sym *)t[J_SYM].p; Layer *l = (Layer *)t[J_LAYER].p; Key *key = (Key *)t[J_KEY].p;
  Cel *c = (Cel *)t[J_CEL].p, **cel = 0; Shape *sh = (Shape *)t[J_SHAPE].p; int nc = t[J_CEL].n, ns = t[J_SYM].n;
  ok = io_ok() && meta && t[J_DOC].n == 1 && z_dim(doc->w, doc->h) && ns && ns <= 16384 && t[J_LAYER].n <= 65536 &&
       (int64_t)nc * ((doc->w / TS + 1) * (doc->h / TS + 1) + 4) * (int)sizeof(Tile *) < MEM_MAX / 4;
#define J_SUM(id, part, cnt, whole) FR(i,t[id].n) { int v=(part)[i].whole; if(v<0 || v>t[id+1].n-at[cnt]){ok=0;break;}at[cnt]+=v; }
  if (ok) { J_SUM(J_SYM, s, 0, nl) J_SUM(J_LAYER, l, 1, nk) }
  if (ok) { J_SUM(J_CEL, c, 2, ns) J_SUM(J_SHAPE, sh, 3, nn) }
#undef J_SUM
  Adjust *fx=(Adjust *)t[J_FX].p;
  if(ok) {
    int n=0;
    FR(i,t[J_LAYER].n)n+=l[i].nfx;
    ok=n==t[J_FX].n && j_fxload(t,assets);
  }
  for (int i = 0, o = 0; ok && i < ns; o += s[i++].nl) {
    int max = 0; ok = s[i].nl > 0;
    for (int j = s[i].nl - 1; ok && j >= 0; j--) {
      Layer a = l[o + j]; ok = a.depth <= max && a.depth <= 32 && !(a.kind == L_FOLDER && a.nk);
      max = a.depth + (a.kind == L_FOLDER);
    }
  }
  for (int i = 0, o = 0; ok && i < t[J_LAYER].n; o += l[i++].nk) FR(j, l[i].nk) {
    Key *q = key + o + j; uintptr_t id = (uintptr_t)q->c;
    if (!id || id > (uintptr_t)nc || (j && q[-1].f >= q->f) || (l[i].kind == L_RASTER && c[id - 1].ns)) { ok = 0; break; }
    q->alpha = MAX(0, q->alpha), q->spin = CL(q->spin, -1000, 1000);
  }
  if (ok) FR(i, t[J_SHAPE].n) {
    Shape *a = sh + i;
    if (a->text && a->kind!=S_TEXT) free(a->text),a->text=0;
    if ((a->kind == S_SYM && (!a->sym || a->sym >= ns)) || (a->kind == S_PATH && !a->nn)) { ok = 0; break; }
    a->alpha = MAX(0, a->alpha), a->width = MAX(0, a->width), a->size = MAX(0, a->size), a->blur = MAX(0, a->blur), a->glow = MAX(0, a->glow), a->shadow = MAX(0, a->shadow);
  }
  if (ok) {
    doc_begin(doc->w,doc->h);
    free(D.s),D.s=s,D.ns=0,t[J_SYM].p=0,D.fps=CL(doc->fps,.01f,1000),D.bg=doc->bg;
    cel=calloc(nc+1,sizeof *cel);
    Node *nodes=(Node *)t[J_NODE].p;
    if(!cel || !io_ok())goto failed;
    FR(i,nc) {
      Cel *q=cel[i]=cel_new();if(!q)goto failed;
      int n=c[i].ns;if(!n)continue;
      q->s=r_dup(sh,sizeof *sh*n);if(!q->s)goto failed;
      q->ns=n;
      FR(j,n)sh[j].text=0,sh[j].curve=0;
      sh+=n;
      FR(j,n)if(q->s[j].nn) {
        q->s[j].n=r_dup(nodes,sizeof *nodes*q->s[j].nn);
        if(!q->s[j].n)goto failed;
        nodes+=q->s[j].nn;
      }
    }
    FR(i,ns) {
      Sym *q=D.s+i;
      int n=q->nl;
      q->nf=MAX(1,q->nf),q->nl=0,q->l=calloc(n,sizeof *l);
      if(!q->l)goto failed;
      D.ns++;
      FR(j,n) {
        Layer *y=q->l+j; *y=*l++,q->nl++;
        uintptr_t id=(uintptr_t)y->path.c;
        y->path=(Key){.m=ID,.alpha=1};
        int nk=y->nk;
        y->nk=0;
        if(id) {
          if(id>(uintptr_t)nc || y->kind==L_FOLDER || y->pfeather<0)goto failed;
          y->path.c=cel_ref(cel[id-1]);
          if(!y->path.c)goto failed;
          FR(o,y->path.c->ns)if(y->path.c->s[o].kind!=S_PATH)goto failed;
        }
        y->k=r_dup(key,sizeof *key*nk);
        if(nk && !y->k)goto failed;
        if(nk)key+=nk;
        FR(o,nk) {
          Key *v=y->k+o;
          v->c=cel_ref(cel[(uintptr_t)v->c-1]),y->nk++,q->nf=MAX(q->nf,v->f+1);
        }
        if(y->nfx) {
          y->fx=fx_dup(fx,y->nfx);
          if(!y->fx)goto failed;
          fx+=y->nfx;
        }
      }
    }
    if(at[0]!=t[J_LAYER].n || t[J_EFFECT].n!=t[J_STYLE].n*LS_N)goto failed;
    JStyle *styles=(JStyle *)t[J_STYLE].p;
    for(int i=0,k=0,base=0;i<t[J_STYLE].n;i++) {
      int at=styles[i].layer;
      if(at>=t[J_LAYER].n || (i && at<=styles[i-1].layer))goto failed;
      while(at>=base+s[k].nl)base+=s[k++].nl;
      memcpy(styles[i].s.e,(LayerEffect *)t[J_EFFECT].p+i*LS_N,sizeof styles[i].s.e);
      ls_set(s[k].l+(at-base),&styles[i].s);
      if(!s[k].l[at-base].style)goto failed;
    }
    int *cost=calloc(ns,sizeof *cost);
    if(!cost)goto failed;
    FR(i,ns)if(!j_graph(i,0,cost)){ok=0;break;}
    free(cost);
    if (ok) FR(i, t[J_REF].n) {
      JRef r = ((JRef *)t[J_REF].p)[i]; int x = r.at & 65535, y = r.at >> 16;
      if ((u32)r.cel >= (u32)nc || x >= TW || y < 0 || y >= TH || cel[r.cel]->t[y * TW + x]) { ok = 0; break; }
      JC *q = r.tile && (k = j_get(&ids,r.tile)) ? (JC *)list.p + k - 1 : 0; Tile **p = cel[r.cel]->t + y * TW + x;
      if (q && q->t) *p = r_ref(q->t);
      else if (q && q->n && !j_full() && j_dec(tile_own(cel[r.cel], x, y), q->p, q->n)) q->t = *p;
      else { lost++; if (q) q->n = 0; }
    }
    D.cur = CL(doc->cur, 0, ns - 1), D.lay = CL(doc->lay, 0, CS.nl - 1), D.f = CL(doc->f, 0, CS.nf - 1);
    if (ok) FR(live, 2) FR(i, nc) {
      int in = 0; FR(j, cel[i]->ns) in |= cel[i]->s[j].kind == S_SYM;
      if (cel[i]->ns && in == live) vec_cache(cel[i]);
    }
    ok=ok && io_ok();
    u8 *m = sel && ok ? z_inflate(sel, nsel, 0, &k, D.w * D.h) : 0; if (m && k == D.w * D.h) D.sel = r_mask(m); free(m);
    if (ok && masks.n) {
      int nl = t[J_LAYER].n, size = D.w * D.h, bytes = 0, idx = 0;
      u8 ***where = calloc(nl + 1, sizeof *where); int *seen = calloc(nl + 1, sizeof *seen);
      if(!where || !seen){free(where);free(seen);goto failed;}
      where[0] = &D.sel;
      FR(i, ns) FR(j, D.s[i].nl) where[++idx] = &D.s[i].l[j].mask;
      FR(i, (int)(masks.n / sizeof(JC))) {
        JC *v = ((JC *)masks.p) + i; Rd h = {v->p, v->n}; int id = (int)rd32(&h), off = (int)rd32(&h);
        if (id == -1) id = 0;
        if ((unsigned)id > (unsigned)idx || off < 0 || off >= size || off != seen[id] || (!off && *where[id])) { lost++; continue; }
        if (!off) { if (size>MEM_MAX/2-bytes || !(*where[id]=r_mask(0))) {ok=io_limit();break;}bytes+=size; }
        int w = MIN(size - off, J_STRIP);
        u8 *m = z_inflate(v->p + 8, v->n - 8, 1, &k, w);
        if (m && k == w) memcpy(*where[id] + off, m, w), seen[id] += w; else lost++;
        free(m);
      }
      for (int i = 0; i <= idx; i++) if (seen[i] && seen[i] != size) lost++;
      free(where), free(seen);
    }
    if (ok && timing) {
      if (timeline_valid(timing,ntime) && (D.timing=malloc(sizeof(TimelineMeta)+ntime))) {
        D.timing->rc=1,D.timing->n=ntime;
        memcpy(D.timing->data,timing,ntime);
      } else lost++;
    }
    goto finish;
failed:
    ok=0;
finish:
    if(cel)FR(i,nc)cel_free(cel[i]);
    ok=ok && io_ok();
    doc_end(ok);ok=ok && io_ok();
    if (ok && restore && t[J_APP].n) memcpy(A.file, ((App *)t[J_APP].p)->file, sizeof A.file);
    if (ok && (j_lost = lost)) toast("Damaged project. Some tiles are missing");
  }
  j_clear(t);
  return free(assets.p),free(masks.p), free(list.p), free(ids.s), free(cel), ok;
}
static int j_ptm_load(const char *name, const u8 *d, int n) { return (void)name, j_take(d, n, 0); }
static int autosave_load(const u8 *d, int n) {
  if (!j_take(d, n, 1)) return toast("Could not restore the previous canvas"), 0;
  j_saved = D.rev; if (!j_lost) toast("Restored your last session. Undo for an empty canvas");
  return j_lost = 0, 1;
}
static void j_store(void) {
  if (j_error || !j_old.b.p) return toast("Recovery copy failed. Save your project");
  j_saved = j_old.d.rev, tb_store(j_old.b.p,j_old.b.n);
}
static void autosave(double now) {
  static double last, edit, save; static u32 seen; static int budget = 4 * J_COST; double dt = now - last; last = now;
  if (seen != D.rev) seen = D.rev, edit = now;
  if (r_op.k || F.down || F.live || ui.grab || A.play) return;
  if (j_new.b.p) { budget = CL(dt < 20 ? budget + J_COST : budget / 2, 2 * J_COST, 16 * J_COST); if (!j_step(budget)) j_store(); return; }
  if (j_saved == seen || (save && now - save < 5000) || (now - edit < 2000 && now - save < 30000)) return;
  save = now; if (!j_begin(1)) toast("Recovery copy failed. Save your project");
}

static const char *const j_svg[] = {"src-over","multiply","screen","overlay","plus","color-burn","hard-light","darken","lighten","difference","hard-light","soft-light","hue","saturation","color","color-dodge","color-burn","exclusion","subtract","divide","luminosity","vivid-light","pin-light","hard-mix","darker-color","lighter-color","pass-through"};
static const char *const j_kra[] = {"normal","multiply","screen","overlay","linear_dodge","linear_burn","linear light","darken","lighten","diff","hard_light","soft_light","hue","saturation","color","dodge","burn","exclusion","subtract","divide","luminize","vivid_light","pin_light","hard_mix_photoshop","darker color","lighter color","pass"};
static void j_reverse(void) { FR(i, CS.nl / 2) { Layer *p = CS.l + i, *q = CS.l + CS.nl - i - 1, t = *p; *p = *q, *q = t; } }
static void j_escape(Buf *b, const char *s) {
  for (; *s; s++) switch (*s) {
    case '&': put(b, "&amp;", 5); break;
    case '<': put(b, "&lt;", 4); break;
    case '>': put(b, "&gt;", 4); break;
    case '"': put(b, "&quot;", 6); break;
    case '\n': put(b,"&#10;",5); break;
    default: if ((u8)*s >= 32) put8(b, *s);
  }
}
static double j_num(const char *p, const char *tag, double def) {
  char s[64], *e; if (!p || !xml_attr(p, tag, s, sizeof s)) return def;
  double v = strtod(s, &e); return e != s && fabs(v) <= 1e7 ? v : def;
}
static int j_eq(const char *p, const char *tag, const char *v) { char s[64]; return xml_attr(p, tag, s, sizeof s) && !strcmp(s, v); }
static int j_tag(const char *p, const char *s) { int n = strlen(s); return !strncmp(p, s, n) && strchr(" \r\n\t/>", p[n]); }
static int j_mode(const char *name, int kra) {
  if (!strncmp(name, "svg:", 4)) name += 4;
  if (!strcmp(name, "linear_dodge") || !strcmp(name, "addition")) return B_LUMI;
  if (!strcmp(name, "linear_burn")) return B_SHADE;
  if (!strcmp(name, "linear_light")) return B_LUMISHADE;
  for (int i = B_N - 1; i > 0; i--) if (!strcmp(name, (kra ? j_kra : j_svg)[i])) return i;
  return !strcmp(name, "add") || !strcmp(name, "linear dodge") ? B_LUMI : !strcmp(name, "burn") ? B_SHADE : 0;
}
static int j_png(Zip *z, const char *file, Img m) {
  Buf b = {0}; if (!m.p) return 0;
  png_write(&b, &m), free(m.p);
  if (b.cap >= 0 && b.n) zip_add(z, file, b.p, b.n, 1);
  return free(b.p), b.cap >= 0 && b.n && z->b.cap >= 0;
}
static int j_preview(Zip *z, const char *name) {
  if (!j_png(z, "mergedimage.png", i2_flat())) return 0;
  float k = MIN(1, 256.f / MAX(D.w, D.h)); Surf s = r_surf(MAX(1,(int)(D.w*k+.5f)),MAX(1,(int)(D.h*k+.5f))); if (!s.p) return 0;
  FR(i, s.w * s.h) s.p[i] = premul(D.bg);
  render_sym(D.cur, D.f, (M){(float)s.w / D.w, 0, 0, (float)s.h / D.h, 0, 0}, 1, &s);
  FR(i, s.w * s.h) s.p[i] = unpremul(s.p[i]);
  return j_png(z, name, (Img){s.p, s.w, s.h});
}
#include "exportfx.h"
static int j_ora_save(Buf *b) {
  if(j_groups())return j_effects(b,j_ora_save,0);
  Zip z = {0}; Buf a = {0}; int depth = 0, ok = 1;
  zip_add(&z, "mimetype", "image/openraster", 16, 1);
  putfmt(&a, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<image version=\"0.0.6\" w=\"%d\" h=\"%d\" xmlns:pt=\"urn:click.thunk.paint\"><stack>\n", D.w, D.h);
  for (int i = CS.nl - 1; ok && i >= J_LO; i--) {
    const Layer *l = J_LAY(i); int dir = l->kind == L_FOLDER;
    while (depth > l->depth) put(&a, "</stack>\n", 9), depth--;
    putfmt(&a, "<%s name=\"", dir ? "stack" : "layer"), j_escape(&a, l->name);
    putfmt(&a, "\" opacity=\"%.6f\" visibility=\"%s\" composite-op=\"svg:%s\"", l->op / 255., l->vis ? "visible" : "hidden", j_svg[l->blend==B_PASS?0:l->blend]);
    if (l->lock) putfmt(&a, " edit-locked=\"true\"");
    if (l->alock) putfmt(&a, " pt:alpha-locked=\"1\"");
    if (l->clip) putfmt(&a, " pt:clip=\"1\"");
    if (l->blend == B_LUMISHADE || l->blend == B_SHADE || l->blend >= B_SUB) putfmt(&a, " pt:blend=\"%d\"", l->blend);
    if (i == D.lay) putfmt(&a, " selected=\"true\"");
    if (dir) putfmt(&a, " isolation=\"%s\" pt:open=\"%d\">\n", l->blend == B_PASS ? "auto" : "isolate", l->open), depth++;
    else {
      int x, y; Img m = j_img(i, D.f, &x, &y); char path[40]; snprintf(path, sizeof path, "data/layer%04d.png", i + 1);
      putfmt(&a, " x=\"%d\" y=\"%d\" src=\"%s\"/>\n", x, y, path), ok = j_png(&z, path, m);
    }
  }
  while (depth-- >= 0) put(&a, "</stack>\n", 9);
  put(&a, "</image>\n", 9);
  if (ok && a.cap >= 0) zip_add(&z, "stack.xml", a.p, a.n, 0), ok = j_preview(&z, "Thumbnails/thumbnail.png");
  return free(a.p), zip_end(&z), *b = z.b, ok && a.cap >= 0 && b->cap >= 0;
}
static int j_getpng(const u8 *p, int n, const char *path, Img *m) {
  int k = 0; u8 *d = zip_get(p, n, path, &k); int ok = d && png_read(d, k, m); return free(d), ok;
}
static int j_flat(Img *m) {
  if (!m->p) return 0;
  doc_begin(m->w,m->h),D.bg=0;
  Layer *l=lay_new(L_RASTER,"Composite");
  if(l)cel_blit(l->k->c,m,0,0);
  free(m->p),m->p=0,doc_end(!!l);
  if(!l || !io_ok())return 0;
  if (!as_image()) toast("Opened the composite image. Some layer types are unsupported"), j_lost = 1;
  return 1;
}

static int j_lzf(const u8 *in, int n, u8 *out, int len) {
  int i = 0, o = 0;
  while (i < n) {
    int v = in[i++], m = v >> 5;
    if (!m) {
      m = v + 1; if (i + m > n || o + m > len) return 0;
      memcpy(out + o, in + i, m), i += m;
    } else {
      if (m == 7 && i < n) m += in[i++];
      if (i >= n || o + (m += 2) > len) return 0;
      int j = o - 1 - ((v & 31) << 8) - in[i++]; if (j < 0) return 0;
      FR(k, m) out[o + k] = out[j + k];
    }
    o += m;
  }
  return o == len;
}
enum { J_HALF=1,J_LINEAR=2 };
static int j_curve(const u8 *p,int n,int fallback) {
  if (!p || n<132) return fallback;
  u32 count=i2_word(p+128,4,1);
  for (int i=132;i<=n-12 && count;i+=12,count--) {
    if (memcmp(p+i,"rTRC",4) && memcmp(p+i,"kTRC",4)) continue;
    int j=i2_word(p+i+4,4,1),size=i2_word(p+i+8,4,1);
    if (j<0 || size<12 || j>n-size) break;
    if (!memcmp(p+j,"curv",4)) {
      u32 k=i2_word(p+j+8,4,1);return !k || (k==1 && size>=14 && i2_word(p+j+12,2,1)==256);
    }
    if (!memcmp(p+j,"para",4) && size>=16) return !i2_word(p+j+8,2,1) && i2_word(p+j+12,4,1)==65536;
  }
  return fallback;
}
static int j_val(const u8 *p, int step, int bytes, int flags, int color) {
  int linear=color && (flags&J_LINEAR);
  if (bytes==1) return linear?i2_s8(*p/255.f):*p;
  if (bytes==2 && !(flags&J_HALF)) {
    int v=*p+p[step]*256;
    return linear?i2_s8(v/65535.f):(v+128)/257;
  }
  float x;
  if (bytes == 2) x = i2_half(*p | p[step]<<8);
  else { u32 v=RGBA(*p,p[step],p[step*2],p[step*3]); memcpy(&x,&v,4); }
  return linear ? i2_s8(x) : !(x>0) ? 0 : x>=1 ? 255 : (int)(x*255+.5f);
}
static u32 j_pixel(const u8 *p, int step, int ch, int bytes, int flags) {
  if (ch == 4 && bytes == 1 && !flags) return RGBA(p[step * 2], p[step], p[0], p[step * 3]);
  int v[5] = {0}; FR(i, ch) v[i] = j_val(p + i * step * bytes, step, bytes, flags, i+1<ch && ch<5);
  if (ch == 1) return RGBA(0, 0, 0, v[0]);
  if (ch == 2) return RGBA(v[0], v[0], v[0], v[1]);
  if (ch == 5) { FR(i, 3) v[i] = ((255 - v[i]) * (255 - v[3]) + 127) / 255; return RGBA(v[0], v[1], v[2], v[4]); }
  return bytes == 4 || (flags&J_HALF) ? RGBA(v[0], v[1], v[2], v[3]) : RGBA(v[2], v[1], v[0], v[3]);
}
static int j_int(const char **s) {
  char *e; long n = strtol(*s, &e, 10); if (e == *s || n > 10000000 || n < -10000000) return -10000001;
  *s = e; return n;
}
static int j_tiles(Cel *c, int X, int Y, int ch, int flags, const u8 *data, int n, const u8 *back, int nb) {
  const char *s = (const char *)data, *end = s + n, *head = "VERSION 2\nTILEWIDTH 64\nTILEHEIGHT 64\nPIXELSIZE ";
  int bytes = ch, v2 = !strncmp(s, head, strlen(head));
  if (v2) {
    s += strlen(head), bytes = j_int(&s);
    if (strncmp(s, "\nDATA ", 6)) return 0;
    s += 6;
  }
  if (bytes < 1 || bytes > 16) return 0;
  int count = j_int(&s), b = bytes / ch, size = TS * TS * bytes;
  if (count < 0 || count > 65536 || *s != '\n' || b * ch != bytes || (b != 1 && b != 2 && b != 4)) return 0;
  s++;
  u32 bg = back && nb >= bytes ? premul(j_pixel(back, 1, ch, b, flags)) : 0;
  if (bg) {
    if (c) { FR(y, TH) FR(x, TW) { u32 *row = tile_own(c, x, y);if(!row)return 0; FR(j, MIN(TS, D.h - TS * y)) FR(i, MIN(TS, D.w - TS * x)) row[j * TS + i] = bg; } }
    else memset(D.sel, bg >> 24, D.w * D.h);
  }
  FR(t, count) {
    if (s >= end || j_full()) return 0;
    int x = j_int(&s) + X; if (*s++ != ',') return 0;
    int y = j_int(&s) + Y, k = size, step = 1;
    if (v2) { if (strncmp(s, ",LZF,", 5)) return 0; s += 5, k = j_int(&s); if (*s++ != '\n') return 0; }
    else { if (strncmp(s, ",64,64\n", 7)) return 0; s += 7; }
    if (k < 1 || k > end - s) return 0;
    const u8 *p = (const u8 *)s; s += k;
    R r = isect(CANVAS, (R){x, y, x + TS, y + TS}); if (empty(r)) continue;
    u8 buf[TS * TS * 16];
    if (v2 && *p) {
      if (*p != 1 || !j_lzf(p + 1, k - 1, buf, size)) return 0;
      p = buf, step = TS * TS;
    } else { if (k != size + v2) return 0; p += v2; }
    for (int j = r.y0; j < r.y1; j++) {
      u32 *q = 0;
      for (int i = r.x0; i < r.x1; i++) {
        int ix = (j - y) * TS + (i - x); u32 v = j_pixel(p + ix * (step > 1 ? 1 : bytes), step, ch, b, flags);
        if (!c) { D.sel[j * D.w + i] = v >> 24; continue; }
        if (i % TS == 0) q = 0;
        if (bg || v >> 24) { if(!q) {q=tile_own(c,i/TS,j/TS);if(!q)return 0;q+=j%TS*TS;} q[i%TS] = premul(v); }
      }
    }
  }
  return 1;
}
static Key *j_key(Layer *l, int f) {
  if (!l || !l->nk || !io_ok() || f < 0 || f > 1000000 || l->nk > 65535 || (u64)TW * TH * (l->nk + 1) * sizeof(Tile *) > MEM_MAX / 4) return 0;
  CS.nf = MAX(CS.nf, f + 1); if (f == 0) return l->k;
  if (l->k[l->nk - 1].f >= f) return 0;
  if(!GROW(l->k,l->nk))return 0;
  Key *q=l->k+l->nk;
  *q=(Key){.f=f,.c=cel_new(),.m=ID,.alpha=1};
  if(!q->c)return 0;
  return l->nk++,q;
}
static int j_kdata(const u8 *d, int n, const char *root, const char *file, Cel *c, int x, int y, int ch, int flags) {
  char path[512]; int k = 0, l = 0; snprintf(path, sizeof path, "%s/layers/%s", root, file);
  u8 *p = zip_get(d, n, path, &k); if (!p) return 0;
  snprintf(path, sizeof path, "%s/layers/%s.defaultpixel", root, file); u8 *def = zip_get(d, n, path, &l);
  int ok = j_tiles(c, x, y, ch, flags, p, k, def, l);
  return free(p), free(def), ok;
}
static int j_klayer(const u8 *d, int n, const char *root, const char *s, Layer *l, const char *file, int x, int y) {
  char mode[32] = "RGBA", keys[128], path[512]; xml_attr(s, "colorspacename", mode, sizeof mode);
  int ch = !strncmp(mode, "GRAY", 4) ? 2 : !strncmp(mode, "CMYK", 4) ? 5 : !strncmp(mode, "RGB", 3) ? 4 : 0;
  if (!ch) return 0;
  int flags=strstr(mode,"F16")?J_HALF:0;
  if (ch<5 && (flags || strstr(mode,"16") || strstr(mode,"32"))) {
    int size=0; snprintf(path,sizeof path,"%s/layers/%s.icc",root,file);
    u8 *icc=zip_get(d,n,path,&size);
    if (j_curve(icc,size,flags || !!strstr(mode,"F32"))) flags|=J_LINEAR;
    free(icc);
  }
  if (!xml_attr(s, "keyframes", keys, sizeof keys)) return j_kdata(d, n, root, file, l->k->c, x, y, ch, flags);
  snprintf(path, sizeof path, "%s/layers/%s", root, keys);
  char *xml = (char *)zip_get(d, n, path, 0), *p = xml; int ok = 1, count = 0;
  while (ok && p && (p = strstr(p, "<channel "))) {
    char *end = strstr(p, "</channel>"); if (!end) break;
    if (!j_eq(p, "name", "content")) { p = end; continue; }
    *end = 0;
    while (ok && (p = strstr(p, "<keyframe "))) {
      char leaf[128]; Key *q = j_key(l, j_num(p, "time", 0)); char *offset = strstr(p, "<offset "), *e = strstr(p, "</keyframe>");
      int ox=x,oy=y; if (e && offset && offset < e) ox = j_num(offset, "x", 0), oy = j_num(offset, "y", 0);
      ok = q && xml_attr(p, "frame", leaf, sizeof leaf) && j_kdata(d, n, root, leaf, q->c, ox, oy, ch, flags);
      p++, count++;
    }
    break;
  }
  return free(xml), count ? ok : j_kdata(d, n, root, file, l->k->c, x, y, ch, flags);
}
static int j_un64(const char *s, int n, u8 *d, int cap) {
  u32 val = 0; int bits = 0, k = 0;
  FR(i, n) {
    int a = (u8)s[i], x = a >= 'A' && a <= 'Z' ? a - 'A' : a >= 'a' && a <= 'z' ? a - 'a' + 26 : a >= '0' && a <= '9' ? a - '0' + 52 : a == '+' ? 62 : a == '/' ? 63 : -1;
    if (x < 0) { if (a == '=') break; continue; }
    val = val << 6 | x, bits += 6;
    if (bits >= 8) { if (k >= cap) return 0; bits -= 8, d[k++] = val >> bits; }
  }
  return k;
}
static int j_reduce(void) {
  if (D.fps<=120 || CS.nf<2) return 1;
  int *map=calloc(CS.nf,sizeof *map); if (!map) return 0;
  FR(i,CS.nl) FR(j,CS.l[i].nk) map[CS.l[i].k[j].f]=1;
  int count=1,prev=0,ok=1; Buf b={0};
  FR(f,CS.nf) {
    if (f && map[f]) put32(&b,f-prev),put32(&b,D.fps),count++,prev=f;
    map[f]=count-1;
  }
  if (count<CS.nf) {
    put32(&b,CS.nf-prev),put32(&b,D.fps),D.f=map[D.f];
    FR(i,CS.nl) FR(j,CS.l[i].nk) { Key *k=CS.l[i].k+j; k->f=map[k->f]; }
    ok=v_sync(0,map,count,b,(Buf){0},(Buf){0},0);
  }
  return free(map),free(b.p),ok;
}
static int j_ksvg(const u8 *,int,const char *,const char *,int,int);
static int j_kpath(Zip *,const Layer *,int);
static int j_clones(const char **tags) {
  FR(i,CS.nl) if (j_eq(tags[i],"nodetype","clonelayer")) {
    char id[128]; int uuid=xml_attr(tags[i],"clonefromuuid",id,sizeof id);
    if (!uuid && !xml_attr(tags[i],"clonefrom",id,sizeof id)) return 0;
    int at=0; while (at<CS.nl && !j_eq(tags[at],uuid?"uuid":"name",id)) at++;
    if (at==CS.nl || j_eq(tags[at],"nodetype","clonelayer") || CS.l[at].kind==L_FOLDER) return 0;
    Layer *l=CS.l+i,*source=CS.l+at; l->kind=source->kind;
    int x=j_num(tags[i],"x",0),y=j_num(tags[i],"y",0);
    FR(j,source->nk) {
      Key *s=source->k+j,*q=j_key(l,s->f); if (!q) return 0;
      cel_free(q->c),*q=*s,q->c=cel_ref(s->c),q->m.e+=x,q->m.f+=y;
    }
  }
  return 1;
}
typedef struct { int layer,next; char id[36]; } JLook;
static int j_styles(const u8 *,int,const char *,Buf);
static int j_archive(const char *name, const u8 *d, int n) {
  if (n < 30 || memcmp(d, "PK\3\4", 4)) return 0;
  char *xml = (char *)zip_get(d, n, "stack.xml", 0); int kr = !xml;
  if (kr) xml = (char *)zip_get(d, n, "maindoc.xml", 0);
  if (!xml) return 0;
  char *p = strstr(xml, kr ? "<IMAGE" : "<image"), root[192] = {0}; int w = j_num(p, kr ? "width" : "w", 0), h = j_num(p, kr ? "height" : "h", 0);
  int ok = 0, depth = -1, chosen = -1, inmask = 0, owner[33] = {0}; Img m = {0}; u32 bg = 0;
  if (as_image() && j_getpng(d, n, "mergedimage.png", &m)) return free(xml), img_place(name, &m);
  if (!z_dim(w, h)) goto flat;
  doc_begin(w,h);if(!D.s){doc_end(0);goto flat;}
  Buf styles={0},tags={0}; int clones=kr && strstr(p,"clonelayer"); ok=1;
  if (kr) {
    xml_attr(p, "name", root, sizeof root);
    char *a = strstr(p, "<animation>"), *pr = strstr(p, "<ProjectionBackgroundColor"); u8 raw[16]; char s[48];
    if (pr && xml_attr(pr, "ColorData", s, sizeof s)) {
      int k = j_un64(s, strlen(s), raw, sizeof raw);
      int flags=xml_attr(p,"colorspacename",s,sizeof s) && strstr(s,"F16")?J_HALF:0;
      if (xml_attr(p,"profile",s,sizeof s)?strstr(s,"-g10") || strstr(s,"linear"):flags || k==16) flags|=J_LINEAR;
      if (k == 4 || k == 8 || k == 16) bg = j_pixel(raw,1,4,k/4,flags);
      if (!(bg >> 24)) bg = 0;
    }
    if (a) {
      float fps = j_num(strstr(a, "<framerate"), "value", 24); int span = j_num(strstr(a, "<range"), "to", 0);
      D.fps = CL(fps, 1, 1000);
      if (strstr(p,"keyframes=")) CS.nf=CL(span+1,1,1000000), D.f=j_num(strstr(a,"<currentTime"),"value",0);
    }
  }
  while (ok && (p = strchr(p + 1, '<'))) {
    if (j_tag(p, kr ? "</layers" : "</stack") || (kr && j_tag(p, "</LAYERS"))) { if (--depth < 0) break; continue; }
    int group = j_tag(p, kr ? "<layers" : "<stack") || (kr && j_tag(p, "<LAYERS"));
    if (group && (kr || depth < 0)) { char *e = strchr(p, '>'); if (e && e[-1] != '/') depth++; continue; }
    if (kr && j_tag(p, "<masks")) { inmask = 1; continue; }
    if (kr && j_tag(p, "</masks")) { inmask = 0; continue; }
    if (kr && j_tag(p, "<mask")) {
      int dep = depth - !inmask;
      int sel = j_eq(p, "nodetype", "selectionmask");
      if ((sel && !D.sel) || (j_eq(p, "nodetype", "transparencymask") && dep >= 0 && dep <= 32 && owner[dep])) {
        char file[128], leaf[160]; if (!xml_attr(p, "filename", file, sizeof file)) continue;
        u8 *hold = D.sel; snprintf(leaf, sizeof leaf, "%s.pixelselection", file), D.sel = r_mask(0);
        if (!D.sel || !j_kdata(d,n,root,leaf,0,j_num(p,"x",0),j_num(p,"y",0),1,0)) r_unmask(D.sel), D.sel = hold, ok = sel;
        else if (!sel) { Layer *l = CS.l + owner[dep] - 1; r_unmask(l->mask), l->mask = D.sel, D.sel = hold, l->mhide = j_eq(p, "visible", "0"); }
      } else if (j_eq(p, "visible", "1") && !sel) ok = 0;
      continue;
    }
    if (!group && !j_tag(p, "<layer")) continue;
    if (depth < 0 || depth > 32 || j_full() || (u64)(CS.nl + 1) * TW * TH * sizeof(Tile *) > MEM_MAX / 4) { ok = 0; break; }
    int shape=kr && j_eq(p,"nodetype","shapelayer"),clone=clones && j_eq(p,"nodetype","clonelayer");
    if (kr) {
      if (clones) put(&tags,&p,sizeof p);
      group = j_eq(p, "nodetype", "grouplayer");
      if (!group && !shape && !clone && !j_eq(p, "nodetype", "paintlayer") && !j_eq(p, "layertype", "paintlayer")) { ok = 0; break; }
    }
    char text[128] = "Layer", mode[64] = {0}, file[256]; xml_attr(p, "name", text, sizeof text), xml_attr(p, kr ? "compositeop" : "composite-op", mode, sizeof mode);
    int md = j_num(p, "pt:blend", j_mode(mode, kr)), op = kr ? j_num(p, "opacity", 255) : CL(j_num(p, "opacity", 1), 0, 1) * 255 + .5;
    Layer *l = j_lay(group ? L_FOLDER : shape ? L_VECTOR : L_RASTER, text, depth, CL(md, 0, B_N - 1), op, kr ? j_num(p, "visible", 1) : !j_eq(p, "visibility", "hidden"));
    if(!l){ok=0;break;}
    if (group && (j_eq(p, "passthrough", "1") || j_eq(p, "isolation", "auto"))) l->blend = B_PASS;
    l->lock = j_eq(p, "edit-locked", "true") || j_eq(p, "locked", "1"), l->clip = j_eq(p, "pt:clip", "1") || j_eq(p, "channelflags", "1110");
    l->alock = j_eq(p, "pt:alpha-locked", "1") || j_eq(p, "channellockflags", "1110"), l->open = !j_eq(p, "pt:open", "0") && !j_eq(p, "collapsed", "1");
    if (kr && xml_attr(p,"layerstyle",file,sizeof file)) {
      const char *id=file+(*file=='{');
      if (strlen(id)>=36) {
        JLook ref={CS.nl-1}; memcpy(ref.id,id,36); put(&styles,&ref,sizeof ref);
        if (styles.cap<0) { ok=0; break; }
      }
    }
    owner[depth] = CS.nl; if (j_eq(p, "selected", "true")) chosen = CS.nl;
    if (group) { char *e = strchr(p, '>'); if (!kr && e && e[-1] != '/') depth++; continue; }
    if (clone) continue;
    int x = j_num(p, "x", 0), y = j_num(p, "y", 0);
    ok = xml_attr(p, kr ? "filename" : "src", file, sizeof file);
    if (ok && shape) ok=j_ksvg(d,n,root,file,x,y);
    else if (ok && kr) ok = j_klayer(d, n, root, p, l, file, x, y);
    else if (ok && (ok = j_getpng(d, n, file, &m))) cel_blit(l->k->c, &m, x, y), free(m.p), m.p = 0;
  }
  if (ok && clones) ok=tags.cap>=0 && tags.n==CS.nl*(int)sizeof(char *) && j_clones((const char **)tags.p);
  free(tags.p);
  if (ok && styles.n) ok=j_styles(d,n,root,styles);
  free(styles.p);
  j_reverse(), D.f = CL(D.f, 0, CS.nf - 1), ok = j_finish(ok && j_reduce(),bg,chosen>0?CS.nl+1-chosen:0);
flat:
  free(xml);
  return ok || (j_getpng(d, n, "mergedimage.png", &m) && j_flat(&m));
}

static int j_baked(const Layer *l) {
  return l->mask && !l->mhide && l->style && !l->style->mute && ls_pad(l->style,1);
}
static int j_kout(Zip *z, const char *file, int i, int f, const u8 *mask) {
  int x = 0, y = 0, size = mask ? 1 : 4, count = 0;
  Img m = mask ? (Img){0,D.w,D.h} : i < 0 ? (Img){0} : j_paint(i,f,&x,&y,!j_baked(CS.l+i));
  if (!mask && i >= 0 && !m.p) return 0;
  Buf a = {0}; char path[160];
  putfmt(&a, "VERSION 2\nTILEWIDTH 64\nTILEHEIGHT 64\nPIXELSIZE %d\nDATA 000000\n", size); int at = a.n - 7;
  for (int Y = y & -TS; Y < y + m.h && a.cap >= 0; Y += TS) for (int X = x & -TS; X < x + m.w; X += TS) {
    u8 b[TS*TS*4]; memset(b, 0, TS*TS*size);
    for (int v = MAX(Y,y); v < MIN(Y+TS,y+m.h); v++) for (int u = MAX(X,x); u < MIN(X+TS,x+m.w); u++) {
      int k = (v - y)*m.w + u - x, off = (v - Y)*TS + u - X;
      if (mask) b[off] = mask[k];
      else { u32 c = m.p[k]; b[4*off] = CH(c,2), b[4*off+1] = CH(c,1), b[4*off+2] = c, b[4*off+3] = c >> 24; }
    }
    if (!r_any(b, TS*TS*size)) continue;
    putfmt(&a, "%d,%d,LZF,%d\n", X,Y,1+TS*TS*size), put8(&a,0), put(&a,b,TS*TS*size), count++;
  }
  free(m.p); if (a.cap < 0) return free(a.p), 0;
  FR(j, 6) a.p[at+5-j] = '0' + count % 10, count /= 10;
  snprintf(path, sizeof path, "Paint/layers/%s", file), zip_add(z, path, a.p, a.n, 0), free(a.p);
  u8 bg[4] = {CH(D.bg,2),CH(D.bg,1),D.bg,D.bg>>24};
  if (mask || i >= 0) memset(bg, 0, 4);
  strcat(path, ".defaultpixel"), zip_add(z, path, bg, size, 1);
  return z->b.cap >= 0;
}
static int j_kmask(Zip *z, Buf *xml, int i, const u8 *m, int hide) {
  int sel = i < 0; char file[64]; snprintf(file, sizeof file, "mask%d.pixelselection", i+1);
  putfmt(xml, "<mask name=\"%s\" filename=\"mask%d\" nodetype=\"%smask\" x=\"0\" y=\"0\" visible=\"%d\" locked=\"0\" active=\"1\"/>\n", sel ? "Selection" : "Mask", i+1, sel ? "selection" : "transparency", !hide);
  return j_kout(z, file, i, 0, m);
}
static int j_clock(int **at) {
  int n=CS.nf;
  if (!v_export(1000000)) return 0;
  if (n<2 || (!v_clock() && D.fps>=1)) return MAX(1,(int)roundf(D.fps));
  int *t=*at=calloc(n+1,sizeof *t); if (!t) return 0;
  double sec=timeline_elapsed(n);
  int hz=1,cap=CL(floor(1000000./sec),1,1000);
  for (int i=0;i<n && hz<cap;i++) {
    VDelay d=v_exact(i);
    u32 q=d.n && d.d ? d.d : 100; q/=v_gcd(q,d.n?d.n:1);
    hz=MIN((u32)cap,hz/v_gcd(hz,q)*q);
  }
  sec=0;
  FR(i,n) { sec+=timeline_seconds(i); t[i+1]=CL(round(sec*hz),t[i]+1,1000001-n+i); }
  return hz;
}
static int j_kra_save(Buf *b) {
  if(j_groups())return j_effects(b,j_kra_save,1);
  int *at=0,hz=j_clock(&at),anchor=-1;
  if (!hz) return 0;
  if (CS.nf>1) FR(i,CS.nl) if (CS.l[i].kind!=L_FOLDER) {
    if (v_next(CS.l+i,0)<CS.nf) { anchor=-1;break; }
    if (anchor<0 || (CS.l[i].kind==L_RASTER && (CS.l[anchor].kind==L_VECTOR || i==D.lay))) anchor=i;
  }
  Zip z = {0}; Buf a = {0}; int depth = 0, ok = 1;
  zip_add(&z, "mimetype", "application/x-krita", 19, 1);
  putfmt(&a, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE DOC PUBLIC '-//KDE//DTD krita 2.0//EN' 'http://www.calligra.org/DTD/krita-2.0.dtd'>\n<DOC xmlns=\"http://www.calligra.org/DTD/krita\" syntaxVersion=\"2.0\" editor=\"Krita\"><IMAGE name=\"Paint\" mime=\"application/x-kra\" width=\"%d\" height=\"%d\" colorspacename=\"RGBA\" x-res=\"96\" y-res=\"96\"><layers>\n", D.w, D.h);
  if (D.sel) ok = j_kmask(&z, &a, -1, D.sel, 0);
  for (int i = CS.nl - 1; ok && i >= J_LO; i--) {
    const Layer *l = J_LAY(i); int dir = l->kind == L_FOLDER, num = i + 2;
    int shape=i!=anchor && l->kind==L_VECTOR && j_kpath(&z,l,num);
    if (z.b.cap<0 || !io_ok()) { ok=0; break; }
    while (depth > l->depth) putfmt(&a, "</layers></layer>\n"), depth--;
    putfmt(&a, "<layer name=\""), j_escape(&a, l->name);
    putfmt(&a, "\" filename=\"layer%d\" nodetype=\"%slayer\" opacity=\"%d\" visible=\"%d\" locked=\"%d\" compositeop=\"%s\" colorspacename=\"RGBA\" channellockflags=\"111%d\" channelflags=\"%s\" x=\"0\" y=\"0\" collapsed=\"%d\"", num, dir ? "group" : shape ? "shape" : "paint",l->op,l->vis,l->lock,j_kra[l->blend == B_PASS ? 0 : l->blend], !l->alock, l->clip ? "1110" : "", !l->open);
    if (l->blend == B_PASS) putfmt(&a, " passthrough=\"1\"");
    if (i == D.lay) putfmt(&a, " selected=\"true\"");
    if (!dir && !shape) {
      Buf seq = {0}; char name[96]; int count = 0;
      for (int f=0; ok && f<CS.nf; f=v_next(l,f)) {
        snprintf(name, sizeof name, count ? "layer%d.f%d" : "layer%d", num, count + 1), count++;
        ok = j_kout(&z, name, i, f, 0);
        if (count == 1) putfmt(&seq, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE keyframes PUBLIC '-//KDE//DTD krita-keyframes 1.0//EN' 'http://www.calligra.org/DTD/krita-keyframes-1.0.dtd'>\n<keyframes xmlns=\"http://www.calligra.org/DTD/krita-keyframes\"><channel name=\"content\">");
        putfmt(&seq, "<keyframe frame=\"%s\" time=\"%d\"><offset x=\"0\" y=\"0\" type=\"point\"/></keyframe>\n", name, at?at[f]:f);
      }
      if (seq.cap<0) ok=0;
      if (ok && (count>1 || (i==anchor && CS.nf>1))) {
        putfmt(&a, " keyframes=\"layer%d.keyframes.xml\" intimeline=\"1\"", num), putfmt(&seq, "</channel></keyframes>");
        snprintf(name, sizeof name, "Paint/layers/layer%d.keyframes.xml", num), zip_add(&z, name, seq.p, seq.n, 0);
      }
      free(seq.p);
    }
    if (!dir && !l->mask) putfmt(&a, "/>\n");
    else {
      putfmt(&a, ">\n");
      putfmt(&a, dir ? "<layers>\n" : "<masks>\n");
      if (l->mask) ok = ok && j_kmask(&z,&a,i,l->mask,l->mhide || j_baked(l));
      if (dir) depth++; else putfmt(&a, "</masks></layer>\n");
    }
  }
  while (depth-- > 0) putfmt(&a, "</layers></layer>\n");
  putfmt(&a, "</layers><ProjectionBackgroundColor ColorData=\"AAAAAA==\"/>\n");
  if (CS.nf > 1) putfmt(&a, "<animation><framerate type=\"value\" value=\"%d\"/><range from=\"0\" type=\"timerange\" to=\"%d\"/><currentTime type=\"value\" value=\"%d\"/></animation>", hz,(at?at[CS.nf]:CS.nf)-1,at?at[D.f]:D.f);
  free(at);
  putfmt(&a, "</IMAGE></DOC>\n");
  if (ok && a.cap >= 0) zip_add(&z, "maindoc.xml", a.p, a.n, 0), ok = j_preview(&z, "preview.png");
  return free(a.p), zip_end(&z), *b = z.b, ok && a.cap >= 0 && b->cap >= 0;
}
static const Fmt project_fmts[] = {
  {"paint", "Paint project", FM_PROJECT | FM_OPEN | FM_SAVE, j_ptm_load, j_ptm_save},
  {"ora", "OpenRaster", FM_PROJECT | FM_OPEN | FM_SAVE, j_archive, j_ora_save},
  {"kra", "Krita", FM_PROJECT | FM_OPEN | FM_SAVE, j_archive, j_kra_save}, {0}};
