static int photo_ink(int k) { return k==F_PHOTO?1:k==F_DUO?2:0; }
static float photo_blur(int k,float a,float b,float c) {
  return 60*(k==F_SHLIGHT || k==F_PORTRAIT?c:k==F_CLARITY?b:k==F_HIGHPASS?a:0);
}
static int photo_pad(int k,float a,float b,float c) {
  if(k==F_RAYS)return -1;
  if(k==F_EDGESHARP)return MAX(1,(int)roundf(8*b));
  if(k==F_DENOISE)return MAX(1,(int)roundf(4*c));
  return 3*(int)ceilf(photo_blur(k,a,b,c));
}
static F4 photo_hue(float h) {
  F4 v={0};
  FR(i,3)v[i]=fx_sat(fabsf(fmodf(h*6+6-2*i,6)-3)-1);
  return v;
}
static F4 photo_warm(float a,float b) {
  return (F4){.33f*a+.15f*b,-.21f*b,-.37f*a+.15f*b,0};
}
static F4 photo_denoise(Fx s,int x,int y,F4 u,int rad,float range) {
  F4 sum=r_all(0);
  float inv=1/(range*range),space=1.f/(rad*rad+1);
  for(int j=-rad;j<=rad;j++)for(int i=-rad;i<=rad;i++) {
    int d=i*i+j*j;
    if(d>rad*rad+1)continue;
    F4 v=fx_get(s,x+i,y+j);
    if(!v[3])continue;
    F4 diff=v*(1/v[3])-u;
    float e=(diff[0]*diff[0]+diff[1]*diff[1]+diff[2]*diff[2])*inv;
    float w=fx_sat(1-e);
    sum+=v*((1-.6f*d*space)*w*w);
  }
  return sum[3]?sum*(1/sum[3]):u;
}
static F4 photo_sharp(Fx s,int x,int y,F4 u,int r,float amount,float threshold) {
  float l=r_lum(u),lo=l,hi=l;
  F4 sum=r_all(0);
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if(i||j) {
    F4 v=fx_get(s,x+i*r,y+j*r);
    if(!v[3])continue;
    float b=r_lum(v)/v[3];
    lo=MIN(lo,b),hi=MAX(hi,b),sum+=v*(i&&j?1.f:2.f);
  }
  if(!sum[3] || hi-lo<=threshold)return u;
  float edge=fx_smooth((hi-lo-threshold)*4);
  float delta=(l-r_lum(sum)/sum[3])*amount*edge*2.4f;
  float limit=.12f*(hi-lo);
  return r_setlum(u,fx_sat(CL(l+delta,lo-limit,hi+limit)));
}
static F4 photo_flare(float x,float y,float a,float cx,float cy) {
  float dx=x-cx,dy=y-cy;
  float d=dx*dx+dy*dy;
  float bloom=1/(1+64*d);
  float core=.0032f/(.0002f+d);
  float halo=1/(1+420*(d-.08f)*(d-.08f));
  F4 v=(F4){1,.85f,.62f,0}*(core+.65f*bloom)+ (F4){.13f,.08f,.06f,0}*halo;
  static const struct { float pos,size; F4 tint; } ghost[]={
    {.36f,.085f,{.07f,.16f,.20f,0}},{.17f,.025f,{.21f,.15f,.06f,0}},
    {-.29f,.057f,{.06f,.19f,.12f,0}},{-.56f,.116f,{.16f,.08f,.03f,0}},
    {-.92f,.24f,{.07f,.14f,.18f,0}}
  };
  FR(i,LEN(ghost)) {
    float u=x-ghost[i].pos*cx,w=y-ghost[i].pos*cy,r=ghost[i].size;
    float t=(u*u+w*w)/(r*r);
    if(t<1)v+=ghost[i].tint*((.38f+.62f*t*t)*fx_smooth(8*(1-t)));
  }
  return v*(a*1.8f);
}
static void photo_rays(Fx s,float cx,float cy) {
  FR(i,s.w*s.h) {
    F4 p=r_in(s.p[i]);
    float q=fx_sat((r_lum(p)-.48f*p[3])*(1.f/120));
    s.p[i]=r_out(p*(q*q));
  }
  int mx=CL((int)roundf(cx),0,s.w-1),my=CL((int)roundf(cy),0,s.h-1);
  float step=.03899f;
  FR(pass,5) {
    FR(j,s.h) {
      int y=j<my?j:s.h-1-j+my;
      float dy=(my-y)*step;
      FR(i,s.w) {
        int x=i<mx?i:s.w-1-i+mx;
        u32 *p=s.p+y*s.w+x;
        F4 v=fx_offset(s,x,y,(mx-x)*step,dy);
        *p=r_out((r_in(*p)+v)*.5f);
      }
    }
    step*=2-step;
  }
}
static int photo_filter(int k,Fx s,int left,int top,float a,float b,float c) {
  if((k==F_EDGESHARP || k==F_CLARITY || k==F_DENOISE || k==F_RAYS || k==F_FLARE) && !a)return 1;
  float rad=photo_blur(k,a,b,c);
  int pad=photo_pad(k,a,b,c);
  Fx src=s;
  if(pad) {
    src.p=r_dup(s.p,(size_t)s.w*s.h*sizeof *s.p);
    if(!src.p)return 0;
    if(rad>0 && !fx_blur(src,rad))return free(src.p),0;
  }
  F4 ink=r_in(FX_COL[0])*(1.f/255),fill=r_in(FX_COL[1])*(1.f/255);
  F4 warm=photo_warm(k==F_PORTRAIT?b:a,k==F_PORTRAIT?0:b);
  F4 hue=photo_hue(a),high=photo_hue(b);
  float scale=1.f/MAX(1,MIN(D.w,D.h)),cx=.5f*(D.w-1),cy=.5f*(D.h-1);
  if(k==F_RAYS)photo_rays(src,cx*(1+b)-left,cy*(1+c)-top);
  FR(y,s.h)FR(x,s.w) {
    int i=y*s.w+x;
    F4 p=r_in(s.p[i]);
    float alpha=p[3];
    if(!alpha)continue;
    F4 u=p*(1/alpha),v=u;
    float l=r_lum(u),mid=4*l*(1-l);
    if(k==F_SHLIGHT || k==F_CLARITY || k==F_HIGHPASS || k==F_PORTRAIT) {
      F4 blurred=r_in(src.p[i]);
      F4 base=blurred[3]?blurred*(1/blurred[3]):u;
      float m=r_lum(base);
      if(k==F_SHLIGHT) {
        float lo=fx_smooth(1-m/.7f),hi=fx_smooth((m-.3f)/.7f);
        float t=a*lo-b*hi;
        v=r_setlum(u,fx_sat(l+t*mid*.58f));
      } else if(k==F_CLARITY) {
        float diff=l-m;
        v=r_setlum(u,fx_sat(l+diff*(1.7f*a*(1-c+c*mid)/(1+4*fabsf(diff)))));
      } else if(k==F_HIGHPASS) {
        v=.5f+((u-base)*c+(l-m)*(1-c))*(4*b);
      } else {
        float detail=fx_smooth(fabsf(l-m)*6);
        v=u+(base-u)*(a*(.64f-.5f*detail));
        v+=v*(1-v)*(.45f*a+warm);
      }
    } else switch(k) {
    case F_EDGESHARP:v=photo_sharp(src,x,y,u,pad,a,c);break;
    case F_DENOISE:v=u+(photo_denoise(src,x,y,u,pad,.015f+.8f*b)-u)*a;break;
    case F_REDEYE: {
      float neutral=(u[1]+u[2])*.5f;
      float red=u[0]-MAX(u[1],u[2]),sat=red/MAX(.05f,u[0]);
      float w=c*fx_smooth((sat-.84f+.77f*a)*5)*fx_smooth(red*7)*fx_smooth((.6f-fabsf(u[1]-u[2]))*4);
      v=u+(neutral*(1-b)-u)*w;
      break;
    }
    case F_WHITEBAL:
      v=u*(1+warm);
      if(c>.5f)v=r_setlum(v,l);
      break;
    case F_PHOTO:
      v=u*(1+(ink-1)*a);
      if(b>.5f)v=r_setlum(v,l);
      break;
    case F_SPLIT: {
      F4 tint=hue+(high-hue)*fx_smooth((l-.2f)/.6f);
      v=r_setlum(u+tint*(c*mid*.63f),l);
      break;
    }
    case F_BLEACH: {
      float t=fx_sat(l+(l-.5f)*c);
      F4 base=u+(l-u)*b;
      F4 over=t<.5f?base*(2*t):1-(1-base)*(2-2*t);
      v=u+(over-u)*a;
      break;
    }
    case F_CROSS: {
      F4 z=u*(1-u);
      F4 film=u+z*(2*u-1)*(F4){.9f,.55f,-.6f,0};
      film+=z*(F4){c*(2*l-1),.65f*c,c*(1-2*l),0};
      v=u+(film+(film-.5f)*b-u)*a;
      break;
    }
    case F_MIXGRAY:v=r_all(2*(a*u[0]+b*u[1]+c*u[2]));break;
    case F_HUERANGE: {
      float d=r_hi(u)-r_lo(u);
      if(!d)break;
      F4 diff=(u-r_lo(u))*(1/d)-hue;
      float w=fx_smooth(1-MAX(r_hi(diff),-r_lo(diff)))*fx_smooth(d*6);
      v=r_setlum(u+(u-l)*(w*b),fx_sat(l+w*c*mid*.5f));
      break;
    }
    case F_DUO: {
      float t=l-a*mid*.42f;
      t=fx_sat(t);
      F4 duo=ink+(fill-ink)*t;
      duo+=(ink*fill-duo)*(4*b*t*(1-t));
      v=u+(duo-u)*c;
      break;
    }
    case F_FLARE: {
      F4 light=photo_flare((x+left-cx)*scale,(y+top-cy)*scale,a,b*cx*scale,c*cy*scale);
      v=u+(1-u)*light;
      break;
    }
    case F_RAYS:v=u+(1-u)*r_in(src.p[i])*(a*2.f/255);break;
    }
    s.p[i]=r_out(fx_color(v*255,alpha));
  }
  if(pad)free(src.p);
  return 1;
}
