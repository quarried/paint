typedef struct { float x, y, w; int brk; } FP;
typedef struct { V a, b; } Box;
static struct { FP *p; int n, cap; } f_fl;
#define TEXT_W .09f
static const Box f_nil = {{1e9f, 1e9f}, {-1e9f, -1e9f}};

static V f_add(V a, V b, float k) { return (V){a.x + b.x * k, a.y + b.y * k}; }
static V f_lv(V a, V b, float t) { return (V){a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t}; }
static float f_dist(V a, V b) { return hypotf(a.x - b.x, a.y - b.y); }
static V f_unit(V a, V b) { float d = f_dist(a, b); return d > 1e-6f ? (V){(b.x - a.x) / d, (b.y - a.y) / d} : (V){0, 0}; }
static float f_scale(M m) { return sqrtf(fabsf(m.a * m.d - m.b * m.c)); }
static M f_about(M m, V c) { V d = app((M){m.a, m.b, m.c, m.d, 0, 0}, c); m.e = c.x - d.x, m.f = c.y - d.y; return m; }
static Box f_ext(Box b, V v) { return (Box){{MIN(b.a.x, v.x), MIN(b.a.y, v.y)}, {MAX(b.b.x, v.x), MAX(b.b.y, v.y)}}; }
static Box f_xbox(Box b, M m) { Box r = f_nil; if (b.a.x <= b.b.x) FR(i, 4) r = f_ext(r, app(m, (V){i & 1 ? b.b.x : b.a.x, i & 2 ? b.b.y : b.a.y})); return r; }
static Box f_jbox(Box a, Box b) { return b.a.x > b.b.x ? a : f_ext(f_ext(a, b.a), b.b); }
static V f_mid(Box b) { return f_lv(b.a, b.b, .5f); }
static R f_rect(Box b) { return b.a.x > b.b.x ? (R){0} : (R){(int)floorf(CL(b.a.x, -1e6f, 1e6f)) - 1, (int)floorf(CL(b.a.y, -1e6f, 1e6f)) - 1, (int)ceilf(CL(b.b.x, -1e6f, 1e6f)) + 1, (int)ceilf(CL(b.b.y, -1e6f, 1e6f)) + 1}; }
static int f_next(const Shape *s, int i) {
  if (i + 1 < s->nn && !s->n[i + 1].brk) return i + 1;
  int b = i; while (b && !s->n[b].brk) b--;
  return s->closed && b < i ? b : -1;
}
static void f_ctl(const Shape *s, int i, int j, V *c) { Node *a = s->n + i, *b = s->n + j; c[0] = (V){a->x, a->y}, c[1] = (V){a->x + a->ox, a->y + a->oy}, c[2] = (V){b->x + b->ix, b->y + b->iy}, c[3] = (V){b->x, b->y}; }
static int f_flatseg(const V *c) { return c[0].x == c[1].x && c[0].y == c[1].y && c[2].x == c[3].x && c[2].y == c[3].y; }
static V f_bez(const V *c, float t) { V a = f_lv(c[0], c[1], t), b = f_lv(c[1], c[2], t), d = f_lv(c[2], c[3], t); return f_lv(f_lv(a, b, t), f_lv(b, d, t), t); }
static int f_points(FP **p,int *cap) {
  int n=MIN(*cap*2+256,MEM_MAX/(int)sizeof(FP));
  if(n<=*cap || !resize_array(p,n,sizeof(FP)))return io_limit();
  return *cap=n,1;
}
static int f_pt(V v, float w, int brk) {
  if (f_fl.n==f_fl.cap && !f_points(&f_fl.p,&f_fl.cap)) return f_fl.n=0;
  f_fl.p[f_fl.n++] = (FP){CL(v.x, -1e6f, 1e6f), CL(v.y, -1e6f, 1e6f), w, brk};
  return 1;
}
#include "type.h"
static void f_flat(const Shape *s, M m, float r) {
  f_fl.n = 0; if (!s->n || !io_ok()) return; V c[4]; m = mul(m, s->m);
  FR(i, s->nn) {
    Node *a = s->n + i; int j = f_next(s, i), n = 1;
    if ((!i || a->brk) && !f_pt(app(m, (V){a->x, a->y}), a->w, 1)) return;
    if (j < 0) continue;
    f_ctl(s, i, j, c); FR(k, 4) c[k] = app(m, c[k]);
    if (!f_flatseg(c)) {
      float d = MAX(hypotf(c[0].x - 2 * c[1].x + c[2].x, c[0].y - 2 * c[1].y + c[2].y), hypotf(c[1].x - 2 * c[2].x + c[3].x, c[1].y - 2 * c[2].y + c[3].y));
      n = (int)CL(sqrtf(7.5f * d * (1 + r / (f_dist(c[0], c[3]) + 1))) + 1, 1.f, 200.f);
    }
    for (int k = 1; k <= n; k++) if (!f_pt(f_bez(c, k / (float)n), a->w + (s->n[j].w - a->w) * k / n, 0)) return;
  }
}
static int f_frame(const Shape *s, float el) { int n = MAX(1, D.s[s->sym].nf), f = s->sf + (int)el; return s->loop ? (f % n + n) % n : CL(f, 0, n - 1); }
static Box f_symbox(int sym, int f, int tight);
static float f_limit(const LineStyle *p) { return p->limit>=1?MIN(p->limit,1000):4; }
static float f_markerzoom(float v) { return v>0?CL(v,.5f,3):1; }
static float f_reach(const Shape *s) {
  const LineStyle *p=&s->stroke;
  float k=MAX(p->join==1?f_limit(p):1,p->cap==2?1.415f:1);
  if(s->closed)return p->placement?2*k:k;
  if(p->head)k=MAX(k,6*f_markerzoom(p->headscale));
  if(p->tail)k=MAX(k,6*f_markerzoom(p->tailscale));
  return k;
}
static int f_radius(float size) { return (int)(CL(size,0,300)*.5f+.5f); }
static int f_padding(const Shape *s,float k) {
  if(!s->blur && !s->shadow && !s->glow)return 0;
  float r=MIN(s->shadow*k,300);
  return 3*f_radius(s->blur*k)+MAX(3*f_radius(s->glow*k),3*f_radius(r)+(int)(r*.7f+.5f))+3;
}
static Box f_box(const Shape *s, M m, float el, int tight) {
  Box b = f_nil; float k = f_scale(m), p = 0;
  if (s->kind == S_PATH && tight) { f_flat(s, m, 0); FR(i, f_fl.n) b = f_ext(b, (V){f_fl.p[i].x, f_fl.p[i].y}); }
  else if (s->kind == S_PATH) { M e = mul(m, s->m); FR(i, s->nn) { Node *n = s->n + i; b = f_ext(f_ext(f_ext(b, app(e, (V){n->x, n->y})), app(e, (V){n->x + n->ix, n->y + n->iy})), app(e, (V){n->x + n->ox, n->y + n->oy})); } p = s->line.kind ? s->width*f_scale(e)*.5f*f_reach(s)+1 : 0; }
  else if (s->kind == S_TEXT) {
    M e=mul(m,s->m);b=f_xbox(t_box(s),e);
    if (s->line.kind) p=s->width*f_scale(e)*.5f+1;
  }
  else if (s->sym > 0 && s->sym < D.ns) b = f_xbox(f_symbox(s->sym, f_frame(s, el), tight), mul(m, s->m));
  if (tight || b.a.x > b.b.x) return b;
  p+=f_padding(s,k);
  return (Box){{b.a.x - p, b.a.y - p}, {b.b.x + p, b.b.y + p}};
}
static R f_area(const Shape *s, M m, float el) { return f_rect(f_box(s, m, el, 0)); }

static void f_poly(const V *v, int n) { FR(i, n) cov_line(v[i], v[i + 1 < n ? i + 1 : 0]); }
static void f_wedge(V c, float r, float a, float b) {
  V v[66]; int n = CL((int)ceilf((b - a) * sqrtf(r)), 1, 64); v[0] = c;
  FR(i, n + 1) { float t = a + (b - a) * i / n; v[i + 1] = (V){c.x + cosf(t) * r, c.y + sinf(t) * r}; }
  f_poly(v, n + 2);
}
static int f_softjoin(const LineStyle *s,float dt,float cr,float r,float a,float b) {
  return dt>.8f && r*fabsf(cr)/(1+dt)<.5f*MIN(a,b) && (s->join!=2 || dt>.9995f);
}
static int f_nonuniform(const Shape *s) {
  if(s->stroke.profile)return 1;
  if(s->kind==S_PATH && s->line.kind && s->width>0) FR(i,s->nn) if(s->n[i].w!=1)return 1;
  return 0;
}
static int f_varies(const Shape *s) {
  return s->kind==S_PATH && s->line.kind && s->width>0 &&
    (f_nonuniform(s) || (s->closed?s->stroke.placement:s->stroke.head||s->stroke.tail));
}
static void f_borderpt(Shape *d,V p,int start) {
  if(d->nn>=262144 || d->nn<0 || !isfinite(p.x+p.y)) {d->nn=-1;return;}
  if(!start && d->nn>0 && d->n[d->nn-1].x==p.x && d->n[d->nn-1].y==p.y)return;
  if(!R_PUSH(d->n,d->nn,(Node){.x=p.x,.y=p.y,.w=1,.brk=start}))d->nn=-1;
}
static void f_borderarc(Shape *d,V p,float r,float a,float span,int start) {
  int n=CL((int)ceilf(span*sqrtf(r)),1,64);
  FR(i,n+1) {
    float t=a+span*i/n;
    f_borderpt(d,(V){p.x+cosf(t)*r,p.y+sinf(t)*r},start&&!i);
  }
}
static void f_border(Shape *d,FP *q,int n,float r,int closed,const LineStyle *s) {
  const float pi=3.14159265f;
  if(n<2) {
    if(!n || s->cap==1)return;
    V p={q->x,q->y};float w=MAX(.001f,r*q->w);
    if(!s->cap)f_borderarc(d,p,w,0,2*pi,1);
    else FR(i,4)f_borderpt(d,(V){p.x+(i==1||i==2?w:-w),p.y+(i<2?-w:w)},!i);
    return;
  }
  int cl=closed && n>3;
  n-=cl;
  FR(side,2) FR(j,n) {
    int k=side?n-j-1:j,dir=side?-1:1;
    FP a=q[(k+n-dir)%n],b=q[k],c=q[(k+dir+n)%n];
    V x={a.x,a.y},p={b.x,b.y},y={c.x,c.y},u=f_unit(x,p),v=f_unit(p,y);
    float R=MAX(.001f,r*b.w);
    int start=!j && (!side || cl);
    int bias=!s->placement?0:s->placement==1+side?1:-1;
    if (!cl && (!j || j==n-1)) {
      V h=j?u:v;
      if(bias)p=f_add(p,(V){h.y,-h.x},bias*R);
      if(s->cap==2)p=f_add(p,h,j?R:-R);
      if(!s->cap && !j)f_borderarc(d,p,R,atan2f(h.y,h.x)+pi/2,pi,start);
      else f_borderpt(d,f_add(p,(V){h.y,-h.x},R),start);
      continue;
    }
    if(bias<0){f_borderpt(d,p,start);continue;}
    if(bias)R*=2;
    float dt=u.x*v.x+u.y*v.y,cr=u.x*v.y-u.y*v.x;
    V na={u.y,-u.x},nb={v.y,-v.x};
    if (dt<0 && fabsf(cr)<1e-6f) cr=side?-1e-8f:1e-8f;
    if(f_softjoin(s,dt,cr,R,f_dist(x,p),f_dist(p,y)))
      f_borderpt(d,f_add(p,f_add(na,nb,1),R/(1+dt)),start);
    else if (!s->join && cr>0) f_borderarc(d,p,R,atan2f(u.y,u.x)-pi/2,atan2f(cr,dt),start);
    else {
      f_borderpt(d,f_add(p,na,R),start);
      if (cr<=0)f_borderpt(d,p,0);
      else if (s->join==1 && (1+dt)*f_limit(s)*f_limit(s)>=2)
        f_borderpt(d,f_add(p,f_add(na,nb,1),R/(1+dt)),0);
      f_borderpt(d,f_add(p,nb,R),0);
    }
  }
}
static void f_penrun(FP *q,int n,float r,int closed,const LineStyle *s,Shape *out) {
  if(out)return f_border(out,q,n,r,closed,s);
  int bias=s->placement==1?-1:s->placement==2;
  const float pi=3.14159265f;
  #define F_P(j) ((V){q[j].x,q[j].y})
  if(n<2) {
    if(!n || s->cap==1)return;
    V p=F_P(0);float w=MAX(.001f,r*q->w);
    if(s->cap==2) f_poly((V[]){{p.x-w,p.y-w},{p.x+w,p.y-w},{p.x+w,p.y+w},{p.x-w,p.y+w}},4);
    else f_wedge(p,w,0,2*pi);
    return;
  }
  int cl=closed && n>3; V ps={0},prev={0}; float pr=0;
  FR(j,n) {
    int a=j?j-1:cl?n-2:-1,b=j<n-1?j:cl?0:-1;
    float R=MAX(.001f,r*q[j].w),la=1e9f,lb=1e9f;
    V u={0},v={0},p=F_P(j);
    if(a>=0)u=f_unit(F_P(a),F_P(a+1)),la=f_dist(F_P(a),F_P(a+1));
    if(b>=0)v=f_unit(F_P(b),F_P(b+1)),lb=f_dist(F_P(b),F_P(b+1));
    if(a<0 || b<0) {
      if(a<0)u=v;else v=u;
      if(s->cap==2)p=f_add(p,u,a<0?-R:R);
      if(!s->cap) {
        float t=atan2f(u.y,u.x)+(a<0?pi/2:-pi/2);
        f_wedge(f_add(p,(V){-u.y,u.x},bias*R),R,t,t+pi);
      }
    }
    float dt=u.x*v.x+u.y*v.y,cr=u.x*v.y-u.y*v.x;
    V na={-u.y,u.x},nb={-v.y,v.x};
    if(f_softjoin(s,dt,cr,bias?2*R:R,la,lb))
      na=nb=(V){(na.x+nb.x)/(1+dt),(na.y+nb.y)/(1+dt)};
    else if((j || !cl) && (!bias || cr*bias<0)) {
      float rad=bias?2*R:R;
      if(s->join) {
        V a=cr>0?(V){u.y,-u.x}:nb,b=cr>0?(V){v.y,-v.x}:na;
        float lim=f_limit(s);
        V k[]={p,f_add(p,a,rad),f_add(p,b,rad)};
        if(s->join==1 && (1+dt)*lim*lim>=2) {
          V h=f_add(p,f_add(a,b,1),rad/(1+dt));
          f_poly((V[]){p,k[1],h,k[2]},4);
        } else f_poly(k,3);
      } else {
        float t=atan2f(u.y,u.x),k=atan2f(cr,dt);
        if(k>0)f_wedge(p,rad,t-pi/2,t+k-pi/2);
        else f_wedge(p,rad,t+k+pi/2,t+pi/2);
      }
    }
    if(j)f_poly((V[]){f_add(prev,ps,(1+bias)*pr),f_add(prev,ps,(bias-1)*pr),f_add(p,na,(bias-1)*R),f_add(p,na,(1+bias)*R)},4);
    prev=p,ps=nb,pr=R;
  }
  #undef F_P
}
static void f_dashed(FP *q,int n,float r,int cl,const LineStyle *s,float scale,int *budget,Shape *out) {
  double dash[16],period=0;
  int m=s->n*(1+(s->n&1));
  FR(i,m)period+=dash[i]=MAX(0,s->dash[i%s->n])*scale;
  if(!(period>=.025)||n<2)return f_penrun(q,n,r,cl,s,out);
  double phase=fmod(s->offset*scale,period);if(phase<0)phase+=period;
  int k=0;
  while(k<m-1 && phase>0 && phase>=dash[k])phase-=dash[k++];
  double left=dash[k]-phase;
  FP local[160],*buf=n<=76?local:malloc((2*n+8)*sizeof(FP));
  if(!buf){if(out)out->nn=-1;return;}
  FP *p=buf+n+4;
  int first=0,count=0,start=cl && !(k&1);
  for(int j=1;j<n && *budget>0;j++) {
    FP a=q[j-1],b=q[j],at=a;
    double len=hypot(b.x-a.x,b.y-a.y),x=0;
    while(x<len && --*budget>0) {
      double d=MIN(len-x,left);
      if(!(k&1) && !count)p[count++]=at;
      x+=d,left-=d;
      float t=x/len;
      at=x>=len?b:(FP){a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.w+(b.w-a.w)*t};
      if(!(k&1) && d>1e-6)p[count++]=at;
      if(left<=1e-7) {
        if(count) {
          if(start)first=count,memcpy(buf,p,count*sizeof(FP));
          else f_penrun(p,count,r,0,s,out);
        }
        count=start=0,k=(k+1)%m,left=dash[k];
      }
    }
  }
  if(first && count) {
    memmove(p-count,p,count*sizeof(FP));
    memcpy(p,buf+1,(first-1)*sizeof(FP));
    f_penrun(p-count,count+first-1,r,0,s,out);
  } else if(count)f_penrun(p,count,r,start,s,out);
  else if(first)f_penrun(buf,first,r,0,s,out);
  if(buf!=local)free(buf);
}
#include "stroke.h"
static void f_tracepen(float r,int closed,const LineStyle *s,float scale,Shape *out) {
  int budget=1<<19;
  static const LineStyle plain;
  if(!s)s=&plain;
  for(int i=0,e;i<f_fl.n && budget>0;i=e) {
    FP *q=f_fl.p+i;int n=1;
    for(e=i+1;e<f_fl.n && !f_fl.p[e].brk;e++)
      if(hypotf(f_fl.p[e].x-q[n-1].x,f_fl.p[e].y-q[n-1].y)>.001f)q[n++]=f_fl.p[e];
    if(s->profile || s->placement || s->head || s->tail)f_styled(q,n,e,r,closed,s,scale,&budget,out);
    else if(s->n && s->n<=8)f_dashed(q,n,r,closed,s,scale,&budget,out);
    else f_penrun(q,n,r,closed,s,out);
    if(out && out->nn<0)return;
  }
}
static void f_stroke(float r,int closed,const LineStyle *s,float scale) { f_tracepen(r,closed,s,scale,0); }
static int f_expand(const Shape *s,Shape *d) {
  Shape a=*s;
  *d=a,d->n=0,d->nn=0,d->kind=S_PATH,d->text=0,d->closed=d->nonzero=1;
  d->fill=s->line,d->line=(Paint){0},d->stroke=(LineStyle){0};
  a.m=ID;
  float r=a.width*.5f;
  f_flat(&a,ID,r),f_tracepen(r,a.closed,&a.stroke,1,d);
  if (d->nn<0 || !io_ok()) return free(d->n),d->n=0,d->nn=0,0;
  return 1;
}
static Surf f_surf(int w,int h) {
  if(w<=0 || h<=0 || w>(MEM_MAX/4-1)/h)return io_limit(),(Surf){0};
  u32 *p=calloc((size_t)w*h+1,4);
  return p?(Surf){p,w,h,{0,0,w,h}}:(Surf){0};
}
static void f_blit(Surf *d, const Surf *s, int dx, int dy, float alpha) {
  R r = isect(d->clip, (R){dx, dy, dx + s->w, dy + s->h}); int k = (int)(alpha * 255 + .5f);
  for (int y = r.y0; y < r.y1; y++) for (int x = r.x0; x < r.x1; x++) { u32 c = s->p[(y - dy) * s->w + x - dx], *p = d->p + y * d->w + x; if (c) *p = over(*p, k > 254 ? c : scale8(c, k)); }
}
static inline I4 f_channels(const u8 *p) {
  B4 b;memcpy(&b,p,4);
  return __builtin_convertvector(b,I4);
}
static inline void f_boxes(u8 *restrict p,u8 *restrict b,int w,int h,int r,int n,u32 *restrict t) {
  if(!r)return;
  int stride=n*w,k=((1<<23)+r)/(2*r+1);
  FR(pass,3) {
    FR(y,h) {
      u8 *a=p+(size_t)y*stride,*d=b+(size_t)y*stride;
      if(n==4) {
        I4 v={0};
        FR(j,MIN(w,r))v+=f_channels(a+4*j);
        FR(x,w) {
          if(x+r<w)v+=f_channels(a+4*(x+r));
          if(x>r)v-=f_channels(a+4*(x-r-1));
          B4 u=__builtin_convertvector((v*k+(1<<22))>>23,B4);
          memcpy(d+4*x,&u,4);
        }
      } else {
        int v=0;
        FR(j,MIN(w,r))v+=a[j];
        FR(x,w) {
          if(x+r<w)v+=a[x+r];
          if(x>r)v-=a[x-r-1];
          d[x]=(v*k+(1<<22))>>23;
        }
      }
    }
    memset(t,0,stride*sizeof *t);
    FR(j,MIN(r,h))FR(i,stride)t[i]+=b[(size_t)j*stride+i];
    FR(y,h) {
      u8 *d=p+(size_t)y*stride;
      if(y+r<h && y>r) {
        u8 *a=b+(size_t)(y+r)*stride,*e=b+(size_t)(y-1-r)*stride;
        FR(i,stride) {
          t[i]+=a[i]-e[i];
          d[i]=(t[i]*k+(1<<22))>>23;
        }
      } else {
        if(y+r<h)FR(i,stride)t[i]+=b[(size_t)(y+r)*stride+i];
        if(y>r)FR(i,stride)t[i]-=b[(size_t)(y-r-1)*stride+i];
        FR(i,stride)d[i]=(t[i]*k+(1<<22))>>23;
      }
    }
  }
}
static void f_blur(Surf *s,float rad) {
  int r=f_radius(rad);
  if(!r || !s->p || s->w<1 || s->h<1)return;
  size_t n=(size_t)s->w*s->h*4;
  u8 *b=malloc(n+16*s->w);
  if(b)f_boxes((u8*)s->p,b,s->w,s->h,r,4,(u32*)(b+n)),free(b);
}
static void f_shade(Surf *o,const Shape *s,float k) {
  int w=o->w,h=o->h;
  size_t n=(size_t)w*h;
  int both=s->shadow>0 && s->glow>0;
  u32 *t=malloc(n*(2+both)+4*w);
  if(!t)return;
  u8 *p=(u8*)(t+w),*tmp=p+n*(1+both);
  u32 c=premul(s->fxcol>>24?s->fxcol:0xff000000);
  for(size_t i=0;i<n;i++)p[i]=o->p[i]>>24;
  if(both)memcpy(p+n,p,n);
  FR(j,2) {
    float radius=MIN(300,(j?s->shadow:s->glow)*k);
    if(radius<=0)continue;
    u8 *q=p+(j&&both?n:0);
    f_boxes(q,tmp,w,h,f_radius(radius),1,t);
    int offset=j?(int)(radius*.7f+.5f):0;
    u32 lut[256];
    FR(i,256)lut[i]=scale8(c,j?i:MIN(i*2,255));
    for(int y=offset;y<h;y++) {
      u32 *a=o->p+(size_t)y*w;
      u8 *b=q+(size_t)(y-offset)*w;
      for(int x=offset;x<w;x++)a[x]=over(lut[b[x-offset]],a[x]);
    }
  }
  free(t);
}
static void f_fx(const Shape *s,M m,float alpha,float el,Surf *d) {
  float k=f_scale(m);
  int pad=f_padding(s,k);
  R a=isect(f_area(s,m,el),(R){d->clip.x0-pad,d->clip.y0-pad,d->clip.x1+pad,d->clip.y1+pad});
  if(empty(a))return;
  int w=a.x1-a.x0,h=a.y1-a.y0;
  size_t n=(size_t)w*h;
  R q=isect(d->clip,a);
  if((uint64_t)w*h>6u<<20 && MAX(q.x1-q.x0,q.y1-q.y0)>512) {
    Surf a=*d,b=*d;
    if(q.x1-q.x0>q.y1-q.y0)a.clip.x1=b.clip.x0=(q.x0+q.x1)/2;
    else a.clip.y1=b.clip.y0=(q.y0+q.y1)/2;
    f_fx(s,m,alpha,el,&a),f_fx(s,m,alpha,el,&b);
    return;
  }
  Surf o=f_surf(w,h);
  if(!o.p)return;
  Shape t=*s;
  t.blur=t.glow=t.shadow=0,t.tint=0,t.alpha=1,m.e-=a.x0,m.f-=a.y0;
  shapes_draw(&t,1,m,1,el,&o);
  if(s->tint>>24)for(size_t i=0;i<n;i++)if(o.p[i])o.p[i]=mix(o.p[i],scale8(s->tint|0xff000000,o.p[i]>>24),s->tint>>24);
  f_blur(&o,s->blur*k);
  if(s->shadow>0 || s->glow>0)f_shade(&o,s,k);
  f_blit(d,&o,a.x0,a.y0,alpha*s->alpha),free(o.p);
}
static void shapes_draw(Shape *s, int n, M m, float alpha, float el, Surf *d) {
  if(!d->p || !s)return;
  for (; n-- > 0 && io_ok(); s++) {
    R c = isect(f_area(s, m, el), isect(d->clip, (R){0, 0, d->w, d->h})); float al = alpha * s->alpha; M e = mul(m, s->m); float r = s->width * f_scale(e) * .5f;
    if (empty(c) || al <= 0) continue;
    if (s->tint >> 24 || s->blur > 0 || s->glow > 0 || s->shadow > 0 || (al<1 && s->line.kind && s->fill.kind)) { f_fx(s, m, alpha, el, d); continue; }
    if (s->kind == S_SYM) {
      Surf q=*d; q.clip=isect(d->clip,(R){c.x0&-TS,c.y0&-TS,c.x1,c.y1});
      render_sym(s->sym,(float)f_frame(s,el),e,al,&q); continue;
    }
    if (s->kind == S_TEXT) {
      f_fl.n = 0, f_text(s,e,T_MAX,0);
      int filled=t_filled(s);
      float pen=filled?0:s->size*f_scale(e)*t_width(s)/2;
      if(s->line.kind && r>0) cov_begin(c),f_stroke(r+pen,filled,&s->stroke,f_scale(e)),cov_end(d,&s->line,e,al,0);
      if (!filled) { cov_begin(c), f_stroke(pen,0,0,1), cov_end(d,&s->fill,e,al,0); continue; }
    } else f_flat(s, m, s->line.kind ? r : 0);
    if (s->fill.kind && f_fl.n > 2) {
      cov_begin(c);
      for (int i = 0, b = 0; i < f_fl.n; i++) { if (f_fl.p[i].brk) b = i; FP *p = f_fl.p + i, *q = i + 1 < f_fl.n && !p[1].brk ? p + 1 : f_fl.p + b; cov_line((V){p->x, p->y}, (V){q->x, q->y}); }
      cov_end(d, &s->fill, e, al, s->kind == S_PATH && !s->nonzero);
    }
    if (s->kind==S_PATH && s->line.kind && s->width > 0) cov_begin(c), f_stroke(r,s->closed,&s->stroke,f_scale(e)), cov_end(d, &s->line, e, al, 0);
  }
}
static int shape_outline(const Shape *s, float tol, V **pts, int **cnt) {
  float k = .1f / MAX(tol, 1e-4f); int n = 0, np = 0; Shape t = *s; t.m = ID; *pts = 0, *cnt = 0; f_fl.n = 0;
  if (s->kind == S_TEXT) f_text(s, (M){k, 0, 0, k, 0, 0}, T_MAX, 0); else if (s->kind == S_PATH) f_flat(&t, (M){k, 0, 0, k, 0, 0}, 0);
  if(!f_fl.n || !io_ok())return 0;
  *pts = malloc(sizeof(V) * (f_fl.n + 1)), *cnt = malloc(sizeof(int) * (f_fl.n + 1));
  if(!*pts || !*cnt)return free(*pts),free(*cnt),*pts=0,*cnt=0,0;
  FR(i, f_fl.n) {
    FP *p = f_fl.p + i; if (!n || p->brk) (*cnt)[n++] = 0;
    if (s->kind == S_PATH && s->closed && !p->brk && (*cnt)[n - 1] > 1 && (i + 1 == f_fl.n || p[1].brk)) continue;
    (*pts)[np++] = (V){p->x / k, p->y / k}, (*cnt)[n - 1]++;
  }
  return n;
}

