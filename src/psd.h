static const char *const p_blend[] = {"norm","mul ","scrn","over","lddg","lbrn","lLit","dark","lite","diff","hLit","sLit","hue ","sat ","colr","div ","idiv","smud","fsub","fdiv","lum ","vLit","pLit","hMix","dkCl","lgCl","pass"};
static int p_mark(Buf *b, int big) { put(b, 0, big ? 8 : 4); return b->n; }
static void p_at(Buf *b, int i, int k) { if (b->cap >= 0 && i >= 4 && i <= b->n) FR(j, 4) b->p[i - 4 + j] = (u32)k >> (24 - j * 8); }
static void p_len(Buf *b, int i) { p_at(b, i, b->n - i); }
static void p_pack(Buf *b, const u8 *p, int w) {
  for (int i = 0, e; i < w; i = e) {
    int end = MIN(w, i + 128); e = i + 1;
    while (e < end && p[e] == p[i]) e++;
    if (e - i > 2) put8(b, 1 - (e - i)), put8(b, p[i]);
    else {
      while (e < end && (e + 2 >= w || p[e] != p[e + 1] || p[e] != p[e + 2])) e++;
      put8(b, e - i - 1), put(b, p + i, e - i);
    }
  }
}
static int p_emit(Buf *b, const Img *m, int first, int nc, int big) {
  if (b->cap < 0 || !io_ok() || (m->p && !z_dim(m->w,m->h))) return b->cap=-1,0;
  int start = b->n, sz = big ? 4 : 2, len = m->h * nc * sz; put16b(b, m->p != 0); if (!m->p) return 2;
  int tab = b->n; put(b, 0, len); if (b->cap<0) return 0; u8 line[IMG_MAX];
  FR(c, nc) FR(y, m->h) {
    const u32 *p = first == -2 ? 0 : m->p + (size_t)y * m->w; int ch = (first + c) & 3, at = b->n;
    if (!p) memcpy(line, (const u8 *)m->p + (size_t)y * m->w, m->w);
    else if (nc == 4 && ch < 3) { FR(x, m->w) line[x] = (CH(p[x], ch) * (p[x] >> 24) + 127) / 255 + 255 - (p[x] >> 24); }
    else { FR(x, m->w) line[x] = CH(p[x], ch); }
    p_pack(b, line, m->w); if (b->cap < 0) return 0;
    FR(i, sz) b->p[tab++] = (b->n - at) >> (sz - 1 - i) * 8;
  }
  return b->n - start;
}
#include "psdmask.h"
static void pe_ranges(Buf *,const LayerStyle *),pe_write(Buf *,int,const LayerStyle *),pe_patterns(Buf *);
static void pt_write(Buf *,const Layer *);
static void p_record(Buf *b, Buf *data, int i, int type, int big) {
  const Layer *l = type == 3 ? &(Layer){.name = "</Layer group>", .op = 255, .vis = 1} : J_LAY(i);
  int x = 0, y = 0; Img a = type ? (Img){0} : j_paint(i, D.f, &x, &y, 2);
  if (!type && !a.p) { b->cap = -1; return; }
  u8 *mask=l->mask;
  if(!mask && l->path.c) {
    Layer q=*l;q.pdensity=100,q.pfeather=0;
    mask=r_mask(0);
    if(!mask || !path_clip(&q,ID,0,mask)){free(a.p);r_unmask(mask);b->cap=-1;return;}
  }
  put32b(b, y), put32b(b, x), put32b(b, y + a.h), put32b(b, x + a.w), put16b(b, 4 + !!mask);
  FR(k, 4) { put16b(b, k - 1); if (big) put32b(b, 0); put32b(b, p_emit(data, &a, k - 1, 1, big)); }
  if (mask) { put16b(b, -2); if (big) put32b(b, 0); put32b(b, p_emit(data, &(Img){(u32 *)mask, D.w, D.h}, -2, 1, big)); }
  if(mask!=l->mask)r_unmask(mask);
  free(a.p), put(b, "8BIM", 4), put(b, type ? "norm" : p_blend[l->blend], 4), put8(b, l->op), put8(b, l->clip), put8(b, 8 | l->alock | !l->vis << 1 | (type ? 16 : 0)), put8(b, 0);
  int extra = p_mark(b, 0), n = strlen(l->name);
  pm_header(b,l);
  pe_ranges(b,l->style), put8(b, n), put(b, l->name, n), put(b, 0, (3 - n) & 3);
  pe_write(b,i,l->style);
  if(!type)pt_write(b,l);
  if (type) put(b, "8BIMlsct", 8), put32b(b, 12), put32b(b, type), put(b, "8BIM", 4), put(b, p_blend[l->blend], 4);
  if (l->lock || l->alock) put(b, "8BIMlspf", 8), put32b(b, 4), put32b(b, (l->lock ? 0x80000000u : 0) | l->alock);
  pm_write(b,l);
  put(b, "8BIMluni", 8); int a0 = p_mark(b, 0), words = c_u16(0, l->name) - 1;
  put32b(b, words), c_u16(b, l->name);
  if (!(words & 1) && b->cap >= 0) b->n -= 2;
  p_len(b, a0), p_len(b, extra);
}
static int p_layer_data(Buf *b, int big, int alpha) {
  int count = CS.nl - J_LO;
  FR(i, CS.nl) count += CS.l[i].kind == L_FOLDER;
  if (!io_ok() || count < 1 || count > 32767 || !z_dim(D.w,D.h)) return 0;
  int inner = b->n, depth = 0; Buf data = {0}; put16b(b, alpha ? -count : count);
  for (int i = J_LO; i < CS.nl && b->cap >= 0 && data.cap >= 0; i++) {
    const Layer *l = J_LAY(i); int group = l->kind == L_FOLDER;
    while (depth < l->depth + group) p_record(b, &data, i, 3, big), depth++;
    p_record(b, &data, i, group ? 2 - !!l->open : 0, big), depth = l->depth;
  }
  if (b->cap < 0 || data.cap < 0 || !io_ok()) return free(data.p),0;
  put(b, data.p, data.n), free(data.p);
  put(b, 0, (inner - b->n) & 3);
  return b->cap >= 0;
}
static int p_psd(Buf *),p_psb(Buf *);
static int p_save(Buf *b, int big) {
  if(j_groups())return j_effects(b,big?p_psb:p_psd,0);
  int alpha = D.bg >> 24 != 255;
  put(b, "8BPS", 4), put16b(b, big + 1), put(b, 0, 6), put16b(b, 3 + alpha), put32b(b, D.h), put32b(b, D.w), put16b(b, 8), put16b(b, 3), put(b, 0, 8);
  int outer = p_mark(b, big), inner = p_mark(b, big);
  if (!p_layer_data(b, big, alpha)) return 0;
  p_len(b, inner), put32b(b, 0), pe_patterns(b), p_len(b, outer);
  Img m = i2_flat(); if (!m.p) return 0;
  return p_emit(b, &m, 0, 3 + alpha, big), free(m.p), b->cap >= 0 && io_ok();
}
static int p_psd(Buf *b) { return p_save(b, 0); }
static int p_psb(Buf *b) { return p_save(b, 1); }
typedef struct { int big, w, h, depth, mode, nc, alpha, fx, preview; u32 pal[256]; Rd patterns; } PFile;
typedef struct {
  Rd path; int pdensity,mchannel; float pfeather;
  R box, mr; int op, flags, type, mode, clip, nc, id[64], size[64], lock, bg, mf, density; char name[128];
  Rd style,legacy,ranges,text; int fill;
} PLayer;
static int p_size(Rd *r, int big) {
  if (big && rd32b(r)) return r->err = 1, -1;
  u32 n = rd32b(r); if (n > MEM_MAX) return r->err = 1, -1;
  return n;
}
static Rd p_read(Rd *r, int big) {
  int n = p_size(r, big); const u8 *p = rdn(r, n);
  return (Rd){p, p ? n : 0, 0, !p};
}
static R p_box(Rd *r) {
  R a; a.y0 = (int)rd32b(r), a.x0 = (int)rd32b(r), a.y1 = (int)rd32b(r), a.x1 = (int)rd32b(r);
  if (a.x0 < -10000000 || a.y0 < -10000000 || a.x1 > 10000000 || a.y1 > 10000000 || a.x0 > a.x1 || a.y0 > a.y1) r->err = 1;
  return r->err ? (R){0} : a;
}
static int p_mode(const u8 *id) {
  if (!id) return 0;
  FR(i, LEN(p_blend)) if (!memcmp(id, p_blend[i], 4)) return i;
  return 0;
}
static const u8 *p_block(Rd *r, int big, Rd *b, int align) {
  if (r->n - r->i < 12 || r->err) return 0;
  const u8 *id = rdn(r, 8);
  if (!id || (memcmp(id, "8BIM", 4) && memcmp(id, "8B64", 4))) return 0;
  const char *keys = "LMskLr16Lr32LayrMt16Mt32MtrnAlphFMsklnk2FEidFXidPxSD";
  int wide = 0; if (big) for (; *keys; keys += 4) if (!memcmp(id + 4, keys, 4)) wide = 1;
  *b = p_read(r, wide); if (!b->p) return 0;
  rdn(r, -b->n & (align - 1)); return id + 4;
}
static int p_info(Rd *r, PLayer *l, PFile *p) {
  int big = p->big;
  l->box = p_box(r), l->nc = rd16b(r); if (r->err || l->nc > LEN(l->id)) return 0;
  FR(i, l->nc) l->id[i] = (int16_t)rd16b(r), l->size[i] = p_size(r, big);
  const u8 *sig = rdn(r, 4); if (!sig || memcmp(sig, "8BIM", 4)) return 0;
  const u8 *blend = rdn(r, 4); l->mode = p_mode(blend); if (blend && !l->mode && memcmp(blend,"norm",4)) p->fx = 1;
  l->op = rd8(r), l->clip = !!rd8(r), l->flags = rd8(r), rd8(r);
  Rd ext = p_read(r, 0), mask = p_read(&ext, 0); l->pdensity=l->density=255,l->mchannel=-2;
  if (mask.n >= 18) {
    l->mr = p_box(&mask), l->bg = rd8(&mask), l->mf = rd8(&mask);
    int flags=l->mf,real=0;
    FR(i,l->nc)if(l->id[i]==-3)real=1;
    if(real && mask.n>=36) {
      int f=rd8(&mask),bg=rd8(&mask); R a=p_box(&mask);
      if(flags&8)l->mr=a,l->mf=f,l->bg=bg,l->mchannel=-3;
    }
    if(flags&16) {
      int bits=rd8(&mask);
      if(bits&1)l->density=rd8(&mask);
      if(bits&2)rdn(&mask,8);
      if(bits&4)l->pdensity=rd8(&mask);
      if(bits&8){double f=rdf64b(&mask);l->pfeather=f>0?MIN(f,250):0;}
    }
    if (mask.err) return 0;
  }
  l->fill=255,l->ranges=p_read(&ext,0); int n = rd8(&ext); const u8 *name = rdn(&ext, n); if (!name) return 0;
  memcpy(l->name, name, MIN(n, (int)sizeof l->name - 1)), rdn(&ext, (3 - n) & 3);
  Rd b; const u8 *id;
  while ((id = p_block(&ext, big, &b, 2))) {
    const char *tags = "lfx2lfxslrFXlmfxbritlevlcurvexpAvibAhue2hue blncblwhphflmixrclrLnvrtpostthrsgrdmseleSoCoGdFlPtFlCgEd";
    for (; *tags; tags += 4) if (!memcmp(id, tags, 4)) p->fx = 1;
    if (!memcmp(id,"knko",4) && b.n && *b.p) p->fx = 1;
    if(!memcmp(id,"vmsk",4) || !memcmp(id,"vsms",4))l->path=b;
    if(!memcmp(id,"TySh",4))l->text=b;
    if (!memcmp(id, "luni", 4)) { u32 k = rd32b(&b); if (k <= (u32)b.n / 2) c_utf16(&b, k, l->name, sizeof l->name); }
    if (!memcmp(id, "lsct", 4) || !memcmp(id, "lsdk", 4)) {
      l->type = rd32b(&b); if (b.n >= 12) l->mode = p_mode(b.p + 8);
    }
    if (!memcmp(id, "lspf", 4)) { u32 q = rd32b(&b); l->lock = !!(q & 0x80000002u), l->flags |= q & 1; }
    if (!memcmp(id, "iOpa", 4) && b.n) l->fill=rd8(&b);
    if(!memcmp(id,"lfx2",4) || !memcmp(id,"lfxs",4) || !memcmp(id,"lmfx",4))l->style=b;
    if(!memcmp(id,"lrFX",4))l->legacy=b;
  }
  return !r->err;
}
static int p_unpack(const u8 *p, int n, u8 *d, int want) {
  int j = 0; for (int i = 0; i < n && j < want;) {
    int a = (int8_t)p[i++]; if (a == -128) continue;
    int m = 1 + abs(a); if (m > want - j) return 0;
    if (a < 0) { if (i >= n) return 0; memset(d + j, p[i++], m); }
    else { if (i + m > n) return 0; memcpy(d + j, p + i, m), i += m; }
    j += m;
  }
  return j == want;
}
static u8 *p_sample_data(Rd q,const PFile *p,int w,int h,int nc,int code) {
  if (!z_dim(w,h) || nc<1 || nc>64 || !io_ok()) return 0;
  int bits = p->depth, pitch = (w * bits + 7) / 8, rows = h * nc, k;
  if (q.err) return 0;
  if (MAX(w,pitch) > MEM_MAX/2/rows) return io_limit(),(u8 *)0;
  int size = pitch * rows; u8 *out = 0;
  if (!code) { const u8 *d = rdn(&q, size); if (d) out = r_dup(d, size); }
  else if (code == 1) {
    Rd table = q; if (!rdn(&q, rows * (p->big ? 4 : 2)) || size / 64 > q.n || !(out = malloc(size))) return 0;
    FR(i, rows) {
      int n = p->big ? (int)rd32b(&table) : rd16b(&table); const u8 *d = rdn(&q, n);
      if (!d || !p_unpack(d, n, out + i * pitch, pitch)) return free(out), (u8 *)0;
    }
  } else if (code == 2 || code == 3) {
    out = z_inflate(q.p + q.i, q.n - q.i, 0, &k, size);
    if (!out || k != size) return free(out), (u8 *)0;
    if (code == 3) FR(y, rows) {
      u8 *a = out + y * pitch;
      if (bits == 16) {
        u16 s = 0; FR(i, w) { s += (a[2*i] << 8) | a[2*i+1], a[2*i] = s >> 8, a[2*i+1] = s; }
      } else for (int i = 1; i < pitch; i++) a[i] += a[i - 1];
    }
  }
  if (!out || bits == 8) return out;
  if (bits == 1) {
    u8 *d = malloc((size_t)w * rows); if (d) FR(y, rows) FR(x, w) d[y*w+x] = out[y*pitch+x/8] & (128 >> x%8) ? 0 : 255;
    return free(out), d;
  }
  if (bits == 16) { FR(i, w * rows) out[i] = out[2*i]; }
  else FR(y, rows) FR(x, w) {
    const u8 *a = out + y * pitch + x * (code == 3 ? 1 : 4); int dx = code == 3 ? w : 1;
    u32 v = RGBA(a[3*dx], a[2*dx], a[dx], a[0]); float f; memcpy(&f, &v, 4);
    out[y*w+x] = f > 0 ? f < 1 ? (int)(f * 255 + .5f) : 255 : 0;
  }
  return out;
}
static u8 *p_samples(Rd q,const PFile *p,int w,int h,int nc) {
  int code=rd16b(&q);return p_sample_data(q,p,w,h,nc,code);
}
#include "psdstyles.h"
#include "psdtype.h"
static int p_nc(int mode) { return mode == 4 ? 4 : mode == 3 || mode == 9 ? 3 : 1; }
static float p_lab(float t) { return t > .20689655f ? t*t*t : (t - 16.f / 116) * .12841855f; }
static int p_gamma(float f) { return f <= 0 ? 0 : f >= 1 ? 255 : (int)(255 * (f < .0031308f ? f * 12.92f : 1.055f * powf(f, 1 / 2.4f) - .055f) + .5f); }
static int p_unmatte(int c, int a) { int x = a ? 255 - ((255 - c) * 255 + a/2) / a : 0; return MAX(0, x); }
static Img p_render(const PFile *p, u8 **planes, int w, int h, int flat) {
  Img m = {0}; FR(i, p_nc(p->mode)) if (!planes[i]) return m;
  m = i2_img(w, h); if (!m.p) return m;
  FR(i, w*h) {
    int r = planes[0][i], g = r, b = r, a = planes[4] ? planes[4][i] : 255;
    if (p->mode == 2) { u32 v = p->pal[r]; m.p[i] = (v & 0xffffff) | (u32)a << 24; continue; }
    if (p->mode == 3 || p->mode == 4 || p->mode == 9) g = planes[1][i], b = planes[2][i];
    if (p->mode == 4) { int k = planes[3][i]; r = (r*k+127)/255, g = (g*k+127)/255, b = (b*k+127)/255; }
    else if (p->mode == 9) {
      float l = (r * (100.f / 255) + 16) / 116;
      float x = .96422f * p_lab(l + (g - 128) / 500.f), y = p_lab(l), z = .82521f * p_lab(l - (b - 128) / 200.f);
      r = p_gamma(3.13386f*x - 1.61687f*y - .49061f*z), g = p_gamma(-.97877f*x + 1.91614f*y + .03345f*z), b = p_gamma(.07195f*x - .22899f*y + 1.40524f*z);
    } else if (flat && a < 255) r = p_unmatte(r,a), g = p_unmatte(g,a), b = p_unmatte(b,a);
    m.p[i] = RGBA(r,g,b,a);
  }
  return m;
}
static int p_mask(Layer *l, PLayer *q, Rd chan, const PFile *p) {
  int w = q->mr.x1 - q->mr.x0, h = q->mr.y1 - q->mr.y0;
  if (!w || !h || !l) return 1;
  if (!z_dim(w,h)) return io_limit();
  u8 *a = p_samples(chan, p, w, h, 1); if (!a) return 0;
  r_unmask(l->mask), l->mask = r_mask(0), l->mhide = !!(q->mf & 2);
  if (!l->mask) return free(a),io_limit();
  int d = q->density, inv = q->mf & 4 ? 255 : 0;
  memset(l->mask, 255 - (255 - (q->bg ^ inv)) * d / 255, D.w * D.h);
  R r = isect(CANVAS, q->mr);
  for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++)
    l->mask[y*D.w+x] = 255 - (255 - (a[(y - q->mr.y0)*w + x - q->mr.x0] ^ inv)) * d / 255;
  return free(a), 1;
}
static int p_layers(Rd r, PFile *p) {
  int n = (int16_t)rd16b(&r); p->alpha |= n < 0, n = abs(n);
  if (!n || n > (r.n-r.i)/34 || !io_ok()) return 0;
  if (n > 16384 || (u64)n*TW*TH*sizeof(Tile *) > MEM_MAX/4) return io_limit();
  PLayer *layers = calloc(n, sizeof *layers); if (!layers) return 0;
  FR(i, n) if (!p_info(&r, layers + i, p)) return free(layers), 0;
  int depth = 0, ok = 1, have = 0, cost = 0;
  for (int i = 0; ok && io_ok() && i < n; i++) {
    PLayer *q = layers + i; int t = q->type, w = q->box.x1 - q->box.x0, h = q->box.y1 - q->box.y0;
    Layer *l = 0; u8 *planes[5] = {0};
    if (t == 3) depth++;
    else {
      if (t) depth--;
      if (depth < 0 || depth > 32 || j_full()) { ok = 0; break; }
      l = j_lay(t ? L_FOLDER : L_RASTER, *q->name ? q->name : "Layer", depth, q->mode, q->op, !(q->flags & 2));
      if (!l || !io_ok()) { ok=0; break; }
      l->clip = q->clip, l->open = t != 2, l->alock = q->flags & 1, l->lock = q->lock;
      pe_load(l,q,p);
    }
    if(l && q->path.p && !pm_read(l,q->path,q->pdensity,q->pfeather))p->fx=1;
    int draw = !t && !empty(isect(q->box, CANVAS));
    if (draw && !z_dim(w, h)) { ok = io_limit(); break; }
    FR(j, q->nc) {
      int id = q->id[j], len = q->size[j]; Rd chan = {rdn(&r, len), len};
      if (!chan.p) { ok = 0; break; }
      if (!len) continue;
      if (id == q->mchannel) {
        if(l && l->path.c && (q->mf&8) && id==-2)continue;
        if ((cost += D.w*D.h)>MEM_MAX/2) { ok=io_limit(); break; }
        if (!(ok=p_mask(l,q,chan,p))) break;
        continue;
      }
      if (!draw || id < -1 || id >= p_nc(p->mode)) continue;
      if (id < 0) id = 4;
      if (planes[id] || !(planes[id] = p_samples(chan, p, w, h, 1))) { ok = 0; break; }
    }
    if (ok && draw) {
      Img m = p_render(p, planes, w, h, 0); if (m.p) cel_blit(l->k->c, &m, q->box.x0, q->box.y0), free(m.p), have++; else ok = 0;
    }
    if(ok && draw && q->text.p && p->mode==3)pt_load(l,q,p);
    FR(j, 5) free(planes[j]);
  }
  return free(layers), ok && io_ok() && !depth && !r.err && (have || CS.nl);
}
static int p_real(Rd r) {
  while (!r.err && r.n - r.i >= 12) {
    rdn(&r, 4); int id = rd16b(&r), n = rd8(&r); rdn(&r, n + !(n & 1));
    Rd b = p_read(&r, 0); if (id == 1057 && b.n >= 5) return b.p[4];
    if (b.n & 1) rd8(&r);
  }
  return 1;
}
static int p_match(const Img *m) {
  Surf s = r_surf(m->w, MIN(64, m->h)); if (!s.p) return 1;
  int64_t diff = 0, max = 3ll * m->w * m->h;
  for (int y = 0; diff <= max && y < m->h; y += s.h) {
    s.clip.y1 = MIN(s.h, m->h - y), memset(s.p, 0, (size_t)s.clip.y1 * s.w * 4);
    render_sym(0, 0, (M){1,0,0,1,0,-y}, 1, &s);
    FR(i, s.w * s.clip.y1) {
      u32 a = s.p[i], b = premul(m->p[(size_t)y * m->w + i]); if (a == b) continue;
      FR(c, 4) diff += abs((int)CH(a,c) - (int)CH(b,c));
    }
  }
  return free(s.p), diff <= max;
}
static int p_open(const char *name, const u8 *d, int n) {
  if (n < 40 || memcmp(d, "8BPS", 4)) return 0;
  Rd r = {d, n, 4}; PFile p = {0};
  p.big = rd16b(&r) - 1, rdn(&r, 6), p.nc = rd16b(&r), p.h = (int)rd32b(&r), p.w = (int)rd32b(&r), p.depth = rd16b(&r), p.mode = rd16b(&r);
  if ((unsigned)p.big > 1 || p.nc > 64 || p.nc < p_nc(p.mode) || p.mode > 9 || (p.depth != 1 && p.depth != 8 && p.depth != 16 && p.depth != 32)) return 0;
  if (!z_dim(p.w,p.h)) return io_limit();
  Rd pal = p_read(&r, 0); if (p.mode == 2) {
    if (pal.n < 768) return 0;
    FR(i, 256) p.pal[i] = RGBA(pal.p[i],pal.p[i+256],pal.p[i+512],255);
  }
  p.preview = p_real(p_read(&r, 0)); Rd layer = p_read(&r, p.big); if (r.err) return 0;
  Rd info = p_read(&layer, p.big);
  if (layer.n - layer.i >= 4) {
    p_read(&layer, 0); Rd b; const u8 *id;
    while ((id = p_block(&layer, p.big, &b, 4))) {
      if(!memcmp(id,"Patt",4) || !memcmp(id,"Pat2",4) || !memcmp(id,"Pat3",4))p.patterns=b;
      if (!memcmp(id, p.depth == 16 ? "Lr16" : p.depth == 32 ? "Lr32" : "Layr", 4)) info = b;
      if (!memcmp(id, "Mtrn", 4) || !memcmp(id, "Mt16", 4) || !memcmp(id, "Mt32", 4)) p.alpha = 1;
    }
  }
  if (info.n >= 2 && (*info.p & 128)) p.alpha = 1;
  int want = info.n > 2, layered = 0;
  if (want && (!as_image() || !p.preview)) {
    doc_begin(p.w, p.h); layered = p_layers(info, &p);
    if (!layered) { doc_end(0); if (!io_ok()) return 0; }
    else if (!p.preview || !p.fx || (u64)p.w * p.h * p.nc > MEM_MAX / 8) return j_done(1);
  }
  int nc = p_nc(p.mode), stride = p.w * p.h; Rd body = {r.p + r.i, r.n - r.i};
  u8 *raw = p_samples(body, &p, p.w, p.h, p.nc);
  if (!raw) {
    if (!io_ok()) { if (layered) doc_end(0); return 0; }
    if (layered) return j_done(1);
    if (!want || !as_image()) return 0;
    doc_begin(p.w, p.h); return io_ok()?j_done(p_layers(info,&p)):(doc_end(0),0);
  }
  u8 *planes[5] = {0}; FR(i, nc) planes[i] = raw + i * stride;
  if (p.nc > nc && (p.alpha || (!want && p.nc == nc + 1))) planes[4] = raw + nc * stride;
  Img m = p_render(&p, planes, p.w, p.h, p.alpha); free(raw);
  if (layered) {
    int ok = 1;
    FR(j, CS.nl) if (CS.l[j].depth >= 32) ok = 0;
    if (ok && m.p && !p_match(&m) && io_ok()) {
      FR(i, CS.nl) CS.l[i].depth++;
      Layer *l=j_lay(L_FOLDER,"Source layers",0,0,255,0);
      if (!l) return free(m.p),doc_end(0),0;
      l->open=0,l=lay_new(L_RASTER,"Visible composite");
      if (!l || !io_ok()) return free(m.p),doc_end(0),0;
      cel_blit(l->k->c,&m,0,0);
      toast("Effects kept in the composite. Original layers in Source layers"), j_lost = 1;
    }
    free(m.p); return j_done(io_ok());
  }
  if (!m.p) return 0;
  if (as_image()) return img_place(name, &m);
  if (want) return j_flat(&m);
  doc_begin(m.w,m.h); Layer *l=io_ok()?lay_new(L_RASTER,"Background"):0;
  int ok=l && io_ok(); if (ok) D.bg=0,cel_blit(l->k->c,&m,0,0);
  return free(m.p),doc_end(ok),ok && io_ok();
}
static const Fmt psd_fmts[] = {
  {"psd", "Photoshop", FM_PROJECT | FM_OPEN | FM_SAVE, p_open, p_psd},
  {"psb", "Photoshop Large", FM_PROJECT | FM_OPEN | FM_SAVE, p_open, p_psb}, {0}};
