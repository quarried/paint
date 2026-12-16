static struct { int on; u32 c[2]; } fx_brush;
typedef struct { int w,h; u32 *p; const Adjust *q; const u8 *sel; M m; R bounds; } Fx;
static inline float fx_sat(float a) { return CL(a,0.f,1.f); }
static inline float fx_smooth(float a) { a=fx_sat(a);return a*a*(3-2*a); }
static inline F4 fx_straight(F4 u) { return u*(255/MAX(u[3],1.f)); }
static inline F4 fx_color(F4 v,float a) {
  v=r_min(r_all(255),r_max(v,r_all(0)))*(a/255);v[3]=a;return v;
}
static inline F4 fx_get(Fx s,int x,int y) {
  return r_in(s.p[CL(y,0,s.h-1)*s.w+CL(x,0,s.w-1)]);
}
static inline F4 fx_offset(Fx s,int x,int y,float u,float v) {
  int i=(int)floorf(u),j=(int)floorf(v);
  u-=i,v-=j,x+=i,y+=j;
  int l=(u32)x<(u32)s.w-1,k=(u32)y<(u32)s.h-1?s.w:0;
  const u32 *p=s.p+CL(y,0,s.h-1)*s.w+CL(x,0,s.w-1);
  return (r_in(*p)*(1-u)+r_in(p[l])*u)*(1-v)+(r_in(p[k])*(1-u)+r_in(p[k+l])*u)*v;
}
static void fx_box(I4 *restrict d,const I4 *restrict p,int w,int e,float f,float k) {
  I4 t=p[0]*e;
  for(int j=1;j<e;j++)t+=p[MIN(w-1,j)];
  FR(x,w) {
    I4 b=p[MIN(w-1,x+e)],a=p[MAX(x-e,0)];
    F4 s=__builtin_convertvector(t,F4)+__builtin_convertvector(a+b,F4)*f;
    d[x]=__builtin_convertvector(s*k+.5f,I4),t+=b-p[MAX(x-e+1,0)];
  }
}
static void fx_bline(u32 *p,I4 *a,int w,int e,float f,float k) {
  FR(x,w) { B4 b;memcpy(&b,p+x,4);a[x]=__builtin_convertvector(b,I4)<<16; }
  fx_box(a+w,a,w,e,f,k),fx_box(a,a+w,w,e,f,k),fx_box(a+w,a,w,e,f,k);
  FR(x,w) { B4 b=__builtin_convertvector((a[w+x]+32768)>>16,B4);memcpy(p+x,&b,4); }
}
static int fx_blur(Fx s,float r) {
  if(r<=0)return 1;
  enum { BLOCK=16 };
  int w=s.w,h=s.h,n=MAX(w,h);
  I4 *a=malloc(2*n*sizeof(I4)+4*BLOCK*h);
  if(!a)return 0;
  u32 *t=(u32 *)(a+2*n);
  r=sqrtf(MIN(r*r,3600.f)+.25f)-.5f;
  int e=(int)r+1;
  float f=r-(e-1),k=1/(2*r+1);
  FR(y,h)fx_bline(s.p+y*w,a,w,e,f,k);
  for(int i=0;i<w;i+=BLOCK) {
    int m=MIN(BLOCK,w-i);
    FR(y,h)FR(x,m)t[x*h+y]=s.p[y*w+i+x];
    FR(x,m)fx_bline(t+x*h,a,h,e,f,k);
    FR(y,h)FR(x,m)s.p[y*w+i+x]=t[x*h+y];
  }
  return free(a),1;
}
static int fx_motion(Fx s,int radial,float a,float b,float c) {
  if (a<=0) return 1;
  int w=s.w,h=s.h,n=2;
  float length=radial?a*MAX(w,h):a*160;
  while (n<128 && n<length)n*=2;
  float dx=cosf(b*3.14159265f)*length,dy=sinf(b*3.14159265f)*length;
  float cx=(w-1)*(.5f+.5f*b),cy=(h-1)*(.5f+.5f*c);
  u32 *p=s.p,*t=malloc((size_t)w*h*4);
  if (!t)return 0;
  for(;n>=2;n/=2) {
    float k=radial?1-powf(.4f,a/n):.5f/n;
    FR(y,h) FR(x,w) {
      int j=y*w+x;
      F4 v=radial ? r_in(s.p[j])+fx_offset(s,x,y,(cx-x)*k,(cy-y)*k) :
        fx_offset(s,x,y,-dx*k,-dy*k)+fx_offset(s,x,y,dx*k,dy*k);
      t[j]=r_out(v*.5f);
    }
    u32 *tmp=s.p;s.p=t,t=tmp;
  }
  if(s.p!=p)memcpy(p,s.p,(size_t)w*h*4),t=s.p;
  return free(t),1;
}
static void fx_mosaic(Fx s,int left,int top,int dx,int dy) {
  for(int y=-top%dy;y<s.h;y+=dy)for(int x=-left%dx;x<s.w;x+=dx){
    int x0=MAX(x,0),x1=MIN(x+dx,s.w),y0=MAX(y,0),y1=MIN(y+dy,s.h);
    F4 sum=r_all(0);
    for (int j=y0;j<y1;j++)for(int i=x0;i<x1;i++)sum+=r_in(s.p[j*s.w+i]);
    u32 p=r_out(sum*(1.f/((x1-x0)*(y1-y0))));
    for (int j=y0;j<y1;j++)for(int i=x0;i<x1;i++)s.p[j*s.w+i]=p;
  }
}
static int fx_median(Fx s,int r) {
  int w=s.w,h=s.h;
  u32 *out=malloc((size_t)w*h*4);
  if(!out)return 0;
  FR(y,h) {
    u8 hist[4][272]={0};
    for(int i=-r;i<w+r;i++) {
      int x0=CL(i-2*r-1,0,w-1),x1=CL(i,0,w-1);
      for(int j=MAX(y-r,0);j<=MIN(y+r,h-1);j++) {
        u32 in=s.p[j*w+x1],old=s.p[j*w+x0];
        FR(k,4){
          int t=CH(in,k),u=CH(old,k);
          if(i>r) hist[k][u]--,hist[k][256+(u>>4)]--;
          hist[k][t]++,hist[k][256+(t>>4)]++;
        }
      }
      if(i<r)continue;
      int x=i-r,mid=(2*r+1)*(MIN(y+r,h-1)-MAX(y-r,0)+1)/2;
      u32 col=0;
      FR(k,4) {
        int b=0,q=mid;
        while(q>=hist[k][256+b])q-=hist[k][256+b++];
        b*=16;
        while(q>=hist[k][b])q-=hist[k][b++];
        col|=(u32)b<<(8*k);
      }
      out[y*w+x]=col;
    }
  }
  return memcpy(s.p,out,(size_t)w*h*4),free(out),1;
}
static void fx_d1(float *d,int n,int stride,int inside,float *x,float *z,int *v) {
  int k=0;
  FR(i,n)x[i]=d[i*stride];
  v[0]=0;z[0]=-1e20f;
  for(int i=1;i<n;i++) {
    float at;
    for(;;){
      int j=v[k];
      at=.5f*((x[i]-x[j])/(i-j)+(i+j));
      if (!k || at>z[k])break;
      k--;
    }
    v[++k]=i,z[k]=at;
  }
  z[k+1]=1e20f,k=0;
  FR(i,n){
    while(z[k+1]<i)k++;
    int l=i-v[k],p=MIN(i+1,n-i);
    float u=x[v[k]]+l*l;
    d[i*stride]=inside?MIN(u,(float)(p*p)):u;
  }
}
static int fx_outline(Fx s,float size,int inside) {
  int w=s.w,h=s.h,n=MAX(w,h);
  float *q=malloc((size_t)n*3*4+16);
  if (!q)return 0;
  float *d=(float *)s.p;
  FR(i,w*h){u32 p;memcpy(&p,d+i,4);int a=(p>>24)^(inside?255:0);d[i]=a>=128?0:1e10f;}
  FR(y,h)fx_d1(d+y*w,w,1,inside,q,q+n,(int *)(q+2*n+2));
  FR(x,w)fx_d1(d+x,h,w,inside,q,q+n,(int *)(q+2*n+2));
  FR(i,w*h) {
    float a=fx_sat(size+.5f-sqrtf(d[i]));
    u32 p=(u32)(a*255+.5f)<<24;
    memcpy(d+i,&p,4);
  }
  return free(q),1;
}
static void fx_levels(F4 *lut,R r,float amount,const Cel *src,Fx s) {
  uint64_t hist[4][256]={0},sum=0;
  for(int y=r.y0;y<r.y1;y++)for(int x=r.x0,e;x<r.x1;x=e){
    e=MIN(r.x1,(x/TS+1)*TS);
    Tile *t=src->t[y/TS*TW+x/TS];if(!t)continue;
    u8 buf[TS];const u8 *mask=r_cov_m(s.m,s.sel,x,y,e-x,buf);
    FR(i,e-x){
      u32 p=t->px[y%TS*TS+x%TS+i];
      int alpha=(p>>24)*mask[i];
      if (!alpha)continue;
      p=unpremul(p);
      sum+=alpha;
      FR(k,3)hist[k][CH(p,k)]+=alpha;
      hist[3][(int)(r_lum(r_in(p))+.5f)]+=alpha;
    }
  }
  FR(k,4) {
    uint64_t s=0,c=(uint64_t)(sum*amount*.025);
    int l=0,h=255;
    while(l<255 && s+hist[k][l]<=c)s+=hist[k][l++];
    s=0;while(h>0 && s+hist[k][h]<=c)s+=hist[k][h--];
    if (l>=h)l=0,h=255;
    FR(i,256)lut[i][k]=255*fx_sat((float)(i-l)/(h-l));
  }
}
static inline float fx_rand(u32 n) {
  n=(n^(n>>16))*0x7feb352d,n=(n^(n>>15))*0x846ca68b;
  return (int)(n^(n>>16))*(1.f/2147483648.f);
}
static inline float fx_dot(float x,float y,float dx,float dy,float size) {
  float u=(x*dx+y*dy)/size,v=(y*dx-x*dy)/size;
  return .25f*(cosf(u*6.2831853f)+cosf(v*6.2831853f))+.5f;
}
static const u8 fx_rank[64]={
   0,48,12,60, 3,51,15,63,32,16,44,28,35,19,47,31,
   8,56, 4,52,11,59, 7,55,40,24,36,20,43,27,39,23,
   2,50,14,62, 1,49,13,61,34,18,46,30,33,17,45,29,
  10,58, 6,54, 9,57, 5,53,42,26,38,22,41,25,37,21};
