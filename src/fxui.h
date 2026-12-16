static const char *const *uf_modes(char type) {
  static const char *const edges[]={"Wrap","Extend","Transparent"},*const tip[]={"Round","Flat","Filbert","Bristle"},
    *const paper[]={"Canvas","Burlap","Stone","Rough paper"},*const dots[]={"Lines","Dots","Rings"};
  return type=='w'?edges:type=='j'?tip:type=='t'?paper:type=='h'?dots:0;
}
static V uf_at(void) {
  return fx_focus(fi.fk)==2?(V){.5f+fi.fv[1]/200,.5f+fi.fv[2]/200}:blur_center;
}
static void uf_move(float x,float y,int reset) {
  V v=app(inv(uf_matrix()),u_doc(x,y));
  V q={u_clamp(v.x/D.w),u_clamp(v.y/D.h)};
  if(reset)q=(V){.5f,.5f};
  if(fx_focus(fi.fk)==2)fi.fv[1]=roundf(q.x*200-100),fi.fv[2]=roundf(q.y*200-100);
  else blur_center=q;
  u_fpreview();
}
static void uf_marker(void) {
  if(!fi.focus || ui.dlg || !fx_stage.on || fi.dlg!=DLG_FILT || !fi.dv[0] || !fx_focus(fi.fk) || uf.browse || !fx_stage.n)return;
  V q=uf_at(),p=u_scr(app(uf_matrix(),(V){q.x*D.w,q.y*D.h}));
  int h=DP(ui.big?11:7),d=DP(4);
  R old=u_scissor(ui.cv);
  FR(i,2) {
    int w=(i?1:3)*ui.lw;
    u32 c=i?~0u:0xa8251b0c;
    u_ring(p,h,w,c,0);
    u_line((V){p.x-h-d,p.y},(V){p.x+h+d,p.y},w,c,0,0,0);
    u_line((V){p.x,p.y-h-d},(V){p.x,p.y+h+d},w,c,0,0,0);
  }
  u_scissor(old);
}
static int uf_more(R *s,int k) {
  int changed=0;
  if(fx_focus(k)==1) {
    float a=blur_center.x*100,b=blur_center.y*100;
    R q=u_row(s);
    int f=u_slide(u_col(q,0,2,5),0,&a,0,100,"X   %.1f%%",1);
    f|=u_slide(u_col(q,1,2,5),0,&b,0,100,"Y   %.1f%%",1);
    if(f)blur_center=(V){a*.01f,b*.01f},changed=1;
  }
  if(k==F_TEXTURIZER) {
    Fill f={.kind=INK_TILE,.pattern=material_pattern};
    R q=u_row(s);u_text(u_cut(&q,'l',ui.big?96:70),"Texture",0,TXT);
    lib_pattern(q,&f);
    if(f.pattern!=material_pattern)material_pattern=f.pattern,changed=1;
  }
  int palette=k==F_PALETTEMAP || (k==F_FLOYD && fi.fv[2]);
  if(uf_note(k) || palette) {
    const char *why=uf_need(k);
    const char *s1=palette?"Source   Palette":k==F_PASTEALPHA?"Mask from copied pixels":k==F_DISPLACE?"Map from copied pixels":
      k==F_LAYERALPHA || fi.fv[2]?"Source   Layer below":"Source   Copied pixels";
    R q=u_row(s);
    int below=k==F_LAYERALPHA || (k==F_MATCHCOLOUR && fi.fv[2]);
    int can=palette?lib_palette(0)>0:below?fx_reference()>=0:r_cb.c && !empty(r_bounds(r_cb.c));
    if(u_tip(u_btn(u_cut(&q,'r',ui.big?44:29),I_RESET,0,can?0:OFF),palette?"Use the current palette":below?"Update from layer below":"Use the current clipboard")&W_CLICK)uf_step(fx_stage.at,5);
    u_icon(u_cut(&q,'l',ui.big?30:24),why?I_ABOUT:palette?I_PALETTE:below?I_LAYERS:I_PASTE,0);
    u_text(q,why?why:s1,0,why?0x943609:DIM);
  }
  FR(i,uf_colours(k)) {
    const char *name=k==F_REPLACE?(i?"To":"From"):k==F_KEYCOLOUR?"Remove":k==F_CMY?"Target":i?"Paper":"Ink";
    changed|=u_inkfield(s,name,fx_brush.c+i,i+1,&uf.field);
  }
  return changed;
}
