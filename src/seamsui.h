static int seam_open(void) {
  u_before(),ras_commit();
  return seam_init();
}
static int seam_close(int ok) {
  if(ok && !seam_apply())return toast("Could not resize the layer. The original is unchanged"),0;
  return seam_done(),1;
}
static void seam_preview(R r) {
  u_sunk(r,1),r=u_in(r,DP(4));
  int w=seam.original?seam.w:seam.dw,h=seam.original?seam.h:seam.dh;
  float scale=MIN((float)(r.x1-r.x0)/MAX(seam.w,seam.dw),(float)(r.y1-r.y0)/MAX(seam.h,seam.dh));
  if(scale<=0)return;
  int width=MAX(1,(int)roundf(w*scale)),height=MAX(1,(int)roundf(h*scale));
  int l=(r.x0+r.x1-width)/2,t=(r.y0+r.y1-height)/2;
  R box={l,t,l+width,t+height};
  if(!u_show(box,UH(seam.rev,seam.layer,seam.frame,seam.dw,seam.dh,seam.mode,seam.original)))return;
  if(!seam.original && !seam_build())return;
  R c=isect(box,ui.s.clip);int step=MAX(1,DP(5));
  for(int y=c.y0;y<c.y1;y++)for(int x=c.x0;x<c.x1;x++) {
    V p={(x-l+.5f)/width,(y-t+.5f)/height};
    if(!seam.original)p=seam_source(p.x,p.y);
    int i=CL((int)(p.x*seam.x.w),0,seam.x.w-1),j=CL((int)(p.y*seam.x.h),0,seam.x.h-1);
    SeamPixel v=seam.x.src[j*seam.x.w+i];
    u32 col=over(((x-l)/step+(y-t)/step)&1?~0u:HX(0xe3e8ee),v.color);
    if(seam.mode && v.mask)col=mix(col,seam.mode==1?HX(0x09bb87):HX(0xf34941),v.mask/2);
    ui.s.p[y*ui.w+x]=col;
  }
}
static void seam_panel(R r) {
  static const char *const modes[]={"Ignore","Protect","Prefer removal"};
  int row=ui.row,rows=4+!!D.sel;
  int side=r.x1-r.x0>=DP(344) && r.y1-r.y0<DP(rows*(row+(ui.big?2:1))+96);
  R image={0};
  if(side)image=u_cut(&r,'r',(r.x1-r.x0)/ui.k-228),u_cut(&r,'r',8);
  if(ui.big)ui.row=CL((int)((r.y1-r.y0)/ui.k)/(side?rows:rows+2)-2,30,row);
  R q=u_row(&r);
  if(u_tip(u_btn(u_cut(&q,'r',ui.big?74:58),-1,"Reset",0),"Restore the original layer dimensions")&W_CLICK)
    seam.dw=seam.w,seam.dh=seam.h,seam.original=0;
  u_text(q,u_f(side?"%d × %d px":"Layer pixels    %d × %d",seam.w,seam.h),0,DIM);
  if(u_slidei(u_row(&r),"Width",&seam.dw,1,D.w,"%.0f px"))seam.original=0;
  if(u_slidei(u_row(&r),"Height",&seam.dh,1,D.h,"%.0f px"))seam.original=0;
  if(D.sel) {
    int n=u_combo(u_row(&r),"Selection",modes,LEN(modes),seam.mode);
    if(n>=0)seam.mode=n,seam.original=0;
  }
  q=u_row(&r);
  if(u_check(u_cut(&q,'l',ui.big?118:108),"Show original",seam.original))seam.original^=1;
  u_text(q,u_f("%.0f%% × %.0f%%",100.*seam.dw/seam.w,100.*seam.dh/seam.h),2,DIM);
  ui.row=row;
  if(side)return seam_preview(image);
  if(r.y1-r.y0>DP(2*ui.row)) {
    q=u_cut(&r,'b',ui.row);
    u_text(q,seam.mode==1?"Green protects selected pixels":seam.mode==2?"Red favours removal when shrinking":"Current layer only. Canvas size stays fixed.",1,DIM);
  }
  seam_preview(r);
}
