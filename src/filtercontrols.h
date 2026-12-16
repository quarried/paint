static void uf_step(int i,int action) {
  Adjust *a=fx_stage.fx;
  int n=fx_stage.n;
  if(i<0 || i>=n)return;
  switch(action) {
    case 0:a[i].mute^=1;break;
    case 1:if(n==FX_LIMIT)return toast("Layer filter limit reached");
      memmove(a+i+2,a+i+1,(n-i-1)*sizeof *a);
      fx_copy(a+i+1,a+i,1),fx_stage.n++,i++;break;
    case 2:case 3:{
      int j=i+(action==2?-1:1);
      if((unsigned)j>=(unsigned)n)return;
      Adjust t=a[i];a[i]=a[j],a[j]=t,i=j;break;
    }
    case 4:fx_release(a+i,1),memmove(a+i,a+i+1,(--fx_stage.n-i)*sizeof *a);
      i=CL(i,0,MAX(0,fx_stage.n-1));break;
    case 5:if(!uf_refresh(a+i))return toast(fx_below(a+i)?"Choose a layer with artwork below":"Filter source unavailable");break;
    case 6:{
      FxAsset *b=a[i].mask?0:uf_mask();
      if(!a[i].mask && !b)return toast("Make a selection first");
      fx_unref(a[i].mask),a[i].mask=b;break;
    }
  }
  u_adjsel(i),su_preview();
}
static int u_adjbar(R *v) {
  static int prior=-1,prev=-1;
  static const char *items[5];
  int n=fx_stage.n,i=fx_stage.at,w=ui.big?37:25;
  R r=u_row(v);
  if(!n) {
    if(u_btn(r,I_PLUS,"Add filter",0)&W_CLICK)fg_open(2);
    return 0;
  }
  R buttons=u_cut(&r,'r',4*w);
  u_cut(&r,'r',4);
  int tall=n>1 && v->y1-v->y0>=DP(ui.big?305:203);
  int act=-1;
  if(tall)u_text(r,u_f("%d filters",n),0,DIM);
  else {
    static char row[FX_LIMIT][66];
    static const char *list[FX_LIMIT];
    FR(j,n) {
      Adjust *q=fx_stage.fx+j;
      snprintf(row[j],sizeof row[j],"%d   %s%s",j+1,u_fnames[q->kind],q->mute?"   (off)":"");
      list[j]=row[j];
    }
    int j=u_combo(r,0,list,n,i);
    if(ui.pop==2 && ui.pl==list) {
      u_pic.n=n;FR(k,n)u_pic.id[k]=u_cmds[u_fcmd(fx_stage.fx[k].kind)].icon;
    }
    if(j>=0)u_adjsel(j);
  }
  static const int icons[]={I_FORW,I_BACKW,I_PLUS,I_TRASH};
  static const char *const tips[]={"Move earlier","Move later","Add a filter","Remove this filter"};
  int off[]={!i,i==n-1,n==FX_LIMIT,0};
  FR(j,4)if(u_tip(u_btn(u_col(buttons,j,4,0),icons[j],0,off[j]?OFF:0),tips[j])&W_CLICK) {
    if(j==2)return fg_open(2),0;
    act=j==3?4:j+2;
  }
  if(tall) {
    int ht=ui.big?36:23;
    R b=u_cut(v,'t',MIN(n,ui.big?2:3)*ht+2);
    u_sunk(b,1);
    R a=u_in(b,u_edge()),old=ui.clip,s=u_scroll(34,a);
    FR(j,n) {
      Adjust *p=fx_stage.fx+j;
      R q=u_cut(&s,'t',ht);
      if(j==i && ui.mode==M_HASH && (prior!=i || prev!=n))
        prior=i,prev=n,u_sc[34].reveal=q.y1>a.y1?q.y1-a.y1:MIN(0,q.y0-a.y0);
      if(q.y0>=a.y1 || q.y1<=a.y0){ui.id+=2;continue;}
      int f=u_cell(q,j==i),id=ui.id;
      if(f&W_CLICK)u_adjsel(j);
      if(f&W_RIGHT) {
        items[0]=p->mute?"Enable filter":"Disable filter",items[1]="Duplicate",items[2]="Move earlier",items[3]="Move later",items[4]="Remove";
        u_popup(id,q,items,5,-1);PICS(I_EYE,I_DUP,I_FORW,I_BACKW,I_TRASH);
      }
      int op=u_picked(id);if(op>=0)i=j,act=op;
      R eye=u_cut(&q,'l',ht);
      int e=u_tip(u_wid(eye),p->mute?"Enable filter":"Disable filter");
      if(e&W_CLICK)i=j,act=0;
      u_icon(eye,I_EYE,p->mute);
      u_icon(u_cut(&q,'l',ht),u_cmds[u_fcmd(p->kind)].icon,p->mute);
      u_cut(&q,'l',4),u_cut(&q,'r',6);
      u_text(u_cut(&q,'r',46),u_f("%.0f%%",100*p->mix),2,DIM);
      if(p->mask)u_icon(u_cut(&q,'r',20),I_MASK,0);
      u_text(q,u_fnames[p->kind],0,p->mute?DIM:TXT);
      u_tip(f,"First filter runs first. Right-click for options");
    }
    u_scrolled(34,a,s,old),u_cut(v,'t',4);
  }
  if(act>=0)uf_step(i,act);
  return fx_stage.n;
}