#include "tone.h"
static int fx_pointwise(int k) {
  return (k>=F_CURVES && k<=F_MIXER) || k==F_HUE || k==F_BRIGHT || k==F_CURVE || (k>=F_INVERT && k<=F_GRAIN && k!=F_AUTO) || k==F_HALFTONE || k==F_DITHER || k==F_VIGNETTE;
}
static int fx_map(F4 *lut,int kind,float a,float b,float c,Paint fill) {
  float n=MAX(2.f,roundf(64*a))-1,g=exp2f(-2*c),light=exp2f(a*5);
  FR(i,256) {
    float x=i*(1.f/255),y=x;
    switch(kind) {
      case F_BRIGHT:y=powf(fx_sat((x-.5f)*(b>0 ? 1+3*b*b+b:1+b)+.5f+a*.6f),g);break;
      case F_CURVE:y=r_curve(x,a,b,c);break;
      case F_INVERT:y=1-x;break;
      case F_POSTER:y=roundf(x*n)/n;break;
      case F_LEVELS:y=powf(fx_sat((x-a)/MAX(1.f/255,c-a)),exp2f(-2*b));break;
      case F_EXPOSE:{
        float z=x<=.04045f?x/12.92f:powf((x+.055f)/1.055f,2.4f);
        z=powf(fx_sat(z*light+b*.5f),g);
        y=z<=.0031308f?z*12.92f:1.055f*powf(z,1/2.4f)-.055f;
        break;
      }
      case F_GRADMAP:
        lut[i]=r_in(paint_at(&fill,ID,fx_sat((x-.5f)*(1+b+(b>0?2*b*b:0))+.5f+c),0));continue;
      default:return 0;
    }
    lut[i]=r_all(255*y);
  }
  return 1;
}
typedef struct {
  Adjust q; F4 hue,tint,lut[256]; float co,si,levels;
  int simple; u8 map[256];
} FxPlan;
static void fx_prepare(FxPlan *p,const Adjust *q) {
  float a=q->v[0],b=q->v[1],c=q->v[2];
  p->q=*q,p->hue=r_hue(a*.5f),p->tint=r_hsl((F4){255,0,0,0},p->hue,0,0)/255;
  p->co=cosf(b*3.14159265f),p->si=sinf(b*3.14159265f),p->levels=MAX(2.f,roundf(a*16))-1;
  p->simple=fx_map(p->lut,q->kind,a,b,c,q->ink) && q->kind!=F_GRADMAP;
  if(q->kind==F_CURVES)fx_curvelut(p->lut,&q->data);
  if(p->simple)FR(i,256)p->map[i]=CL((int)(i+(p->lut[i][0]-i)*q->mix+.5f),0,255);
}
static const FxPlan *fx_plan(const Adjust *q) {
  static FxPlan cache[8];static int n,next;
  FR(i,n)if(!memcmp(q,&cache[i].q,sizeof *q))return cache+i;
  FxPlan *p=cache+next;
  next=(next+1)%LEN(cache),n=MIN(n+1,LEN(cache));
  return fx_prepare(p,q),p;
}
static F4 fx_point(const FxPlan *p,F4 u,int x,int y) {
  int kind=p->q.kind;
  float a=p->q.v[0],b=p->q.v[1],c=p->q.v[2],al=u[3],cx=D.w*.5f,cy=D.h*.5f;
  float co=p->co,si=p->si,levels=p->levels;
  F4 v,hue=p->hue,tint=p->tint;
  const F4 *lut=p->lut;
  F4 t=fx_straight(u);
  float l=r_lum(t);
  int lum=CL((int)(l+.5f),0,255);
  switch(kind){
    case F_MIXER:v=fx_mix(t,&p->q.data,a>.5f,b>.5f);break;
    case F_SELCOLOR:v=fx_selective(t,&p->q.data,a>.5f);break;
    case F_HUE:v=r_hsl(t,hue,b,c);break;
    case F_GRAY:v=r_all(l);break;
    case F_LINEART:al*=fx_sat((1-l/255+a*.5f)*(1+4*b)),v=r_all(0);break;
    case F_BALANCE:v=t+(F4){a,b,c,0}*(l*(255-l)*(.007843137f));break;
    case F_VIBRANCE:v=l+(t-l)*MAX(0,1+a*(1-(r_hi(t)-r_lo(t))/255)*1.6f+b);break;
    case F_THRESHOLD:v=r_all((b>0?fx_smooth(.5f+(l/255-a)/b):l>=a*255)*255);break;
    case F_GRADMAP:{
      F4 g=lut[lum];v=t+(g-t)*a;al*=1-a+a*(g[3]/255);break;
    }
    case F_TINT:{
      float gray=l*(1-fabsf(c))+255*MAX(c,0);
      v=gray+(tint*2-1)*(b*MIN(gray,255-gray));break;
    }
    case F_SEPIA:{
      F4 q={.393f*t[0]+.769f*t[1]+.189f*t[2],.349f*t[0]+.686f*t[1]+.168f*t[2],.272f*t[0]+.534f*t[1]+.131f*t[2],0};
      v=t+(q-t)*a;break;
    }
    case F_GRAIN:{
      u32 id=(u32)(y*D.w+x)+((u32)(int)roundf(c*100))*0x9e3779b9u;
      float g=fx_rand(id);
      v=t;FR(j,3)v[j]+=a*127*(g*(1-b)+b*fx_rand(id+(j+1)*0x91e10da5u));break;
    }
    case F_HALFTONE:{
      float size=MAX(a*64,1.f),q=fx_dot(x+.5f,y+.5f,co,si,size);
      v=r_all(255*fx_sat(.5f+(l/255-q)*(1+c*size)));break;
    }
    case F_DITHER:{
      float q=((fx_rank[(y&7)*8+(x&7)]+.5f)/64-.5f)*b;
      v=l+(t-l)*c;
      FR(k,3)v[k]=roundf(v[k]*(levels/255)+q)*(255/levels);
      break;
    }
    case F_VIGNETTE:{
      float d=hypotf((x+.5f)/cx-1,(y+.5f)/cy-1)*.70710678f;
      float g=a*fx_smooth((d-b)/MAX(c,.001f)+.5f);
      v=t*(1-fabsf(g))-255*MIN(g,0);break;
    }
    default: {
      v=t;
      FR(k,3) {
        int ix=CL((int)(t[k]+.5f),0,255);
        v[k]=kind==F_AUTO ? lut[ix][3]+b*(lut[ix][k]-lut[ix][3]):lut[ix][k];
      }
    }
  }
  return fx_color(v,al);
}
static inline F4 fx_blend(const Adjust *q,F4 u,F4 v) {
  return q->blend && v[3]>0?r_compose(u*(1/255.f),v/v[3],q->blend,0)*v[3]:v;
}
static inline u32 fx_pixel(const FxPlan *t,u32 p,int x,int y) {
  if(!p)return 0;
  if(t->simple && !t->q.blend && (p>>24)==255)return RGBA(t->map[CH(p,0)],t->map[CH(p,1)],t->map[CH(p,2)],255);
  F4 u=r_in(p),v=fx_blend(&t->q,u,fx_point(t,u,x,y));
  return r_out(u+(v-u)*t->q.mix);
}
static void fx_run(const Adjust *q,int n,u32 *p,int w,int h,int X,int Y) {
  FR(i,n)if(!q[i].mute && q[i].mix>0 && fx_pointwise(q[i].kind)) {
    const FxPlan *t=fx_plan(q+i);
    FR(y,h)FR(x,w)p[y*w+x]=fx_pixel(t,p[y*w+x],X+x,Y+y);
  }
}
static F4 fx_sobel(Fx s,int x,int y,int kind,float a,float b,float c,float dx,float dy) {
  F4 u=fx_get(s,x-1,y-1),v=fx_get(s,x+1,y-1),t=fx_get(s,x-1,y+1),q=fx_get(s,x+1,y+1);
  F4 gx=(q+v-t-u)+2*(fx_get(s,x+1,y)-fx_get(s,x-1,y));
  F4 gy=(q+t-v-u)+2*(fx_get(s,x,y+1)-fx_get(s,x,y-1));
  F4 m=fx_get(s,x,y),z;
  if (kind==F_EMBOSS) {
    float l=127.5f+(r_lum(gx)*dx+r_lum(gy)*dy)*a;
    z=r_all(l)+(fx_straight(m)-127.5f)*c;
  } else {
    F4 d=gx*gx+gy*gy;
    FR(i,3)z[i]=MIN(255.f,sqrtf(d[i])*a);
    z=r_all(r_lum(z))*(1-c)+z*c;
    z+=b*(255-2*z);
  }
  return fx_color(z,m[3]);
}
static void fx_dirty(R b) {
  if(!empty(b))dirty(r_int(r_op.m)?r_bbox(r_op.m,b):CANVAS);
}
static void fx_restore(void) {
  r_restore(r_op.last),fx_dirty(r_op.last),r_op.last=(R){0};
}
#define FX_COL (s.q->ink.c)
#include "objectfx.h"
#include "warpfx.h"
#include "texturefx.h"
#include "artfx.h"
#include "photofx.h"
#include "blurfx.h"
#include "renderfx.h"
#include "edgefx.h"
#include "detailfx.h"
#include "samplefx.h"
#include "materialfx.h"
#include "printfx.h"
#include "mapfx.h"
#undef FX_COL

