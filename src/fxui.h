static const char *const *uf_modes(char type) {
  static const char *const edges[]={"Wrap","Extend","Transparent"},*const tip[]={"Round","Flat","Filbert","Bristle"},
    *const paper[]={"Canvas","Burlap","Stone","Rough paper"},*const dots[]={"Lines","Dots","Rings"};
  return type=='w'?edges:type=='j'?tip:type=='t'?paper:type=='h'?dots:0;
}
static V uf_at(void) {
  return uf_focus(ui.fk)==2?(V){.5f+ui.fv[1]/200,.5f+ui.fv[2]/200}:blur_center;
}
static void uf_move(float x,float y,int reset) {
  V v=app(r_op.mi,u_doc(x,y));
  V q={u_clamp(v.x/D.w),u_clamp(v.y/D.h)};
  if(reset)q=(V){.5f,.5f};
  if(uf_focus(ui.fk)==2)ui.fv[1]=roundf(q.x*200-100),ui.fv[2]=roundf(q.y*200-100);
  else blur_center=q;
  r_op.h=0,u_fpreview(0);
}
static void uf_marker(void) {
  if(ui.dlg!=DLG_FILT || !ui.dv[0] || !uf_focus(ui.fk) || r_op.k!=O_FILT)return;
  V q=uf_at(),p=u_scr(app(r_op.m,(V){q.x*D.w,q.y*D.h}));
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
  if(uf_focus(k)==1) {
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
  if(uf_note(k)) {
    const char *why=uf_need(k);
    const char *s1=k==F_PASTEALPHA?"Mask from copied pixels":k==F_DISPLACE?"Map from copied pixels":
      k==F_LAYERALPHA || ui.fv[2]?"Source   Layer below":"Source   Copied pixels";
    R q=u_row(s);
    u_icon(u_cut(&q,'l',ui.big?30:24),why?I_ABOUT:k==F_LAYERALPHA || (k==F_MATCHCOLOUR && ui.fv[2])?I_LAYERS:I_PASTE,0);
    u_text(q,why?why:s1,0,why?0x943609:DIM);
  }
  FR(i,uf_colours(k)) {
    const char *name=k==F_REPLACE?(i?"To":"From"):k==F_KEYCOLOUR?"Remove":k==F_CMY?"Target":i?"Paper":"Ink";
    changed|=u_inkfield(s,name,fx_brush.c+i,i+1,&uf.field);
  }
  return changed;
}