static Shape f_typepath(const Shape *s,int edge) {
  Shape p=*s;
  p.kind=S_PATH,p.text=0,p.curve=0,p.closed=p.nonzero=!!s->nn;
  if(s->nn) {
    p.n=r_dup(s->n,sizeof(Node)*s->nn);if(!p.n)p.nn=0;
    FR(i,p.nn) {
      Node *a=p.n+i;
      a->x*=s->size,a->y*=s->size,a->ix*=s->size,a->iy*=s->size,a->ox*=s->size,a->oy*=s->size;
    }
  } else {
    f_fl.n=0,f_text(s,ID,T_MAX,0);
    p.nn=f_fl.n,p.n=p.nn?malloc(p.nn*sizeof(Node)):0;if(!p.n)p.nn=0;
    FR(i,p.nn)p.n[i]=(Node){.x=f_fl.p[i].x,.y=f_fl.p[i].y,.w=f_fl.p[i].w,.brk=!!f_fl.p[i].brk};
    float factor=1;
    FR(i,p.nn)factor=MAX(factor,p.n[i].w);
    if(factor>1)FR(i,p.nn)p.n[i].w/=factor;
    p.width=factor*(s->size*t_width(s)+(edge?s->width:0));
  }
  if(edge)p.fill=(Paint){0};
  else if(s->nn)p.line=(Paint){0};
  else p.line=p.fill,p.fill=(Paint){0},p.stroke=(LineStyle){0};
  return p;
}
static void f_typeedge(Cel *c,Shape *s,float width) {
  if(!c->ns || s->kind!=S_TEXT || !(width>0 && width<1e5f) || s->line.kind)return;
  Shape *e=c->s+c->ns-1;
  if(e->kind!=S_PATH || e->fill.kind || !e->line.kind || memcmp(&s->m,&e->m,sizeof(M)))return;
  Shape p=f_typepath(s,1);
  int ok=p.nn && p.nn==e->nn;
  for(int i=0;i<p.nn && ok;i++) {
    Node a=p.n[i],b=e->n[i];
    ok=(!i || !!a.brk==!!b.brk) && fabsf(a.x-b.x)+fabsf(a.y-b.y)<.01f &&
       fabsf(a.ix-b.ix)+fabsf(a.iy-b.iy)+fabsf(a.ox-b.ox)+fabsf(a.oy-b.oy)<.01f;
  }
  free(p.n);
  if(ok)s->width=width,s->stroke=e->stroke,s->line=e->line,shape_free(e),c->ns--;
}
static int f_put(Cel *c,int at,Shape s) {
  if(!c || (u32)at>c->ns || !io_ok() || !GROW(c->s,c->ns))return shape_free(&s),0;
  memmove(c->s+at+1,c->s+at,sizeof(Shape)*(c->ns++-at));
  return c->s[at]=s,1;
}
static void f_del(Cel *c, int i) { shape_free(c->s+i), memmove(c->s + i, c->s + i + 1, sizeof(Shape) * (--c->ns - i)); }
static int f_node(Shape *s,Node n) {
  if(!io_ok() || !GROW(s->n,s->nn))return 0;
  return s->n[s->nn++]=n,1;
}
static int f_split(Shape *s, int i, float t) {
  if((u32)i>=s->nn)return i;
  int j=f_next(s,i); if(j<0 || !io_ok() || !GROW(s->n,s->nn))return i;
  V c[4]; f_ctl(s, i, j, c); int line = f_flatseg(c);
  V a = f_lv(c[0], c[1], t), b = f_lv(c[1], c[2], t), d = f_lv(c[2], c[3], t), e = f_lv(a, b, t), g = f_lv(b, d, t), p = line ? f_lv(c[0], c[3], t) : f_lv(e, g, t);
  Node n = {p.x, p.y, 0, 0, 0, 0, s->n[i].w + (s->n[j].w - s->n[i].w) * t, 0};
  if (!line) n.ix = e.x - p.x, n.iy = e.y - p.y, n.ox = g.x - p.x, n.oy = g.y - p.y, s->n[i].ox = a.x - c[0].x, s->n[i].oy = a.y - c[0].y, s->n[j].ix = d.x - c[3].x, s->n[j].iy = d.y - c[3].y;
  memmove(s->n + i + 2, s->n + i + 1, sizeof(Node) * (s->nn++ - i - 1)); s->n[i + 1] = n;
  return i + 1;
}
static int f_end(const Shape *s,int i) { while(++i<s->nn && !s->n[i].brk){} return i; }
static void f_rev(Shape *s) {
  for(int i=0,j;i<s->nn;i=j) {
    j=f_end(s,i);
    for(int a=i,b=j-1;a<b;a++,b--) {Node t=s->n[a];s->n[a]=s->n[b],s->n[b]=t;}
    for(int a=i;a<j;a++) {Node *n=s->n+a,t=*n;n->ix=t.ox,n->iy=t.oy,n->ox=t.ix,n->oy=t.iy,n->brk=a==i;}
  }
}
static int f_open(Shape *s) {
  if(!s->closed){if(s->nn)s->n[0].brk=1;return 1;}
  Shape d=*s; d.n=0,d.nn=d.closed=0;
  if(s->nn && !resize_array(&d.n,2u*s->nn,sizeof(Node)))return 0;
  FR(i,s->nn) {
    int j=f_next(s,i);
    d.n[d.nn++]=s->n[i]; if(!i)d.n[0].brk=1;
    if(j>=0 && j<=i)d.n[d.nn]=s->n[j],d.n[d.nn++].brk=0;
  }
  return free(s->n),*s=d,1;
}
static void f_xf(Shape *d, const Shape *b, M t) {
  if (b->kind != S_PATH) { d->m = mul(t, b->m); return; }
  if(d->nn<b->nn || !d->n)return;
  FR(i, b->nn) {
    Node n = b->n[i], *o = d->n + i; V p = app(t, (V){n.x, n.y}); o->x = p.x, o->y = p.y;
    o->ix = t.a * n.ix + t.c * n.iy, o->iy = t.b * n.ix + t.d * n.iy, o->ox = t.a * n.ox + t.c * n.oy, o->oy = t.b * n.ox + t.d * n.oy;
  }
  d->fill.g = mul(t, b->fill.g), d->line.g = mul(t, b->line.g);
}
static void f_line_scale(Shape *s,float z) {
  s->width*=z,s->stroke.offset*=z;
  FR(i,s->stroke.n)s->stroke.dash[i]*=z;
}
static void f_bake(Cel *c) { FR(i, c->ns) { Shape *s = c->s + i; M m = s->m, o = ID; if (s->kind == S_PATH && memcmp(&m, &o, sizeof m)) f_xf(s, s, m), f_line_scale(s,f_scale(m)), s->m = ID; } }
static Cel *f_copy(const Cel *c,int el) {
  Cel *d=cel_new(); if(!d)return 0;
  if(c->ns && !resize_array(&d->s,c->ns,sizeof(Shape)))return cel_free(d),NULL;
  FR(i,c->ns) {
    Shape q=f_dup(c->s+i);
    if(q.nn!=c->s[i].nn || (*t_str(c->s+i) && !q.text))return shape_free(&q),cel_free(d),NULL;
    q.sf+=el,d->s[d->ns++]=q;
  }
  return d;
}
static Box f_celbox(const Cel *c, M m, float el, int tight) {
  Box b = f_nil; if (c->ns) { FR(i, c->ns) b = f_jbox(b, f_box(c->s + i, m, el, tight)); return b; }
  R r = c->t ? r_bounds(c) : (R){0}; return empty(r) ? b : f_xbox((Box){{r.x0, r.y0}, {r.x1, r.y1}}, m);
}

static Key *f_span(Layer *l, float f, Key **nx, float *t) {
  Key *k = key_at(l, (int)f); *nx = 0, *t = 0;
  if (!k || !k->c || !k->tween || k + 1 >= l->k + l->nk || !k[1].c || f <= k->f) return k;
  float u = (f - k->f) / (k[1].f - k->f); *nx = k + 1, *t = u + k->ease * u * (1 - u);
  return k;
}
static M f_lerpm(M p, M q, V c, float t, int spin) {
  float s[2][4]; FR(i, 2) { M m = i ? q : p; float x = MAX(hypotf(m.a, m.b), 1e-6f); s[i][0] = atan2f(m.b, m.a), s[i][1] = x, s[i][2] = (m.a * m.c + m.b * m.d) / x, s[i][3] = (m.a * m.d - m.b * m.c) / x; }
  float turn = remainderf(s[1][0] - s[0][0], 6.2831853f); V o = f_lv(app(p, c), app(q, c), t), d;
  if (s[0][3] * s[1][3] < 0 && fabsf(turn) > 1.5707964f) { FR(i, 3) s[1][i + 1] *= -1; turn -= copysignf(3.1415927f, turn); }
  float a = s[0][0] + (turn + spin * 6.2831853f) * t, v[4], C = cosf(a), S = sinf(a); FR(i, 4) v[i] = s[0][i] + (s[1][i] - s[0][i]) * t;
  M m = {C * v[1], S * v[1], C * v[2] - S * v[3], S * v[2] + C * v[3], 0, 0}; d = app(m, c), m.e = o.x - d.x, m.f = o.y - d.y;
  return m;
}
static Paint f_lerpp(Paint a, Paint b, float t, M map) {
  int u = (int)(CL(t, 0.f, 1.f) * 255 + .5f), n = 0;
  FR(k, 2) {
    Paint *p = k ? &b : &a, *q = k ? &a : &b; M g = mul(k ? map : inv(map), q->g);
    if (!p->kind) { *p = *q, p->g = g; FR(i, 2) p->c[i] &= 0xffffff; FR(i, PX) p->cx[i] &= 0xffffff; }
    if (p->kind == P_SOLID && q->kind > P_SOLID) p->kind = q->kind, p->g = g, p->c[1] = p->c[0], p->n = 0;
  }
  Paint r = a; FR(i, 2) r.c[i] = mix(a.c[i], b.c[i], u);
  if (a.kind <= P_SOLID) return r;
  r.g = f_lerpm(a.g, b.g, (V){0, 0}, t, 0), a.kind = b.kind = P_LINEAR;
  if (a.n == b.n) { FR(i, a.n) r.at[i] = (u8)(a.at[i] + (b.at[i] - a.at[i]) * t), r.cx[i] = mix(a.cx[i], b.cx[i], u); return r; }
  for (int i = 0, j = 0; n < PX && (i < a.n || j < b.n);) {
    int p = MIN(i < a.n ? a.at[i] : 255, j < b.n ? b.at[j] : 255); i += i < a.n && a.at[i] <= p, j += j < b.n && b.at[j] <= p;
    r.at[n] = (u8)p, r.cx[n++] = mix(paint_at(&a, ID, p / 255.f, 0), paint_at(&b, ID, p / 255.f, 0), u);
  }
  r.n = (u8)n; return r;
}
static M f_fitbox(Box a, Box b) { float x = (b.b.x - b.a.x) / MAX(a.b.x - a.a.x, 1e-3f), y = (b.b.y - b.a.y) / MAX(a.b.y - a.a.y, 1e-3f); return (M){x, 0, 0, y, b.a.x - a.a.x * x, b.a.y - a.a.y * y}; }
static Shape f_lerps(const Shape *a, const Shape *b, float t, int spin) {
  Shape s = *a; u32 ta = a->tint >> 24 ? a->tint : b->tint & 0xffffff, tb = b->tint >> 24 ? b->tint : a->tint & 0xffffff;
  M map = s.kind == S_PATH && a->nn && b->nn ? f_fitbox(f_box(a, ID, 0, 1), f_box(b, ID, 0, 1)) : ID;
  #define F_L(f) s.f += (b->f - s.f) * t
  F_L(width), F_L(size), F_L(alpha), F_L(blur), F_L(glow), F_L(shadow), s.tint = mix(ta, tb, (int)(CL(t, 0.f, 1.f) * 255)), s.fill = f_lerpp(a->fill, b->fill, t, map), s.line = f_lerpp(a->line, b->line, t, map);
  if (s.kind != S_PATH) s.m = f_lerpm(a->m, b->m, s.kind == S_SYM ? f_mid(f_symbox(s.sym, f_frame(a, 0), 1)) : (V){0, 0}, t, spin);
  return s;
}
static Shape f_sub(const Shape *s, int k) {
  Shape d = *s; d.n = 0, d.nn = 0; k++;
  FR(i,s->nn) if(k-=!i || s->n[i].brk,!k) {
    d.nn=f_end(s,i)-i;
    d.n=r_dup(s->n+i,d.nn*sizeof(Node));if(!d.n)d.nn=-1;
    break;
  }
  return d;
}
static V f_mean(const Shape *s) { V c = {0, 0}; FR(i, s->nn) c = f_add(c, (V){s->n[i].x, s->n[i].y}, 1.f / s->nn); return c; }
static Shape f_morph(const Shape *a, const Shape *b, float t) {
  Shape r = f_lerps(a, b, t, 0); r.n = 0, r.nn = 0, r.closed = a->closed && b->closed;
  for (int k = 0;; k++) {
    Shape s[2] = {f_sub(a, k), f_sub(b, k)}; V c[2]; float area[2] = {0};
    if(s[0].nn<0 || s[1].nn<0)goto fail;
    if (!s[0].nn && !s[1].nn) return free(s[0].n), free(s[1].n), r;
    FR(i, 2) if (!s[i].nn) { V m = f_mean(s + !i); FR(j, s[!i].nn) if(!f_node(s + i, (Node){m.x, m.y, 0, 0, 0, 0, s[!i].n[j].w, !j}))goto fail; s[i].closed = s[!i].closed; }
    FR(i, 2) if (s[i].closed && !r.closed && !f_open(s + i))goto fail;
    FR(i, 2) while (s[i].nn < s[!i].nn) {
      int at = 0; float best = -1; FR(j, s[i].nn) { int e = f_next(s + i, j); if (e < 0) continue; float d = f_dist((V){s[i].n[j].x, s[i].n[j].y}, (V){s[i].n[e].x, s[i].n[e].y}); if (d > best) best = d, at = j; }
      if(best<0) {
        if(!f_node(s+i,s[i].n[0]))goto fail;
        s[i].n[s[i].nn-1].brk=0;
      } else if(f_split(s+i,at,.5f)==at)goto fail;
    }
    int n = s[0].nn, off = 0; float best = 1e30f;
    FR(i, 2) { c[i] = f_mean(s + i); FR(j, n) { Node *p = s[i].n + j, *q = s[i].n + (j + 1) % n; area[i] += p->x * q->y - q->x * p->y; } }
    #define F_N(i, j) (V){s[i].n[(j) % n].x - c[i].x, s[i].n[(j) % n].y - c[i].y}
    if (r.closed ? area[0] * area[1] < 0 : f_dist(F_N(0, 0), F_N(1, 0)) + f_dist(F_N(0, n - 1), F_N(1, n - 1)) > f_dist(F_N(0, 0), F_N(1, n - 1)) + f_dist(F_N(0, n - 1), F_N(1, 0))) f_rev(s + 1);
    if (r.closed) FR(o, n) { float d = 0; FR(j, n) { V p = F_N(0, j), q = F_N(1, j + o); d += (p.x - q.x) * (p.x - q.x) + (p.y - q.y) * (p.y - q.y); } if (d < best) best = d, off = o; }
    FR(j, n) { Node p = s[0].n[j], q = s[1].n[(j + off) % n]; float *x = &p.x, *y = &q.x; FR(l, 7) x[l] += (y[l] - x[l]) * t; p.brk = !j; if(!f_node(&r,p))goto fail; }
    free(s[0].n), free(s[1].n);
    continue;
fail:
    return free(s[0].n),free(s[1].n),free(r.n),(Shape){0};
  }
}
static int f_same(const Shape *p, const Shape *q) { return p->kind == q->kind && (p->kind == S_PATH || (p->kind == S_TEXT ? !strcmp(t_str(p),t_str(q)) : p->sym == q->sym)); }
static int f_pair(const Key *k, const Key *n) { return n && k->c && n->c && k->tween == TW_MOTION && k->c->ns == 1 && n->c->ns == 1 && k->c->s->kind == S_SYM && n->c->s->kind == S_SYM; }
static int f_insts(const Cel *c) { int r = 0; FR(i, c->ns) if (c->s[i].kind == S_SYM) r = MAX(r, 1 + (D.s[c->s[i].sym].nf > 1)); return r; }
static M f_keym(const Key *k, const Key *n, float t) { return n ? f_lerpm(k->m, n->m, memcmp(&k->m, &n->m, sizeof(M)) ? f_mid(f_celbox(k->c, ID, 0, 1)) : (V){0, 0}, t, f_pair(k, n) ? 0 : k->spin) : k->m; }
static Box f_laybox(Layer *l, float f, int tight) {
  Key *n; float t; Key *k = f_span(l, f, &n, &t); if (!k || !k->c) return f_nil;
  M m = f_keym(k, n, t); if (f_pair(k, n)) { Shape s = f_lerps(k->c->s, n->c->s, t, k->spin); return f_box(&s, m, f - k->f, tight); }
  Box b = f_celbox(k->c, m, f - k->f, tight); return n && k->tween == TW_SHAPE ? f_jbox(b, f_celbox(n->c, m, 0, tight)) : b;
}
static R ls_bounds(Layer *L,int j,float f) {
  Layer *l=L+j;
  int n,lo=j;
  const Adjust *q=fx_view(l,&n);
  if(fx_any(q,n,l->kind==L_RASTER)) {
    M m=ID;float a;Cel *src=0;
    if(l->kind==L_FOLDER) { while(lo && L[lo-1].depth>l->depth)lo--; }
    else if(!key_eval(l,f,&src,&m,&a))return (R){0};
    Cel *out=fx_resolve(L,lo,j,f,src,q,n);
    if(out) {
      R r=fx_bounds(out);
      if(empty(r))return (R){0};
      r=r_bbox(m,r);
      return RR(r,1);
    }
  }
  return f_rect(f_laybox(l,f,1));
}
static Box f_symbox(int sym, int f, int tight) { Box b = f_nil; FR(i, D.s[sym].nl) if (D.s[sym].l[i].vis && D.s[sym].l[i].kind != L_FOLDER) b = f_jbox(b, f_laybox(D.s[sym].l + i, (float)f, tight)); return b; }

