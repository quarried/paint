static F4 l_lab(u32);
static inline float l_linear(float);
static inline F4 l_oklab(F4,int),l_rgb(F4);
static F4 map_lab(u32 c) {
  static float lut[256];
  if(!lut[255])FR(i,256)lut[i]=l_linear(i/255.f);
  return l_oklab((F4){lut[CH(c,0)],lut[CH(c,1)],lut[CH(c,2)],(c>>24)/255.f},1);
}
static u32 map_srgb(F4 v) {
  static float cut[256];static u8 guess[4096];
  if(!cut[255]) {
    FR(i,256)cut[i]=l_linear((i+.5f)/255.f);
    int j=0;FR(i,4096) { if(i/4096.f>=cut[j])j++;guess[i]=j; }
  }
  F4 p=l_rgb(v);
  FR(i,3) {
    int j=guess[CL((int)(p[i]*4096),0,4095)];
    p[i]=j+(p[i]>=cut[j]);
  }
  p[3]=v[3]*255;
  return r_out(p);
}
static int map_ink(int k) { return k==F_REPLACE?2:k==F_CMY || k==F_GRAYALPHA; }
static int map_pad(int k,float a,float b,float c) {
  (void)a,(void)b,(void)c;
  return k==F_FLOYD || k==F_ALPHAGRAY || k==F_MATCHCOLOUR?-1:0;
}
static void map_alpha(int k,Fx s,float a,int inv,int ink) {
  F4 fg=r_in(FX_COL[0]);
  FR(i,s.w*s.h) {
    F4 p=r_in(s.p[i]),v;
    if(k==F_ALPHAGRAY) {
      v=r_all(inv?255-p[3]:p[3]),v[3]=255;
    } else {
      float m=r_lum(p);
      v=fx_color(ink?fg:fx_straight(p),inv?p[3]-m:m);
    }
    s.p[i]=r_out(p+(v-p)*a);
  }
}
static F4 map_texel(Fx t,float x,float y,float sx,float sy) {
  if(sx<=1 && sy<=1)return fx_offset(t,0,0,x-.5f,y-.5f);
  float w=MAX(1.f,sx),h=MAX(1.f,sy);
  x-=w*.5f,y-=h*.5f;
  F4 z={0};
  for(int j=(int)floorf(y);j<y+h;j++) {
    F4 row={0};
    for(int i=(int)floorf(x);i<x+w;i++)row+=fx_get(t,i,j)*(MIN(x+w,i+1)-MAX(x,i));
    z+=row*(MIN(y+h,j+1)-MAX(y,j));
  }
  return z/(w*h);
}
static void map_apply(Fx s,Surf t,int lum,int inv,int replace,float opacity,R rect) {
  float sx=(float)t.w/(rect.x1-rect.x0),sy=(float)t.h/(rect.y1-rect.y0);
  int aligned=rect.x0==0 && rect.y0==0 && s.w==t.w && s.h==t.h && sx==1 && sy==1;
  FR(y,s.h)FR(x,s.w) {
    int i=y*s.w+x;
    if(!s.p[i])continue;
    F4 z=aligned?r_in(t.p[i]):map_texel((Fx){t.w,t.h,t.p},(x-rect.x0+.5f)*sx,(y-rect.y0+.5f)*sy,sx,sy);
    float m=lum?r_lum(z):z[3];
    if(inv)m=255-m;
    F4 p=r_in(s.p[i]);
    s.p[i]=r_out(replace?p*(m/p[3]):p*(1+opacity*(m/255-1)));
  }
}
typedef struct { double n,sum[3],sq[3]; } MFStats;
static void map_stats(MFStats *z,Fx s,int left,int top,int mask) {
  u32 prev=0; F4 v={0};
  FR(y,s.h)for(int x=0;x<s.w;x+=TS) {
    int n=MIN(TS,s.w-x);
    u8 buf[TS];const u8 *m=mask?r_cov(D.sel,left+x,top+y,n,buf):0;
    FR(i,n) {
      u32 p=s.p[y*s.w+x+i];
      int w=(p>>24)*(m?m[i]:255);
      if(!w)continue;
      if(prev!=p)prev=p,v=map_lab(unpremul(p));
      z->n+=w;
      FR(j,3) { double f=v[j]*w;z->sum[j]+=f,z->sq[j]+=f*v[j]; }
    }
  }
}
static int map_match(Fx s,int left,int top,int below,float strength,float contrast) {
  MFStats from={0},to={0};
  if(!strength)return 1;
  if(below) {
    u32 *p=r_sample(D.lay-1);
    if(!p)return 0;
    map_stats(&to,(Fx){D.w,D.h,p},0,0,0);
    free(p);
  } else {
    u32 size=GRID(r_cb.c);int w=size&65535;
    FR(i,w*(int)(size>>16))if(r_cb.c->t[i]) {
      u32 tmp[TS*TS],*p=r_cb.c->t[i]->px;
      if(r_cb.nfx)memcpy(tmp,p,sizeof tmp),fx_run(r_cb.fx,r_cb.nfx,tmp,TS,TS,i%w*TS,i/w*TS),p=tmp;
      map_stats(&to,(Fx){TS,TS,p},0,0,0);
    }
  }
  if(!to.n)return toast("Reference image is empty"),1;
  map_stats(&from,s,left,top,D.sel!=0);
  if(!from.n)return 1;
  F4 scale={1,1,1,1},shift={0};
  FR(i,3) {
    double x=from.sum[i]/from.n,y=to.sum[i]/to.n;
    double a=from.sq[i]/from.n-x*x,b=to.sq[i]/to.n-y*y;
    float ratio=a<1e-8?1:MIN(5,sqrt(MAX(0,b)/a));
    scale[i]+=strength*contrast*(ratio-1);
    shift[i]=strength*(y-x)+x*(1-scale[i]);
  }
  u32 prev=0,q=0;
  FR(i,s.w*s.h)if(s.p[i]) {
    u32 p=s.p[i];
    if(prev!=p) {
      prev=p;
      F4 v=map_lab(unpremul(p))*scale+shift;
      v[0]=fx_sat(v[0]);
      q=premul(map_srgb(v));
    }
    s.p[i]=q;
  }
  return 1;
}
static int map_ref(int k,Fx s,int left,int top,float a,float b,float c) {
  int below=k==F_LAYERALPHA || (k==F_MATCHCOLOUR && c>.5f);
  if(below && (!D.s || D.lay<=0 || D.lay>=CS.nl || CS.l[D.lay-1].depth!=LY.depth))
    return toast("Choose a layer with another layer below it"),1;
  if(!below && !r_cb.c)return toast("Copy pixels in Paint first"),1;
  if(k==F_MATCHCOLOUR)return map_match(s,left,top,below,a,b);
  R dst={0,0,s.w,s.h};
  M m=r_op.mi;m.e-=left,m.f-=top;
  int w=s.w,h=s.h;
  if(!below) {
    R src=r_bounds(r_cb.c);
    if(empty(src))return toast("Copy pixels in Paint first"),1;
    if(c>.5f) {
      R box=r_bbox(r_cb.m,src);
      if(empty(box))return 1;
      if(!empty(r_op.box))dst=(R){r_op.box.x0-left,r_op.box.y0-top,r_op.box.x1-left,r_op.box.y1-top};
      m=ID,m.e=-box.x0,m.f=-box.y0;
      w=box.x1-box.x0,h=box.y1-box.y0;
    }
    m=mul(m,r_cb.m);
  }
  Surf t=r_surf(w,h);
  if(!t.p)return 0;
  if(below)r_item(CS.l,r_block(D.lay-1),D.lay-1,D.f,m,255,0,0,&t);
  else r_draw(r_cb.c,m,1,&t,r_cb.fx,r_cb.nfx);
  if(io_ok())map_apply(s,t,(below?b:a)>.5f,(below?c:b)>.5f,!below,below?a:1,dst);
  return free(t.p),io_ok();
}
typedef struct { u8 n,index[8]; } MFCell;
static inline int map_dist(u32 a,u32 b) {
  int r=(int)CH(a,0)-(int)CH(b,0),g=(int)CH(a,1)-(int)CH(b,1),z=(int)CH(a,2)-(int)CH(b,2);
  return 3*r*r+6*g*g+2*z*z;
}
static int map_near(const Color *p,int n,MFCell *grid,u32 c) {
  if(!grid)return lib_nearest(c);
  MFCell *cell=grid+((CH(c,0)>>4)|(c&0xf000)>>8|(c&0xf00000)>>12);
  if(!cell->n) {
    u32 v=(c&0xf0f0f0)|0x080808,q=p[lib_nearest(v)].c;
    int d=map_dist(v,q);
    FR(i,n) {
      u32 z=p[i].c;
      int r=abs((int)CH(z,0)-(int)CH(q,0)),g=abs((int)CH(z,1)-(int)CH(q,1)),b=abs((int)CH(z,2)-(int)CH(q,2));
      if(map_dist(v,z)-d>16*(3*r+6*g+2*b))continue;
      if(++cell->n>LEN(cell->index))break;
      cell->index[cell->n-1]=i;
    }
  }
  if(cell->n>LEN(cell->index))return lib_nearest(c);
  int pick=cell->index[0];
  if(cell->n>1) {
    int best=map_dist(c,p[pick].c);
    for(int i=1;i<cell->n;i++) {
      int j=cell->index[i],d=map_dist(c,p[j].c);
      if(d<best)best=d,pick=j;
    }
  }
  return pick;
}
static int map_grid(Fx s,int n) { return n>=12 && n<=256 && s.w*s.h>=32768 ? 4096 : 0; }
static int map_index(u32 p,int n) {
  float y=fx_sat(map_lab(p)[0])*(n-1)+.5f;
  if(fabsf(y-roundf(y))<1e-6f*n)y=fx_sat(l_lab(p)[0])*(n-1)+.5f;
  return (int)y;
}
static u32 map_replace(u32 p,F4 fg,F4 bg,float near,float soft,int light) {
  F4 v=map_lab(unpremul(p)),d=v-fg;
  float r=sqrtf(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
  if(r>near+soft)return p;
  float m=r<=near?1:1-fx_smooth((r-near)/soft);
  bg[3]=v[3];
  if(light)bg[0]=v[0];
  return premul(map_srgb(v+(bg-v)*m));
}
static u32 map_inks(u32 p,F4 fg,F4 ink) {
  F4 u=r_in(p),v=fx_straight(u)*(1.f/255);
  float hi=r_hi(v),lo=r_lo(v),a=r_hi(fg),b=r_lo(fg),k;
  if(a-b>.1f) {
    F4 d=(fg-b)*((hi-lo)/(a-b))-(v-lo);
    k=hi-lo-MAX(r_hi(d),-r_lo(d));
  } else k=a<.25f?1-2*hi:a>.75f?2*lo-1:1-fabsf(hi+lo-1);
  if(k<=0)return p;
  F4 q=r_max(ink,r_all(0))*u+r_min(ink,r_all(0))*(u[3]-u);
  return r_out(u-q*k);
}
static int map_paint(int k,Fx s,float a,float b,float c) {
  F4 ink={a,b,c},bg={0},fg=r_in(FX_COL[0])/255;
  const Color *pal=0;
  int n=0;
  if(k==F_REPLACE)fg=map_lab(FX_COL[0]),bg=map_lab(FX_COL[1]);
  if(k==F_PALETTEMAP && (!a || !(n=lib_palette(&pal))))return 1;
  if(n && b<=.5f && (lib_nearest(pal[0].c),!io_ok()))return 0;
  int count=b>.5f?0:map_grid(s,n);
  MFCell *grid=count?calloc(count,sizeof *grid):0;
  if(count && !grid)return 0;
  u32 prev=0,q=0;
  FR(i,s.w*s.h)if(s.p[i]) {
    u32 p=s.p[i];
    if(prev!=p) {
      prev=p;
      if(k==F_REPLACE)q=map_replace(p,fg,bg,a,b,c>.5f);
      else if(k==F_CMY)q=map_inks(p,fg,ink);
      else {
        u32 z=unpremul(p);
        int ix=b>.5f?map_index(z,n):map_near(pal,n,grid,z);
        F4 v=fx_color(r_in(pal[c>.5f?n-ix-1:ix].c),p>>24);
        q=r_out(r_in(p)*(1-a)+v*a);
      }
    }
    s.p[i]=q;
  }
  return free(grid),1;
}
static int map_floyd(Fx s,int left,int top,int levels,float amount,int usepal) {
  const Color *pal=0;
  int np=usepal?lib_palette(&pal):0,cells=map_grid(s,np);
  if(usepal && !np)return 1;
  if(np && (lib_nearest(pal[0].c),!io_ok()))return 0;
  int w=s.w,n=w+2;
  F4 *err=calloc(1,(size_t)n*2*sizeof(F4)+cells*sizeof(MFCell)+(D.sel?w:0));
  if(!err)return 0;
  MFCell *grid=(MFCell *)(err+n*2);
  FR(y,s.h) {
    const u8 *m=D.sel?r_cov(D.sel,left,top+y,w,(u8 *)(grid+cells)):0;
    int rev=(y+top)&1,dx=rev?-1:1;
    F4 *line=err+n*rev+1,*next=err+n*(1-rev)+1;
    memset(next-1,0,n*sizeof(F4));
    for(int x=rev?w-1:0;(u32)x<(u32)w;x+=dx) {
      u32 *p=s.p+y*w+x;
      if(!*p || (m&&!m[x]))continue;
      F4 u=r_in(*p),v=r_min(r_max(u+line[x],r_all(0)),r_all(u[3])),q;
      if(pal)q=fx_color(r_in(pal[map_near(pal,np,cells?grid:0,r_out(fx_straight(v)))].c),u[3]);
      else {
        float t=(levels-1)/u[3];
        q=__builtin_convertvector(__builtin_convertvector(v*t+.5f,I4),F4)/t;
      }
      q[3]=u[3],*p=r_out(q);
      F4 d=(v-q)*(amount*(m?m[x]/255.f:1)*(1.f/16));
      line[x+dx]+=7*d,next[x-dx]+=3*d,next[x]+=5*d,next[x+dx]+=d;
    }
  }
  return free(err),1;
}
static int map_filter(int k,Fx s,int left,int top,float a,float b,float c) {
  if(!s.p || s.w<=0 || s.h<=0)return 0;
  switch(k) {
    case F_GRAYALPHA:case F_ALPHAGRAY:map_alpha(k,s,a,b>.5f,c>.5f);return 1;
    case F_PASTEALPHA:case F_LAYERALPHA:case F_MATCHCOLOUR:return map_ref(k,s,left,top,a,b,c);
    case F_FLOYD:return map_floyd(s,left,top,MAX(2,(int)roundf(a*32)),b,c>.5f);
    default:return map_paint(k,s,a,b,c);
  }
}
