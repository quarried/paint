static int v_scale(void) { return CL(A.sheet_scale, 1, 64); }
static int v_export(int count) {
  return io_ok() && CS.nf>0 && CS.nf<=count && D.fps>=.01f && D.fps<=1000 && z_dim(D.w,D.h);
}
static int v_sizes(int *w, int *h, int *cols, int *rows) {
  int k = v_scale(), g = CL(A.sheet_gap, 0, 1024), d = 2 * CL(A.sheet_margin, 0, 1024) - g;
  int x = D.w * k + g, y = D.h * k + g, n = CS.nf;
  *w = *h = *cols = *rows = 0;
  if (!D.w || !D.h || n < 1 || n > 1000000 || (int64_t)D.w * D.h * k * k * n > PIX_MAX) return 0;
  int hi = MIN(n, (IMG_MAX - d) / x), nr = (IMG_MAX - d) / y;
  if (!hi || !nr || hi * nr < n) return 0;
  int c = A.sheet_cols ? CL(A.sheet_cols, 1, n) : CL((int)ceil(sqrt((double)n * y / x)), (n+nr-1)/nr, hi);
  for (;;) {
    int r = (n+c-1)/c;
    if (c <= hi && r <= nr) {
      *cols = c, *rows = r, *w = c*x+d, *h = r*y+d;
      if (z_dim(*w, *h)) return 1;
    }
    if (A.sheet_cols || c <= 1 || r >= nr) return 0;
    c = (n-1)/r;
  }
}
static Img v_frame(int f) { return i2_scaled(f,v_scale()); }
typedef struct { u32 n,d; } VDelay;
typedef struct { int magic,n,nt,extra; float fps; u32 plays; } VClock;
enum { V_HEADER=0x314d5450, V_MAX=1<<24 };
static VDelay *v_delays(VClock *c) { return (VDelay *)(c+1); }
static TimelineTag *v_tags(VClock *c) { return (TimelineTag *)(v_delays(c)+c->n); }
static u8 *v_extra(VClock *c) { return (u8 *)(v_tags(c)+c->nt); }
static int v_idx(int f, int at, int delta, int n) { return f<at ? f : MIN(n-1,MAX(at,f+delta)); }
static int v_aux(Rd r, int n, int at, int delta, Buf *dst) {
  while (r.i<r.n) {
    int len=rd32(&r), type=rd16(&r); if (len<6 || len>V_MAX) return 0;
    Rd a={rdn(&r,len-6),len-6}; if (!a.p) return 0;
    if (type==0x2022) {
      int keys=rd32(&a),flags=rd32(&a),step=20+16*(flags&1)+4*(flags&2),last=-1,pos=dst?dst->n:0,count=0;
      rd32(&a); int size=rd16(&a); rdn(&a,size);
      if (a.err || (flags&~3) || keys<0 || keys>65535 || a.n-a.i!=keys*step) return 0;
      if (dst) put(dst,a.p-6,a.i+6);
      FR(i,keys) {
        const u8 *s=rdn(&a,step); int f=i2_word(s,4,0);
        if (f<0 || f>=n || f<=last) return 0;
        if (dst) {
          int g=v_idx(f,at,delta,n+delta);
          if (i && v_idx(last,at,delta,n+delta)==g) { if (dst->cap<0) return 0; dst->n-=step,count--; }
          put32(dst,g),put(dst,s+4,step-4),count++;
        }
        last=f;
      }
      if (dst) i2_put32(dst,pos,dst->n-pos),i2_put32(dst,pos+6,count);
      continue;
    }
    int frame=-1;
    if (type==1 || type==2) {
      frame=rd32(&a);
      if (frame<0 || frame>=n) return 0;
      if (type==2) {
        int layer=rd16(&a),source=rd32(&a);
        if (a.err || a.i!=a.n || source<0 || source>=frame) return 0;
        if (dst && !(delta<0 && ((frame>=at && frame<at-delta) || (source>=at && source<at-delta))))
          put32(dst,len),put16(dst,type),put32(dst,v_idx(frame,at,delta,n+delta)),put16(dst,layer),put32(dst,v_idx(source,at,delta,n+delta));
        continue;
      }
    }
    if (!type && (a.n==12 || (a.n==14 && (a.p[12]==1 || a.p[12]==2 || a.p[12]==4)))) a.i=a.n;
    else if (type==0x2019 || type==1) {
      int nc=rd32(&a),lo=rd32(&a),hi=rd32(&a); rdn(&a,8);
      if (nc<1 || nc>65536 || lo<0 || hi<lo || hi>=nc) return 0;
      for (int j=lo; j<=hi && !a.err; j++) { int flags=rd16(&a); rd32(&a); if (flags&~1) return 0; if (flags) rdn(&a,rd16(&a)); }
    } else if (type==0x2020) {
      u32 flags=rd32(&a); if (flags&~3) return 0;
      if (flags&1) rdn(&a,rd16(&a));
      if (flags&2) rd32(&a);
    } else return 0;
    if (a.err || a.i!=a.n) return 0;
    if (dst) {
      if (frame<0) put(dst,a.p-6,len);
      else if (at<n+delta || frame<at) put(dst,a.p-6,6),put32(dst,v_idx(frame,at,delta,n+delta)),put(dst,a.p+4,a.n-4);
    }
  }
  return !r.err && (!dst || dst->cap>=0);
}
static int v_goodtag(const TimelineTag *t, int n) {
  return t->first>=0 && t->last>=t->first && t->last<n && (unsigned)t->dir<=3 && (unsigned)t->repeat<=65535 && !t->name[63];
}
static int v_len(int n, int nt, int extra) {
  if (n<1 || n>1000000 || nt<0 || nt>65535 || extra<0 || extra>V_MAX) return 0;
  int len=sizeof(VClock)+n*sizeof(VDelay)+nt*sizeof(TimelineTag)+extra;
  return len<=V_MAX ? len : 0;
}
static int timeline_valid(const u8 *data, int n) {
  VClock c; if (!data || n<(int)sizeof c || n>V_MAX) return 0;
  memcpy(&c,data,sizeof c); data+=sizeof c;
  if (c.magic!=V_HEADER || v_len(c.n,c.nt,c.extra)!=n || !(c.fps>=1 && c.fps<=1000)) return 0;
  FR(i,c.n) {
    VDelay d; memcpy(&d,data,sizeof d),data+=sizeof d;
    if (d.d>1000000 || (!d.d && d.n>65535) || (u64)d.n>(u64)MAX(d.d,1u)*65535) return 0;
  }
  FR(i,c.nt) { TimelineTag t; memcpy(&t,data,sizeof t),data+=sizeof t; if (!v_goodtag(&t,c.n)) return 0; }
  return v_aux((Rd){data,c.extra},c.n,0,0,0);
}
static VClock *v_clock(void) {
  if (D.cur || !D.timing) return 0;
  VClock *c=(VClock *)D.timing->data;
  return c->n==CS.nf ? c : 0;
}
static TimelineMeta *v_alloc(int n, int nt, int extra) {
  int size=v_len(n,nt,extra); TimelineMeta *m=size?calloc(1,sizeof *m+size):0;
  if (m) m->n=size,m->rc=1,*(VClock *)m->data=(VClock){V_HEADER,n,nt,extra,D.fps,0};
  return m;
}
static void v_assign(TimelineMeta *m) {
  if (D.timing && !--D.timing->rc) free(D.timing);
  D.timing=m;
}
static double v_delay(VDelay d) { return d.n ? (double)d.n/(d.d?d.d:100) : .01; }
static double timeline_seconds(int f) {
  VClock *c=v_clock();
  return c && (unsigned)f<(u32)c->n ? v_delay(v_delays(c)[f])*c->fps/D.fps : 1./D.fps;
}
static double timeline_elapsed(int f) {
  VClock *c=v_clock(); f=CL(f,0,CS.nf); if (!c) return f/D.fps;
  double t=0; FR(i,f) t+=v_delay(v_delays(c)[i]);
  return t*c->fps/D.fps;
}
static u32 timeline_plays(void) {
  VClock *c=v_clock(); return !A.loop ? 1 : c && c->plays!=1 ? c->plays : 0;
}
static int timeline_tags(void) { VClock *c=v_clock(); return c?c->nt:0; }
static int timeline_tag(int i, TimelineTag *out) {
  VClock *c=v_clock(); if (!c || !out || (unsigned)i>=(u32)c->nt) return 0;
  return *out=v_tags(c)[i],1;
}
static u32 v_gcd(u32 a,u32 b) { while (b) { u32 t=a%b; a=b,b=t; } return a; }
static VDelay v_rate(double s) {
  if (!(s>0)) return (VDelay){1,100};
  if (s>=65535) return (VDelay){65535,1};
  u32 d=s<4000 ? 1000000 : 10000, n=MAX(1.,round(s*d)),a=v_gcd(n,d);
  return (VDelay){n/a,d/a};
}
static VDelay v_unit(float fps) {
  if (!(fps>=.01f && fps<=1000)) return (VDelay){1,24};
  if (fps==(int)fps) return (VDelay){1,fps};
  if (fabsf(fps*1000-roundf(fps*1000))<.001f) return (VDelay){1000,roundf(fps*1000)};
  return v_rate(1./fps);
}
static VDelay v_exact(int f) {
  VClock *c=v_clock();
  if (!c) return v_unit(D.fps);
  if (c->fps==D.fps) return v_delays(c)[f];
  double s=timeline_seconds(f);
  return fabs(s*D.fps-1)<1e-7 ? v_unit(D.fps) : v_rate(s);
}
static int v_edit(int idx, const TimelineTag *tag, int f, int last, int ms) {
  if (D.cur) return 0;
  VClock *c=v_clock(); int old=c ? c->nt : 0, nt=old;
  if (f>=0) { if (last<f || last>=CS.nf || ms<0 || ms>65535000) return 0; }
  else {
    if ((tag && !v_goodtag(tag,CS.nf)) || idx < -1 || idx>=old) return 0;
    if (idx==-1) { if (!tag) return 0; idx=nt++; } else nt-=!tag;
  }
  TimelineMeta *m=v_alloc(CS.nf,nt,c?c->extra:0); if (!m) return 0;
  VClock *h=(VClock *)m->data;
  if (c) h->plays=c->plays,memcpy(v_extra(h),v_extra(c),c->extra);
  VDelay step=v_unit(D.fps);
  FR(i,h->n) v_delays(h)[i]=i>=f && i<=last ? (ms ? (VDelay){ms,1000} : step) : !c ? step : v_exact(i);
  FR(i,nt) v_tags(h)[i]=i==idx && tag ? *tag : v_tags(c)[i+(nt<old && i>=idx)];
  ras_commit();
  u32 rev=D.rev;
  undo_push();
  if (rev==D.rev) return free(m),0;
  return v_assign(m),ui_dirty(),1;
}
static int timeline_set_ms(int f,int ms) { return f>=0 && v_edit(-1,0,f,f,ms); }
static int timeline_set_span(int a,int b,int ms) { return a==b?timeline_set_ms(a,ms):a>=0 && v_edit(-1,0,a,b,ms); }
static int timeline_set_tag(int i, const TimelineTag *tag) { return v_edit(i,tag,-1,-1,0); }
static void v_splice(int at,int delta,int copy) {
  if (!D.timing || D.cur || !delta) return;
  VClock *c=(VClock *)D.timing->data; int n=CS.nf; Buf aux={0};
  if (delta!=n-c->n || at<0 || at>MIN(n,c->n) || n<1 || n>1000000) return;
  if (!v_aux((Rd){v_extra(c),c->extra},c->n,at,delta,&aux)) { free(aux.p); return; }
  int nt=c->nt;
  if (delta<0) FR(i,c->nt) {
    TimelineTag *t=v_tags(c)+i;
    if (t->first>=at && t->last<at-delta) nt--;
  }
  TimelineMeta *m=v_alloc(n,nt,aux.n); if (!m) { free(aux.p);io_limit();return; }
  VClock *h=(VClock *)m->data; h->fps=c->fps,h->plays=c->plays;
  if (aux.n) memcpy(v_extra(h),aux.p,aux.n);
  free(aux.p); VDelay step=v_unit(h->fps);
  FR(i,n) v_delays(h)[i]=i>=at && i<at+delta ? (copy ? v_delays(c)[i-delta]:step) : v_delays(c)[i<at ? i : i-delta];
  nt=0;
  FR(i,c->nt) {
    TimelineTag t=v_tags(c)[i];
    if (delta<0 && t.last>=at && t.last<at-delta) {
      if (t.first>=at) continue;
      t.last=at-1;
    } else if (copy && t.last==at-1) t.last+=delta;
    else t.last=v_idx(t.last,at,delta,n);
    t.first=v_idx(t.first,at,delta,n),v_tags(h)[nt++]=t;
  }
  v_assign(m);
}
static void timeline_splice(int at,int delta) { v_splice(at,delta,0); }
static int timeline_duplicate(int at,int n) { v_splice(at,n,1); return !D.timing || v_clock(); }
typedef struct { Img first; Layer *l; int us, tiles, n, repeat, turn; u32 plays; Buf spans; TimelineMeta *meta; R paint,clear; } VSeq;
static int v_key(VSeq *v, const Img *m, int us) {
  Layer *l = v->l; int n = l->nk; Cel *old = n ? l->k[n - 1].c : 0;
  if (n && !(n & (n - 1))) { Key *p = realloc(l->k, n * 2 * sizeof(Key)); if (!p) return 0; l->k = p; }
  if (n) l->k[n] = (Key){.c = cel_new(), .m = ID, .alpha = 1};
  Cel *c=l->k[n].c; if (!c) return io_limit();
  l->k[l->nk++].f = us;
  FR(j, TH) FR(i, TW) {
    int p = j * TW + i, x = i * TS, y = j * TS, w = MIN(TS, D.w - x), h = MIN(TS, D.h - y);
    if (old && v->paint.x1 && v->turn<=1) {
      R box={x,y,x+w,y+h};
      if (empty(isect(box,v->paint)) && empty(isect(box,v->clear))) { c->t[p]=r_ref(old->t[p]);continue; }
    }
    u32 px[TS * TS], any = 0; if (w != TS || h != TS) memset(px, 0, sizeof px);
    FR(r, h) { const u32 *src = m->p + (y + r) * D.w + x; FR(q, w) any |= px[r * TS + q] = premul(src[q]); }
    if (!any) continue;
    Tile *t = old ? old->t[p] : 0;
    if (t && !memcmp(px, t->px, sizeof px)) c->t[p] = r_ref(t);
    else {
      if (++v->tiles > (int)(MEM_MAX/sizeof(Tile))) return io_limit();
      u32 *a=tile_own(c,i,j); if (!a || !io_ok()) return 0;
      memcpy(a,px,sizeof px);
    }
  }
  return 1;
}
static int v_count(int w,int h,int n) {
  return n>0 && n<=65535 && (int64_t)w*h*n<=1ll<<33 ? 1 : io_limit();
}
static int v_take(VSeq *v, const Img *m, int us) {
  if (!io_ok() || v->spans.cap<0 || !m->p || !z_dim(m->w,m->h)) return 0;
  if (!v->n) {
    v->first = i2_img(m->w, m->h); if (!v->first.p) return 0;
    return memcpy(v->first.p, m->p, (size_t)m->w * m->h * 4), v->us = us, v->n = 1;
  }
  if (m->w!=v->first.w || m->h!=v->first.h || !v_count(m->w,m->h,v->n+1)) return 0;
  if (!v->l) {
    doc_begin(m->w,m->h);
    if (!io_ok() || !(v->l=lay_new(L_RASTER,"Animation")) || !io_ok()) return v->l=0,doc_end(0),0;
    D.bg=0,v->l->nk=0;
    if (!v_key(v, &v->first, v->us)) return 0;
    free(v->first.p), v->first.p = 0;
  }
  return v->n++, v_key(v, m, us);
}
static int v_emit(VSeq *v, const Img *m, int us) {
  if (v->turn<=1) return v_take(v,m,us);
  Img d=i2_turn(m,v->turn); int ok=d.p && v_take(v,&d,us);
  return free(d.p),ok;
}
static int v_sync(Key *keys, int *times, int n, Buf spans, Buf tags, Buf extra, u32 plays) {
  if (!io_ok() || n<1 || n>1000000 || (!keys && !times) || spans.cap<0 || tags.cap<0 || extra.cap<0 ||
      tags.n%sizeof(TimelineTag) || (spans.n && spans.n!=n*(int)sizeof(VDelay))) return 0;
  TimelineMeta *m=v_alloc(n,tags.n/sizeof(TimelineTag),extra.n); if (!m) return 0;
  VClock *c=(VClock *)m->data; double total=0,lo=1e20,hi=0;
  if (tags.n) memcpy(v_tags(c),tags.p,tags.n);
  if (extra.n) memcpy(v_extra(c),extra.p,extra.n);
  FR(i,n) {
    int *f=keys ? &keys[i].f : times+i;
    VDelay d=spans.n ? ((VDelay *)spans.p)[i] : v_rate(*f/1e6);
    double step=v_delay(d); lo=MIN(lo,step),hi=MAX(hi,step);
    v_delays(c)[i]=d,total+=step,*f=i;
  }
  if (!(total>0 && total<1e16)) return free(m),0;
  float fps=CL(n/total,1.,120.);
  if (fabsf(fps-roundf(fps))<.001f || (hi>lo && hi-lo<=.010001 && fabs(total-n/round(fps))<=(hi-lo)*.5+1e-8)) fps=roundf(fps);
  c->fps=fps,c->plays=plays;
  if (!timeline_valid(m->data,m->n)) return free(m),0;
  return v_assign(m),CS.nf=n,D.fps=fps,1;
}
static void v_repeat(VSeq *v, u32 plays) { v->plays=plays,v->repeat=plays==1 ? -1 : 1; }
static void v_span(VSeq *v, u32 n, u32 d) { put32(&v->spans,n),put32(&v->spans,d); }
static int v_finish(VSeq *v, const char *name, int ok) {
  ok=ok && io_ok() && v->spans.cap>=0;
  if (!v->l) return free(v->meta),free(v->spans.p),i2_end(name,&v->first,ok && v->n);
  free(v->first.p);
  if (ok && v->meta && ((VClock *)v->meta->data)->n==v->l->nk) {
    v_assign(v->meta),v->meta=0,CS.nf=v->l->nk,D.fps=v_clock()->fps;
    FR(i,CS.nf) v->l->k[i].f=i;
  } else ok=ok && v_sync(v->l->k,0,v->l->nk,v->spans,(Buf){0},(Buf){0},v->repeat<0 ? 1 : v->plays);
  free(v->meta),free(v->spans.p),doc_end(ok);
  if (!io_ok()) return 0;
  if (ok && v->repeat && !as_image() && i_mode!=7) A.loop=v->repeat>0;
  return ok;
}
static int v_blit(VSeq *v, Img *dst, const Img *src, int x, int y, int blend, int disposal, u32 bg, int us) {
  int w=src->w,h=src->h;
  if (!io_ok() || !src->p || !dst->p || !z_dim(w,h) || x<0 || y<0 || x>dst->w-w || y>dst->h-h) return 0;
  u32 *tmp = disposal == 2 ? malloc((size_t)w * h * 4) : 0;
  if (disposal == 2 && !tmp) return 0;
  FR(j, h) {
    u32 *d = dst->p + (y + j) * dst->w + x, *s = src->p + j * w;
    if (tmp) memcpy(tmp + j * w, d, w * 4);
    if (!blend) memcpy(d, s, w * 4);
    else FR(i, w) if (s[i] >> 24) {
      if (s[i] >> 24 == 255 || !(d[i] >> 24)) d[i] = s[i];
      else {
        u32 a = (s[i] >> 24) * 255, b = (d[i] >> 24) * (255 - (s[i] >> 24)), z = a + b, c = ((z + 127) / 255) << 24;
        FR(k, 3) c |= ((CH(s[i], k) * a + CH(d[i], k) * b + z / 2) / z) << (k * 8);
        d[i] = c;
      }
    }
  }
  v->paint=(R){x,y,x+w,y+h};
  int ok = v_emit(v, dst, us);
  v->clear=disposal?v->paint:(R){0};
  if (disposal) FR(j, h) {
    u32 *d = dst->p + (y + j) * dst->w + x;
    if (tmp) memcpy(d, tmp + j * w, w * 4); else FR(i, w) d[i] = bg;
  }
  return free(tmp), ok;
}
static int v_palette(Rd *r, int f, u32 *pal) {
  int n = f & 128 ? 2 << (f & 7) : 0; const u8 *p = rdn(r, n * 3);
  if (p) FR(i, n) pal[i] = RGBA(p[3 * i], p[3 * i + 1], p[3 * i + 2], 255);
  return p ? n : 0;
}
static int v_blocks(Rd *r, Buf *z) {
  for (int l; (l = rd8(r));) {
    const u8 *p = rdn(r, l); if (!p) return 0;
    if (z) { put(z,p,l); if (z->cap<0) return 0; }
  }
  return !r->err && (!z || z->cap >= 0);
}
static int v_rg(const char *name, const u8 *p, int n) {
  if (n < 14 || (memcmp(p, "GIF89a", 6) && memcmp(p, "GIF87a", 6))) return 0;
  Rd r = {p, n, 6}; int w = rd16(&r), h = rd16(&r), f = rd8(&r), bg = rd8(&r); rd8(&r);
  u32 g[256], l[256]; int ng = v_palette(&r, f, g), ti = -1, delay = 10, disp = 0, ok = 0;
  if (r.err || !z_dim(w, h)) return 0;
  VSeq v = {.repeat = -1}; Img m = {0}; Buf z = {0};
  while (!r.err) {
    int type = rd8(&r);
    if (type == 59) { ok = 1; break; }
    if (type == 33) {
      int sub = rd8(&r);
      if (sub==255 && n-r.i>=17 && p[r.i]==11 && (!memcmp(p+r.i+1,"NETSCAPE2.0",11) || !memcmp(p+r.i+1,"ANIMEXTS1.0",11))) { int count=i2_word(p+r.i+14,2,0); v_repeat(&v,count?count+1:0); }
      if (sub == 249) {
        if (rd8(&r) != 4) break;
        int a = rd8(&r); delay = rd16(&r), ti = rd8(&r), disp = a >> 2 & 7;
        if (!(a & 1)) ti = -1;
        if (rd8(&r)) break;
      } else if (!v_blocks(&r, 0)) break;
      continue;
    }
    if (type != 44) break;
    int x = rd16(&r), y = rd16(&r), a = rd16(&r), b = rd16(&r), flags = rd8(&r);
    if (!a || !b || x + a > w || y + b > h) break;
    int nl = v_palette(&r, flags, l), np = nl ? nl : ng, bits = rd8(&r), got = 0; const u32 *pal = nl ? l : g;
    z.n = 0; if (!np || bits < 2 || bits > 8 || !v_blocks(&r, &z)) break;
    u8 *ix = z_unlzw(z.p, z.n, bits, 0, &got, a * b);
    if (!ix || got != a * b) { free(ix); break; }
    u32 back = ti >= 0 || bg >= ng ? 0 : g[bg];
    Img src = i2_img(a, b); if (!src.p) { free(ix); break; }
    int at = 0;
    for (int pass = flags & 64 ? 0 : 4; pass < (flags & 64 ? 4 : 5); pass++) {
      for (int j = "\0\4\2\1\0"[pass]; j < b; j += "\10\10\4\2\1"[pass]) FR(i, a) {
        int k = ix[at++]; if (k != ti) { if (k >= np) r.err = 1; else src.p[j * a + i] = pal[k]; }
      }
    }
    free(ix);
    if (!r.err && !v.n && a == w && b == h && (as_image() || (r.i < r.n && p[r.i] == 59))) return free(z.p), img_place(name, &src);
    if (!m.p && !(m = i2_img(w, h)).p) { free(src.p); break; }
    if (!v.n && back) FR(i, w * h) m.p[i] = back;
    v_span(&v,delay,100);
    int valid = !r.err && v_blit(&v, &m, &src, x, y, 1, disp == 3 ? 2 : disp == 2, back, delay ? delay * 10000 : 100000);
    free(src.p); if (!valid) break;
    if (as_image()) { ok = 1; break; }
    ti = -1, delay = 10, disp = 0;
  }
  return free(m.p), free(z.p), v_finish(&v, name, ok);
}
static int v_rp(const char *name, const u8 *p, int n) {
  if (n < 53 || memcmp(p, "\x89PNG\r\n\x1a\n", 8) || as_image()) return 0;
  Rd r = {p, n}; const u8 *t, *c; int l, ok = 0, nf = 0, x = 0, y = 0, us = 0, disp = 0, blend = 0, seq = 0;
  Img m = {0}; VSeq v = {0}; Buf aux = {0}, frame = {0};
  while (frame.cap>=0 && aux.cap>=0 && io_ok() && (t = z_chunk(&r, &c, &l))) {
    int end = !memcmp(t, "IEND", 4);
    Rd q = {c, l};
    if (!memcmp(t, "IHDR", 4)) {
      if (r.i != 33) break;
      m.w = rd32b(&q), m.h = rd32b(&q);
      if (!z_dim(m.w, m.h)) break;
    } else if (!memcmp(t, "acTL", 4)) {
      if (nf || !m.w || l!=8 || !v_count(m.w,m.h,(nf=rd32b(&q)))) break;
      v.turn=i2_origin(p,n), v_repeat(&v,rd32b(&q));
    } else if (!memcmp(t, "PLTE", 4) || !memcmp(t, "tRNS", 4)) {
      if (aux.n > 2048 || l > 768) break;
      put(&aux, t - 4, l + 12);
    } else if (end || !memcmp(t, "fcTL", 4)) {
      if (!nf) break;
      if (frame.n) {
        Img src = {0}; z_png(&frame, "IEND", 0, 0);
        if (frame.cap < 0 || !png_read(frame.p, frame.n, &src)) break;
        if (!m.p) m = i2_img(m.w, m.h);
        int valid = m.p && v_blit(&v, &m, &src, x, y, blend, disp, 0, us);
        free(src.p); if (!valid) break;
      }
      if (end) { ok = nf == v.n; break; }
      if (v.n >= nf || l != 26 || rd32b(&q) != (u32)seq++) break;
      int a = rd32b(&q), b = rd32b(&q); x = rd32b(&q), y = rd32b(&q);
      if (!z_dim(a, b) || x < 0 || y < 0 || x > m.w - a || y > m.h - b) break;
      int num = rd16b(&q), den = rd16b(&q); disp = rd8(&q), blend = rd8(&q);
      if (disp > 2 || blend > 1) break;
      v_span(&v,num,den);
      us = num ? CL((num * 1000000ll + den / 2) / (den ? den : 100), 1, 1000000000) : 10000;
      u8 hdr[13]; Buf h = {hdr, 0, 13}; put32b(&h, a), put32b(&h, b), put(&h, p + 24, 5);
      frame.n = 0, put(&frame, p, 8), z_png(&frame, "IHDR", hdr, 13), put(&frame, aux.p, aux.n);
    } else if (!memcmp(t, "IDAT", 4)) {
      if (!nf) break;
      if (frame.n) put(&frame, t - 4, l + 12);
    } else if (!memcmp(t, "fdAT", 4)) {
      if (!frame.n || l < 4 || rd32b(&q) != (u32)seq++) break;
      z_png(&frame, "IDAT", c + 4, l - 4);
    }
  }
  return free(frame.p), free(aux.p), free(m.p), v_finish(&v, name, ok);
}
static void v_meta(VSeq *v, const u8 *p, int n, int count) {
  Rd r={p,n}; const u8 *id,*s; int len;
  while ((id=z_chunk(&r,&s,&len)) && memcmp(id,"IDAT",4)) if (!memcmp(id,"ptTA",4)) {
    if (!timeline_valid(s,len) || crc(id,len+4)!=i2_word(s+len,4,1)) return;
    VClock c; memcpy(&c,s,sizeof c);
    if (c.n==count && !c.extra && !v->meta && (v->meta=v_alloc(c.n,c.nt,0))) memcpy(v->meta->data,s,len),v_repeat(v,c.plays);
    return;
  }
}
static void v_png(Buf *b, Img *m) {
  VClock *c=v_clock();
  if (!c || c->n<2) return png_write(b,m);
  TimelineMeta *d=v_alloc(c->n,c->nt,0); if (!d) { b->cap=-1; return; }
  VClock *h=(VClock *)d->data; h->plays=timeline_plays();
  FR(i,c->n) v_delays(h)[i]=v_exact(i);
  memcpy(v_tags(h),v_tags(c),sizeof(TimelineTag)*h->nt);
  int bp=i2_opaque(m)?3:4;
  z_pnghead(b,m->w,m->h,bp),z_png(b,"ptTA",d->data,d->n),free(d);
  z_pngdata(b,m,bp,-1),z_png(b,"IEND",0,0);
}
static int v_rs(const char *name, const u8 *p, int n) {
  if (as_image() || n < 94 || memcmp(p,"\x89PNG\r\n\x1a\n",8) || memcmp(p+n-52,"\0\0\0\34ptSA",8) || memcmp(p+n-56,p+n-20,4) || crc(p+n-48,32)!=i2_word(p+n-16,4,1)) return 0;
  Rd r = {p,n,n-44};
  int count = rd32(&r), us = rd32(&r), cols = rd16(&r), rows = rd16(&r), gap = rd16(&r), margin = rd16(&r);
  int flags = rd8(&r), k = rd8(&r); rd16(&r);
  int w = rd16(&r), h = rd16(&r), by = flags&1;
  if (count<1 || count>65535 || us<1 || us>1000000 || !z_dim(w,h) || k<1 || k>64 || gap>1024 || margin>1024 || cols<1 || cols>count || rows!=(count+cols-1)/cols) return 0;
  int64_t sw = (int64_t)cols*(w*k+gap)+2*margin-gap, sh = (int64_t)rows*(h*k+gap)+2*margin-gap;
  if (sw>IMG_MAX || sh>IMG_MAX || sw!=i2_word(p+16,4,1) || sh!=i2_word(p+20,4,1)) return 0;
  Img s = {0}; if (!png_read(p,n,&s)) return 0;
  Img m = i2_img(w,h); VSeq v = {.repeat = flags&2 ? 1 : -1}; int ok = !!m.p;
  v_meta(&v,p,n,count);
  for (int f=0; f<count && ok; f++) {
    int x = margin + (by ? f/rows : f%cols)*(w*k+gap), y = margin + (by ? f%rows : f/cols)*(h*k+gap);
    FR(j,h) {
      const u32 *q = s.p+(y+j*k)*s.w+x;
      if (k==1) memcpy(m.p+j*w,q,w*4); else FR(i,w) m.p[j*w+i] = q[i*k];
    }
    ok = v_emit(&v,&m,us);
  }
  free(s.p), free(m.p);
  if (!v_finish(&v,name,ok)) return 0;
  return A.sheet_cols = flags&4 ? 0 : cols, A.sheet_gap = gap, A.sheet_margin = margin, A.sheet_col = by, A.sheet_scale = k, 1;
}
static Img v_delta(const Img *m, Img prev, int *x, int *y, int even) {
  if (!prev.p) return *m;
  R box = {m->w, m->h, 0, 0};
  FR(j, m->h) {
    const u32 *p = m->p + j * m->w, *q = prev.p + j * m->w;
    if (!memcmp(p, q, m->w * 4)) continue;
    int i = 0, k = m->w; while (p[i] == q[i]) i++; while (p[k - 1] == q[k - 1]) k--;
    box.x0 = MIN(box.x0, i), box.y0 = MIN(box.y0, j), box.x1 = MAX(box.x1, k), box.y1 = j + 1;
  }
  if (empty(box)) box = (R){0, 0, 1, 1};
  *x = box.x0 & ~even, *y = box.y0 & ~even, prev.w = box.x1 - *x, prev.h = box.y1 - *y;
  FR(j, prev.h) memcpy(prev.p + j * prev.w, m->p + (*y + j) * m->w + *x, prev.w * 4);
  return prev;
}
static Img v_crop_gif(Img m,int *x,int *y) {
  int lo=m.w,hi=0,top=m.h,bottom=0;
  FR(j,m.h) {
    u32 *p=m.p+j*m.w; int a=0,b=m.w;
    while (a<b && p[a]>>24<128) a++;
    if (a==b) continue;
    while (p[b-1]>>24<128) b--;
    lo=MIN(lo,a),hi=MAX(hi,b),top=MIN(top,j),bottom=j+1;
  }
  if (!hi) return (Img){m.p,1,1};
  int w=hi-lo,h=bottom-top;
  if (w<m.w || top) FR(j,h) memmove(m.p+j*w,m.p+(top+j)*m.w+lo,w*4);
  return *x=lo,*y=top,(Img){m.p,w,h};
}
static void v_put24(Buf *b, u32 x) { put(b, &x, 3); }
static int v_ticks(int f, double *err, int hz, int max) {
  VDelay d=v_exact(f); if (!d.n && d.d==(u32)hz) return 0;
  double v=timeline_seconds(f)*hz+*err;
  int t=CL(round(v),1.,(double)max); *err=fabs(v-t)<=.5 ? v-t : 0;
  return t;
}
static VDelay v_ratio(int f) {
  VDelay d=v_exact(f); if (d.n<=65535 && d.d<=65535) return d;
  u32 a=v_gcd(d.n,d.d);
  if (d.n/a<=65535 && d.d/a<=65535) return (VDelay){d.n/a,d.d/a};
  double s=timeline_seconds(f);
  if (s>=65535) return (VDelay){65535,1};
  if (s<1./65535) return (VDelay){1,65535};
  u32 k=MIN(65535.,65535./MAX(s,1./s));
  return s<=1 ? (VDelay){k,round(k/s)} : (VDelay){round(k*s),k};
}
static int v_next(const Layer *l, int f) {
  if (!l->nk) return CS.nf;
  Key *k=key_at((Layer *)l,f); if (!k) return l->k->f;
  int next=k+1<l->k+l->nk ? k[1].f : CS.nf;
  if (k->tween && k+1<l->k+l->nk) return f+1;
  FR(i,k->c?k->c->ns:0) if (k->c->s[i].kind==S_SYM) return f+1;
  return next;
}
static int v_anim(Buf *b, int type) {
  int gif = type == 1, webp = type == 2, w = D.w * v_scale(), hgt = D.h * v_scale();
  if (!v_export(1000000) || !z_dim(w,hgt)) return 0;
  double err=0; u32 plays=timeline_plays();
  int seq=0,crop=!gif || D.bg>>24==255,next=0,x=0,y=0; Img prev={0},d={0};
  if (webp) {
    put(b, "RIFF\0\0\0\0WEBPVP8X", 16), put32(b, 10), put32(b, 18), v_put24(b, w - 1), v_put24(b, hgt - 1);
    put(b, "ANIM", 4), put32(b, 6), put32(b, 0), put16(b, MIN(65535u,plays));
  } else if (!gif) {
    u32 a[] = {__builtin_bswap32(CS.nf), __builtin_bswap32(plays)};
    z_pnghead(b, w, hgt, 4), z_png(b, "acTL", a, 8);
  }
  FR(f, CS.nf) {
    int same=f<next;
    Img m=same?prev:v_frame(f); if (!m.p) return free(prev.p),0;
    if (!same) {
      next=CS.nf;
      for (int i=0;i<CS.nl && next>f+1;i++) if (CS.l[i].vis) {
        int t=v_next(CS.l+i,f);next=MIN(t,next);
      }
      x=y=0,d=crop?v_delta(&m,prev,&x,&y,webp):m;
    } else if (crop) x=y=0,d=(Img){m.p,1,1};
    if (webp) {
      if (!prev.p && CS.nf > 1) {
        prev = i2_img(m.w, m.h); if (!prev.p) return free(m.p), 0;
        memcpy(prev.p, m.p, m.w * m.h * 4), d = prev;
      }
      int at = b->n + 8;
      put(b, "ANMF", 4), put32(b, 0), v_put24(b, x / 2), v_put24(b, y / 2), v_put24(b, d.w - 1), v_put24(b, d.h - 1);
      v_put24(b,v_ticks(f,&err,1000,0xffffff)), put8(b, 2), i2_wpchunk(b, &d), i2_put32(b, at - 4, b->n - at);
    } else if (gif) {
      if (f && !crop && (!same || f==1)) d=v_crop_gif(m,&x,&y);
      int hold=!crop && next>f+1; u32 blank=0; Img q=d;
      if (same && !crop) {
        if (hold) q=(Img){&blank,1,1}; else memset(d.p,0,(size_t)d.w*d.h*4);
      }
      if (!i2_gifpg(b,&q,v_ticks(f,&err,100,65535),x,y,plays,hold)) b->cap=-1;
    } else {
      u8 fc[26]; Buf h = {fc, 0, 26}; VDelay den=v_ratio(f);
      put32b(&h, seq++), put32b(&h, d.w), put32b(&h, d.h), put32b(&h, x), put32b(&h, y), put16b(&h, den.n), put16b(&h, den.d), put16(&h, 0);
      z_png(b, "fcTL", fc, 26), z_pngdata(b, &d, 4, f ? seq++ : -1);
    }
    if (!same) free(prev.p);
    if (b->cap<0 || !io_ok()) return free(m.p),0;
    if (crop || next>f+1) prev=m; else free(m.p),prev=(Img){0};
  }
  free(prev.p); if (gif) put8(b, 59); else if (webp) i2_put32(b, 4, b->n - 8); else z_png(b, "IEND", 0, 0);
  return CS.nf > 0 && b->cap >= 0;
}
static int v_gif(Buf *b) { return v_anim(b, 1); }
static int v_apng(Buf *b) { return v_anim(b, 0); }
static int v_webp(Buf *b) { return v_anim(b, 2); }
static int v_sheet(Buf *b) {
  int w, h, cols, rows, k = v_scale(), g = CL(A.sheet_gap, 0, 1024), d = CL(A.sheet_margin, 0, 1024);
  if (!v_export(1000000) || !v_sizes(&w,&h,&cols,&rows)) return 0;
  Img s = i2_img(w,h); if (!s.p) return 0;
  FR(f, CS.nf) {
    Img m = i2_frame(f); if (!m.p) return free(s.p), 0;
    int x = d + (A.sheet_col ? f / rows : f % cols) * (D.w*k + g);
    int y = d + (A.sheet_col ? f % rows : f / cols) * (D.h*k + g);
    i2_stamp(s.p + y*w+x, w, &m, k), free(m.p);
  }
  v_png(b,&s), free(s.p);
  if (b->cap>=0 && b->n>16 && CS.nf<=65535) {
    u32 a[] = {CS.nf,roundf(1e6f/D.fps),cols|rows<<16,g|d<<16,(A.sheet_col!=0)+2*!!A.loop+4*!A.sheet_cols+(k<<8),D.w|D.h<<16,i2_word(b->p+b->n-16,4,0)};
    b->n -= 12, z_png(b,"ptSA",a,sizeof a), z_png(b,"IEND",0,0);
  }
  return b->cap>=0 && io_ok();
}
static int v_zip(Buf *b) {
  Zip z = {0}; if (!v_export(65535)) return 0;
  FR(f, CS.nf) {
    Img m = v_frame(f); Buf p = {0}; char name[32];
    if (m.p) { if (f) png_write(&p,&m); else v_png(&p,&m); }
    free(m.p); if (!io_ok() || p.cap < 0 || !p.n || z.b.n > MEM_MAX - p.n - 256 - z.dir.n) return free(p.p), free(z.b.p), free(z.dir.p), 0;
    snprintf(name, sizeof name, "Frame-%05d.png", f + 1), zip_add(&z, name, p.p, p.n, 1), free(p.p);
  }
  zip_end(&z), *b = z.b;
  if (b->n<22) return 0;
  if (b->cap >= 0) {
    int at = b->n; putfmt(b, "Paint/1 %d %d", (int)roundf(1e6f / D.fps), !!A.loop);
    if (b->cap>=0) b->p[at-2]=b->n-at;
  }
  return b->cap>=0 && io_ok();
}
typedef struct { const u8 *e; Rd raw; int method, num; } VEntry;
static int v_order(const void *a, const void *b) {
  const VEntry *x = a, *y = b;
  return x->num!=y->num ? x->num-y->num : (x->e>y->e)-(x->e<y->e);
}
static int v_rz(const char *name, const u8 *p, int n) {
  if (n<22 || memcmp(p,"PK\3\4",4)) return 0;
  Rd d = z_dir(p,n), raw; int us = 41667, method, count = 0, ok = 0; char s[256]; const u8 *e; VSeq v = {0};
  if (!d.p) return 0;
  if (d.n+30<n && (!memcmp(p+d.n+22,"Paint/1 ",8) || !memcmp(p+d.n+22,PREVIOUS_NAME " ",8))) {
    Rd r = {p,n,d.n+30}; int t = i2_num(&r); if (t>0) us = t;
    if (r.i+1<n && p[r.i]==' ') v.repeat = p[r.i+1]=='1' ? 1 : -1;
  }
  VEntry *items = 0;
  while (d.i<d.n) {
    e = z_entry(&d,n,s,&raw,&method); if (!e || !raw.p) goto done;
    int k = strlen(s);
    if (!k || !strcmp(s,PROJECT_PATH) || !strcmp(s,PREVIOUS_NAME "/project.ptm") || s[k-1]=='/' || *s=='.' || !strncmp(s,"__MACOSX/",9) || strstr(s,"/.")) continue;
    if (k<5 || s[k-4]!='.' || (s[k-3]|32)!='p' || (s[k-2]|32)!='n' || (s[k-1]|32)!='g' || count>=65535) goto done;
    if (!(count&(count-1))) {
      VEntry *tmp = realloc(items,(count ? 2*count : 1)*sizeof *tmp); if (!tmp) goto done;
      items = tmp;
    }
    int i = k-4, num = 0;
    while (i && s[i-1]>='0' && s[i-1]<='9') i--;
    for (; i<k-4 && num<100000000; i++) num = num*10+s[i]-'0';
    items[count++] = (VEntry){e,raw,method,num};
  }
  if (count>1) qsort(items,count,sizeof *items,v_order);
  FR(i,count) {
    VEntry t = items[i]; int len = 0; u8 *data = z_extract(t.e,t.raw,t.method,&len); Img m = {0};
    if (!i && data && !as_image()) v_meta(&v,data,len,count);
    ok = data && png_read(data,len,&m) && v_emit(&v,&m,us);
    free(m.p), free(data); if (!ok || as_image()) break;
  }
done:
  return free(items), v_finish(&v,name,ok);
}
static int v_avi(Buf *b) {
  Buf idx = {0}; int w = D.w * v_scale(), h = D.h * v_scale(), n = CS.nf;
  if (!v_export(1000000) || !z_dim(w,h)) return 0;
  int size = w * h * 3;
  u32 main[] = {roundf(1e6f / D.fps), 0, 0, 16, n, 0, 1, size, w, h, 0, 0, 0, 0};
  u32 stream[] = {0, 0, 0, 1000, roundf(1000 * D.fps), 0, n, size, ~0u, 0, 0, (u32)h << 16 | w};
  put(b, "RIFF\0\0\0\0AVI LIST", 16), put32(b, 192), put(b, "hdrlavih", 8), put32(b, 56), put(b, main, sizeof main);
  put(b, "LIST", 4), put32(b, 116), put(b, "strlstrh", 8), put32(b, 56), put(b, "vidsMJPG", 8), put(b, stream, sizeof stream);
  put(b, "strf", 4), put32(b, 40), put32(b, 40), put32(b, w), put32(b, h), put16(b, 1), put16(b, 24), put(b, "MJPG", 4), put32(b, size), put(b, 0, 16);
  int pos = b->n + 8; put(b, "LIST\0\0\0\0movi", 12);
  FR(f, n) {
    Img m = v_frame(f); if (!m.p) return free(idx.p), 0;
    int at = b->n; put(b, "00dc", 4), put32(b, 0), jpg_write(b, &m, A.quality), free(m.p);
    int l = b->n - at - 8; i2_put32(b, at + 4, l); if (l & 1) put8(b, 0);
    put(&idx, "00dc", 4), put32(&idx, 16), put32(&idx, at - pos), put32(&idx, l);
    if (b->cap < 0 || idx.cap < 0 || !io_ok()) return free(idx.p), 0;
  }
  i2_put32(b, pos - 4, b->n - pos), put(b, "idx1", 4), put32(b, idx.n), put(b, idx.p, idx.n), i2_put32(b, 4, b->n - 8);
  return free(idx.p), b->cap >= 0;
}
static int v_avi_frames(Rd r, VSeq *v, int us, int nest) {
  Rd q; const u8 *id;
  while ((id = i2_chunk(&r, &q))) {
    if (nest && !memcmp(id, "LIST", 4) && q.n >= 4 && !memcmp(q.p, "rec ", 4)) {
      q.i = 4; if (!v_avi_frames(q, v, us, 0)) return 0;
    } else if (q.n && id[2] == 'd' && (id[3] == 'c' || id[3] == 'b')) {
      Img m = {0}; if (!jpg_read(q.p, q.n, &m) && !png_read(q.p, q.n, &m)) return 0;
      int ok = v_emit(v, &m, us); free(m.p); if (!ok) return 0;
    }
    if (v->n && as_image()) return 1;
  }
  return !r.err;
}
static int v_ra(const char *name, const u8 *p, int n) {
  if (n < 32 || memcmp(p, "RIFF", 4) || memcmp(p + 8, "AVI ", 4)) return 0;
  Rd r = {p, n, 12}, q, s; const u8 *id; int us = 0;
  while ((id = i2_chunk(&r, &q))) if (!memcmp(id, "LIST", 4) && q.n >= 4) {
    q.i = 4;
    if (!memcmp(q.p, "hdrl", 4)) {
      while ((id = i2_chunk(&q, &s))) if (!memcmp(id, "avih", 4) && s.n >= 40) { int u = rd32(&s); us = CL(u, 1, 1000000000); }
    } else if (us && !memcmp(q.p, "movi", 4)) {
      VSeq v = {0}; int ok = v_avi_frames(q, &v, us, 1); return v_finish(&v, name, ok);
    }
  }
  return 0;
}
static int v_u24(Rd *r) { int x = rd16(r); return x | rd8(r) << 16; }
static int v_rw(const char *name, const u8 *p, int n) {
  if (n < 50 || memcmp(p, "RIFF", 4) || memcmp(p + 8, "WEBPVP8X", 8) || !(p[20] & 2)) return 0;
  Rd r = {p, n, 24}, q; int w = 1 + v_u24(&r), h = 1 + v_u24(&r), ok = 0; u32 bg = 0;
  Img m = i2_img(w, h); if (!m.p) return 0;
  VSeq v = {.turn=i2_origin(p,n)}; const u8 *id;
  while ((id = i2_chunk(&r, &q))) {
    if (!memcmp(id, "ANIM", 4) && q.n == 6 && !v.n) {
      bg = i2_swap(rd32(&q)), v_repeat(&v,rd16(&q)); if (p[20]&16) bg=0; if (bg) FR(i, w * h) m.p[i] = bg;
    } else if (!memcmp(id, "ANMF", 4)) {
      int x = 2 * v_u24(&q), y = 2 * v_u24(&q), a = 1 + v_u24(&q), b = 1 + v_u24(&q), d = v_u24(&q), f = rd8(&q);
      ok = 0; if (q.err || x + a > w || y + b > h) break;
      v_span(&v,d,1000); Img z = {0};
      ok = i2_vframe(q, &z) && z.w == a && z.h == b && v_blit(&v, &m, &z, x, y, !(f & 2), f & 1, bg, d ? MIN(d, 1000000) * 1000 : 100000);
      free(z.p); if (!ok || as_image()) break;
    }
  }
  return free(m.p), v_finish(&v, name, ok && !r.err);
}
static int v_ani(Buf *b) {
  int n = CS.nf; if (!v_export(65535)) return 0;
  double period = 60./D.fps;
  u32 h[] = {36,n,n,0,0,0,0,MAX(1,round(period)),1};
  put(b,"RIFF\0\0\0\0ACONanih",16), put32(b,36), put(b,h,sizeof h);
  if (v_clock() || (period!=h[7] && period>1)) {
    double err=0; put(b,"rate",4), put32(b,4*n);
    FR(i,n) put32(b,v_ticks(i,&err,60,60000));
  }
  int pos = b->n + 8;
  put(b,"LIST\0\0\0\0fram",12);
  FR(i,n) {
    Img m = MAX(D.w,D.h) >= 256 ? i2_frame(i) : v_frame(i);
    if (!m.p) return 0;
    int at = b->n + 8;
    put(b,"icon\0\0\0",8), i2_icon(b,&m,1), free(m.p);
    if (b->cap < 0) return 0;
    i2_put32(b,at-4,b->n-at);
  }
  i2_put32(b,pos-4,b->n-pos), i2_put32(b,4,b->n-8);
  return b->cap>=0 && io_ok();
}
static int v_rani(const char *name, const u8 *p, int n) {
  if (n < 68 || memcmp(p,"RIFF",4) || memcmp(p+8,"ACON",4)) return 0;
  Rd r = {p,n,12}, q, frames = {0}, seq = {0}, times = {0};
  int count = 0, steps = 0, rate = 0; const u8 *id;
  while ((id = i2_chunk(&r,&q))) {
    if (!memcmp(id,"anih",4) && q.n >= 36) {
      q.i = 4, count = rd32(&q), steps = rd32(&q), q.i = 28, rate = rd32(&q);
      if (!(rd32(&q)&1)) return 0;
    } else if (!memcmp(id,"rate",4)) times = q;
    else if (!memcmp(id,"seq ",4)) seq = q;
    else if (!memcmp(id,"LIST",4) && q.n >= 4 && !memcmp(q.p,"fram",4)) frames = q, frames.i = 4;
  }
  if (!steps) steps = count;
  if (r.err || count < 1 || count > 65535 || steps < 1 || steps > 65535 || !frames.p || (seq.p && steps > seq.n/4)) return 0;
  Rd *list = malloc(count*sizeof *list); if (!list) return 0;
  int nf = 0;
  while ((id = i2_chunk(&frames,&q))) if (nf < count && !memcmp(id,"icon",4)) list[nf++] = q;
  VSeq v = {.repeat=1}; int ok = nf == count && !frames.err;
  for (int i=0; i<steps && ok; i++) {
    int k = seq.p ? (int)rd32(&seq) : i%count;
    if (k < 0 || k >= nf) { ok = 0; break; }
    int d = i < times.n/4 ? (int)rd32(&times) : rate;
    v_span(&v,CL(d,1,60000),60); Img m = {0};
    ok = i2_ico(list[k].p,list[k].n,&m) && v_emit(&v,&m,(CL(d,1,60000)*1000000ll+30)/60);
    free(m.p); if (as_image()) break;
  }
  return free(list), v_finish(&v,name,ok);
}
static int v_flchunk(Rd r, int t, u32 *pal, u8 *ix, int w, int h) {
  if (t == 4 || t == 11) {
    int n = rd16(&r), k = 0;
    FR(i,n) {
      k += rd8(&r); int l = rd8(&r); if (!l) l = 256;
      if (l > 256-k) return 0;
      FR(j,l) {
        const u8 *p = rdn(&r,3); if (!p) return 0;
        u32 c = RGBA(p[0],p[1],p[2],0);
        pal[k++] = 0xff000000 | (t == 4 ? c : ((c & 0x3f3f3f)<<2) | ((c>>4)&0x030303));
      }
    }
  } else if (t == 13) memset(ix,0,w*h);
  else if (t == 16) {
    int stride = r.n >= ((w+3)&~3)*h ? (w+3)&~3 : w;
    if (r.n < w*h) return 0;
    FR(j,h) memcpy(ix+j*w,r.p+j*stride,w);
  } else if (t == 7 || t == 12 || t == 15) {
    int y = t == 12 ? rd16(&r) : 0, lines = t == 15 ? h : rd16(&r), k = t == 7 ? 2 : 1;
    if (lines > h-y) return 0;
    FR(j,lines) {
      int x = 0, pack = k == 2 ? rd16(&r) : rd8(&r);
      while (pack >= 0x8000) {
        if (pack >= 0xc000) { if (65536-pack>h-y) return 0; y += 65536-pack; }
        else if (y < h) ix[y*w+w-1] = pack;
        pack = rd16(&r);
      }
      if (y >= h || r.err) return 0;
      u8 *d = ix + y++*w;
      while (t == 15 ? x < w : pack-- > 0) {
        if (t != 15) x += rd8(&r);
        int c = (int8_t)rd8(&r), l = abs(c)*k;
        if (t == 15) c = -c;
        if (l > w-x || (!l && t == 15)) return 0;
        const u8 *p = rdn(&r,c < 0 ? k : l); if (!p) return 0;
        if (c >= 0) memcpy(d+x,p,l);
        else if (k == 1) memset(d+x,*p,l);
        else for (int i=0;i<l;i+=2) memcpy(d+x+i,p,2);
        x += l;
      }
    }
  }
  return !r.err;
}
static int v_rfl(const char *name, const u8 *p, int n) {
  if (n < 144 || p[5] != 0xaf || (p[4] != 0x11 && p[4] != 0x12)) return 0;
  Rd r = {p,n,6}; int frames = rd16(&r), w = rd16(&r), h = rd16(&r), depth = rd16(&r);
  if (!frames || !z_dim(w,h) || (depth && depth != 8)) return 0;
  r.i = 16; int ms = p[4] == 0x11 ? (rd16(&r)*1000+35)/70 : (int)rd32(&r); r.i = 128;
  u32 pal[256]; FR(i,256) pal[i] = 0xff000000;
  Img m = i2_img(w,h); if (!m.p) return 0;
  u8 *ix = calloc(w,h); VSeq v = {.repeat = (p[14]&2) ? 1 : -1}; int ok = 0;
  while (ix && r.i <= r.n-6) {
    int len = rd32(&r), type = rd16(&r); if (len < 6) break;
    const u8 *q = rdn(&r,len-6); if (!q) break;
    if (type != 0xf1fa) continue;
    if (len < 16) break;
    Rd z = {q,len-6}; int chunks = rd16(&z), delay = rd16(&z); z.i = 10;
    FR(i,chunks) {
      int l = rd32(&z), t = rd16(&z); const u8 *s = l >= 6 ? rdn(&z,l-6) : 0;
      if (!s || !v_flchunk((Rd){s,l-6},t,pal,ix,w,h)) { z.err = 1; break; }
    }
    if (z.err) break;
    FR(i,w*h) m.p[i] = pal[ix[i]];
    if (!v_emit(&v,&m,CL(delay ? delay : ms ? ms : 70,1,1000000)*1000)) break;
    if (v.n == frames || as_image()) { ok = 1; break; }
  }
  return free(ix), free(m.p), v_finish(&v,name,ok);
}
static int v_lc(Buf *b, const u8 *p, const u8 *q, int w, int h) {
  int at = b->n, lo = 0, hi = h;
  while (lo<h && !memcmp(p+lo*w,q+lo*w,w)) lo++;
  while (hi>lo && !memcmp(p+(hi-1)*w,q+(hi-1)*w,w)) hi--;
  put16(b,12), put16(b,lo), put16(b,hi-lo);
  for (int y=lo;y<hi;y++) {
    int head = b->n, count = 0, x = 0, end = w;
    const u8 *a = p+y*w, *z = q+y*w;
    put8(b,0);
    while (end && a[end-1] == z[end-1]) end--;
    while (x<end) {
      int skip = x;
      while (x<end && x-skip < 255 && a[x]==z[x]) x++;
      put8(b,x-skip);
      int e = x+1, limit = MIN(x+127,end);
      while (e<limit && a[x]==a[e]) e++;
      if (e-x >= 3) put8(b,x-e), put8(b,a[x]);
      else {
        while (e<limit && (e+2>=end || ((a[e]!=z[e] || a[e+1]!=z[e+1] || a[e+2]!=z[e+2]) && (a[e]!=a[e+1] || a[e]!=a[e+2])))) e++;
        put8(b,e-x), put(b,a+x,e-x);
      }
      x = e;
      if (++count>255) return 0;
    }
    if (b->cap<0 || b->n-at>w*h/2) return 0;
    b->p[head] = count;
  }
  return 1;
}
static Img v_fit(int f) {
  Img m = i2_frame(f); if (!m.p || (m.w==320 && m.h==200)) return m;
  Img dst = i2_img(320,200);
  if (dst.p) {
    double k = MIN(320./m.w,200./m.h);
    int w = MAX(1,(int)round(k*m.w)), h = MAX(1,(int)round(k*m.h));
    FR(y,h) FR(x,w) dst.p[(y+(200-h)/2)*320+x+(320-w)/2] = m.p[((2*y+1)*m.h/(2*h))*m.w+(2*x+1)*m.w/(2*w)];
  }
  return free(m.p),dst;
}
static int v_flic(Buf *b, int oldfmt) {
  int n = CS.nf, w = oldfmt ? 320 : D.w*v_scale(), h = oldfmt ? 200 : D.h*v_scale(), len = 0;
  if (!v_export(oldfmt?4000:65535) || !z_dim(w,h)) return 0;
  double err=0; u32 hdr[32] = {0,0xaf12 | (u32)n<<16,w | (u32)h<<16,A.loop ? 0x30008 : 0x10008,roundf(1000/D.fps),[9]=65536,1,[20]=128};
  if (oldfmt) hdr[1]--, hdr[4] = MAX(1,roundf(70/D.fps)), hdr[9] = hdr[10] = hdr[20] = 0;
  put(b,hdr,128);
  int delta = w*h <= (1<<23) && n>1;
  u8 *ix = malloc(w*h*(1+delta)); if (!ix) return 0;
  u32 old[256] = {0}; int first = 0, global = 1;
  FR(f,n) {
    Img m = oldfmt ? v_fit(f) : v_frame(f); if (!m.p) return free(ix),0;
    FR(i,w*h) if (m.p[i]>>24 < 255) m.p[i] = over(~0u,premul(m.p[i]));
    u32 pal[256] = {0}; int np = i2_quant(&m,pal,ix,0); free(m.p); if (!np) return free(ix),0;
    if (oldfmt) FR(i,np) pal[i] = (pal[i]>>2)&0x3f3f3f;
    int at = b->n;
    if (global) {
      u8 map[256];
      FR(i,np) {
        int k = 0; while (k<len && old[k]!=pal[i]) k++;
        if (k == 256) { global = 0; break; }
        if (k == len) old[len++] = pal[i];
        map[i] = k;
      }
      if (global) FR(i,w*h) ix[i] = map[ix[i]];
    }
    int change = !f || !global;
    put32(b,0), put16(b,0xf1fa), put16(b,1+change), put16(b,oldfmt ? 0 : v_ticks(f,&err,1000,65535)), put(b,0,6);
    if (change) {
      put32(b,778), put16(b,oldfmt ? 11 : 4), put16(b,1), put16(b,0);
      if (!f) put(b,0,768); else FR(i,256) put(b,pal+i,3);
    }
    int pos = b->n; put32(b,0);
    if (!f || !delta || !v_lc(b,ix,ix+w*h,w,h)) {
      if (b->cap<0) return free(ix),0;
      b->n = pos+4, put16(b,15);
      FR(y,h) {
        int start = b->n; put8(b,0);
        int packs = i2_pack(b,ix+y*w,w,1);
        if (b->cap < 0) return free(ix),0;
        b->p[start] = MIN(255,packs);
      }
      if (!(w%4) && b->n-pos-6 >= w*h) b->n = pos+4, put16(b,16), put(b,ix,w*h);
    }
    if (delta) memcpy(ix+w*h,ix,w*h);
    if (b->n&1) put8(b,0);
    i2_put32(b,pos,b->n-pos), i2_put32(b,at,b->n-at);
    if (b->cap<0 || !io_ok()) return free(ix),0;
    if (!f) { first = b->n-at; if (!oldfmt) i2_put32(b,84,b->n); }
  }
  if (b->cap >= 0) FR(i,len) memcpy(b->p+154+3*i,old+i,3);
  if (b->cap>=0 && A.loop && z_room(b,first)) memcpy(b->p+b->n,b->p+128,first), b->n += first;
  return free(ix), i2_put32(b,0,b->n), b->cap >= 0;
}
static int v_flc(Buf *b) { return v_flic(b,0); }
static int v_fli(Buf *b) { return v_flic(b,1); }
static int v_tif(Buf *b) {
  double err=0; int pos = 0; if (!v_export(65535)) return 0;
  FR(i,CS.nf) {
    Img m = v_frame(i); if (!m.p) return 0;
    pos = i2_twrite(b,&m,pos,2+v_ticks(i,&err,1000000,1000000000)); free(m.p); if (!pos) return 0;
  }
  return b->cap>=0;
}
static int v_rtif(const char *name, const u8 *p, int n) {
  I2page t;
  if (as_image() || !i2_tread(p,n,0,0,&t) || !t.next || t.layers.p) return 0;
  VSeq v = {.repeat=t.repeat}; int ok = 1;
  u32 at = i2_word(p+4,4,*p=='M');
  for (int i=0; at && ok; i++) {
    if (i>=65535 || !i2_tread(p,n,at,0,&t) || (t.next && t.next<=at)) { ok = 0; break; }
    if (!(t.sub&5)) {
      Img m = {0};
      ok = i2_tread(p,n,at,&m,0) && v_emit(&v,&m,t.us ? t.us : 1000000);
      free(m.p);
    }
    at = t.next;
  }
  return v_finish(&v,name,ok);
}
static const Fmt movie_fmts[] = {
  {"gif", "Animated GIF", FM_ANIM | FM_OPEN | FM_SAVE, v_rg, v_gif},
  {"apng png", "Animated PNG", FM_ANIM | FM_OPEN | FM_SAVE, v_rp, v_apng},
  {"png", "Sprite sheet", FM_ANIM | FM_OPEN | FM_SAVE, v_rs, v_sheet},
  {"zip", "PNG sequence", FM_ANIM | FM_OPEN | FM_SAVE, v_rz, v_zip},
  {"avi", "Motion JPEG video", FM_ANIM | FM_OPEN | FM_SAVE, v_ra, v_avi},
  {"webp", "Animated lossless WebP", FM_ANIM | FM_OPEN | FM_SAVE, v_rw, v_webp},
  {"ani", "Animated cursor", FM_ANIM | FM_OPEN | FM_SAVE, v_rani, v_ani},
  {"flc", "Autodesk Animator Pro", FM_ANIM | FM_OPEN | FM_SAVE, v_rfl, v_flc},
  {"fli", "Animator FLI (320 x 200)", FM_ANIM | FM_OPEN | FM_SAVE, v_rfl, v_fli},
  {"tif tiff", "Multipage TIFF", FM_ANIM | FM_OPEN | FM_SAVE, v_rtif, v_tif},
  {0}};