static R f_tiles(R a) { return isect((R){a.x0 & -TS, a.y0 & -TS, (a.x1 + TS - 1) & -TS, (a.y1 + TS - 1) & -TS}, (R){0, 0, TW * TS, TH * TS}); }
static void f_ras(Cel *c, R a) {
  a = f_tiles(a); if (empty(a) || !c || !c->t || GRID(c)!=(u32)(TW|TH<<16) || !io_ok()) return;
  Surf s = f_surf(a.x1 - a.x0, a.y1 - a.y0); if(!s.p)return;
  shapes_draw(c->s, c->ns, (M){1, 0, 0, 1, -a.x0, -a.y0}, 1, 0, &s);
  if(!io_ok()){free(s.p);return;}
  for (int y = a.y0; y < a.y1; y += TS) for (int x = a.x0; x < a.x1; x += TS) {
    u32 *p = s.p + (size_t)(y - a.y0) * s.w + x - a.x0, any = 0; Tile **t = c->t + y / TS * TW + x / TS; FR(j, TS) FR(i, TS) any |= p[(size_t)j * s.w + i];
    if(!any)r_drop(*t),*t=0;
    else { u32 *q = tile_own(c, x / TS, y / TS); if(!q){free(s.p);return;} FR(j, TS) memcpy(q + j * TS, p + (size_t)j * s.w, TS * 4); }
  }
  free(s.p);
}
static R f_keyr(const Cel *c, R a) { Key *k = D.lay < CS.nl ? key_at(&LY, D.f) : 0; return empty(a) || !k || k->c != c ? a : f_rect(f_xbox((Box){{a.x0, a.y0}, {a.x1, a.y1}}, k->m)); }
static void f_touch(Cel *c, R a) { f_gen++; if(D.lay<CS.nl && c && c==LY.path.c)return dirty_all(); f_ras(c, a); if (A.onion) dirty_all(); else dirty(f_keyr(c, a)); }
static void vec_cache(Cel *c) {
  if(!c || !c->t || !io_ok() || GRID(c)!=(u32)(TW|TH<<16))return;
  R a = {0}; if (c->ns) a = f_rect(f_celbox(c, ID, 0, 0));
  FR(i, TW * TH) if (c->t[i]) a = join(a, (R){i % TW * TS, i / TW * TS, i % TW * TS + TS, i / TW * TS + TS});
  f_touch(c, a);
}
static struct { const Cel *a, *b; Cel out; float t; u32 gen; } f_pool[64]; static unsigned f_turn;
static int key_eval(Layer *l, float f, Cel **out, M *m, float *alpha) {
  Key *n; float t; Key *k = f_span(l, f, &n, &t); if (!k || !k->c) return 0;
  Cel *a = k->c, *b = n ? n->c : 0, *o; int pair = f_pair(k, n), at = -1;
  *m = f_keym(k, n, t), *alpha = n ? k->alpha + (n->alpha - k->alpha) * t : k->alpha, *out = a;
  if (!pair && (!n || k->tween != TW_SHAPE || l->kind != L_VECTOR)) return 1;
  FR(i, LEN(f_pool)) if (f_pool[i].a == a && f_pool[i].b == b && f_pool[i].t == t && f_pool[i].gen == f_gen) at = i;
  if (at < 0) {
    at = f_turn++ % LEN(f_pool), o = &f_pool[at].out; FR(i, o->ns) shape_free(o->s+i); free(o->s);
    *o=(Cel){.rc=1},f_pool[at].a=0;
    int cap=a->ns;
    if(!pair)FR(i,b->ns)cap+=i>=a->ns || !f_same(a->s+i,b->s+i);
    if(cap && !resize_array(&o->s,cap,sizeof(Shape)))return 1;
    FR(i,a->ns) {
      Shape *p=a->s+i,s;
      if(!pair && (i>=b->ns || !f_same(p,b->s+i)))s=f_dup(p),s.alpha*=1-t;
      else if(p->kind!=S_PATH) { Shape q=f_lerps(p,b->s+i,t,pair?k->spin:0);s=f_dup(&q); }
      else {
        Shape z[2]={f_dup(p),f_dup(b->s+i)};
        if(z[0].nn!=p->nn || z[1].nn!=b->s[i].nn){free(z[0].n),free(z[1].n);goto fail;}
        f_bake(&(Cel){.s=z,.ns=2}),s=f_morph(z,z+1,t),free(z[0].n),free(z[1].n);
      }
      o->s[o->ns++]=s;
      if((p->nn && !s.nn) || (*t_str(p) && !s.text) || !io_ok())goto fail;
    }
    FR(i,b->ns) if(!pair && (i>=a->ns || !f_same(a->s+i,b->s+i))) {
      Shape s=f_dup(b->s+i);s.alpha*=t,o->s[o->ns++]=s;
      if(s.nn!=b->s[i].nn || (*t_str(b->s+i) && !s.text) || !io_ok())goto fail;
    }
    f_pool[at].a=a,f_pool[at].b=b,f_pool[at].t=t,f_pool[at].gen=f_gen;
  }
  *out = o = &f_pool[at].out; FR(i, MIN(a->ns, o->ns)) o->s[i].sel = a->s[i].sel;
  return 1;
fail:
  FR(i,o->ns)shape_free(o->s+i);
  free(o->s),*o=(Cel){0};
  return 1;
}

static int f_fit(const FP *p, int n, V a, V b, float tol, Shape *o,int depth) {
  V p0 = {p->x, p->y}, p3 = {p[n - 1].x, p[n - 1].y}, c[4]; float *u = malloc(sizeof(float) * n), L = 0; int at = n / 2;
  if(!u)return 0;
  u[0] = 0; for (int i = 1; i < n; i++) u[i] = L += hypotf(p[i].x - p[i - 1].x, p[i].y - p[i - 1].y);
  FR(i, n) u[i] /= MAX(L, 1e-6f);
  FR(it, 5) {
    float c00 = 0, c01 = 0, c11 = 0, x0 = 0, x1 = 0, worst = 0;
    FR(i, n) {
      float t = u[i], s = 1 - t, b1 = 3 * t * s * s, b2 = 3 * t * t * s, b0 = s * s * s + b1, b3 = t * t * t + b2; V q = {p[i].x - p0.x * b0 - p3.x * b3, p[i].y - p0.y * b0 - p3.y * b3};
      c00 += b1 * b1 * (a.x * a.x + a.y * a.y), c01 += b1 * b2 * (a.x * b.x + a.y * b.y), c11 += b2 * b2 * (b.x * b.x + b.y * b.y), x0 += b1 * (a.x * q.x + a.y * q.y), x1 += b2 * (b.x * q.x + b.y * q.y);
    }
    float det = c00 * c11 - c01 * c01, l = det > 1e-9f ? (x0 * c11 - x1 * c01) / det : 0, r = det > 1e-9f ? (c00 * x1 - c01 * x0) / det : 0;
    if (l < L * .01f || r < L * .01f || l > L * 2 || r > L * 2) l = r = f_dist(p0, p3) / 3;
    c[0] = p0, c[1] = f_add(p0, a, l), c[2] = f_add(p3, b, r), c[3] = p3;
    FR(i, n) { V q = f_bez(c, u[i]); float dx = q.x - p[i].x, dy = q.y - p[i].y, dw = (p->w + (p[n - 1].w - p->w) * u[i] - p[i].w) * tol * 8, e = dx * dx + dy * dy + dw * dw; if (e > worst) worst = e, at = i; }
    if (worst <= tol * tol || n < 3) { o->n[o->nn - 1].ox = a.x * l, o->n[o->nn - 1].oy = a.y * l; free(u); return f_node(o,(Node){p3.x,p3.y,b.x*r,b.y*r,0,0,p[n-1].w,0}); }
    if (worst > tol * tol * 16) break;
    for (int i = 1; i < n - 1; i++) {
      float t = u[i], s = 1 - t; V q = f_bez(c, t), d1 = {0}, d2 = {0}; q.x -= p[i].x, q.y -= p[i].y;
      FR(k, 3) d1 = f_add(d1, f_add(c[k + 1], c[k], -1), 3 * (k == 1 ? 2 * s * t : k ? t * t : s * s));
      FR(k, 2) d2 = f_add(d2, f_add(f_add(c[k + 2], c[k + 1], -2), c[k], 1), 6 * (k ? t : s));
      float g = d1.x * d1.x + d1.y * d1.y + q.x * d2.x + q.y * d2.y; if (fabsf(g) > 1e-6f) u[i] = CL(t - (q.x * d1.x + q.y * d1.y) / g, 0.f, 1.f);
    }
  }
  free(u), at = depth<48?CL(at,1,n-2):n/2; int i = MAX(at - 2, 0), j = MIN(at + 2, n - 1); V t = f_unit((V){p[j].x, p[j].y}, (V){p[i].x, p[i].y});
  return f_fit(p,at+1,a,t,tol,o,depth+1) && f_fit(p+at,n-at,(V){-t.x,-t.y},b,tol,o,depth+1);
}
static int f_fitpath(FP *p, int n, int closed, float tol, float win, int sharp, Shape *o) {
  #define F_Q(i) ((V){q[i].x, q[i].y})
  if(n<1 || n>=(int)(MEM_MAX/(sizeof(FP)+sizeof(float)+1)))return io_limit();
  int top=0,N=n+closed,from=0,first=o->nn;
  FP *q=malloc((sizeof(FP)+sizeof(float)+1)*N);if(!q)return 0;
  float *turn=(float *)(q+N);u8 *cut=(u8 *)(turn+N);memset(cut,0,N);
  FR(pass, closed ? 2 : 1) {
    FR(i, N) q[i] = p[closed ? (i + top) % n : i];
    FR(i, N) {
      int a = i, b = i, k = 0; while (k++ < n && f_dist(F_Q(a), F_Q(i)) < win && (a || closed)) a = a ? a - 1 : n - 1; for (k = 0; k++ < n && f_dist(F_Q(b), F_Q(i)) < win && (b < N - 1 || closed);) b = b < N - 1 ? b + 1 : 1;
      V u = f_unit(F_Q(a), F_Q(i)), v = f_unit(F_Q(i), F_Q(b)); turn[i] = a == i || b == i ? 0 : 1 - u.x * v.x - u.y * v.y;
    }
    if (!pass) { int m = 0; FR(i, n) if (turn[i] > turn[m]) m = i; top = m; }
  }
  int smooth = closed && turn[0] < .4f, last = 0; cut[0] = cut[N - 1] = 1;
  for (int i = 1, best = 0; i < N; i++) {
    int bent = i < N - 1 && turn[i] > .4f;
    if (best && (!bent || f_dist(F_Q(i), F_Q(i - 1)) > win / 2)) { if (f_dist(F_Q(best), F_Q(0)) > win / 2 && f_dist(F_Q(best), F_Q(N - 1)) > win / 2) cut[best] = 1; best = 0; }
    if (bent && (!best || turn[i] > turn[best])) best = i;
  }
  if (sharp) FR(i, N - 1) if (cut[i] && !(smooth && !i)) {
    int k = MIN(6, n / 6), a = i ? i : N - 1; if (k < 2 || i + 1 + k >= N || a - 1 - k < 0) continue;
    V A = F_Q(a - 1 - k), B = F_Q(a - 1), C = F_Q(i + 1 + k), E = F_Q(i + 1), u = f_add(B, A, -1), v = f_add(E, C, -1), w = f_add(C, A, -1); float d = u.x * v.y - u.y * v.x; if (fabsf(d) < .3f * k * k) continue;
    V X = f_add(A, u, (w.x * v.y - w.y * v.x) / d); if (f_dist(X, F_Q(i)) < 3) q[i].x = X.x, q[i].y = X.y, q[a] = q[i];
  }
  if(!f_node(o,(Node){q->x,q->y,0,0,0,0,q->w,1}))goto fail;
  for (int i = 1; i < N; i++) if (cut[i]) {
    int m = i - last + 1; V a = F_Q(last), b = F_Q(i), d = f_unit(a, b); float off = 0; from = last, last = i;
    for (int j = from; j <= i; j++) off = MAX(off, fabsf((q[j].x - a.x) * d.y - (q[j].y - a.y) * d.x) + fabsf(q[j].w - q[from].w - (q[i].w - q[from].w) * (j - from) / (m - 1.f)) * tol * 8);
    if (off < tol && f_dist(a, b) > tol) { if(!f_node(o,(Node){b.x,b.y,0,0,0,0,q[i].w,0}))goto fail;continue; }
    V ta = f_unit(a, F_Q(from + MIN(2, m - 1))), tb = f_unit(b, F_Q(i - MIN(2, m - 1))); if (smooth) ta = f_unit(F_Q(N - 1 - MIN(2, n / 2)), F_Q(MIN(2, n / 2))), tb = (V){-ta.x, -ta.y};
    if(!f_fit(q+from,m,ta,tb,tol,o,0))goto fail;
  }
  if (closed && o->nn - first > 2) { Node *e = o->n + --o->nn; o->n[first].ix = e->ix, o->n[first].iy = e->iy; }
  return free(q),1;
fail:
  return free(q),o->nn=first,0;
}
static void f_refit(Shape *s, float tol) {
  Shape o = *s; o.n = 0, o.nn = 0; f_flat(s, ID, 0); int n=f_fl.n; if(!n)return; FP *p=f_fl.p;
  for (int i = 0, e; i < n; i = e) { int m = i + 1; for (e = i + 1; e < n && !p[e].brk; e++) if (hypotf(p[e].x - p[m - 1].x, p[e].y - p[m - 1].y) > .05f) p[m++] = p[e]; m -= i; if(!f_fitpath(p+i,MAX(1,m-(s->closed && m>3)),s->closed && m>3,tol,MAX(3,tol*4),0,&o)){free(o.n);return;} }
  free(s->n),*s=o;
}
static int f_trace(const Surf *m, int iso, V org, float k, float tol, Shape *o) {
  if(!m->p || m->w<=0 || m->h<=0 || m->w>MEM_MAX/4/m->h || !(k>0) || !io_ok())return 0;
  static const int dx[] = {1, 0, -1, 0}, dy[] = {0, 1, 0, -1}; u8 *seen = calloc((size_t)m->w * m->h + 1, 1); FP *p = 0; int cap = 0;
  #define F_A(x, y) ((x) >= 0 && (y) >= 0 && (x) < m->w && (y) < m->h ? (int)(m->p[(size_t)(y) * m->w + (x)] >> 24) : 0)
  if(!seen)return 0;
  int start=o->nn; o->closed=1;
  FR(y, m->h) FR(x, m->w) if (F_A(x, y) > iso && F_A(x + 1, y) <= iso && !(seen[(size_t)y * m->w + x] & 1)) {
    int X = x, Y = y, d = 0, n = 0; float area = 0;
    do {
      int a = F_A(X, Y), b = F_A(X + dx[d], Y + dy[d]), e = (d + 1) & 3, x1 = X + dx[e], y1 = Y + dy[e]; float t = (a - iso) / (float)(a - b); seen[(size_t)Y * m->w + X] |= 1 << d;
      if(n==cap && !f_points(&p,&cap))goto fail;
      p[n++] = (FP){X + .5f + dx[d] * t, Y + .5f + dy[d] * t, 1, 0}; if (n > 1) area += p[n - 2].x * p[n - 1].y - p[n - 1].x * p[n - 2].y;
      if (F_A(x1, y1) <= iso) d = e; else if (F_A(x1 + dx[d], y1 + dy[d]) <= iso) X = x1, Y = y1; else X = x1 + dx[d], Y = y1 + dy[d], d = (d + 3) & 3;
    } while (X != x || Y != y || d);
    area+=p[n-1].x*p[0].y-p[0].x*p[n-1].y;
    if (n < 6 || fabsf(area) < 6) continue;
    int i=o->nn;if(!f_fitpath(p,n,1,tol/k,4,1,o))goto fail;
    for (; i < o->nn; i++) { Node *q = o->n + i; q->x = org.x + q->x * k, q->y = org.y + q->y * k, q->ix *= k, q->iy *= k, q->ox *= k, q->oy *= k; }
  }
  return free(seen),free(p),1;
fail:
  o->nn=start;
  if(!start)free(o->n),o->n=0;
  return free(seen),free(p),0;
}
#include "paths.h"
static int f_combine(Shape *o, const Shape *s, int n, int op) {
  if (pb_combine(o,s,n,op)) return o->nn;
  Box b = f_nil; FR(i, op==1 || op==2 ? 1 : n) b = f_jbox(b, f_box(s + i, ID, 0, 0)); R r = f_rect(b); if (empty(r)) return 0;
  float W = r.x1 - r.x0, H = r.y1 - r.y0, k = MIN(MIN(sqrtf(6e6f / (W * H)),16384/MAX(W,H)),4); Surf a = f_surf((int)(W * k) + 1, (int)(H * k) + 1), t = f_surf(a.w, a.h); size_t N = (size_t)a.w * a.h;
  if(!a.p || !t.p)return free(a.p),free(t.p),-1;
  FR(i, n) {
    Shape q = s[i]; memset(t.p, 0, N * 4); q.alpha = 1, q.tint = 0, q.blur = q.glow = q.shadow = 0; q.fill.c[0] = q.line.c[0] = ~0u;
    if (q.fill.kind || q.closed) q.fill.kind = P_SOLID, q.line.kind = P_NONE; else q.line.kind = P_SOLID;
    shapes_draw(&q, 1, (M){k, 0, 0, k, -r.x0 * k, -r.y0 * k}, 1, 0, &t);
    for (size_t j = 0; j < N; j++) { u32 u = a.p[j] >> 24, v = t.p[j] >> 24; a.p[j] = (!i || !op ? MAX(u, v) : op == 1 ? MIN(u, 255 - v) : op==3 ? MAX(u,v)-MIN(u,v) : MIN(u, v)) << 24; }
  }
  o->n = 0, o->nn = 0, o->m=ID, o->closed=1, o->nonzero=0;
  int ok=f_trace(&a, 127, (V){r.x0, r.y0}, 1 / k, .2f, o);
  free(a.p), free(t.p);
  return ok?o->nn:-1;
}

static float f_near(const Shape *s, V p, int *seg, float *at) {
  float best = 1e9f; V c[4];
  FR(i, s->nn) {
    int j = f_next(s, i); if (j < 0) { if (!i || s->n[i].brk) { float d = f_dist(p, (V){s->n[i].x, s->n[i].y}); if (d < best) best = d, *seg = i, *at = 0; } continue; }
    f_ctl(s, i, j, c); int n = f_flatseg(c) ? 1 : 16; V a = c[0];
    FR(k, n) { V b = f_bez(c, (k + 1.f) / n), e = f_add(b, a, -1); float l = e.x * e.x + e.y * e.y, u = l > 0 ? CL(((p.x - a.x) * e.x + (p.y - a.y) * e.y) / l, 0.f, 1.f) : 0, d = f_dist(p, f_lv(a, b, u)); if (d < best) best = d, *seg = i, *at = (k + u) / n; a = b; }
  }
  return best;
}
static int f_onedge(const Shape *s,V p,float tol,int *seg,float *at) {
  if(!s->nn)return 0;
  float d=f_near(s,p,seg,at);
  if(d<=tol)return 1;
  if(s->line.kind && (s->stroke.profile || (s->closed?s->stroke.placement:s->stroke.head||s->stroke.tail))) {
    float k=f_scale(s->m),r=s->width*.5f*k;
    if(d>tol+r*f_reach(s))return 0;
    f_flat(s,(M){1,0,0,1,.5f-p.x,.5f-p.y},r);
    if(!cov_begin((R){0,0,1,1}))return 0;
    f_stroke(r,s->closed,&s->stroke,k);
    return fabsf(cov.a[0])>.05f;
  }
  if(!s->line.kind || d>tol+s->width*.5f)return 0;
  int j=f_next(s,*seg);
  float w=s->n[*seg].w;
  if(j>=0)w+=(s->n[j].w-w)* *at;
  return d<=tol+s->width*.5f*w;
}
static int f_inside(const Shape *s, V p) {
  int in = 0; f_flat(s, ID, 0);
  for (int i = 0, b = 0; i < f_fl.n; i++) { if (f_fl.p[i].brk) b = i; FP *u = f_fl.p + i, *v = i + 1 < f_fl.n && !u[1].brk ? u + 1 : f_fl.p + b; if ((u->y > p.y) != (v->y > p.y) && p.x < u->x + (p.y - u->y) * (v->x - u->x) / (v->y - u->y)) in+=u->y<v->y?1:-1; }
  return s->nonzero?in!=0:in&1;
}
static int f_hit(const Cel *c, V p, float tol) {
  for (int i = c->ns - 1, seg; i >= 0; i--) {
    Shape *s = c->s + i; float t; Box b = f_box(s, ID, 0, 0); if (p.x < b.a.x - tol || p.y < b.a.y - tol || p.x > b.b.x + tol || p.y > b.b.y + tol) continue;
    if (s->kind == S_PATH ? f_onedge(s,p,tol,&seg,&t) || (s->fill.kind && f_inside(s, p)) : s->kind == S_TEXT) return i;
    if (s->kind == S_SYM) { int r = CL((int)tol, 1, 16), w = 2 * r + 1; u32 any = 0; Surf q=f_surf(w,w); if(!q.p)return -1; Shape u=*s; u.alpha = 1; shapes_draw(&u, 1, (M){1, 0, 0, 1, r - p.x, r - p.y}, 1, 0, &q); FR(j, w * w) any |= q.p[j] >> 24; free(q.p); if (any) return i; }
  }
  return -1;
}

