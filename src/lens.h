enum { LN_GUIDES=10,LN_N=5*LN_GUIDES };
typedef struct { V p[3];int mode; } LnGuide;
typedef struct {
  LnGuide g[LN_GUIDES];
  int n,extend;
  float scale,bend,tilt,shift,roll,red,blue,light;
} Lens;
static Lens ln;
static struct { float co,si,rad; int n; V p[LN_N],d[LN_N]; } lm;
static V ln_add(V a,V b) { return (V){a.x+b.x,a.y+b.y}; }
static V ln_sub(V a,V b) { return (V){a.x-b.x,a.y-b.y}; }
static V ln_mul(V a,float s) { return (V){a.x*s,a.y*s}; }
static V ln_mix(V a,V b,float t) { return ln_add(a,ln_mul(ln_sub(b,a),t)); }
static V ln_curve(LnGuide g,float t) {
  V m=ln_mix(g.p[0],g.p[2],.5f);
  return ln_add(ln_mix(g.p[0],g.p[2],t),ln_mul(ln_sub(g.p[1],m),4*t*(1-t)));
}
static V ln_space(V p) { return (V){(p.x-.5f*D.w)/lm.rad,(p.y-.5f*D.h)/lm.rad}; }
static V ln_pixel(V p) { return (V){p.x*lm.rad+.5f*D.w,p.y*lm.rad+.5f*D.h}; }
static float ln_keystone(V p) { return .004f*(p.x*ln.shift+p.y*ln.tilt); }
static V ln_forward(V p) {
  V z=ln_space(p);
  float d=z.x*z.x+z.y*z.y;
  z=ln_mul(z,1+ln.bend*.006f*d/(1+d));
  V v={lm.co*z.x-lm.si*z.y,lm.si*z.x+lm.co*z.y};
  return ln_mul(v,1/MAX(.12f,1+ln_keystone(v)));
}
static LnGuide ln_target(LnGuide g) {
  V a=ln_forward(g.p[0]),b=ln_forward(g.p[2]),m=ln_mix(a,b,.5f);
  float r=.5f*hypotf(a.x-b.x,a.y-b.y);
  if(g.mode==1)a.y=b.y=m.y,a.x=m.x+copysignf(r,a.x-b.x),b.x=2*m.x-a.x;
  if(g.mode==2)a.x=b.x=m.x,a.y=m.y+copysignf(r,a.y-b.y),b.y=2*m.y-a.y;
  return (LnGuide){{a,m,b},g.mode};
}
static float ln_kernel(V a,V b) {
  V d=ln_sub(a,b);
  return 1/(1+5*(d.x*d.x+d.y*d.y));
}
static void ln_solve(void) {
  float t=ln.roll*.0174532925f;
  lm.co=cosf(t),lm.si=sinf(t),lm.rad=.5f*hypotf(D.w,D.h),lm.n=0;
  FR(i,ln.n) {
    LnGuide g=ln_target(ln.g[i]);
    FR(j,5) {
      int k=lm.n++;
      lm.p[k]=ln_curve(g,j*.25f);
      lm.d[k]=ln_sub(ln_forward(ln_curve(ln.g[i],j*.25f)),lm.p[k]);
    }
  }
  int active=0;
  FR(i,lm.n)if(fabsf(lm.d[i].x)+fabsf(lm.d[i].y)>1e-6f)active=1;
  if(!active){lm.n=0;return;}
  double a[LN_N][LN_N+2];int n=lm.n;
  FR(i,n) {
    FR(j,n)a[i][j]=ln_kernel(lm.p[i],lm.p[j]);
    a[i][i]+=.00004,a[i][n]=lm.d[i].x,a[i][n+1]=lm.d[i].y;
  }
  FR(i,n) {
    double f=1/a[i][i];
    for(int j=i;j<n+2;j++)a[i][j]*=f;
    FR(k,n)if(k!=i) {
      double u=a[k][i];
      for(int j=i;j<n+2;j++)a[k][j]-=u*a[i][j];
    }
  }
  FR(i,n)lm.d[i]=(V){a[i][n],a[i][n+1]};
}
static V ln_source(V p) {
  V v=ln_mul(ln_space(p),100/ln.scale),z=v;
  FR(i,lm.n)z=ln_add(z,ln_mul(lm.d[i],ln_kernel(lm.p[i],v)));
  z=ln_mul(z,1/MAX(.08f,1-ln_keystone(z)));
  if(ln.bend) {
    float d=z.x*z.x+z.y*z.y,k=.006f*ln.bend,f=1;
    FR(i,5) {
      float t=f*f*d,u=k*t/(1+t);
      f-=(f*(1+u)-1)/(1+u+2*u/(1+t));
    }
    z=ln_mul(z,f);
  }
  return ln_pixel((V){lm.co*z.x+lm.si*z.y,lm.co*z.y-lm.si*z.x});
}
static void ln_fit(void) {
  ln_solve();
  int lo=25,hi=400;
  while(lo<hi) {
    int mid=(lo+hi)/2;
    ln.scale=mid;
    int ok=1;
    FR(i,65)FR(j,4) {
      float t=i/64.f;
      V p=ln_source((V){.5f+(D.w-1)*(j&1?t:j>>1),.5f+(D.h-1)*(j&1?j>>1:t)});
      if(p.x<.49f || p.y<.49f || p.x>D.w-.49f || p.y>D.h-.49f)ok=0;
    }
    if(ok)hi=mid;else lo=mid+1;
  }
  ln.scale=hi;
}
static inline F4 ln_read(V p) {
  float x=p.x-.5f,y=p.y-.5f;
  if(ln.extend)x=CL(x,0,D.w-1),y=CL(y,0,D.h-1);
  else if(x<=-1 || y<=-1 || x>=D.w || y>=D.h)return r_all(0);
  int i=(int)floorf(x),j=(int)floorf(y);
  const u32 *s=r_op.img+(size_t)(j+1)*(D.w+2)+i+1;
  x-=i,y-=j;
  return (r_in(s[0])*(1-x)+r_in(s[1])*x)*(1-y)+(r_in(s[D.w+2])*(1-x)+r_in(s[D.w+3])*x)*y;
}
static inline F4 ln_sample(V p) {
  F4 v=ln_read(p);
  if(ln.red || ln.blue || ln.light) {
    V d=ln_space(p);
    if(ln.red)v[0]=fx_straight(ln_read(ln_add(p,ln_mul(d,ln.red))))[0]*v[3]/255;
    if(ln.blue)v[2]=fx_straight(ln_read(ln_add(p,ln_mul(d,ln.blue))))[2]*v[3]/255;
    if(ln.light)v=fx_color(fx_straight(v)*MAX(0,1+.01f*ln.light*(d.x*d.x+d.y*d.y)),v[3]);
  }
  return v;
}
static int ln_render(void) {
  int step=CL(MIN(D.w,D.h)/64,1,16),cols=(D.w+step-1)/step+1;
  V *grid=malloc(2*cols*sizeof *grid);
  if(!grid)return 0;
  V *a=grid,*b=grid+cols;
  for(int y=0;y<D.h;y+=step) {
    int h=MIN(step,D.h-y);
    FR(j,cols) {
      float x=MIN(j*step,D.w)+.5f;
      if(!y)a[j]=ln_source((V){x,.5f});
      b[j]=ln_source((V){x,y+h+.5f});
    }
    FR(row,h) {
      int Y=y+row;
      float t=(float)row/h;
      for(int x=0;x<D.w;) {
        int j=x/step,start=j*step,w=MIN(step,D.w-start),m=MIN(start+w-x,TS-x%TS);
        V u=ln_mix(a[j],b[j],t),v=ln_mix(a[j+1],b[j+1],t);
        u8 buf[TS];const u8 *mask=D.sel?r_cov(D.sel,x,Y,m,buf):0;
        u32 *out=0;
        FR(i,m) {
          if(mask && !mask[i])continue;
          int X=x+i;
          u32 src=r_op.img[(Y+1)*(D.w+2)+X+1];
          F4 z=ln_sample(ln_mix(u,v,(X-start)/(float)w));
          if(LY.alock)z=fx_color(fx_straight(z),src>>24);
          u32 p=mask?mix(src,r_out(z),mask[i]):r_out(z);
          if(p==src)continue;
          if(!out && !(out=tile_own(r_op.c,x/TS,Y/TS)))return free(grid),0;
          out[Y%TS*TS+X%TS]=p;
        }
        x+=m;
      }
    }
    V *tmp=a;a=b;b=tmp;
  }
  return free(grid),1;
}
