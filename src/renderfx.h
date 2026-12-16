static int render_ink(int k) {
  return k==F_CLOUDS || k==F_DIFFCLOUDS || k==F_FIBRES || k==F_SMOKE || k==F_PERLIN || k==F_CELLS || k==F_GRID || k==F_WEAVE?2:0;
}
static int render_pad(int k,float a,float b,float c) { (void)k,(void)a,(void)b,(void)c;return 0; }
static inline u32 rn_id(int x,int y,u32 seed) { return seed+(u32)x*0x9e3779b9u+(u32)y*0xc2b2ae35u; }
static inline float rn_lerp(float a,float b,float t) { return a+(b-a)*t; }
static inline float rn_frac(float a) { return a-floorf(a); }
static inline int rn_t(float a) { return (int)(fx_sat(a)*255+.5f); }
static inline u32 rn_rgb(float r,float g,float b) { return RGBA(rn_t(r),rn_t(g),rn_t(b),255); }
static inline float rn_noise(float x,float y,u32 seed) {
  int i=floorf(x),j=floorf(y);
  float u=fx_smooth(x-i),v=fx_smooth(y-j);
  return rn_lerp(rn_lerp(fx_rand(rn_id(i,j,seed)),fx_rand(rn_id(i+1,j,seed)),u),
                 rn_lerp(fx_rand(rn_id(i,j+1,seed)),fx_rand(rn_id(i+1,j+1,seed)),u),v);
}
static float rn_fbm(float x,float y,u32 seed,int n) {
  float h=0,w=.56f;
  FR(i,n) {
    h+=w*rn_noise(x,y,seed+i);
    float t=x;
    x=1.67f*x-1.21f*y+5.3f,y=1.21f*t+1.67f*y+1.7f,w*=.53f;
  }
  return h;
}
static inline float rn_dot(int x,int y,float dx,float dy,u32 seed) {
  static const V dir[]={{1,0},{-1,0},{0,1},{0,-1},{.7071f,.7071f},{.7071f,-.7071f},{-.7071f,.7071f},{-.7071f,-.7071f}};
  u32 z=rn_id(x,y,seed);
  V v=dir[((z^(z>>16))*0x7feb352du)>>29];
  return v.x*dx+v.y*dy;
}
static inline float rn_fade(float t) { return t*t*t*(t*(t*6-15)+10); }
static float rn_tile(float x,float y,int n,float detail,u32 seed) {
  float h=0,w=1;
  FR(k,6) {
    float a=x*n,b=y*n;
    int i=floorf(a),j=floorf(b);
    a-=i,b-=j;
    if(i>=n)i=0;
    if(j>=n)j=0;
    int r=i+1==n?0:i+1,d=j+1==n?0:j+1;
    h+=w*rn_lerp(rn_lerp(rn_dot(i,j,a,b,seed),rn_dot(r,j,a-1,b,seed),rn_fade(a)),
                 rn_lerp(rn_dot(i,d,a,b-1,seed),rn_dot(r,d,a-1,b-1,seed),rn_fade(a)),rn_fade(b));
    n*=2,seed+=17,w*=detail*.77f;
    if(w<.003f)break;
  }
  return .5f+.91f*h;
}
static float rn_wood(float x,float y,float ring,float knots,u32 seed) {
  float scale=ring*12,dx=x/scale,dy=y/scale;
  int i=floorf(dx),j=floorf(dy);
  u32 id=rn_id(i,j,seed);
  float u=rn_frac(dx)-.5f-.21f*fx_rand(id),v=rn_frac(dy)-.5f-.22f*fx_rand(id+1);
  float d=(.42f*u*u+v*v)*110;
  float knot=knots*fx_smooth(1+fx_rand(id+2))*fx_sat(1-d*.095f);
  knot=knot*knot/(1+d);
  float warp=rn_fbm(dx*.54f,dy,seed,4);
  float yy=y/ring+1.3f*warp+85*knot*v;
  float g=sqrtf(yy*yy+.24f*(dx+6)*(dx+6)+12)+.35f*rn_noise(.43f*dx,yy*.6f,seed+12);
  float grain=rn_noise(x*.023f,yy*ring*.9f,seed+40),fine=fx_rand(rn_id((int)x,(int)y,seed));
  float t=rn_frac(g+.035f*grain);
  float end=fx_smooth((t-.39f)*1.72f)*fx_smooth((1-t)*5.5f),fibre=rn_noise(x*.065f,yy*ring*1.28f,seed+44);
  return .64f-.26f*end+.095f*grain+.061f*fine+.092f*fibre-.9f*knot+.16f*warp;
}
static float rn_cells(float x,float y,float edge,u32 seed) {
  int i=floorf(x),j=floorf(y);
  float d=10,e=10;
  FR(r,3)FR(c,3) {
    int a=i+c-1,b=j+r-1;
    u32 id=rn_id(a,b,seed);
    float u=x-a-.5f-.4f*fx_rand(id),v=y-b-.5f-.4f*fx_rand(id+1);
    float f=u*u+v*v;
    e=MIN(e,MAX(d,f)),d=MIN(d,f);
  }
  d=sqrtf(d),e=sqrtf(e);
  return rn_lerp(1-1.16f*d,fx_smooth(5*(e-d)-.12f),edge);
}
static u32 rn_stars(int x,int y,float density,float amount,u32 seed) {
  float a=x*.004f,b=y*.004f;
  float gas=rn_fbm(a,b,seed,5),d=rn_fbm(a*1.58f+gas,b*1.3f+.5f,seed+13,5);
  float neb=amount*fx_sat(1-fabsf(gas+.24f*d)*1.62f)*(.39f+.6f*d);
  float light=0,hue=0;
  FR(i,3) {
    int n=7<<i;
    u32 id=rn_id(x/n,y/n,seed+i);
    if(fx_rand(id)>density*(1.18f-i*.15f)-1)continue;
    float dx=fabsf(x%n+.5f-n*(.5f+.44f*fx_rand(id+1))),dy=fabsf(y%n+.5f-n*(.5f+.44f*fx_rand(id+2)));
    float dist=(dx*dx+dy*dy)/(1+i*i),q=.5f+.5f*fx_rand(id+3);
    float star=q/(1+dist*(4-i));
    if(i==2 && q>.8f)star+=.56f*fx_sat(1-.13f*(dx+dy))*fx_sat(1-MIN(dx,dy)*1.35f);
    light+=star*(1.4f+i*.4f),hue+=star*fx_rand(id+4);
  }
  return rn_rgb(.012f+neb*(.45f+.56f*d)+light+.41f*hue,.023f+neb*.43f+light,.073f+neb*(1-.54f*d)+light-.62f*hue);
}
static u32 rn_fractal(float x,float y,float a,int n,float hue) {
  double z=3.35f*exp2f(-a*a*17);
  double u=-.743643887+x*z,v=.131825904+y*z;
  double p=0,q=0,l=0,r=(u-.25)*(u-.25)+v*v;
  if(r*(r+u-.25)<.25*v*v || (u+1)*(u+1)+v*v<.0625)return RGBA(5,9,24,255);
  int i=0;
  for(;i<n && l<64;i++) {
    double h=p*p-q*q+u;
    q=2*p*q+v,p=h,l=p*p+q*q;
  }
  if(l<64)return RGBA(5,9,24,255);
  float t=i+1-log2f(.5f*log2f(l)),b=.26f+.74f*fx_smooth(.076f*t);
  float phase=t*.29f+hue*3.14159265f;
  return rn_rgb(b*(.54f+.51f*cosf(phase+1)),b*(.54f+.48f*cosf(phase+2.45f)),b*(.56f+.52f*cosf(phase+3.8f)));
}
static int render_filter(int k,Fx s,int left,int top,float a,float b,float c) {
  u32 fg=premul(FX_COL[0]),bg=premul(FX_COL[1]),seed=(u32)(int)roundf(c*999)*0x517cc1b7u;
  float w=MAX(D.w,1),h=MAX(D.h,1),scale=1/MAX(1.f,512*a);
  float cs=cosf(c*1.57079633f),sn=sinf(c*1.57079633f);
  FR(j,s.h)FR(i,s.w) {
    int X=i+left,Y=j+top;
    u32 *p=s.p+j*s.w+i;
    float x=X+.5f,y=Y+.5f,t;
    switch(k) {
      case F_CLOUDS:case F_DIFFCLOUDS: {
        float g=rn_fbm(x*scale,y*scale,seed,7);
        t=fx_smooth(.5f+g*(.23f+.84f*b));
        if(k==F_DIFFCLOUDS) {
          F4 d=r_in(*p),u=r_in(mix(fg,bg,rn_t(t)));
          F4 v=d*(u[3]/255)-u*(d[3]/255);
          F4 o=d*(1-u[3]/255)+u*(1-d[3]/255)+r_max(v,-v);
          o[3]=d[3]+u[3]*(1-d[3]/255);
          *p=r_out(o);
          continue;
        }
        break;
      }
      case F_FIBRES: {
        float v=y/MAX(1.f,256*a);
        float u=x+.8f*rn_noise(x*.028f,v*.15f,seed);
        t=.5f+(.22f+b)*(.72f*rn_noise(u*.86f,v,seed+1)+.27f*rn_noise(u*.2f,v*.35f,seed+2)+.14f*rn_noise(u,v*6,seed+3));
        break;
      }
      case F_WOOD: {
        float d=rn_wood(x,y,MAX(1.f,80*a),b,seed);
        *p=rn_rgb(.27f+.76f*d,.086f+.64f*d,.04f+.35f*d);
        continue;
      }
      case F_MARBLE:case F_SMOKE: {
        float u=x*scale,v=y*scale;
        float g=rn_fbm(u,v,seed,5),l=rn_fbm(u+g,v+.73f*g,seed+8,5);
        float d=rn_fbm(u+(g+.8f*l)*b,v+(l-g)*b,seed+20,6);
        if(k==F_SMOKE) {
          float r=fabsf(d*.68f+l*.46f);
          t=.09f+.62f*fx_sat(.73f-1.7f*r)+.28f/(1+500*r*r)+.28f*g;
          break;
        }
        float q=u*.72f+.34f*v+g*.42f+l*.3f+d*.25f;
        float f=fabsf(rn_frac(q)-.5f),r=fabsf(rn_frac(q*2+d*.16f)-.5f);
        float m=.9f+.09f*l+.08f*d-.37f/(1+850*f*f)-b*.45f/(1+16000*f*f)-.32f*b/(1+6500*r*r);
        *p=rn_rgb(m+.04f*g,m+.023f,m+.05f-.12f*g);
        continue;
      }
      case F_FIRE: {
        float z=MAX(.01f,a)*h,v=(h-y)/z,u=x/MAX(8.f,z*.4f);
        float g=rn_fbm(u,v*1.45f,seed,4);
        float q=rn_fbm(u*1.94f+b*g,v*1.9f+g*b,seed+8,6);
        float d=fx_sat(.89f-v+.28f*g+q*(.29f+.71f*b));
        *p=rn_rgb(.032f+2.6f*d,fx_smooth(1.52f*d-.18f),.014f+fx_smooth(d*2.38f-1.38f));
        continue;
      }
      case F_STARFIELD:*p=rn_stars(X,Y,a,b,seed);continue;
      case F_CELLS:t=rn_cells(x/MAX(1.f,256*a),y/MAX(1.f,256*a),b,seed);break;
      case F_PERLIN:t=rn_tile(rn_frac(x/w),rn_frac(y/h),MAX(1,(int)roundf(a*32)),b,seed);break;
      case F_MANDELBROT:*p=rn_fractal((x-blur_center.x*w)/w,(y-blur_center.y*h)/w,a,(int)roundf(b*240),c);continue;
      case F_GRID: {
        float n=MAX(2.f,256*a),u=rn_frac((cs*X-sn*Y)/n+.5f),v=rn_frac((sn*X+cs*Y)/n+.5f);
        float d=MIN(fabsf(u-.5f),fabsf(v-.5f))*n;
        t=fx_sat(d+.5f-MIN(16*b,n*.43f));
        break;
      }
      case F_BRICKS: {
        float n=MAX(8.f,320*a),u=x/n,v=y*2/n;
        int row=floorf(v);
        u+=.5f*(row&1);
        float g=rn_fbm(x*.11f,y*.14f,seed,4),grain=fx_rand(rn_id(X,Y,seed+3))*.07f;
        float shade=fx_rand(rn_id((int)floorf(u),row,seed+1))*.14f;
        u=rn_frac(u),v=rn_frac(v);
        float lo=MIN(u,v*.5f)*n,hi=MIN(1-u,(1-v)*.5f)*n;
        float d=MIN(lo,hi)-MIN(16*b,.19f*n)+g*1.5f;
        float relief=fx_sat(1-d*.44f)*(lo<hi?.16f:-.23f);
        float l=g*.22f+grain+shade+relief;
        u32 brick=rn_rgb(.66f+l,.29f+.73f*l,.17f+.63f*l);
        float m=.72f+g*.13f+grain-.15f*fx_sat(1+d*.7f);
        *p=mix(rn_rgb(m,m-.04f,m-.12f),brick,rn_t(.5f+d));continue;
      }
      case F_WEAVE: {
        float n=MAX(2.f,a*64),u=x/n,v=y/n;
        int side=((int)floorf(u)^(int)floorf(v))&1;
        float r=2*rn_frac(side?u:v)-1,d=2*rn_frac(side?v:u)-1;
        float g=rn_noise((side?x:y)*1.2f,(side?y:x)/n,seed);
        float shade=.37f-.59f*r*r-.35f*d*d+.18f*g-.11f*r;
        t=(side?.72f:.42f)+b*shade;
        break;
      }
      default:return 0;
    }
    *p=mix(fg,bg,rn_t(t));
  }
  return 1;
}
