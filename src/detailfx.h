static int detail_ink(int k) { (void)k;return 0; }
static int detail_pad(int k,float a,float b,float c) {
  (void)a;
  if(k==F_AVERAGE)return -1;
  if(k==F_DESPECKLE)return MAX(1,(int)roundf(4*c));
  if(k==F_SMARTSHARP)return 9*(int)ceilf(6*b);
  return 0;
}
static void dt_average(Fx s,int left,int top,float a) {
  u64 sum[4]={0};
  FR(y,s.h)for(int x=0;x<s.w;x+=TS) {
    int n=MIN(TS,s.w-x);u8 buf[TS];
    const u8 *m=D.sel?r_cov(D.sel,left+x,top+y,n,buf):0;
    FR(i,n) {
      u32 p=s.p[y*s.w+x+i],w=m?m[i]:255;
      FR(j,4)sum[j]+=CH(p,j)*w;
    }
  }
  if(!sum[3])return;
  F4 color=r_all(255);
  FR(j,3)color[j]=255.*sum[j]/sum[3];
  FR(i,s.w*s.h)if(s.p[i]) {
    F4 p=r_in(s.p[i]);
    s.p[i]=r_out(p*(1-a)+color*(a*p[3]/255));
  }
}
static int dt_despeckle(Fx s,float a,float b,int passes) {
  size_t size=(size_t)s.w*s.h*4;
  u32 *base=s.p,*p=malloc(size);if(!p)return 0;
  float limit=MAX(1.f,10000*b*b);
  FR(pass,passes) {
    FR(y,s.h)FR(x,s.w) {
      int i=y*s.w+x;
      F4 v=r_in(s.p[i]);
      if(!v[3]){p[i]=0;continue;}
      F4 z=fx_straight(v),local=r_all(0),sum=local,sq=local;
      FR(j,9)if(j!=4) {
        F4 t=fx_get(s,x+j%3-1,y+j/3-1),u=fx_straight(t),d=u-z;
        sum+=t,sq+=u*t;
        float f=fx_sat(1-r_hi(d*d)/limit);
        local+=t*f*f;
      }
      if(sum[3]>v[3]*4 && local[3]<v[3]*.25f) {
        F4 avg=fx_straight(sum);
        if(r_hi(sq*(255/sum[3])-avg*avg)<limit)local=sum;
      }
      F4 u=fx_straight(local*2+v);
      p[i]=r_out(fx_color(z+(u-z)*a,v[3]));
    }
    u32 *tmp=p;p=s.p;s.p=tmp;
  }
  if(s.p!=base)memcpy(base,s.p,size),p=s.p;
  return free(p),1;
}
static int dt_sharpen(Fx s,float a,float r,float noise) {
  if(!r)return 1;
  size_t size=(size_t)s.w*s.h*4;
  u32 *src=r_dup(s.p,size);
  Fx t={s.w,s.h,malloc(size)};
  if(!src || !t.p)return free(src),free(t.p),0;
  FR(step,3) {
    memcpy(t.p,s.p,size);
    if(!fx_blur(t,r))return free(src),free(t.p),0;
    FR(i,s.w*s.h)if(src[i] && t.p[i]) {
      F4 p=r_in(src[i]),v=r_in(s.p[i]),d=fx_straight(p)-fx_straight(r_in(t.p[i]));
      float gain=.7f*fx_sat(1-400*noise*noise/MAX(1.f,r_hi(d*d)));
      F4 z=fx_straight(v)+d*gain;
      if(step==2) {
        int x=i%s.w,y=i/s.w;
        F4 lo=fx_straight(p),hi=lo;
        z=lo+(z-lo)*(3*a);
        FR(j,9)if(j!=4) {
          u32 px=src[CL(y+j/3-1,0,s.h-1)*s.w+CL(x+j%3-1,0,s.w-1)];
          if(px){F4 u=fx_straight(r_in(px));lo=r_min(lo,u),hi=r_max(hi,u);}
        }
        z=r_min(r_max(z,lo),hi);
      }
      s.p[i]=r_out(fx_color(z,p[3]));
    }
  }
  return free(src),free(t.p),1;
}
static u8 *dt_shot(float a) {
  u8 *lut=calloc(256,256);if(!lut)return 0;
  float scale=exp2f(12*(1-a))/255;
  for(int i=1;i<256;i++) {
    float lambda=i*scale,weight=1,total=0,cdf[1024];
    int lo=(int)lambda,n=0;
    while(lo && weight>1e-8f)weight*=lo--/lambda;
    do {
      total+=weight,cdf[n++]=total,weight*=lambda/(lo+n);
    } while(n<LEN(cdf) && (lo+n<lambda || weight>1e-8f));
    int t=0;
    FR(j,256) {
      while(t+1<n && cdf[t]<(j+.5f)*(total/256))t++;
      lut[i*256+j]=MIN(255.f,(lo+t)/scale+.5f);
    }
  }
  return lut;
}
static inline float dt_sample(int k,u32 key,float a,const u8 *shot,float v) {
  float u=fx_rand(key);
  if(shot)return shot[(int)(v+.5f)*256+CL((int)(128+128*u),0,255)]-v;
  if(k==F_GAUSSNOISE)u=.5f*sqrtf(-2*logf(MAX(1e-8f,.5f+.5f*u)))*cosf(3.14159265f*fx_rand(key+0x9e3779b9u));
  return u*a*255;
}
static int detail_filter(int k,Fx s,int left,int top,float a,float b,float c) {
  if(!a)return 1;
  if(k==F_AVERAGE)return dt_average(s,left,top,a),1;
  if(k==F_DESPECKLE)return dt_despeckle(s,a,b,detail_pad(k,a,b,c));
  if(k==F_SMARTSHARP)return dt_sharpen(s,a,b*6,c);
  u8 *lut=k==F_SHOTNOISE?dt_shot(a):0;
  if(k==F_SHOTNOISE && !lut)return 0;
  float coverage=k==F_IMPULSE?a:c,gain=1/sqrtf(b*b+(1-b)*(1-b));
  FR(y,s.h)FR(x,s.w) {
    int i=y*s.w+x;
    if(!s.p[i])continue;
    u32 key=(x+left)*0xb5297a4du+(y+top)*0x68e31da4u+0x1b56c4e9u;
    if(coverage<1 && .5f+.5f*fx_rand(key^0x13ab304du)>=coverage)continue;
    F4 p=r_in(s.p[i]),z=fx_straight(p);
    if(k==F_IMPULSE)z=z*(1-c)+r_all(.5f+.5f*fx_rand(key)<b?255*c:0);
    else {
      float mono=b==1?0:dt_sample(k,key,a,lut,r_lum(z));
      FR(j,3) {
        float rgb=b?dt_sample(k,key+0xd1b54a35u*(j+1),a,lut,z[j]):0;
        z[j]+=((1-b)*mono+b*rgb)*gain;
      }
    }
    s.p[i]=r_out(fx_color(z,p[3]));
  }
  return free(lut),1;
}