enum { G_NONE, G_MARQ, G_MOVE, G_SCALE, G_ROT, G_SKEW, G_BEND, G_NODE, G_HANDLE, G_GRAD, G_RAMP, G_WIDTH, G_DRAW, G_PEN, G_FREE, G_SNAP, G_ERASE, G_STAMP, G_TYPE };
static void stamp_begin(void),stamp_drag(Key *,V);
static Doc stamp_back;
static struct {
  int down, mode, pushed, i, j, h, node, live, tool, cur, lay, f, caret, anchor, written, op, copies, back[2]; float t, rest, press, press0;
  V p0, p, lp, still; M km, bm, T; Box box; Cel *base, *co; Shape er, *clip; int nclip;
} F = {.node = -1};
static float f_el;
static int f_ras_layer(void) { return LY.kind == L_RASTER && !LY.pedit; }
static Key *f_key(void) { if(D.lay<CS.nl && LY.pedit)return f_el=0,&LY.path; Key *k = D.lay < CS.nl && LY.kind != L_FOLDER ? key_at(&LY, D.f) : 0; f_el = k ? D.f - k->f : 0; return k; }
static Cel *f_cel(void) { Key *k = f_key(); return k && k->c && k->c->ns ? k->c : 0; }
static float f_tol(void) { V u = ov_px(); return 7 * u.x * MAX(1, u.y) / MAX(f_scale(F.km), 1e-3f); }
static Cel *f_view(void) {
  Cel *c = 0; float a; Key *k = f_key(); if(k && LY.pedit)c=k->c,F.km=ID; else if (!k || !k->c || !key_eval(&LY, (float)D.f, &c, &F.km, &a)) return F.km = ID, (Cel *)0;
  if (F.mode!=G_STAMP) f_bake(c);
  return c;
}
static R f_selarea(const Cel *c) { R r = {0}; FR(i, c->ns) if (c->s[i].sel) r = join(r, f_area(c->s + i, ID, f_el)); return r; }
static void f_unbase(void) { cel_free(F.base), F.base = 0; }
static Key *f_rebase(Key *k) {
  f_unbase();
  if(!k || !(F.base=cel_ref(k->c)) || !cel_own(k))return f_unbase(),NULL;
  return k;
}
static Key *f_insert(Layer *l, int f, int blank) {
  Key *k = key_at(l, f); if (k && k->f == f) return k;
  Key q = {.f = f, .m = ID, .alpha = 1}; Cel *c = 0; int at = k ? (int)(k - l->k) + 1 : 0;
  if (k && !blank && key_eval(l, (float)f, &c, &q.m, &q.alpha)) q.tween = k->tween, q.ease = k->ease, q.c = c == k->c && f_insts(c) < 2 ? cel_ref(c) : f_copy(c, f - k->f); else q.c = cel_new();
  if(!q.c)return 0;
  if(q.c->ns)vec_cache(q.c);
  if(!io_ok() || !GROW(l->k,l->nk))return cel_free(q.c),NULL;
  memmove(l->k + at + 1, l->k + at, sizeof(Key) * (l->nk++ - at)); l->k[at] = q;
  return l->k + at;
}
static int f_locked(void) { int n = !r_editable(); if (n) toast("This layer is locked, hidden or a folder"); return n; }
static Key *f_prepare(void) {
  Key *k = f_key(), *n; float t;
  if (!k) k = key_cur(); else if (!LY.pedit && (f_span(&LY, (float)D.f, &n, &t), n)) k = f_insert(&LY, D.f, 0);
  if(k){Cel *c=cel_own(k);if(!c)return 0;f_bake(c),f_key();}
  return k;
}
static Key *f_edit(void) { return f_locked()?0:(undo_push(),f_prepare()); }
static Key *f_begin(void) { Key *k=f_rebase(f_edit());if(k)F.pushed=1;return k; }
static Key *f_again(int op) {
  Key *k = f_key(); if (k && k->c && k->c == F.co && k->c->rc == 1 && F.op == op) return k;
  if ((k = f_edit())) F.co = k->c, F.op = op;
  return k;
}
static void f_show(Key *k, R a) {
  if (!f_ras_layer()) { f_touch(k->c, a); return; }
  if (!F.base || empty(a = f_tiles(a))) return;
  Cel *c = k->c; Surf s = f_surf(a.x1 - a.x0, a.y1 - a.y0); if(!s.p)return;
  shapes_draw(c->s, c->ns, (M){1, 0, 0, 1, -a.x0, -a.y0}, 1, 0, &s);
  if(!io_ok()){free(s.p);return;}
  if(F.mode==G_STAMP && c->ns>F.copies) stamp_fade(&s);
  for (int y = a.y0; y < a.y1; y += TS) for (int x = a.x0; x < a.x1; x += TS) {
    Tile **t = c->t + y / TS * TW + x / TS; u32 *d = 0; r_drop(*t), *t = r_ref(F.base->t[t - c->t]);
    FR(j, TS) FR(i, TS) {
      u32 q = s.p[(size_t)(y - a.y0 + j) * s.w + x - a.x0 + i]; if (!q) continue;
      if (D.sel) { V v = app(k->m, (V){x + i + .5f, y + j + .5f}); q = v.x < 0 || v.y < 0 || v.x >= D.w || v.y >= D.h ? 0 : scale8(q, D.sel[(size_t)v.y * D.w + (int)v.x]); }
      if (!d && !(d=tile_own(c,x/TS,y/TS))){free(s.p);return;}
      u32 *e = d + j * TS + i; *e = LY.alock ? scale8(q, *e >> 24) + scale8(*e, 255 - (q >> 24)) : over(*e, q);
    }
  }
  free(s.p), dirty(f_keyr(c, a));
}
static int f_ncopies(void) { return CL(A.sym_n, 1, SYM_MAX / 2) * (A.mirror ? 2 : 1); }
static M f_symmetry(int j) {
  int n = CL(A.sym_n, 1, SYM_MAX / 2); float t = j % n * 6.2831853f / n, c = cosf(t), s = sinf(t), f = j < n ? 1 : -1;
  return j ? mul(inv(F.km), mul(f_about((M){c * f, s * f, -s, c, 0, 0}, A.sym_c), F.km)) : ID;
}
static Shape f_moved(const Shape *s, M m) { Shape d = f_dup(s); f_xf(&d, s, m); return d; }
static Shape *f_live(void) { Key *k = f_key(); return F.live && k && k->c && F.i >= 0 && F.i < k->c->ns && k->c->s[F.i].kind == (F.live == T_TEXT ? S_TEXT : S_PATH) ? k->c->s + F.i : 0; }
static void f_finish(void) {
  if (!F.live) return;
  Layer *l = F.cur < D.ns && F.lay < D.s[F.cur].nl ? D.s[F.cur].l + F.lay : 0; Key *k = l ? (l->pedit ? &l->path : key_at(l, F.f)) : 0;
  if (k && k->c && F.i >= 0 && F.i < k->c->ns) {
    Shape *s = k->c->s + F.i; R a = f_area(s, ID, 0); int dud = s->kind == S_TEXT ? !*t_str(s) : s->nn < 2;
    if (F.live==T_PEN && !dud)for(int j=1;j<F.copies;j++) {
      if(!cel_own(k) || !f_put(k->c,k->c->ns,f_moved(k->c->s+F.i,f_symmetry(j))))break;
      f_show(k,f_area(k->c->s+k->c->ns-1,ID,0));
    }
    if(l->kind==L_RASTER && !l->pedit) { if(cel_own(k))while(k->c->ns)f_del(k->c,0); }
    else if(dud && cel_own(k))f_del(k->c,F.i),f_touch(k->c,a);
  }
  F.live = 0, F.node = -1, f_unbase(), dirty_all();
}
static void f_desel(void) { Cel *c = f_cel(); if (c) FR(i, c->ns) c->s[i].sel = 0; F.node = -1; ui_dirty(); }
static void f_fitpaint(Shape *s, Paint *p) {
  if (p->kind < P_LINEAR) return;
  if (s->kind==S_PATH && !s->closed && s->nn==2) {
    float x=s->n[0].x,y=s->n[0].y,dx=s->n[1].x-x,dy=s->n[1].y-y;
    if(dx*dx+dy*dy>.0001f){
      if(p->kind==P_RADIAL)dx*=.5f,dy*=.5f,x+=dx,y+=dy;
      p->g=(M){dx,dy,-dy,dx,x,y};return;
    }
  }
  Box b = f_box(s, ID, 0, 1); if (s->kind != S_PATH) b = f_xbox(b, inv(s->m)); V c = f_mid(b); float w = MAX(b.b.x - b.a.x, 1), h = MAX(b.b.y - b.a.y, 1);
  p->g = p->kind == P_LINEAR ? (M){w, 0, 0, h, b.a.x, c.y} : (M){w * .5f, 0, 0, h * .5f, c.x, c.y};
}
static Paint f_solid(u32 c) { return (Paint){P_SOLID, {c, c}, ID}; }
static Paint f_ink(void) { return A.line.kind ? A.line : f_solid(A.col[0]); }
static Shape f_shape(int kind) { Shape s = {.kind = (u8)kind, .fill = A.fill, .line = A.line, .width = A.width, .stroke=A.stroke, .size = A.tsize, .font = A.font, .align = A.align, .track = A.track, .leading = A.leading, .m = ID, .alpha = 1, .fxcol = 0xff000000, .loop = 1};
  if(kind==S_TEXT) s.type=A.type,s.fill=f_ink(),s.line=A.outline?A.fill:(Paint){0},s.width=A.edge,s.stroke=(LineStyle){0};
  if (kind!=S_SYM) s.alpha=A.style_alpha,s.blur=A.style_blur,s.shadow=A.style_shadow,s.glow=A.style_glow,s.fxcol=A.style_fxcol;
  return s;
}
static Shape *f_add_shape(Shape s, int copies) {
  f_desel(); Key *k = f_begin(); if (!k) { shape_free(&s); return 0; }
  if (f_ras_layer()) while (k->c->ns) f_del(k->c, 0);
  Cel *c=k->c; F.i=c->ns,F.copies=copies;
  if(!resize_array(&c->s,(size_t)c->ns+copies,sizeof(Shape)))return shape_free(&s),F.pushed=0,NULL;
  FR(j,copies) {
    Shape d=j?f_moved(&s,f_symmetry(j)):s;
    if(d.nn!=s.nn || (*t_str(&s) && !d.text)) {
      shape_free(&d);while(c->ns>F.i)f_del(c,c->ns-1);
      return F.pushed=0,NULL;
    }
    c->s[c->ns++]=d;
  }
  return k->c->s + F.i;
}
static void f_set(Key *k, Shape *from) {
  if(!k || !k->c || F.i<0 || F.i>k->c->ns-F.copies){free(from->n);return;}
  FR(j, F.copies) { Shape *s = k->c->s + F.i + j; R a = f_area(s, ID, 0); Shape d=f_moved(from,f_symmetry(j));if(from->nn!=d.nn){shape_free(&d);break;}free(s->n), *s=d, f_show(k, join(a, f_area(s, ID, 0))); }
  free(from->n), from->n = 0, from->nn = 0;
}
static const V f_hpos[] = {{0, 0}, {.5f, 0}, {1, 0}, {1, .5f}, {1, 1}, {.5f, 1}, {0, 1}, {0, .5f}};
static int f_selbox(const Cel *c, Box *b, M *m) {
  int n = 0, at = 0; *b = f_nil, *m = ID; FR(i, c ? c->ns : 0) if (c->s[i].sel) n++, at = i;
  if (n == 1 && c->s[at].kind != S_PATH) *m = c->s[at].m;
  M v = inv(*m); FR(i, n ? c->ns : 0) if (c->s[i].sel) *b = f_jbox(*b, f_box(c->s + i, v, 0, 1));
  return b->a.x > b->b.x ? 0 : n;
}
static V f_hat(Box b, M m, int h, float pad) {
  V u = h == 8 ? (V){.5f, 0} : f_hpos[h], p = app(m, (V){b.a.x + (b.b.x - b.a.x) * u.x, b.a.y + (b.b.y - b.a.y) * u.y}), x = f_unit((V){0, 0}, (V){m.a, m.b}), y = f_unit((V){0, 0}, (V){m.c, m.d});
  return f_add(f_add(p, x, (u.x * 2 - 1) * pad), y, (u.y * 2 - 1) * pad * (h == 8 ? 4 : 1));
}
static const float f_ghand[2][4][2] = {{{.5f, 0}, {1, 0}, {1, .5f}, {.5f, .5f}}, {{0, 0}, {1, 0}, {.7071f, .7071f}, {0, 1}}};
static Paint *f_gpaint(Shape *s);
static M f_gm(const Shape *s, const Paint *p) { return s->kind == S_PATH ? p->g : mul(s->m, p->g); }

