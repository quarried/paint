static int uf_kernel(R r) {
  static const char *const names[]={"Identity","Custom","Sharpen","Soften","Find edges","Horizontal edges","Vertical edges","Emboss","High pass"};
  static const int8_t m[][9]={{0,0,0,0,1},{0},{0,-1,0,-1,5,-1,0,-1},{1,2,1,2,4,2,1,2,1},
    {-1,-1,-1,-1,8,-1,-1,-1,-1},{-1,-2,-1,0,0,0,1,2,1},{-1,0,1,-2,0,2,-1,0,1},{-2,-1,0,-1,1,1,0,1,2},{0,-1,0,-1,4,-1,0,-1}};
  int changed=0,idx=u_combo(u_row(&r),"Kernel",names,LEN(names),uf.kernel);
  if(idx>=0) {
    uf.kernel=idx;
    if(idx!=1) {
      memset(fx_weights,0,sizeof fx_weights);
      FR(j,9)fx_weights[6+j%3+j/3*5]=m[idx][j];
      fi.fv[0]=idx==3?16:1,fi.fv[1]=idx>=5?128:0,changed=1;
    }
  }
  FR(i,25) {
    R q=u_in(u_col(r,i%5,5,0),ui.lw);
    q.y0=r.y0+(r.y1-r.y0)*(i/5)/5+ui.lw,q.y1=r.y0+(r.y1-r.y0)*(i/5+1)/5-ui.lw;
    float *w=fx_weights+i;
    int f=u_tip(u_wid(q),ui.big?"Tap to edit. Hold to clear":"Type a weight. Right-click to clear");
    if(f&W_RIGHT)*w=0,changed=1,uf.kernel=1;
    if((f&(ui.big?W_CLICK:W_DOWN)) && ui.edit!=ui.id)u_editstart(ui.id,u_f("%g",*w));
    char b[32];
    int e=u_edit(q,ui.id,b,sizeof b);
    if(e==2) {
      char *end;float v=strtof(b,&end);
      if(!*end && fabsf(v)<=999)*w=v,changed=1,uf.kernel=1;
      else toast("Use a number from -999 to 999");
    }
    if(e!=1) {
      u_sunk(q,1);
      if(i==12 || (f&W_HOT))u_box(u_in(q,ui.lw),0,HX(0xeaf6ff),HX(0xc2e6ff),0);
      const char *v=u_f("%.4g",*w);
      float em=ui.em;
      if(u_tw(v,em)>q.x1-q.x0) {
        em=ui.em*.82f;
        for(int n=3;n>0 && u_tw(v,em)>q.x1-q.x0;n--)v=u_f("%.*g",n,*w);
      }
      u_textx(q,v,1,HX(*w?TXT:DIM),em);
    }
  }
  return changed;
}
static int uf_mixcontrols(R *s,int k) {
  static const char *const zones[]={"Reds","Yellows","Greens","Cyans","Blues","Magentas","Whites","Neutrals","Blacks"},
    *const rgb[]={"Red","Green","Blue","Constant"},*const ink[]={"Cyan","Magenta","Yellow","Black"};
  int mix=k==F_MIXER,mono=mix && fi.fv[0],j=-1,change=0;
  R q=u_row(s);
  if(mono)u_text(q,"Greyscale output",0,DIM);
  else j=u_combo(q,mix?"Output":"Colours",mix?rgb:zones,mix?3:LEN(zones),uf.channel);
  if(j>=0)uf.channel=j;
  int t=mono?3:uf.channel;
  FR(i,4) {
    int value=mix?fx_data.m[t][i]:fx_data.ink[t][i],hi=mix && i<3?200:100;
    if(u_slidei(u_row(s),mix?rgb[i]:ink[i],&value,-hi,hi,"%.0f%%")) {
      if(mix)fx_data.m[t][i]=value;else fx_data.ink[t][i]=value;
      change=1;
    }
  }
  return change;
}
static void uf_drop(ToneCurve *c,int i) {
  if(i>0 && i<c->n-1) {
    c->n--;
    for(int j=i;j<c->n;j++)c->x[j]=c->x[j+1],c->y[j]=c->y[j+1];
    c->x[c->n]=c->y[c->n]=0;
  } else if(i>=0 && i<c->n)c->y[i]=fi.fk==F_SHEAR?128:c->x[i];
}
static int uf_curve(R r,int shear) {
  static const char *const channels[]={"RGB","Red","Green","Blue"};
  static const int cols[]={ACC,0xc73522,0x13843d,0x114fc0};
  int changed=0;
  if(!shear) {
    R q=u_row(&r);
    R reset=u_cut(&q,'r',ui.big?44:28);u_cut(&q,'r',4);
    int j=u_combo(q,"Channel",channels,4,uf.channel);
    if(j>=0)uf.channel=j,uf.knot=fi.dv[7]=0;
    if(u_tip(u_btn(reset,I_RESET,0,0),"Reset this channel")&W_CLICK)
      fx_data.curve[uf.channel]=(ToneCurve){0},uf.knot=0,changed=1;
    if(!fi.dv[7])u_histogram(),fi.dv[7]=1;
  }
  ToneCurve *src=shear?&fx_shear:fx_data.curve+uf.channel;
  ToneCurve base={.n=2,.x={0,255},.y={shear?128:0,shear?128:255}};
  ToneCurve p=src->n?*src:base;
  R nums=u_cut(&r,'b',ui.row),q=u_in(r,DP(ui.big?10:7));
  int e=u_tip(u_wid(r),"Click to add a point, drag to move it. Right-click to remove");
  float w=MAX(q.x1-q.x0,1),h=MAX(q.y1-q.y0,1);
  int x=roundf(255*u_clamp((ui.x-q.x0)/w)),y=roundf(255*u_clamp((q.y1-ui.y)/h));
  if(e&(W_DOWN|W_RIGHT)) {
    ui.own=1;
    int j=0;
    FR(i,p.n)if(abs(p.x[i]-x)<abs(p.x[j]-x))j=i;
    if(e&W_RIGHT)uf_drop(&p,j),uf.knot=MIN(j,p.n-1),changed=1;
    else {
      if(abs(p.x[j]-x)*w>DP(ui.big?12:6)*255 && p.n<LEN(p.x)) {
        j+=p.x[j]<x;
        for(int i=p.n;i>j;i--)p.x[i]=p.x[i-1],p.y[i]=p.y[i-1];
        p.n++,p.x[j]=x,p.y[j]=y,changed=1;
      } else if(abs(p.y[j]-y)*h>DP(ui.big?12:6)*255)p.y[j]=y,changed=1;
      uf.knot=j;
    }
  }
  int i=CL(uf.knot,0,p.n-1),in=p.x[i],out=p.y[i],lo=i?p.x[i-1]+1:0,hi=i<p.n-1?p.x[i+1]-1:255;
  int fixed=!i || i==p.n-1;
  R del=u_cut(&nums,'r',ui.big?40:26);u_cut(&nums,'r',4);
  if(e&W_DRAG)in=fixed?in:x,out=y;
  if(fixed)u_text(u_col(nums,0,2,6),u_f("Input  %d",in),1,DIM),ui.id++;
  else u_slidei(u_col(nums,0,2,6),0,&in,lo,hi,"Input  %.0f");
  u_slidei(u_col(nums,1,2,6),0,&out,0,255,"Output  %.0f");
  if(!fixed && in!=p.x[i])p.x[i]=CL(in,lo,hi),changed=1;
  if(out!=p.y[i])p.y[i]=out,changed=1;
  if(u_tip(u_btn(del,fixed?I_RESET:I_TRASH,0,0),fixed?"Reset endpoint":"Remove point")&W_CLICK)uf_drop(&p,i),uf.knot=MAX(0,i-1),changed=1;
  if(changed)*src=p;
  if(ui.mode<M_HASH || empty(isect(r,ui.clip)))return changed;
  u_sunk(r,1);
  if(!shear)FR(j,256)if(u_hist[j]) {
    int x0=q.x0+j*w/256;
    u_box((R){x0,q.y1-(int)(u_hist[j]*h),MAX(x0+1,q.x0+(int)((j+1)*w/256)),q.y1},0,HX(0xd9e8f4),HX(0xa7c6df),0);
  }
  FR(j,5) {
    float x0=q.x0+j*w*.25f,y0=q.y0+j*h*.25f;
    u_line((V){x0,q.y0},(V){x0,q.y1},ui.lw,HX(0xc5d9e7),0,0,0);
    u_line((V){q.x0,y0},(V){q.x1,y0},ui.lw,HX(0xc5d9e7),0,0,0);
  }
  u_line((V){q.x0,q.y1-(shear?h*.5f:0)},(V){q.x1,q.y0+(shear?h*.5f:0)},ui.lw,HX(0x839fb6),0,0,0);
  float a[256];fx_line(a,&p,shear);
  u32 col=HX(cols[uf.channel]);
  V prev={q.x0,q.y1-h*a[0]/255};
  for(int j=3;j<=255;j+=3) {
    V next={q.x0+w*j/255,q.y1-h*a[j]/255};
    u_line(prev,next,1.65f*ui.k,col,0,0,0),prev=next;
  }
  FR(j,p.n)u_ring((V){q.x0+w*p.x[j]/255,q.y1-h*p.y[j]/255},(ui.big?6:4)*ui.k,1.5f*ui.k,col,j==uf.knot?col:~0u);
  return changed;
}
