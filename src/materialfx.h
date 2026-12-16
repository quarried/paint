static int material_pattern;
static int material_ink(int k) { return k==F_TURBULENCE?2:0; }
static int material_pad(int k,float a,float b,float c) {
  (void)a,(void)b,(void)c;
  return k==F_POINTLIGHT || k==F_DIRLIGHT || k==F_SPOTLIGHT;
}
static u32 mt_julia(double x,double y,double u,double v) {
  int i=0;
  double r=x*x+y*y,trap=4;
  while(r<64 && i<108) {
    double p=x*x-y*y+u;
    y=2*x*y+v,x=p,r=x*x+y*y;
    trap=MIN(trap,r);
    i++;
  }
  if(r<64) {
    float q=sqrtf(trap);
    return rn_rgb(.04f+.3f*q,.08f+.39f*q,.14f+.36f*q);
  }
  float z=i+1-log2f(.5f*log2f(r)),t=log2f(1+MAX(z,0.f));
  float light=fx_smooth(.53f*t),phase=1.84f*t;
  return rn_rgb(.025f+light*(.49f+.48f*cosf(phase+.3f)),.07f+light*(.52f+.4f*cosf(phase+1.27f)),.13f+light*(.44f+.4f*cosf(phase+2.6f)));
}
static float mt_turbulence(float x,float y,float b,u32 seed) {
  float h=0,w=1,m=0;
  FR(i,7) {
    h+=w*fabsf(rn_noise(x,y,seed+i)),m+=w;
    float t=x;
    x=1.75f*x-1.17f*y+1.8f,y=1.17f*t+1.75f*y-2.1f;
    w*=.16f+.69f*b;
  }
  return fx_smooth(h/m*1.75f-.07f);
}
static float mt_sample(const Tip *p,int i) {
  if(!p->c)return 1-p->a[i]*(1.f/255);
  F4 v=r_in(p->c[i]);
  return (r_lum(v)+.5f*(255-v[3]))*(1.f/255);
}
static float mt_height(const Tip *p,float x,float y) {
  x-=floorf(x/p->w)*p->w,y-=floorf(y/p->h)*p->h;
  int i=CL((int)x,0,p->w-1),j=CL((int)y,0,p->h-1),r=i+1==p->w?0:i+1,d=j+1==p->h?0:j+1;
  x-=i,y-=j;
  j*=p->w,d*=p->w;
  return rn_lerp(rn_lerp(mt_sample(p,j+i),mt_sample(p,j+r),x),
                 rn_lerp(mt_sample(p,d+i),mt_sample(p,d+r),x),y);
}
static int mt_surface(Fx s,int left,int top,float scale,float relief,float angle) {
  if(!relief)return 1;
  int id=s.q->pattern;
  FxAsset *t=s.q->asset;
  const Tip *p=t?&(Tip){t->w,t->h,0,t->p}:grain_get(id?id:13);
  if(!p || !p->w || !p->h || (!p->a && !p->c))return 0;
  float co=cosf(angle),si=sinf(angle),step=1/MAX(scale,.1f);
  float d=MIN(.47f,.55f*step);
  FR(j,s.h)FR(i,s.w) {
    u32 *v=s.p+j*s.w+i;
    if(!(*v>>24))continue;
    float x=(left+i+.5f)*step-.5f,y=(top+j+.5f)*step-.5f;
    float l=mt_height(p,x-d*co,y-d*si),r=mt_height(p,x+d*co,y+d*si);
    float tone=relief*((l-r)*1.45f+.19f*(mt_height(p,x,y)-.5f));
    F4 z=r_in(*v),q=fx_straight(z);
    *v=r_out(fx_color(q+r_all(tone*255),z[3]));
  }
  return 1;
}
static void mt_row(float *r,const u32 *p,int w) {
  FR(x,w)r[x]=r_lum(r_in(p[x]))*(1.f/255);
  r[-1]=r[0],r[w]=r[w-1];
}
static int mt_light(int k,Fx s,int left,int top,float a,float b,float c) {
  int n=s.w+2,point=k==F_POINTLIGHT,spot=k==F_SPOTLIGHT;
  float *buf=malloc(sizeof(float)*3*n);
  if(!buf)return 0;
  float *up=buf+1,*mid=up+n,*down=mid+n;
  float size=MAX(1,MIN(D.w,D.h)),cx=s.q->point.x*D.w,cy=s.q->point.y*D.h;
  float co=cosf(a*3.14159265f),si=sinf(a*3.14159265f);
  float radius=point?MAX(.01f,a*2):1,z=point?radius*.54f:.42f;
  float dx=spot?co*.42f:0,dy=spot?si*.42f:0;
  float lx=co*cosf(b*1.57079633f),ly=si*cosf(b*1.57079633f),lz=sinf(b*1.57079633f);
  float cone=cosf(1.48353f*b),power=point?b*2:1;
  mt_row(up,s.p,s.w),mt_row(mid,s.p,s.w);
  FR(y,s.h) {
    mt_row(down,s.p+MIN(y+1,s.h-1)*s.w,s.w);
    FR(x,s.w) {
      u32 *p=s.p+y*s.w+x;
      if(!(*p>>24))continue;
      float nx=(2*(mid[x-1]-mid[x+1])+up[x-1]-up[x+1]+down[x-1]-down[x+1])*c;
      float ny=(2*(up[x]-down[x])+up[x-1]-down[x-1]+up[x+1]-down[x+1])*c;
      float nz=1/sqrtf(1+nx*nx+ny*ny),fall=1;
      if(point || spot) {
        lx=(cx-(x+left+.5f))/size-dx,ly=(cy-(y+top+.5f))/size-dy,lz=z;
        float q=z*z+lx*lx+ly*ly,f=1/sqrtf(q);
        lx*=f,ly*=f,lz*=f;
        if(point)fall=z*z/q;
        else {
          float cs=(z*lz-lx*dx-ly*dy)*1.6835876f;
          fall=fx_smooth((cs-cone)/(1-cone))*MIN(1.f,.36f/q);
        }
      }
      float dot=nx*lx+ny*ly;
      float diffuse=MAX(0.f,(dot+lz)*nz);
      float gloss=fx_sat((dot+lz+1)*nz/sqrtf(2+2*lz));
      gloss*=gloss,gloss*=gloss,gloss*=gloss,gloss*=gloss;
      float energy=power*fall;
      float base=point?.22f:spot?.13f:.34f,shine=energy*gloss*(.36f+.64f*fabsf(c));
      F4 v=r_in(*p),t=fx_straight(v);
      t=t*(base+energy*diffuse*(spot?1.52f:1.14f))+r_all(shine*69);
      *p=r_out(fx_color(t,v[3]));
    }
    float *tmp=up;up=mid,mid=down,down=tmp;
  }
  free(buf);
  return 1;
}
static F4 mt_grain(int k,float x,float y,F4 v,float a,float b,u32 seed) {
  u32 id=rn_id((int)x,(int)y,seed);
  float noise=fx_rand(id),mean=r_lum(v)/255;
  float contrast=1+.64f*b;
  F4 grain=r_all(noise);
  switch(k) {
    case F_SOFTGRAIN:
      grain=r_all(.42f*rn_noise(x*.39f,y*.39f,seed)+.31f*noise+.22f*fx_rand(id+1));
      break;
    case F_SPRINKLES: {
      float f=fx_sat((fabsf(noise)-.71f)*9);
      grain=(F4){fx_rand(id+1),fx_rand(id+2),fx_rand(id+3),0};
      grain=(grain+r_all(.48f*noise))*f;
      break;
    }
    case F_CLUMPGRAIN: {
      float region=rn_noise(x*.085f,y*.085f,seed);
      grain=r_all((.66f*noise+.49f*rn_noise(x*.34f,y*.34f,seed+7))*fx_smooth(.53f+region)+.38f*region);
      break;
    }
    case F_CONTRASTGRAIN:
      grain=r_all(noise<0?-.82f:.82f);
      contrast=1+2*b;
      break;
    case F_LARGEGRAIN: {
      float z=1/MAX(2.f,b*64);
      grain=r_all(.89f*rn_noise(x*z,y*z,seed)+.19f*noise);
      contrast=1.16f;
      break;
    }
    case F_STIPPLE: {
      float t=(.5f+.5f*noise)<mean?255:0;
      return v+(r_all(t)-v)*a*(.46f+.54f*b)+r_all((mean-.5f)*a*b*72);
    }
    case F_HGRAIN:case F_VGRAIN: {
      float t=k==F_HGRAIN?x:y,u=k==F_HGRAIN?y:x;
      grain=r_all(rn_noise(t/MAX(2.f,200*b),u,seed)+.16f*noise);
      contrast=1.12f;
      break;
    }
    case F_SPECKLE: {
      float g=rn_noise(x*.36f,y*.36f,seed+17)+.4f*noise;
      grain=r_all(fx_smooth((fabsf(g)-.47f)*3.1f)*(g<0?-1.1f:1.1f));
      break;
    }
  }
  return v+((v-r_all(127.5f))*(contrast-1)+grain*151)*a;
}
static int material_filter(int k,Fx s,int left,int top,float a,float b,float c) {
  if(s.w<1 || s.h<1)return 1;
  if(k==F_TEXTURIZER)return mt_surface(s,left,top,5*a,b,c*3.14159265f);
  if(k==F_POINTLIGHT || k==F_DIRLIGHT || k==F_SPOTLIGHT)return mt_light(k,s,left,top,a,b,c);
  u32 fg=premul(FX_COL[0]),bg=premul(FX_COL[1]),seed=(u32)(int)roundf(c*999)*0x9e3779b9u;
  float scale=1/MAX(4.f,a*512),zoom=3.2f*exp2f(-12*a)/MAX(1,D.w);
  FR(j,s.h)FR(i,s.w) {
    u32 *p=s.p+j*s.w+i;
    float x=i+left+.5f,y=j+top+.5f;
    if(k==F_JULIA)*p=mt_julia((x-s.q->point.x*D.w)*zoom,(y-s.q->point.y*D.h)*zoom,b,c);
    else if(k==F_TURBULENCE)*p=mix(fg,bg,rn_t(mt_turbulence(x*scale,y*scale,b,seed)));
    else if(*p>>24) {
      F4 z=r_in(*p);
      *p=r_out(fx_color(mt_grain(k,x,y,fx_straight(z),a,b,seed),z[3]));
    }
  }
  return 1;
}