static int f_prim(Shape *s, V a, V b) {
  float w = b.x - a.x, h = b.y - a.y; int sh = A.mods & MOD_SHIFT; s->nn = 0; const float K = .5522848f;
  int cap=A.tool==T_STAR?2*CL(A.sides,3,64):A.tool==T_LINE?2:A.tool==T_OVAL?4:8;
  if(!resize_array(&s->n,cap,sizeof(Node)))return 0;
  if (A.tool == T_LINE) {
    if (sh) { float l = hypotf(w, h), t = roundf(atan2f(h, w) / .78539816f) * .78539816f; w = cosf(t) * l, h = sinf(t) * l; }
    if (A.mods & MOD_ALT) a = (V){a.x - w, a.y - h}, w *= 2, h *= 2;
    s->n[s->nn++]=(Node){a.x, a.y, 0, 0, 0, 0, 1, 1}, s->n[s->nn++]=(Node){a.x + w, a.y + h, 0, 0, 0, 0, 1, 0}; return 1;
  }
  if (A.tool == T_STAR) {
    int n = CL(A.sides, 3, 64), star = A.inner > 0 && A.inner < .999f; float r = hypotf(w, h), t = atan2f(h, w); if (sh) t = roundf(t / .26179939f) * .26179939f;
    FR(i, star ? n * 2 : n) { float q = t + i * 6.2831853f / (star ? n * 2 : n), u = star && i & 1 ? r * A.inner : r; s->n[s->nn++]=(Node){a.x + cosf(q) * u, a.y + sinf(q) * u, 0, 0, 0, 0, 1, !i}; }
    return 1;
  }
  if (sh) { float l = MAX(fabsf(w), fabsf(h)); w = copysignf(l, w), h = copysignf(l, h); }
  if (A.mods & MOD_ALT) a = (V){a.x - w, a.y - h}, w *= 2, h *= 2;
  if (w < 0) a.x += w, w = -w;
  if (h < 0) a.y += h, h = -h;
  float m = MIN(w, h) / 2, rx = A.tool == T_OVAL ? w / 2 : MIN(A.radius, m), ry = A.tool == T_OVAL ? h / 2 : rx; V c[] = {{a.x, a.y}, {a.x + w, a.y}, {a.x + w, a.y + h}, {a.x, a.y + h}};
  static const V d[] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
  FR(i, 4) {
    V u = d[(i + 3) & 3], v = d[i]; if (rx < .01f) { s->n[s->nn++]=(Node){c[i].x, c[i].y, 0, 0, 0, 0, 1, !i}; continue; }
    if (A.tool == T_RECT || i == 0) s->n[s->nn++]=(Node){c[i].x - u.x * rx, c[i].y - u.y * ry, 0, 0, u.x * rx * K, u.y * ry * K, 1, !i};
    if (A.tool == T_OVAL) { if (i) s->n[i].ox = u.x * rx * K, s->n[i].oy = u.y * ry * K; if (i == 3) { s->n->ix = -v.x * rx * K, s->n->iy = -v.y * ry * K; continue; } }
    s->n[s->nn++]=(Node){c[i].x + v.x * rx, c[i].y + v.y * ry, -v.x * rx * K, -v.y * ry * K, 0, 0, 1, 0};
  }
  return 1;
}
static void f_corner(Shape *s, int j) {
  Node *n = s->n + j; if (n->ix || n->iy || n->ox || n->oy) { n->ix = n->iy = n->ox = n->oy = 0; return; }
  int e = f_next(s, j), b = -1; FR(i, s->nn) if (f_next(s, i) == j) b = i;
  V p = {n->x, n->y}, a = b < 0 ? p : (V){s->n[b].x, s->n[b].y}, c = e < 0 ? p : (V){s->n[e].x, s->n[e].y}, u = f_unit(a, c); float l = f_dist(a, p) / 3, r = f_dist(p, c) / 3;
  n->ix = -u.x * l, n->iy = -u.y * l, n->ox = u.x * r, n->oy = u.y * r;
}
static void f_delnode(Shape *s, int j) { if (s->n[j].brk && j + 1 < s->nn) s->n[j + 1].brk = 1; memmove(s->n + j, s->n + j + 1, sizeof(Node) * (--s->nn - j)); }
static void f_bucket(V p) {
  Cel *c = f_view(); int i = c ? f_hit(c, p, 0) : -1; Paint fill = A.fill.kind ? A.fill : f_solid(A.col[1]);
  if (i < 0 && c) for (i = c->ns - 1; i >= 0 && !(c->s[i].kind == S_PATH && c->s[i].closed && f_inside(c->s + i, p)); i--);
  if (i >= 0 && c->s[i].kind == S_SYM) { toast("Edit the symbol to fill inside it"); return; }
  if (i >= 0 && (c->s[i].kind == S_TEXT || c->s[i].closed || f_inside(c->s + i, p))) {
    Key *k = f_edit(); if (!k) return;
    Shape *s = k->c->s + i; s->fill = fill, f_fitpaint(s, &s->fill), f_touch(k->c, f_area(s, ID, 0)); return;
  }
  int X = (int)floorf(p.x), Y = (int)floorf(p.y), w = D.w, h = D.h, g = CL(A.gap, 0, 32); if (X < 0 || Y < 0 || X >= w || Y >= h) return;
  Surf wall = f_surf(w, h), m = f_surf(w, h); int *st = malloc(sizeof(int) * ((size_t)w * h + 1)), n = 0;
  if(!wall.p || !m.p || !st){free(wall.p),free(m.p),free(st);return;}
  if(c)shapes_draw(c->s,c->ns,ID,1,0,&wall);
  FR(q, w * h) wall.p[q] = wall.p[q] >> 24 > 127 ? ~0u : 0;
  Surf fat=wall;
  if(g) {
    memcpy(m.p,wall.p,(size_t)w*h*4),f_blur(&m,g);
    FR(q,w*h)m.p[q]=m.p[q]>>24>24 || wall.p[q] ? ~0u:0;
    if(!m.p[Y*w+X])fat=m,m=wall;
    memset(m.p,0,(size_t)w*h*4);
  }
  if (!fat.p[Y * w + X]) m.p[st[n++] = Y * w + X] = ~0u;
  while (n) { int q = st[--n], x = q % w, y = q / w, nb[] = {x ? q - 1 : q, x < w - 1 ? q + 1 : q, y ? q - w : q, y < h - 1 ? q + w : q}; FR(j, 4) if (!m.p[nb[j]] && !fat.p[nb[j]]) m.p[st[n++] = nb[j]] = ~0u; }
  free(fat.p),free(st);
  f_blur(&m, (float)MAX(2, g));
  Shape s = f_shape(S_PATH); s.line.kind = P_NONE, s.fill = fill, f_trace(&m, g ? 12 : 40, (V){0, 0}, 1, .6f, &s); free(m.p);
  Key *k = s.nn ? f_edit() : 0; if (!k) { free(s.n); return; }
  f_fitpaint(&s,&s.fill);if(f_put(k->c,0,s))f_touch(k->c,f_area(k->c->s,ID,0));
}
static int f_under(V p) { int seg; float t; return f_near(&F.er, p, &seg, &t) < F.er.width / 2; }
static int f_cut(Shape *s) {
  if(!f_open(s))return 0;
  Shape o = *s; o.n = 0, o.nn = 0; V c[4];
  for (int i = 0, j; i < s->nn; i++) if ((j = f_next(s, i)) >= 0) {
    f_ctl(s, i, j, c); int n = CL((int)(6 * f_dist(c[0], c[3]) / F.er.width), 12, 400), was = f_under(f_bez(c, .25f / n));
    FR(k, n) if (f_under(f_bez(c, (k + .75f) / n)) != was) { float a = MAX(0, k - .25f) / n, b = (k + .75f) / n; FR(l, 10) { float m = (a + b) / 2; if (f_under(f_bez(c, m)) == was) a = m; else b = m; } if(f_split(s,i,(a+b)/2)==i)return 0;break; }
  }
  for (int i = 0, on = 0, j; i < s->nn; i++) {
    if (s->n[i].brk) on = 0;
    if ((j = f_next(s, i)) < 0) continue;
    f_ctl(s, i, j, c); if (f_under(f_bez(c, .5f))) { on = 0; continue; }
    if(!on) { if(!f_node(&o,s->n[i]))return free(o.n),0; o.n[o.nn-1].brk=1; }
    if(!f_node(&o,s->n[j]))return free(o.n),0;
    on=1;
  }
  return free(s->n),*s=o,1;
}
static int f_erase(Key *k) {
  R e = f_area(&F.er, ID, 0), a = e; Cel *c = k->c;
  for (int i = c->ns - 1; i >= 0; i--) {
    Shape s = c->s[i], p[2]; if (s.kind != S_PATH || empty(isect(e, f_area(&s, ID, 0)))) continue;
    a = join(a, f_area(&s, ID, 0)); p[0] = s, p[0].n = 0, p[0].nn = 0, p[0].line.kind = P_NONE, p[1] = f_dup(&s), p[1].fill.kind = P_NONE;
    if (s.fill.kind) { p[1].line.kind = P_NONE; Shape q[2] = {p[1], F.er}; q[0].fill = s.fill; if(f_combine(p,q,2,1)<0){free(p[1].n);r_rollback();return 0;} p[1].line = s.line; }
    if(p[1].nn!=s.nn || (s.line.kind && !f_cut(p+1))) {free(p[0].n),free(p[1].n),r_rollback();return 0;}
    f_del(c,i);
    FR(j,2) {
      if(!p[j].nn || !(j?p[j].line.kind:p[j].fill.kind))free(p[j].n);
      else if(!f_put(c,i+(j && p[0].nn),p[j])){if(!j)free(p[1].n);r_rollback();return 0;}
    }
  }
  f_show(k, a);return 1;
}
static V f_width_axis(const Shape *s,int i,int j,float t) {
  V a[4];f_ctl(s,i,j,a);
  V c=f_lv(a[1],a[2],t),u=f_unit(f_lv(f_lv(a[0],a[1],t),c,t),f_lv(c,f_lv(a[2],a[3],t),t));
  if(!u.x&&!u.y)u=t==0?f_unit(a[0],a[2]):t==1?f_unit(a[1],a[3]):f_unit(f_bez(a,MAX(t-.01f,0)),f_bez(a,MIN(t+.01f,1)));
  if(!u.x&&!u.y)u=f_unit(a[0],a[3]);
  return u.x||u.y?(V){-u.y,u.x}:(V){0,1};
}
static V f_width_normal(const Shape *s,int j) {
  int next=f_next(s,j);
  return next>=0?f_width_axis(s,j,next,0):j&&!s->n[j].brk?f_width_axis(s,j-1,j,1):(V){0,1};
}
static void vec_down(float x, float y, float p) {
  if (F.live && (A.tool != F.live || D.cur != F.cur || D.lay != F.lay || D.f != F.f)) f_finish();
  if (D.lay >= CS.nl || (A.tool != T_PICK && f_locked())) return;
  if (A.play) tl_play(0);
  if(LY.pedit && (A.tool==T_STAMP || A.tool==T_TEXT))return toast("Finish editing the vector mask first");
  Cel *c = f_view(); Key *k = f_key(); V v = app(inv(F.km), (V){x, y}); float tol = f_tol(), t; int seg = 0, ras = f_ras_layer(), sh = A.mods & MOD_SHIFT; Shape *s;
  F.down = 1, F.mode = F.pushed = 0, F.p0 = F.p = F.lp = v, F.tool = A.tool, F.T = ID, F.co = 0; if (ras && !F.live) c = 0;
  if (A.tool==T_STAMP) return stamp_begin();
  int hit = c && A.tool!=T_WIDTH ? f_hit(c, v, tol * .6f) : -1; if (hit >= 0 && hit >= k->c->ns) hit = -1;
  if (ras && (A.tool == T_ARROW || A.tool == T_SUBSEL || A.tool == T_WIDTH || A.tool == T_INK)) { toast("This tool edits shapes: pick a vector layer"); return; }
  switch (A.tool) {
  case T_ARROW:
    if (f_selbox(c, &F.box, &F.bm)) {
      V l = app(inv(F.bm), v); Box b = F.box; V q[4]; FR(i, 4) q[i] = f_hat(b, F.bm, i * 2, tol);
      FR(i, 9) if (f_dist(v, f_hat(b, F.bm, i, tol)) < tol) { F.h = i, F.mode = i == 8 ? G_ROT : G_SCALE; return; }
      FR(i, 4) { V u = f_unit(q[i], q[(i + 1) & 3]); float d = fabsf((v.x - q[i].x) * u.y - (v.y - q[i].y) * u.x), s1 = (v.x - q[i].x) * u.x + (v.y - q[i].y) * u.y; if (d < tol * .5f && s1 > 0 && s1 < f_dist(q[i], q[(i + 1) & 3])) { F.h = i, F.mode = G_SKEW; return; } }
      FR(i, 4) if (f_dist(v, q[i]) < tol * 2.5f && (l.x < b.a.x || l.x > b.b.x) && (l.y < b.a.y || l.y > b.b.y)) { F.mode = G_ROT; return; }
    }
    if (hit < 0) { if (!sh) f_desel(); F.mode = G_MARQ; return; }
    s = k->c->s + hit; F.i = hit;
    if (sh) { s->sel ^= 1, F.mode = s->sel ? G_MOVE : G_NONE, ui_dirty(); return; }
    if (!s->sel && s->kind == S_PATH && f_onedge(c->s+hit,v,tol*.6f,&seg,&t) && f_next(c->s+hit,seg)>=0) { F.mode = G_BEND, F.j = seg, F.t = t; return; }
    if (!s->sel) f_desel(), s->sel = 1;
    F.mode = G_MOVE; return;
  case T_SUBSEL:
    FR(i, c ? c->ns : 0) if (c->s[i].sel && c->s[i].kind == S_PATH) FR(pass, 2) FR(j, c->s[i].nn) {
      Node *n = c->s[i].n + j; V a = {n->x, n->y};
      if (!pass && i == F.i && j == F.node) FR(h, 2) { V e = h ? (V){n->ox, n->oy} : (V){n->ix, n->iy}; if ((e.x || e.y) && f_dist(v, f_add(a, e, 1)) < tol) { F.j = j, F.h = h, F.mode = G_HANDLE; return; } }
      if (pass && f_dist(v, a) < tol) {
        F.i = i, F.j = F.node = j, F.h = 2, F.mode = A.mods & MOD_ALT ? G_HANDLE : G_NODE; ui_dirty();
        if (A.mods & MOD_CTRL) F.mode = 0, vec_key(K_DEL, 0);
        return;
      }
    }
    if (hit >= 0 && c->s[hit].sel && A.mods & MOD_ALT && c->s[hit].kind == S_PATH && f_near(c->s + hit, v, &seg, &t) < tol && f_next(c->s + hit, seg) >= 0) {
      if ((k = f_begin())) F.i = hit, F.j = F.node = f_split(k->c->s + hit, seg, t), F.mode = G_NODE, f_rebase(k), ui_dirty();
      return;
    }
    if (hit < 0 || (!sh && !c->s[hit].sel)) f_desel();
    if (hit >= 0) F.i = hit, k->c->s[hit].sel = 1, F.mode = G_MOVE; else F.mode = G_MARQ;
    ui_dirty(); return;
  case T_WIDTH:
    if(c && (u32)F.i<c->ns && (s=c->s+F.i)->sel && s->kind==S_PATH && s->line.kind && (u32)F.node<s->nn) {
      Node *n=s->n+F.node;
      V axis=f_width_normal(s,F.node),origin={n->x,n->y};
      float d=(v.x-origin.x)*axis.x+(v.y-origin.y)*axis.y,w=copysignf(s->width*n->w*.5f,d);
      if(fabsf(d)>fabsf(w)*.5f && f_dist(v,f_add(origin,axis,w))<=tol) {
        F.j=F.node,F.bm=(M){.a=axis.x,.b=axis.y,.e=w-d},F.mode=G_WIDTH,ui_dirty();
        return;
      }
    }
    if(c)for(int i=c->ns-1;i>=0;i--) {
      Shape *w=c->s+i;
      if(w->kind!=S_PATH||!w->line.kind||!f_onedge(w,v,tol,&seg,&t))continue;
      int j=f_next(w,seg);if(j<0)continue;
      V a[4];f_ctl(w,seg,j,a);
      if(f_dist(a[0],v)<=tol)t=0;
      else if(f_dist(a[3],v)<=tol)t=1;
      f_desel(),k->c->s[i].sel=1,F.i=i,F.h=seg,F.node=F.j=t==0?seg:t==1?j:-1;
      V axis=F.j<0?f_width_axis(w,seg,j,t):f_width_normal(w,F.j);
      F.t=t,F.bm=(M){.a=axis.x,.b=axis.y},F.mode=G_WIDTH,ui_dirty();
      return;
    }
    return f_desel();
  case T_GRAD:
    FR(i, c ? c->ns : 0) if (c->s[i].sel && f_gpaint(c->s + i)) { Paint *g = f_gpaint(c->s + i); FR(h, 4) if (f_dist(v, app(f_gm(c->s + i, g), (V){f_ghand[g->kind - P_LINEAR][h][0], f_ghand[g->kind - P_LINEAR][h][1]})) < tol) { F.i = i, F.h = h, F.mode = G_GRAD; return; } }
    if(hit>=0&&c->s[hit].kind==S_SYM)return toast("Edit the symbol to fill its shapes");
    f_desel(),F.i=hit,F.mode=G_RAMP,F.h=0;
    if(hit>=0) {
      s=c->s+hit,k->c->s[hit].sel=1;
      F.h=s->line.kind&&(!s->fill.kind||(s->kind==S_PATH&&f_onedge(s,v,tol*.4f,&seg,&t)));
    }
    ui_dirty();
    return;
  case T_PEN: {
    Node n = {v.x, v.y, 0, 0, 0, 0, 1, 0}; s = f_live(); F.mode = G_PEN; if (s && F.live != T_PEN) s = 0;
    if (s) {
      int close = s->nn > 1 && f_dist(v, (V){s->n->x, s->n->y}) < tol; if (!ras) { if (!(k = f_begin())) return; s = k->c->s + F.i; }
      if (close) { s->closed = 1, s->fill = A.fill, f_fitpaint(s, &s->fill), F.j = 0, F.h = 1; } else if(f_node(s,n))F.j=s->nn-1,F.h=0;else {F.mode=G_NONE;return;}
      f_show(k, f_area(s, ID, 0)); return;
    }
    FR(i, c ? c->ns : 0) if (c->s[i].kind == S_PATH && !c->s[i].closed && c->s[i].nn) {
      Shape *q = c->s + i; int e = q->nn - 1, one = 1; FR(j, q->nn) if (j && q->n[j].brk) one = 0;
      int head = f_dist(v, (V){q->n->x, q->n->y}) < tol, tail = f_dist(v, (V){q->n[e].x, q->n[e].y}) < tol; if (!one || (!head && !tail) || !(k = f_begin())) continue;
      f_desel(), F.i = i, s = k->c->s + i, s->sel = 1; if (!tail) f_rev(s);
      F.j = e, F.h = 0, F.copies = 1; goto pending;
    }
    s = f_add_shape(f_shape(S_PATH), 1); if (!s) return;
    F.copies = f_ncopies();
    if (!s->line.kind) s->line = f_solid(A.col[0]);
    s->fill.kind=P_NONE,s->sel=1,n.brk=1,F.j=F.h=0;
    if(!f_node(s,n)){F.mode=G_NONE;f_del(f_key()->c,F.i);return;}
  pending: F.live = T_PEN, F.cur = D.cur, F.lay = D.lay, F.f = D.f; f_show(f_key(), f_area(s, ID, 0)); return;
  }
  case T_TEXT:
    s=f_live();
    if(s && hit==F.i) {
      F.caret=t_pick(s,app(inv(s->m),v)),F.mode=G_TYPE;
      if (!sh) F.anchor=F.caret;
      ui_dirty();return;
    }
    if (s && !*t_str(s) && hit>F.i)hit--;
    f_finish();
    c=f_cel();
    if (ras || !c || hit>=c->ns) hit=-1;
    if (hit>=0 && c->s[hit].kind==S_TEXT) {
      f_desel(),F.i=hit,s=c->s+hit,F.written=0;
    } else {
      Shape n=f_shape(S_TEXT);
      n.m.e=v.x,n.m.f=v.y;
      if(!(s=f_add_shape(n,1)))return;
      F.written=1;
    }
    s->sel=1,F.caret=F.anchor=t_pick(s,app(inv(s->m),v)),F.live=T_TEXT,F.mode=G_TYPE;
    F.cur=D.cur,F.lay=D.lay,F.f=D.f,ui_dirty();return;
  case T_INK:
    if (hit >= 0 && c->s[hit].kind == S_PATH && (k = f_edit())) { s = k->c->s + hit; R a = f_area(s, ID, 0); s->line = A.line.kind ? A.line : f_solid(A.col[0]), s->width = MAX(A.width, .1f), s->stroke=A.stroke, f_fitpaint(s, &s->line), f_touch(k->c, join(a, f_area(s, ID, 0))); }
    return;
  case T_PICK:
    if (hit < 0) return;
    s = c->s + hit; if (s->kind == S_PATH && s->line.kind && f_onedge(s,v,tol*.6f,&seg,&t)) A.line = s->line, A.width = s->width, A.stroke=s->stroke, A.col[0] = s->line.c[0]; else if (s->kind != S_SYM) A.fill = s->fill, A.col[1] = s->fill.c[0], A.tsize = s->size > 0 ? s->size : A.tsize;
    ui_dirty(); return;
  case T_BUCKET: f_bucket(v); return;
  case T_ERASER:
    if (!c) return;
    F.er=(Shape){.kind=S_PATH,.n=F.er.n,.m=ID,.alpha=1,.width=MAX(A.b[T_ERASER].size,1),.line=f_solid(~0u)}; if(f_node(&F.er,(Node){v.x,v.y,0,0,0,0,1,1}) && f_begin()) F.mode = G_ERASE, vec_move(x, y, p);
    return;
  case T_LINE: case T_RECT: case T_OVAL: case T_STAR: case T_VPENCIL: case T_VBRUSH: F.mode = A.tool >= T_VPENCIL ? G_FREE : G_DRAW, F.still = v, F.rest = 0; if (F.mode == G_FREE) F.press0 = F.press = MAX(pen_press(p), .04f); return;
  }
}
static void f_point(V v) {
  Key *k = f_key(); if (!k) return;
  if (!F.pushed) {
    Shape s = f_shape(S_PATH); s.line = f_ink();
    s.fill.kind=P_NONE;if(!f_node(&s,(Node){F.p0.x,F.p0.y,0,0,0,0,F.press0,1}) || !f_add_shape(s,f_ncopies())) { F.mode = G_NONE; return; }
    k = f_key();
  }
  if(!k || !k->c || (u32)F.i>=k->c->ns || F.copies>k->c->ns-F.i || !k->c->s[F.i].nn)return;
  Node e = k->c->s[F.i].n[k->c->s[F.i].nn - 1]; if (f_dist(v, (V){e.x, e.y}) < .3f) return;
  FR(j, F.copies) {
    Shape *s = k->c->s + F.i + j, tail; V q = app(f_symmetry(j), v); if(!f_node(s,(Node){q.x,q.y,0,0,0,0,F.press,0}))return;
    tail = *s, tail.n += MAX(0, s->nn - 4), tail.nn = MIN(4, s->nn), f_show(k, f_area(&tail, ID, 0));
  }
}
static void f_snap(void) {
  Key *k = f_key();if(!k || !k->c || (u32)F.i>=k->c->ns)return;
  Shape *s = k->c->s + F.i, d = *s; V *in = malloc(sizeof(V) * s->nn), *out = 0, c = {0, 0}; float len = 0, w = 0, px = ov_px().x / MAX(f_scale(F.km), 1e-3f); int closed = 0, n;
  if(!in)return;
  FR(i, s->nn) in[i] = (V){s->n[i].x, s->n[i].y}, w += s->n[i].w / s->nn, len += i ? f_dist(in[i], in[i - 1]) : 0;
  n = len > 30 * px ? snap_fit(in, s->nn, &out, &closed) : 0, free(in), F.rest = -1e9f; if (!n) return;
  d.n=0,d.nn=n,d.closed=(u8)closed;
  if(!out || !resize_array(&d.n,n,sizeof(Node))){free(out);return;}
  FR(i,n)d.n[i]=(Node){out[i].x,out[i].y,0,0,0,0,w,!i},c=f_add(c,out[i],1.f/n);
  F.p0 = closed ? c : out[0], F.lp = F.p, F.mode = G_SNAP, free(out); if (n > 9) f_refit(&d, .3f);
  Shape copy=f_dup(&d);if(copy.nn!=d.nn){free(d.n);F.mode=G_FREE;return;}
  free(F.er.n), F.er=copy, f_set(k,&d);
}
static void vec_tick(double dt) {
  if (F.mode != G_FREE) return;
  if (A.stab && f_dist(F.lp, F.p) > .3f) F.lp = f_lv(F.lp, F.p, 1 - expf((float)-dt * 150 / (1 + .5f*A.stab))), f_point(F.lp);
  if (A.snap && F.pushed && F.mode == G_FREE && (F.rest += (float)dt) > .5f) f_snap();
}
static void f_width_at(Shape *s,const Shape *base,int j,float w) {
  float prior=base->width;
  w=CL(w,0,256);
  float top=MAX(.01f,MAX(prior,w));
  if(s!=base || top!=prior) {
    float scale=prior/top;
    FR(i,s->nn)if(i!=j)s->n[i].w=CL(base->n[i].w*scale,0,1);
  }
  s->n[j].w=w/top,s->width=top;
}
static void vec_move(float x, float y, float p) {
  if (!F.down) f_view();
  V v = app(inv(F.km), (V){x, y}), d = f_add(v, F.p0, -1), c; F.p = v; if (!F.down || !F.mode) return;
  if (F.mode==G_STAMP) return stamp_drag(f_key(),d);
  if (F.mode==G_TYPE) {
    Shape *s=f_live();
    if(s && f_dist(v,F.p0)>f_tol()*.25f)F.caret=t_pick(s,app(inv(s->m),v)),ui_dirty();
    return;
  }
  Key *k = f_key(); float slop = f_tol() * .35f; if (F.mode == G_MARQ) { ui_dirty(); return; }
  if (F.mode == G_FREE) {
    F.press = MAX(pen_press(p), .04f);
    if(!F.pushed && f_dist(v,F.p0)<.3f){F.press0=MAX(F.press0,F.press);return;}
    F.lp = f_lv(F.lp, v, 1 / (1 + A.stab * .4f)), f_point(F.lp);
    if (f_dist(v, F.still) > slop) F.still = v, F.rest = 0;
    return;
  }
  if (F.mode == G_SNAP) {
    V g = f_add(F.lp, F.p0, -1); float q = MAX(g.x * g.x + g.y * g.y, 1e-3f), re = (g.x * d.x + g.y * d.y) / q, im = (g.x * d.y - g.y * d.x) / q;
    Shape s = f_moved(&F.er, f_about((M){re, im, -im, re, 0, 0}, F.p0)); f_set(k, &s); return;
  }
  if (F.mode != G_ERASE && F.mode != G_PEN && !F.pushed && f_dist(v, F.p0) < slop) return;
  if(F.mode==G_RAMP) {
    if(!F.pushed) {
      if(F.i<0) {
        Shape q=f_shape(S_PATH);q.closed=q.sel=1,q.line.kind=P_NONE;
        M mi=inv(F.km);
        FR(i,4) {
          V p=app(mi,(V){i==1||i==2?D.w:0,i>=2?D.h:0});
          if(!f_node(&q,(Node){.x=p.x,.y=p.y,.w=1,.brk=!i}))return shape_free(&q);
        }
        if(!(k=f_begin()))return shape_free(&q),vec_cancel();
        if(!f_put(k->c,0,q))return vec_cancel();
        F.i=0;
      } else if(!(k=f_begin()))return vec_cancel();
      if((u32)F.i>=k->c->ns)return vec_cancel();
      Shape *s=k->c->s+F.i;
      Paint *g=F.h?&s->line:&s->fill;
      if(g->kind<P_LINEAR) {
        Paint def=F.h&&A.line.kind>=P_LINEAR?A.line:r_gradient(0);
        if(!def.n&&def.c[0]==def.c[1])def.c[1]=(def.c[0]&255)>127?0xff181818:~0u;
        *g=def;
      }
    }
    Shape *s=k->c->s+F.i;
    Paint *g=F.h?&s->line:&s->fill;
    float len=MAX(.01f,hypotf(d.x,d.y));
    if(A.mods&MOD_SHIFT) {
      float a=roundf(atan2f(d.y,d.x)*3.819718634f)*.261799388f;
      d=(V){len*cosf(a),len*sinf(a)};
    } else if(len<=.01f)d=(V){.01f,0};
    M gm={d.x,d.y,-d.y,d.x,F.p0.x,F.p0.y};
    g->g=s->kind==S_PATH?gm:mul(inv(s->m),gm);
    return f_show(k,f_area(s,ID,0)),ui_dirty();
  }
  if (F.mode == G_DRAW) {
    if (!F.pushed) { Shape s = f_shape(S_PATH); s.closed = A.tool != T_LINE; if (A.tool == T_LINE) { s.fill.kind = P_NONE; if (!s.line.kind) s.line = f_solid(A.col[0]); } else if (!s.fill.kind && !s.line.kind) s.fill = f_solid(A.col[1]); if (!f_add_shape(s, f_ncopies())) { F.mode = G_NONE; return; } k = f_key(); }
    Shape s = k->c->s[F.i]; s.n=0,s.nn=0;if(!f_prim(&s,F.p0,v))return; f_fitpaint(&s, &s.fill), f_fitpaint(&s, &s.line), f_set(k, &s); return;
  }
  if (!F.pushed) {
    if (F.mode == G_PEN && f_dist(v, F.p0) < slop) return;
    if (F.mode != G_PEN && !(k = f_begin())) { F.mode = 0; return; }
    if(F.mode==G_WIDTH&&F.j<0) {
      if((u32)F.i>=k->c->ns)return vec_cancel();
      Shape *s=k->c->s+F.i;int n=s->nn;
      F.j=F.node=f_split(s,F.h,F.t);
      if(n==s->nn||!f_rebase(k))return vec_cancel();
    }
    if (F.mode == G_MOVE && A.mods & MOD_ALT) {
      Cel *c=k->c;int n=c->ns;
      FR(i,n)if(c->s[i].sel){
        Shape *p=c->s+i,d=f_dup(p);
        if(d.nn!=p->nn || (*t_str(p)&&!d.text)){shape_free(&d);vec_cancel();return;}
        if(!f_put(c,c->ns,d)){vec_cancel();return;}
        c->s[i].sel=0;
      }
      if(!f_rebase(k)){vec_cancel();return;}
    }
    if (F.mode == G_BEND) {
      Shape *s = k->c->s + F.i; int e = f_next(s, F.j); Node *a = s->n + F.j, *b = s->n + MAX(e, 0); float u = f_dist(F.p0, (V){a->x, a->y}), w = f_dist(F.p0, (V){b->x, b->y}), tol = f_tol();
      if (MIN(u, w) < tol || e < 0) F.mode = G_NODE, F.j = u < w || e < 0 ? F.j : e;
      else if (A.mods & MOD_CTRL) F.j = f_split(s, F.j, F.t), F.mode = G_NODE;
      else if (!a->ox && !a->oy && !b->ix && !b->iy) a->ox = (b->x - a->x) / 3, a->oy = (b->y - a->y) / 3, b->ix = -a->ox, b->iy = -a->oy;
      if(!f_rebase(k)){vec_cancel();return;}
    }
  }
  Cel *cel = k->c, *base = F.base; Shape *s = (u32)F.i < cel->ns ? cel->s + F.i : 0, *o = base && (u32)F.i < base->ns ? base->s + F.i : s; R a; M T = ID, vb = inv(F.bm); int sh = A.mods & MOD_SHIFT;
  if(F.mode>=G_MOVE && F.mode<=G_SKEW && !base)return;
  switch (F.mode) {
  case G_ERASE: {
    if(!F.er.nn)return;
    V e={F.er.n[F.er.nn-1].x,F.er.n[F.er.nn-1].y};if(!f_node(&F.er,(Node){v.x,v.y,0,0,0,0,1,0}))return;
    Shape t = F.er; Node n[2] = {{e.x, e.y, 0, 0, 0, 0, 1, 1}, {v.x, v.y, 0, 0, 0, 0, 1, 0}}; t.n = n, t.nn = 2; a = isect(f_area(&t, ID, 0), (R){0, 0, D.w, D.h}); if (empty(a)) return;
    Surf m = f_surf(a.x1 - a.x0, a.y1 - a.y0); if(!m.p)return; shapes_draw(&t, 1, (M){1, 0, 0, 1, -a.x0, -a.y0}, 1, 0, &m);
    for (int Y = a.y0; Y < a.y1; Y++) for (int X = a.x0; X < a.x1; X++) { u32 q = m.p[(Y - a.y0) * m.w + X - a.x0] >> 24; if (q && cel->t[Y / TS * TW + X / TS]) { u32 *z=tile_own(cel,X/TS,Y/TS);if(!z){free(m.p);return;}z+=Y%TS*TS+X%TS;*z=scale8(*z,255-q); } }
    free(m.p), dirty(f_keyr(cel, a)); return;
  }
  case G_MOVE: if (sh) { if (fabsf(d.x) > fabsf(d.y)) d.y = 0; else d.x = 0; } T.e = d.x, T.f = d.y; break;
  case G_ROT: {
    c = app(F.bm, f_mid(F.box)); float t = atan2f(v.y - c.y, v.x - c.x) - atan2f(F.p0.y - c.y, F.p0.x - c.x); if (sh) t = roundf(t / .26179939f) * .26179939f;
    T = f_about((M){cosf(t), sinf(t), -sinf(t), cosf(t), 0, 0}, c); break;
  }
  case G_SCALE: case G_SKEW: {
    V q = app(vb, v), q0 = app(vb, F.p0), h = F.mode == G_SCALE ? f_hpos[F.h] : f_hpos[F.h * 2 + 1], u = A.mods & MOD_ALT ? (V){.5f, .5f} : (V){1 - h.x, 1 - h.y};
    c = (V){F.box.a.x + (F.box.b.x - F.box.a.x) * u.x, F.box.a.y + (F.box.b.y - F.box.a.y) * u.y}; float dx = q0.x - c.x, dy = q0.y - c.y, X = h.x == .5f || fabsf(dx) < 1e-3f ? 1 : (q.x - c.x) / dx, Y = h.y == .5f || fabsf(dy) < 1e-3f ? 1 : (q.y - c.y) / dy;
    if (F.mode == G_SKEW) T = h.x == .5f ? (M){1, 0, fabsf(dy) < 1e-3f ? 0 : (q.x - q0.x) / dy, 1, 0, 0} : (M){1, fabsf(dx) < 1e-3f ? 0 : (q.y - q0.y) / dx, 0, 1, 0, 0};
    else { if (sh && h.x != .5f && h.y != .5f) X = Y = fabsf(X) > fabsf(Y) ? X : Y; if (fabsf(X) < 1e-3f) X = 1e-3f; if (fabsf(Y) < 1e-3f) Y = 1e-3f; T = (M){X, 0, 0, Y, 0, 0}; }
    T = mul(F.bm, mul(f_about(T, c), vb)); break;
  }
  }
  if (F.mode >= G_MOVE && F.mode <= G_SKEW) { F.T = T, a = f_selarea(cel); FR(i, MIN(cel->ns, base->ns)) if (cel->s[i].sel) f_xf(cel->s + i, base->s + i, T); f_show(k, join(a, f_selarea(cel))), ui_dirty(); return; }
  if (!s) return;
  if((F.mode==G_BEND || F.mode==G_NODE || F.mode==G_HANDLE) && ((u32)F.j>=s->nn || (u32)F.j>=o->nn))return;
  if(F.mode==G_PEN && (u32)F.j>=s->nn)return;
  a = f_area(s, ID, 0);
  if (F.mode == G_BEND) {
    int e = f_next(s, F.j);if((u32)e>=o->nn)return;
    float t = CL(F.t, .05f, .95f), u = 1 - t, w = 3 * u * t * (u * u + t * t); Node *n = s->n + F.j, *m = s->n + e, *n0 = o->n + F.j, *m0 = o->n + e;
    n->ox = n0->ox + d.x * u / w, n->oy = n0->oy + d.y * u / w, m->ix = m0->ix + d.x * t / w, m->iy = m0->iy + d.y * t / w;
  }
  if (F.mode == G_NODE) s->n[F.j].x = o->n[F.j].x + d.x, s->n[F.j].y = o->n[F.j].y + d.y;
  if (F.mode == G_PEN) { Node *n = s->n + F.j; n->ix = F.p0.x - v.x, n->iy = F.p0.y - v.y; if (!F.h || !(A.mods & MOD_ALT)) n->ox = -n->ix, n->oy = -n->iy; }
  if (F.mode == G_HANDLE) {
    Node *n = s->n + F.j, z = o->n[F.j]; V in = {z.ix, z.iy}, out = {z.ox, z.oy}, *h = F.h == 1 ? &out : &in, *q = F.h == 1 ? &in : &out; float l = hypotf(q->x, q->y);
    int tied = l > 0 && fabsf(in.x * out.y - in.y * out.x) < .05f * l * hypotf(h->x, h->y) && in.x * out.x + in.y * out.y < 0;
    if (F.h == 2) out = d, in = (V){-d.x, -d.y}; else { *h = f_add(*h, d, 1); if (tied && !(A.mods & MOD_ALT)) { V u = f_unit(*h, (V){0, 0}); *q = (V){u.x * l, u.y * l}; } }
    n->ix = in.x, n->iy = in.y, n->ox = out.x, n->oy = out.y;
  }
  if(F.mode==G_WIDTH) {
    if((u32)F.j>=s->nn||s->nn!=o->nn)return;
    Node *n=s->n+F.j;
    float at=CL(2*fabsf((v.x-n->x)*F.bm.a+(v.y-n->y)*F.bm.b+F.bm.e),0,256);
    if(sh)at=roundf(at);
    f_width_at(s,o,F.j,at);
  }
  if (F.mode == G_GRAD) {
    Paint *g = f_gpaint(s), *g0 = f_gpaint(o); if(!g||!g0)return; int rad = g->kind == P_RADIAL; M gm = f_gm(o, g0), L = ID; V l = {f_ghand[rad][0][0], f_ghand[rad][0][1]}, q = app(inv(gm), v), q0 = app(inv(gm), F.p0); c = app(gm, l);
    if (!F.h) L.e = d.x, L.f = d.y, gm = mul(L, gm);
    else if (F.h == 2) { float t = atan2f(v.y - c.y, v.x - c.x) - atan2f(F.p0.y - c.y, F.p0.x - c.x); gm = mul(f_about((M){cosf(t), sinf(t), -sinf(t), cosf(t), 0, 0}, c), gm); }
    else { if (F.h == 1) L.a = MAX(.01f, (q.x - l.x) / (q0.x - l.x)); else L.d = MAX(.01f, (q.y - l.y) / (q0.y - l.y)); gm = mul(gm, f_about(L, l)); }
    g->g = s->kind == S_PATH ? gm : mul(inv(s->m), gm);
  }
  f_show(k, join(a, f_area(s, ID, 0))), ui_dirty();
}
static void vec_up(void) {
  if (!F.down) return;
  Key *k = f_key(); Cel *c = k ? k->c : 0; int mode = F.mode; F.down = F.mode = 0; V a = F.p0, b = F.p; ui_dirty();
  if (!mode || !c || mode==G_TYPE) return;
  if (mode == G_MARQ) { Cel *w = f_view(); Box m = f_ext(f_ext(f_nil, a), b); if (w && f_dist(a, b) > f_tol() * .35f) FR(i, MIN(w->ns, c->ns)) { Box q = f_box(w->s + i, ID, 0, 1); if (q.a.x < m.b.x && q.b.x > m.a.x && q.a.y < m.b.y && q.b.y > m.a.y) c->s[i].sel = 1; } return; }
  if (mode == G_BEND && !F.pushed) { f_desel(), c->s[F.i].sel = 1; return; }
  if (mode == G_HANDLE && !F.pushed && F.h == 2 && (k = f_begin())) { Shape *s = k->c->s + F.i; R r = f_area(s, ID, 0); f_corner(s, F.j), f_touch(k->c, join(r, f_area(s, ID, 0))); }
  if (mode == G_PEN) { if (F.h) f_finish(); return; }
  if (mode == G_FREE) { FR(i, 4) f_point(F.lp = i < 3 ? f_lv(F.lp, b, .5f) : b); if (!F.pushed) return; }
  if (mode == G_FREE || mode == G_SNAP) {
    k = f_key(); if(!k || !k->c || (u32)F.i>=k->c->ns)return;
    Shape s = f_dup(k->c->s + F.i), o = s;
    if(s.nn!=k->c->s[F.i].nn){f_unbase();return;}
    float px = ov_px().x / MAX(f_scale(F.km), 1e-3f), tol = CL(px * .8f, .1f, 4);
    if (A.tool == T_VBRUSH && !f_ras_layer()) { if (s.closed) f_open(&s); o = s, o.closed = 1, o.fill = s.line, o.line.kind = P_NONE; if (f_combine(&o, &s, 1, 0)>0) free(s.n), s = o, f_fitpaint(&s, &s.fill); }
    else if (mode == G_FREE) { if (s.nn > 8 && f_dist((V){s.n->x, s.n->y}, (V){s.n[s.nn - 1].x, s.n[s.nn - 1].y}) < 4 * px) s.closed = 1, s.nn--; f_refit(&s, tol); }
    f_set(k, &s);
  }
  if(mode==G_ERASE && !f_erase(k)){f_unbase();return;}
  if (mode==G_STAMP&&!f_ras_layer()) f_bake(k->c);
  if (f_ras_layer() && F.pushed && !F.live) while (k->c->ns) f_del(k->c, 0);
  if(mode==G_STAMP)r_record(stamp_back),stamp_back=(Doc){0};
  if (!F.live) f_unbase();
}
static void vec_cancel(void) {
  if(stamp_back.s)doc_free(&D),D=stamp_back,stamp_back=(Doc){0},f_gen++,dirty_all();
  else if(F.down && F.pushed)r_rollback(),F.node=-1;
  F.down=F.mode=F.pushed=0;
  if(!f_live())F.live=0,f_unbase();
  ui_dirty();
}
static int t_class(const char *a,int i) {
  int c=(u8)a[i];
  return c<=32?0:c>=128 || c=='_' || (c>='0'&&c<='9') || ((c|32)>='a'&&(c|32)<='z')?1:2;
}
static int t_word(const char *a,int c,int next) {
  if (next) {
    int k=t_class(a,c);
    while (a[c] && t_class(a,c)==k) c=utf_step(a,c,1);
    while (a[c] && !t_class(a,c)) c++;
  } else {
    while (c && !t_class(a,c-1)) c--;
    if (c) {
      int k=t_class(a,c-1);
      while(c && t_class(a,c-1)==k)c=utf_step(a,c,-1);
    }
  }
  return c;
}
static void f_word(void) {
  Shape *s=f_live();
  if(!s || s->kind!=S_TEXT)return;
  const char *a=t_str(s);
  int c=F.caret;
  if(c && !a[c])c=utf_step(a,c,-1);
  int k=t_class(a,c);
  F.anchor=F.caret=c;
  while(F.anchor && t_class(a,F.anchor-1)==k)F.anchor=utf_step(a,F.anchor,-1);
  while(a[F.caret] && t_class(a,F.caret)==k)F.caret=utf_step(a,F.caret,1);
  ui_dirty();
}
static Key *f_writekey(void) {
  Key *k=F.written?f_key():f_edit();
  if (!k || !k->c || F.i<0 || F.i>=k->c->ns || k->c->s[F.i].kind!=S_TEXT) return 0;
  if(!cel_own(k))return 0;
  F.written=1,D.rev=++r_seq;
  return k;
}
static int f_replace(int a,int b,const char *insert,int len) {
  Shape *s=f_live();
  if(!s || F.live!=T_TEXT)return 0;
  if (s->font>=T_FACES && !font_index(s->font)) return toast("Import the original font or choose another to edit this text"),1;
  const char *t=t_str(s);
  int n=(int)strlen(t);
  a=CL(a,0,n),b=CL(b,a,n);
  int m=n-b+a+len;
  if (m>T_MAX) return toast("Text too long. Split it into smaller objects"),1;
  if(a==b && !len)return 1;
  char *u=malloc(m+1);
  if(!u)return toast("Not enough memory for text"),1;
  memcpy(u,t,a);
  if(len)memcpy(u+a,insert,len);
  memcpy(u+a+len,t+b,n-b+1);
  Key *k=f_writekey();
  if(!k)return free(u),1;
  s=k->c->s+F.i;
  R r=f_area(s,ID,0);
  t_splice(s,a,b,len),free(s->text),s->text=u,F.caret=F.anchor=a+len,t_bake(s);
  f_fitpaint(s,&s->fill),f_fitpaint(s,&s->line);
  f_show(k,join(r,f_area(s,ID,0))),ui_dirty();
  return 1;
}
static int f_puttext(const char *p,int len) {
  return f_replace(MIN(F.caret,F.anchor),MAX(F.caret,F.anchor),p,len);
}
static int f_typeflags(void) {
  Shape *s=F.live==T_TEXT?f_live():0;
  return s?t_flags(s,MIN(F.anchor,F.caret)):A.type.flags;
}
static void f_typetoggle(int bit) {
  int old=f_typeflags(),mask=bit&(TF_CAPS|TF_SMALL)?TF_CAPS|TF_SMALL:bit&(TF_SUB|TF_SUP)?TF_SUB|TF_SUP:bit;
  A.type.flags=(old&~mask)|((old^bit)&bit),F.co=0;
  u_restyle(FS_TYPE|(mask<<16));
}
static int f_textkey(Shape *s,int k,int mods) {
  const char *a=t_str(s);
  int n=(int)strlen(a),c=F.caret=CL(F.caret,0,n),ctrl=mods&MOD_CTRL,shift=mods&MOD_SHIFT;
  F.anchor=CL(F.anchor,0,n);
  int lo=MIN(c,F.anchor),hi=MAX(c,F.anchor);
  if (k==K_ESC || k==K_TAB || (ctrl && k==K_ENTER)) return f_finish(),1;
  if(ctrl && !shift && (k=='b'||k=='i'||k=='u'))return f_typetoggle(k=='b'?TF_BOLD:k=='i'?TF_ITALIC:TF_UNDER),1;
  if (ctrl && k=='a') return F.anchor=0,F.caret=n,ui_dirty(),1;
  if (ctrl && (k=='c'||k=='x')) {
    if(copy_text && lo!=hi) {
      char *copy=t_copy(a+lo,hi-lo);
      if (copy) {
        copy_text(copy),free(copy);
        if(k=='x') f_replace(lo,hi,0,0);
      }
    }
    return 1;
  }
  if (ctrl && k=='v') { if(paste_text)paste_text();return 1; }
  if (k>=K_LEFT && k<=K_END) {
    int right=k==K_RIGHT;
    if (k==K_HOME || k==K_END) {
      if (ctrl)c=k==K_HOME?0:n;
      else if(k==K_HOME)while(c && a[c-1]!='\n')c--;
      else while(a[c] && a[c]!='\n')c++;
    } else if (k==K_UP || k==K_DOWN) {
      c=t_vertical(s,c,k==K_DOWN);
    } else if (!shift && lo!=hi)c=right?hi:lo;
    else if (ctrl || (mods&MOD_ALT)) c=t_word(a,c,right);
    else c=utf_step(a,c,right?1:-1);
    F.caret=c;
    if(!shift)F.anchor=c;
    return ui_dirty(),1;
  }
  if (k==K_BACK || k==K_DEL) {
    if (lo==hi) {
      if(k==K_BACK) lo=ctrl || (mods&MOD_ALT)?t_word(a,c,0):utf_step(a,c,-1);
      else hi=ctrl || (mods&MOD_ALT)?t_word(a,c,1):utf_step(a,c,1);
    }
    return f_replace(lo,hi,0,0);
  }
  if (ctrl)return 0;
  int ch=k==K_ENTER || k==-10 || k==-13?'\n':k<=-32?-k:k>=32 && k<127?k:0;
  if (!ch)return 0;
  char u[4];int z=utf_write(u,ch);
  return f_puttext(u,z);
}
static int vec_text(int c) { return c > 0 && c <= 0x10ffff ? vec_key(-c,0) : 0; }
static int vec_key(int k, int mods) {
  Shape *s=f_live();Key *key=f_key();
  if(s && F.live==T_TEXT)return f_textkey(s,k,mods);
  if (k == K_ESC || k == K_ENTER) {
    if (F.down && F.pushed) { vec_cancel(); return 1; }
    if (F.live) { f_finish(); return 1; }
    if (k == K_ENTER || !vec_sel()) return 0;
    f_desel(); return 1;
  }
  Cel *c = f_cel(); if (!c || f_ras_layer() || empty(f_selarea(c))) return 0;
  if (k == K_DEL || k == K_BACK) {
    if (!(key = f_edit())) return 1;
    R a = f_selarea(key->c); c = key->c; F.live = 0;
    if (F.node >= 0 && F.i < c->ns && F.node < c->s[F.i].nn && c->s[F.i].nn > 2) f_delnode(c->s + F.i, F.node); else for (int i = c->ns - 1; i >= 0; i--) if (c->s[i].sel) f_del(c, i);
    F.node = -1, f_touch(c, a), ui_dirty(); return 1;
  }
  if (k < K_LEFT || k > K_DOWN || mods & (MOD_CTRL | MOD_ALT) || !(key = f_again(1))) return 0;
  float d = mods & MOD_SHIFT ? 10 : 1; M t = {1, 0, 0, 1, k == K_LEFT ? -d : k == K_RIGHT ? d : 0, k == K_UP ? -d : k == K_DOWN ? d : 0}; R a = f_selarea(key->c);
  FR(i, key->c->ns) if (key->c->s[i].sel) f_xf(key->c->s + i, key->c->s + i, t);
  f_touch(key->c, join(a, f_selarea(key->c))), ui_dirty(); return 1;
}
static void f_oline(const Shape *s, M m) { f_flat(s, m, 0); FR(i, f_fl.n - 1) if (!f_fl.p[i + 1].brk) ov_line((V){f_fl.p[i].x, f_fl.p[i].y}, (V){f_fl.p[i + 1].x, f_fl.p[i + 1].y}, 2); }
static void f_obox(Box b, M m, float pad, int style) { V q[4]; FR(i, 4) q[i] = f_hat(b, m, i * 2, pad); FR(i, 4) ov_line(q[i], q[(i + 1) & 3], style); }
static void vec_overlay(void) {
  if (F.live && (A.tool != F.live || D.cur != F.cur || D.lay != F.lay || D.f != F.f)) f_finish();
  if (A.play || D.lay >= CS.nl) return;
  Cel *c = f_view(); M m = F.km; Shape *s = f_live(); float pad = f_tol() * f_scale(m); int t = A.tool;
  if(LY.pedit && c)FR(i,c->ns)if(c->s+i!=s && (!c->s[i].sel || (t!=T_ARROW && t!=T_SUBSEL)))f_oline(c->s+i,m);
  if (F.mode == G_MARQ) f_obox(f_ext(f_ext(f_nil, F.p0), F.p), m, 0, 1);
  if (F.mode == G_ERASE) { f_oline(&F.er, m); return; }
  if (t == T_PEN && s && s->nn) {
    Node *n = s->n + s->nn - 1; V a = app(m, (V){n->x, n->y}); f_oline(s, m); FR(i, s->nn) ov_handle(app(m, (V){s->n[i].x, s->n[i].y}), i == s->nn - 1 ? 3 : 0);
    FR(h, 2) { V e = app(m, (V){n->x + (h ? n->ox : n->ix), n->y + (h ? n->oy : n->iy)}); if (f_dist(a, e) > 0) ov_line(a, e, 0), ov_handle(e, 1); }
    if (!F.down) { V q[4] = {{n->x, n->y}, {n->x + n->ox, n->y + n->oy}, F.p, F.p}; FR(i, 16) ov_line(app(m, f_bez(q, i / 16.f)), app(m, f_bez(q, (i + 1) / 16.f)), 0); }
  }
  if (t==T_TEXT && s) {
    M g=mul(m,s->m);
    if (F.caret!=F.anchor)t_mark(s,g,MIN(F.caret,F.anchor),MAX(F.caret,F.anchor));
    float w=0;V e=f_text(s,g,F.caret,&w);
    float h=s->size*t_sy(s)*t_caretscale;
    M caret=mul(g,t_frame(s,e.x));
    ov_line(app(caret,(V){0,e.y-h*.85f}),app(caret,(V){0,e.y+h*.25f}),3);
    f_obox(f_box(s,inv(s->m),0,1),g,pad*.5f,2);
  }
  if (!c || (LY.kind != L_VECTOR && !LY.pedit)) return;
  if (t == T_ARROW || t == T_TEXT) FR(i, c->ns) if (c->s[i].sel && c->s[i].kind == S_PATH) f_oline(c->s + i, m);
  Box b; M bm; if (t == T_ARROW && f_selbox(c, &b, &bm)) {
    if (F.mode >= G_MOVE && F.mode <= G_SKEW && F.pushed) b = F.box, bm = mul(F.T, F.bm);
    bm = mul(m, bm), f_obox(b, bm, pad, 2); FR(i, 9) ov_handle(f_hat(b, bm, i, pad), i == 8 ? 2 : 0);
  }
  if (t == T_SUBSEL) FR(i, c->ns) if (c->s[i].sel) {
    if (c->s[i].kind != S_PATH) { f_obox(f_box(c->s + i, inv(c->s[i].m), 0, 1), mul(m, c->s[i].m), 0, 2); continue; }
    f_oline(c->s + i, m);
    FR(j, c->s[i].nn) {
      Node *n = c->s[i].n + j; V a = app(m, (V){n->x, n->y}); int on = i == F.i && j == F.node; ov_handle(a, on ? 3 : 0);
      if (on) FR(h, 2) { V e = {h ? n->ox : n->ix, h ? n->oy : n->iy}; if (e.x || e.y) e = app(m, (V){n->x + e.x, n->y + e.y}), ov_line(a, e, 0), ov_handle(e, 1); }
    }
  }
  if(t==T_WIDTH)FR(i,c->ns)if(c->s[i].sel&&c->s[i].kind==S_PATH) {
    Shape *s=c->s+i;f_oline(s,m);
    FR(j,s->nn) {
      Node *n=s->n+j;V p={n->x,n->y};int on=i==F.i&&j==F.node;
      if(on) {
        V e=F.mode==G_WIDTH?(V){F.bm.a,F.bm.b}:f_width_normal(s,j);
        float w=s->width*n->w*.5f;
        V a=app(m,f_add(p,e,w)),b=app(m,f_add(p,e,-w));
        ov_line(a,b,0),ov_handle(a,1),ov_handle(b,1);
      }
      ov_handle(app(m,p),on?3:0);
    }
  }
  if (t == T_GRAD) FR(i, c->ns) if (c->s[i].sel && f_gpaint(c->s + i)) {
    Paint *g = f_gpaint(c->s + i); int rad = g->kind == P_RADIAL; M gm = mul(m, f_gm(c->s + i, g));
    if (rad) FR(k, 48) { float u = k * .1308997f, w = u + .1308997f; ov_line(app(gm, (V){cosf(u), sinf(u)}), app(gm, (V){cosf(w), sinf(w)}), 2); } else FR(k, 2) ov_line(app(gm, (V){(float)k, -.5f}), app(gm, (V){(float)k, .5f}), 2);
    FR(h, 4) { V p = app(gm, (V){f_ghand[rad][h][0], f_ghand[rad][h][1]}); if (h) ov_line(app(gm, (V){f_ghand[rad][0][0], f_ghand[rad][0][1]}), p, 0); ov_handle(p, h == 0 ? 1 : h == 2 ? 2 : 0); }
  }
}

