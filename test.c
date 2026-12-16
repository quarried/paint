#define PTM_TEST
#undef NDEBUG
#include <assert.h>
#include "paint.c"

static Buf file;
static char filename[128];
static void host_save(const char *k,const void *p,int n) {
  snprintf(filename,sizeof filename,"%s",k);
  file.n=0,put(&file,p,n);
}
static int offline_test(int mode) { return mode; }
static void input(void) {
  FR(web,2) {
    offline_copy=web?offline_test:0;
    u_defaults();
    FR(i,LEN(u_keys))if(u_keys[i])FR(j,i)assert(u_keys[i]!=u_keys[j]);
  }
  offline_copy=0,u_defaults();
  assert(A.force.phi==.5f);
  u_cal.active=A.sensor=DEV_FORCE,u_cal.mode=2,u_cal.lo=1;
  A.raw=.03f,u_record(0),A.raw=.22f,u_record(1),u_record(2);
  assert(!u_cal.active && !u_cal.mode && !pen_press(.03f) && pen_press(.22f)==1);
  assert(fabsf(pen_press(.125f)-.5f)<.001f);
  A.sensor=DEV_PEN;
  assert(pen_press(.22f)==.22f);
  A.sensor=0;
  Pref p=u_pref();
  int key='m'|(MOD_SHIFT|MOD_CTRL)<<9;
  p.keys[UC_N+T_PENCIL]=key,p.depth=7,p.side=1,p.alpha=108,p.zoom=135;
  p.curve[1]=(Response){{.125f,.25f,.1875f}};
  FR(legacy,2)for(int i=0;i<=UC_N-UC_OUTLINE;i+=2) {
    int off=offsetof(Pref,keys)+(UC_N-i)*2;
    Pref q=p;
    int len=legacy?offsetof(Pref,curve):sizeof p;
    if(legacy)q.o.ver=9;
    memmove((u8 *)&q+off,(u8 *)&p+off+i*2,sizeof p-off-i*2);
    u_defaults(),u_pressure(1,(Pressure){1,0,1});
    assert(u_restore((u8 *)&q,len-i*2));
    assert(A.force.phi==.22f && A.phi==1 && u_keys[UC_N+T_PENCIL]==key);
    assert(fabsf(pen_curve(A.force,.125f,1)-(legacy?.5f:.75f))<.0001f);
    assert(pen_curve(u_profile(0),.125f,0)==.125f);
    assert(u_anim.depth==7 && A.onion_alpha==108 && A.onion_side==1 && fabsf(u_anim.zoom-1.35f)<.001f);
  }
  FR(a,9)for(int b=a;b<=8;b++)for(int c=b;c<=8;c++)FR(g,3) {
    A.curve[1]=(Response){{a*.125f-.25f,b*.125f-.5f,c*.125f-.75f}};
    Pressure q={g==0?.25f:g==1?1:4,.125f,.375f};
    float last=0;
    FR(i,1025) {
      float e=pen_curve(q,.125f+i/4096.f,1);
      assert(e>=last-.000001f && e<=1);
      last=e;
    }
    assert(last==1);
  }
  p.curve[1].y[0]=NAN;
  assert(u_restore((u8 *)&p,sizeof p) && !A.curve[1].y[0] && !A.curve[1].y[1]);
  u_defaults();
  Turn t={0};
  assert(!u_detent(&t,.1f,1));
  ui.rot=u_detent(&t,.1f,1);
  assert(ui.rot>.15f);
  ui.rot+=u_detent(&t,-.16f,1);
  assert(!ui.rot);
  puts("Input and preferences passed");
}
static u32 pixel(int x,int y) {
  Tile *t=key_cur()->c->t[y/TS*TW+x/TS];
  return t?t->px[y%TS*TS+x%TS]:0;
}
static void pixels(void) {
  doc_new(120,80);
  A.tool=T_PENCIL,A.col[0]=HX(0x125aa6),A.snap=A.stab=0;
  Brush *b=tool_brush(A.tool),old=*b;
  *b=(Brush){.size=1,.minsize=1,.dens=1,.space=.05f,.hard=1,.pixel=1};
  FR(i,120) {
    int x=119-i,y=i*7%80;
    A.pixelperfect=i&1;
    ras_down(i+.2f,79-y+.2f,1),ras_move(x+.8f,y+.8f,1),ras_up();
    assert(pixel(i,79-y)==A.col[0] && pixel(x,y)==A.col[0]);
    undo();
    assert(!pixel(x,y));
  }
  A.wrap=3,ras_down(-2,-2,1),ras_move(2,2,1),ras_up(),A.wrap=0;
  assert(pixel(119,79) && pixel(0,0) && pixel(2,2));
  undo(),*b=old,A.pixelperfect=0;
  puts("Pixel endpoints, wrapping and undo passed");
}
static void marquee(void) {
  doc_new(160,120),u_tool(T_RECTSEL),u_zoom(0),app_frame(64);
  FR(i,SEL_N) {
    A.marquee=i;
    ras_down(26,29,1),ras_move(122,87,1),ras_up();
    R b=i==SEL_ROW?(R){0,87,160,88}:i==SEL_COLUMN?(R){122,0,123,120}:(R){26,29,122,87};
    assert(D.sel);
    r_outline();
    assert(!memcmp(&b,&r_olb,sizeof b) && r_nol>0 && D.sel[87*160+122]==(i>=SEL_ROW?255:0));
    undo();
    assert(!D.sel);
  }
  A.marquee=SEL_OVAL,A.ratio=A.centred=1,A.feather=5;
  ras_down(82,62,1),ras_move(104,98,1),app_frame(80);
  assert(r_op.draft);
  R b=isect(RR(((R){46,26,118,98}),r_pad(3)),CANVAS);
  int w=b.x1-b.x0;
  u8 *p=r_dup(r_op.draft,w*(b.y1-b.y0));
  ras_up();
  for(int y=b.y0;y<b.y1;y++)assert(!memcmp(D.sel+y*D.w+b.x0,p+w*(y-b.y0),w));
  free(p),undo();
  A.feather=A.ratio=A.centred=A.marquee=0;
  u_selshape(T_LASSO,1);
  V v[]={{16,12},{151,48},{64,111},{35,40}};
  FR(i,4)ras_down(v[i].x,v[i].y,1),ras_up();
  assert(r_polygon() && r_npt==4);
  app_key(K_BACK,0,1),app_key(K_ENTER,0,1);
  assert(!r_op.k && D.sel && D.sel[50*160+60] && !D.sel[89*160+46]);
  undo(),u_selshape(T_LASSO,0);
  puts("Marquee shapes, preview and polygon lasso passed");
}
static void fills(void) {
  doc_new(769,33),u_tool(T_BUCKET);
  Cel *c=key_cur()->c;
  u32 ink=A.col[0]=HX(0xe83366);
  A.tol=0,A.hardedge=1;
  FR(x,D.w)if(x&1)for(int y=1;y<D.h;y++)tile_own(c,x/TS,0)[y*TS+x%TS]=~0u;
  ras_down(0,0,1),ras_up();
  FR(y,D.h)FR(x,D.w)assert(pixel(x,y)==(y && (x&1)?~0u:ink));
  undo();
  FR(x,D.w)assert(pixel(x,2)==(x&1?~0u:0));
  doc_new(85,63);
  c=key_cur()->c;
  FR(y,63)if(y!=30)tile_own(c,0,0)[TS*y+34]=~0u;
  A.gap=4,A.feather=3;
  ras_down(11,30,1),ras_up();
  assert(pixel(9,17)==ink && !pixel(75,27));
  assert(pixel(33,28)>>24 && pixel(33,28)>>24<255);
  undo(),A.gap=A.feather=0;
  u_tool(T_WAND);
  ras_down(2,2,1),ras_up();
  assert(D.sel && D.sel[70] && !D.sel[34]);
  undo(),LY.depth=1,lay_add(L_FOLDER),LY.depth=0,sel_from_layer();
  assert(D.sel && D.sel[34] && !D.sel[22] && !D.sel[30*D.w+34]);
  undo(),A.hardedge=0,A.tol=32;
  puts("Flood spans, gap repair, soft fill and folder opacity passed");
}
static void patterns(void) {
  doc_new(173,67),u_tool(T_BUCKET);
  u32 p[15],fg=A.col[0]=HX(0xa62448),bg=A.col[1]=HX(0x1e689d);
  Buf b={0};
  FR(k,3) {
    FR(i,15)p[i]=k?RGBA(i*13,i*11,217,k==1?255:18*i):0xff000000u+0x10101u*i;
    int id=b_img(&(Img){p,5,3},IT_DARK,1);
    assert(id);
    A.bucket=r_plain,A.bucket.pattern=id,A.bucket.kind=INK_TILE;
    const Buf *v=l_pack(1,id);
    assert(v->n && l_unpack(1,v->p,v->n)==id);
    assert(a_patwrite(&b) && a_pat("Adobe.pat",b.p,b.n) && L.grain[L.n[LB_GRAIN]-1].id==id);
    b.n=0;
    assert(k_gpat(&b) && k_gimp("GIMP.pat",b.p,b.n) && L.grain[L.n[LB_GRAIN]-1].id==id);
    b.n=0,ui.fly=ui.sheet=0;
    ras_down(2,1,1),ras_up();
    FR(y,D.h)FR(x,D.w)assert(pixel(x,y)==premul(p[y%3*5+x%5]));
    undo();
  }
  free(b.p);
  A.bucket.x=-13,A.bucket.y=4,A.bucket.local=1;
  D.sel=r_mask(0);
  for(int y=7;y<29;y++)for(int x=3;x<136;x++)D.sel[y*D.w+x]=255;
  int top=r_top;
  app_key(K_BACK,MOD_SHIFT,1);
  assert(ui.dlg==DLG_FILL);
  u_fillpreview(1);
  FR(y,D.h)FR(x,D.w)assert(pixel(x,y)==(D.sel[y*D.w+x]?premul(p[(y-2)%3*5+x%5]):0));
  u_fillpreview(0),u_close(0);
  assert(!pixel(17,9) && r_top==top);
  app_key(K_DEL,MOD_ALT,1);
  assert(pixel(5,7)==fg && !pixel(5,6));
  app_key(K_BACK,MOD_CTRL,1);
  assert(pixel(5,7)==bg && !pixel(5,6));
  undo(),undo();
  A.bucket=r_plain,A.bucket.kind=INK_GRAD;
  u_do(UC_FILL),u_close(1);
  assert(pixel(3,10)==fg && pixel(135,10)==bg);
  undo(),r_unmask(D.sel),D.sel=0,r_solid(0),lay_mask(MASK_SET);
  assert(LY.mask && LY.medit);
  memset(LY.mask,0,12);
  A.bucket=r_plain,A.bucket.kind=INK_BG;
  ras_down(15,1,1),ras_up();
  FR(i,D.w*D.h)assert(!LY.mask[i]);
  undo();
  assert(!LY.mask[1] && LY.mask[14]==255 && pixel(15,1)==fg);
  ras_down(2,0,1),ras_up();
  assert(!LY.mask[1] && LY.mask[14]==255);
  undo();
  u_tool(T_GRAD),ras_down(.5f,.5f,1),ras_move(100.5f,.5f,1),ras_up();
  assert(LY.mask[0]==255 && abs(LY.mask[50]-128)<2 && !LY.mask[101] && pixel(10,0)==fg);
  undo();
  assert(!LY.mask[1] && LY.mask[14]==255);
  u_do(UC_FILL),u_fillpreview(1),u_close(0);
  assert(!LY.mask[1] && LY.mask[14]==255 && pixel(14,0)==fg);
  redo();
  assert(LY.mask[0]==255 && !LY.mask[101]);
  lay_add(L_VECTOR),lay_mask(MASK_SET);
  assert(u_masking(T_BUCKET) && u_choice(T_GRAD)==T_GRAD);
  r_solid(1);
  assert(!LY.mask[101] && LY.kind==L_VECTOR);
  undo(),lay_add(L_FOLDER),lay_mask(MASK_SET),r_solid(1);
  assert(!LY.mask[101] && LY.kind==L_FOLDER);
  doc_new(257,192),A.bucket=r_plain,r_solid(1);
  Cel *c=key_cur()->c;
  assert(c->t[0] && c->t[0]==c->t[TW+1]);
  tile_own(c,1,1)[0]=fg;
  assert(pixel(0,0)==bg && pixel(64,64)==fg);
  undo(),redo();
  assert(pixel(0,0)==bg && pixel(64,64)==fg);
  puts("Pattern colour, repeat, fills, selection, layer mask and undo passed");
}
static void refinement(void) {
  doc_new(207,119),u_tool(T_RECTSEL);
  int x=99,y=62;
  ras_down(x,y,1),ras_move(x+1,y+1,1),ras_up();
  u8 *m=r_mask(0);
  R prev={0},src=r_maskbox(D.sel);
  for(int i=1;i<=99;i+=7) {
    assert(r_refine(m,src,&prev,(Refine){.shift=i,.opacity=100}));
    FR(j,D.h)FR(k,D.w) {
      int a=abs(k-x),b=abs(j-y);
      assert(m[j*D.w+k]==(MAX(a,b)<=i && a+b<=i+i/2?255:0));
    }
  }
  r_unmask(m),sel_all(),u_do(UC_REFINE);
  assert(r_refining && ui.dlg==DLG_REFINE);
  u_ref.value.border=5,m=u_refmask();
  FR(j,D.h)FR(i,D.w)assert(m[j*D.w+i]==(MIN(MIN(i,j),MIN(D.w-1-i,D.h-1-j))<5?255:0));
  u_close(1),undo();
  assert(D.sel[y*D.w+x] && r_pos<r_top);
  u_do(UC_REFINE),u_ref.value=(Refine){.shift=-2,.feather=12,.contrast=48,.opacity=75};
  assert(u_refmask() && u_ref.m[y*D.w+x]==191);
  u_close(0),redo();
  assert(!D.sel[y*D.w+x]);
  sel_none(),lay_add(L_RASTER);
  assert(!D.sel);
  u_do(UC_RESELECT);
  assert(D.sel && D.sel[0] && !D.sel[y*D.w+x]);
  puts("Selection edges, border, preview and reselect passed");
}
static void stamps(void) {
  doc_new(96,96),u_tool(T_STAMP);
  FR(i,LEN(sg_names))FR(j,12) {
    sg.page=i,sg.item=j,sg.opacity=48,sg.size=72;
    Img a={0};
    FR(k,2) {
      if(k)lay_add(L_VECTOR);
      vec_down(48,48,1),vec_up();
      Img b=i2_flat();
      if(!k)a=b;
      else {
        assert(!memcmp(a.p,b.p,4*96*96));
        free(a.p),free(b.p);
      }
      assert(!empty(r_bounds(key_cur()->c)));
      undo();
      assert(empty(r_bounds(key_cur()->c)));
      if(k)undo();
    }
  }
  printf("%d raster and vector stamps matched\n",12*LEN(sg_names));
}
static void adjustments(void) {
  doc_new(82,66),D.bg=0;
  u32 ink=HX(0x247c87);
  FR(i,TS*TS)tile_own(LY.k->c,0,0)[i]=scale8(ink,1+i%255);
  int top=r_pos;
  filter(F_INVERT,0,0,0),undo();
  FR(i,3) {
    if(!i)filter_preview(F_BLUR,.2f,0,0,0);
    if(i==1)assert(r_float());
    if(i==2)A.tool=T_PENCIL,ras_down(6,4,1),ras_move(18,14,1);
    composite(),ras_cancel();
    assert(r_pos==top && r_top==top+1 && pixel(62,3)==ink);
    redo();
    assert(pixel(62,3)==(ink^0xffffff));
    undo();
  }
  int n=0;
  FR(i,F_N)if(fx_live(i)) {
    filter(i,.19f,.42f,.71f);
    Img a=i2_flat();undo();
    Adjust q=fx_adjust(i,.19f,.42f,.71f);
    LY.fx=r_dup(&q,sizeof q),LY.nfx=1;
    Img b=i2_flat();
    assert(!memcmp(a.p,b.p,4*a.w*a.h));
    free(a.p),free(b.p),free(LY.fx),LY.fx=0,LY.nfx=0,n++;
  }
  u_dialog(DLG_FILT,F_INVERT),u_adjstart(1),u_fpreview(0),u_close(1);
  assert(LY.nfx && pixel(62,3)==ink && composite()[3*D.w+62]==(ink^0xffffff));
  r_clipboard=0,pix_copy(0),r_paste();
  assert(LY.nfx && LY.fx!=CS.l[0].fx);
  fx_apply_layer();
  assert(!LY.nfx && pixel(62,3)==(ink^0xffffff));
  undo(),undo();
  assert(LY.nfx && CS.nl==1);
  printf("%d layer adjustments, clipboard and canceled edits passed\n",n);
}
static void filtering(void) {
  doc_new(167,151),D.bg=0,D.sel=r_mask(0);
  int n=D.w*D.h;
  F4 *p=malloc(n*2*sizeof(F4));
  FR(i,n) {
    int x=i%D.w,y=i/D.w;
    tile_own(LY.k->c,x/TS,y/TS)[y%TS*TS+x%TS]=premul((u32)i*0x85ebca6b);
    p[i]=r_all(D.sel[i]=(x>=68 && x<104 && y>80 && y<110)?255:0);
  }
  r_gauss(p,p+n,D.w,D.h,4.2f,3);
  assert(r_feather(D.sel,4.2f));
  FR(i,n)assert(D.sel[i]==(u8)(p[i][0]+.5f));
  free(p);
  int kinds[]={F_BLUR,F_MOTION,F_CA,F_SHARP,F_RIPPLE,F_EDGES,F_MOSAIC,F_BLOOM,F_SHADOW};
  R b=r_maskbox(D.sel);
  FR(i,LEN(kinds)) {
    filter_preview(kinds[i],.13f,.21f,.19f,0);
    r_op.limit=b,r_flush();
    u32 *a=r_flat(LY.k->c,CANVAS);
    r_op.limit=CANVAS,r_filt();
    u32 *q=r_flat(LY.k->c,CANVAS);
    assert(!memcmp(a,q,n*4));
    free(a),free(q);
  }
  ras_cancel();
  puts("Feather and cropped filters matched the full canvas");
}
static Shape square(int x) {
  Shape s={.sel=1,.closed=1,.m=ID,.alpha=1,.fill=f_solid(HX(0x0e70b1))};
  FR(i,4)f_node(&s,(Node){.x=x+(i==1||i==2)*40,.y=8+(i>1)*40,.w=1,.brk=!i});
  return s;
}
static void paths(void) {
  doc_new(96,64),lay_add(L_VECTOR);
  Cel *c=key_cur()->c;
  f_put(c,0,square(8)),f_put(c,1,square(32)),vec_cache(c);
  c->s[1].fill=f_solid(HX(0x68cf3a));
  A.line=u_variant(&c->s->fill,P_RADIAL,1);
  assert(A.line.c[0]!=A.line.c[1]);
  vec_style(FS_INK);
  assert(f_cel()->s[1].fill.c[0]==HX(0x68cf3a));
  undo();
  int inside[]={7,1,2,5};
  FR(i,4) {
    vec_path(i);
    assert(f_cel()->ns==1);
    FR(j,3)assert(f_inside(f_cel()->s,(V){16+22*j,22})==((inside[i]>>j)&1));
    undo();
    assert(f_cel()->ns==2);
  }
  u_do(UC_PATHCOMPOUND),u_do(UC_PATHREVERSE);
  assert(f_cel()->ns==1 && f_end(f_cel()->s,0)==4 && !f_inside(f_cel()->s,(V){37,20}));
  u_do(UC_PATHWIND);
  assert(f_inside(f_cel()->s,(V){37,20}));
  u_do(UC_PATHSEPARATE),u_do(UC_PATHOPEN),u_do(UC_PATHJOIN);
  assert(f_cel()->ns==1 && f_cel()->s->nn==8 && !f_cel()->s->closed);
  undo(),redo(),u_do(UC_PATHCLOSE);
  assert(f_cel()->s->closed);
  FR(i,4) {
    Shape s=square(0),q=square(40);
    s.nn=q.nn=2,s.closed=q.closed=0;
    s.n[0].w=.1f,s.n[1].w=.6f,q.n[0].w=.6f,q.n[0].ox=5;
    if(i&1)f_rev(&s);
    if(i&2)f_rev(&q);
    f_joinpaths(&s,&q);
    assert(s.nn==3 && s.n->w==.1f && s.n[1].ox==5 && f_end(&s,0)==3);
    shape_free(&s),shape_free(&q);
  }
  puts("Path geometry and history passed");
}
static void artwork(void) {
  doc_new(216,128),lay_add(L_VECTOR);
  A.tool=T_STAMP,sg=sg_start,sg.page=SG_PETS,sg.size=80;
  vec_down(52,68,1),vec_up();
  Cel *c=f_cel();
  assert(c && c->ns==1 && c->s->kind==S_SYM);
  Shape s=*c->s;
  s.m.e+=100,s.blur=3,s.glow=8,s.shadow=5,s.alpha=.75f,s.tint=0x506750de,s.fxcol=0x90080a3b;
  f_put(c,1,s);
  Shape t={.kind=S_TEXT,.size=14,.alpha=1,.m=ID,.width=2,.fill=f_solid(~0u),.line=f_solid(HX(0x123456))};
  t.m.f=18,t_assign(&t,"Caption"),f_put(c,2,t),vec_cache(c);
  Img a=i2_flat();
  Buf b={0};
  assert(vg_save(&b));
  app_mode(1);
  assert(app_file("Symbols.svg",b.p,b.n));
  c=f_cel();
  assert(D.ns==2 && c && c->ns==3 && c->s->sym==c->s[1].sym && c->s[1].shadow==5);
  assert(c->s[2].kind==S_TEXT && c->s[2].line.kind && !strcmp(t_str(c->s+2),"Caption"));
  Img q=i2_flat();
  assert(a.w==q.w && a.h==q.h && !memcmp(a.p,q.p,q.w*q.h*4));
  free(a.p),free(q.p),free(b.p);
  puts("SVG symbols, type and effects matched");
}
static void illustrator(void) {
  doc_begin(127,97);
  D.bg=~0u;
  Layer *l=j_lay(L_RASTER,"Wash",0,0,180,1);
  u32 p[75*83];
  FR(i,75*83)p[i]=RGBA(i%75,i/75,116,i%256);
  cel_blit(l->k->c,&(Img){p,75,83},49,11);
  Cel *c=j_lay(L_VECTOR,"Pen (2)",0,0,255,1)->k->c;
  Shape pen=square(7);
  pen.line=f_solid(HX(0xf58723)),pen.width=3,pen.stroke=(LineStyle){.n=2,.dash={5,3},.offset=2};
  pen.n[1].ox=8,pen.n[2].ix=-11;
  f_put(c,0,pen);
  FR(i,2) {
    Shape q=square(62);
    q.m.f=i*42;
    q.fill=(Paint){.kind=i?P_RADIAL:P_LINEAR,.c={HX(0x0a8fde),HX(0xfdb342)},.n=1,.at={119},.cx={HX(0xbd50de)},
      .g=i?(M){19,-5,5,16,82,28}:(M){23,9,-9,23,72,17}};
    FR(j,4)f_node(&q,(Node){.x=73+(j==1||j==2)*8,.y=17+(j>1)*11,.w=1,.brk=!j});
    f_put(c,c->ns,q);
  }
  vec_cache(c),D.lay=1,doc_end(1);
  Img before=i2_flat();
  Buf b={0};
  assert(ai_save(&b));
  app_mode(1);
  assert(app_file("Drawing.ai",b.p,b.n));
  free(b.p);
  assert(CS.nl==2 && CS.l[0].kind==L_RASTER && LY.kind==L_VECTOR && !strcmp(LY.name,"Pen (2)"));
  c=LY.k->c;
  assert(c->ns==3 && c->s[0].stroke.n==2 && c->s[0].n[1].ox!=0);
  FR(i,2)assert(c->s[i+1].nn==8 && c->s[i+1].fill.kind==(i?P_RADIAL:P_LINEAR) && c->s[i+1].fill.at[0]==119);
  Img after=i2_flat();
  assert(before.w==after.w && before.h==after.h);
  int e=0;
  FR(i,D.w*D.h)FR(j,3)e+=abs((int)CH(before.p[i],j)-(int)CH(after.p[i],j));
  assert(e<D.w*D.h);
  free(before.p),free(after.p);
  const char *old="%!PS-Adobe-2.0\n%%Creator: Adobe Illustrator\n%%BoundingBox: 0 0 60 75\n%%EndProlog\n"
    "8 10 translate 2 dup scale 1 0 0 0 k 2 2 m 3 4 L 5 5 6 8 V b\n%%Trailer\n";
  app_mode(1);
  assert(app_file("Legacy.ai",(const u8 *)old,strlen(old)));
  Shape *s=LY.k->c->s;
  V v=app(s->m,(V){2,2});
  assert(fabsf(v.x-16)<.001f && fabsf(v.y-244.f/3)<.001f && s->closed && s->nn==3);
  puts("Illustrator layers, curves, gradients, images and page transforms passed");
}
static void studios(void) {
  doc_begin(519,259);
  int n=D.w*D.h;
  D.bg=HX(0xafd7c5);
  Layer *l=j_lay(L_RASTER,"Base",1,0,255,1);
  u32 *p=malloc(n*4);
  FR(i,n)p[i]=RGBA(i&255,i/D.w,90,255);
  cel_blit(l->k->c,&(Img){p,D.w,D.h},0,0);
  l->mask=r_mask(0);
  FR(i,n)l->mask[i]=i%256;
  l=j_lay(L_RASTER,"Ink",2,B_MULTIPLY,153,1);
  l->alock=1,l->mask=r_mask(0),l->mhide=1;
  FR(i,n)l->mask[i]=i%519<315?255:i%256;
  cel_blit(l->k->c,&(Img){p,90,80},199,138),free(p);
  j_lay(L_FOLDER,"Fold",1,B_PASS,255,1)->open=0;
  j_lay(L_FOLDER,"All",0,0,255,1);
  j_lay(L_RASTER,"Spare",0,0,255,0)->lock=1;
  D.lay=1,doc_end(1);
  Img ref=i2_flat();
  const char *ext[]={"art.clip","art.sai","art.procreate"};
  int (*write[])(Buf *)={cl_save,st_write1,st_writepro};
  FR(k,3) {
    Buf b={0};
    assert(write[k](&b));
    doc_new(16,16),app_mode(1);
    assert(app_file(ext[k],b.p,b.n));
    free(b.p);
    assert(D.w==519 && D.h==259 && D.lay==1 && !strcmp(LY.name,"Ink") && CS.nl==5);
    if(!k) {
      assert(D.bg==HX(0xafd7c5) && !CS.l[2].open && CS.l[2].blend==B_PASS && !CS.l[4].vis && CS.l[4].lock);
      assert(LY.mask && LY.mhide && LY.depth==2 && LY.alock && LY.op==153 && LY.blend==B_MULTIPLY);
      FR(i,n)assert(CS.l[0].mask[i]==i%256 && LY.mask[i]==(i%519<315?255:i%256));
      Img after=i2_flat();
      assert(!memcmp(ref.p,after.p,n*4));
      free(after.p);
    }
  }
  free(ref.p);
  puts("CLIP layers and masks, active layers in CLIP, SAI and Procreate passed");
}
static void tip_match(const Tip *a,const Tip *b) {
  assert(a->w==b->w && a->h==b->h && !memcmp(a->a,b->a,a->w*a->h));
  assert(!!a->c==!!b->c && (!a->c || !memcmp(a->c,b->c,a->w*a->h*4)));
}
static void presets(void) {
  FR(i,L.n[LB_BRUSH]) {
    Brush b=L.brush[i];
    b_bound(&b);
    assert(b.size==L.brush[i].size && b.scatter==L.brush[i].scatter && b.space==L.brush[i].space);
  }
  Brush old=A.b[T_PENCIL];
  int tool=A.tool,s=set_new(LB_BRUSH,"Test","Brushes",1);
  int tip[]={0,15,LEN(b_tips),B_SINGLE+1};
  FR(i,LEN(tip)) {
    Brush b=b_new("",17.5f+i,tip[i]);
    snprintf(b.name,sizeof b.name,"\"Ink\" \\ & Café %d",i);
    b.space=.27f+i,b.angle=.875f,b.dens=.6f,b.mode=B_MULTIPLY,b.scatter=7;
    b.psize=i&1,b.pdens=i>>1,b.minsize=.17f,b.mindens=.28f;
    if(i==1)b.grain=5,b.tex=.65f;
    lib_add(LB_BRUSH,&b);
  }
  FR(i,LEN(tip)) {
    Brush b=L.brush[L.set[s].first+i];
    A.tool=T_PENCIL,A.b[T_PENCIL]=b;
    Buf p={0};
    assert(k_gtool(&p));
    put8(&p,0);
    Brush a=b_new("",20,0);
    assert(k_gtp(&a,(char *)p.p));
    b_bound(&a),free(p.p);
    assert(!strcmp(a.name,b.name) && a.angle==b.angle && a.size==b.size && a.dens==b.dens && a.mode==b.mode);
    assert(a.psize==b.psize && a.pdens==b.pdens && a.scatter==7 && fabsf(a.space-b.space)<.00001f);
    p=(Buf){0};
    assert(k_kwrite(&p) && k_krita("Test.kpp",p.p,p.n));
    free(p.p);
    a=L.brush[L.n[LB_BRUSH]-1];
    assert(!strcmp(a.name,b.name) && a.size==b.size && a.mode==b.mode && a.dens==b.dens);
    assert(a.psize==b.psize && a.pdens==b.pdens && a.scatter==7 && fabsf(a.space-b.space)<.00001f);
    if(i==1)tip_match(grain_get(b.grain),grain_get(a.grain));
    tip_match(tip_get(b.tip),tip_get(a.tip));
    if(b_trail(b.tip)) {
      const BPipe *q=b_pipe(a.tip);
      assert(q && q->n==12);
      FR(j,q->n)tip_match(tip_get(q->frame[j]),tip_get(b_sticker(b.tip,j)));
    }
  }
  Brush a=b_new("",12,0);
  assert(!k_gtp(&a,"(name \"Brush\")") && !k_gtp(&a,"# GIMP tool preset\n(tool-options \"GimpZoomOptions\")"));
  assert(k_gtp(&a,"# GIMP tool preset\n(tool-options \"GimpPaintOptions\" (jitter-amount 1) (use-jitter no))") && !a.scatter);
  Buf o={0};
  l_view[LB_BRUSH].set=s;
  assert(k_bundle(&o) && k_krita("Ink.bundle",o.p,o.n));
  int q=l_view[LB_BRUSH].set;
  assert(q>=0 && L.set[q].n==LEN(tip));
  FR(i,LEN(tip))tip_match(tip_get(tip[i]),tip_get(L.brush[L.set[q].first+i].tip));
  free(o.p),ui.fly=0,A.b[T_PENCIL]=old,A.tool=tool;
  puts("Krita presets, brush sets and GIMP tool presets passed");
}
static void exchange(void) {
  doc_begin(96,64);
  Layer *l=j_lay(L_RASTER,"Background",0,0,255,1);
  Adjust a=fx_adjust(F_GRADMAP,.5f,.3f,.05f);
  l->fx=r_dup(&a,sizeof a),l->nfx=1;
  Cel *c=j_lay(L_VECTOR,"Paths",0,0,255,1)->k->c;
  Shape s=square(4);
  s.n->w=.25f,s.line=f_solid(HX(0x183747)),s.width=5,s.n[2].ix=10;
  f_put(c,0,s);
  Shape t={.kind=S_TEXT,.m=ID,.size=12,.alpha=1,.fill=f_solid(HX(0xfaac00))};
  t.m.f=25;
  const char *msg="Hello\nCafé ★ 漢字\nA line longer than the old field for text, with enough characters to check that it survives a round trip through every project attachment.";
  t_assign(&t,msg),t_bake(&t),f_put(c,1,t),vec_cache(c);
  D.lay=1,CS.nf=2,D.sel=r_mask(0),D.sel[3]=255,doc_end(1);
  doc_flip(1),doc_rot90(1),doc_resize(128,90,1),undo(),redo();
  assert(!strcmp(t_str(f_cel()->s+1),msg));
  FR(i,3)undo();
  int count=0;
  for(int i=0;fmt_at(i);i++) {
    const Fmt *f=fmt_at(i);
    if(i && !fmt_bundle(f))continue;
    A.embed=1,file.n=0;
    file_save(i);
    if(!file.n)fprintf(stderr,"Export failed for %s\n",f->name);
    assert(file.n);
    doc_new(16,16),app_mode(1);
    assert(app_file(filename,file.p,file.n));
    assert(CS.nl==2 && D.w==96 && D.h==64 && CS.nf==2 && D.sel && D.sel[3]);
    assert(CS.l->nfx==1 && CS.l->fx->kind==F_GRADMAP && CS.l->fx->ink.c[0]==a.ink.c[0]);
    c=CS.l[1].k->c;
    assert(c->ns==2 && c->s->n->w==.25f && !strcmp(t_str(c->s+1),msg));
    count++;
  }
  free(file.p);
  printf("%d editable exports reopened\n",count);
}
int main(void) {
  app_boot(1280,800,1,0);
  FR(i,3)app_frame(16*i);
  input(),pixels(),marquee(),fills(),patterns(),refinement(),adjustments(),filtering(),stamps(),paths(),artwork(),illustrator(),studios(),presets(),exchange();
  return 0;
}
