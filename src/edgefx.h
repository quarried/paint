static int edge_ink(int k) { (void)k;return 0; }
static float edge_blur(int k,float a,float b,float c) {
  return k==F_PGLOW?a*60:k==F_DIFFGLOW?2+b*12:k==F_GLOWEDGE?c*12:0;
}
static int edge_pad(int k,float a,float b,float c) {
  int halo=3*(int)ceilf(edge_blur(k,a,b,c));
  if(k==F_GLOWEDGE || k==F_TONEOUT)return halo+MAX(1,(int)roundf(a*16));
  if(k==F_RELIEF)return MAX(1,(int)roundf(c*16))+1;
  if(k==F_DIREC || k==F_DEINTER)return 1;
  return halo;
}
static void edge_field(Fx s,int top,int even,int interpolate) {
  if(s.h<2)return;
  for(int y=1-((top+even)&1);y<s.h;y+=2) {
    u32 *d=s.p+(size_t)s.w*y;
    const u32 *p=y?d-s.w:d+s.w,*q=y==s.h-1?d-s.w:d+s.w;
    if(!interpolate || p==q)memcpy(d,even?q:p,s.w*sizeof *d);
    else FR(x,s.w)d[x]=r_out((r_in(p[x])+r_in(q[x]))*.5f);
  }
}
static F4 edge_ntsc(F4 u,float amount) {
  float y=r_lum(u),i=.596f*u[0]-.274f*u[1]-.322f*u[2],q=.211f*u[0]-.523f*u[1]+.312f*u[2];
  float level=7.5f+92.5f*y,chroma=92.5f*sqrtf(i*i+q*q);
  float ceiling=MIN(50.f,MIN(110-level,level+20));
  return chroma>ceiling?u+(y-u)*(amount*(1-ceiling/chroma)):u;
}
static F4 edge_sample(F4 p,F4 fallback) {
  return p[3]>0?p*(1/p[3]):fallback;
}
static F4 edge_range(Fx s,int x,int y,int width,F4 u) {
  F4 lo=u,hi=u;
  for(int i=1;i<=width;i++) {
    F4 l=edge_sample(fx_get(s,x-i,y),u),r=edge_sample(fx_get(s,x+i,y),u);
    F4 t=edge_sample(fx_get(s,x,y-i),u),b=edge_sample(fx_get(s,x,y+i),u);
    lo=r_min(lo,r_min(r_min(l,r),r_min(t,b)));
    hi=r_max(hi,r_max(r_max(l,r),r_max(t,b)));
  }
  return hi-lo;
}
static F4 edge_direction(Fx s,int x,int y,float dx,float dy,F4 u) {
  F4 gx=r_all(0),gy=r_all(0);
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if(i || j) {
    F4 v=edge_sample(fx_get(s,x+i,y+j),u);
    gx+=v*(j?3.f*i:10.f*i),gy+=v*(i?3.f*j:10.f*j);
  }
  return (gx*dx+gy*dy)*(1.f/16);
}
static int edge_filter(int k,Fx s,int left,int top,float a,float b,float c) {
  if(k==F_DEINTER)return edge_field(s,top,a>.5f,b>.5f),1;
  int width=MAX(1,(int)roundf(a*16));
  float rad=edge_blur(k,a,b,c);
  float dx=cosf(a*3.14159265f),dy=-sinf(a*3.14159265f);
  if(k==F_RELIEF)dx*=MAX(1,roundf(c*16)),dy*=MAX(1,roundf(c*16));
  Fx src=s;
  if(edge_pad(k,a,b,c)) {
    src.p=r_dup(s.p,(size_t)s.w*s.h*sizeof *s.p);
    if(!src.p)return 0;
    if(rad>0 && !fx_blur(src,rad))return free(src.p),0;
  }
  FR(y,s.h)FR(x,s.w) {
    int i=y*s.w+x;
    F4 p=r_in(s.p[i]);
    if(!p[3])continue;
    F4 u=p*(1/p[3]),v=u;
    switch(k) {
    case F_NTSC:v=edge_ntsc(u,a);break;
    case F_RELIEF: {
      F4 q=edge_sample(fx_offset(src,x,y,dx,dy),u),t=edge_sample(fx_offset(src,x,y,-dx,-dy),u);
      v=u+(q-t)*(b*1.8f);
      break;
    }
    case F_DIREC: {
      F4 d=edge_direction(src,x,y,dx,dy,u);
      v=(r_lum(d)*(1-c)+d*c)*(b*3);
      break;
    }
    case F_TONEOUT:case F_GLOWEDGE: {
      F4 q=edge_sample(r_in(src.p[i]),u);
      F4 d=edge_range(src,x,y,width,q);
      if(k==F_TONEOUT) {
        float contrast=.5f*(r_hi(d)+r_lum(d));
        F4 t=r_min(r_all(1),r_max(r_all(0),(contrast*(1-c)+d*c)*(b*3.2f)-(1-b)*.65f));
        v=1-t*t*(3-2*t);
      } else {
        F4 neon=d*(b*5.2f);
        v=neon*(1.6f/(1+neon));
      }
      break;
    }
    case F_DIFFGLOW: {
      F4 q=edge_sample(r_in(src.p[i]),u);
      float l=r_lum(q);
      float grain=fx_rand((u32)(x+left)*0x9e3779b9u^(u32)(y+top)*0xc2b2ae35u);
      float light=fx_smooth((l-.86f*c)*1.65f);
      float w=fx_sat(light*(1.35f*b)+grain*a*(.12f+.42f*light));
      v=u+(1-u)*w;
      break;
    }
    case F_PGLOW: {
      F4 q=edge_sample(r_in(src.p[i]),u);
      q=r_min(r_all(1),r_max(r_all(0),(q-.5f)*(1+c)+(.5f+b*.5f)));
      v=u+(1-u)*q;
      break;
    }
    }
    s.p[i]=r_out(fx_color(v*255,p[3]));
  }
  if(src.p!=s.p)free(src.p);
  return 1;
}