static int fx_ink(int k) {
  if(k<=F_VIGNETTE)return k==F_STROKE || k==F_SHADOW;
#define X(name,end) if(k<=end)return name##_ink(k);
  FX_FAMILIES(X)
#undef X
  return 0;
}
static int fx_pad(int k,float a,float b,float c) {
#define X(name,end) if(k<=end)return name##_pad(k,a,b,c);
  FX_FAMILIES(X)
#undef X
  return k==F_CUSTOM?(c?2:-1):0;
}
static int fx_process(int k,Fx s,int x,int y,float a,float b,float c) {
#define X(name,end) if(k<=end)return name##_filter(k,s,x,y,a,b,c);
  FX_FAMILIES(X)
#undef X
  return k==F_CUSTOM && fx_kernel(s,a,b,c);
}
static int fx_focus(int k) {
  if(k==F_RADIAL || k==F_SPINBLUR || k==F_FLARE || k==F_RAYS)return 2;
  return k==F_MANDELBROT || k==F_JULIA || k==F_FIELD || k==F_IRIS || k==F_TILT || k==F_POINTLIGHT || k==F_SPOTLIGHT;
}
static int fx_generate(int k) {
  return (k>=F_CLOUDS && k<=F_WEAVE) || k==F_JULIA || k==F_TURBULENCE || k==F_ALPHAGRAY;
}
static Adjust fx_adjust(int kind,float a,float b,float c) {
  const u32 *col=fx_brush.on?fx_brush.c:A.col;
  Adjust q={.kind=kind,.mix=1,.v={a,b,c},.ink={.c={col[0],col[1]}},.point=blur_center};
  if(kind>=F_CURVES && kind<=F_MIXER)q.data=fx_data;
  if(kind==F_SHEAR)q.data.curve[0]=fx_shear;
  if(kind==F_CUSTOM)memcpy(q.data.weights,fx_weights,sizeof fx_weights);
  if(kind==F_TEXTURIZER)q.pattern=material_pattern?material_pattern:A.bucket.pattern;
  if(kind==F_GRADMAP) {
    if(A.fill.kind>=P_LINEAR)q.ink=A.fill;
    q.ink.kind=P_LINEAR,q.ink.g=ID;
  }
  return q;
}
static int fx_execute(const Adjust *q,const Cel *source,Cel *target,R bounds,R limit,const u8 *sel,int alock,R *affected,M m) {
  int kind=q->kind;
  float a=q->v[0],b=q->v[1],c=q->v[2],mix=q->mix;
  R r=fx_generate(kind)?CANVAS:bounds;
  *affected=(R){0};
  if(empty(r) || q->mute || mix<=0)return 1;
  int stroke=kind==F_STROKE,shadow=kind==F_SHADOW,bloom=kind==F_BLOOM,blur=kind==F_BLUR;
  int sharp=kind==F_SHARP||kind==F_UNSHARP,motion=kind==F_MOTION||kind==F_RADIAL;
  int mosaic=kind==F_MOSAIC,median=kind==F_MEDIAN;
  int dx=MAX(1,(int)roundf(a*96)),dy=MAX(1,(int)roundf(b*96));
  int sx=(int)roundf(a*120),sy=(int)roundf(b*120);
  float rad=blur||bloom?a*60:kind==F_SHARP?b*9:kind==F_UNSHARP?b*20:shadow?c*60:0;
  int pad=(int)ceilf(3*rad);
  if(blur||bloom||sharp)pad+=3;
  if(blur&&rad==0)return 1;
  if(stroke)pad=2+(int)roundf(a*64);
  if(shadow)pad+=3+MAX(abs(sx),abs(sy));
  if(mosaic)pad=MAX(dx,dy);
  if(median)pad=MAX(1,(int)roundf(a*6));
  if(kind==F_MOTION||kind==F_CA||kind==F_RIPPLE)pad=(int)ceilf(a*80)+3;
  int extra=kind>=F_ALPHACUT && kind<=F_CUSTOM;
  if(extra)pad=fx_pad(kind,a,b,c);
  int full=kind==F_SWIRL || kind==F_RADIAL || pad<0;
  if(full)r=CANVAS,pad=0;
  int use=extra||blur||bloom||sharp||shadow||stroke||motion||mosaic||median||kind==F_SWIRL||kind==F_RIPPLE||kind==F_CA||kind==F_EDGES||kind==F_EMBOSS;
  r=isect(RR(r,pad),CANVAS);
  R out=isect(r,limit);
  if(empty(out))return 1;
  if(!full) {
    int halo=use?MAX(1,pad+(motion?8:0)):0;
    r=isect(r,RR(out,halo));
  }
  int w=r.x1-r.x0,h=r.y1-r.y0;
  Fx s={w,h,0,q,sel,m,bounds};
  if (use) {
    Surf t=r_surf(w,h);
    if(!t.p)goto fail;
    r_tiles(source,-r.x0,-r.y0,255,0,0,&t);s.p=t.p;
    if (mosaic) fx_mosaic(s,r.x0,r.y0,dx,dy);
    if (bloom) FR(i,w*h) {
      F4 z=r_in(s.p[i]);
      float q=fx_sat((r_lum(z)-c*z[3])/(MAX(1-c,.04f)*MAX(z[3],1.f)));
      s.p[i]=r_out(z*q);
    }
    if ((extra&&!fx_process(kind,s,r.x0,r.y0,a,b,c)) || (rad>0&&!fx_blur(s,rad)) || (stroke&&!fx_outline(s,a*64,c>.5f)) ||
        (motion&&!fx_motion(s,kind==F_RADIAL,a,b,c)) || (median&&!fx_median(s,pad)))goto fail;
  }
  FxPlan plan;
  if(!use) {
    fx_prepare(&plan,q);
    if(kind==F_AUTO)fx_levels(plan.lut,r,a,source,s);
  }
  F4 ink=r_in(premul(q->ink.c[0]));
  float co=cosf(b*3.14159265f),si=sinf(b*3.14159265f),cx=D.w*.5f,cy=D.h*.5f;
  float aberr=a*80,period=6.2831853f/MAX(1.f,b*300);
  *affected=out;
  for(int y=out.y0-r.y0;y<out.y1-r.y0;y++) for(int x=out.x0-r.x0,e;x<out.x1-r.x0;x=e){
    int X=x+r.x0,Y=y+r.y0;
    e=MIN(out.x1-r.x0,x+TS-X%TS);
    u8 buf[TS];
    const u8 *cv=r_cov_m(m,sel,X,Y,e-x,buf);
    int tile=Y/TS*TW+X/TS,off=Y%TS*TS+X%TS;
    Tile *t=source->t[tile];
    if ((!use&&!t)||!r_any(cv,e-x))continue;
    const u32 *src=(t?t->px:r_none)+off;
    u32 *dst=0;
    FR(i,e-x) {
      if(!cv[i])continue;
      u32 p=src[i],z=use?s.p[y*w+x+i]:0;
      int xx=X+i;
      if((!use||(extra && mix==1 && !q->blend)) && cv[i]==255 && !alock) {
        u32 v=extra?z:fx_pixel(&plan,p,xx,Y);
        if(p==v)continue;
        if(!dst && !(dst=tile_own(target,X/TS,Y/TS)))goto fail;
        dst[off+i]=v;continue;
      }
      F4 u=r_in(p),v=r_in(z);
      float al=u[3];
      if (sharp) {
        if(!al)continue;
        F4 d=fx_straight(u)-fx_straight(v);
        if(kind==F_UNSHARP&&MAX(r_hi(d),-r_lo(d))<c*255)continue;
        v=fx_color(fx_straight(u)+d*(a*3),al);
      } else if(bloom) {
        v*=b*2;
        v=r_min(v,r_all(255));v=u+v-u*v*(1.f/255);
      } else if(shadow || stroke) {
        float op=0;
        if(shadow) {
          if((unsigned)(x+i-sx)<(u32)w&&(unsigned)(y-sy)<(u32)h)
            op=(s.p[(y-sy)*w+x+i-sx]>>24)/255.f;
        } else op=v[3]*(b/255.f);
        v=ink*op;
        if(stroke&&c>.5f)v=u*(1-v[3]/255)+v*(al/255);
        else v=u+v*(1-al/255);
      } else if(kind==F_CA) {
        F4 red=fx_offset(s,x+i,y,-co*aberr,-si*aberr),blue=fx_offset(s,x+i,y,co*aberr,si*aberr);
        v=(F4){red[0],u[1],blue[2],MAX(al,MAX(red[3],blue[3]))};
      } else if(kind==F_SWIRL || kind==F_RIPPLE) {
        float px=xx+.5f-cx,py=Y+.5f-cy,d=hypotf(px,py);
        if(kind==F_SWIRL) {
          float rr=b*hypotf(cx,cy);if(d>=rr)continue;
          float theta=a*12.5663706f*powf(1-d/rr,.5f+3*c),cs=cosf(theta),sn=sinf(theta);
          v=fx_offset(s,0,0,cx-.5f+px*cs+py*sn,cy-.5f+py*cs-px*sn);
        } else {
          float k=aberr*sinf(d*period+c*3.14159265f)/MAX(1.f,d);
          v=fx_offset(s,x+i,y,px*k,py*k);
        }
      } else if(median)v=u+(v-u)*b;
      else if(kind==F_EDGES||kind==F_EMBOSS)v=fx_sobel(s,x+i,y,kind,a,b,c,co,si);
      else if(!use){
        if(!al)continue;
        v=fx_point(&plan,u,xx,Y);
      }
      v=fx_blend(q,u,v);
      if(alock)v=fx_color(fx_straight(v),u[3]);
      u32 out=r_out(u+(v-u)*(cv[i]/255.f*mix));
      if(out==p)continue;
      if(!dst && !(dst=tile_own(target,X/TS,Y/TS)))goto fail;
      dst[off+i]=out;
    }
  }
  return free(s.p),1;
fail:
  return free(s.p),0;
}
static int fx_below(const Adjust *q) { return q->kind==F_LAYERALPHA || (q->kind==F_MATCHCOLOUR && q->v[2]>.5f); }
static int fx_reference(void) {
  if(!D.s || D.lay<=0 || D.lay>=CS.nl)return -1;
  int i=r_block(D.lay)-1;
  return i>=0 && CS.l[i].depth==LY.depth?i:-1;
}
static FxAsset *fx_capture_rect(const Adjust *q,M m,R rect) {
  int type=fx_assetkind(q);
  FxAsset *a=0;
  if(type==FA_PALETTE) {
    const Color *c;int n=lib_palette(&c);
    if(n && n<=IMG_MAX && (a=fx_asset(type,n,1,ID)))FR(i,n)a->p[i]=c[i].c;
  } else if(type==FA_TEXTURE) {
    const Tip *t=grain_get(q->pattern?q->pattern:13);
    if(t && (t->a || t->c) && (a=fx_asset(type,t->w,t->h,ID))) {
      if(t->c)memcpy(a->p,t->c,(size_t)t->w*t->h*4);
      else FR(i,t->w*t->h)a->p[i]=0xff000000|((255u-t->a[i])*0x010101);
    }
  } else if(type==FA_IMAGE) {
    int below=fx_below(q),ref=fx_reference();
    M source=ID;
    R b=CANVAS;
    if(below) {
      if(ref<0)return 0;
    } else {
      if(!r_cb.c)return 0;
      R r=r_bounds(r_cb.c);
      if(empty(r))return 0;
      source=r_cb.m;
      if(q->kind==F_MATCHCOLOUR)source=ID;
      b=r_bbox(source,r);
    }
    int aligned=q->kind==F_LAYERALPHA || (q->kind==F_PASTEALPHA && q->v[2]<=.5f);
    if(aligned) {
      b=rect;source=inv(m);source.e-=b.x0;source.f-=b.y0;
      if(!below)source=mul(source,r_cb.m);
    }
    int w=b.x1-b.x0,h=b.y1-b.y0;
    if(z_dim(w,h) && (a=fx_asset(type,w,h,(M){1,0,0,1,b.x0,b.y0}))) {
      Surf t={a->p,w,h,{0,0,w,h}};
      memset(t.p,0,(size_t)w*h*4);if(!aligned)source.e-=b.x0,source.f-=b.y0;
      if(below)r_item(CS.l,r_block(ref),ref,D.f,source,255,0,0,&t);
      else cel_draw(r_cb.c,source,1,&t);
    }
  }
  if(!io_ok())return fx_unref(a),(FxAsset *)0;
  return a;
}
static FxAsset *fx_capture(const Adjust *q,M m) { return fx_capture_rect(q,m,CANVAS); }
static int fx_render_m(const Adjust *q,const Cel *src,Cel *dst,R bounds,R limit,const u8 *sel,int alock,R *affected,M m) {
  if(q->asset || !fx_assetkind(q))return fx_execute(q,src,dst,bounds,limit,sel,alock,affected,m);
  Adjust fixed=*q;
  *affected=(R){0};
  R r=isect(bounds,CANVAS),out=isect(r,limit);
  if(empty(out))return 1;
  if(!(fixed.asset=fx_capture_rect(q,m,isect(r,RR(out,1)))))return 0;
  int ok=fx_execute(&fixed,src,dst,bounds,limit,sel,alock,affected,m);
  return fx_unref(fixed.asset),ok;
}
static int fx_render(const Adjust *q,const Cel *src,Cel *dst,R bounds,R limit,const u8 *sel,int alock,R *affected) {
  return fx_render_m(q,src,dst,bounds,limit,sel,alock,affected,ID);
}
