static int print_ink(int k) {
  return k==F_DARKSTROKES||k==F_INKOUTLINES||(k>=F_BASRELIEF&&k<=F_RETICULATION)?2:0;
}
static float pf_blur(int k,float a,float b,float c) {
  switch(k) {
    case F_PLASTIC:return .35f+c*4;
    case F_DAUBS:return .15f+(1-b)*a*6;
    case F_FRESCO:return .3f+(1-b)*a*5;
    case F_BASRELIEF: case F_CHROME:return .35f+b*b*5;
    case F_COAL:return .4f+a*5;
    case F_STAMP:return .25f+b*2.35f;
    case F_CONTE: case F_NOTEPAPER:return 1;
    case F_PLASTER:return .4f+b*b*6;
    case F_WATERPAPER:return .7f+a*5;
    default:return 0;
  }
}
static int print_pad(int k,float a,float b,float c) {
  float d=pf_blur(k,a,b,c);
  int p=d>0?(int)ceilf(d*3)+3:0;
  switch(k) {
    case F_DAUBS: case F_FRESCO:return p+2*art_px(a,40)+2;
    case F_PASTELS: case F_SMUDGE:return art_px(a,36)+1;
    case F_UNDERPAINT:return art_px(a,24);
    case F_DARKSTROKES: case F_HALFPAT: case F_RETICULATION:return 0;
    case F_INKOUTLINES: case F_COAL:return p+art_px(a,16)+1;
    case F_WATERPAPER:return p+art_px(a,40)+1;
    default:return p+2;
  }
}
static void pf_daubs(Fx s,Fx q,int left,int top,int width,float detail,int brush) {
  int fresco=brush==4;
  FR(pass,2) {
    int r=pass?MAX(1,width/2):width,d=MAX(1,(int)(.76f*r+.5f)),slope=MAX(1,r/3);
    for(int j=r_div(top,d)-3;j<=r_div(top+s.h,d)+2;j++)
    for(int i=r_div(left,d)-3;i<=r_div(left+s.w,d)+2;i++) {
      u32 key=art_key(i,j)+pass*61589;
      int x=i*d-left+(int)(d*(.5f+.48f*fx_rand(key+2)));
      int y=j*d-top+(int)(d*(.5f+.48f*fx_rand(key+3)));
      F4 col=fx_get(q,x,y);if(!col[3])continue;
      float u=art_lum(q,x,y+slope)-art_lum(q,x,y-slope);
      float v=art_lum(q,x-slope,y)-art_lum(q,x+slope,y);
      float threshold=.04f+(1-detail)*.2f;
      if(pass&&u*u+v*v<threshold*threshold)continue;
      float jitter=.08f+(1-detail)*.18f;
      u+=fx_rand(key+4)*jitter,v+=fx_rand(key+5)*jitter;
      float h=1/sqrtf(u*u+v*v+1e-9f);
      u*=h,v*=h;
      float w=r*(.82f+.16f*fx_rand(key+6));
      float b=w*(brush==0?.96f:brush==1?.41f:brush==2?.56f:brush==3?.45f:.73f);
      float strands[64];
      if(brush==3)FR(m,64)strands[m]=fx_sat(.68f+fx_rand(key+13+m)*.66f);
      col=fx_straight(col)+fx_rand(key+7)*(fresco?19:7);
      int flat=brush==1||brush==3;
      int rx=flat?(int)(w*fabsf(u)+b*fabsf(v)):(int)w;
      int ry=flat?(int)(w*fabsf(v)+b*fabsf(u)):(int)w;
      float rw=1/w,rb=1/b;
      for(int y0=MAX(y-ry,0);y0<=MIN(y+ry,s.h-1);y0++)
      for(int x0=MAX(x-rx,0);x0<=MIN(x+rx,s.w-1);x0++) {
        float X=x0-x,Y=y0-y,xx=(X*u+Y*v)*rw,yy=(Y*u-X*v)*rb;
        float edge=flat?MAX(xx*xx,yy*yy):xx*xx+yy*yy;
        if(edge>=1)continue;
        int at=y0*s.w+x0;
        F4 z=r_in(s.p[at]);
        float op=fx_sat((1-edge)*(1.6f+4*detail))*(pass?.75f:.88f);
        if(brush==3)op*=strands[CL((int)(32+yy*b),0,63)];
        F4 t=fx_color(col-(xx+yy)*(fresco?7:13),z[3]);
        s.p[at]=r_out(z+(t-z)*op);
      }
    }
  }
}
static float pf_tooth(const Tip *t,int x,int y,int style) {
  static const u8 mean[]={116,80,141,134};
  u32 a=t->w-1,b=t->h-1;
  int u=3*x,v=3*y;
  float z=t->a[(u&a)+(v&b)*t->w];
  float d=t->a[((u-1)&a)+((v-1)&b)*t->w];
  return (z-mean[style]+(z-d)*.54f)*.0053f;
}
static inline float pf_bump(Fx s,int x,int y,int step,float depth,float dx,float dy,float dz) {
  float u=depth*(art_lum(s,x-step,y)-art_lum(s,x+step,y));
  float v=depth*(art_lum(s,x,y-step)-art_lum(s,x,y+step));
  return (u*dx+v*dy+dz)/sqrtf(u*u+v*v+1);
}
static inline float pf_cells(float u,float v) {
  int x=(int)floorf(u),y=(int)floorf(v);
  float n=9,m=9;
  for(int j=y-1;j<=y+1;j++)for(int i=x-1;i<=x+1;i++) {
    u32 seed=art_key(i,j);seed=(seed^(seed>>16))*0x7feb352du,seed^=seed>>15;
    float a=i-u+(seed&65535)*(1.f/65536),b=j-v+(seed>>16)*(1.f/65536),d=a*a+b*b;
    m=MIN(m,MAX(n,d)),n=MIN(n,d);
  }
  return fx_sat((m-n)*4);
}
static int print_filter(int k,Fx s,int left,int top,float a,float b,float c) {
  if(!s.p||!z_dim(s.w,s.h))return 0;
  int w=s.w,h=s.h,style=CL((int)(c*3+.5f),0,3);
  int textured=k==F_UNDERPAINT||k==F_PASTELS||k==F_CONTE;
  static const u8 grains[]={13,18,25,3};
  const Tip *grain=textured?grain_get(grains[style]):0;
  if(textured&&(!grain||grain->w<2||!grain->a))return 0;
  int direct=k==F_HALFPAT||k==F_DARKSTROKES||k==F_RETICULATION;
  size_t bytes=(size_t)w*h*4;
  Fx q={w,h,.p=direct?s.p:k==F_PLASTER||k==F_UNDERPAINT?malloc(bytes):r_dup(s.p,bytes)};
  if(!q.p)return 0;
  if(k==F_PLASTER)FR(i,w*h) {
    F4 z=r_in(s.p[i]);
    float t=fx_smooth(.5f+(a*z[3]-r_lum(z))*.055f);
    q.p[i]=r_out(fx_color(r_all(t*255),z[3]));
  }
  float blur=pf_blur(k,a,b,c);
  if((blur>0&&!fx_blur(q,blur))||(k==F_UNDERPAINT&&!art_kuwa(q,s,art_px(a,24),.72f)))return free(q.p),0;
  if(k==F_DAUBS||k==F_FRESCO) {
    int paint=k==F_DAUBS;
    pf_daubs(s,q,left,top,art_px(a,paint?40:32),b,paint?style:4);
  }
  F4 ink=r_in(FX_COL[0]),paper=r_in(FX_COL[1]);
  float angle=c*(k==F_SMUDGE?1.57079633f:3.14159265f);
  float co=cosf(angle),si=sinf(angle);
  FR(y,h)FR(x,w) {
    int i=y*w+x,X=x+left,Y=y+top;
    float al=s.p[i]>>24;
    if(!al)continue;
    F4 z=fx_straight(r_in(s.p[i])),t=art_at(q,x,y,z),v;
    float f=r_lum(z)*(1.f/255),l=r_lum(t)*(1.f/255);
    float g=fx_rand(art_key(X,Y)),p=grain?pf_tooth(grain,X,Y,style):0;
    switch(k) {
      case F_PLASTIC: {
        float depth=1+b*9;
        float spec=fx_sat(pf_bump(q,x,y,1,depth,-.49f,-.44f,.756f));
        float rim=fx_sat(pf_bump(q,x,y,1,depth,.5f,.62f,.60f));
        spec*=spec,spec*=spec,spec*=spec,rim*=rim,rim*=rim;
        v=z+(255-z)*fx_sat((spec*spec+rim*rim*.32f)*a*1.75f)-z*a*fx_sat(art_edge(q,x,y,1)*2)*.2f;
        break;
      }
      case F_DAUBS: {
        float det=fx_sat(art_edge(q,x,y,1)*1.65f+fabsf(l-f)*1.9f);
        v=z+(t-z)*(b*(.15f+.83f*det));
        break;
      }
      case F_PASTELS: {
        float d=art_px(a,36),drag=art_noise((X-.49f*Y)/d,(Y+.49f*X)*.38f);
        F4 col=art_at(q,x+(int)roundf(d*drag*.5f),y-(int)roundf(d*drag*.23f),z);
        v=z*.6f+col*.4f+(z-f*255)*.25f;
        float dust=fx_sat(.11f+b*(.35f*p+.33f*drag+.13f*g));
        v+=(255-v)*dust+(p*26+drag*37+g*16)*b;
        break;
      }
      case F_FRESCO: {
        float plaster=art_paper(X,Y,g)+art_noise(X*.06f,Y*.06f)*.72f;
        float wear=fx_smooth((plaster-.45f)*2);
        v=z+(z-128)*.25f-(z-f*255)*.12f+(t-z)*b*.86f;
        v+=((F4){213,189,152,0}-v)*(.17f+c*wear*.68f)+c*plaster*32;
        break;
      }
      case F_SMUDGE: {
        float d=art_px(a,36),drag=.72f+.27f*art_noise((X*co+Y*si)/d,(Y*co-X*si)*.47f);
        F4 sum=r_all(0);
        FR(j,9) {
          float r=j*(d*.125f)*drag;
          F4 u=fx_get(q,x-(int)roundf(co*r),y-(int)roundf(si*r));
          float black=(u[3]-r_lum(u))*(1.f/255);
          sum+=u*((.16f+black*black*3)*(1-j*.08f));
        }
        v=z+(fx_straight(sum)-z)*b;
        break;
      }
      case F_UNDERPAINT: {
        float shadow=.5f+.5f*art_noise(X*.04f,Y*.04f);
        float coat=fx_sat(b*1.35f-p*.28f-.34f*shadow);
        F4 ground=(F4){240,194,147,0}*(.18f+l*.82f);
        v=ground+(t-ground)*.48f;
        v+=(z-v)*coat+p*(37-25*b);
        break;
      }
      case F_DARKSTROKES: {
        float low=fx_smooth(.5f+(a-f)*2.45f);
        float shortmark=art_noise(.17f*(X+Y),.72f*X-.58f*Y);
        float longmark=art_noise(.043f*(X-Y),.5f*X+.73f*Y);
        float shade=fx_sat(.63f+shortmark*.82f),light=fx_sat(.54f+longmark*.73f);
        v=z+(ink-z)*(shade*low*b)+(paper-z)*(light*(1-low)*c);
        break;
      }
      case F_INKOUTLINES: {
        int d=art_px(a,16);
        float line=.25f*(art_lum(q,x+d,y)+art_lum(q,x-d,y)+art_lum(q,x,y+d)+art_lum(q,x,y-d))-f;
        float fine=art_edge(q,x,y,1)*.8f;
        float dark=fx_smooth((line+.36f*fine)*8)*b,light=fx_smooth((-line+.22f*fine)*8)*c;
        v=z+(ink-z)*dark+(paper-z)*light;
        break;
      }
      case F_CHROME: {
        float tilt=pf_bump(q,x,y,1,1+a*8,.22f,.95f,.21f);
        float u=l*.73f+tilt*(.25f+.33f*a)+.13f;
        float band=.5f+.5f*cosf(u*6.2831853f);
        float shine=fx_sat(.48f+(band-.5f)*(.66f+.57f*c)+.14f*(l-.5f));
        F4 steel=(F4){.82f,.91f,1,0}*(22+shine*216);
        v=steel+(255-steel)*fx_smooth((shine-.77f)*4)+(f-l)*53;
        break;
      }
      case F_BASRELIEF: {
        float d=.85f+a*7;
        float p=pf_bump(q,x,y,1,d,co*.81f,si*.81f,.57f);
        float relief=fx_sat(.27f+.6f*p+.25f*(l-.5f)+(f-l)*.19f);
        v=ink+(paper-ink)*relief;
        break;
      }
      case F_COAL: {
        float d=art_px(a,16),grain=art_paper(X,Y,g);
        float mark=art_noise((X+Y)*.39f,(X-Y)/d);
        float t=art_lum(q,x+(int)roundf(mark*d*.5f),y-(int)roundf(mark*d*.5f));
        float coal=1-t+(t-f)*b+.38f*art_edge(q,x,y,1);
        float tone=floorf(coal*5+.5f)*.2f;
        float shade=fx_sat((tone*.6f+coal*.4f)*(.42f+1.25f*c)+grain*.12f+mark*.11f-.07f);
        v=paper+(ink-paper)*shade;
        break;
      }
      case F_STAMP: {
        float tone=fx_smooth(.5f+(a-l+(l-f)*(1.5f-.9f*b))*24);
        float wear=fx_smooth((art_paper(X,Y,g)+1.25f*c-1.05f)*5);
        v=paper+(ink-paper)*(tone*(1-wear));
        break;
      }
      case F_HALFPAT: {
        float d=art_px(a,48),line;
        int type=(int)(c*2+.5f);
        if(type==1) {
          float u=X/d,v=Y/d;
          u-=floorf(u)+.5f,v-=floorf(v)+.5f;
          float r=u*u+v*v;
          line=r<.25f?r*3.141593f:1-3.434f*(.5f-r)*(.5f-r);
        } else {
          float u=X-D.w*.5f,v=Y-D.h*.5f;
          float r=type?sqrtf(u*u+v*v)/d:Y/d;
          line=fabsf(2*(r-floorf(r))-1);
        }
        float tone=fx_smooth(.5f+((l-.5f)*(1+b)+(line-.5f)*b)*(.8f+4*b*b));
        v=ink+(paper-ink)*tone;
        break;
      }
      case F_CONTE: {
        float drag=art_noise((X+Y)*.059f,(X-Y)*.53f);
        float tone=f*.67f+l*.33f+p*.063f+drag*.085f;
        float dark=fx_smooth((.55f-tone)*2.4f)*a,light=fx_smooth((tone-.39f)*2.4f)*b;
        v=(F4){180,126,91,0}+z*.22f-27+p*31;
        v+=(ink-v)*dark+(paper-v)*light;
        break;
      }
      case F_NOTEPAPER: {
        float fibre=art_paper(X,Y,g);
        float lit=pf_bump(q,x,y,1,6,-.66f,-.61f,.43f);
        float tone=fx_smooth(.5f+(l-a+fibre*b*.08f+(f-l)*.68f)*7);
        v=ink+(paper-ink)*(.21f+.61f*tone);
        v+=fibre*b*42+(lit-.43f)*c*130;
        break;
      }
      case F_PLASTER: {
        float bump=pf_bump(q,x,y,1,1.2f+6*b,co*.82f,si*.82f,.56f);
        float body=fx_sat(.8f-l*.36f+(bump-.56f)*.56f+(f-.5f)*.12f);
        v=ink+(paper-ink)*body;
        break;
      }
      case F_RETICULATION: {
        float d=art_px(a,18);
        float m=pf_cells(X/d+.11f*g,Y/d+.16f*fx_rand(art_key(X,Y)+1));
        float grain=art_noise(X/d,Y/d);
        float dye=fx_smooth(.5f+(f-.5f)*1.42f+(m-.53f)*.5f+.28f*grain);
        float tone=fx_sat(.5f+(dye-.5f)*(b+c)+.4f*(c-b));
        v=ink+(paper-ink)*tone;
        break;
      }
      case F_WATERPAPER: {
        float d=art_px(a,40);
        float u=art_noise((X-.24f*Y)/d,Y*.79f+.18f*X),v0=art_noise((Y+.24f*X)/d,X*.63f-.25f*Y);
        float wash=art_noise((X+Y)/d,(Y-X)/d);
        F4 wet=art_at(q,x+(int)roundf(u*d*.58f),y+(int)roundf(v0*d*.58f),t);
        v=z*.36f+t*.24f+wet*.4f;
        v+=(v-127.5f)*(1.5f*c-.42f)+(b-.5f)*208+(u+v0)*22+wash*16;
        break;
      }
      default:if(!direct)free(q.p);return 0;
    }
    s.p[i]=r_out(fx_color(v,al));
  }
  if(!direct)free(q.p);
  return 1;
}
