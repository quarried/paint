#include <stddef.h>
typedef struct { u16 at; u8 type, n; } Run;
#define L_P(o) {(o) + offsetof(Paint, kind), 'b', 1}, {(o) + offsetof(Paint, c), 'w', 2}, {(o) + offsetof(Paint, g), 'f', 6}, {(o) + offsetof(Paint, n), 'b', 1 + PX}, {(o) + offsetof(Paint, cx), 'w', PX}
#define L_O(T, f) offsetof(T, f)
static const struct { int size, name; const char *mine; Run run[14]; } l_kind[LB_N] = {
  {sizeof(Brush), L_O(Brush, name), "My brushes", {{L_O(Brush, name), 's', 40}, {L_O(Brush, tool), 'b', 1}, {L_O(Brush, tip), 'h', 2}, {L_O(Brush, size), 'f', 10}, {L_O(Brush, psize), 'b', 2}, {L_O(Brush, angle), 'f', 13}, {L_O(Brush, follow), 'b', 5}, {L_O(Brush, tsize), 'f', 2}, {L_O(Brush, pixel), 'b', 1}}},
  {sizeof(Color), L_O(Color, name), "My colours", {{L_O(Color, name), 's', 28}, {L_O(Color, c), 'w', 1}}},
  {sizeof(Grad), L_O(Grad, name), "My gradients", {{L_O(Grad, name), 's', 28}, L_P(L_O(Grad, p))}},
  {sizeof(Grain), L_O(Grain, name), "My textures", {{L_O(Grain, name), 's', 28}, {L_O(Grain, id), 'w', 1}}},
  {sizeof(Style), L_O(Style, name), "My styles", {{L_O(Style, name), 's', 28}, L_P(L_O(Style, fill)), L_P(L_O(Style, line)), {L_O(Style, width), 'f', 5}, {L_O(Style, fxcol), 'w', 1}}},
  {sizeof(Canvas), L_O(Canvas, name), "My canvases", {{L_O(Canvas, name), 's', 40}, {L_O(Canvas, w), 'w', 2}, {L_O(Canvas, fps), 'f', 1}, {L_O(Canvas, bg), 'w', 1}}},
};
enum { L_REC = 24, L_FILE = 1 << 15, L_SETS = 8192, L_TOTAL = 1 << 17, L_COLOURS = 3 << 16 };
static int l_limit(int k) { return k==LB_COLOR?L_COLOURS:L_TOTAL; }
typedef union { Brush b; Color c; Grad g; Grain r; Style s; Canvas v; } Item;
static u8 *l_fav[LB_N];
static int l_rec[LB_N][L_REC], l_nrec[LB_N];
static int l_own[2],l_active[T_ERASER+1];
static void lib_default_brush(int t) {
  if ((u32)t<LEN(b_home)) l_active[t]=b_home[t],A.b[t]=L.brush[b_home[t]],A.b[t].tool=t;
}
static double l_due;

enum { L_ALL = -1, L_FAV = -2, L_USED = -3 };
typedef struct {
  int set, list, n, *id, count, *opt, changed, version, edit, ask, item;
  int prev; float offset[2]; char saved[60],query[60], (*titles)[112]; const char **menu,**groups;
} Browser;
static Browser l_view[LB_N];
static int l_version,l_tiprev,l_colorrev;
static void l_changed(int k) { if (k==LB_BRUSH) l_tiprev++; if (k==LB_COLOR) l_colorrev++; l_view[k].changed = 1, l_due = ui.ms + 650; }
static void l_reset(int k) { l_view[k].changed = 1, u_sc[12+k].off = u_sc[18+k].off = 0; }
static void l_show(int k, int s) {
  Browser *v = l_view + k;
  if (s==L_FAV && (v->set!=L_FAV || *v->query)) {
    v->prev=v->set==L_FAV?L_ALL:v->set;
    memcpy(v->saved,v->query,sizeof v->query);
    FR(i,2) v->offset[i]=u_sc[12+k+6*i].off;
  }
  v->set = s, v->ask = *v->query = 0, l_reset(k);
  if (k == LB_COLOR && s >= 0) color_set = s,u_sc[24].off=0;
}
static void *l_data(int k) {
  void *p[]={L.brush,L.color,L.grad,L.grain,L.style,L.canvas}; return p[k];
}
static void *l_at(int k, int i) { return (char *)l_data(k) + (size_t)i * l_kind[k].size; }
static char *l_name(int k, int i) { return (char *)l_at(k, i) + l_kind[k].name; }
static u16 *l_owner[LB_N];
static int l_setof(int k,int i) { return i>=0 && i<L.n[k] ? l_owner[k][i] : -1; }
static int l_resize(int k,int cap) {
  void *p=l_data(k);
  if (!resize_array(l_fav+k,cap,1) || !resize_array(l_owner+k,cap,sizeof(u16)) || !resize_array(&p,cap,l_kind[k].size)) return 0;
  switch (k) {
    case LB_BRUSH:L.brush=p; break; case LB_COLOR:L.color=p; break; case LB_GRAD:L.grad=p; break;
    case LB_GRAIN:L.grain=p; break; case LB_STYLE:L.style=p; break; case LB_CANVAS:L.canvas=p; break;
  }
  return 1;
}
static int set_new(int kind, const char *group, const char *name, int user) {
  int cap=b_next(L.ns);
  if (L.ns>=L_SETS || (cap && !resize_array(&L.set,cap,sizeof *L.set))) return io_limit(),-1;
  l_version++; Set *s = L.set + L.ns; *s = (Set){.kind = (u8)kind, .user = (u8)user, .first = L.n[kind]};
  return snprintf(s->name, sizeof s->name, "%s", name), snprintf(s->group, sizeof s->group, "%s", group), L.ns++;
}
static int l_cap(int n) { int c = 16; while (c < n) c *= 2; return c; }
static int l_splice(int s, int at, int d) {
  if ((u32)s>=L.ns) return 0;
  int k=L.set[s].kind,n=L.n[k],a=d<0?at-d:at,b=a+d,m=0; size_t z=l_kind[k].size;
  if (d>0) {
    if (d>65535-L.set[s].n || d>l_limit(k)-n) return io_limit();
    int cap=l_cap(n+d);
    if ((!n || cap>l_cap(n)) && !l_resize(k,cap)) return 0;
  }
  if (k==LB_COLOR) l_colorrev++;
  l_version++;
  if (n>a) memmove(l_at(k,b),l_at(k,a),(n-a)*z), memmove(l_fav[k]+b,l_fav[k]+a,n-a), memmove(l_owner[k]+b,l_owner[k]+a,(n-a)*sizeof(u16));
  FR(i,d) l_owner[k][at+i]=s;
  if (d > 0) memset(l_at(k, at), 0, d * z), memset(l_fav[k] + at, 0, d);
  FR(i, L.ns) if (i != s && L.set[i].kind == k && (L.set[i].first > a || (L.set[i].first == a && (L.set[i].n || i>s)))) L.set[i].first += d;
  FR(i, l_nrec[k]) { int r = l_rec[k][i]; if (r < at || r >= a) l_rec[k][m++] = r < at ? r : r + d; }
  if (k==LB_BRUSH) FR(t,LEN(l_active)) if (l_active[t]>=at && l_active[t]<n) l_active[t]=l_active[t]<a?-1:l_active[t]+d;
  return l_nrec[k] = m, L.set[s].n += d, L.n[k] += d,1;
}
static int l_append(int k,const char *group,const char *name,int n) {
  int s=set_new(k,group,name,1);
  if (s>=0 && n && !l_splice(s,L.n[k],n)) return L.ns--,-1;
  return s;
}
static void l_setdel(int s) {
  l_splice(s,L.set[s].first,-L.set[s].n),memmove(L.set+s,L.set+s+1,(size_t)(L.ns-s-1)*sizeof(Set)),L.ns--,l_version++;
  for (int j=s;j<L.ns;j++) { Set *t=L.set+j; FR(i,t->n) l_owner[t->kind][t->first+i]=j; }
  FR(k,LB_N) {
    if (l_view[k].prev>=s) l_view[k].prev=l_view[k].prev==s?l_setof(k,0):l_view[k].prev-1;
    if (l_view[k].set==s) l_show(k,l_setof(k,0));
    else if (l_view[k].set>s) l_view[k].set--;
  }
  if (color_set>=s) color_set=color_set==s?l_setof(LB_COLOR,0):color_set-1;
}
static int l_put(int s,int at,const void *item) {
  if (!l_splice(s,at,1)) return 0;
  int k=L.set[s].kind; return memcpy(l_at(k,at),item,l_kind[k].size),1;
}
static int l_mine(int k) { FR(s, L.ns) if (L.set[s].kind == k && L.set[s].user && !strcmp(L.set[s].name, l_kind[k].mine)) return s; return set_new(k, "Mine", l_kind[k].mine, 1); }
static void lib_add(int k, const void *item) {
  int s = L.ns; while (s-- && (L.set[s].kind != k || L.set[s].first + L.set[s].n != L.n[k]));
  if (s < 0) s = l_mine(k);
  if (s>=0) l_put(s, L.set[s].first + L.set[s].n, item);
}
static void l_recent(int k, int i) {
  int j = 0, *r = l_rec[k]; while (j < l_nrec[k] && r[j] != i) j++;
  if (!j && l_nrec[k]) return;
  if (j == l_nrec[k]) { if (j < L_REC) l_nrec[k]++; else j--; }
  memmove(r + 1, r, j * sizeof *r), *r = i, l_due = ui.ms + 1500, l_view[k].changed |= l_view[k].set == L_USED;
}
static void l_paintlayer(const char *name) {
  if (VEC && !u_masking(A.tool)) {
    vec_cancel(),lay_add(L_RASTER);
    toast(u_f("New paint layer for %s",name));
  }
}
static void l_pickbrush(Brush b,int i) {
  u_tool(b.tool),l_paintlayer(b.name);
  l_active[b.tool]=i,A.b[b.tool]=b;
}
static void l_transfer(Paint *to,Paint p) { if (p.kind) *to=p; else to->kind=P_NONE; }
static int l_openline(const Shape *s) { return s->kind==S_PATH && !s->closed && (s->nn==2 || !s->fill.kind); }
static int l_strokeline(int t) { return t==T_LINE || t==T_INK || t==T_VPENCIL || t==T_VBRUSH || t==T_PEN; }
static struct { int mode; Paint p[4],fill; } l_ink;
static int l_same(Paint a,Paint b) { a.g=b.g; return !memcmp(&a,&b,sizeof a); }
static void lib_unstyle(void) { l_ink.mode=0; }
static void l_textink(void) {
  A.outline=l_ink.fill.kind && l_ink.p[1].kind && A.width>0;
  if(A.outline)A.edge=A.width,A.fill=l_ink.p[1];
}
static void lib_ink(int t) {
  int m=l_ink.mode,n=t==T_TEXT?2:l_strokeline(t)?3:1;
  if (!m || n==m) return;
  if (!l_same(A.line,l_ink.p[m])) { l_ink.mode=0; return; }
  if ((m==3 && !A.fill.kind) || (m==2 && l_same(A.fill,l_ink.p[1]))) A.fill=l_ink.fill;
  else if (!l_same(A.fill,l_ink.fill)) { l_ink.mode=0; return; }
  if(n==2)l_textink();
  A.line=l_ink.p[n],l_ink.mode=n,ui.sp=n==1 && !!A.fill.kind,ui.si=u_paint()->n+1;
}
static void l_stylepaint(Shape *s,const Style *t) {
  int text=s->kind==S_TEXT,stroke=l_openline(s);
  FR(i,2) if (t || (text?i==ui.sp:stroke?i:i!=ui.sp)) {
    Paint *p=i?&s->line:&s->fill; int kind=p->kind; M g=p->g;
    if (!t) *p=*u_paint();
    else if (text) *p=i?t->fill.kind && t->width>0?t->line:(Paint){0}:t->fill.kind?t->fill:t->line;
    else if (stroke) *p=!i?(Paint){0}:t->line.kind?t->line:t->fill;
    else *p=i?t->line:t->fill;
    if (p->kind==kind) p->g=g; else f_fitpaint(s,p);
  }
  if (t) s->width=t->width,s->alpha=t->alpha,s->blur=t->blur,s->glow=t->glow,s->shadow=t->shadow,s->fxcol=t->fxcol;
}
static void l_apply(int k,int i) {
  int live=F.live && !F.down && f_live();
  Shape *s=live?f_live():u_selected(); int text=s?s->kind==S_TEXT:A.tool==T_TEXT;
  int stroke=s?l_openline(s):l_strokeline(A.tool);
  Style *t=k==LB_STYLE?L.style+i:0;
  if (t) {
    l_transfer(&A.fill,t->fill),l_transfer(&A.line,t->line),A.width=t->width;
    l_ink.fill=A.fill,l_ink.p[1]=A.line,l_ink.p[2]=t->fill.kind?t->fill:A.line,l_ink.p[3]=t->line.kind?t->line:A.fill;
    l_ink.mode=text?2:stroke?3:1,A.line=l_ink.p[l_ink.mode];
    if(text)l_textink();
    A.style_alpha=t->alpha,A.style_blur=t->blur,A.style_glow=t->glow,A.style_shadow=t->shadow,A.style_fxcol=t->fxcol;
    ui.sp=!text && !stroke && !!t->fill.kind;
  } else {
    l_ink.mode=0;
    if(s) {
      l_transfer(&A.line,text?s->fill:s->line);
      if(text){if(s->line.kind)A.fill=s->line;}
      else l_transfer(&A.fill,s->fill),A.width=s->width;
    }
    else if (A.tool<=T_MOVE || A.tool>=T_HAND) u_tool(T_GRAD);
    ui.sp=text?A.outline && (ui.sp || (A.mods&MOD_ALT)):!stroke && !(A.mods&MOD_ALT),*u_paint()=L.grad[i].p;
  }
  ui.si=u_paint()->n+1;
  if (!s) return;
  if (live) {
    Key *e=F.live==T_TEXT?f_writekey():f_key(); if(!e)return; cel_own(e),s=f_live();
    if (s) { R a=f_area(s,ID,0); l_stylepaint(s,t),f_show(e,join(a,f_area(s,ID,0))); }
  } else if (!f_locked()) {
    F.co=0; Key *e=f_again(2); if (!e) return;
    Cel *c=e->c; R a=f_selarea(c);
    FR(j,c->ns) if (c->s[j].sel && c->s[j].kind!=S_SYM) l_stylepaint(c->s+j,t);
    f_touch(c,join(a,f_selarea(c)));
  }
}
static void lib_use(int k, int i) {
  if (i < 0 || i >= L.n[k]) return;
  l_recent(k, i);
  if (k == LB_BRUSH) l_pickbrush(L.brush[i],i);
  if (k == LB_COLOR) color_set = l_setof(k, i), u_setcol(A.mods & MOD_ALT ? TG_BG : ui.tgt, L.color[i].c, W_DOWN);
  if(A.tool==T_BUCKET && !u_vectorgrid() && (k==LB_GRAD || k==LB_GRAIN)) {
    if(k==LB_GRAD)A.bucket.kind=INK_GRAD,A.bucket.ramp=L.grad[i].p,A.bucket.radial=L.grad[i].p.kind==P_RADIAL;
    else A.bucket.kind=L.grain[i].id?INK_TILE:INK_FG,A.bucket.pattern=L.grain[i].id?L.grain[i].id:r_plain.pattern;
  }
  else if (k == LB_GRAIN) { if (A.tool > T_SELERASE) u_tool(T_BRUSH); l_paintlayer(L.grain[i].name); Brush *b = A.b + A.tool; b->grain = (u16)L.grain[i].id; if (b->tex <= 0) b->tex = .5f; }
  else if (k==LB_GRAD || k==LB_STYLE) l_apply(k,i);
  if (k == LB_CANVAS && ui.dlg == DLG_NEW) { Canvas *c = L.canvas + i; ui.dv[0] = c->w, ui.dv[1] = c->h, ui.dv[2] = (int)c->fps, ui.dv[3] = (int)c->bg; }
  ui_dirty();
}