static Shape *vec_sel(void) {
  Cel *c = f_cel(); if (!c || f_ras_layer()) return 0;
  FR(i,c->ns)if(c->s[i].sel){Key *k=f_key();Cel *d=k?cel_own(k):0;return d && i<d->ns?d->s+i:0;}
  return 0;
}
static Key *f_selkey(void) { Cel *c = f_cel(); if (!c || f_ras_layer() || empty(f_selarea(c))) return 0; f_finish(); return f_edit(); }
static void f_setpaint(Shape *s,Paint *to,Paint p) {
  int kind=to->kind;
  M g=to->g;
  *to=p;
  if(kind==p.kind)to->g=g;
  else f_fitpaint(s,to);
}
static void f_style(Shape *s,int how) {
  if(s->kind==S_TEXT) {
    if(how&FS_INK)f_setpaint(s,&s->fill,f_ink());
    if(how&FS_FILL)f_setpaint(s,&s->line,A.outline?A.fill:(Paint){0});
    if(how&FS_EDGE)s->width=A.edge;
    if(how&FS_SIZE)s->size=A.tsize;
    if(how&FS_FONT)s->font=A.font;
    if(how&FS_SPACE)s->track=A.track;
    if(how&FS_LEAD)s->leading=A.leading;
    if(how&FS_ALIGN)s->align=A.align;
    if(how&FS_TYPE) {
      int mask=(how>>16)&255;
      if(!mask || (how&FS_TYPERESET)) {
        int flags=s->type.flags;
        s->type=A.type,s->type.flags=flags;
      }
      if(mask) {
        int live=F.live==T_TEXT && s==f_live();
        t_format(s,live?MIN(F.caret,F.anchor):0,live?MAX(F.caret,F.anchor):0,mask,A.type.flags);
      }
    }
    if((how&(FS_FONT|FS_SPACE|FS_ALIGN|FS_LEAD|FS_TYPE)) || ((how&FS_SIZE) && s->curve))t_bake(s);
    if(how&(FS_FONT|FS_SPACE|FS_ALIGN|FS_LEAD|FS_SIZE|FS_TYPE))f_fitpaint(s,&s->fill),f_fitpaint(s,&s->line);
  } else if(s->kind==S_PATH) {
    if(how&FS_INK)f_setpaint(s,&s->line,A.line);
    if(how&FS_FILL)f_setpaint(s,&s->fill,A.fill);
    if(how&FS_WIDTH)s->width=A.width;
    if(how&FS_STROKE)s->stroke=A.stroke;
  }
}
static void vec_style(int how) {
  Key *k=vec_sel() && !f_locked()?f_again(2):0;if(!k)return;
  R a=f_selarea(k->c);
  FR(i,k->c->ns)if(k->c->s[i].sel)f_style(k->c->s+i,how);
  f_touch(k->c,join(a,f_selarea(k->c)));
}
static int f_haspens(int varied) {
  Cel *c=f_cel();
  FR(i,c?c->ns:0) {
    Shape *s=c->s+i;
    if (s->sel && s->kind==S_PATH && s->line.kind && s->width>0 && (!varied || f_nonuniform(s)))return 1;
  }
  return 0;
}
static void vec_inkpath(int reset) {
  if(!f_haspens(reset))return;
  Key *k=f_selkey();if(!k)return;
  Cel *c=k->c;
  R dirty=f_selarea(c);
  for(int i=c->ns;i--;) {
    Shape *s=c->s+i;
    if(!s->sel || s->kind!=S_PATH || !s->line.kind || s->width<=0)continue;
    if(reset) { s->stroke.profile=0;FR(j,s->nn)s->n[j].w=1;continue; }
    Shape ring;
    if(!f_expand(s,&ring)) {r_rollback(),toast("Stroke is too complex to outline");return;}
    if(!ring.nn){free(ring.n);continue;}
    pb_even(&ring);
    if(s->fill.kind) {if(!f_put(c,i+1,ring)){r_rollback();return;}c->s[i].line=(Paint){0};}
    else free(s->n),*s=ring;
  }
  F.node=-1,f_touch(c,join(dirty,f_selarea(c)));
}
static void vec_order(int d) {
  Key *k = f_selkey(); if (!k) return;
  Shape *s = k->c->s; int n = k->c->ns;
  FR(rep, abs(d) > 1 ? n : 1) FR(j, n - 1) { int up = d > 0, i = up ? n - 2 - j : j; if (s[i + !up].sel && !s[i + up].sel) { Shape t = s[i]; s[i] = s[i + 1], s[i + 1] = t; } }
  f_touch(k->c, f_selarea(k->c));
}
static void vec_copy(int cut) {
  Cel *c = f_cel(); if (!vec_sel()) return;
  c=f_cel();if(!c)return;
  int n=0;FR(i,c->ns)n+=!!c->s[i].sel;
  Shape *a=0;if(!n || !resize_array(&a,n,sizeof *a))return;
  n=0;
  FR(i,c->ns)if(c->s[i].sel) {
    Shape *s=c->s+i; a[n]=f_dup(s);
    if(a[n].nn!=s->nn || (*t_str(s) && !a[n].text)) {
      for(;n>=0;n--)shape_free(a+n);
      free(a);return;
    }
    n++;
  }
  while(F.nclip)shape_free(F.clip+--F.nclip);
  free(F.clip),F.clip=a,F.nclip=n;
  if (cut) F.node = -1, vec_key(K_DEL, 0);
}
static int f_uses(int s, int target) { if (s == target) return 1; FR(i, D.s[s].nl) FR(j, D.s[s].l[i].nk) { Cel *c = D.s[s].l[i].k[j].c; FR(n, c ? c->ns : 0) if (c->s[n].kind == S_SYM && f_uses(c->s[n].sym, target)) return 1; } return 0; }
static void vec_paste(void) {
  if (!F.nclip || f_locked()) return;
  if (f_ras_layer()) { toast("Pick a vector layer to paste shapes"); return; }
  f_finish(), f_desel(); Key *k = f_edit(); if (!k) return;
  FR(i, F.nclip) {
    Shape *s = F.clip + i; if(LY.pedit && s->kind!=S_PATH)continue; f_xf(s, s, (M){1, 0, 0, 1, 10, 10});
    if (s->kind == S_SYM && (s->sym <= 0 || s->sym >= D.ns || (D.cur && f_uses(s->sym, D.cur)))) continue;
    Shape d=f_dup(s);
    if(d.nn!=s->nn || (*t_str(s) && !d.text)){shape_free(&d),r_rollback();return;}
    d.sel=1;if(!f_put(k->c,k->c->ns,d)){r_rollback();return;}
  }
  f_touch(k->c, f_selarea(k->c));
}
static void vec_selall(int on) { Cel *c = f_cel(); f_desel(); if (c && !f_ras_layer()) FR(i, c->ns) c->s[i].sel = !!on; }
static void f_reshape(float tol, int straight) {
  Key *k = f_selkey(); if (!k) return;
  R a = f_selarea(k->c); V c[4];
  FR(i, k->c->ns) if (k->c->s[i].sel && k->c->s[i].kind == S_PATH) {
    Shape *s = k->c->s + i; f_refit(s, tol);
    FR(j, straight ? s->nn : 0) { int e = f_next(s, j); if (e < 0) continue; f_ctl(s, j, e, c); V d = f_unit(c[0], c[3]); float l = f_dist(c[0], c[3]), off = 0; FR(n, 2) off = MAX(off, fabsf((c[n + 1].x - c[0].x) * d.y - (c[n + 1].y - c[0].y) * d.x)); if (off < l * .22f) s->n[j].ox = s->n[j].oy = s->n[e].ix = s->n[e].iy = 0; }
    if (!straight) FR(j, s->nn) { Node *n = s->n + j; float p = hypotf(n->ix, n->iy), q = hypotf(n->ox, n->oy); V u = f_unit((V){n->ix, n->iy}, (V){n->ox, n->oy}); if (p > 0 && q > 0 && n->ix * n->ox + n->iy * n->oy < 0) n->ix = -u.x * p, n->iy = -u.y * p, n->ox = u.x * q, n->oy = u.y * q; }
  }
  f_touch(k->c, join(a, f_selarea(k->c)));
}
static void vec_smooth(void) { f_reshape(2, 0); }
static void vec_straighten(void) { f_reshape(1.5f, 1); }
static float f_center(const Shape *s, int x) { V c = f_mid(f_box(s, ID, f_el, 1)); return x ? c.x : c.y; }
static void vec_align(int how) {
  Key *k = f_selkey(); if (!k) return;
  Cel *c = k->c; Box all = f_nil, b; int n = 0, *ix = malloc(sizeof(int) * (c->ns + 1)); if(!ix)return; R a = f_selarea(c); FR(i, c->ns) if (c->s[i].sel) all = f_jbox(all, f_box(c->s + i, ID, 0, 1)), ix[n++] = i;
  if(!n){free(ix);return;}
  if (n == 1) all = (Box){{0, 0}, {D.w, D.h}};
  #define F_C(i) f_center(c->s + ix[i], how == 6)
  float lo = 0, hi = 0; if (how > 5) { FR(i, n) for (int j = i; j && F_C(j) < F_C(j - 1); j--) { int t = ix[j]; ix[j] = ix[j - 1], ix[j - 1] = t; } lo = F_C(0), hi = F_C(n - 1); }
  FR(i, n) {
    V d = {0, 0}; b = f_box(c->s + ix[i], ID, 0, 1); float q = how % 3 * .5f;
    if (how > 5) { float t = n > 1 ? lo + (hi - lo) * i / (n - 1) - F_C(i) : 0; if (how == 6) d.x = t; else d.y = t; } else if (how < 3) d.x = (all.a.x - b.a.x) * (1 - q) + (all.b.x - b.b.x) * q; else d.y = (all.a.y - b.a.y) * (1 - q) + (all.b.y - b.b.y) * q;
    f_xf(c->s + ix[i], c->s + ix[i], (M){1, 0, 0, 1, d.x, d.y});
  }
  free(ix), f_touch(c, join(a, f_selarea(c)));
}
enum {F_UNION,F_PUNCH,F_INTERSECT,F_XOR,F_JOIN,F_COMPOUND,F_SEPARATE,F_REVERSE,F_CLOSE,F_OPEN,F_WIND};
static int f_pathsel(const Shape *s) { return s->sel && s->kind==S_PATH && s->nn; }
static int f_pathstate(int op) {
  Cel *c=f_cel();
  int n=0,cl=0;
  FR(i,c?c->ns:0) {
    Shape *s=c->s+i;
    if(!f_pathsel(s))continue;
    if(op==F_WIND)return 1+!!s->nonzero;
    if(op==F_REVERSE || (op==F_OPEN && s->closed) || (op==F_CLOSE && !s->closed) ||
       (op==F_SEPARATE && f_end(s,0)<s->nn))return 1;
    if(op==F_JOIN && (s->closed || f_end(s,0)<s->nn || s->nn<2))return 0;
    if(op==F_COMPOUND && n && cl!=s->closed)return 0;
    n++,cl=s->closed;
  }
  return op==F_JOIN?n==2:op<=F_COMPOUND && n>=(op?2:1);
}
static void f_joinpaths(Shape *s,Shape *q) {
  int rev=0;
  float best=1e30f;
  FR(i,4) {
    Node a=s->n[i&1?0:s->nn-1],b=q->n[i&2?q->nn-1:0];
    float d=hypotf(a.x-b.x,a.y-b.y);
    if(d<best)best=d,rev=i;
  }
  if(rev&1)f_rev(s);
  if(rev&2)f_rev(q);
  Node *a=s->n+s->nn-1,*b=q->n;
  int weld=best<.001f;
  if(weld)a->ox=b->ox,a->oy=b->oy,a->w=(a->w+b->w)*.5f;
  else a->ox=a->oy=b->ix=b->iy=0,b->brk=0;
  memcpy(a+1,b+weld,(q->nn-weld)*sizeof *a),s->nn+=q->nn-weld;
}
static int f_separate(Cel *c) {
  int n=c->ns;
  FR(i,c->ns)if(f_pathsel(c->s+i)) {
    Shape *s=c->s+i;
    for(int j=1;j<s->nn;j++)if(s->n[j].brk && ++n>65535)return 0;
  }
  Shape *v=malloc(n*sizeof *v);
  if(!v)return 0;
  n=0;
  FR(i,c->ns) {
    Shape *s=c->s+i;
    if(!f_pathsel(s) || f_end(s,0)==s->nn){v[n++]=*s;continue;}
    for(int a=0,b;a<s->nn;a=b) {
      b=f_end(s,a);
      Shape t=*s;
      t.nn=b-a,t.n=r_dup(s->n+a,t.nn*sizeof(Node));
      if(!t.n) {
        int k=0;
        FR(j,i) {
          Shape *q=c->s+j;
          if(!f_pathsel(q) || f_end(q,0)==q->nn){k++;continue;}
          for(int at=0;at<q->nn;at=f_end(q,at))free(v[k++].n);
        }
        while(k<n)free(v[k++].n);
        return free(v),0;
      }
      t.n->brk=1,v[n++]=t;
    }
  }
  FR(i,c->ns)if(f_pathsel(c->s+i) && f_end(c->s+i,0)!=c->s[i].nn)free(c->s[i].n);
  return free(c->s),c->s=v,c->ns=n,1;
}
static int f_mergepaths(Cel *c,int op) {
  int n=0,nn=0,at=-1;
  FR(i,c->ns)if(f_pathsel(c->s+i)) {
    if(!n)at=i;
    n++;
    if(c->s[i].nn>(1<<21)-nn)return 0;
    nn+=c->s[i].nn;
  }
  if(!n || (op==F_JOIN && n!=2))return 0;
  Shape o=c->s[at];
  o.n=0,o.nn=0,o.nonzero=0;
  if(op<=F_XOR) {
    Shape *v=malloc(n*sizeof *v);
    if(!v)return 0;
    n=0;
    FR(i,c->ns)if(f_pathsel(c->s+i))v[n++]=c->s[i];
    if(!o.fill.kind)o.fill=o.line,o.line.kind=P_NONE;
    f_combine(&o,v,n,op),free(v);
    if(!o.nn)return free(o.n),0;
  } else {
    o.n=malloc(nn*sizeof(Node));if(!o.n)return 0;
    FR(i,c->ns)if(f_pathsel(c->s+i)) {
      Shape *s=c->s+i;
      if(op==F_JOIN && o.nn)f_joinpaths(&o,s);
      else memcpy(o.n+o.nn,s->n,s->nn*sizeof(Node)),o.n[o.nn].brk=1,o.nn+=s->nn;
    }
  }
  n=at;
  for(int i=at;i<c->ns;i++) {
    if(f_pathsel(c->s+i))shape_free(c->s+i);
    else c->s[n++]=c->s[i];
    if(i==at)c->s[n++]=o;
  }
  return c->ns=n,1;
}
static void vec_path(int op) {
  int state=f_pathstate(op);if(!state)return;
  Key *k=f_selkey();if(!k)return;
  Cel *c=k->c;
  R a=f_selarea(c);
  if(op<=F_SEPARATE) {
    if(!(op==F_SEPARATE?f_separate(c):f_mergepaths(c,op))) {
      r_rollback(),toast(op<=F_XOR?"No resulting area":"Too many paths");
      return;
    }
  } else FR(i,c->ns)if(f_pathsel(c->s+i)) {
    Shape *s=c->s+i;
    if(op==F_REVERSE)f_rev(s);
    else if(op==F_WIND)s->nonzero=state==1;
    else s->closed=op==F_CLOSE;
  }
  F.node=-1,f_touch(c,join(a,f_selarea(c)));
}

