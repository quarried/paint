static int warp_ink(int k) { (void)k;return 0; }
static int warp_pad(int k,float a,float b,float c) {
  (void)c;
  switch(k) {
    case F_WAVE:return 2+ceilf(96*a);
    case F_GLASS:case F_FROST:return 2+ceilf(64*a);
    case F_OCEAN:return 2+ceilf(90*a);
    case F_DENT:return 2+ceilf(120*a);
    case F_TILEGLASS:return 2+ceilf(180*a*fabsf(b));
    case F_FACET:return 2+ceilf(145*a);
    default:return -1;
  }
}
static inline float warp_fold(float x,float n) {
  if(n<1)return 0;
  if(x>=0 && x<=n)return x;
  return fabsf(x-2*n*floorf(.5f+x/(2*n)));
}
static inline F4 warp_clear(Fx s,float x,float y) {
  float u=MIN(x+1,s.w-x),v=MIN(y+1,s.h-y);
  if(u<=0 || v<=0)return r_all(0);
  return fx_offset(s,0,0,x,y)*(MIN(1,u)*MIN(1,v));
}
static inline F4 warp_wrap(Fx s,float x,float y) {
  x=(x-floorf(x))*s.w-.5f;
  if(x>=0 && x<=s.w-1)return fx_offset(s,0,0,x,y);
  float t=x<0?x+1:x-s.w+1;
  return fx_offset(s,s.w-1,0,0,y)*(1-t)+fx_offset(s,0,0,0,y)*t;
}
static inline u32 warp_id(int x,int y,u32 seed) {
  return x*0x9e3779b1u+y*0x85ebca77u+seed*0xc2b2ae3du;
}
static inline float warp_noise(float x,float y,u32 seed) {
  int i=floorf(x),j=floorf(y);
  float u=fx_smooth(x-i),v=fx_smooth(y-j);
  float p=fx_rand(warp_id(i,j,seed)),q=fx_rand(warp_id(i+1,j,seed));
  float r=fx_rand(warp_id(i,j+1,seed)),t=fx_rand(warp_id(i+1,j+1,seed));
  return (p+(q-p)*u)*(1-v)+(r+(t-r)*u)*v;
}
static inline float warp_glass(float x,float y,float rough,u32 seed) {
  float p=warp_noise(x,y,seed);
  return p+(warp_noise(x*3.7f,y*3.7f,seed+5)-p)*rough;
}
static void warp_facets(Fx s,Fx src,int left,int top,int size,float jitter,u32 seed) {
  int x0=left/size,y0=top/size;
  for(int j=y0;j*size<top+s.h;j++)for(int i=x0;i*size<left+s.w;i++) {
    V site[9];u32 color[9];
    FR(k,9) {
      int u=i+k%3-1,v=j+k/3-1;
      u32 id=warp_id(u,v,seed);
      float x=(u+.5f+jitter*fx_rand(id))*size,y=(v+.5f+jitter*fx_rand(id+1))*size;
      site[k]=(V){x,y};
      color[k]=r_out(fx_offset(src,-left,-top,x-.5f,y-.5f));
    }
    int end=MIN((i+1)*size,left+s.w),bottom=MIN((j+1)*size,top+s.h);
    for(int y=MAX(j*size,top);y<bottom;y++)for(int x=MAX(i*size,left);x<end;x++) {
      float best=1e10f;int n=0;
      FR(k,9) {
        float u=x+.5f-site[k].x,v=y+.5f-site[k].y,d=u*u+v*v;
        if(d<best)best=d,n=k;
      }
      s.p[(y-top)*s.w+x-left]=color[n];
    }
  }
}
static int warp_filter(int k,Fx s,int left,int top,float a,float b,float c) {
  if(!a && (k==F_PINCH || k==F_SPHERE || k==F_ZIGZAG || k==F_FROST || k==F_GLASS || k==F_WAVE || k==F_OCEAN || k==F_DENT))return 1;
  if(k==F_TILEGLASS && !b)return 1;
  Fx src=s;
  src.p=r_dup(s.p,(size_t)s.w*s.h*4);
  if(!src.p)return 0;
  const float pi=3.14159265f,tau=6.2831853f;
  float angle=pi*((k==F_POLAR || k==F_KALEIDO)?b:c),co=cosf(angle),si=sinf(angle);
  float cx=s.w*.5f,cy=s.h*.5f,rad=MIN(cx,cy),rx=rad,ry=rad;
  int count=MAX(2,(int)roundf(a*32));
  float slice=tau/count,scale=MAX(.001f,c*(k==F_KALEIDO?3:2));
  u32 seed=roundf(fabsf(c)*100);
  if(k==F_FACET) {
    warp_facets(s,src,left,top,MAX(2,(int)roundf(a*96)),.3f*b,seed);
    return free(src.p),1;
  }
  if(k==F_SPHERE)rx*=1+MAX(c,0)*4,ry*=1-MIN(c,0)*4;
  float radius=MAX(.001f,k==F_ZIGZAG?c:b);
  float ix=1/(rx*radius),iy=1/(ry*radius);
  float size=MAX(2.f,b*(k==F_DENT?300:k==F_WAVE?400:96)),tile=MAX(2.f,300*a);
  FR(y,s.h) {
    FR(x,s.w) {
      int index=y*s.w+x;
      float X=x+left+.5f,Y=y+top+.5f,u=x+.5f-cx,v=y+.5f-cy;
      float dx=0,dy=0;
      switch(k) {
        case F_POLAR: {
          if(a>.5f) {
            float t=X*tau/s.w-angle,r=Y*rad*scale/s.h;
            s.p[index]=r_out(warp_clear(src,cx-.5f+r*sinf(t),cy-.5f-r*cosf(t)));
          } else {
            float d=sqrtf(u*u+v*v),alpha=fx_sat(rad*scale-d+.5f);
            if(!alpha){s.p[index]=0;continue;}
            float t=(atan2f(u,-v)+angle)/tau;
            float span=1/MAX(1.f,tau*d),py=d*s.h/(rad*scale)-.5f;
            int n=CL((int)ceilf(span*s.w),1,8);
            F4 z;
            if(n==1)z=warp_wrap(src,t,py);
            else {
              z=r_all(0);
              FR(i,n)z+=warp_wrap(src,t+span*((i+.5f)/n-.5f),py);
              z*=1.f/n;
            }
            s.p[index]=r_out(z*alpha);
          }
          continue;
        }
        case F_PINCH:case F_SPHERE:case F_ZIGZAG: {
          float r=u*u*ix*ix+v*v*iy*iy;
          if(r>=1 || r<1.e-12f)continue;
          r=sqrtf(r);
          if(k==F_ZIGZAG) {
            float t=a*1.4f*sinf(r*pi*roundf(b*32))*(1-r),cs=cosf(t),sn=sinf(t);
            dx=(cs-1)*u-sn*v,dy=sn*u+(cs-1)*v;
          } else {
            float f;
            if(k==F_PINCH) {
              float h=.93f*a*powf(1-r,1+3*c);
              f=a>0?h/(1-h):h;
            }
            else f=fabsf(a)*((a>0?asinf(r)*(2/pi):sinf(r*pi*.5f))/r-1);
            dx=u*f,dy=v*f;
          }
          break;
        }
        case F_LENS:case F_PERSPECTIVE: {
          float h=u/cx,l=v/cy;
          float bend=.28f*a*(h*h+l*l);
          float f=k==F_LENS?(bend>0?1+bend:1/(1-bend))/MAX(.01f,2*b):1/MAX(.001f,scale+.4f*(a*h+b*l));
          float shift=k==F_LENS?cy*c*.5f:0;
          s.p[index]=r_out(warp_clear(src,cx-.5f+u*f,cy-.5f+v*f+shift));
          continue;
        }
        case F_KALEIDO: {
          float t=fabsf(remainderf(atan2f(v,u)-angle,slice))+angle;
          float d=sqrtf(u*u+v*v)/scale;
          dx=d*cosf(t)-u,dy=d*sinf(t)-v;
          break;
        }
        case F_WAVE: {
          float h=96*a*sinf((co*X+si*Y)*tau/size);
          dx=-si*h,dy=co*h;
          break;
        }
        case F_GLASS:
          dx=64*a*warp_glass(X/size,Y/size,c,17);
          dy=64*a*warp_glass(X/size,Y/size,c,71);
          break;
        case F_DENT: {
          float p=X/size,q=Y/size;
          float t=warp_noise(p,q,seed)*tau;
          float d=120*a*warp_noise(p*2,q*2,seed+1);
          dx=d*cosf(t),dy=d*sinf(t);
          break;
        }
        case F_OCEAN: {
          float p=(X*co+Y*si)/size,q=(Y*co-X*si)/size;
          float h=warp_noise(p*.48f,q,19),t=warp_noise(p,q*2,39);
          float d=64*a*(.64f*sinf(q*3+h*4)+.36f*t);
          dx=co*(24*a*t)-si*d,dy=si*(24*a*t)+co*d;
          break;
        }
        case F_FROST: {
          u32 id=warp_id(x+left,y+top,seed);
          dx=64*a*fx_rand(id),dy=64*a*fx_rand(id+1);
          break;
        }
        case F_TILEGLASS: {
          float p=(X*co+Y*si)/tile,q=(Y*co-X*si)/tile;
          p-=floorf(p)+.5f,q-=floorf(q)+.5f;
          float f=b*tile*(.43f+.8f*(p*p+q*q));
          dx=f*(co*p-si*q),dy=f*(si*p+co*q);
          break;
        }
      }
      float px=warp_fold(X-.5f+dx,D.w-1),py=warp_fold(Y-.5f+dy,D.h-1);
      F4 z=fx_offset(src,-left,-top,px,py);
      if(k==F_FROST)z=z*b+r_in(src.p[index])*(1-b);
      s.p[index]=r_out(z);
    }
  }
  return free(src.p),1;
}
