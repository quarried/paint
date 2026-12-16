static int hist_request;
static void hist_name(int icon,const char *title) {
  D.step.icon=(unsigned)icon<I_N?icon:I_HISTORY;
  u_copy(D.step.name,sizeof D.step.name,title);
  int n=(int)strlen(D.step.name);
  if(n>=3 && !strcmp(D.step.name+n-3,"..."))D.step.name[n-3]=0;
}
static void hist_capture(void) {
  int t=(unsigned)A.tool<T_N?A.tool:T_PENCIL,i=hist_cmd?hist_cmd-1:UC_N+t;
  hist_name(u_cxicon(i),!hist_cmd && t<=T_ERASER && *A.b[t].name?A.b[t].name:u_action(i));
}
static Doc *hist_doc(int i) {
  return i==r_pos?(r_op.back.s?&r_op.back:&D):r_h+i-(i>r_pos);
}
static int hist_saved(void) {
  if(r_saved)FR(i,r_top+1)if(hist_doc(i)->rev==r_saved)return i;
  return -1;
}
static void hist_jump(int i) {
  if((unsigned)i>(unsigned)r_top)return;
  u_before();
  if(r_op.k)ras_cancel();
  int w=D.w,h=D.h;
  r_travel(i),F.node=ui.gi=-1;
  if(D.w!=w || D.h!=h)u_zoom(0);
  ui_dirty();
}
static void hist_apply(void) {
  int k=hist_request;hist_request=0;
  if(k>0)hist_jump(k-1);
  else if(k<0 && -k<=r_top+1)u_before(),tab_branch(hist_doc(-k-1));
}
static void hist_panel(R r) {
  static const char *const items[]={"Go to step","Open as new document"};
  static u32 last;
  static int tab=-1,pos=-1,height;
  int big=ui.big,save=hist_saved(),step=big?38:25;
  R bar=u_cut(&r,'t',step);
  u_cbtn(u_cut(&bar,'l',step),UC_UNDO,FLAT),u_cbtn(u_cut(&bar,'l',step),UC_REDO,FLAT);
  u_cbtn(u_cut(&bar,'r',step),UC_DUPDOC,FLAT),u_cbtn(u_cut(&bar,'r',step),UC_LASTSAVE,FLAT);
  if(bar.x1-bar.x0>=DP(54))u_text(bar,u_f("%d / %d",r_pos,r_top),1,DIM);
  u_cut(&r,'t',3),u_sunk(r,1);
  R v=u_in(r,u_edge()),old=ui.clip,s=u_scroll(35,v);
  u32 rev=hist_doc(r_pos)->rev;
  int reveal=ui.mode==M_HASH && (rev!=last || tab!=tab_index() || pos!=r_pos || height!=v.y1-v.y0);
  if(reveal)last=rev,tab=tab_index(),pos=r_pos,height=v.y1-v.y0;
  FR(i,r_top+1) {
    R q=u_cut(&s,'t',step);
    if(i==r_pos && reveal)u_sc[35].reveal=q.y1>v.y1?q.y1-v.y1:MIN(0,q.y0-v.y0);
    if(q.y0>=v.y1 || q.y1<=v.y0){ui.id++;continue;}
    Doc *d=hist_doc(i);
    int named=!!*d->step.name,on=i==r_pos,f=u_cell(q,on);
    const char *label=named?d->step.name:*d->name?"Opened document":"New canvas";
    if(f&W_HOT)u_tip(f,u_f("%s   %s%s",label,on?"Current step":i<r_pos?"Undo to here":"Redo to here",i==save?"   Saved":""));
    if(f&W_CLICK)hist_request=i+1;
    if(f&W_RIGHT){u_popup(ui.id,q,items,LEN(items),-1);PICS(I_HISTORY,I_DUP);}
    int pick=u_picked(ui.id);
    if(pick>=0)hist_request=pick?-i-1:i+1;
    if(ui.mode<M_HASH)continue;
    R a=u_cut(&q,'l',7);
    if(on)u_box(u_mid(a,3,step-8),1,HX(0x19a3fb),HX(0x025fae),0);
    u_icon(u_cut(&q,'l',big?31:23),named?d->step.icon:*d->name?I_FOLDER:I_RASTER,i>r_pos);
    u_cut(&q,'l',3),u_cut(&q,'r',4);
    if(i==save)u_icon(u_cut(&q,'r',big?26:20),I_SAVE,0);
    u_text(q,label,0,on?0x063864:i>r_pos?0x68819a:TXT);
  }
  u_scrolled(35,v,s,old);
}
static void info_panel(R r) {
  static const char *const labels[]={"Luminance","Red","Green","Blue","Alpha"};
  static const u32 col[]={0x296598,0xcb4250,0x008354,0x1879d3,0x646680};
  static int x,y,channel,stamp=-1,peak,bin[5][256],count,step,tab=-1;
  if(!r_cv || r_cw!=D.w || r_ch!=D.h)return;
  if(ui.mode==M_HASH) {
    if(tab!=tab_index())tab=tab_index(),x=D.w/2,y=D.h/2;
    V p=u_doc(ui.x,ui.y);
    if(ui.hot==U_CANVAS && p.x>=0 && p.y>=0 && p.x<D.w && p.y<D.h)x=p.x,y=p.y;
    x=MIN(x,D.w-1),y=MIN(y,D.h-1);
    if(stamp!=r_rev) {
      memset(bin,0,sizeof bin),stamp=r_rev,count=0;
      step=MAX(1,(int)ceilf(sqrtf((float)D.w*D.h/65536)));
      for(int j=MIN(step/2,D.h-1);j<D.h;j+=step)for(int i=MIN((j/step*37+step/2)%step,D.w-1);i<D.w;i+=step) {
        u32 c=unpremul(r_cv[(size_t)j*D.w+i]);
        bin[4][c>>24]++,count++;
        if(c>>24) {
          FR(k,3)bin[k+1][CH(c,k)]++;
          bin[0][(77*CH(c,0)+150*CH(c,1)+29*CH(c,2)+128)>>8]++;
        }
      }
    }
    peak=1;FR(i,256)peak=MAX(peak,bin[channel][i]);
  }
  u32 c=unpremul(r_cv[(size_t)MIN(y,D.h-1)*D.w+MIN(x,D.w-1)]);
  int row=ui.big?34:23;
  R h=u_cut(&r,'t',row),s=u_cut(&h,'l',row);
  u_chip(u_in(s,DP(2)),c,0);
  int f=u_tip(u_wid(s),"Use this colour. Right-click for background colour");
  if(f&(W_CLICK|W_RIGHT))u_setcol(f&W_RIGHT?TG_BG:TG_FG,c,W_DOWN);
  u_cut(&h,'l',3);
  R b=u_cut(&h,'l',69);
  u_text(b,u_hex(c),0,ACC);
  if(u_tip(u_wid(b),"Copy hexadecimal colour")&W_CLICK)l_copyhex(c);
  u_text(h,u_f("%d, %d px",x,y),2,TXT);
  h=u_cut(&r,'t',ui.big?25:20);
  FR(i,4)u_text(u_col(h,i,4,0),u_f("%c %d","RGBA"[i],CH(c,i)),1,col[i+1]);
  u_cut(&r,'t',3);
  h=u_cut(&r,'t',row);
  int n=u_combo(h,0,labels,LEN(labels),channel);
  if(n>=0)channel=n;
  u_cut(&r,'t',4);
  R a=u_cut(&r,'b',ui.big?26:20);
  u_sunk(r,1);
  R v=u_in(r,u_edge());
  int w=v.x1-v.x0;
  if(w<=0 || v.y1<=v.y0)return;
  int over=u_wid(v)&W_HOT,l=CL((int)((ui.x-v.x0)*256/w),0,255);
  if(u_show(v,UH(stamp,channel,over?l+1:0))) {
    R d=isect(ui.s.clip,v);
    u32 bg=HX(u_theme==2?0x25282d:u_theme?0xfafafb:0xf9fcff),line=HX(u_theme==2?0x454a50:u_theme?0xe1e4e7:0xdae9f5);
    u32 bar=u_letters(HX(col[channel]));
    for(int q=d.x0;q<d.x1;q++) {
      int start=(q-v.x0)*256/w,end=MAX(start+1,(q-v.x0+1)*256/w),m=0;
      for(int i=start;i<end;i++)m=MAX(m,bin[channel][i]);
      int t=v.y1-(int)ceilf(sqrtf((float)m/peak)*(v.y1-v.y0));
      for(int j=d.y0;j<d.y1;j++) {
        int grid=(q-v.x0)*4%w<4 || (j-v.y0)*4%(v.y1-v.y0)<4;
        ui.s.p[(size_t)j*ui.w+q]=over && l>=start && l<end?HX(0xe48816):j>=t?bar:grid?line:bg;
      }
    }
  }
  u_tip(over?W_HOT:0,"Composite histogram with square-root scale");
  if(over)u_text(a,u_f("Level %d",l),0,TXT),u_text(a,u_f("%d   %.1f%%",bin[channel][l],100.f*bin[channel][l]/MAX(1,count)),2,DIM);
  else u_text(a,u_f("%d %s",count,step==1?"pixels":"samples"),0,DIM),u_text(a,"0 - 255",2,DIM);
}
