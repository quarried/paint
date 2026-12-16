typedef struct { Surf s; u32 key; int level; R box; } CursorTip;
static u32 ct_at(const Surf *s,float x,float y) {
  int i=(int)floorf(x),j=(int)floorf(y);
  return (unsigned)i<(u32)s->w&&(unsigned)j<(u32)s->h?s->p[j*s->w+i]:0;
}
static void ct_draw(CursorTip *c,M m,int live,int art) {
  R r=RR(r_bbox(m,c->box),2*ui.lw);
  if(empty(c->box)||!u_show(r,UH(c->key,u_hash(&m,sizeof m),live,art)))return;
  M a=inv(m);R q=isect(r,ui.s.clip);if(empty(q))return;
  int k=art?0:ui.lw,n=2*k+1,w=q.x1-q.x0+2*k;
  static u32 *rows; static int cap;
  if (n*w>cap) {
    u32 *buf=realloc(rows,(size_t)n*w*4);
    if(!buf)return;
    rows=buf,cap=n*w;
  }
  u32 level=(u32)c->level<<24;
  int prev=0;
  FR(y,q.y1-q.y0+2*k) {
    u32 *b=rows+y%n*w;
    int sy=(int)floorf(a.d*(q.y0+y-k+.5f)+a.f);
    if(y&&!a.b&&!a.c&&sy==prev) {
      if(k) memcpy(b,rows+(y-1)%n*w,4*w);
    } else FR(x,w) {
      V v=app(a,(V){q.x0+x-k+.5f,q.y0+y-k+.5f});
      b[x]=ct_at(&c->s,v.x,v.y);
    }
    prev=sy;
    if(y<2*k)continue;
    u32 *m=rows+(y-k)%n*w,*t=rows+(y+1)%n*w;
    u32 *d=ui.s.p+(q.y0+y-2*k)*ui.s.w+q.x0;
    for(int i=k;i<w-k;i++,d++){
      u32 p=m[i];
      if(!live && p) *d=over(*d,scale8(p,art?150:62));
      if(art)continue;
      int lo=p<level;
      if((m[i-k]<level)!=lo || (m[i+k]<level)!=lo || (t[i]<level)!=lo || (b[i]<level)!=lo)
        *d=mix(*d,lo?~0u:HX(0x152338),live?126:182);
    }
  }
}
static void ct_tip(CursorTip *c,int n,u32 key) {
  if(c->s.w!=n||!c->s.p) free(c->s.p),c->s=r_surf(n,n);
  else memset(c->s.p,0,4*n*n);
  c->key=key,c->level=1,c->box=(R){0};
}
static void ct_bounds(CursorTip *c) {
  int n=c->s.w,peak=0;R r={n,n,0,0};
  FR(y,n) FR(x,n) {
    int a=c->s.p[y*n+x]>>24;
    if(a) {
      peak=MAX(peak,a);
      r.x0=MIN(x,r.x0),r.x1=MAX(x+1,r.x1),r.y0=MIN(y,r.y0),r.y1=MAX(y+1,r.y1);
    }
  }
  c->box=r,c->level=MAX(1,peak/5);
}
static void ct_mark(V p) {
  int x=(int)floorf(p.x),y=(int)floorf(p.y),w=ui.lw;
  R r={x,y,x+w,y+w};u_box(RR(r,w),0,0x9effffff,0x9effffff,0),u_box(r,0,HX(TXT),HX(TXT),0);
}
static int ct_stamp(V p) {
  ui.cur=CUR_CROSS;
  if(F.down||ui.grab==IN_UI)return 1;
  static CursorTip c;
  float size=sg.size*ui.z,scale=2.8f*MAX(1,sg.aspect*.01f);
  int n=CL((int)ceilf(size*scale),48,640);
  u32 h=sg_hash(sg.page,sg.item)^UH(n);
  if(h!=c.key||!c.s.p){
    ct_tip(&c,n,h);
    if(!c.s.p)return 1;
    Stamp d=sg_build(sg.page,sg.item);
    M m=sg_matrix(.5f*n,.5f*n,n/scale,sg.tilt,sg.aspect,sg.flip);
    sg_preview(d,m,&c.s);sg_drop(&d);ct_bounds(&c);
  }
  float z=sg.size*scale/n;
  M m=mul(u_vm(),(M){z,0,0,z,p.x-n*z*.5f,p.y-n*z*.5f});
  ct_draw(&c,m,0,1);
  return 1;
}
static int tool_cursor(int t) {
  int live=ui.grab==IN_RAS||ui.grab==IN_VEC,vec=t==T_VBRUSH||t==T_VPENCIL;
  if(ui.grab==IN_ROT||ui.grab==IN_ZOOM)return 0;
  V p=u_doc(ui.x,ui.y);
  if(t==T_STAMP)return ct_stamp(u_snap(p,t));
  if(!vec&&!u_stroketool(t))return 0;
  const Brush *base=tool_brush(t);
  int mask=u_masking(t),select=mask||t==T_SELPEN||t==T_SELERASE,erase=t==T_ERASER||t==T_SELERASE;
  int wipe=t==T_ERASER&&VEC&&!mask;
  const Brush nib={.size=wipe?MAX(base->size,1):A.width,.hard=1,.psize=!wipe,.dens=1};
  if(vec||wipe)base=&nib;
  M layer=select||LY.kind==L_FOLDER?ID:live&&sk.t?r_op.m:r_keymatrix(),mi=inv(layer);
  float k=wipe||vec?1:f_scale(mi),lean=pen_axis(A.lean,mi),twist=pen_axis(A.twist,mi);
  if(!(k>0)) { ui.cur=CUR_CROSS;return 1; }
  p=app(mi,p);
  p.x=CL(p.x,-1e6f,1e6f),p.y=CL(p.y,-1e6f,1e6f);
  float press=live?pen_press(ui.p):1;
  if(vec)press=MAX(.04f,press);
  float size=base->size*(1+4*base->tsize*A.tilt)*(base->psize?base->minsize+press*(1-base->minsize):1);
  float radius=size*ui.z*.5f*(vec||wipe?f_scale(layer):1);
  ui.cur=radius<DP(5)?CUR_CROSS:CUR_NONE;
  if(radius<1.25f)return 1;
  if((vec||r_int(layer))&&!base->pixel&&!base->tip&&!base->grain&&!base->jangle&&!base->jround&&!base->scatter&&!base->jsize && (live||radius>200||vec||wipe)){
    float turn=base->angle+(base->follow==1&&live?sk.ang:base->follow==2?lean:base->follow==3?twist:0);
    turn=ui.rot/6.2831853f+(ui.flip?-turn:turn);
    V o={ui.x,ui.y};float h=radius*(base->round?base->round:1);
    u_oval(o,radius+ui.lw,h+ui.lw,turn,ui.lw,0xadffffff,0);
    u_oval(o,radius,h,turn,ui.lw,0xc6412d10,0);
    if(!live && radius>=DP(5))ct_mark(o);
    return 1;
  }
  static CursorTip c;
  u32 col=erase?HX(0xe14865):mask?HX(0x666666):select?HX(0x2280fb):t>=T_CLONE?~0u:A.col[0];
  size*=k;
  float d=ceilf(size*(base->tip?1.5f:1.08f)+size*base->scatter*2)+8;
  int n=(int)CL(d,12,480);
  float z=MAX(1,d/n);
  V org={floorf(p.x-n*.5f*z),floorf(p.y-n*.5f*z)};
  float cx=(p.x-org.x)/z,cy=(p.y-org.y)/z;
  int varied=base->scatter||base->jangle||base->jsize||base->jdens||base->jhue||base->jval||base->jsat||base->jround||base->flip||base->tip>=B_SINGLE;
  int next=live&&varied&&sk.t&&sk.n;
  u32 seed=next?sk.seed:r_seed(p.x,p.y);
  float a=live&&(base->follow==1||base->tip>=B_TIPS)?sk.ang:0;
  u32 key=UH(t,mask,n,u_hash(base,sizeof *base),col,live,base->grain?u_hash(&org,sizeof org):0,varied?seed:0,next?sk.rng:0,next?sk.n:0,
    u_hash((float[]){press,lean,A.tilt,twist,a,z,cx,cy,k},36));
  if (key!=c.key||!c.s.p) {
    ct_tip(&c,n,key);
    if(!c.s.p)return 0;
    Brush b=*base;
    int tool=t;
    if(erase || select) { tool=T_SELPEN,b.mode=0; if(select)b.wet=0; }
    else if(vec || t>=T_CLONE || t==T_WATER || t==T_BLUR) tool=T_PENCIL;
    Stroke old=sk;
    sk.sel=0;
    if(next) b.follow=1;
    r_skstart(&b,tool,&c.s,(Pen){cx,cy,press,0,A.tilt,lean,twist},k/z,col,org,seed);
    sk.ang=a;
    if(next) {
      b.follow=base->follow,sk.rng=old.rng,sk.n=old.n;
      r_dab(sk.start,1);
    } else r_skdone();
    r_skflush(),r_skfree(),sk=old;
    ct_bounds(&c);
  }
  M m=mul(mul(u_vm(),layer),(M){z,0,0,z,org.x,org.y});
  ct_draw(&c,m,live,0);
  if(!live && radius>=DP(5))ct_mark((V){ui.x,ui.y});
  return 1;
}
