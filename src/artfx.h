static int l_reduce(u32 *,int,Color *,int);
static u32 u_hsv(float,float,float);
static int art_ink(int k) {
  switch(k) {
    case F_POSTEREDGE: case F_COMIC: case F_INKSKETCH: case F_CROSSHATCH:return 1;
    case F_CHARCOAL: case F_LINOCUT: case F_PHOTOCOPY: case F_TORN: case F_GRAPHICPEN: case F_SUMIE:return 2;
    default:return 0;
  }
}
static int art_px(float a,int size) { return CL((int)(a*size+.5f),1,size); }
static float art_blur(int k,float a,float b,float c) {
  switch(k) {
    case F_PALETTEKNIFE:return 6*a;
    case F_SPONGE:return 8*a;
    case F_POINTILLISM:return 7*a;
    case F_COLOUREDPENCIL:return .8f;
    case F_POSTEREDGE:return .42f+b*1.5f;
    case F_COMIC:return .55f+a;
    case F_NEON:return 36*a;
    case F_PENCILSKETCH:return 16*a;
    case F_INKSKETCH:return 3.4f-3.1f*c;
    case F_CHARCOAL:return 1.6f;
    case F_LINOCUT:return 1+2*a;
    case F_PHOTOCOPY:return .65f+5*a;
    case F_TORN:return 1.15f;
    case F_CROSSHATCH:return .65f;
    case F_ACCENTED:return c*4;
    default:return 0;
  }
}
static int art_pad(int k,float a,float b,float c) {
  float blur=art_blur(k,a,b,c);
  int p=blur>0?(int)ceilf(blur*3)+3:0;
  switch(k) {
    case F_CUTOUT:return -1;
    case F_SUMIE:return 2*art_px(a,20);
    case F_OILPAINT: case F_WATERCOLOUR: case F_DRYBRUSH:return art_px(a,20)+1;
    case F_PALETTEKNIFE:return p+2*art_px(a,36)+1;
    case F_POINTILLISM:return p+art_px(a,36)+1;
    case F_POSTEREDGE:return p+art_px(b,7);
    case F_TORN:return p+6;
    case F_ANGLED: case F_SPRAYED:return art_px(a,48)+2;
    case F_SPATTER:return 2*art_px(a,36)+1;
    case F_ACCENTED:return p+art_px(a,18)+1;
    default:return p+1;
  }
}
static inline u32 art_key(int x,int y) { return (u32)x*0x3a6135b9u+(u32)y*0x47cbe38fu; }
static inline float art_noise(float x,float y) {
  int i=(int)floorf(x),j=(int)floorf(y);
  float u=fx_smooth(x-i),v=fx_smooth(y-j);
  return (fx_rand(art_key(i,j))*(1-u)+fx_rand(art_key(i+1,j))*u)*(1-v)+(fx_rand(art_key(i,j+1))*(1-u)+fx_rand(art_key(i+1,j+1))*u)*v;
}
static inline float art_paper(float x,float y,float g) {
  return .6f*g+.65f*art_noise(.32f*x+.09f*y,.44f*y-.1f*x)+.28f*art_noise(.035f*x,.095f*y);
}
static inline F4 art_at(Fx q,int x,int y,F4 bg) {
  F4 z=fx_get(q,x,y);
  return z[3]?fx_straight(z):bg;
}
static inline float art_lum(Fx q,int x,int y) {
  F4 z=fx_get(q,x,y);
  return (r_lum(z)-z[3])*(1.f/255)+1;
}
static inline float art_edge(Fx q,int x,int y,int d) {
  F4 u=fx_get(q,x+d,y)-fx_get(q,x-d,y),v=fx_get(q,x,y+d)-fx_get(q,x,y-d);
  F4 z=u*u+v*v;
  return sqrtf(r_lum(z)+z[3]*.38f)*(1.f/255);
}
typedef struct { I4 c; int v; } ArtSum;
static inline ArtSum art_moment(u32 p) {
  B4 b;memcpy(&b,&p,4);
  I4 t=__builtin_convertvector(b,I4),u=t*t;
  int v=u[0]+u[1]+u[2],a=t[3];
  return (ArtSum){t,a&&a<255?(v*255+a/2)/a:v};
}
static inline ArtSum art_step(ArtSum s,ArtSum a,ArtSum b) {
  return (ArtSum){s.c+a.c-b.c,s.v+a.v-b.v};
}
static inline F4 art_mean(ArtSum t,F4 centre,float soft) {
  F4 u=__builtin_convertvector(t.c,F4);
  float d=255/MAX(u[3],1.f);
  F4 v=u*d,e=v-centre;e*=e;
  float var=soft+MAX(0.f,t.v*d-v[0]*v[0]-v[1]*v[1]-v[2]*v[2])+.82f*(e[0]+e[1]+e[2]);
  return u*(1/(var*var));
}
static int art_kuwa(Fx d,Fx s,int r,float blend) {
  int w=s.w,h=s.h;
  ArtSum *col=calloc(2*w,sizeof *col);
  if(!col)return 0;
  float soft=3+blend*72;soft*=soft;
  FR(x,w) {
    ArtSum t=art_moment(s.p[x]);
    col[x]=(ArtSum){t.c*(r+1),t.v*(r+1)},col[w+x]=t;
    for(int k=1;k<=r;k++)col[w+x]=art_step(col[w+x],art_moment(s.p[MIN(k,h-1)*w+x]),(ArtSum){0});
  }
  FR(y,h) {
    ArtSum t[4]={0};
    FR(j,2) {
      ArtSum *q=col+j*w;
      t[2*j]=(ArtSum){q->c*(r+1),q->v*(r+1)};
      FR(i,r+1)t[2*j+1]=art_step(t[2*j+1],q[MIN(i,w-1)],(ArtSum){0});
    }
    FR(x,w) {
      int idx=y*w+x;
      float a=s.p[idx]>>24;
      F4 v=r_all(0),p=fx_straight(r_in(s.p[idx]));
      FR(i,4)v+=art_mean(t[i],p,soft);
      if(a&&v[3]>0) {
        v*=255/v[3];
        F4 delta=p-v;
        v+=delta*fx_sat(r_hi(r_max(delta,-delta))*.0035f);
        d.p[idx]=r_out(fx_color(v,a));
      } else d.p[idx]=0;
      FR(j,2) {
        ArtSum *q=col+j*w;
        t[2*j]=art_step(t[2*j],q[MIN(x+1,w-1)],q[MAX(x-r,0)]);
        t[2*j+1]=art_step(t[2*j+1],q[MIN(x+r+1,w-1)],q[x]);
      }
    }
    if(y+1<h)FR(x,w) {
      col[x]=art_step(col[x],art_moment(s.p[(y+1)*w+x]),art_moment(s.p[MAX(y-r,0)*w+x]));
      col[w+x]=art_step(col[w+x],art_moment(s.p[MIN(y+r+1,h-1)*w+x]),art_moment(s.p[y*w+x]));
    }
  }
  return free(col),1;
}
static inline int art_near(F4 v,F4 *p,int n) {
  int k=0;float d=1e8f;
  FR(j,n) {
    F4 e=v-p[j];e*=e;
    float w=e[0]*3+e[1]*4+e[2]*2;
    if(w<d)d=w,k=j;
  }
  return k;
}
static int art_cut(Fx s,Fx q,int count,float detail) {
  int size=q.w*q.h,n=0,skip=0,step=(size-1)/32768;
  u32 *v=malloc(MIN(size,32768)*sizeof *v);
  if(!v)return 0;
  FR(i,size)if((q.p[i]>>24)&&!skip--)v[n++]=unpremul(q.p[i]),skip=step;
  if(!n)return free(v),1;
  Color col[24];F4 p[24];
  count=l_reduce(v,n,col,count);
  FR(i,count)p[i]=r_in(col[i].c);
  FR(k,3) {
    F4 sum[24]={0};int m[24]={0};
    FR(i,n) {
      F4 t=r_in(v[i]);int j=art_near(t,p,count);
      sum[j]+=t,m[j]++;
    }
    FR(i,count)if(m[i])p[i]=sum[i]*(1.f/m[i]);
  }
  free(v);
  u8 map[32768]={0};
  FR(i,size)if(s.p[i]>>24) {
    F4 t=fx_straight(r_in(q.p[i])),z=fx_straight(r_in(s.p[i]));
    t+=(z-t)*(detail*detail);
    int key=((int)t[0]>>3)+(((int)t[1]>>3)<<5)+(((int)t[2]>>3)<<10);
    if(!map[key])map[key]=1+art_near(t,p,count);
    s.p[i]=r_out(fx_color(p[map[key]-1],s.p[i]>>24));
  }
  return 1;
}
static void art_dots(Fx s,Fx q,int left,int top,int radius,float fill,float scatter,int mode) {
  int spray=mode>0,d=spray?MAX(1,radius/4):radius;
  if(!mode)FR(i,s.w*s.h)if(s.p[i]>>24) {
    F4 u=r_in(s.p[i]);
    s.p[i]=r_out(u*.2f+(F4){1,.981f,.922f,1}*(.8f*u[3]));
  }
  for(int j=r_div(top,d)-2;j<=r_div(top+s.h,d)+1;j++)
  for(int i=r_div(left,d)-2;i<=r_div(left+s.w,d)+1;i++) {
    u32 key=art_key(i,j);
    int x=i*d-left+(int)(d*(.5f+.36f*fx_rand(key+1)));
    int y=j*d-top+(int)(d*(.5f+.36f*fx_rand(key+2)));
    if(spray&&fx_rand(key+3)>=2*fill-1)continue;
    int du=spray?(int)roundf(radius*fx_rand(key+4)):0;
    int dv=spray?(int)roundf(radius*fx_rand(key+5)):0;
    F4 t=fx_get(q,x+du,y+dv);
    if(!spray&&(!t[3]||(mode<0&&art_edge(q,x,y,MAX(d/2,1))<.13f)))continue;
    float r;
    if(spray) {
      float v=fx_rand(key+7);
      r=.5f+radius*(.025f+.205f*v*v);
    } else {
      t=fx_straight(t);
      float v=fx_rand(key+3);
      t+=(t-r_lum(t))*.24f+scatter*((F4){fx_rand(key+4),fx_rand(key+5),fx_rand(key+6),0}*36+v*25);
      r=d*(.16f+fill*.55f)*(1+.31f*scatter*fx_rand(key+7));
    }
    float edge=spray?.7f+scatter*(r+.5f):1;
    int h=(int)(r+edge*.5f);
    for(int b=MAX(y-h,0);b<=MIN(y+h,s.h-1);b++)
    for(int a=MAX(x-h,0);a<=MIN(x+h,s.w-1);a++) {
      int idx=b*s.w+a,dx=a-x,dy=b-y;
      float op=fx_sat(.5f+(r-sqrtf(dx*dx+dy*dy))/edge);
      F4 u=r_in(s.p[idx]);
      F4 z=spray?t:fx_color(t-(dx+dy)*(13.f/d),u[3]);
      s.p[idx]=r_out(u+(z-u)*op);
    }
  }
}
static int art_neon(Fx s,Fx q,float radius,float glow,float hue) {
  u8 *edge=malloc(s.w*s.h);
  if(!edge)return 0;
  FR(y,s.h)FR(x,s.w) {
    int i=y*s.w+x;
    edge[i]=(int)(255*fx_sat((art_edge(s,x,y,1)-.06f)*2.35f)+.5f);
    q.p[i]=edge[i]*0x01010101u;
  }
  if(!fx_blur(q,radius))return free(edge),0;
  F4 tint=r_in(u_hsv(hue<0?hue*.5f+1:hue*.5f,.95f,1));
  FR(i,s.w*s.h) {
    F4 v=r_in(s.p[i]);
    float core=edge[i]*(1.f/255),a=(q.p[i]>>24)*(1.f/255);
    float halo=fx_sat(a*(1.5f+glow*5));
    v=v*.08f+r_all(v[3])*.012f;
    v+=tint*(halo+core*(.2f+.7f*glow))+255*core*core*glow;
    v[3]=MAX((float)(s.p[i]>>24),fx_sat(halo+core)*255);
    s.p[i]=r_out(r_min(v,r_all(v[3])));
  }
  return free(edge),1;
}
static inline F4 art_knife(Fx s,int x,int y,float u,float v,int d,float co,float si,float depth,F4 t) {
  u*=.75f/d,v*=2.f/d;
  int i=(int)floorf(u),j=(int)floorf(v);
  float n=9,m=9,dx=0,dy=0;
  for(int b=j-1;b<=j+1;b++)for(int a=i-1;a<=i+1;a++) {
    u32 h=art_key(a,b);h=(h^(h>>16))*0x7feb352du,h^=h>>15;
    float X=a-u+.04f+(h&65535)*(.92f/65536),Y=b-v+.04f+(h>>16)*(.92f/65536);
    float w=X*X+Y*Y;
    m=MIN(m,MAX(n,w));
    if(w<n)n=w,dx=X,dy=Y;
  }
  int ix=(int)roundf(d*(co*dx*1.33333f-si*dy*.5f)),iy=(int)roundf(d*(si*dx*1.33333f+co*dy*.5f));
  float shine=(1-fx_sat((m-n)*(.75f*d)))*(dx+dy);
  F4 col=art_at(s,x+ix,y+iy,t);
  return col*.68f+t*.32f+depth*(shine*65+dy*12);
}
static inline float art_tear(Fx s,int x,int y,int X,int Y,float level,float rough) {
  float grain=fx_rand(art_key(X,Y))*.1f+.23f*art_noise(.17f*X,.17f*Y);
  return fx_smooth(.5f+(level+rough*grain-art_lum(s,x,y))*18);
}
static int art_filter(int k,Fx s,int left,int top,float a,float b,float c) {
  if(!s.p||!z_dim(s.w,s.h))return 0;
  int cut=k==F_CUTOUT,oil=k==F_OILPAINT,wet=k==F_WATERCOLOUR;
  int r=art_px(a,20),w=s.w,h=s.h;
  float blur=art_blur(k,a,b,c);
  int smooth=oil||wet||k==F_DRYBRUSH||k==F_SUMIE||(cut&&b>0),ok=1;
  if(cut&&!smooth)return art_cut(s,s,MAX(2,art_px(a,24)),c);
  size_t size=(size_t)w*h*4;
  Fx q={w,h,.p=smooth||k==F_NEON?malloc(size):r_dup(s.p,size)};
  if(!q.p)return 0;
  if(k==F_NEON)ok=art_neon(s,q,blur,b,c);
  else if(smooth)ok=art_kuwa(q,s,cut?art_px(b,14):r,oil?b:cut?1-c:wet?.63f:.28f);
  else if(blur>0)ok=fx_blur(q,blur);
  if(ok&&cut)ok=art_cut(s,q,MAX(2,art_px(a,24)),c);
  if(ok&&(k==F_POINTILLISM||k==F_SPATTER)) {
    int d=art_px(a,36);
    art_dots(s,q,left,top,d,b,c,k==F_SPATTER);
    if(k==F_POINTILLISM&&d>=5)art_dots(s,q,left,top,d/2,b*.75f,c,-1);
  }
  if(!ok||cut||k==F_NEON||k==F_POINTILLISM||k==F_SPATTER)return free(q.p),ok;
  if(k==F_TORN)FR(y,h)FR(x,w)q.p[y*w+x]=(u32)(255*art_tear(q,x,y,x+left,y+top,a,b)+.5f);
  F4 ink=r_in(FX_COL[0]),paper=r_in(FX_COL[1]);
  float angle=(k==F_GRAPHICPEN||k==F_LINOCUT?c:b)*1.57079633f;
  float co=cosf(angle),si=sinf(angle);
  FR(y,h)FR(x,w) {
    int i=y*w+x,X=x+left,Y=y+top;
    float al=s.p[i]>>24;
    if(!al)continue;
    F4 z=fx_straight(r_in(s.p[i])),t=art_at(q,x,y,z),v;
    float l=r_lum(t)*(1.f/255),f=r_lum(z)*(1.f/255);
    float u=X*co+Y*si,o=Y*co-X*si;
    u32 key=art_key(X,Y);
    float g=fx_rand(key),e;
    switch(k) {
      case F_OILPAINT: {
        float relief=art_lum(q,x+1,y+1)-art_lum(q,x-1,y-1);
        v=t+(t-l*255)*.12f+CL(relief*180,-60.f,60.f)*c;
        break;
      }
      case F_WATERCOLOUR: {
        float border=fx_sat(art_edge(q,x,y,1)*1.8f);
        float tooth=art_paper(X,Y,g)*c,water=art_noise(X*.05f,Y*.05f);
        float pigment=fx_sat(.44f+b*.61f+b*.43f*border+.11f*water+.17f*tooth);
        v=t+(t-l*255)*(.33f+b*.45f)+(z-t)*.24f;
        v=(255-v)*(-pigment)+255-64*border*b+tooth*14;
        break;
      }
      case F_PALETTEKNIFE:v=art_knife(q,x,y,u,o,art_px(a,36),co,si,c,t);break;
      case F_SPONGE: {
        float d=art_px(a,18),U=(X+.45f*Y)/d,V=(Y-.45f*X)/d;
        float pores=art_noise(U,V)+.57f*art_noise(V*2+U,U*2-V)+.22f*g;
        float mark=fx_smooth(.46f+pores*(.58f+1.4f*b));
        v=z+(t-z)*c+(z-127.5f)*(.36f*b)+c*((mark-.5f)*(58+83*b)+g*12);
        break;
      }
      case F_COLOUREDPENCIL: {
        float d=art_px(a,36),grain=art_paper(X,Y,g);
        float stroke=art_noise((X-Y)/d,(X+Y)*.63f)+grain*c;
        float e=fx_sat((l-f)*4+art_edge(q,x,y,1)*.34f);
        v=z+(z-t)*.42f+(z-f*255)*.25f;
        v=255-(255-v)*fx_sat(.23f+.72f*b-.23f*stroke)-e*(75+95*b)+stroke*18+grain*c*20;
        break;
      }
      case F_POSTEREDGE: {
        float n=MAX(1,art_px(a,16)-1),level=floorf(l*n+.5f)*255/n;
        v=(t-l*255)*.96f+level;
        e=fx_smooth((art_edge(q,x,y,art_px(b,7))-.28f+.22f*c)*(4+7*c));
        v+=(ink-v)*e*fx_sat(c*1.7f);
        break;
      }
      case F_COMIC: {
        float d=art_px(a,24),i=(.866f*X+.5f*Y)/d,j=(.866f*Y-.5f*X)/d;
        i-=floorf(i)+.5f,j-=floorf(j)+.5f;
        float dot=fx_sat((.22f*(1-l)-i*i-j*j)*d*2+.5f);
        float band=floorf(l*5+.55f)*51;
        v=(t-l*255)*(.3f+c*1.8f)+band;
        v=v*.89f+(F4){28,26,20,0};
        float line=fx_smooth((art_edge(q,x,y,1)-.16f+.14f*b)*8);
        v+=(ink-v)*fx_sat((line*1.5f+dot*.7f)*b);
        break;
      }
      case F_PENCILSKETCH: {
        float grain=art_paper(X,Y,g),lead=(l-f)/(l+.035f);
        e=fx_sat(lead*(.6f+2.1f*b)+c*(1-f)*(.3f+b)+grain*(.05f+c*.23f));
        v=(F4){255,253,249,0}-(F4){234,232,224,0}*e;
        break;
      }
      case F_INKSKETCH: {
        float line=art_edge(q,x,y,1)+MAX(0.f,l-f)*.5f;
        e=fx_smooth((line-.15f+a*.14f)*(5+11*a))*fx_smooth(.5f+a*.23f+(l-f)*11);
        v=t+(.35f+.5f*b)*(t-255*l)+(z-t)*c*.3f;
        v=255-(255-v)*b;
        v+=(ink-v)*e*fx_sat(a*1.95f);
        break;
      }
      case F_CHARCOAL: {
        float tooth=art_paper(X,Y,g),line=art_edge(q,x,y,1);
        float tone=f*.5f+l*.5f-line*.3f+tooth*c*.19f;
        float low=fx_smooth((.48f-tone)*2.5f)*(.3f+1.25f*a);
        float hi=fx_smooth((tone-.46f)*2)*(.3f+1.15f*b);
        v=ink+(paper-ink)*fx_sat(.54f-.63f*low+.46f*hi+tooth*.1f*c);
        break;
      }
      case F_LINOCUT: {
        float d=art_px(a,32);
        float phase=o/d+.64f*l+.23f*art_noise(.021f*X,.021f*Y)+.04f*g;
        float line=2*fabsf(phase-floorf(phase)-.5f);
        float coverage=fx_sat(.45f+1.78f*(.48f-f)+b-.5f);
        e=fx_smooth((coverage-line)*d+.5f+art_edge(q,x,y,1)*3);
        v=paper+(ink-paper)*e;
        break;
      }
      case F_PHOTOCOPY:
        e=fx_smooth((.17f+.62f*b-f+(l-f)*(1+a*3)+c*g*.37f)*14+.5f);
        v=paper+(ink-paper)*e;
        break;
      case F_TORN: {
        float mask=q.p[i]*(1.f/255),ridge=fx_get(q,x-1,y-1)[0]*(1.f/255);
        int shift=1+(int)(5*c);
        float shadow=fx_get(q,x-shift,y-shift)[0]*(1.f/255);
        v=paper*(1-c*.43f*shadow);
        v+=(ink-v)*mask+(255-ink)*(1-ridge)*mask*c+7*b*g;
        break;
      }
      case F_GRAPHICPEN: {
        float d=art_px(a,36),line=o*.46f;
        int row=(int)floorf(line);
        float phase=u/d+.45f*fx_rand((u32)row),mark=fx_rand(art_key((int)floorf(phase),row));
        float taper=fabsf(phase-floorf(phase)-.5f);
        float width=.46f+(.5f-f)*1.55f+.85f*(b-.5f)+mark*.18f;
        e=fx_smooth((width-fabsf(line-row-.5f)*1.15f-.68f*taper)*4+.5f);
        v=paper+(ink-paper)*e;
        break;
      }
      case F_DRYBRUSH: {
        float m=art_noise((X-Y*.36f)/(2*r),Y*.79f+X*.3f),tooth=art_paper(X,Y,g);
        float split=fx_smooth((m+.53f*tooth-.58f)*3);
        v=t+(z-t)*.18f+(t-l*255)*.2f+b*(split*(255-t)*.45f+m*48)+c*tooth*49;
        break;
      }
      case F_CROSSHATCH: {
        float d=art_px(a,24),w=.51f*(1-l)+.04f;
        float phase=art_noise(X*.064f,Y*.064f)*.19f+.04f*g;
        float line=u/d+phase,other=(o*.884f+u*.465f)/d-phase;
        float m=fx_sat(.5f+d*(w*.5f-fabsf(line-floorf(line)-.5f)));
        float n=fx_sat(.5f+d*((w-.28f)*.5f-fabsf(other-floorf(other)-.5f)));
        v=t*.76f+61;
        v+=(ink-v)*fx_sat((m*(1-l*.55f)+n+art_edge(q,x,y,1)*1.9f)*c);
        break;
      }
      case F_ANGLED: {
        float d=art_px(a,48);
        float side=l<.5f?-si:si,along=X*co+Y*side,across=Y*co-X*side;
        float drift=art_noise(along/d,across*.48f);
        F4 sum=r_all(0);
        FR(j,7) {
          float m=d*((j-3)*.115f+.31f*drift);
          sum+=fx_get(q,x+(int)roundf(m*co),y+(int)roundf(m*side));
        }
        v=sum[3]?fx_straight(sum)*.76f+z*.24f+drift*(8+18*c):z;
        v+=(v-127.5f)*c*.44f;
        break;
      }
      case F_SPRAYED: {
        float d=art_px(a,48);
        float along=d*(.58f*art_noise(u/d,o*.8f)+g*c*.18f);
        float across=.12f*c*d*fx_rand(key+1);
        v=art_at(q,x+(int)roundf(along*co-across*si),y+(int)roundf(along*si+across*co),z);
        v+=g*c*19;
        break;
      }
      case F_SUMIE: {
        float tooth=art_paper(X,Y,g);
        float wash=art_lum(q,x+r/2,y-r/2)*.4f+art_lum(q,x-r/2,y+r/2)*.6f;
        float black=1-l-(wash-l)*c*.55f+(b-.5f)*.79f;
        float edge=art_edge(q,x,y,1)+MAX(0.f,l-f)*2;
        e=fx_sat((black-.16f)*(1.36f-.5f*c)+edge*(1.15f-.55f*c)+tooth*.07f);
        v=paper+(ink-paper)*e+tooth*9;
        break;
      }
      case F_ACCENTED: {
        int d=MAX(1,(int)(a*18));
        float at=art_edge(q,x,y,d);
        e=fx_sat((at+(art_edge(q,x,y,d+1)-at)*(a*18-d))*2.4f);
        v=t+(b<0?t:255-t)*b*e;
        break;
      }
      default:return free(q.p),0;
    }
    s.p[i]=r_out(fx_color(v,al));
  }
  return free(q.p),1;
}