static int f_newsym(const char *name, int kind, Cel *c) {
  if(!c || !io_ok())return -1;
  Layer l={.name="Layer 1",.kind=(u8)kind,.op=255,.vis=1,.nk=1,.k=malloc(sizeof(Key))};
  Sym s={.nl=1,.nf=1,.l=malloc(sizeof(Layer))};
  snprintf(s.name,sizeof s.name,name,D.ns);
  if(!l.k || !s.l || !GROW(D.s,D.ns))return free(l.k),free(s.l),-1;
  *l.k=(Key){.c=c,.m=ID,.alpha=1},*s.l=l,D.s[D.ns]=s;
  return D.ns++;
}
static Shape f_inst(int sym, M m) { Shape s = f_shape(S_SYM); s.sym = sym, s.m = m, s.fill.kind = s.line.kind = P_NONE, s.sel = 1; return s; }
static int f_swapcel(Key *k,Cel *c) {
  if(!k || !c)return cel_free(c),0;
  return cel_free(k->c),k->c=c,1;
}
static int f_symbolise(Layer *l,Key *k,const char *name) {
  Cel *c=k->c,*d=cel_new();
  if(!d || !f_put(d,0,f_inst(D.ns,ID)) || f_newsym(name,l->kind,c)<0)return cel_free(d),0;
  FR(i,c->ns)c->s[i].sel=0;
  return k->c=d,1;
}
static void f_convert(const char *name) {
  if(LY.pedit)return toast("Finish editing the vector mask first");
  if (f_locked()) return;
  f_finish(); Key *k = f_edit(); if (!k) return;
  Cel *c = k->c; int at = 0;
  if (f_ras_layer()) {
    Layer *l=&LY;Cel **o=malloc(sizeof *o*l->nk);if(!o)return;
    FR(i,l->nk)o[i]=l->k[i].c;
    FR(i,l->nk) {
      int j=0;while(o[j]!=o[i])j++;
      int ok=!o[i] || f_celbox(o[i],ID,0,0).a.x>1e8f?f_swapcel(l->k+i,cel_new()):
        j<i?f_swapcel(l->k+i,cel_ref(l->k[j].c)):f_symbolise(l,l->k+i,name);
      if(!ok){free(o),r_rollback();return;}
    }
    l->kind=L_VECTOR;FR(i,l->nk)vec_cache(l->k[i].c);
    free(o),dirty_all();return;
  }
  if(!c->ns){toast("Nothing to convert");return;}
  if(empty(f_selarea(c))) {if(!f_symbolise(&LY,k,name))return;}
  else {
    int count=0;FR(i,c->ns)count+=!!c->s[i].sel;
    Cel *n=cel_new();
    if(!n || !resize_array(&n->s,count,sizeof(Shape))){cel_free(n);return;}
    int id=f_newsym(name,L_VECTOR,n);
    if(id<0){cel_free(n);return;}
    int keep=0;
    FR(i,c->ns) {
      Shape q=c->s[i];
      if(q.sel)at=keep,q.sel=0,n->s[n->ns++]=q;
      else c->s[keep++]=q;
    }
    memmove(c->s+at+1,c->s+at,(keep-at)*sizeof(Shape));
    c->ns=keep+1,c->s[at]=f_inst(id,ID),vec_cache(n);
  }
  vec_cache(k->c), dirty_all();
}
static void sym_convert(void) { f_convert("Symbol %d"); }
static void vec_group(void) { if (vec_sel()) f_convert("Group %d"); }
static void vec_break(void) {
  Key *k = f_selkey(); if (!k) return;
  Cel *c = k->c; R a = f_selarea(c);
  for (int i = c->ns - 1; i >= 0; i--) if (c->s[i].sel && c->s[i].kind != S_PATH) {
    Shape s = c->s[i]; int at = i; if (s.kind == S_SYM && D.s[s.sym].nl == 1 && D.s[s.sym].l->kind == L_RASTER) { toast("A bitmap cannot be broken apart"); continue; }
    if(s.kind==S_TEXT && (s.nn || s.line.kind || s.type.flags || *s.runs || s.curve)) {
      Shape g=f_typepath(&s,0);
      if(!g.nn){free(g.n);continue;}
      if(s.line.kind) {
        Shape edge=f_typepath(&s,1);
        if(!edge.nn){free(g.n),free(edge.n);continue;}
        if(!f_put(c,i+1,g)){free(edge.n),r_rollback();return;}
        c->s[i]=edge;
      } else c->s[i]=g;
      shape_free(&s);
      continue;
    }
    c->s[i].text=0,f_del(c,i);
    if (s.kind==S_TEXT) {
      float y=0;
      for (int j=0;;) {
        int n=t_line(&s,j,0);
        if (n<0) break;
        FR(k,n) {
          f_fl.n=0,t_letter(&s,s.m,k,y);
          if(!f_fl.n) continue;
          Shape g=f_shape(S_PATH);
          g.line=s.fill,g.line.g=mul(s.m,s.fill.g),g.fill.kind=P_NONE,g.width=s.size*t_width(&s)*f_scale(s.m),g.alpha=s.alpha,g.sel=1,g.stroke=(LineStyle){0};
          if(!resize_array(&g.n,f_fl.n,sizeof(Node))){free(s.text),r_rollback();return;}
          g.nn=f_fl.n;
          FR(h,g.nn)g.n[h]=(Node){f_fl.p[h].x,f_fl.p[h].y,0,0,0,0,f_fl.p[h].w,f_fl.p[h].brk};
          if(!f_put(c,at++,g)){free(s.text),r_rollback();return;}
        }
        j=t_ch[n].pos;if(!t_str(&s)[j])break;
        j++,y+=t_step(&s);
      }
      free(s.text);
    } else FR(j, D.s[s.sym].nl) {
      Layer *l = D.s[s.sym].l + j; Cel *e; M m; float al; if (!l->vis || l->kind == L_FOLDER || !key_eval(l, (float)f_frame(&s, 0), &e, &m, &al)) continue;
      m = mul(s.m, m), al *= s.alpha * l->op / 255; if(l->kind==L_RASTER) {
        Cel *q=cel_ref(e);int id=f_newsym("Bitmap %d",L_RASTER,q);
        if(id<0){cel_free(q),r_rollback();return;}
        Shape g=f_inst(id,m);g.alpha=al;
        if(!f_put(c,at++,g)){r_rollback();return;}
        continue;
      }
      FR(n,e->ns) {
        Shape g=f_dup(e->s+n);
        if(g.nn!=e->s[n].nn || (*t_str(e->s+n) && !g.text)){shape_free(&g),r_rollback();return;}
        f_xf(&g,e->s+n,m),g.alpha*=al,g.sel=1;
        if(g.kind==S_PATH)f_line_scale(&g,f_scale(m));
        if(!f_put(c,at++,g)){r_rollback();return;}
      }
    }
  }
  f_touch(c, join(a, f_selarea(c)));
}
static void sym_edit(int s) {
  if (s < 0 || s >= D.ns || s == D.cur) return;
  f_finish(), f_desel(), tl_play(0); if (!D.cur) F.back[0] = D.lay, F.back[1] = D.f;
  D.cur = s, D.lay = s ? CS.nl - 1 : CL(F.back[0], 0, CS.nl - 1), D.f = s ? 0 : F.back[1], dirty_all(), ui_dirty();
}
static void sym_place(int s, float x, float y) {
  if(D.lay<CS.nl && LY.pedit)return toast("Finish editing the vector mask first");
  if (s < 1 || s >= D.ns) return;
  if (D.cur && f_uses(s, D.cur)) { toast("A symbol cannot contain itself"); return; }
  f_finish(), f_desel(); Key *k;
  if(D.lay<CS.nl && LY.kind==L_VECTOR)k=f_edit();
  else {
    int n=CS.nl;
    undo_push(),r_insert(n?D.lay+1:0,r_layer(L_VECTOR,n?LY.depth:0));
    if(CS.nl==n || !(k=f_key()) || !cel_own(k)){r_rollback();return;}
  }
  if (!k) return;
  V c = f_mid(f_symbox(s, 0, 1)), v = app(inv(k->m), (V){x, y}); if (fabsf(c.x) > 1e6f) c = (V){0, 0};
  if(f_put(k->c,k->c->ns,f_inst(s,(M){1,0,0,1,v.x-c.x,v.y-c.y})))f_touch(k->c,f_selarea(k->c)),ui_dirty();
  else r_rollback();
}
static void sym_del(int s) {
  if (s < 1 || s >= D.ns) return;
  sym_edit(D.cur == s ? 0 : D.cur), f_finish(), undo_push();
  FR(i, D.ns) if (i != s) FR(j, D.s[i].nl) FR(n, D.s[i].l[j].nk) {
    Key *k = D.s[i].l[j].k + n; int hit = 0; FR(q, k->c ? k->c->ns : 0) hit |= k->c->s[q].kind == S_SYM && k->c->s[q].sym >= s; if (!hit) continue;
    Cel *c = cel_own(k); for (int q = c->ns - 1; q >= 0; q--) if (c->s[q].kind == S_SYM) { if (c->s[q].sym == s) f_del(c, q); else c->s[q].sym -= c->s[q].sym > s; }
    if (!c->ns) vec_cache(c);
  }
  FR(i, F.nclip) { Shape *q = F.clip + i; if (q->kind == S_SYM) q->sym = q->sym == s ? 0 : q->sym - (q->sym > s); }
  Sym *d = D.s + s; FR(j, d->nl) r_lfree(d->l + j);
  free(d->l), memmove(d, d + 1, sizeof(Sym) * (--D.ns - s)); D.cur -= D.cur > s; A.sym = MIN(A.sym, D.ns - 1), f_gen++, dirty_all(), ui_dirty();
  FR(i, D.ns) FR(j, D.s[i].nl) FR(n, D.s[i].l[j].nk) if (D.s[i].l[j].k[n].c && D.s[i].l[j].k[n].c->ns) vec_cache(D.s[i].l[j].k[n].c);
}