static struct { Buf *b; int n; } l_bmp[2];
static Buf *l_bmpat(int g, int id) {
  int i=id-l_own[g], n=l_bmp[g].n;
  if ((u32)i>=b_store[g].n) return 0;
  if (i>=n) {
    int cap=l_cap(i+1); if (!resize_array(&l_bmp[g].b,cap,sizeof(Buf))) return 0;
    memset(l_bmp[g].b+n,0,(cap-n)*sizeof(Buf)),l_bmp[g].n=cap;
  }
  return l_bmp[g].b+i;
}
static const Buf *l_pack(int g, int id) {
  Buf *b=l_bmpat(g,id),t={0}; if (!b || b->n) return b;
  const Tip *p=g?grain_get(id):tip_get(id); int n=p->w*p->h;
  put(&t,p->a,n); if (p->c) put(&t,p->c,n*4);
  if (t.cap>=0) put16(b,p->w),put16(b,p->h),zlib(b,t.p,t.n,0);
  free(t.p);
  if (t.cap<0 || b->cap<0 || b->n<=4) return free(b->p),*b=(Buf){0},NULL;
  return b;
}
static int l_unpack(int g, const u8 *p, int n) {
  Rd r={p,n}; int w=rd16(&r),h=rd16(&r),z=0,id=0;
  if (r.err || !w || !h) return 0;
  if (w>B_SIDE || h>B_SIDE || n>w*h*6+512) return io_limit();
  int a=w*h; u8 *d=z_inflate(p+4,n-4,0,&z,5*a); if (!d) return 0;
  u32 *c=0;
  if (z==5*a) {
    if (!(c=malloc(a*4))) return free(d),io_limit();
    memcpy(c,d+a,a*4);
  }
  if (c || z==a) id=b_add(g,d,c,w,h);
  if (id) {
    Buf *b=l_bmpat(g,id);
    if (!b) id=0;
    else if (!b->n) {
      put(b,p,n);
      if (b->cap<0) free(b->p),*b=(Buf){0},id=0;
    }
  }
  return free(d),free(c),id;
}
static void l_text(Buf *o, const char *s) { int n = (int)strlen(s); put8(o, n), put(o, s, n); }
static void l_untext(Rd *r, char *s, int cap) { int n = rd8(r); const u8 *p = rdn(r, n); if (p) c_copy(s,cap,(const char *)p,n); else *s=0; }
static int l_float(u32 v) { return (v >> 23 & 255) < 127 + 24 ? (int)v : 0; }
static void l_out(Buf *o, int k, const void *item) {
  int at=o->n; put16(o,0); const Run *r = l_kind[k].run; const u8 *p = item; u16 h; u32 w;
  for (; r->n; r++) if (r->type == 's') l_text(o, (const char *)p + r->at); else FR(i, r->n) {
    if (r->type == 'b') put8(o, p[r->at + i]); else if (r->type == 'h') memcpy(&h, p + r->at + 2 * i, 2), put16(o, h); else memcpy(&w, p + r->at + 4 * i, 4), put32(o, w);
  }
  if (o->cap>=0) {
    int n=o->n-at-2;
    if ((u32)n>65535) o->cap=-1; else o->p[at]=n,o->p[at+1]=n>>8;
  }
}
static void l_in(Rd *f, int k, void *item) {
  int n = rd16(f); const u8 *q = rdn(f, n); Rd s = {q, q ? n : 0}; const Run *r = l_kind[k].run; u8 *p = item; memset(p, 0, l_kind[k].size);
  for (; r->n; r++) if (r->type == 's') l_untext(&s, (char *)p + r->at, r->n); else FR(i, r->n) {
    if (r->type == 'b') p[r->at + i] = (u8)rd8(&s); else if (r->type == 'h') { u16 h = (u16)rd16(&s); memcpy(p + r->at + 2 * i, &h, 2); } else { u32 w = rd32(&s); if (r->type == 'f') w = (u32)l_float(w); memcpy(p + r->at + 4 * i, &w, 4); }
  }
  f->err |= s.err;
}
static const char *l_setname(const Set *t) {
  if (t->user || t->kind!=LB_COLOR || strcmp(t->group,"Collections")) return t->name;
  return !strcmp(t->name,"Greens & blues")?"Rainforest":!strcmp(t->name,"Blue to pink")?"Berries":!strcmp(t->name,"Sky light")?"Daylight":t->name;
}
static u32 l_setkey(int s) {
  if (s<0) return (u32)s;
  char b[76]; return crc(b,snprintf(b,sizeof b,"%d/%s/%s",L.set[s].kind,L.set[s].group,l_setname(L.set+s)));
}
static u32 l_key(int k,int i) {
  char b[160]; Set *s=L.set+l_setof(k,i);
  u32 col=k==LB_COLOR?L.color[i].c:0;
  if (k==LB_COLOR && !s->user && !strcmp(s->group,"Collections")) {
    int at=i-L.set[c_last+2].first;
    if ((u32)at<15*LEN(c_theme)) col=c_at(c_theme[at/15].c,5,at%15,14);
  }
  return crc(b,snprintf(b,sizeof b,"%d/%s/%s/%s/%x",k,s->group,l_setname(s),k==LB_COLOR && !s->user && !strcmp(s->group,"Pixel")?"":l_name(k,i),col));
}
static int l_bmpid(int k, Item *e, int g, int set) {
  if (k == LB_GRAIN) return set < 0 ? e->r.id : (e->r.id = set);
  u16 *p = g ? &e->b.grain : &e->b.tip; return set < 0 ? *p : (*p = (u16)set);
}
static int l_hasbmp(int k, int g) { return k == LB_BRUSH || (g && k == LB_GRAIN); }
static void l_packref(u16 *id,u16 *map,int *n,int v,int g) {
  int j=v-l_own[g]; if (map[j]) return;
  const BPipe *p=g?0:b_pipe(v);
  if (p) FR(i,p->n) l_packref(id,map,n,p->frame[i],0);
  id[*n]=v,map[j]=++*n;
}
static int l_unpipe(const u8 *p,int n,const int *id,int nr) {
  Rd r={p,n,2}; int count=rd16(&r);
  if (count<1 || n!=16+count*2) return 0;
  BPipe *t=calloc(1,sizeof *t+2*count); if (!t) return io_limit(); t->n=count;
  FR(i,4) t->rank[i]=rd16(&r);
  FR(i,4) t->mode[i]=rd8(&r);
  FR(i,count) {
    int j=rd16(&r); if (j>=nr) return free(t),0;
    t->frame[i]=id[j];
  }
  return b_animated(t);
}
static void l_write(Buf *o, int only) {
  u16 *id[2]={0},*map[2]={0}; int n[2]={0}; Buf m={0};
  FR(g,2) if (b_store[g].n) {
    int len=b_store[g].n;
    if (!(map[g]=calloc(len,sizeof(u16))) || !(id[g]=malloc(len*sizeof(u16)))) goto fail;
  }
  FR(s, L.ns) if (only < 0 ? L.set[s].user : s == only) {
    Set *t = L.set + s; int k = t->kind; put8(&m, k), l_text(&m, t->group), l_text(&m, t->name), put32(&m, t->n);
    FR(i, t->n) {
      Item e; memcpy(&e, l_at(k, t->first + i), l_kind[k].size);
      FR(g, 2) if (l_hasbmp(k, g)) {
        int v=l_bmpid(k,&e,g,-1), j=v-l_own[g]; if (j<0 || j>=b_store[g].n) continue;
        l_packref(id[g],map[g],n+g,v,g);
        l_bmpid(k,&e,g,(map[g][j]-1)|L_FILE);
      }
      l_out(&m,k,&e); if (m.cap<0 || m.n>64<<20) goto fail;
    }
  }
  put8(&m, 255);
  if (only < 0) FR(k, LB_N) { FR(i, L.n[k]) if (l_fav[k][i]) put8(&m, k * 2), put32(&m, l_key(k, i)); FR(i, l_nrec[k]) put8(&m, k * 2 + 1), put32(&m, l_key(k, l_rec[k][i])); }
  if (only<0) FR(k,LB_N) put8(&m,128+k+16*l_view[k].list),put32(&m,l_setkey(l_view[k].set));
  if (m.cap<0 || m.n>64<<20) goto fail;
  put(o, "PTL\1", 4);
  FR(g, 2) { put16(o, n[g]); FR(i,n[g]) {
    int v=id[g][i]; const BPipe *a=g?0:b_pipe(v);
    if (a) {
      put32(o,16+2*a->n),put16(o,0),put16(o,a->n);
      FR(j,4) put16(o,a->rank[j]);
      put(o,a->mode,4);
      FR(j,a->n) put16(o,map[0][a->frame[j]-B_TIPS]-1);
    } else {
      const Buf *b=l_pack(g,v); if (!b) goto fail;
      put32(o,b->n),put(o,b->p,b->n);
    }
    if (o->cap<0) goto fail;
  } }
  zlib(o,m.p,m.n,0);
  if (o->cap>=0 && io_ok()) goto done;
fail:
  o->cap=-1,io_limit();
done:
  FR(g,2) free(id[g]),free(map[g]);
  free(m.p);
}
static void lib_save(void) {
  Buf b={0}; l_due=0,l_write(&b,-1);
  if (b.cap>=0) host_store("library",b.p,b.n); else toast("Could not save presets");
  free(b.p);
}
static void l_paint(Paint *p) {
  p->kind=MIN(p->kind,P_RADIAL), p->n=MIN(p->n,PX);
  FR(i,p->n) { int lo=i?p->at[i-1]+1:1; p->at[i]=CL(p->at[i],lo,255-p->n+i); }
}
static void l_validate(int k,Item *e) {
  if (k==LB_BRUSH) b_bound(&e->b);
  if (k==LB_GRAD) l_paint(&e->g.p);
  if (k==LB_STYLE) {
    Style *s=&e->s; l_paint(&s->fill),l_paint(&s->line);
    s->width=CL(s->width,0,1000),s->alpha=c_unit(s->alpha),s->blur=CL(s->blur,0,256),s->glow=CL(s->glow,0,256),s->shadow=CL(s->shadow,0,256);
  }
  if (k==LB_CANVAS) e->v.w=CL(e->v.w,1,IMG_MAX),e->v.h=CL(e->v.h,1,MIN(IMG_MAX,PIX_MAX/e->v.w)),e->v.fps=CL(e->v.fps,1,120);
}
static int l_restore(Rd r) {
  if (r.n-r.i>5*(LB_N*(L_TOTAL+L_REC+1)+L_COLOURS-L_TOTAL)) return io_limit();
  int last=-1,cap=0,max=0;
  FR(k,LB_N) max=MAX(max,L.n[k]);
  int *idx=malloc((size_t)(l_cap(2*max)+max)*sizeof *idx);
  if (!idx) return io_limit();
  u32 *key=(u32 *)(idx+l_cap(2*max));
  while (r.i<r.n) {
    int t=rd8(&r), k=t/2; u32 w=rd32(&r);
    if (t>=128) {
      k=t&15; if (k>=LB_N) continue;
      l_view[k].list=(t>>4)&1;
      if (w>=(u32)L_USED) l_show(k,(int)w);
      else FR(s,L.ns) if (L.set[s].kind==k && l_setkey(s)==w) { l_show(k,s); break; }
      continue;
    }
    if (k>=LB_N) continue;
    if (k!=last) {
      last=k,cap=l_cap(2*L.n[k]),memset(idx,0,cap*sizeof(int));
      FR(i,L.n[k]) { key[i]=l_key(k,i); int q=key[i]&(cap-1); while (idx[q] && key[idx[q]-1]!=key[i]) q=(q+1)&(cap-1); if (!idx[q]) idx[q]=i+1; }
    }
    for (int q=w&(cap-1); idx[q]; q=(q+1)&(cap-1)) {
      int i=idx[q]-1; if (key[i]!=w) continue;
      if (!(t&1)) l_fav[k][i]=1; else if (l_nrec[k]<L_REC) l_rec[k][l_nrec[k]++]=i;
      break;
    }
  }
  return free(idx),1;
}
static int l_read(const u8 *d,int len,int ext) {
  Rd f={d,len},r={0}; const u8 *h=rdn(&f,4); if (!h || memcmp(h,"PTL\1",4)) return 0;
  int *id[2]={0},n[2]={0},old=L.ns,z=0,start[]={b_store[0].n,b_store[1].n};
  int was[LB_N]; memcpy(was,L.n,sizeof was);
  FR(g,2) {
    n[g]=rd16(&f); if (n[g]>B_MAX) { io_limit(),f.err=1; break; }
    id[g]=calloc(n[g]+1,sizeof(int)); if (!id[g]) { io_limit(),f.err=1; break; }
    for (int i=0;i<n[g] && !f.err;i++) {
      int b=rd32(&f); const u8 *p=rdn(&f,b);
      if (!p || !(id[g][i]=!g && b>=4 && !p[0] && !p[1]?l_unpipe(p,b,id[g],i):l_unpack(g,p,b))) f.err=1;
    }
  }
  u8 *m=f.err?0:z_inflate(d+f.i,len-f.i,0,&z,64<<20);
  if (m) r=(Rd){m,z}; else r.err=1;
  for (int k; io_ok() && !r.err && (k=rd8(&r))!=255 && !r.err;) {
    char group[24],name[40]; l_untext(&r,group,24),l_untext(&r,name,40); u32 c=rd32(&r);
    if (k>=LB_N || c>(u32)(r.n-r.i)/2) { r.err=1; break; }
    if (c>65535) { io_limit(),r.err=1; break; }
    if (ext && !c) continue;
    int at=L.n[k];
    if (l_append(k,ext?"Imported":group,name,c)<0) { r.err=1; break; }
    for (u32 i=0;i<c && !r.err;i++) {
      Item e; l_in(&r,k,&e);
      FR(g,2) if (l_hasbmp(k,g)) {
        int v=l_bmpid(k,&e,g,-1),j=v^L_FILE;
        if ((u32)v<(u32)l_own[g]) continue;
        if ((u32)j>=(u32)n[g]) r.err=1;
        else l_bmpid(k,&e,g,id[g][j]);
      }
      l_validate(k,&e),memcpy(l_at(k,at+i),&e,l_kind[k].size);
    }
  }
  int ok=io_ok() && !r.err && (r.n-r.i)%5==0 && (ext?L.ns>old:l_restore(r));
  if (!ok) {
    L.ns=old,memcpy(L.n,was,sizeof was);
    FR(g,2) for (int i=start[g];i<b_store[g].n && i<l_bmp[g].n;i++) {
      Buf *b=l_bmp[g].b+i; free(b->p), *b=(Buf){0};
    }
    b_revert(start);
  }
  return free(m),free(id[0]),free(id[1]),ui_dirty(),ok;
}
static int lib_load(const u8 *d,int len) { return l_read(d,len,0); }
static void l_export(int s) {
  Buf b={0}; l_write(&b,s);
  if (b.cap>=0) host_save(u_f("%s.ptset",L.set[s].name),b.p,b.n);
  else toast("Could not export presets");
  free(b.p);
}
static int l_received(int s) {
  if (s < 0 || s >= L.ns || !L.set[s].n) return 0;
  int k = L.set[s].kind; l_show(k,s);
  if (k < LB_CANVAS && ui.fly != k + 1) u_fly(k);
  return l_changed(k), ui_dirty(), 1;
}
static int l_register(int k, const char *name, Buf *b) {
  int n=b->n/l_kind[k].size, s=-1; char title[40];
  if (!io_ok() || b->cap<0 || !n || b->n%l_kind[k].size) return free(b->p),0;
  if (n>65535) return free(b->p),io_limit();
  i_stem(title,40,name);
  FR(i,L.ns) if (L.set[i].kind==k && L.set[i].n==n && !memcmp(l_at(k,L.set[i].first),b->p,b->n)) { s=i; break; }
  if (s<0) {
    s=l_append(k,"Imported",*title?title:"Untitled",n);
    if (s<0) return free(b->p),0;
    memcpy(l_at(k,L.set[s].first),b->p,b->n);
  }
  return free(b->p),l_received(s);
}
static int lib_image(int mode, const char *name, Img *m) {
  int k=mode>=5?LB_GRAIN:LB_BRUSH,a=0,s=l_view[k].set;
  if (!m->p || !z_dim(m->w,m->h)) return 0;
  int old[]={b_store[0].n,b_store[1].n},sets=L.ns;
  FR(i,m->w*m->h) if (m->p[i]>>24<250) { a=1; break; }
  int id=b_img(m,mode==4?IT_COLOR:a?IT_ALPHA:IT_DARK,k==LB_GRAIN);
  free(m->p),m->p=0;
  if (!id) return 0;
  if (s<0 || !L.set[s].user) s=l_mine(k);
  char title[40]; i_stem(title,40,name); Item x={0};
  if (k==LB_GRAIN) x.r.id=id,c_copy(x.r.name,sizeof x.r.name,title,strlen(title));
  else x.b=b_new(title,CL(MAX(m->w,m->h),1,256),id),x.b.space=mode==4?1.1f:.1f,x.b.minsize=x.b.mindens=1;
  if (!io_ok() || s<0 || !l_put(s,L.set[s].first+L.set[s].n,&x)) return L.ns=sets,b_revert(old),0;
  if(mode==6)A.bucket.pattern=id,A.bucket.kind=INK_TILE;
  else lib_use(k,L.set[s].first+L.set[s].n-1);
  return l_received(s);
}
static int l_import(const char *name, const u8 *d, int n) { (void)name; return l_read(d,n,1) && l_received(L.ns-1); }
enum { OUT_BRUSH=LB_N+1 };
static struct { int active,id[OUT_BRUSH+1]; Fill pat; } l_outfile;
static int lib_set(int kind) {
  int k=kind==LB_N?LB_BRUSH:kind;
  int s=l_outfile.active?l_outfile.id[kind]:k==LB_COLOR?color_set:l_view[k].set;
  if((unsigned)s<(unsigned)L.ns && L.set[s].n && (kind==LB_N || L.set[s].kind==k))return s;
  return l_setof(k,l_nrec[k]?l_rec[k][0]:0);
}
static Brush b_current(void) {
  int t=A.tool<=T_ERASER?A.tool:T_PENCIL,i=l_outfile.id[OUT_BRUSH];
  if(l_outfile.active && (unsigned)i<(unsigned)L.n[LB_BRUSH])return L.brush[i];
  return A.b[t];
}
static int l_texture(void) {
  if(l_outfile.active)return l_outfile.pat.pattern;
  int g=A.tool<=T_SELERASE?A.b[A.tool].grain:0;
  return g?g:A.bucket.pattern;
}
static void lib_outinit(void) {
  l_outfile.id[OUT_BRUSH]=-1;
  l_outfile.pat=(Fill){.kind=INK_TILE,.pattern=l_texture()};
  l_outfile.id[LB_N]=l_outfile.id[LB_BRUSH]=lib_set(LB_BRUSH);
  l_outfile.id[LB_COLOR]=lib_set(LB_COLOR);
}
static void lib_outsave(int i) { l_outfile.active=1,file_save(i),l_outfile.active=0; }
static int l_setsave(Buf *b) {
  int s=lib_set(LB_N);
  if(s<0)return 0;
  return l_write(b,s),b->cap>=0;
}
static const Fmt library_fmts[] = {{"ptset", "Paint preset set", FM_OPEN | FM_SAVE | FM_BRUSH | FM_PALETTE, l_import, l_setsave}, {0}};
static int l_budget;
static void lib_tick(void) {
  l_budget = ui.grab <= IN_UI && !A.play ? 6 : 0;
  if (l_due && !ui.grab && !A.play) {
    static int next[2]; int budget=128<<10;
    FR(g,2) while (next[g]<b_store[g].n) {
      if (budget<=0) { ui.wake=1; return; }
      int i=next[g]++,id=i+l_own[g];
      if (g || !b_pipe(id)) { Buf *b=l_bmpat(g,id); if (b && !b->n) l_pack(g,id),budget-=b_cost(b_store[g].t[i]); }
    }
    if (ui.ms>=l_due) lib_save();
  }
}
static const char *const *lib_tips(int *n) {
  static const char *const names[] = {
    "Round","Square","Soft square","Diamond","Triangle","Crescent","Filbert","Leaf","Donut","Chisel","Hexagon",
    "Fine bristles","Bristle","Hog","Flat bristle","Bright","Hake","Fan","Splayed","Worn","Spray",
    "Chalk","Hard pastel","Charcoal","Stick","Sponge","Dry","Grain","Scraper","Knife","Foam",
    "Fine spatter","Spatter","Rocks","Splat","Splash","Drop","Bloom","Blots","Confetti","Ink",
    "Blade","Leaf veins","Petal","Foliage","Grass tuft","Grass","Tall grass","Feather","Fur","Needle",
    "Snow","Cloud","Smoke","Hair","Rain","Flower","Star","Sparkle","Burst","Glow",
    "Ring","Bubble","Hatch","Stripes","Cross-hatch","Link","Track","Stitch","Dots","Heart",
    "Paw","Snowflake","Cross","Scribble","Mist","Blossoms","Stars","Star hatch","Ripple","Pebbles","Mesh"};
  static const char **v; static char (*t)[40]; static int last,rev;
  int base = B_TIPS, count = b_store[0].n; *n = base + count;
  if (!v || count != last || rev != l_tiprev) {
    if (v && ui.pl == v) ui.pop = 0;
    if ((count && !resize_array(&t,count,sizeof *t)) || !resize_array(&v,*n,sizeof *v)) return *n=LEN(names),last=-1,names;
    memcpy(v, names, sizeof names); FR(i,LEN(b_stickers)) v[LEN(names)+i] = b_stickers[i].name;
    FR(i,LEN(b_play)) v[B_SINGLE+i]=b_play[i];
    FR(i,LEN(b_extra)) v[B_EXTRA+i]=b_extra[i].name;
    FR(i, count) snprintf(t[i], 40, "Stamp %d", i + 1), v[base + i] = t[i];
    FR(i, L.n[LB_BRUSH]) { Brush *b = L.brush + i; if (b->tip >= base && b->tip < *n) snprintf(t[b->tip - base], 40, "%s", b->name); }
    last = count,rev=l_tiprev;
  }
  return v;
}
static const char *const *lib_tip_groups(int *n) {
  static const char **groups; static int total;
  int count=B_TIPS+b_store[0].n;
  if (n) *n=count;
  if (total!=count) {
    if (groups && ui.groups==groups) ui.pop=0;
    if (!resize_array(&groups,count,sizeof *groups)) return NULL;
    total=count;
    FR(i,LEN(b_tips)) groups[i]=i==0?0:i<11?"Shapes":i<21?"Bristles":i<31?"Dry media":i<41?"Spatter":i<56?"Nature":i<63?"Light":"Patterns";
    FR(g,LEN(b_play)) {
      for (int j=b_start(g);j<b_start(g+1);j++) groups[j]=b_play[g];
      groups[B_SINGLE+g]="Sticker trails";
    }
    FR(i,LEN(b_extra)) groups[B_EXTRA+i]=b_extra[i].group;
    for (int j=B_TIPS;j<count;j++) groups[j]="Imported";
  }
  return groups;
}
static void l_thumb(int,int,R);
static struct { int *items,shift,kind; } l_pic;
static void u_tipart(R r,int i) {
  int h=ui.big?25:17;
  lib_tip_preview(u_mid(r,h,h),&(Brush){.tip=i,.hard=1,.round=1},HX(0x22486f),500);
}
static void l_art(R r,int i) {
  int h=ui.big?22:16;
  R q=u_mid(r,h+2,h);int id=i-l_pic.shift,k=l_pic.kind;
  if(l_pic.items) {
    int a=l_pic.items[i];
    if(a<0)return u_icon(r,a==-2?T_STAR:a==-3?I_CLOCK:I_LIB,0);
    if(k==OUT_BRUSH)k=LB_BRUSH,id=a;
    else {
      if(a>=L.ns)return;
      Set *s=L.set+a;k=s->kind,id=s->first;
      if(!s->n)return u_icon(r,I_FOLDER,0);
      if(k==LB_COLOR) {
        FR(j,4) {
          int t=s->first+j*(s->n-1)/3;
          u32 d=L.color[t].c;R b=u_col(u_slice(q,1,j/2,2),j%2,2,0);
          u_rawbox(b,0,d,d,HX(0x879eb7));
        }
        return;
      }
    }
  }
  if(id<0)return u_icon(r,i?T_GRAD:I_PAINTS,0);
  if(k>=0&&k<LB_N&&id<L.n[k]) {
    if(k==LB_BRUSH)return u_tipart(r,L.brush[id].tip);
    if(k==LB_GRAD)q=u_mid(r,h+3,ui.big?14:10);
    l_thumb(k,id,q);
  }
}
static void l_artmenu(const char *const *menu,int k,int *items,int shift) {
  if(ui.pop==2&&ui.pl==menu)l_pic=(__typeof__(l_pic)){items,shift,k},u_pic.draw=l_art;
}
static void lib_pattern(R r,Fill *f) {
  static struct { int ver,n; const char **names,**groups; } menu[2];
  int t=f->kind==INK_TILE,k=t?LB_GRAIN:LB_GRAD,n=L.n[k],shift=t?-1:2,cur=0;
  __typeof__(*menu) *m=&menu[t];
  if(m->ver!=l_version || m->n!=n) {
    if(ui.pop && ui.pl==m->names)ui.pop=0;
    if (!resize_array(&m->names,n+2,sizeof *m->names) || !resize_array(&m->groups,n+2,sizeof *m->groups)) return;
    m->n=n,m->ver=l_version;
    if(!t)m->names[0]="Ink to paper",m->names[1]="Active gradient",m->groups[0]=m->groups[1]=0;
    for(int i=t;i<n;i++) {
      Set *s=L.set+l_setof(k,i);
      const char *g=s->name;
      if(t && !s->user && i<LEN(b_grains))
        g=i<12?"Surfaces/Paper":i<20?"Surfaces/Fabric":i<34?"Surfaces/Natural":i<40?"Screens":i<45?"Texture":"Dither";
      m->names[i+shift]=l_name(k,i),m->groups[i+shift]=g;
    }
  }
  if(t) {
    for(int i=1;i<n;i++)if(L.grain[i].id==f->pattern){cur=i-1;break;}
  } else if(f->ramp.kind>=P_LINEAR || (!f->ramp.kind && A.fill.kind>=P_LINEAR)) {
    cur=1;
    if(f->ramp.kind>=P_LINEAR)FR(i,n)
      if(!memcmp(&f->ramp,&L.grad[i].p,sizeof(Paint))){cur=i+2;break;}
  }
  int i=u_groupcombo(r,m->names,m->groups,n+shift,cur);
  l_artmenu(m->names,k,0,shift);
  if(i<0)return;
  if(t)f->pattern=L.grain[i+1].id;
  else {
    f->ramp=i>=2?L.grad[i-2].p:(Paint){.kind=i?P_NONE:P_SOLID};
    f->radial=(i==1?A.fill.kind:f->ramp.kind)==P_RADIAL;
  }
}
static void l_stroke(Surf *s,Brush b,u32 col,float scale) {
  int w = s->w, h = s->h; V p[25]; float a[25], pad = MIN(w * .15f, h * .24f);
  u32 bg = b.mode == B_SCREEN || b.mode == B_LUMI || r_lum(r_in(col)) > 222 || b.tool == T_ERASER ? HX(0x374c66) : ~0u;
  if (b.tip && tip_get(b.tip)->c && !b.jhue && b.space>.5f) {
    int n=b_trail(b.tip) || b_pipe(b.tip)?3:b.tip>=B_SINGLE?1:b.space>1.2f?5:b.space<1.14f?3:1;
    if (w<n) n=1;
    FR(k,n) {
      const Tip *t=tip_get(tip_pick(b.tip,k,k*.5f,0,0,0,0));
      int left=k*w/n,right=(k+1)*w/n,d=MIN(right-left,h);
      float z=MAX(t->w,t->h)/(float)d; int step=CL((int)(z+.5f),1,5);
      FR(y,h) for (int x=left;x<right;x++) {
        int u=(int)floorf((x+.5f-(left+right)*.5f)*z+(t->w-step)*.5f+.5f),v=(int)floorf((y+.5f-h*.5f)*z+(t->h-step)*.5f+.5f);
        F4 c=r_all(0);
        FR(j,step) FR(i,step) if ((u32)(u+i)<t->w && (u32)(v+j)<t->h) c+=r_in(t->c[(v+j)*t->w+u+i]);
        s->p[y*w+x]=over(~0u,r_out(c*(1.f/(step*step))));
      }
    }
    return;
  }
  memset(s->p, 0, w * h * 4);
  if (b.tool==T_BLUR || b.tool==T_WATER) FR(y,h) FR(x,w) {
    float u=x/(float)w,v=y/(float)h;
    float d=CL(2.f-fabsf(v-.52f-.16f*cosf(10*u)),0,2);
    int k=(int)floorf((u+v*.15f)*5);
    s->p[y*w+x]=d>1.76f && u>.07f && u<.93f ? (k&1?HX(0x1c5da4):HX(0xfab44f)) : ~0u;
  }
  if (b.tool == T_ERASER) FR(i, w * h) s->p[i] = HX(0x31557e);
  int path = (b.tool+b.tip+(int)b.size) % 4;
  FR(i, LEN(p)) {
    float x = i/24.f, t = 6.283185f*x;
    float y = path == 0 ? .5f - .27f*sinf(t+.28f) : path == 1 ? .76f - .49f*x - .18f*sinf(t+.23f) : path == 2 ? .52f + .25f*cosf(t*1.4f) : .31f + .42f*x + .21f*sinf(t+.24f);
    p[i] = (V){pad+(w-2*pad)*x,h*y}, a[i] = .27f+.73f*sinf(3.141593f*x);
  }
  b.size = CL(b.size * scale, MIN(2 * scale, b.size), h * .4f / (1 + b.scatter));
  brush_stroke(s, &b, p, a, LEN(p), col);
  if (b.tool != T_ERASER) {
    int peak = 0; FR(i,w*h) if ((s->p[i]>>24) > peak) peak = s->p[i]>>24;
    if (peak && peak < 74) FR(i,w*h) s->p[i] = scale8(unpremul(s->p[i])|0xff000000,(s->p[i]>>24)*120/peak);
  }
  FR(i, w * h) s->p[i] = over(b.tool == T_ERASER ? ~0u : bg, s->p[i]);
}
static int l_zoom(const Brush *b,int h) {
  float size=b->size*(1+4*b->tsize*A.tilt);
  return MAX(1,(int)ceilf(size*(1+.5f*MIN(1,b->scatter))/MAX(1,h*.77f)));
}
static void l_live(Surf *s,Brush b,u32 col,int tool,int ratio) {
  int w=s->w,h=s->h,mask=u_masking(tool),sel=tool==T_SELPEN || tool==T_SELERASE || mask;
  int erase=tool==T_ERASER || tool==T_SELERASE,fix=tool>=T_CLONE;
  if (sel || fix) {
    b.tool=erase?T_ERASER:sel?T_SELPEN:T_PENCIL;
    if (sel) b.mode=0,b.wet=0;
    col=mask?HX(0x666666):~0u;
  }
  u32 bg=r_lum(r_in(col))>212 && !sel && !fix && !erase?HX(0x253850):~0u;
  if (b.mode==B_SCREEN || b.mode==B_LUMI || b.mode==B_DODGE || b.mode==B_LIGHTEN) bg=HX(0x223450);
  else if (b.mode && b.mode!=B_MULTIPLY) bg=HX(0x9ab1cc);
  int mixing=b.tool==T_BLUR || b.tool==T_WATER,split=w>=3*h?w-h:w;
  FR(y,h) FR(x,w) {
    u32 v=erase?sel?premul(col):HX(0x345574):mixing||b.mode?bg:0;
    if (mixing && y>=h/5 && y<h-h/5 && x>w/20 && x<w-w/20) v=(x*6/w)&1?HX(0x2664ab):HX(0xf39a37);
    s->p[y*w+x]=v;
  }
  Stroke keep=sk;
  float lean=pen_angle(A.lean),twist=pen_angle(A.twist);
  float z=1.f/ratio,span=b.size*z,pad=MIN(split*.25f,MAX(2,.56f*span)),amp=CL(.42f*h-.38f*span,0,h*.24f);
  FR(j,1+(split<w)) {
    Brush t=b;
    if (!t.pixel && ratio>1) t.gscale=(t.gscale>0?t.gscale:1)*z;
    if (j) t.scatter=t.jsize=t.jround=t.jangle=t.jdens=t.taperi=t.tapero=0,t.count=1;
    s->clip=(R){j?split+1:0,0,j?w:split,h};
    FR(i,j?1:33) {
      float u=i/32.f,p=j?1:.15f+.85f*sinf(u*3.141593f),x=j?(split+w)*.5f:pad+(split-2*pad)*u;
      float y=j?h*.5f:h*.5f-amp*sinf((u-.08f)*6.283185f);
      Pen q={x,y,pen_press(p),0,A.tilt,lean,twist};
      if (!i) sk.sel=0,r_skinit(&t,t.tool,s,q,z,col);
      else sk.raw=q,r_feed(q);
    }
    r_skdone(),r_skflush(),r_skfree();
  }
  sk=keep,s->clip=(R){0,0,w,h};
  FR(y,h) FR(x,w) {
    u32 *p=s->p+y*w+x;
    if (x==split) *p=HX(0xc1ccda);
    else if (fix) {
      int v=(x*7/w+y*4/h)&1;
      u32 c=v?HX(0x6388ab):HX(0x7a9bb5),t=tool>=T_DODGE?r_out(r_retouch(tool,0,0,r_in(c))):tool==T_HEAL?(v?HX(0x6f96ba):HX(0x769abb)):(v?HX(0xf3c576):HX(0xe39e4d));
      *p=mix(c,t,*p>>24);
    } else {
      if (erase && !sel) bg=((x/5+y/5)&1)?HX(0xd7e1ed):~0u;
      *p=over(bg,sel && !mask?scale8(0x80802010,*p>>24):*p);
    }
  }
}
static void l_badge(R r,const Style *v) {
  if (!u_show(r,u_hash(v,sizeof *v))) return;
  static u32 *buf; static int cap;
  R clip=isect(ui.s.clip,r);
  int h=r.y1-r.y0,w=r.x1-r.x0;
  if (h<5 || w<5 || !z_dim(w,h) || empty(clip)) return;
  if (cap<w*h) { u32 *p=realloc(buf,(size_t)w*h*4); if (!p) return; buf=p,cap=w*h; }
  Surf d={buf,w,h,{0,0,w,h}};
  float wide=v->line.kind?v->width:0,fx=MAX(v->shadow,MAX(v->glow,v->blur));
  float k=MIN(ui.k,MIN(w,h)/(12+wide+fx*1.5f)),pad=MAX(.5f,k*(wide+fx)*.5f),shade=v->shadow*k*.44f;
  float a=pad,b=w-pad-shade,c=pad,e=h-pad-shade;
  float u=MIN(MIN(b-a,e-c)*.42f,ui.k*5),p=.552285f*u;
  Node n[]={{a,c+u,0,0,0,-p,1,1},{a+u,c,-p,0,0,0,1},{b-u,c,0,0,p,0,1},{b,c+u,0,-p,0,0,1},
    {b,e-u,0,0,0,p,1},{b-u,e,p,0,0,0,1},{a+u,e,0,0,-p,0,1},{a,e-u,0,p,0,0,1}};
  Shape s={.kind=S_PATH,.closed=1,.n=n,.nn=8,.m=ID,.fill=v->fill,.line=v->line,.width=wide*k,.alpha=v->alpha,.glow=v->glow*k,.shadow=v->shadow*k,.blur=v->blur*k,.fxcol=v->fxcol};
  f_fitpaint(&s,&s.fill),f_fitpaint(&s,&s.line);
  u32 fg=v->glow?HX(0x21263b):!v->fill.kind?HX(0xe8edf2):HX(0xd3dbe5);
  int size=MAX(2,DP(6));
  FR(y,h) FR(x,w) buf[y*w+x]=v->glow || ((x/size+y/size)&1)?fg:~0u;
  shapes_draw(&s,1,ID,1,0,&d);
  for (int y=clip.y0;y<clip.y1;y++) memcpy(ui.s.p+y*ui.w+clip.x0,buf+(y-r.y0)*w+(clip.x0-r.x0),(clip.x1-clip.x0)*4);
}
static void l_sample(R r,const Brush *b,u32 col,int live) {
  static struct { u32 key,used; Surf s; } cache[132]; static u32 turn;
  if (ui.mode<M_HASH || empty(isect(r,ui.clip))) return;
  int w=r.x1-r.x0,h=r.y1-r.y0,j=live?0:4,tool=live?A.tool:0,ratio=live?l_zoom(b,h):1;
  u32 key=u_hash(b,sizeof *b)^UH(w,h,col,live,tool,l_tiprev,DP(16));
  if (live) {
    Pressure curve=u_profile(A.sensor==DEV_FORCE);
    key^=u_hash(A.curve+(A.sensor==DEV_FORCE),sizeof(Response));
    key^=u_hash((float[]){A.tilt,pen_angle(A.lean),pen_angle(A.twist)},12)^u_hash(&curve,sizeof curve)^UH(u_masking(tool),A.stab,A.taper,A.pixelperfect);
  }
  for (int i=j;i<(live?4:LEN(cache));i++) {
    if (cache[i].used && cache[i].key==key) { j=i; break; }
    if (cache[i].used<cache[j].used) j=i;
  }
  Surf *s=&cache[j].s;
  if (!cache[j].used || cache[j].key!=key) {
    if (ui.mode!=M_HASH || (!live && l_budget<=0)) { if (!A.play && ui.grab<=IN_UI) ui.wake=1; u_box(r,0,~0u,~0u,0); return; }
    if (!live) l_budget-=(b->tip && !b_ready(0,b->tip)) || (b->grain && !b_ready(1,b->grain))?5:1;
    u32 *p=realloc(s->p,(size_t)w*h*4); if (!p) return;
    *s=(Surf){p,w,h,{0,0,w,h}};
    if (live) l_live(s,*b,col,tool,ratio);
    else l_stroke(s,*b,col,ui.k);
    cache[j].key=key;
  }
  cache[j].used=++turn;
  if (u_show(r,key)) {
    R v=isect(r,ui.s.clip);
    for (int y=v.y0;y<v.y1;y++) memcpy(ui.s.p+y*ui.w+v.x0,s->p+(y-r.y0)*w+v.x0-r.x0,(v.x1-v.x0)*4);
  }
  if (live && ratio>1) {
    R z={r.x0,r.y0,MIN(r.x1,r.x0+DP(ratio<10?24:30)),MIN(r.y1,r.y0+DP(13))};
    u_box(z,1,HX(0xf2f8ff),HX(0xd2e4f7),HX(0x90aaca)),u_textx(z,u_f("1:%d",ratio),1,HX(0x264461),10*ui.k);
  }
}
static void lib_tip_preview(R r,const Brush *b,u32 col,float size) {
  if (ui.mode<M_HASH || empty(r)) return;
  int w=r.x1-r.x0,h=r.y1-r.y0;
  col=u_letters(col);
  float maxsz=MAX(1,MIN(w,h)-2*ui.lw),cut=MAX(1,maxsz*.53f),d=MAX(1,size*ui.k);
  if (d>cut) d=cut+(maxsz-cut)*CL(logf(d/cut)/logf(MAX(2,500*ui.k/cut)),0,1);
  float angle=b->angle+(b->follow==2?pen_angle(A.lean):b->follow==3?pen_angle(A.twist):0);
  Brush t={.size=d,.dens=1,.space=1,.hard=b->hard,.angle=angle,.round=b->round,.tip=b->tip,.pixel=b->pixel};
  if (!u_show(r,u_hash((float[]){d,angle,t.hard,t.round},16)^UH(col,l_tiprev,t.tip,t.pixel))) return;
  static u32 *buf; static int cap;
  if (cap<w*h) { u32 *p=realloc(buf,4*w*h); if (!p) return; buf=p,cap=w*h; }
  memset(buf,0,w*h*4);
  Surf s={buf,w,h,{0,0,w,h}};
  V c=r_cell((V){.5f*w,.5f*h},roundf(d)*.5f);
  Stroke keep=sk; sk.sel=0;
  r_skstart(&t,T_PENCIL,&s,(Pen){c.x,c.y,1},1,col|0xff000000,(V){0},0x1603);
  r_skflush(),r_skfree(),sk=keep;
  int peak=0;
  FR(i,w*h) if ((buf[i]>>24)>peak) peak=buf[i]>>24;
  if (!peak) buf[(h/2)*w+w/2]=col|0xff000000;
  else if (peak<96) FR(i,w*h) if (buf[i]>>24) buf[i]=scale8(unpremul(buf[i])|0xff000000,96*(buf[i]>>24)/peak);
  R z=isect(r,ui.s.clip);
  for (int y=z.y0;y<z.y1;y++) for (int x=z.x0;x<z.x1;x++) {
    u32 *dst=ui.s.p+y*ui.w+x;
    *dst=over(*dst,buf[(y-r.y0)*w+x-r.x0]);
  }
}
static void lib_sample(R r,const Brush *b,u32 col) { l_sample(r,b,col,1); }
static Grad l_stops(Set set) {
  int m=MIN(set.n,PX+2); Grad g={.p={.kind=P_LINEAR,.g=ID,.n=m-2}};
  c_copy(g.name,sizeof g.name,set.name,strlen(set.name));
  FR(i,m) {
    u32 c=L.color[set.first+(i*(set.n-1)+(m-1)/2)/(m-1)].c;
    if (i && i<m-1) g.p.cx[i-1]=c,g.p.at[i-1]=(i*255+(m-1)/2)/(m-1);
    else g.p.c[!!i]=c;
  }
  return g;
}
static Grad l_artgrad(int id,Set t) {
  static const char stop[][7]={
    "12357","123467","12456","123456","23456","02457","01357","12356",
    "6547","012345","02457","12347","012345","012","023457","01346",
    "013457","023467","013567","013457","023457","023457","023457","023457",
    "023457","023457","023567","023567","023567","012456",
    "023467","123467","024567","023567","023467","023457",
    "023567","12357","01245","02345","023457","024567","023456","013567",
    "013467","013456","01234","01234","012345","013456","02345","012345",
    "76543","012345","01234","023456","012345","01245",
    "012467","023567","013456","012345","012347","013456","012345","0567",
    "012457","024567","023567","012345","123","012345","0123","01234",
    "0417","01234","6547","01357","012345","013567","0123","673",
    "012457","012345","012347","01467","023457","023456","012","023457"
  };
  const char *a=stop[id]; int n=(int)strlen(a);
  Grad g={.p={.kind=P_LINEAR,.g=ID,.n=n-2}}; c_copy(g.name,sizeof g.name,t.name,strlen(t.name));
  FR(i,n) {
    u32 c=L.color[t.first+a[i]-'0'].c;
    if (!i || i==n-1) g.p.c[!!i]=c;
    else g.p.cx[i-1]=c,g.p.at[i-1]=(i*255+(n-1)/2)/(n-1);
  }
  if (id>=30 && id<36) memcpy(g.p.at,(u8[]){63,120,135,180},4);
  else if (id>=24 && id<29) memcpy(g.p.at,(u8[]){70,113,133,167},4);
  return g;
}
static Style l_artstyle(int i,Set t,Grad g) {
  const Color *c=L.color+t.first;
  Style s={g.p,{0},1,1}; strcpy(s.name,g.name);
  if (i<8) {
    s.fill=(Paint){P_RADIAL,{c[6].c,c[2].c},ID,1,{141},{c[4].c}};
    s.line=f_solid(c[1].c),s.width=1.25f,s.shadow=2.5f,s.fxcol=(c[0].c&0xffffff)|0x7d000000;
  } else if (i<16) {
    s.fill=f_solid(c[i==12?2:4].c),s.line=f_solid(HX(0x171129)),s.width=i==10?2:4,s.shadow=i==10?0:5,s.fxcol=0x9f271024;
  } else if (i<24) {
    s.fill=(Paint){P_RADIAL,{c[6].c,c[1].c},ID,3,{61,148,222},{c[5].c,c[4].c,c[3].c}};
  } else if (i<30) {
    memcpy(s.fill.at,(u8[]){80,116,148,204},4);
  } else if (i<36) {
    s.line=f_solid(c[0].c),s.shadow=3,s.fxcol=0x80332019;
  } else if (i<44) {
    s.line=f_solid(c[0].c),s.width=i==38?2:1;
    if (i>=39 && i<=41) {
      s.fill=(Paint){P_RADIAL,{c[4].c,c[1].c},ID,2,{156,225},{c[3].c,c[2].c}};
      s.alpha=i==41?.63f:.95f,s.line=f_solid(c[4].c),s.shadow=4,s.fxcol=0x6d382414;
    }
    else s.fill=(Paint){P_LINEAR,{c[1].c,c[2].c},ID,2,{66,179},{c[3].c,c[4].c}};
  } else if (i<52 || i==60 || i==61 || i==63 || i==66 || i==70 || i==71) {
    s.fill=f_solid(c[4].c),s.line=f_solid(c[1].c),s.width=i<58?1.5f:3;
    if (i!=70 && i!=71) s.fill=(Paint){P_LINEAR,{c[2].c,c[5].c},ID,1,{160},{c[4].c}};
    if (i>=58) s.shadow=2,s.fxcol=0x9f271024;
  } else if (i<58) {
    s.fill=(Paint){P_RADIAL,{c[5].c,c[1].c},ID,2,{74,194},{c[4].c,c[3].c}};
    s.alpha=.95f,s.blur=.55f,s.line=f_solid(c[2].c),s.width=.75f;
  } else if (i<74 || i==84 || i==86 || i==89) {
    int hot=i==62?6:i==65?5:i==69?6:i==72?4:i==73?3:i==84?5:4;
    u32 accent=c[hot].c;
    s.fill=(Paint){P_RADIAL,{c[1].c,c[0].c},ID,1,{205},{c[2].c}};
    s.line=f_solid(mix(accent,~0u,94)),s.width=2.5f,s.glow=i==67 || i==68 || i==72?5:8,s.fxcol=accent;
  } else if (i<82) {
    static const u8 ink[][2]={{1,0},{6,0},{3,6},{0,6},{0,5},{1,7},{3,2},{6,3}};
    const u8 *a=ink[i-74];
    s.fill=f_solid(c[a[0]].c),s.line=f_solid(c[a[1]].c),s.width=i==78 || i==76?4:i==79?1.25f:2;
  } else if (i==85 || i==88) {
    s.fill=(Paint){P_LINEAR,{c[i==85?2:1].c,c[i==85?7:5].c},ID,2,{97,147},{c[3].c,c[4].c}};
    s.line=f_solid(c[0].c),s.width=2;
  } else {
    s.fill.kind=P_RADIAL,s.line=f_solid(c[1].c),s.width=1.5f,s.shadow=3,s.fxcol=0x78312018;
  }
  return s;
}
static void l_mist(void) {
  static const struct {const char *name; u32 a,b,c; u8 at,opacity;} mist[]={
    {"Sun flare",0xffffff,0xffe998,0xff672c,48,232},{"Torchlight",0xffffcd,0xffac21,0xff3115,71,208},
    {"Candle",0xffedd7,0xff9569,0xec4350,104,162},{"Afterglow",0xfff3d4,0xfc86cc,0x822ae4,66,158},
    {"Moonlight",0xf6ffff,0x9bcfff,0x4669eb,91,183},{"Blue spark",0xffffff,0x3df5ff,0x266de3,37,239},
    {"Sea glass",0xeafffb,0x44fddb,0x055588,78,178},{"Northern sky",0xc3ffcd,0x40edcd,0x422d9e,134,138},
    {"Violet haze",0xffdefc,0xc690ff,0x552bb7,48,164},{"Soft shadow",0x191126,0x262857,0x42286f,56,141},
    {"Warm mist",0xfbeedf,0xe8b78d,0xbb7978,138,132},{"Night fog",0x25234a,0x576098,0x9693b5,92,121}
  };
  set_new(LB_GRAD,"Studio","Light and mist",0);
  FR(i,LEN(mist)) {
    u32 a=HX(mist[i].a),b=HX(mist[i].b)&0xffffff,c=HX(mist[i].c)&0xffffff;
    Grad g={{i>=10?P_LINEAR:P_RADIAL,{a,c},ID,2,{mist[i].at,193},{b|((u32)mist[i].opacity<<24),c|0x26000000}}};
    strcpy(g.name,mist[i].name),lib_add(LB_GRAD,&g);
  }
}
static void l_presets(void) {
  set_new(LB_GRAD, "Studio", "Essentials", 0);
  static const struct { const char *name; u32 a,b; } basic[] = {
    {"Black to white",0xff000000,~0u}, {"White to black",~0u,0xff000000}, {"Shade",0xff000000,0}, {"Highlight",~0u,0xffffff},
    {"Sunrise",HX(0xff7352),HX(0xffea95)}, {"Meadow",HX(0x068367),HX(0xbee342)}, {"Sky",HX(0x288bea),HX(0x89f2ea)}, {"Velvet",HX(0x4f1c86),HX(0xeb4985)}
  };
  FR(i, LEN(basic)) { Grad g = {{P_LINEAR, {basic[i].a,basic[i].b}, ID}}; strcpy(g.name, basic[i].name), lib_add(LB_GRAD, &g); }
  lib_add(LB_GRAD, &(Grad){{P_LINEAR,{HX(0xf03444),HX(0xbf36ae)},ID,5,{42,85,127,170,213},{HX(0xff8f2e),HX(0xffdf2d),HX(0x34cd6c),HX(0x1ec5e3),HX(0x3f59dd)}}, "Rainbow"});
  FR(i, 2) {
    set_new(LB_GRAD, "Collections", i ? "Radial" : "Linear", 0);
    set_new(LB_STYLE, "Shapes", i ? "Glass" : "Enamel", 0);
    FR(j, LEN(c_theme)) {
      const u32 *c = c_theme[j].c; Grad g = {{i ? P_RADIAL : P_LINEAR,{HX(c[0]),HX(c[4])},ID,3,{64,128,192},{HX(c[1]),HX(c[2]),HX(c[3])}}};
      if (i) g.p.c[0] = HX(c[4]), g.p.c[1] = HX(c[0]), g.p.cx[0] = HX(c[3]), g.p.cx[2] = HX(c[1]);
      strcpy(g.name, c_theme[j].name), lib_add(LB_GRAD, &g);
      int metal=j>=16 && j<20;
      u32 body=HX(c[metal || j==8?1:2]),edge=HX(c[0]);
      Style s={f_solid(body),f_solid(edge),metal?1.5f:2,1};
      if (i) {
        u32 gleam=mix(body,~0u,156);
        s.fill=(Paint){P_RADIAL,{mix(gleam,~0u,124),HX(c[1])},ID,3,{55,146,220},{gleam,body,mix(body,edge,60)}};
        s.line=(Paint){P_LINEAR,{~0u,edge},ID,2,{56,182},{gleam,body}};
        s.width=1.5f,s.alpha=metal?.84f:.71f,s.shadow=4,s.fxcol=(edge&0xffffff)|0x79000000;
      }
      strcpy(s.name, g.name), lib_add(LB_STYLE, &s);
    }
  }
  char last[24]={0};
  for (int k=c_special;k<c_last;k++) {
    Set t=L.set[k];
    if (strcmp(last,t.group)) {
      strcpy(last,t.group);
      const char *leaf=strrchr(t.group,'/'); leaf=leaf?leaf+1:t.group;
      set_new(LB_GRAD,"Artist",leaf,0),set_new(LB_STYLE,"Artist",leaf,0);
    }
    int id=k-c_special; Grad g=l_artgrad(id,t); Style s=l_artstyle(id,t,g);
    lib_add(LB_GRAD,&g),lib_add(LB_STYLE,&s);
  }
  l_mist();
  set_new(LB_STYLE, "Drawing", "Outlines", 0);
  FR(i, 10) { Style s = {{0}, f_solid(L.color[i].c), 3, 1}; strcpy(s.name, L.color[i].name), lib_add(LB_STYLE, &s); }
  static const struct { const char *name; short w, h; u8 fps, clear; } list[] = {
    {"Sketchbook",1280,720},{"Full HD",1920,1080},{"Square",1200,1200},{"Portrait",1080,1440},{"Story",1080,1920},{"Landscape",1600,1200},{"Drawing",2048,2048},{"Wallpaper",2560,1440},{"4K UHD",3840,2160},
    {"A6",1240,1748},{"A5",1748,2480},{"A4",2480,3508},{"A3",3508,4961},{"A2",4961,7016},{"US letter",2550,3300},{"US legal",2550,4200},{"Postcard",1800,1200},{"Photo",3000,2400},{"Poster",3600,5400},
    {"Classic",550,400,12},{"Cartoon",640,480,12},{"Wide",1280,720,24},{"Film",1920,1080,24},{"Video",1920,1080,30},{"Game",640,360,60,1},
    {"Sprite",16,16,12,1},{"Tile",32,32,12,1},{"Icon",64,64,12,1},{"Avatar",128,128,12,1},{"Sticker",512,512,24,1},{"Tiny",160,144,12},{"Retro",320,240,12}
  };
  FR(i, LEN(list)) {
    if (!i || i == 9 || i == 19 || i == 25) set_new(LB_CANVAS, "Studio", !i ? "Screen" : i == 9 ? "Print, 300 dpi" : i == 19 ? "Animation" : "Pixel art", 0);
    Canvas v = {list[i].w, list[i].h, list[i].fps ? list[i].fps : 24, list[i].clear ? 0xffffff : ~0u}; strcpy(v.name, list[i].name), lib_add(LB_CANVAS, &v);
  }
}
static void l_capture(int mode) {
  R box=D.sel?r_maskbox(D.sel):CANVAS;
  int w=box.x1-box.x0,h=box.y1-box.y0;
  if(empty(box))return toast("Select an area first");
  int k=MAX(1,(MAX(w,h)+B_SIDE*2-1)/(B_SIDE*2));
  Surf s=r_surf((w+k-1)/k,(h+k-1)/k); R b={s.w,s.h};
  if(!s.p)return toast("Not enough memory to sample the drawing");
  render_sym(D.cur,D.f,(M){1.f/k,0,0,1.f/k,-box.x0/(float)k,-box.y0/(float)k},1,&s);
  FR(y, s.h) FR(x, s.w) {
    u32 *p = &s.p[y*s.w+x]; int a = D.sel ? D.sel[(box.y0+y*k)*D.w+box.x0+x*k] : 255;
    if ((*p = scale8(*p,a))) b.x0 = MIN(x,b.x0), b.y0 = MIN(y,b.y0), b.x1 = MAX(x+1,b.x1), b.y1 = y+1;
  }
  if (empty(b)) { free(s.p), toast("Draw or select a shape first"); return; }
  if(mode>=5)b=(R){0,0,s.w,s.h};
  Img m = {s.p,b.x1-b.x0,b.y1-b.y0};
  FR(y,m.h) FR(x,m.w) m.p[y*m.w+x] = unpremul(s.p[(y+b.y0)*s.w+x+b.x0]);
  lib_image(mode, u_f("%s %d", mode == 3 ? "Tip" : mode == 4 ? "Stamp" : "Texture", L.n[mode >= 5 ? LB_GRAIN : LB_BRUSH]+1), &m);
}
static Item l_current(int k) {
  Item x = {0}; Brush b = A.b[A.tool <= T_ERASER ? A.tool : T_PENCIL]; const char *name = "Preset";
  if (k == LB_BRUSH) x.b = b, name = *b.name ? b.name : "Brush";
  if (k == LB_COLOR) { u32 c = x.c.c = u_getcol(ui.tgt); name = u_f("#%02X%02X%02X",CH(c,0),CH(c,1),CH(c,2)); }
  if (k == LB_GRAIN) x.r.id = b.grain, name = "Texture";
  if (k == LB_GRAD) x.g.p = u_paint()->kind >= P_LINEAR ? *u_paint() : A.fill.kind >= P_LINEAR ? A.fill : (Paint){P_LINEAR,{A.col[0],A.col[1]},ID}, name = "Gradient";
  if (k == LB_STYLE) {
    Shape *s = vec_sel(); x.s = (Style){A.fill,A.line,A.width,A.style_alpha,A.style_blur,A.style_glow,A.style_shadow,A.style_fxcol}, name = "Style";
    if (s) x.s.alpha = s->alpha, x.s.blur = s->blur, x.s.glow = s->glow, x.s.shadow = s->shadow, x.s.fxcol = s->fxcol;
  }
  if (k == LB_CANVAS) x.v = (Canvas){ui.dv[0],ui.dv[1],ui.dv[2],ui.dv[3]}, name = u_f("Canvas %d x %d",x.v.w,x.v.h);
  snprintf((char *)&x + l_kind[k].name,k == LB_BRUSH || k == LB_CANVAS ? 40 : 28,"%s",name);
  return x;
}
static void l_rename(int k, int i, int base) { l_view[k].edit=i, u_editstart(base+1,i<0?L.set[-i-1].name:l_name(k,i)); }
static int l_target(int k) { int s=*l_view[k].query?-1:l_view[k].set; return s>=0 && L.set[s].user ? s : -1; }
static void l_create(int k, int copy, int base) {
  Item x;
  if (copy >= 0) memcpy(&x,l_at(k,copy),l_kind[k].size); else x = l_current(k);
  int s=l_target(k); if (s<0) s=l_mine(k);
  if (s<0 || L.set[s].n>=65535 || L.n[k]>=l_limit(k)) { toast("Preset library full"); return; }
  int i=L.set[s].first+L.set[s].n;
  if (!l_put(s,i,&x)) return;
  l_show(k,s), l_changed(k), l_recent(k,i), l_rename(k,i,base);
  u_sc[12+k].off = u_sc[18+k].off = 1<<20;
}
static void l_newset(int k,int src,int base) {
  if (L.ns>=L_SETS || (src>=0 && L.set[src].n+L.n[k]>l_limit(k))) { toast("Preset library full"); return; }
  char title[40]="New set"; if (src>=0) snprintf(title,40,"%.30s copy",L.set[src].name);
  int n=src>=0?L.set[src].n:0,i=L.n[k],s=l_append(k,"Mine",title,n);
  if (s<0) return;
  if (n) memcpy(l_at(k,i),l_at(k,L.set[src].first),(size_t)n*l_kind[k].size);
  l_show(k,s),l_changed(k),l_rename(k,-s-1,base);
}
static void l_swap(int k,int i,int j) {
  if (l_setof(k,i)!=l_setof(k,j)) return;
  Item x; size_t z=l_kind[k].size; memcpy(&x,l_at(k,i),z),memcpy(l_at(k,i),l_at(k,j),z),memcpy(l_at(k,j),&x,z);
  if (k==LB_BRUSH) FR(t,LEN(l_active)) { int a=l_active[t]; l_active[t]=a==i?j:a==j?i:a; }
  u8 f=l_fav[k][i]; l_fav[k][i]=l_fav[k][j],l_fav[k][j]=f;
  FR(a,l_nrec[k]) { int *p=&l_rec[k][a]; *p=*p==i?j:*p==j?i:*p; }
  l_changed(k);
}
static const char *l_path(const Set *s) {
  const char *g=s->group;
  if (s->user) return g;
  if (!strcmp(s->name,"Essentials")) return "";
  if (s->kind!=LB_BRUSH) return s->kind==LB_COLOR || !strcmp(g,"Artist")?g:"";
  if (!strcmp(g,"Pixel") || !strcmp(g,"Markers")) return "";
  if (!strcmp(g,"Sketching") || !strcmp(g,"Pencils") || !strcmp(g,"Charcoal") || !strcmp(g,"Pastel and chalk")) return "Sketch";
  if (!strcmp(g,"Inking") || !strcmp(g,"Calligraphy") || !strcmp(g,"Line art")) return "Ink";
  if (!strcmp(g,"Oils")) return "Paint/Oils";
  if (!strcmp(g,"Watercolour")) return "Paint/Watercolour";
  if (!strcmp(g,"Acrylic") || !strcmp(g,"Gouache") || !strcmp(g,"Airbrush")) return "Paint";
  if (!strcmp(g,"Blenders") || !strcmp(g,"Erasers")) return "Retouch";
  return !strcmp(g,"Texture")?"Patterns":g;
}
static void l_terms(char *s,const char *p,int n) {
  char *q=s;
  for (;*p && q<s+n-1;p++) {
    int c=(u8)*p; if (c>='A' && c<='Z') c+=32;
    if (c=='u' && q-s>=4 && !memcmp(q-4,"colo",4) && (p[1]|32)=='r') continue;
    if (c=='a' && q-s>=2 && !memcmp(q-2,"gr",2) && (p[1]|32)=='y') c='e';
    *q++=c=='/' || c=='-' || c=='_'?' ':c;
  }
  *q=0;
}
static int l_word(const char *text,const char *p,int n) {
  for (const char *s=text;*s;s++) if ((s==text || s[-1]==' ' || s[-1]=='#') && !strncmp(s,p,n)) return !s[n] || s[n]==' '?1:2;
  return 0;
}
static int l_score(int k,int i,const char *search) {
  char name[48],info[192]; const Set *t=L.set+l_setof(k,i);
  l_terms(name,l_name(k,i),sizeof name);
  if (!strcmp(name,search)) return 0;
  const char *tags="";
  if (k==LB_COLOR) {
    u32 c=L.color[i].c; tags=u_f("#%02x%02x%02x",CH(c,0),CH(c,1),CH(c,2));
  } else if (k==LB_BRUSH) {
    int tip=L.brush[i].tip;
    if (tip==106) tags="dog puppy animal pet";
    else if (tip==83) tags="cat kitten kitty animal pet";
    else if ((tip>=107 && tip<=124) || tip==84 || tip==94 || tip==95 || tip==96 || tip==127) tags="animal pet";
    else if (tip>=142 && tip<154) tags="vehicle transport";
    else if (tip>=B_SINGLE && tip<B_EXTRA) tags="sticker stamp";
    else if (!strcmp(t->group,"Comics")) tags="manga anime";
    else if (!strcmp(t->group,"Blenders")) tags="mix smudge";
    else if (!strcmp(t->group,"Erasers")) tags="erase rubber";
    else if (!strcmp(t->group,"Effects") && !strcmp(t->name,"Light")) tags="glow shine";
    else if (!strcmp(t->group,"Pixel")) tags="pixel art sprite";
  }
  char buf[192]; snprintf(buf,sizeof buf,"%s %s %s %s%s",t->name,t->group,l_path(t),tags,!strncmp(t->group,"Play",4)?(!strncmp(t->group,"Play/Stickers",13)?" kids fun doodle stamp":" kids fun doodle"):"");
  l_terms(info,buf,sizeof info);
  int rank=0;
  for (const char *p=search;*p;) {
    p+=strspn(p," "); int n=strcspn(p," "); if (!n) break;
    int a=l_word(name,p,n);
    if (!a && l_word(info,p,n)) a=3;
    if (!a && n>=4 && p[n-1]=='s') {
      int m=n-1-(n>=6 && !strncmp(p+n-4,"shes",4));
      if (l_word(name,p,m)==1) a=2; else if (l_word(info,p,m)==1) a=3;
    }
    if (!a && n>=4) for (const char *x=name;*x;x++) if (!strncmp(x,p,n)) { a=4; break; }
    if (!a) return -1;
    rank+=a,p+=n;
  }
  return rank;
}
static int l_byrank(const void *a,const void *b) { return *(const int *)a-*(const int *)b; }
static int l_menu(Browser *v,int n) {
  return resize_array(&v->opt,n,sizeof *v->opt) && resize_array(&v->menu,n,sizeof *v->menu)
      && resize_array(&v->groups,n,sizeof *v->groups) && resize_array(&v->titles,n,sizeof *v->titles);
}
static void lib_outopts(R r,const Fmt *f) {
  static const char *const names[]={"Brushes","Swatches","Gradients","Patterns","Styles","Canvas sizes","Set","Brush"};
  int k=!strcmp(f->ext,"ptset")?LB_N:f->flags&FM_PALETTE?LB_COLOR:!strcmp(f->ext,"pat")?LB_GRAIN:
    !strcmp(f->ext,"bundle") || !strcmp(f->ext,"sutg") || !strcmp(f->ext,"brushset")?LB_BRUSH:OUT_BRUSH;
  u_text(u_cut(&r,'l',ui.big?86:68),k==LB_COLOR?"Palette":k==LB_GRAIN?"Pattern":k==LB_BRUSH?"Brush set":names[k],0,TXT);
  if(k==LB_GRAIN)return lib_pattern(r,&l_outfile.pat);
  static Browser b;
  int single=k==OUT_BRUSH,sel=l_outfile.id[k],cur=0;
  if(b.version!=l_version || b.set!=k || !b.count) {
    if(ui.pop && ui.pl==b.menu)ui.pop=0;
    int n=single?L.n[LB_BRUSH]+1:L.ns;
    if (!l_menu(&b,n)) { b.count=0; return; }
    b.set=k,b.version=l_version,b.count=single;
    if(single)b.menu[0]="Current brush",b.groups[0]=0,b.opt[0]=-1;
    FR(index,L.ns) {
      int i=c_order(index);
      Set *t=L.set+i;
      if(!t->n || (k!=LB_N && t->kind!=(single?LB_BRUSH:k)))continue;
      const char *path=l_path(t);
      FR(j,single?t->n:1) {
        int a=b.count++,v=t->first+j;
        char *g=b.titles[a];
        if(single)snprintf(g,112,"%s%s%s",path,*path?"/":"",t->name);
        else snprintf(g,112,"%s%s%s",k==LB_N?names[t->kind]:"",k==LB_N && *path?"/":"",path);
        b.menu[a]=single?l_name(LB_BRUSH,v):t->name,b.groups[a]=g,b.opt[a]=single?v:i;
      }
    }
  }
  FR(i,b.count)if(b.opt[i]==sel)cur=i;
  int i=u_groupcombo(r,b.menu,b.groups,b.count,cur);
  l_artmenu(b.menu,k,b.opt,0);
  if(i>=0)l_outfile.id[k]=b.opt[i];
}
static void l_options(int k, Browser *v) {
  if (v->version != l_version) {
    v->changed = 1;
    if (v->menu && ui.pop && (ui.pl==v->menu || ui.pl==v->menu+3)) ui.pop=0;
    if (!l_menu(v,L.ns+3)) { v->count=v->n=0; return; }
    v->version=l_version;
    static const char *const top[] = {"All presets","Favourites","Recent"}; v->count = 3;
    FR(i, 3) v->menu[i]=top[i],v->groups[i]=0,v->opt[i]=-1-i;
    FR(index,L.ns) {
      int s=c_order(index);
      if(L.set[s].kind!=k)continue;
      Set *t=L.set+s; int i=v->count++;
      char *leaf=v->titles[i],*path=leaf+40;
      snprintf(path,72,"%s",l_path(t)),snprintf(leaf,40,"%s",k==LB_GRAIN && !t->user?"Papers & patterns":t->name);
      v->menu[i]=leaf,v->groups[i]=path,v->opt[i]=s;
    }
  }
  if (!v->changed) return;
  if (!GROW(v->id,L.n[k])) { v->n=0; return; }
  v->changed = v->n = 0;
  char search[60]; l_terms(search,v->query,sizeof search);
  int filter = *v->query ? L_ALL : v->set, n = filter == L_USED ? l_nrec[k] : filter < 0 ? L.n[k] : L.set[filter].n;
  FR(j, n) {
    int i = filter == L_USED ? l_rec[k][j] : filter < 0 ? j : L.set[filter].first+j;
    if (filter == L_FAV && !l_fav[k][i]) continue;
    int score=*search?l_score(k,i,search):0;
    if (score>=0) v->id[v->n++]=i+(score<<18);
  }
  if (*search && v->n>1) qsort(v->id,v->n,sizeof *v->id,l_byrank);
  if (*search) FR(i,v->n) v->id[i]&=(1<<18)-1;
}
static void l_thumb(int k, int i, R r) {
  if (empty(r) || ui.mode < M_HASH) return;
  if (k==LB_BRUSH) { Brush *b=L.brush+i; l_sample(r,b,b->mode==B_SCREEN || b->mode==B_LUMI?HX(0xffd883):HX(0x174878),0); return; }
  if (k == LB_COLOR) { u_chip(r, L.color[i].c, 0); return; }
  if (k == LB_CANVAS) {
    Canvas *c = L.canvas+i; float z = MIN((r.x1-r.x0)/(float)c->w,(r.y1-r.y0)/(float)c->h);
    u_chip(u_mid(r,MAX(3,c->w*z/ui.k),MAX(3,c->h*z/ui.k)), c->bg, 0); return;
  }
  if (k == LB_GRAIN) {
    int g = L.grain[i].id;
    if (g && !b_ready(1,g) && ui.mode == M_HASH) {
      if (l_budget <= 0) { ui.wake = 1, u_box(r,1,HX(BACK),HX(PANEL),0); return; }
      l_budget = 0, grain_get(g);
    }
    if (!u_show(r, 1+g) || (g && !b_ready(1,g))) return;
    const Tip *t = grain_get(g); R z = isect(r, ui.s.clip);
    for (int y = z.y0; y < z.y1; y++) for (int x = z.x0; x < z.x1; x++) {
      int j=(y-r.y0)%t->h*t->w+(x-r.x0)%t->w;
      ui.s.p[y*ui.w+x]=t->c?over(((x^y)&4)?~0u:HX(0xdbe3ec),premul(t->c[j])):mix(~0u,HX(0x253f5f),t->a[j]);
    }
    return;
  }
  if (k==LB_STYLE) { l_badge(r,L.style+i); return; }
  const Paint *p=&L.grad[i].p;
  u_box(r,1,~0u,~0u,HX(LINE)),r=u_in(r,ui.lw);
  if (!p->kind || !u_show(r, u_hash(p,sizeof *p))) return;
  R z = isect(r, ui.s.clip); float w = 1.f/(r.x1-r.x0), h = 1.f/(r.y1-r.y0); int n = DP(4);
  for (int y = z.y0; y < z.y1; y++) for (int x = z.x0; x < z.x1; x++) {
    float a = (x-r.x0+.5f)*w, b = (y-r.y0+.5f)*h;
    u32 c = paint_at(p, ID, p->kind == P_RADIAL ? 2*a-1 : a, 2*b-1);
    ui.s.p[y*ui.w+x] = over(((x-r.x0)/n+(y-r.y0)/n)&1 ? ~0u : HX(0xdbe3ec), premul(c));
  }
}
static int l_on(int k, int i) {
  if (k == LB_BRUSH) return A.tool<=T_ERASER && l_active[A.tool]==i;
  if(k==LB_GRAIN && A.tool==T_BUCKET && !u_vectorgrid())return A.bucket.kind==INK_TILE && A.bucket.pattern==L.grain[i].id;
  if (k == LB_GRAIN) return A.tool <= T_SELERASE && A.b[A.tool].grain == L.grain[i].id;
  if (k == LB_COLOR) return u_getcol(ui.tgt) == L.color[i].c;
  if (k == LB_CANVAS) { Canvas *v = L.canvas+i; return v->w == ui.dv[0] && v->h == ui.dv[1] && (int)v->fps == ui.dv[2] && v->bg == (u32)ui.dv[3]; }
  return (k!=LB_STYLE || l_ink.mode) && l_nrec[k] && l_rec[k][0] == i;
}
static int l_cell(R r, int k, int i, int list) {
  int on = l_on(k,i), f = u_cell(r,on); const char *name = l_name(k,i);
  if (ui.mode == M_HASH && f & W_HOT) {
    static char tip[96];
    if (k == LB_COLOR) { u32 c = L.color[i].c; snprintf(tip, sizeof tip,"%s  #%02X%02X%02X", name, CH(c,0),CH(c,1),CH(c,2)); }
    else snprintf(tip,sizeof tip,"%s    %s", L.set[l_setof(k,i)].name, name);
    u_tip(f,tip);
  }
  if (ui.mode < M_HASH) return f;
  r = u_in(r,k == LB_COLOR && !list ? ui.lw : DP(3));
  if (l_fav[k][i] && k != LB_COLOR && list) u_iconx(u_cut(&r,'r',18), T_STAR, HX(0xb47b10), HX(0xffcd47));
  if (k == LB_COLOR && !list) u_chip(r,L.color[i].c,on || (f&W_HOT));
  else {
    float w = (r.x1-r.x0)/ui.k;
    R q = list ? u_cut(&r,'l',k == LB_BRUSH ? MIN(w*.4f,96) : k == LB_CANVAS || k == LB_COLOR ? 22 : 38) : u_cut(&r,'b',ui.big?21:16);
    if (list) u_cut(&r,'l',5); else { R t = r; r = q; q = t; }
    if (k == LB_CANVAS && w > 185) { Canvas *v = L.canvas+i; u_text(u_cut(&r,'r',90),u_f("%d x %d",v->w,v->h),2,DIM); }
    if (k == LB_COLOR && !*name) { u32 c = L.color[i].c; name = u_f("#%02X%02X%02X",CH(c,0),CH(c,1),CH(c,2)); }
    if(k==LB_GRAIN) {
      static const char *const brief[]={[2]="Drawing",[4]="Hot press",[5]="Cold press",[6]="Torchon",[10]="Crumpled",[11]="Corrugated"};
      if(i<LEN(brief) && brief[i] && u_tw(name,ui.em)>r.x1-r.x0)name=brief[i];
    }
    l_thumb(k,i,q), u_text(r,name,!list,on?0x123d72:TXT);
  }
  if (l_fav[k][i] && (!list || k == LB_COLOR)) u_box((R){r.x1-DP(5),r.y0,r.x1,r.y0+DP(5)},1,HX(0xffdf69),HX(0xffac10),HX(0xba7b04));
  return f;
}
static void l_make(int action);
static void l_more(int k, int base, R r, Browser *v) {
  static const char *labels[12]; int s=*v->query?-1:v->set;
  if (u_tip(u_btn(r,I_SLIDERS,0,0),"Import, export and manage presets") & W_CLICK) {
    int n=0; labels[n++]="Import presets...", labels[n++]="Export this set...", labels[n++]="Clear recent";
    if (k==LB_BRUSH) labels[n++]="Tip from image...", labels[n++]="Colour stamp from image...", labels[n++]="Tip from drawing", labels[n++]="Colour stamp from drawing";
    if (k==LB_COLOR) labels[n++]="Extract drawing palette",labels[n++]="Create shades",labels[n++]="Create harmonies",labels[n++]="Make a gradient";
    if (k==LB_GRAIN) labels[n++]="Texture from image...", labels[n++]="Texture from drawing";
    labels[n++]="New set...";
    if (s>=0) labels[n++]="Duplicate set...";
    if (l_target(k)>=0) labels[n++]="Rename set...",labels[n++]="Delete set...";
    if (s<0) { memmove(labels+1,labels+2,(n-2)*sizeof *labels); n--; }
    u_popup(base+2,r,labels,n,-1);
    int z=0;
    u_pic.id[z++]=I_IMPORT;
    if(s>=0)u_pic.id[z++]=I_EXPORT;
    u_pic.id[z++]=I_CLEAR;
    static const int icons[][4]={{I_DOC,T_STAMP,T_PENCIL,T_CLONE},{I_SWATCHES,I_SHADES,I_F_HUE,T_GRAD},{0},{I_DOC,I_LGRAIN}};
    if(k<LEN(icons))FR(j,4)if(icons[k][j])u_pic.id[z++]=icons[k][j];
    u_pic.id[z++]=I_NEWFOLD;
    if(s>=0)u_pic.id[z++]=I_DUP;
    if(l_target(k)>=0)u_pic.id[z++]=T_TEXT,u_pic.id[z++]=I_TRASH;
    u_pic.n=z;
  }
  int c=u_picked(base+2); if (s<0 && c>0) c++;
  int p=c-(k==LB_BRUSH||k==LB_COLOR?7:k==LB_GRAIN?5:3);
  if (c==0) file_pick(0);
  else if (c==1) { if (s>=0 && L.set[s].n) l_export(s); else toast("Choose a set first"); }
  else if (c==2) l_nrec[k]=0,l_changed(k);
  else if (p==0 || p==1) l_newset(k,p?s:-1,base);
  else if (p==2 && s>=0 && L.set[s].user) l_rename(k,-s-1,base);
  else if (p==3 && s>=0 && L.set[s].user) v->ask=-s-1;
  else if (k==LB_COLOR && c>=3 && c<=6) l_make((int[]){1,3,4,9}[c-3]);
  else if (c==3 || (c==4 && k==LB_BRUSH)) file_pick(k==LB_GRAIN?5:c);
  else if (c>=4) l_capture(k==LB_GRAIN?5:c-2);
}
static void l_copyhex(u32 c) {
  if (copy_text) copy_text(u_f("#%02X%02X%02X",CH(c,0),CH(c,1),CH(c,2))),toast("Hex colour copied");
}
static void l_eraser(Brush b) { b.tool=T_ERASER,b.mode=0,l_pickbrush(b,-1); }
static void l_png(Brush b,int grain) {
  u8 *tmp=0; Tip t=grain?*grain_get(b.grain):b_tip(b,&tmp);
  if (!t.a) return;
  Img m={malloc((size_t)t.w*t.h*4),t.w,t.h}; Buf f={0};
  if (m.p) {
    FR(i,t.w*t.h) m.p[i]=grain?b_pattern(&t,i):t.c?unpremul(t.c[i]):(u32)t.a[i]<<24;
    png_write(&f,&m);
    if (f.cap>=0 && f.n) host_save(u_f("%s.png",*b.name?b.name:"Brush"),f.p,f.n);
  }
  free(tmp),free(m.p),free(f.p);
}
static void lib_preview(R r,const Brush *b,u32 col) {
  int f=u_tip(u_wid(r),u_f("%g px at 1:%d. Pressure stroke and full-pressure tip. Right-click for options",b->size,l_zoom(b,r.y1-r.y0))),id=ui.id;
  lib_sample(r,b,col);
  if (f&W_CLICK) u_fly(LB_BRUSH);
  if (f&W_RIGHT) {
    static const char *const actions[]={"Browse brushes","Save as new preset","Use as eraser","Restore preset","Export tip as PNG...","Tip from drawing","Colour stamp from drawing","Texture from drawing"};
    u_popup(id,(R){ui.x,ui.y,ui.x,ui.y},actions,LEN(actions),-1);
    PICS(I_BRUSHES,I_SAVEAS,T_ERASER,I_RESET,I_EXPORT,T_PENCIL,T_STAMP,I_LGRAIN);
  }
  int action=u_picked(id); if (action<0) return;
  if (!action) u_fly(LB_BRUSH);
  if (action==1) {
    int s=l_mine(LB_BRUSH);
    if (s>=0 && l_put(s,L.set[s].first+L.set[s].n,b)) l_received(s);
  }
  if (action==2) l_eraser(*b);
  if (action==3) {
    int i=A.tool<=T_ERASER?l_active[A.tool]:-1;
    if (i>=0 && i<L.n[LB_BRUSH]) lib_use(LB_BRUSH,i);
    else lib_default_brush(A.tool);
  }
  if (action==4) l_png(*b,0);
  if (action>=5) l_capture(action-2);
}
static void l_context(int k,int base,Browser *v,int item) {
  static const char *menu[24],*path[24]; static int actions[24]; static char dest[64];
  if (item>=0) {
    int t=l_target(k),n=0; v->item=item;
    snprintf(dest,64,"Copy to %s",t<0?l_kind[k].mine:L.set[t].name);
#define L_ACT(a,b,c) (menu[n]=b,path[n]=c,actions[n++]=a)
    L_ACT(0,l_fav[k][item]?"Remove from favourites":"Add to favourites",0);
    L_ACT(8,"Apply preset",0);
    L_ACT(1,dest,0);
    if (k==LB_BRUSH) { L_ACT(9,"Use as eraser",0); L_ACT(10,"Use tip only",0); L_ACT(11,"Export tip as PNG...",0); }
    if (k==LB_COLOR) {
      L_ACT(12,"Set background colour",0); L_ACT(13,"Copy hex",0);
      L_ACT(14,"Create shade ramp","Palette"); L_ACT(15,"Create harmonies","Palette");
      L_ACT(16,"Create gradient","Palette");
    }
    if (k==LB_GRAIN) L_ACT(17,"Export texture as PNG...",0);
    L_ACT(18,"Show this set","Collection"); L_ACT(2,"Export set...","Collection"); L_ACT(19,"Duplicate set...","Collection");
    if (L.set[l_setof(k,item)].user) {
      L_ACT(3,"Rename...",0); L_ACT(4,"Update from current",0);
      L_ACT(5,"Move earlier","Arrange"); L_ACT(6,"Move later","Arrange"); L_ACT(7,"Delete preset...",0);
    }
#undef L_ACT
    u_popup(base+3,(R){ui.x,ui.y,ui.x,ui.y},menu,n,-1),ui.groups=path;
    static const int icons[]={T_STAR,I_DUP,I_EXPORT,T_TEXT,I_SAVE,I_PREV,I_NEXT,I_TRASH,I_CHECK,T_ERASER,T_BRUSH,I_EXPORT,I_FILLBG,I_DUP,I_SHADES,I_F_HUE,T_GRAD,I_EXPORT,I_FOLDER,I_DOCS};
    u_pic.n=n;FR(i,n)u_pic.id[i]=icons[actions[i]];
  }
  int q=u_picked(base+3),i=v->item; if (q<0 || i<0 || i>=L.n[k]) return;
  int c=actions[q];
  if (!c) l_fav[k][i]^=1,l_changed(k);
  if (c==1) l_create(k,i,base);
  if (c==2) l_export(l_setof(k,i));
  if (c==3) l_rename(k,i,base);
  if (c==4) {
    Item x=l_current(k); char *name=(char *)&x+l_kind[k].name; strcpy(name,l_name(k,i));
    memcpy(l_at(k,i),&x,l_kind[k].size),l_changed(k);
  }
  if (c==5 || c==6) l_swap(k,i,c==5?i-1:i+1);
  if (c==7) v->ask=i+1;
  if (c==8) lib_use(k,i);
  if (c==9) l_eraser(L.brush[i]);
  if (c==10) { if (A.tool>T_SELERASE) u_tool(T_BRUSH); l_paintlayer(L.brush[i].name),A.b[A.tool].tip=L.brush[i].tip; }
  if (c==11) l_png(L.brush[i],0);
  if (c==12) u_setcol(TG_BG,L.color[i].c,W_DOWN);
  if (c==13) l_copyhex(L.color[i].c);
  if (c==14 || c==15) u_setcol(TG_FG,L.color[i].c,W_DOWN),l_make(c-11);
  if (c==16) color_set=l_setof(k,i),l_make(9);
  if (c==17) { Brush b={.grain=L.grain[i].id}; strcpy(b.name,L.grain[i].name),l_png(b,1); }
  if (c==18) l_show(k,l_setof(k,i)),l_changed(k);
  if (c==19) l_newset(k,l_setof(k,i),base);
}
static void lib_quick(R r) {
  if (empty(r)) return;
  static const u8 home[]={0,1,3,4,7,29,5,9,2,6,24,10};
  static int items[LEN(home)],rev=-1,version=-1;
  if (rev!=l_tiprev || version!=l_version) {
    int n=0; rev=l_tiprev,version=l_version;
    for (int i=0;n<LEN(home) && i<L.n[LB_BRUSH];i++) if (l_fav[LB_BRUSH][i]) items[n++]=i;
    for (int i=0;n<LEN(home);i++) if (!l_fav[LB_BRUSH][home[i]]) items[n++]=home[i];
  }
  int rows=CL((r.y1-r.y0)/DP(44),2,6);
  FR(j,rows) {
    R q={r.x0,r.y0+(r.y1-r.y0)*j/rows,r.x1,r.y0+(r.y1-r.y0)*(j+1)/rows};
    FR(x,2) {
      int i=items[j*2+x],f=l_cell(u_col(q,x,2,1),LB_BRUSH,i,0);
      if (f&W_CLICK) lib_use(LB_BRUSH,i);
      if (f&W_RIGHT) l_fav[LB_BRUSH][i]^=1,l_changed(LB_BRUSH);
    }
  }
}
static void lib_panel(int k, R r) {
  if (empty(r)) return;
  static const char *const noun[] = {"brush","swatch","gradient","texture","style","canvas"};
  Browser *v = l_view+k; R clip = u_scissor(isect(ui.clip,r));
  int prev = ui.id, base = (ui.sec * U_ID) + ((k+1) << 18), idx = 12+k+(ui.sec==Z_SHEET?6:0), list = v->list;
  int menu = -1, picked = -1, cur = 0, row = ui.big ? 38 : 21, bt = ui.big ? 40 : 23;
  ui.id = base+5;
  l_options(k,v);
  if (!v->count) { ui.id=prev,u_scissor(clip); return; }
  R head = u_cut(&r,'t',row), a = u_cut(&head,'r',bt); u_cut(&head,'r',2);
  l_more(k,base,a,v);
  if (u_tip(u_btn(u_cut(&head,'r',bt),I_PLUS,0,0),u_f("Save current %s",noun[k])) & W_CLICK) l_create(k,-1,base);
  u_cut(&head,'r',2);
  FR(i,v->count) if (v->opt[i] == (*v->query?L_ALL:v->set)) cur = i;
  int pick = u_groupcombo(head,v->menu,v->groups,v->count,cur);
  l_artmenu(v->menu,k,v->opt,0);
  if (pick >= 0) l_show(k,v->opt[pick]), l_changed(k);
  u_cut(&r,'t',3);
  if (r.y1-r.y0 >= DP(row+32) || ui.edit == base+1 || v->ask) {
    a = u_cut(&r,'t',row);
    if (v->ask) {
      int i=v->ask>0?v->ask-1:-1,s=i<0?-v->ask-1:l_setof(k,i);
      int valid=s>=0 && s<L.ns && L.set[s].kind==k && L.set[s].user;
      const char *title=valid?(i<0?L.set[s].name:l_name(k,i)):noun[k];
      u_text((R){a.x0,a.y0,a.x1-DP(bt*2),a.y1},u_f("Delete %s?",title),0,0x9c3920);
      if (u_btn(u_cut(&a,'r',bt),I_CLOSE,0,0)&W_CLICK) v->ask = 0;
      if (u_btn(u_cut(&a,'r',bt),I_CHECK,0,0)&W_CLICK && v->ask && valid) {
        if (v->ask<0) l_setdel(-v->ask-1);
        else { int i=v->ask-1; l_splice(l_setof(k,i),i,-1); }
        l_changed(k), v->ask=0;
      }

    } else if (ui.edit == base+1) {
      char b[40]; int i = v->edit;
      if (u_edit(a,base+1,b,i<0 || k==LB_BRUSH || k==LB_CANVAS ? 40 : 28)==2 && *b && i<L.n[k]) {
        if (i<0 && -i<=L.ns) strcpy(L.set[-i-1].name,b),l_version++;
        else if (i>=0) {
          if (k==LB_BRUSH) FR(t,LEN(l_active)) if (l_active[t]==i) strcpy(A.b[t].name,b);
          strcpy(l_name(k,i),b);
        }
        l_changed(k);
      }
    } else {
      if (u_tip(u_btn(u_cut(&a,'r',bt),list?I_GRID:I_MENU,0,FLAT),list?"Grid view":"List view") & W_CLICK) list = v->list ^= 1, l_reset(k), l_changed(k);
      int fav = v->set == L_FAV && !*v->query;
      if (u_tip(u_btn(u_cut(&a,'r',bt),T_STAR,0,FLAT|fav),fav?"Return to previous set":"Favourites") & W_CLICK) {
        if (fav) {
          l_show(k,v->prev),memcpy(v->query,v->saved,sizeof v->query);
          FR(j,2) u_sc[12+k+6*j].off=v->offset[j];
        } else l_show(k,L_FAV);
        l_changed(k);
      }
      u_cut(&a,'r',2);
      if (*v->query && u_btn(u_cut(&a,'r',bt),I_CLOSE,0,FLAT)&W_CLICK) *v->query = 0, l_reset(k);
      ui.id = base+18; if (u_field(a,v->query,sizeof v->query,u_f("Search %d",L.n[k]))) l_reset(k);
    }
    u_cut(&r,'t',3);
  }
  if (v->changed) l_options(k,v);
  if (!empty(r)) {
    u_sunk(r,1); r = u_in(r,ui.lw); R old = ui.clip, q = u_scroll(idx,r);
    int cw = list ? 240 : k == LB_COLOR ? (ui.big?34:17) : ui.big?106:k==LB_BRUSH?80:90;
    int cols = MAX(1,(r.x1-r.x0-DP(ui.big?0:10))/DP(cw)), rows = (v->n+cols-1)/cols;
    int split=0,h = DP(list ? (ui.big?42:26) : ui.big?63:44);
    if (k == LB_BRUSH && !list && !*v->query && v->set>=0 && !strncmp(L.set[v->set].group,"Play",4)) h = DP(ui.big?78:63);
    if (k==LB_BRUSH) {
      if (!list && cols>2) cols=CL((r.x1-r.x0)/DP(116),2,7);
      cols=MIN(9,cols),rows=(v->n+cols-1)/cols; int visible=MIN(list?48:7,80/cols); h=MAX(h,(r.y1-r.y0+visible-1)/visible);
    }
    if (k == LB_COLOR && !list) {
      if (v->set>=0 && !*v->query) {
        int group=c_columns(v->n); cols=c_fit(group,cols);
        if (cols<group && !(group%cols)) split=group/cols;
      } else cols=MIN(16,cols);
      rows = (v->n+cols-1)/cols, h = CL((r.x1-r.x0)/cols,DP(ui.big?32:17),DP(ui.big?44:30));
    }
    int start = MAX(0,(r.y0-q.y0)/h), end = MIN(rows,(r.y1-q.y0+h-1)/h);
    if (!v->n) u_text(u_in(r,DP(4)),*v->query?"No matches":v->set==L_FAV?(ui.big?"Hold a preset to star it":"Right-click a preset to star it"):v->set==L_USED?"No recent presets":"No presets yet",1,DIM);
    for (int y = start; y < end; y++) {
      R line = {q.x0,q.y0+y*h,q.x1,q.y0+(y+1)*h};
      if (split && y && !(y%split)) line.y0+=DP(2);
      FR(x,cols) {
        int at = y*cols+x; if (at >= v->n) break;
        int i = v->id[at]; ui.id = base+32+at;
        int f = l_cell(u_col(line,x,cols,0),k,i,list);
        if (f&W_RIGHT) menu = i;
        if (f&W_CLICK) picked = i;
      }
    }
    q.y0 += rows*h, ui.id = base+26, u_scrolled(idx,r,q,old);
    if (picked >= 0) { lib_use(k,picked); if (ui.big || ui.dbl) ui.fly = ui.sheet = 0; }
    l_context(k,base,v,menu);
  }
  ui.id = prev+1, u_scissor(clip);
}
static void lib_init(void) {
  colors_init(), brushes_init(), l_presets();
  FR(t,LEN(l_active)) l_active[t]=b_home[t];
  FR(k, LB_N) l_show(k,l_setof(k,0)), l_view[k].list = k == LB_CANVAS;
  l_own[0] = B_TIPS, l_own[1] = LEN(b_grains);
}
static int lib_palette(const Color **s) {
  Set *p=L.set+color_set;
  if (!p->n) p=L.set+l_setof(LB_COLOR,0);
  if (s) *s=L.color+p->first;
  return p->n;
}
static struct { const Color *c; const u32 *p; int n,axis,*order; u32 rev; u32 *key; u16 *index; } l_map;
static u32 l_mapcol(int i) { return l_map.p?l_map.p[i]:l_map.c[i].c; }
static int l_compare(const void *x,const void *y) {
  int i=*(const int *)x,j=*(const int *)y;
  int a=CH(l_mapcol(i),l_map.axis),b=CH(l_mapcol(j),l_map.axis);
  return a!=b?a-b:i-j;
}
static void l_split(int *a,int n,int axis) {
  if (n<=8) return;
  l_map.axis=axis,qsort(a,n,sizeof *a,l_compare);
  int m=n/2; axis=(axis+1)%3;
  l_split(a,m,axis),l_split(a+m+1,n-m-1,axis);
}
static int l_near(const int *a,int n,u32 c,int axis,int *best,int pick) {
  static const int w[]={3,6,2};
  while (n) {
    int m=n<=8?0:n/2, id=a[m]; u32 p=l_mapcol(id);
    int r=(int)CH(c,0)-(int)CH(p,0),g=(int)CH(c,1)-(int)CH(p,1),b=(int)CH(c,2)-(int)CH(p,2);
    int d=3*r*r+6*g*g+2*b*b;
    if (d<*best || (d==*best && id<pick)) *best=d,pick=id;
    if (!m) { a++,n--; continue; }
    int z=axis==0?r:axis==1?g:b, bound=w[axis]*z*z,next=(axis+1)%3;
    pick=l_near(z<0?a:a+m+1,z<0?m:n-m-1,c,next,best,pick);
    if (bound>*best) break;
    if (z<0) a+=m+1,n-=m+1; else n=m;
    axis=next;
  }
  return pick;
}
static int l_lookup(u32 c,const Color *s,const u32 *pal,int n,u32 rev) {
  if(s!=l_map.c || pal!=l_map.p || n!=l_map.n || l_map.rev!=rev) {
    if ((!l_map.key && !(l_map.key=malloc(4096*4))) || (!l_map.index && !(l_map.index=malloc(4096*2))) ||
        !resize_array(&l_map.order,n,sizeof(int))) {
      int best=1<<30,id=0;
      FR(i,n) {
        u32 p=pal?pal[i]:s[i].c; int r=(int)CH(c,0)-(int)CH(p,0),g=(int)CH(c,1)-(int)CH(p,1),b=(int)CH(c,2)-(int)CH(p,2);
        int d=3*r*r+6*g*g+2*b*b; if (d<best) best=d,id=i;
      }
      return id;
    }
    l_map.c=s,l_map.p=pal,l_map.n=n,l_map.rev=rev;
    memset(l_map.key,0,4096*4);
    FR(i,n) l_map.order[i]=i;
    l_split(l_map.order,n,1);
  }
  c|=0xff000000;
  int h=(c*0x9e3779b1u)>>20;
  if (l_map.key[h]!=c) {
    int best=1<<30;
    l_map.index[h]=l_near(l_map.order,n,c,1,&best,0),l_map.key[h]=c;
  }
  return l_map.index[h];
}
static int lib_nearest(u32 c) { const Color *s;int n=lib_palette(&s);return l_lookup(c,s,0,n,l_colorrev); }
static int lib_fixed(const FxAsset *p,u32 c) { return l_lookup(c,0,p->p,p->w,p->serial); }
static u32 lib_shade(u32 c,int steps) {
  const Color *s; int n=lib_palette(&s),i=lib_nearest(c);
  return s[CL(i+CL(steps,-n,n),0,n-1)].c;
}
static void lib_quantize(Img m,int mode) {
  if (!m.p || !z_dim(m.w,m.h)) return;
  const Color *pal; lib_palette(&pal);
  static const u8 bayer[]={0,48,12,60,3,51,15,63,32,16,44,28,35,19,47,31,8,56,4,52,11,59,7,55,40,24,36,20,43,27,39,23,2,50,14,62,1,49,13,61,34,18,46,30,33,17,45,29,10,58,6,54,9,57,5,53,42,26,38,22,41,25,37,21};
  int row=(m.w+2)*3; int16_t *buf=mode==2?calloc(2*row,sizeof *buf):0;
  if (mode==2 && !buf) return;
  FR(y,m.h) {
    int16_t *line=buf?buf+row*(y&1):0,*next=buf?buf+row*(1-(y&1)):0;
    int step=buf&&(y&1)?-1:1;
    if (next) memset(next,0,row*sizeof *next);
    for (int x=step>0?0:m.w-1;(u32)x<m.w;x+=step) {
      u32 *q=m.p+y*m.w+x,c=*q; if (!(c>>24)) continue;
      int off=(x+1)*3;
      if (buf) {
        int v[3]; FR(i,3) v[i]=CL((int)CH(c,i)+((line[off+i]+8)>>4),0,255);
        c=RGBA(v[0],v[1],v[2],255);
      }
      u32 p=pal[lib_nearest(c)].c;
      if (mode==1 && ((c^p)&0xffffff)) {
        int d[3],v[3],mx=0;
        FR(i,3) d[i]=(int)CH(c,i)-(int)CH(p,i),mx=MAX(mx,abs(d[i]));
        int scale=MAX(2,148/mx);
        FR(i,3) v[i]=CL((int)CH(p,i)+scale*d[i],0,255);
        u32 z=pal[lib_nearest(RGBA(v[0],v[1],v[2],255))].c;
        int dot=0,len=0;
        FR(i,3) { int u=(int)CH(z,i)-(int)CH(p,i),w=i==0?3:i==1?6:2; dot+=w*u*d[i],len+=w*u*u; }
        if (128*dot>(2*bayer[(x&7)+(y&7)*8]+1)*len) p=z;
      } else if (buf) FR(i,3) {
        int d=(int)CH(c,i)-(int)CH(p,i),j=off+i;
        line[j+3*step]+=7*d,next[j-3*step]+=3*d,next[j]+=5*d,next[j+3*step]+=d;
      }
      *q=(*q&0xff000000)|(p&0xffffff);
    }
  }
  free(buf);
}
static inline float l_linear(float v) { return v<=.04045f?v/12.92f:powf((v+.055f)/1.055f,2.4f); }
static inline F4 l_oklab(F4 v,int fast) {
  F4 x=v[0]*(F4){.4122215f,.2119035f,.0883025f}+v[1]*(F4){.5363325f,.6806995f,.2817188f}+v[2]*(F4){.051446f,.107397f,.6299787f},q={0};
  if(fast) {
    x+=1e-27f;
    q=(F4)((I4)x/3+709921077);
    FR(i,2) { F4 t=q*q*q;q*=(t+2*x)/(2*t+x); }
  } else FR(i,3)q[i]=cbrtf(x[i]);
  float l=q[0],m=q[1],s=q[2];
  return (F4){.210454f*l+.793618f*m-.004072f*s,1.977998f*l-2.428592f*m+.450594f*s,.025904f*l+.782772f*m-.808676f*s,v[3]};
}
static F4 l_lab(u32 c) {
  F4 v=r_in(c)/255;
  FR(i,3)v[i]=l_linear(v[i]);
  return l_oklab(v,0);
}
static inline F4 l_rgb(F4 v) {
  F4 rgb={0}; float lo=0,hi=1,k=1;
  FR(i,9) {
    F4 f=r_all(v[0])+k*(v[1]*(F4){.396338f,-.105561f,-.089484f}+v[2]*(F4){.215804f,-.063854f,-1.291486f});
    f=f*f*f;
    rgb=f[0]*(F4){4.076742f,-1.268438f,-.004196f}+f[1]*(F4){-3.307712f,2.609757f,-.703419f}+f[2]*(F4){.23097f,-.341319f,1.707615f};
    if (MIN(rgb[0],MIN(rgb[1],rgb[2]))>=-.0001f && MAX(rgb[0],MAX(rgb[1],rgb[2]))<=1.0001f) {
      if (!i) break;
      lo=k;
    } else hi=k;
    k=(lo+hi)*.5f;
  }
  return rgb;
}
static u32 l_srgb(F4 v) {
  F4 rgb=l_rgb(v);
  FR(j,3) rgb[j]=rgb[j]<=.0031308f?rgb[j]*12.92f:1.055f*powf(rgb[j],1/2.4f)-.055f;
  rgb[3]=v[3]; return r_out(rgb*255);
}
static u32 l_tone(F4 v,u32 base,int i,int n) {
  int mid=(int)(v[0]*(n-1)+.5f);
  if (i==mid) return base;
  int dark=i<mid; float t=(dark?mid-i:i-mid)/((dark?mid:n-1-mid)+.75f);
  F4 edge=dark?(F4){.025f,.003f,-.013f,v[3]}:(F4){1,0,0,v[3]};
  return l_srgb(v+(edge-v)*t);
}
typedef struct { int base,n,axis,span; } LPBox;
static void l_range(u32 *p,LPBox *b) {
  int lo[3]={255,255,255},hi[3]={0};
  FR(j,b->n) {
    u32 v=p[b->base+j]; FR(i,3) { int a=CH(v,i); lo[i]=MIN(lo[i],a),hi[i]=MAX(hi[i],a); }
  }
  b->span=0;
  FR(i,3) {
    int d=(hi[i]-lo[i])*(i==0?4:i==1?5:3);
    if (d>b->span) b->axis=i,b->span=d;
  }
}
static int l_reduce(u32 *p,int n,Color *out,int max) {
  if (!n) return 0;
  LPBox boxes[256]={{0,n}}; int count=1;
  l_range(p,boxes);
  while (count<max && count<256) {
    double score=0; int id=-1;
    FR(i,count) {
      double s=(double)boxes[i].span*boxes[i].span*sqrtf(boxes[i].n);
      if (s>score) score=s,id=i;
    }
    if (id<0) break;
    LPBox *b=boxes+id,*q=boxes+count++; int ch=b->axis, hist[256]={0};
    u32 *a=p+b->base;
    FR(i,b->n) hist[CH(a[i],ch)]++;
    int mid=0,sum=0;
    while (mid<255 && sum+hist[mid]<(b->n+1)/2) sum+=hist[mid++];
    if (sum+hist[mid]==b->n) mid--;
    int j=0;
    FR(i,b->n) if ((int)CH(a[i],ch)<=mid) { u32 c=a[j]; a[j++]=a[i],a[i]=c; }
    *q=(LPBox){b->base+j,b->n-j},b->n=j;
    l_range(p,b),l_range(p,q);
  }
  FR(i,count) {
    LPBox *b=boxes+i; int sum[3]={0};
    FR(j,b->n) FR(k,3) sum[k]+=CH(p[b->base+j],k);
    FR(k,3) sum[k]=(sum[k]+b->n/2)/b->n;
    out[i]=(Color){RGBA(sum[0],sum[1],sum[2],255)};
  }
  return count;
}
static int l_extract(Color *out,int cap) {
  int step=(MAX(D.w,D.h)+767)/768,n=0;
  Surf s=r_surf((D.w+step-1)/step,(D.h+step-1)/step);
  if (!s.p) return 0;
  render_sym(D.cur,D.f,(M){1.f/step,0,0,1.f/step},1,&s);
  FR(y,s.h) FR(x,s.w) {
    u32 c=s.p[y*s.w+x];
    if ((c>>24)>=8 && (!D.sel || D.sel[y*step*D.w+x*step])) s.p[n++]=unpremul(c);
  }
  n=l_reduce(s.p,n,out,cap);
  return free(s.p),n;
}
typedef struct { float key; int i; } LSort;
static int l_order(const void *a,const void *b) {
  const LSort *x=a,*y=b;
  return x->key<y->key?-1:x->key>y->key?1:x->i-y->i;
}
static void l_sort(Color *c,int n,int mode) {
  LSort *key=malloc(n*sizeof *key); Color *old=malloc(n*sizeof *old);
  if (key && old) {
    FR(i,n) {
      F4 a=l_lab(c[i].c); float h=atan2f(a[2],a[1]);
      key[i]=(LSort){mode==2?-i:mode==1?a[0]:hypotf(a[1],a[2])<.02f?a[0]-2:h<0?h+6.2831853f:h,i};
    }
    qsort(key,n,sizeof *key,l_order),memcpy(old,c,n*sizeof *old);
    FR(i,n) c[i]=old[key[i].i];
  }
  free(old),free(key);
}
static int l_palette(const char *title,const Color *c,int n) {
  if (n<=0 || n>65535 || L.n[LB_COLOR]>L_COLOURS-n || L.ns>=L_SETS) return toast("Palette library full"),0;
  char label[40]; c_copy(label,sizeof label,title,strlen(title));
  int s=l_append(LB_COLOR,"Mine",label,n);
  if (s<0) return 0;
  memcpy(L.color+L.set[s].first,c,n*sizeof *c);
  return l_show(LB_COLOR,s),l_changed(LB_COLOR),u_sc[24].off=0,1;
}
static int l_editable(void) {
  Set *s=L.set+color_set;
  if (s->user) return 1;
  Color *a=malloc(s->n*sizeof *a); if (!a) return 0;
  memcpy(a,L.color+s->first,s->n*sizeof *a);
  int ok=l_palette(u_f("%.30s copy",s->name),a,s->n);
  return free(a),ok;
}
static const char *const l_make_names[]={"Extract 16 colours","Extract 32 colours","Extract 64 colours","Shades of foreground","Colour harmonies","Blend both colours","Sort by hue","Sort by lightness","Reverse palette","Make a gradient"};
static void l_make(int action) {
  Set set=L.set[color_set]; Color tmp[64]={0}; int n=0;
  const char *label=l_make_names[action]; u32 fg=A.col[0],bg=A.col[1];
  if (action<3) {
    n=l_extract(tmp,16<<action);
    if (!n) { toast("Draw or select some colours first"); return; }
    label=u_f("%s %d",D.sel?"Selection":"Drawing",n),l_sort(tmp,n,0);
  } else if (action<6) {
    F4 a=l_lab(fg),b=l_lab(bg);
    if (action==3) {
      FR(i,15) tmp[n++].c=l_tone(a,fg,i,15);
    } else if (action==4) {
      static const float angle[]={0,-30,30,120,-120,180};
      FR(j,6) {
        float h=atan2f(a[2],a[1])+angle[j]*.017453293f,r=MAX(.095f,hypotf(a[1],a[2]));
        F4 c=j?(F4){CL(a[0],.4f,.78f),r*cosf(h),r*sinf(h),a[3]}:a;
        u32 base=j?l_srgb(c):fg;
        FR(i,7) tmp[n++].c=l_tone(c,base,i,7);
      }
    } else FR(i,16) tmp[n++].c=l_srgb(a+(b-a)*(i/15.f));
    label=u_f("%s %02X%02X%02X",action==3?"Shades":action==4?"Harmony":"Blend",CH(fg,0),CH(fg,1),CH(fg,2));
  } else if (action<9) {
    if (!set.n) return;
    Color *a=malloc(set.n*sizeof *a); if (!a) return;
    memcpy(a,L.color+set.first,set.n*sizeof *a),l_sort(a,set.n,action-6);
    l_palette(u_f("%.27s %s",set.name,action==6?"Hue":action==7?"Light":"Reverse"),a,set.n),free(a); return;
  } else {
    if (set.n<2) { toast("Choose at least two colours"); return; }
    Grad g=l_stops(set);
    int s=l_mine(LB_GRAD);
    if (s>=0 && l_put(s,L.set[s].first+L.set[s].n,&g)) l_received(s);
    return;
  }
  l_palette(label,tmp,n);
}
static void lib_pixel(R r) {
  if (empty(r)) return;
  static int boot,item;
  if (!boot) { boot=1; if (color_set==l_setof(LB_COLOR,0)) l_show(LB_COLOR,c_sprite); }
  int prev=ui.id,base=ui.sec*U_ID+(7<<18),k=LB_COLOR;
  Browser *v=l_view+k; l_options(k,v); if (!v->count) return; ui.id=base;
  int bar=ui.big?38:21,bt=ui.big?39:23,cur=3;
  R clip=u_scissor(isect(ui.clip,r)),head=u_cut(&r,'t',bar),a=u_cut(&head,'r',bt);
  int cmd=-1;
  if (u_tip(u_btn(a,I_SLIDERS,0,0),"Palette tools, import and export")&W_CLICK) {
    static const char *menu[16];
    FR(i,LEN(l_make_names)) menu[i]=l_make_names[i];
    menu[10]="Map layer to palette...",menu[11]="Import palette...",menu[12]="Export palette...",menu[13]="Manage palettes...";
    u_popup(base+32,a,menu,14,-1);
    PICS(I_PAINTS,I_SWATCHES,I_PIXELSET,I_SHADES,I_F_HUE,I_F_CA,I_F_VIBRANCE,I_F_BRIGHT,I_SWAP,T_GRAD,I_PMAP,I_IMPORT,I_EXPORT,I_SLIDERS);
  }
  cmd=u_picked(base+32);
  u_cut(&head,'r',2);
  if (u_tip(u_btn(u_cut(&head,'r',bt),I_PLUS,0,0),"Add foreground colour")&W_CLICK) cmd=14;
  u_cut(&head,'r',2);
  for (int i=3;i<v->count;i++) if (v->opt[i]==color_set) cur=i;
  int z=u_groupcombo(head,v->menu+3,v->groups+3,v->count-3,cur-3);
  l_artmenu(v->menu+3,k,v->opt+3,0);
  if (z>=0) l_show(k,v->opt[z+3]),l_changed(k);
  Set set=L.set[color_set]; int n=set.n;
  u_cut(&r,'t',4);
  int pick=n?lib_nearest(A.col[0]):-1;
  R status={0},tones={0};
  if (r.y1-r.y0>DP(bar+44)) status=u_cut(&r,'b',bar);
  if (r.y1-r.y0>DP(bar+80)) { tones=u_cut(&r,'b',bar),u_cut(&r,'b',4); }
  int over=pick,pressed=-1,drag=-1,drop=-1;
  if (!empty(r)) {
    u_sunk(r,1); R box=u_in(r,ui.lw),old=ui.clip,q=u_scroll(24,box);
    int group=c_columns(n),cols=c_fit(group,(box.x1-box.x0-DP(10))/DP(ui.big?32:17));
    int split=cols<group && !(group%cols)?group/cols:0;
    int rows=(n+cols-1)/cols,h=CL((q.x1-q.x0)/cols,DP(ui.big?32:17),DP(ui.big?52:30));
    if (rows && (box.y1-box.y0)/rows>=DP(ui.big?30:16) && (box.y1-box.y0)/rows<h) h=(box.y1-box.y0)/rows;
    int first=MAX(0,(box.y0-q.y0)/h),end=MIN(rows,(box.y1-q.y0+h-1)/h);
    for (int j=first;j<end;j++) FR(i,cols) {
      int at=j*cols+i; if (at>=n) break;
      ui.id=base+64+at;
      Color *x=L.color+set.first+at;
      R tile=u_col((R){q.x0,q.y0+j*h,q.x1,q.y0+(j+1)*h},i,cols,0);
      if (split && j && !(j%split)) tile.y0+=DP(2);
      u32 c=x->c; int f=u_wid(tile);
      if (ui.hot==ui.id) {
        over=at;
        u_tip(f,u_f("%d  %s  #%02X%02X%02X",at,x->name,CH(c,0),CH(c,1),CH(c,2)));
      }
      if (pick==at || ui.hot==ui.id) u_chip(tile,c,1);
      else { u32 pair[]={c,c}; u_ramp(tile,pair,2); }
      if (f&W_CLICK) pressed=at;
      if (!ui.big && f&W_UP && ui.act>=base+65 && ui.act<base+65+n && ui.act!=ui.id) drag=ui.act-base-65,drop=at;
      if (f&W_RIGHT) {
        static const char *const menu[]={"Use as background","Replace with foreground","Insert foreground","Remove colour","Copy hex","Create shade ramp","Create harmonies","Toggle favourite"};
        item=at,u_popup(base+33,(R){ui.x,ui.y,ui.x,ui.y},menu,LEN(menu),-1);
        PICS(I_FILLBG,I_FILLFG,I_PLUS,I_MINUS,I_DUP,I_SHADES,I_F_HUE,T_STAR);
      }
    }
    q.y0+=rows*h,ui.id=base+8,u_scrolled(24,box,q,old);
    if (!n) u_text(box,"Add your first colour",1,DIM);
  }
  if (!empty(status)) {
    u_text(u_cut(&status,'r',ui.big?82:68),u_f("%d colours",n),2,DIM);
    if (over>=0) {
      u32 c=L.color[set.first+over].c;
      u_chip(u_in(u_cut(&status,'l',bar),ui.lw),c,0),status.x0+=DP(4);
      u_text(status,u_f("%d   #%02X%02X%02X",over,CH(c,0),CH(c,1),CH(c,2)),0,TXT);
    }
  }
  if (!empty(tones)) {
    static u32 shades[9],last; static int center,size;
    int count=ui.big?7:9;
    if (size!=count || last!=A.col[0]) {
      F4 color=l_lab(last=A.col[0]); size=count,center=(int)(color[0]*(count-1)+.5f);
      FR(i,count) shades[i]=l_tone(color,last,i,count);
    }
    FR(i,count) {
      R chip=u_col(tones,i,count,1); u32 c=shades[i];
      int f=u_tip(u_wid(chip),u_f("Shade  #%02X%02X%02X",CH(c,0),CH(c,1),CH(c,2)));
      u_chip(chip,c,i==center || (f&W_HOT));
      if (f&W_CLICK) u_setcol(TG_FG,c,W_DOWN);
    }
  }
  int act=u_picked(base+33);
  if (pressed>=0) lib_use(k,set.first+pressed);
  if (drag>=0 && l_editable()) {
    int i=L.set[color_set].first;
    l_swap(k,i+drag,i+drop);
  }
  if (act==0 && item<n) u_setcol(TG_BG,L.color[set.first+item].c,W_DOWN);
  if (act==4 && item<n) l_copyhex(L.color[set.first+item].c);
  if ((act==5 || act==6) && item<n) u_setcol(TG_FG,L.color[set.first+item].c,W_DOWN),l_make(act-2);
  if (act==7 && item<n) l_fav[k][set.first+item]^=1,l_changed(k);
  if ((cmd==14 || (act>0 && act<4 && item<n)) && l_editable()) {
    int at=L.set[color_set].first+(cmd==14?n:item);
    if (act==1) L.color[at]=(Color){A.col[0]};
    else if (act==3) l_splice(color_set,at,-1);
    else if (n<65535 && L.n[k]<L_COLOURS) l_put(color_set,at,&(Color){A.col[0]});
    else toast("Palette full");
    l_changed(k);
  }
  if (cmd>=0 && cmd<10) l_make(cmd);
  if (cmd==10) ui.cmd=UC_PMAP+1;
  if (cmd==11) file_pick(0);
  if (cmd==12) { Buf b={0}; if (c_gpl(&b)) host_save(u_f("%s.gpl",set.name),b.p,b.n); free(b.p); }
  if (cmd==13) l_show(k,color_set),u_fly(k);
  ui.id=prev+1,u_scissor(clip);
}
