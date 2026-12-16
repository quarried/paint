static float u_icpos(int v,int raw,float s,float w) {
  if(raw)return (v-(v<'A'?'0':'A'-10))*s*.5f;
  float f=(v+.5f)*s;
  return roundf(f-w*.5f)+w*.5f;
}
static int u_icpath(const char **str,V *p,int raw,float s,float w) {
  const char *q=*str;int n=0;
  while(*q && *q!=' ') {
    int op=strchr("()^",*q)?*q++:0;V c[4];
    FR(j,1+(op=='^')) {
      int x=*q++,y=*q++;
      c[j+1]=(V){u_icpos(raw?x:x-'A',raw,s,w),u_icpos(raw?y:'p'-y,raw,s,w)};
    }
    if(n+10>128)continue;
    if(!op)p[n++]=c[1];
    else {
      c[0]=p[n-1],c[3]=c[1+(op=='^')];
      if(op=='^')c[2]=f_lv(c[3],c[1],2.f/3),c[1]=f_lv(c[0],c[1],2.f/3);
      else {
        V h=op==')'?(V){c[3].x,c[0].y}:(V){c[0].x,c[3].y};
        c[1]=f_lv(c[0],h,.552285f),c[2]=f_lv(c[3],h,.552285f);
      }
      for(int j=1;j<=10;j++)p[n++]=f_bez(c,j*.1f);
    }
  }
  *str=q+!!*q;
  return n;
}
static void u_icstroke(const V *p,int n,float r) {
  FP v[128];int m=0,diag=0;
  FR(j,n)if(!j||f_dist(p[j],p[j-1])>.001f){
    if(j && p[j].x!=p[j-1].x && p[j].y!=p[j-1].y)diag=1;
    v[m++]=(FP){p[j].x,p[j].y,1};
  }
  f_penrun(v,m,r,m>3&&f_dist(p[0],p[n-1])<.001f,&(LineStyle){.cap=diag?1:2,.join=1,.limit=1.42f},0);
}
static u32 u_iglaze(u32 col,u32 edge,int t) {
  return t<112?mix(col,~0u,168-t*3/4):t<208?mix(col,edge,(t-112)/2):mix(mix(col,edge,48),~0u,(t-208)*2);
}
static u32 u_iconink(int k,u32 line,u32 fill,u32 accent,int t) {
  switch(k){
    case 0:case '#':case '0':return line;
    case ':':case '3':return ~0u;
    case '4':return scale8(~0u,153);
    case '5':return scale8(line,112);
    case '!':return accent?accent:fill;
    case 'x':return 0;
  }
  if(!accent)return fill;
  if(accent==HX(0x9bacc1))return k=='9'?line:strchr("28+gr",k)?accent:fill;
  if(k=='g')return HX(0x52ac14);
  if(k=='r')return HX(0xe43123);
  if(k=='9')return mix(line,HX(0x0d233d),184);
  if(k=='6')return u_iglaze(HX(0xbed7eb),line,t);
  return u_iglaze(k=='1'||k=='7'||k=='*'?fill:accent,line,t);
}
static void u_iconpaint(u32 *d,int i,int n,u32 line,u32 fill,u32 accent) {
  const char *q=u_icons[i].path;
  float s=n/16.f,w=MAX(1.f,roundf(s));
  V path[2][128];int edge=0;
  while(*q || edge) {
    int rim=edge && *q!='!' && *q!=':';
    int raw=!rim && ((*q>='0'&&*q<='9')||*q>='a');
    int k=!rim && (raw||strchr("*+#!:",*q))?*q++:0;
    V *p=path[edge && !rim];
    int m=rim?edge:u_icpath(&q,p,raw,s,w),diag=k>='6'&&k<='8';
    int frame=k=='*'||k=='+',hold=frame&&(*q=='!'||*q==':');
    if(rim)edge=0;
    if(hold)edge=m;
    int body=raw||frame||(k && m>2 && f_dist(p[0],p[m-1])<.001f);
    float lo=1e9f,hi=-lo;
    FR(j,m){ float f=p[j].y+(diag?p[j].x:0);lo=MIN(lo,f),hi=MAX(hi,f); }
    float range=255/MAX(1.f,hi-lo);
    for(int stroke=!body;stroke<=(!raw&&!hold);stroke++){
      if(!cov_begin((R){0,0,n,n}))return;
      if(stroke)u_icstroke(p,m,w*.5f);else f_poly(p,m);
      int mode=stroke&&frame?0:k;
      FR(y,n) {
        float a=0;
        FR(x,n) {
          a+=cov.a[y*(n+2)+x];if(fabsf(a)<.002f)continue;
          int t=CL((int)(((diag?x+1.f:.5f)+y-lo)*range),0,255);
          u32 c=mode=='*'&&i==T_GRAD?mix(~0u,accent,x*255/(n-1)):u_iconink(mode,line,fill,accent,t);
          int alpha=MIN(255,(int)(255*fabsf(a)+.5f));
          u32 *v=d+y*n+x;
          *v=c?over(*v,scale8(c,alpha)):scale8(*v,255-alpha);
        }
      }
    }
  }
}
static void u_mark(R r,int i,u32 line,u32 fill,u32 accent) {
  typedef struct { int i,n;u32 line,fill,accent,*p; } Bitmap;
  static Bitmap cache[128][4];
  int deck=(ui.sec==Z_MID || ui.sec==Z_PANEL+DK_TOOLS) && i<T_N && r.y1-r.y0>=DP(24) && r.x1-r.x0>=DP(22);
  int n=DP(i==I_CHECK&&r.x1-r.x0<=DP(14)?12:ui.big?22:deck?20:16);
  if(n<2 || (unsigned)i>=I_N)return;
  int x=r.x0+(r.x1-r.x0-n)/2,y=r.y0+(r.y1-r.y0-n)/2;R b={x,y,x+n,y+n};
  if(!u_show(b,UH(i,n,line,fill,accent)))return;
  if(u_theme==2) {
    if(accent==HX(0x9bacc1))line=HX(0x858b94),fill=HX(0x5b6169);
    else if(!accent) {if(line!=HX(0x144479) && line!=HX(0x12385d))line=u_letters(line);if(fill==~0u)fill=HX(0x34383e);}
    else line=mix(line,~0u,149);
  }
  Bitmap *g=cache[i%128];int j=0;
  while(j<4 && !(g[j].i==i && g[j].n==n && g[j].line==line && g[j].fill==fill && g[j].accent==accent))j++;
  if(j==4){
    u32 *p=calloc(n*n,sizeof(u32));if(!p)return;
    u_iconpaint(p,i,n,line,fill,accent);
    free(g[3].p);
    g[j=3]=(Bitmap){i,n,line,fill,accent,p};
  }
  Bitmap a=g[j];if(j)memmove(g+1,g,j*sizeof a),g[0]=a;
  b=isect(b,ui.s.clip);
  for(int v=b.y0;v<b.y1;v++)for(int u=b.x0;u<b.x1;u++){
    u32 *d=ui.s.p+v*ui.w+u;
    *d=over(*d,a.p[(v-y)*n+u-x]);
  }
}
static void u_iconx(R r,int i,u32 line,u32 fill) { u_mark(r,i,line,fill,0); }
static void u_icon(R r,int i,int off) {
  if((unsigned)i>=I_N)return;
  if(off)u_mark(r,i,HX(0x91a5ba),HX(0xd8e3ed),HX(0x9bacc1));
  else u_mark(r,i,HX(u_icons[i].line?u_icons[i].line:0x264764),HX(u_icons[i].body?u_icons[i].body:0x80beee),HX(u_icons[i].accent?u_icons[i].accent:0x296ea9));
}