typedef struct { int a,b,layer; u32 rev; Layer *layers; } TLRange;
static TLRange tl_sel;
static int tl_selected(void) {
  if (tl_sel.layers && (tl_sel.layers!=CS.l || tl_sel.rev!=D.rev || tl_sel.layer!=D.lay ||
      D.f<MIN(tl_sel.a,tl_sel.b) || D.f>MAX(tl_sel.a,tl_sel.b) || MAX(tl_sel.a,tl_sel.b)>=CS.nf)) tl_sel.layers=0;
  return tl_sel.layers && tl_sel.a!=tl_sel.b;
}
static void tl_mark(int a,int b) { tl_sel=(TLRange){a,b,D.lay,D.rev,a==b?0:CS.l}; }
static int tl_first(void) { return tl_selected()?MIN(tl_sel.a,tl_sel.b):D.f; }
static int tl_last(void) { return tl_selected()?MAX(tl_sel.a,tl_sel.b):D.f; }
static int tl_left(Layer *l,int f) { Key *k=key_at(l,f-1); return k?(int)(k-l->k)+1:0; }
static void tl_seek(int dir) {
  if (A.play) tl_play(0);
  Layer *l=&LY;
  int i=dir>0?tl_left(l,D.f+1):tl_left(l,D.f)-1;
  tl_sel.layers=0;
  tl_goto(i<0?0:i>=l->nk?CS.nf-1:l->k[i].f);
}
static int tl_ready(void) {
  f_finish();
  if (D.lay<CS.nl && LY.pedit) return toast("Finish editing the vector mask first"),0;
  return !f_locked();
}
static int f_tl(void) {
  if (!tl_ready()) return 0;
  ras_commit();
  u32 rev=D.rev;
  undo_push();
  if (D.rev==rev) return toast("Not enough memory to edit"),0;
  dirty_all(),ui_dirty();
  return 1;
}
static void tl_resize(int count,int at) {
  int n=CS.nf;
  if (count!=n) {
    CS.nf=count;
    if (!D.cur) timeline_splice(at,count-n);
  }
}
static int tl_split(Layer *l,int f);
static void tl_extend(int at) {
  FR(i,LY.nk) {
    Key *k=LY.k+i;
    if (k->f>=at) k->f++;
    if (k->act==ACT_GOTO && k->arg>=at) k->arg++;
  }
  tl_resize(CS.nf+1,at);
}
static void f_newkey(int blank) {
  if (!tl_ready()) return;
  Key *k=f_key();
  int f=D.f+(k && k->f==D.f),shift=k && k+1<LY.k+LY.nk && k[1].f==f;
  if (f>=1000000 || (shift && CS.nf>=1000000)) return toast("Timeline limit reached");
  Doc back;
  if (!r_start(&back)) return;
  if (shift || f>=CS.nf) tl_extend(f);
  if (!(blank?f_insert(&LY,f,1)!=0:tl_split(&LY,f))) io_limit();
  if (r_finish(back)) tl_goto(f);
}
static void tl_key(void) { f_newkey(0); }
static void tl_blank(void) { f_newkey(1); }
static void tl_insert(void) {
  if (CS.nf>=1000000) return toast("Timeline limit reached");
  if (f_tl()) tl_extend(D.f+1);
}
static void f_rmkey(Layer *l, int i) { if (l->k[i].c) cel_free(l->k[i].c); memmove(l->k + i, l->k + i + 1, sizeof(Key) * (--l->nk - i)); }
static void tl_remove(void) {
  if (CS.nf<=1 || D.f>=CS.nf || !f_tl()) return;
  Key *k = f_key(); int i = k ? (int)(k - LY.k) : -1, end = 1; if (k && k->f == D.f && LY.nk > 1 && (i + 1 < LY.nk ? LY.k[i + 1].f : CS.nf) == D.f + 1) f_rmkey(&LY, i);
  FR(j,LY.nk) {
    Key *k=LY.k+j;
    if (k->f>D.f) k->f--;
    if (k->act==ACT_GOTO && k->arg>D.f) k->arg--;
  }
  FR(l, CS.nl) if (CS.l[l].nk) end = MAX(end, CS.l[l].k[CS.l[l].nk - 1].f + 1);
  tl_resize(MAX(end, CS.nf-1),D.f); if (D.f >= CS.nf) tl_goto(CS.nf - 1);
}
static void tl_clear(void) {
  Key *k = f_key(); if (!k || k->f != D.f || !f_tl()) return;
  k=f_key();
  if (k>LY.k) f_rmkey(&LY,(int)(k-LY.k));
  else if (f_swapcel(k,cel_new())) *k=(Key){.c=k->c,.m=ID,.alpha=1};
  else r_rollback();
}
typedef struct { Key *k; int n,len,kind,start; } TLClip;
static TLClip tl_clip;
static void tl_drop(TLClip *p) {
  FR(i,p->n) cel_free(p->k[i].c);
  free(p->k),*p=(TLClip){0};
}
static int tl_sample(Layer *l,int f,Key *p) {
  Key *s=key_at(l,f);
  if (!s || !s->c) *p=(Key){.f=f,.c=cel_new(),.m=ID,.alpha=1};
  else if (s->f==f) *p=*s,p->c=cel_ref(s->c);
  else {
    Cel *c;
    *p=(Key){.f=f,.tween=s->tween,.ease=s->ease};
    if (!key_eval(l,f,&c,&p->m,&p->alpha)) return 0;
    p->c=c==s->c && f_insts(c)<2 ? cel_ref(c):f_copy(c,f-s->f);
  }
  return p->c!=0;
}
static float tl_ease(const Key *k,int a,int b) {
  int n=k[1].f-k->f;
  return k->ease*(b-a)/MAX(.0001f,n+k->ease*(n-a-b+2*k->f));
}
static int tl_read(Layer *l,int a,int b,TLClip *p) {
  int i=tl_left(l,a+1),j=tl_left(l,b+1);
  *p=(TLClip){malloc(sizeof(Key)*(j-i+2)),0,b-a+1,l->kind,a};
  if (!p->k || !tl_sample(l,a,p->k)) return 0;
  p->n=1;
  for (;i<j;i++) {
    Key k=l->k[i];
    if (!(k.c=cel_ref(k.c))) return 0;
    p->k[p->n++]=k;
  }
  Key *last=p->k+p->n-1;
  if (last->tween && last->f<b && j<l->nk) {
    if (!tl_sample(l,b,last+1)) return 0;
    p->n++;
  }
  FR(z,p->n) {
    Key *k=p->k+z;
    if (z+1<p->n && k->tween) {
      Key *s=key_at(l,k->f);
      if (s && s+1<l->k+l->nk) k->ease=tl_ease(s,k->f,k[1].f);
    } else if (z+1==p->n && a!=b) k->tween=0,k->spin=0;
    k->f-=a;
  }
  return io_ok();
}
static int tl_reverse_clip(TLClip *p) {
  Key *q=malloc(sizeof(Key)*p->n*2u);
  if (!q) return 0;
  int n=0;
  for (int i=p->n-1;i>=0;i--) {
    Key k=p->k[i];
    int at=p->len-1-k.f,hold=i+1==p->n || !k.tween;
    k.f=hold && i+1<p->n?p->len-p->k[i+1].f:hold?0:at;
    k.tween=k.spin=0;
    if (k.act==ACT_GOTO && k.arg>=p->start && k.arg<p->start+p->len) k.arg=p->start*2+p->len-1-k.arg;
    if (k.f!=at && (k.act || (i && p->k[i-1].tween))) {
      q[n]=k,q[n++].act=0,k.c=cel_ref(k.c),k.f=at;
    }
    if (i && p->k[i-1].tween) k.tween=p->k[i-1].tween,k.ease=-p->k[i-1].ease,k.spin=-p->k[i-1].spin;
    q[n++]=k;
  }
  return free(p->k),p->k=q,p->n=n,io_ok();
}
static int tl_split(Layer *l,int f) {
  Key *k=key_at(l,f);
  if (k && k->f==f) return 1;
  if (!k || !k->tween || k+1>=l->k+l->nk) return f_insert(l,f,0)!=0;
  float a=tl_ease(k,k->f,f),b=tl_ease(k,f,k[1].f);
  k=f_insert(l,f,0);
  if (!k) return 0;
  return k[-1].ease=a,k->ease=b,1;
}
static int tl_write(Layer *l,int to,int len,const TLClip *p,int insert) {
  int end=to+len;
  int tail=insert>0?to:end;
  if (tail<CS.nf && !tl_split(l,tail)) return 0;
  if (to && to<CS.nf) {
    Key *k=key_at(l,to-1);
    if (k && k->tween) {
      if (!tl_split(l,to-1)) return 0;
      key_at(l,to-1)->tween=0;
    }
  }
  int a=tl_left(l,to),b=tl_left(l,tail),n=l->nk+a-b+p->n;
  if (n>l->nk && !resize_array(&l->k,n,sizeof(Key))) return 0;
  for (int i=a;i<b;i++) cel_free(l->k[i].c);
  memmove(l->k+a+p->n,l->k+b,sizeof(Key)*(l->nk-b));
  l->nk=n;
  memset(l->k+a,0,sizeof(Key)*p->n);
  if (insert) FR(i,n) {
    Key *k=l->k+i;
    if (i>=a+p->n) k->f+=insert*len;
    if (k->act==ACT_GOTO && k->arg>=to) k->arg=MIN(CS.nf+insert*len-1,MAX(to,k->arg+insert*len));
  }
  FR(i,p->n) {
    Key *q=l->k+a+i;
    *q=p->k[i],q->f+=to;
    if (q->act==ACT_GOTO && q->arg>=p->start && q->arg<p->start+p->len) q->arg+=to-p->start;
    else if (insert && q->act==ACT_GOTO && q->arg>=to) q->arg+=len;
    if (!(q->c=cel_ref(q->c))) return 0;
    if (p->kind==l->kind) continue;
    if (!cel_own(q)) return 0;
    if (l->kind==L_VECTOR) {
      if (!f_symbolise(&(Layer){.kind=L_RASTER},q,"Bitmap %d")) return 0;
      vec_cache(q->c);
    } else {
      vec_cache(q->c);
      while (q->c->ns) f_del(q->c,q->c->ns-1);
      if (q->tween==TW_SHAPE) q->tween=0;
    }
  }
  return io_ok();
}
static int tl_done(Doc back,int ok) {
  if (!ok) io_limit();
  f_gen++,F.node=-1,ui_dirty();
  return r_finish(back);
}
static void tl_copy(int cut) {
  if (D.lay>=CS.nl || LY.pedit || LY.kind==L_FOLDER || (cut && !tl_ready())) return;
  f_finish();
  int a=tl_first(),b=tl_last();
  TLClip p={0};
  int ok=io_begin(0) && tl_read(&LY,a,b,&p);
  if (!io_end() || !ok) return tl_drop(&p),toast("Not enough memory to copy frames");
  tl_drop(&tl_clip),tl_clip=p;
  Doc back;
  if (cut && r_start(&back)) {
    Key k={.c=cel_new(),.m=ID,.alpha=1};
    ok=k.c && tl_write(&LY,a,b-a+1,&(TLClip){&k,1,1,LY.kind},0);
    cel_free(k.c);
    if (tl_done(back,ok)) tl_mark(a,b);
  }
}
static void tl_paste_at(int to) {
  TLClip *p=&tl_clip;
  if (!p->n) return toast("Copy frames first");
  if (to<0 || to>1000000-p->len) return toast("Timeline limit reached");
  if (!tl_ready()) return;
  FR(i,p->n) {
    Cel *c=p->k[i].c;
    FR(j,c->ns) if (c->s[j].kind==S_SYM) {
      int sym=c->s[j].sym;
      if ((unsigned)sym>=(unsigned)D.ns || (D.cur && f_uses(sym,D.cur))) return toast("These frames use an unavailable symbol");
    }
  }
  Doc back;
  if (!r_start(&back)) return;
  int ok=tl_write(&LY,to,p->len,p,0);
  if (ok) tl_resize(MAX(CS.nf,to+p->len),CS.nf);
  if (tl_done(back,ok)) tl_goto(to),tl_mark(to,to+p->len-1);
}
static void tl_paste(void) { tl_paste_at(tl_first()); }
static void tl_reverse(void) {
  if (!LY.nk || CS.nf<2 || !tl_ready()) return;
  int sel=tl_selected(),a=sel?tl_first():0,b=sel?tl_last():CS.nf-1;
  Doc back;
  if (!r_start(&back)) return;
  TLClip p={0};
  int ok=tl_read(&LY,a,b,&p) && tl_reverse_clip(&p) && tl_write(&LY,a,b-a+1,&p,0);
  tl_drop(&p);
  if (tl_done(back,ok) && sel) tl_mark(a,b);
}
static int timeline_duplicate(int at,int n);
static void tl_all(int copy) {
  if (A.play) tl_play(0); else f_finish();
  int a=tl_first(),b=tl_last(),n=b-a+1,ok=1;
  if (copy && CS.nf>1000000-n) return toast("Timeline limit reached");
  if (!copy && n>=CS.nf) return toast("Keep at least one frame");
  Doc back;
  if (!r_start(&back)) return;
  for (int i=0;i<CS.nl && ok;i++) {
    Layer *l=CS.l+i;
    if (l->kind==L_FOLDER || !l->nk) continue;
    TLClip p={0};
    ok=copy?tl_read(l,a,b,&p) && tl_write(l,b+1,n,&p,1):tl_write(l,a,n,&p,-1);
    tl_drop(&p);
  }
  if (ok && copy) CS.nf+=n,ok=D.cur || timeline_duplicate(b+1,n);
  else if (ok) tl_resize(CS.nf-n,a);
  if (tl_done(back,ok)) {
    if (copy) tl_goto(b+1),tl_mark(b+1,b+n);
    else tl_sel.layers=0,tl_goto(MIN(a,CS.nf-1));
  }
}
static void tl_duplicate(void) { tl_all(1); }
static void tl_trim(void) { tl_all(0); }
static V f_landmark(const Shape *s, int i) { return app(s->m, s->kind == S_PATH ? (V){s->n[i].x, s->n[i].y} : (V){i == 1 ? 50 : 0, i == 2 ? 50 : 0}); }
static int f_affine(const Cel *a, const Cel *b, M *m) {
  V p = {0, 0}, q = {0, 0}; float n = 0, s[4] = {0}, c[4] = {0}; if (a->ns != b->ns) return 0;
  FR(pass, 2) FR(i, a->ns) {
    if (!f_same(a->s + i, b->s + i) || a->s[i].nn != b->s[i].nn) return 0;
    FR(j, a->s[i].kind == S_PATH ? a->s[i].nn : 3) {
      V u = f_landmark(a->s + i, j), v = f_landmark(b->s + i, j); if (!pass) { p = f_add(p, u, 1), q = f_add(q, v, 1), n++; continue; }
      u = f_add(u, p, -1 / n), v = f_add(v, q, -1 / n); s[0] += u.x * u.x, s[1] += u.x * u.y, s[3] += u.y * u.y, c[0] += v.x * u.x, c[1] += v.y * u.x, c[2] += v.x * u.y, c[3] += v.y * u.y;
    }
  }
  if(!n)return 0;
  float e = (s[0] + s[3]) * 1e-4f + 1e-3f; M l = mul((M){c[0] + e, c[1], c[2], c[3] + e, 0, 0}, inv((M){s[0] + e, s[1], s[1], s[3] + e, 0, 0})); V d = app(l, (V){p.x / n, p.y / n});
  l.e = q.x / n - d.x, l.f = q.y / n - d.y, *m = l; return n > 0;
}
static void tl_tween(int kind) {
  Key *k = f_key(); if (!k) return;
  if (kind == TW_SHAPE && LY.kind != L_VECTOR) { toast("Shape tweens need a vector layer"); return; }
  if (!f_tl()) return;
  k = f_key(), k->tween = (u8)kind; Key *n = k + 1 < LY.k + LY.nk ? k + 1 : 0; M m; if (kind != TW_MOTION || LY.kind != L_VECTOR || !k->c) return;
  #define F_ONE(k) ((k)->c->ns == 1 && (k)->c->s->kind == S_SYM)
  int fit = n && n->c && k->c->ns && !F_ONE(k) && f_affine(k->c, n->c, &m);
  if(!F_ONE(k) && k->c->ns){
    if(!f_symbolise(&LY,k,"Tween %d")){r_rollback();return;}
    vec_cache(k->c);
  }
  if(fit) {
    if(!f_swapcel(n,cel_new()) || !f_put(n->c,0,f_inst(k->c->s->sym,m))){r_rollback();return;}
    vec_cache(n->c);
  } else if(n && n->c && !F_ONE(n) && n->c->ns) {
    if(!f_symbolise(&LY,n,"Tween %d")){r_rollback();return;}
    vec_cache(n->c);
  }
}
static void tl_dragkey(int lay,int from,int to,int copy) {
  if (lay!=D.lay || lay<0 || lay>=CS.nl || from==to || to<0 || to>=1000000 || !tl_ready()) return;
  Layer *l=&LY;
  Key *k=key_at(l,from),*q=key_at(l,to);
  if (!k || k->f!=from) return;
  if (copy && q && q->f==to) return toast("Copy to a frame without a key");
  Doc back;
  if (!r_start(&back)) return;
  int ok=1;
  if (q && q->f==to) {
    Key s=*k;
    *k=*q,k->f=from,*q=s,q->f=to;
  } else {
    Key s=*k;
    if (copy) ok=GROW(l->k,l->nk) && (s.c=cel_ref(s.c));
    else memmove(k,k+1,sizeof(Key)*(--l->nk-(k-l->k)));
    if (ok) {
      int at=tl_left(l,to);
      memmove(l->k+at+1,l->k+at,sizeof(Key)*(l->nk-at));
      l->nk++,s.f=to,l->k[at]=s;
      if (l->k->f) ok=f_insert(l,0,1)!=0;
    }
  }
  if (ok) tl_resize(MAX(CS.nf,to+1),CS.nf);
  if (tl_done(back,ok)) tl_goto(to);
}
static void tl_movekey(int lay,int from,int to) { tl_dragkey(lay,from,to,0); }
static void tl_goto(int f) {
  if ((f = MAX(f, 0)) == D.f) return;
  f_finish(); Key *n[2], *k[2]; float t; int o = D.f;
  FR(i, CS.nl) {
    Layer *l = CS.l + i; if (!l->vis || l->kind == L_FOLDER) continue;
    FR(j, 2) k[j] = f_span(l, (float)(j ? f : o), n + j, &t);
    if (i == D.lay && k[0] != k[1]) f_desel();
    if (k[0] == k[1] && !n[0] && !n[1] && !(k[0] && k[0]->c && f_insts(k[0]->c) > 1)) continue;
    FR(j, 2) dirty(f_rect(f_laybox(l, (float)(j ? f : o), 0)));
  }
  D.f = f; if (A.onion) dirty_all();
  ui_dirty();
}
static u32 f_loops;
static void tl_play(int on) { f_loops=0, f_finish(), A.play = on && CS.nf > 1, A.t = 0, ui_dirty(); if (A.play && D.f >= CS.nf - 1) tl_goto(0); }
static Key *f_act(Sym *s, int f) { FR(i, s->nl) { Key *k = s->l[i].nk ? key_at(s->l + i, f) : 0; if (k && k->f == f && k->act) return k; } return 0; }
static void tl_tick(double dt) {
  if (!A.play) return;
  int f = D.f; A.t += dt;
  for (int j=0;j<120 && A.play;j++) {
    double span=timeline_seconds(f);
    if(A.t+1e-10<span) break;
    A.t -= span;
    if (++f >= CS.nf) {
      u32 n=timeline_plays();
      if (!n || ++f_loops<n) f=0;
      else { A.play=0;f=CS.nf-1;break; }
    }
    Key *k = f_act(&CS, f); if (k && k->act == ACT_STOP) A.play = 0; else if (k) f = CL(k->arg, 0, CS.nf - 1);
  }
  tl_goto(f); if (!A.play) ui_dirty();
}

#include "pathmask.h"
