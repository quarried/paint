static struct { int method,anchor,percent,pct[2]; } rs;
static void resize_open(void) {
  rs=(__typeof__(rs)){PIXMODE?RS_NEAREST:RS_AUTO,4,0,{100,100}};
}
static void resize_apply(int w,int h) {
  resize_method=rs.method,resize_anchor=rs.anchor;
  doc_resize(w,h,ui.dopt);
  resize_method=RS_AUTO,resize_anchor=4;
}
static int resize_value(int i) { return rs.percent?rs.pct[i]:ui.dv[i]; }
static void resize_dimension(int i,int n) {
  int size[]={D.w,D.h};
  float v=rs.percent?n*size[i]/100.f:n,ratio=(float)ui.dim[!i]/ui.dim[i];
  v=MIN(v,IMG_MAX);
  if(ui.ratio)v=MIN(v,IMG_MAX/ratio);
  ui.dv[i]=CL((int)roundf(v),1,IMG_MAX);
  if(ui.ratio)ui.dv[!i]=CL((int)roundf(v*ratio),1,IMG_MAX);
  FR(j,2)rs.pct[j]=MAX(1,(int)roundf(ui.dv[j]*100.f/size[j]));
  if(rs.percent) {
    rs.pct[i]=MAX(1,(int)roundf(v*100/size[i]));
    if(ui.ratio)rs.pct[!i]=MAX(1,(int)roundf(v*ratio*100/size[!i]));
  }
}
static void resize_panel(R c,R old) {
  static const char *const filter[]={"Auto","Nearest neighbour","Bilinear","Bicubic","Lanczos","Area"};
  static const char *const tips[]={"Lanczos when shrinking, bicubic when enlarging","Keep pixel art and palette colours exact",
    "Smooth transitions between pixels","Smooth detail with mild sharpening","Preserve fine detail with a sharper edge","Average the pixels covered by each output pixel"};
  static const char *const names[]={"Top left","Top","Top right","Left","Centre","Right","Bottom left","Bottom","Bottom right"};
  int height=(c.y1-c.y0)/ui.k,narrow=!ui.dopt && ui.big && c.x1-c.x0<DP(312);
  int row=CL(height/(narrow?6:5)-1,ui.big?29:18,ui.big?40:22);
  if(!ui.dopt && !narrow && ui.big)row=MIN(row,((c.x1-c.x0)/ui.k-204)/3);
  R r=u_scroll(8,c),q=u_cut(&r,'t',row),unit=u_cut(&q,'r',ui.big?76:62);
  u_cut(&q,'r',6);
  FR(i,2) {
    if(u_tip(u_btn(u_col(q,i,2,1),-1,i?"Canvas only":"Scale image",ui.dopt==!i?ON:0),
      i?"Crop or extend without scaling the contents":"Resize artwork and masks with the canvas")&W_CLICK)ui.dopt=!i;
    if(u_btn(u_col(unit,i,2,1),-1,i?"%":"px",rs.percent==i?ON:0)&W_CLICK)rs.percent=i;
  }
  u_cut(&r,'t',4);
  int grid=3*row;
  R controls=u_cut(&r,'t',narrow?5*row:grid),anchor={0};
  if(!ui.dopt && !narrow)anchor=u_cut(&controls,'r',grid),u_cut(&controls,'r',6);
  FR(i,2) {
    int v=resize_value(i),size=i?D.h:D.w,hi=rs.percent?(100*IMG_MAX+size-1)/size:IMG_MAX;
    R field=u_cut(&controls,'t',row);field.y1-=u_edge();
    if(u_number(field,i?"Height":"Width",&v,hi,rs.percent?"%":"px"))resize_dimension(i,v);
    ui.form[i]=ui.id;
  }
  if(narrow)anchor=u_cut(&controls,'r',grid),u_cut(&controls,'r',5);
  if(u_check(u_cut(&controls,'t',row),"Keep proportions",ui.ratio))ui.ratio^=1,ui.dim[0]=ui.dv[0],ui.dim[1]=ui.dv[1];
  q=u_cut(narrow?&controls:&r,'t',row);
  if(ui.dopt) {
    int k=u_combo(q,"Resample",filter,LEN(filter),rs.method);
    if(k>=0)rs.method=k;
    if(ui.hot==ui.id)u_tip(W_HOT,tips[rs.method]);
  } else {
    FR(i,9) {
      R cell=u_col(anchor,i%3,3,1);
      cell.y0=anchor.y0+DP(i/3*row),cell.y1=anchor.y0+DP((i/3+1)*row-1);
      if(u_tip(u_btn(cell,rs.anchor==i?I_CHECK:-1,0,rs.anchor==i?ON:0),u_f("Anchor    %s",names[i]))&W_CLICK)rs.anchor=i;
    }
    u_text(q,u_f("Anchor    %s",names[rs.anchor]),0,TXT);
  }
  if(narrow)u_text(controls,u_f("%d × %d px",ui.dv[0],ui.dv[1]),0,DIM);
  else if(height>=row*6+5) {
    u_cut(&r,'t',2);
    u_text(u_cut(&r,'t',row),u_f("%d × %d   to   %d × %d px",D.w,D.h,ui.dv[0],ui.dv[1]),1,z_dim(ui.dv[0],ui.dv[1])?DIM:0xb02d20);
    if(height>=row*7+6)u_textx(u_cut(&r,'t',row),ui.dopt?tips[rs.method]:"The anchor stays fixed when cropping or extending.",1,HX(DIM),ui.em*.9f);
  }
  u_scrolled(8,c,r,old);
}
