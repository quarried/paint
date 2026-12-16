enum { DK_LEFT, DK_RIGHT, DK_BOTTOM, DK_FLOAT, DK_TAB, DK_CLOSE, DK_HOME, DK_RESET, DK_ROLL, DK_PICK };
typedef struct { u8 area, active, n, tab[DK_N]; short x,y,w,h,space; } Dock;
typedef struct {
  u8 init,n,last[4],home[DK_N],back[DK_N],sub[2];
  u16 linked;
  short span[3];
  Dock d[DK_N];
} Desk;
typedef struct { Dock d; R r,head,bar; int min,size; } DBox;
static const int dk_lib[]={DK_BRUSH,DK_SWATCH,DK_GRAD,DK_TEXTURE,DK_STYLE};
static const char *const dk_name[]={"Tools","Colour","Tool settings","Swatches","Gradients","Brushes","Textures","Styles","Layers","Navigator","Properties","Symbols","Pixel palette","Timeline","History","Info","Layer style"};
static const u8 dk_parent[]={DK_TOOLS,DK_TOOLS,DK_TOOLS,DK_SWATCH,DK_GRAD,DK_BRUSH,DK_BRUSH,DK_BRUSH,DK_LAYERS,DK_LAYERS,DK_LAYERS,DK_LAYERS,DK_PALETTE,DK_TIME,DK_HISTORY,DK_INFO,DK_FX};
static Desk dk_saved[2][U_SIMPLE+1];
static struct {
  R full,body,side[3],edge[3],hint[DK_N],target;
  DBox box[DK_N];
  int n,free,focus,menu,list[DK_N+9],cmd,which;
  int hold,whole,moving,area,near,at,source,group,drag,tx,ty;
  R start,ghost;
} dk;
static Desk *dk_desk(void) { return &dk_saved[!!ui.big][ui.o.mode]; }
static int dk_link(int id) { return dk_desk()->linked>>id&1; }
static int dk_has(const Dock *d,int id) { FR(i,d->n) if (d->tab[i]==id) return i+1; return 0; }
static int dk_find(int id) {
  Desk *w=dk_desk();
  FR(i,w->n) if(dk_has(w->d+i,id)) return i;
  return -1;
}
static int dk_mirror(int side) { return side<2 ? side^!!ui.o.lefty:side; }
static int dk_default(int id) {
  if(id==DK_TIME) return DK_BOTTOM;
  return id<=DK_GRAD ? DK_LEFT:DK_RIGHT;
}
static void dk_new(int area,int cur,int count,const int *ids) {
  Desk *w=dk_desk();
  Dock *g=w->d+w->n++;
  *g=(Dock){.area=area,.active=ids[CL(cur,0,count-1)],.n=count};
  FR(i,count) g->tab[i]=ids[i];
  w->last[area]=g->active;
}
#define DK_GROUP(side,cur,...) dk_new(side,cur,LEN(((int[]){__VA_ARGS__})),(int[]){__VA_ARGS__})
static void dk_init(void) {
  Desk *w=dk_desk();
  if(w->init)return;
  w->init=1;
  FR(i,DK_N) w->home[i]=dk_default(i);
  w->span[0]=ui.big?288:ui.o.wm,w->span[1]=ui.big?306:ui.o.wl,w->span[2]=ui.big?242:ui.o.mode==2 && ui.o.ht==146?196:ui.o.ht;
  if(ui.big) {
    if(ui.pad && !(ui.o.hide&HIDE_TIME)) DK_GROUP(DK_BOTTOM,0,DK_TIME);
    return;
  }
  int no=ui.o.hide;
  if(BASIC && !(no&HIDE_MID)) {
    int ids[]={DK_TOOLS,DK_BRUSH,DK_LAYERS},n=1;
    if(no&HIDE_DOCK)ids[n++]=DK_BRUSH,w->linked|=(1<<DK_TEXTURE)|(1<<DK_STYLE);
    if(no&HIDE_LEFT)ids[n++]=DK_LAYERS,w->linked|=(1<<DK_PROPS)|(1<<DK_SYMBOLS)|(!(no&HIDE_NAV)<<DK_NAV);
    w->linked|=(1<<DK_COLOR)|(1<<DK_OPTIONS);
    w->sub[0]=ui.o.shelf==1?DK_TEXTURE:ui.o.shelf==2?DK_STYLE:DK_BRUSH;
    w->sub[1]=ui.o.dock==1?DK_PROPS:ui.o.dock==2?DK_SYMBOLS:DK_LAYERS;
    dk_new(DK_LEFT,ui.o.side,n,ids);
  } else if(!(no&HIDE_MID)) {
    DK_GROUP(DK_LEFT,ui.o.tab[0],DK_COLOR,DK_SWATCH,DK_GRAD);
    DK_GROUP(DK_LEFT,0,DK_TOOLS);
    DK_GROUP(DK_LEFT,0,DK_OPTIONS);
    w->last[DK_LEFT]=DK_TOOLS;
  }
  if(!(no&HIDE_DOCK)) {
    if(PIXMODE) DK_GROUP(DK_RIGHT,ui.o.shelf,DK_PALETTE,DK_BRUSH,DK_TEXTURE);
    else DK_GROUP(DK_RIGHT,ui.o.shelf,DK_BRUSH,DK_TEXTURE,DK_STYLE);
  }
  if(!(no&HIDE_LEFT)) {
    if(!(no&HIDE_NAV)) DK_GROUP(DK_RIGHT,0,DK_NAV,DK_HISTORY,DK_INFO);
    DK_GROUP(DK_RIGHT,ui.o.dock,DK_LAYERS,DK_PROPS,DK_SYMBOLS);
  }
  if(!(no&HIDE_TIME)) DK_GROUP(DK_BOTTOM,0,DK_TIME);
}
#undef DK_GROUP
static void dk_clear(void) { memset(dk_saved,0,sizeof dk_saved),dk=(__typeof__(dk)){0}; }
static int dk_valid(const Desk *w) {
  if(w->init!=1 || w->n>DK_N || w->linked&~((1<<DK_COLOR)|(1<<DK_OPTIONS)|(1<<DK_TEXTURE)|(1<<DK_STYLE)|(1<<DK_NAV)|(1<<DK_PROPS)|(1<<DK_SYMBOLS)))return 0;
  int mask=w->linked;
  FR(i,DK_N)if(w->home[i]>=DK_FLOAT || w->back[i]>DK_N)return 0;
  FR(i,4)if(w->last[i]>=DK_N)return 0;
  FR(i,3)if(w->span[i]<0)return 0;
  FR(i,2)if(w->sub[i]>=DK_N)return 0;
  FR(j,w->n) {
    const Dock *d=w->d+j;
    if(d->area>DK_FLOAT || d->space<-(d->area==DK_FLOAT) || !d->n || d->n>DK_N || !dk_has(d,d->active))return 0;
    FR(i,d->n) {
      int id=d->tab[i];
      if(id>=DK_N || (mask>>id&1)) return 0;
      mask|=1<<id;
    }
  }
  return 1;
}
static int dk_sheetid(int n) {
  static const u8 sheet[][3]={{DK_N},{DK_TOOLS},{DK_COLOR,DK_SWATCH,DK_GRAD},{DK_OPTIONS,DK_BRUSH,DK_TEXTURE},{DK_LAYERS},{DK_PROPS,DK_SYMBOLS,DK_STYLE},{DK_TIME}};
  int i=n==SH_COLOR?0:n==SH_BRUSH?1:n==SH_PROPS?2:-1;
  return n==SH_COLOR && ui.o.tab[0]==1 && PIXMODE ? DK_PALETTE:sheet[n][i<0?0:ui.o.tab[i]];
}
static int dk_on(int id) {
  dk_init();
  if(ui.big && ui.sheet && dk_sheetid(ui.sheet)==id)return 1;
  int p=dk_link(id)?dk_parent[id]:id;
  FR(i,dk.n)if(dk.box[i].d.active==p && dk.box[i].d.space>=0) {
    if(p==DK_LAYERS) {
      int main=(!dk_link(DK_PROPS) && !dk_link(DK_SYMBOLS)) || dk_desk()->sub[1]==DK_LAYERS;
      if(id==DK_NAV)return main && dk.box[i].r.y1-dk.box[i].r.y0>DP(420);
      return id==DK_LAYERS?main:dk_desk()->sub[1]==id;
    }
    if(p==DK_BRUSH && (dk_link(DK_STYLE)||dk_link(DK_TEXTURE)))return dk_desk()->sub[0]==id;
    return 1;
  }
  return 0;
}
static void dk_changed(void) {
  dk_desk()->init=1, ui.prefms=ui.ms+1000, ui.wake=1;
}
static void dk_damage(int id) {
  for(int i=dk.free;i<dk.n;i++)if(dk_has(&dk.box[i].d,id))u_add(u_in(dk.box[i].r,-DP(7)));
}
static void dk_raise(int id) {
  Desk *w=dk_desk();
  int parent=dk_link(id)?dk_parent[id]:id, a=dk_find(parent);
  if(a<0)return;
  Dock g=w->d[a];
  if(parent==DK_BRUSH || parent==DK_LAYERS) w->sub[parent==DK_LAYERS]=id==DK_NAV?DK_LAYERS:id;
  w->d[a].active=w->last[g.area]=parent;
  if(g.area==DK_FLOAT && a+1<w->n) {
    g.active=parent;
    memmove(w->d+a,w->d+a+1,(w->n-a-1)*sizeof g),w->d[w->n-1]=g;
    dk_damage(id);
  }
  dk.focus=parent+1,dk_changed();
}
static void dk_forget(int index) {
  Desk *w=dk_desk();
  w->n--,memmove(w->d+index,w->d+index+1,(w->n-index)*sizeof(Dock)),w->d[w->n]=(Dock){0};
}
static void dk_pop(int id) {
  Desk *w=dk_desk();
  w->linked&=~(1<<id);
  int a=dk_find(id);
  if(a<0)return;
  Dock *g=w->d+a;
  int i=dk_has(g,id)-1;
  if(g->area==DK_FLOAT)dk_damage(id); else w->home[id]=g->area,w->back[id]=g->n>1 ? g->tab[i?i-1:1]+1:0;
  if(g->n==1){dk_forget(a);return;}
  g->n--,memmove(g->tab+i,g->tab+i+1,g->n-i);
  if(g->active==id)g->active=g->tab[MIN(i,g->n-1)];
}
static void dk_put(int id,int whole,int area,int anchor,int at,R box) {
  Desk *w=dk_desk();
  int from=dk_find(id),target=dk_find(anchor);
  Dock g={.active=id,.n=1,.tab={id}};
  if(from>=0 && (whole || w->d[from].n==1))g=w->d[from];
  if(area==DK_HOME) {
    anchor=w->back[id]-1,target=dk_find(anchor);
    area=target>=0 && target!=from && w->d[target].area!=DK_FLOAT?DK_TAB:w->home[id],at=-1;
  }
  if(area==DK_TAB && from>=0 && from==target) {
    Dock *p=w->d+from;
    if(!whole && p->n>1 && at>=0) {
      int i=dk_has(p,id)-1;
      memmove(p->tab+i,p->tab+i+1,p->n-i-1),at=CL(at-(i<at),0,p->n-1);
      memmove(p->tab+at+1,p->tab+at,p->n-at-1),p->tab[at]=id;
    }
    dk_raise(id);
    return;
  }
  FR(i,g.n) dk_pop(g.tab[i]);
  if(area!=DK_CLOSE) {
    target=dk_find(anchor);
    if(area==DK_TAB && target>=0) {
      Dock *t=w->d+target;
      if(at<0 || at>t->n) at=t->n;
      memmove(t->tab+at+g.n,t->tab+at,t->n-at),memcpy(t->tab+at,g.tab,g.n),t->n+=g.n;
    } else {
      if(area==DK_TAB) area=w->home[id];
      int slot=area==DK_FLOAT || target<0?w->n:target+(at>0);
      int rolled=area==DK_FLOAT && g.area==DK_FLOAT && g.space<0;
      g.area=area,g.space=-rolled;
      if(area==DK_FLOAT) g.x=box.x0/ui.k,g.y=box.y0/ui.k,g.w=(box.x1-box.x0)/ui.k,g.h=rolled?g.h:(box.y1-box.y0)/ui.k;
      memmove(w->d+slot+1,w->d+slot,(w->n-slot)*sizeof g),w->d[slot]=g,w->n++;
    }
    dk_raise(id);
  }
  if(ui.sheet && dk_sheetid(ui.sheet)==id)ui.sheet=0;
  if(ui.fly && dk_lib[ui.fly-1]==id)ui.fly=0;
  ui.pop=ui.edit=0,dk_changed();
}
static R dk_float(int id,float x,float y,float w,float h) {
  int lib=id==DK_BRUSH||id==DK_SWATCH||id==DK_GRAD||id==DK_TEXTURE||id==DK_STYLE||id==DK_PALETTE;
  float pad=ui.big?4:6,tw=ui.w/ui.k,th=ui.h/ui.k,top=ui.big?(th>380?44:4):26,base=ui.big?(th>380 && !ui.pad && tw<th?54:4):22;
  if(w<=0) w=id==DK_FX && ui.big && tw>th?MIN(378,tw*.54f):id==DK_FX?378:id==DK_TIME?610:ui.big?340:lib?326:238;
  if(h==0) h=id==DK_FX?(ui.big?tw>th?MIN(610,th-(th<330?94:61)):MIN(656,MAX(216,MIN(th-245,th*.6f))):516):id==DK_TIME?206:id==DK_NAV?230:id==DK_TOOLS&&!BASIC?155:ui.big?440:lib?424:354;
  w=MIN(tw-2*pad,MAX(w,ui.big?262:206)),h=MIN(th-top-base,h<0?(ui.big?48:35):MAX(h,ui.big?202:108));
  x=CL(x,pad,tw-w-pad),y=CL(y,top,th-base-h);
  return (R){DP(x),DP(y),DP(x+w),DP(y+h)};
}
static R dk_openbox(int id) {
  int n=dk_desk()->n%5;
  R r=dk_float(id,0,0,0,0);
  float x=(ui.cv.x1-r.x1+r.x0)/ui.k-16-n*18,y=ui.cv.y0/ui.k+12+n*18;
  if(id==DK_FX) {
    x=ui.o.lefty?8:(ui.w-r.x1+r.x0)/ui.k-8;
    y=ui.big?ui.h/ui.k:68;
    if(ui.big) {
      if(ui.w<ui.h)x=ui.w/ui.k*.5f-189;
      else x=ui.o.lefty?ui.cv.x0/ui.k+5:(ui.cv.x1-r.x1+r.x0)/ui.k-5;
    }
  }
  return dk_float(id,x,y,0,0);
}
static void dk_focus(int id) {
  dk_init();
  ui.o.hide&=~HIDE_ALL;
  int detach=0;
  if(id==DK_NAV && dk_link(id))FR(i,dk.n)if(dk_has(&dk.box[i].d,DK_LAYERS) && dk.box[i].r.y1-dk.box[i].r.y0<=DP(420))detach=1;
  int a=dk_find(dk_link(id)?dk_parent[id]:id);
  if(!detach && a>=0) {
    if(dk_desk()->d[a].space<0)dk_desk()->d[a].space=0;
    dk_raise(id);
  }
  else if(ui.big && id<DK_HISTORY && id!=DK_NAV && (id!=DK_PALETTE||PIXMODE) && (id!=DK_SWATCH||!PIXMODE) && !(id==DK_TIME&&ui.pad)) {
    static const u8 sh[]={SH_TOOLS,SH_COLOR,SH_BRUSH,SH_COLOR,SH_COLOR,SH_BRUSH,SH_BRUSH,SH_PROPS,SH_LAYERS,0,SH_PROPS,SH_PROPS,SH_COLOR,SH_TIME};
    static const u8 sub[]={0,0,0,1,2,1,2,2,0,0,0,1,1,0};
    int n=ui.sheet=sh[id];
    if(n==SH_COLOR || n==SH_PROPS || n==SH_BRUSH)ui.o.tab[n==SH_COLOR?0:n==SH_PROPS?2:1]=sub[id];
  } else if(id==DK_TIME) dk_put(id,0,DK_BOTTOM,-1,-1,(R){0});
  else dk_put(id,0,DK_FLOAT,-1,-1,dk_openbox(id));
  dk_changed();
}
static void dk_toggle(int id) {
  if(dk_on(id)) dk_put(id,0,DK_CLOSE,-1,-1,(R){0}); else dk_focus(id);
}
static int dk_min(int id,int edge) {
  if(edge==DK_BOTTOM)return id==DK_FX?304:ui.big?264:210;
  if(id==DK_FX)return ui.big?282:206;
  if(ui.big)return id==DK_LAYERS?266:id==DK_TIME?190:210;
  return id==DK_LAYERS?196:id==DK_TOOLS?144:id==DK_NAV?174:id==DK_TIME?108:id==DK_OPTIONS?94:140;
}
static int dk_pref(Dock d,R side,int available) {
  if(d.space>0)return d.space;
  if(d.area==DK_BOTTOM)return d.active==DK_TIME?510:248;
  switch (d.active) {
    case DK_NAV:return ui.big?290:198;
    case DK_TOOLS:return ui.big?448:146;
    case DK_COLOR:return ui.big?380:138+(int)u_wheelsize(side)+3*!(ui.o.fold&2)*(int)(ui.row+1)+!(ui.o.fold&4)*(int)(3*ui.row+6)+22*!(ui.o.fold&8);
    case DK_TIME:return ui.big?248:164;
    case DK_BRUSH:case DK_STYLE:case DK_TEXTURE:case DK_PALETTE:return available*.365f;
    default:return 188;
  }
}
static int dk_area(int raw) {
  int w=(dk.full.x1-dk.full.x0)/ui.k,h=(dk.full.y1-dk.full.y0)/ui.k;
  if(raw==DK_FLOAT)return raw;
  if(ui.big && (w<416 || (!ui.pad && h>w)))return DK_BOTTOM;
  if(ui.big && !ui.pad && h<390)return dk_mirror(DK_RIGHT);
  return dk_mirror(raw);
}
static void dk_layout(R *r) {
  dk_init();
  Desk *w=dk_desk();
  dk.n=dk.free=0,dk.full=dk.body=*r;
  memset(dk.side,0,sizeof dk.side),memset(dk.edge,0,sizeof dk.edge);
  if(ui.o.hide&HIDE_ALL)return;
  int active=ui.edit/U_ID-Z_PANEL;
  if(ui.big && ui.h<DP(330) && (unsigned)active<DK_N) {
    int j=dk_find(active);
    if(j>=0) {
      Dock g=w->d[j];
      R b=*r;
      if(ui.w>DP(390))b=u_cut(&b,dk_mirror(g.area)==DK_LEFT?'l':'r',366);
      dk.n=1,dk.free=g.area!=DK_FLOAT;
      if(dk.free)dk.side[0]=b;
      dk.box[0]=(DBox){.d=g,.r=u_in(b,DP(4))};
      return;
    }
  }
  int count[4]={0},pw=(r->x1-r->x0)/ui.k,ph=(r->y1-r->y0)/ui.k;
  FR(i,w->n)count[dk_area(w->d[i].area)]++;
  int narrow=count[0] && count[1] && pw<(ui.big?874:810),solo=dk_mirror(ui.big?DK_RIGHT:DK_LEFT);
  int gap=ui.big?8:4,min=ui.big?248:204,keep=ui.big?118:252;
  FR(area,3) {
    if(!count[area] || (narrow && area<2 && area!=solo))continue;
    int bottom=area==DK_BOTTOM;
    int span=w->span[dk_mirror(area)],bound=bottom?MIN(ph*.58f,ph-(ui.big?120:140)):MIN(pw-keep,(r->x1-r->x0)/ui.k-keep-(area==0 && count[1]&&!narrow?min:0));
    int cap=bottom?(ui.big?540:442):(ui.big?490:442);
    int size=CL(span,bottom?(ui.big?184:110):min,MIN(cap,bound));
    if(bottom && ui.big && ph>176) size=CL(span,86,MIN(cap,MIN(ph-92,ph*.64f)));
    int edge=bottom?'b':area?'r':'l',inside=bottom?'t':area?'l':'r';
    R spare=*r;
    R side=dk.side[area]=u_cut(r,edge,size);
    if(size<(bottom?(ui.big?84:94):min-8)) {
      *r=spare;
      int len=bottom?ph:pw;
      side=dk.side[area]=u_cut(&spare,edge,MIN(len,MAX(size,ui.big?196:132)));
    }
    dk.edge[area]=u_cut(&side,inside,gap);
    side=u_in(side,DP(ui.big?6:5));
    int total=bottom?side.x1-side.x0:side.y1-side.y0;
    int first=dk.n,need=0;
    FR(j,w->n) {
      Dock g=w->d[j];
      int a=dk_area(g.area);
      if(a!=area && !(narrow && a<2 && area==solo))continue;
      g.area=area;
      int least=dk_min(g.active,area);
      dk.box[dk.n++]=(DBox){.d=g,.min=least};
      need+=least;
    }
    int split=DP(ui.big?10:7),fit=total/ui.k;
    while(dk.n-first>1 && need+(dk.n-first-1)*split/ui.k>fit) {
      int i=dk.n-2;
      DBox *p=dk.box+i,*q=p+1;
      int a=p->d.active,b=q->d.active;
      int pick=dk.focus-1;
      if(!dk_has(&p->d,pick) && !dk_has(&q->d,pick))pick=w->last[dk_mirror(area)];
      p->d.active=dk_has(&q->d,pick) || (!dk_has(&p->d,pick) && (a==DK_NAV || b==DK_LAYERS || b==DK_TIME))?b:a;
      memcpy(p->d.tab+p->d.n,q->d.tab,q->d.n),p->d.n+=q->d.n;
      need-=p->min+q->min,p->min=dk_min(p->d.active,area),need+=p->min,dk.n--;
    }
    int end=dk.n-1,left=total-(end-first)*split,extra=MAX(0,left-DP(need));
    int sum=0;
    for(int i=first;i<end;i++) {
      DBox *p=dk.box+i;
      p->size=MAX(0,DP(dk_pref(p->d,side,fit)-p->min));
      sum+=p->size;
    }
    for(int i=first;i<=end;i++) {
      DBox *p=dk.box+i;
      int h=i==end?left:DP(p->min)+(sum<=extra?p->size:(int)((int64_t)p->size*extra/sum));
      h=CL(h,0,left);
      p->size=h,p->r=side,left-=h;
      if(i<end) {
        if(bottom) p->r.x1=p->r.x0+h,side.x0+=h;
        else p->r.y1=p->r.y0+h,side.y0+=h;
        p->bar=u_cut(&side,bottom?'l':'t',ui.big?10:7);
      }
    }
  }
  dk.free=dk.n,dk.body=*r;
  FR(j,w->n) {
    Dock g=w->d[j]; if(g.area!=DK_FLOAT)continue;
    R box=dk_float(g.active,g.x,g.y,g.w,g.space<0?-1:g.h);
    dk.box[dk.n++]=(DBox){.d=g,.r=box};
  }
  FR(i,dk.n) {
    R q=dk.box[i].r;
    if(i>=dk.free)q=u_in(q,DP(5));
    dk.box[i].head=u_cut(&q,'t',ui.big?38:25);
  }
}
static R dk_room(R r) {
  for(int i=dk.n-1;i>=dk.free;i--) {
    const DBox *p=dk.box+i;
    R m=isect(u_in(p->r,-DP(4)),r);
    if(empty(m) || p->d.space<0 || (p->d.active!=DK_FX && u_area(m)<u_area(r)/4))continue;
    R edge[]={r,r,r,r};
    edge[0].x1=m.x0,edge[1].x0=m.x1,edge[2].y1=m.y0,edge[3].y0=m.y1;
    float best=0;
    FR(j,4) {
      R a=edge[j];
      int w=a.x1-a.x0,h=a.y1-a.y0;
      if(w<DP(ui.big?75:150) || h<DP(ui.big?62:110))continue;
      float score=MIN(w/(float)D.w,h/(float)D.h);
      if(score>best)r=a,best=score;
    }
  }
  return r;
}
static int dk_overlap(R r) {
  if(ui.o.hide&HIDE_ALL)return 0;
  FR(i,3)if(!empty(isect(r,dk.side[i])))return 1;
  for(int i=dk.free;i<dk.n;i++)if(!empty(isect(r,u_in(dk.box[i].r,-DP(6)))))return 1;
  return 0;
}
static void dk_grip(R b,int vert,int hot) {
  if(!u_show(b,UH(0x387b6452,vert,hot)))return;
  int x=(b.x0+b.x1)/2,y=(b.y0+b.y1)/2,k=DP(2),d=u_edge();
  FR(i,vert?4:6) {
    int off=DP((i-(vert?1.5f:2.5f))*4),a=x+(vert?0:off)-k/2,c=y+(vert?off:0)-k/2;
    u_fill(isect(b,(R){a,c+k,a+k,c+k+d}),0,~0u,~0u);
    u_fill(isect(b,(R){a,c,a+k,c+k}),0,HX(hot?ACC:0x6b8cac),HX(hot?0x43c4ff:0x9bb6d0));
  }
}
static void dk_split(int edge,int j) {
  Desk *w=dk_desk();
  R bar=j<0?dk.edge[edge]:dk.box[j].bar;
  if(empty(bar))return;
  int f=ui.o.fixed?0:u_tip(u_wid(bar),"Resize panels. Double-click to reset");
  int vert=(edge==DK_BOTTOM)==(j<0),i=dk_mirror(edge);
  float pos=(vert?ui.y:ui.x)/ui.k;
  int sign=j<0 && edge!=DK_LEFT?-1:1;
  int size=j<0?(edge==DK_BOTTOM?dk.side[edge].y1-dk.side[edge].y0:dk.side[edge].x1-dk.side[edge].x0):dk.box[j].size;
  if(f&W_DBL) {
    if(j<0) w->span[i]=edge==DK_BOTTOM?(ui.big?242:146):ui.big?296:i?232:224;
    else FR(k,w->n)if(dk_area(w->d[k].area)==edge)w->d[k].space=0;
  } else if(f&W_DOWN)ui.own=1,ui.old=size/ui.k-sign*pos;
  if(f&W_DRAG) {
    int n=roundf(ui.old+sign*pos);
    if(j<0) {
      int limit=edge==DK_BOTTOM?dk.full.y1-dk.full.y0-DP(ui.big?120:140):dk.body.x1-dk.body.x0+size-DP(ui.big?118:252);
      w->span[i]=CL(n,edge==DK_BOTTOM?(ui.big?184:110):ui.big?248:204,MAX(48,limit/ui.k));
    } else {
      DBox *p=dk.box+j;
      int len=roundf((p->size+p[1].size)/ui.k);
      n=CL(n,p->min,len-p[1].min);
      FR(k,dk.free)if(dk.box[k].d.area==edge) {
        int index=dk_find(dk.box[k].d.active);
        if(index>=0)w->d[index].space=k==j?n:k==j+1?len-n:roundf(dk.box[k].size/ui.k);
      }
    }
  }
  if(f&(W_HOT|W_HELD))ui.cur=vert?CUR_NS:CUR_WE;
  if(j<0) {
    u_box(bar,0,HX(f?0xbde7ff:0xe1f0fc),HX(f?0x75c1f5:0xb2cbe2),0);
    R rim=bar;
    if(edge==DK_LEFT)rim.x0=rim.x1-u_edge();
    else if(edge==DK_RIGHT)rim.x1=rim.x0+u_edge();
    else rim.y1=rim.y0+u_edge();
    u_box(rim,0,HX(0x8eaac3),HX(0x7390af),0);
  } else if(f)u_box(bar,2,HX(0xf6fdff),HX(0xd0eaff),HX(0x99bad8));
  dk_grip(bar,!vert,f);
}
static int dk_icon(int i) {
  static const u16 icon[]={I_DOCKL,I_DOCKR,I_DOCKB,I_FLOAT,I_TABS,I_CLOSE,I_PANELS,I_RESET,I_FOLD,
    T_BRUSH,I_PALETTE,I_SLIDERS,I_PALETTE,T_GRAD,I_LIB,I_GRID,T_STAR,I_LAYERS,T_ZOOM,I_PROPS,I_SYM,I_GRID,I_FILM,I_HISTORY,I_SAMPLE,I_LSTYLE};
  int op=dk.list[i];
  if(op==DK_LEFT || op==DK_RIGHT)op=dk_mirror(op);
  return icon[op];
}
static int dk_sep(int i) {
  return i>0 && (dk.list[i]==DK_RESET || (dk.list[i-1]>=DK_PICK && dk.list[i]<DK_PICK));
}
static void dk_menu(int id,R at) {
  static const char *const action[]={"Dock left","Dock right","Dock at bottom","Float panel","Group as a tab","Hide panel","Dock again","Reset panel layout"};
  static const char *items[DK_N+9];
  int i=dk_find(id),n=0,cur=-1;
  Dock *g=i<0?0:dk_desk()->d+i;
  FR(k,dk.n)if(dk_has(&dk.box[k].d,id))g=&dk.box[k].d;
  int area=g?g->area:-1;
  if(g && g->n>1)FR(j,g->n) {
    int p=g->tab[j];
    if(p==id)cur=n;
    items[n]=dk_name[p],dk.list[n++]=DK_PICK+p;
  }
  if(area==DK_FLOAT)items[n]=g->space<0?"Restore panel":"Roll up panel",dk.list[n++]=DK_ROLL;
  int a=area==DK_FLOAT?DK_HOME:DK_FLOAT;
  items[n]=action[a],dk.list[n++]=a;
  FR(j,3) {
    if(ui.big&&!ui.pad && ((dk.full.x1-dk.full.x0<DP(416) && j<2) || (dk.full.y1-dk.full.y0<DP(390) && j==DK_BOTTOM))) continue;
    items[n]=action[j];
    if(area==j && cur<0)cur=n;
    dk.list[n++]=dk_mirror(j);
  }
  items[n]=action[DK_CLOSE],dk.list[n++]=DK_CLOSE;
  items[n]=action[DK_RESET],dk.list[n++]=DK_RESET;
  dk.menu=id;
  u_popup(-6,at,items,n,cur);
}
static void dk_queue(int id,int op) { dk.which=id,dk.cmd=op+1; }
static void dk_apply(void) {
  if(!dk.cmd)return;
  int id=dk.which,op=dk.cmd-1;
  dk.cmd=0;
  if(op==DK_RESET) {
    *dk_desk()=(Desk){0};
    int mode=ui.o.mode;
    u_space(mode),dk.focus=0,dk_changed(),dk_desk()->init=0;
  } else if(op==DK_ROLL) {
    int i=dk_find(id);
    if(i<0)return;
    Dock *p=dk_desk()->d+i;
    if(p->area==DK_FLOAT)dk_damage(id),p->space=p->space<0?0:-1,dk_changed();
  } else if(op>=DK_PICK) {
    int i=dk_find(op-DK_PICK);
    if(i>=0 && ui.ev!=E_DOWN && dk_desk()->d[i].space<0)dk_desk()->d[i].space=0;
    dk_raise(op-DK_PICK);
  }
  else dk_put(id,0,op,-1,-1,op==DK_FLOAT?dk_openbox(id):(R){0});
}
static int dk_hook(int f,R r,int id,int whole) {
  int k=dk.group-1;
  DBox *p=k<0?0:dk.box+k;
  int free=p && p->d.area==DK_FLOAT;
  if(!p || ui.id%U_ID<32 || !dk_has(&p->d,id))dk.hint[id]=r;
  if(ui.o.fixed) {
    if(f&W_RIGHT)dk_menu(id,r);
    if((f&W_CLICK) && !whole && p)dk_queue(id,DK_PICK+id);
    return u_tip(f&~(W_DOWN|W_DRAG),u_f("%s    Positions locked in Window",dk_name[id]));
  }
  if(f&W_DOWN) {
    dk.hold=id+1,dk.whole=whole,dk.moving=0,dk.drag=k+1,dk.source=p?p->d.active:-1,dk.start=p?p->r:r;
    if(free && dk_has(&p->d,id) && (whole || p->d.n==1))u_holdwindow(p->r,ui.id,(V){p->r.x0/ui.k,p->r.y0/ui.k});
    if(ui.big)ui.own=0;
  }
  if(f&W_RIGHT)dk_menu(id,r);
  if(f&W_CLICK && ui.dbl && !(ui.fly && whole && !p))dk_queue(id,free?(whole?DK_ROLL:DK_HOME):DK_FLOAT);
  else if(f&W_CLICK && !whole && p)dk_queue(id,DK_PICK+id);
  if((f&W_HOT) && whole)ui.cur=CUR_MOVE;
  return u_tip(f,u_f("%s    Drag to move, double-click to %s",dk_name[id],free?(whole?(p->d.space<0?"restore":"roll up"):"dock"):ui.fly && whole && !p?"reset":"float"));
}
static void dk_handle(R r,int id) {
  int f=dk_hook(u_wid(r),r,id,0);
  if(!ui.o.fixed && (f&W_HOT))ui.cur=CUR_MOVE;
  int y=(r.y0+r.y1)/2,x=(r.x0+r.x1)/2,d=u_edge();
  u_etch((R){r.x0+DP(3),y-d,x-DP(16),y+d},0);
  u_etch((R){x+DP(16),y-d,r.x1-DP(3),y+d},0);
  dk_grip(r,0,f);
}
static int dk_where(void) {
  int id=dk.hold-1;
  if(id<0)return 0;
  float x=ui.x,y=ui.y,dx=x-ui.px,dy=y-ui.py;
  if(!dk.moving && fabsf(dx)<DP(ui.big?10:4) && fabsf(dy)<DP(ui.big?10:4))return 0;
  dk.moving=1,dk.near=-1,dk.at=-1,dk.area=DK_FLOAT,ui.own=1;
  int src=-1;
  if(dk.drag)FR(i,dk.n)if(dk.box[i].d.active==dk.source)src=i;
  int grab=src>=0 && dk_has(&dk.box[src].d,id) && dk.box[src].d.area==DK_FLOAT && (dk.whole || dk.box[src].d.n==1);
  R r=dk.start;
  dk.ghost=grab ? dk_float(id,(r.x0+dx)/ui.k,(r.y0+dy)/ui.k,(r.x1-r.x0)/ui.k,dk.box[src].d.space<0?-1:(r.y1-r.y0)/ui.k)
    : dk_float(id,x/ui.k-(ui.big?112:80),y/ui.k-(ui.big?25:18),0,0);
  dk.target=dk.ghost;
  if(ui.mods&MOD_ALT)return 1;
  int edge=DP(ui.big?22:17);
  int side=x<dk.full.x0+edge?DK_LEFT:x>=dk.full.x1-edge?DK_RIGHT:y>=dk.full.y1-edge?DK_BOTTOM:-1;
  if(side<0)for(int i=dk.n-1;i>=0;i--) {
    DBox *p=dk.box+i;
    r=p->r;
    if(!u_has(r,x,y))continue;
    int same=i==src && dk_has(&p->d,id);
    if(same && (dk.whole || p->d.n==1 || !u_has(p->head,x,y)))continue;
    int hor=p->d.area==DK_BOTTOM, length=hor?r.x1-r.x0:r.y1-r.y0, t=hor?x-r.x0:y-r.y0;
    dk.near=p->d.active;
    if(!same && p->d.area!=DK_FLOAT && !u_has(p->head,x,y) && (t<length*.28f || t>=length*.72f)) {
      dk.at=t>length*.5f,dk.area=dk_mirror(p->d.area);
      dk.target=u_cut(&r,hor?dk.at?'r':'l':dk.at?'b':'t',.44f*length/ui.k);
    } else {
      dk.area=DK_TAB,dk.target=r;
      if(u_has(p->head,x,y)) {
        dk.at=p->d.n;
        FR(j,p->d.n) {
          R b=dk.hint[p->d.tab[j]];
          if(!empty(b) && x<.5f*(b.x0+b.x1)){dk.at=j;break;}
        }
      }
    }
    return 1;
  }
  if(side>=0) {
    side=dk_area(dk_mirror(side));
    dk.area=dk_mirror(side);
    r=dk.full;
    dk.target=dk.side[side];
    if(empty(dk.target))dk.target=u_cut(&r,side==DK_BOTTOM?'b':side?'r':'l',MIN(dk_desk()->span[dk.area],(side==DK_BOTTOM?r.y1-r.y0:r.x1-r.x0)*.52f/ui.k));
  }
  return 1;
}
static void dk_cancel(void) { dk.hold=dk.moving=dk.drag=0; }
static int dk_event(int ev) {
  if(!dk.hold || (ev!=E_UP && ev!=E_MOVE))return 0;
  int moved=dk_where();
  if(ev==E_UP) {
    if(moved && dk.whole && !dk.drag && ui.fly && dk.area==DK_FLOAT)ui.o.fx=CL((dk.start.x0+ui.x-ui.px)/ui.k,4,ui.w/ui.k-ui.o.fw-4),ui.o.fy=MAX(25,(dk.start.y0+ui.y-ui.py)/ui.k);
    else if(moved)dk_put(dk.hold-1,dk.whole,dk.area,dk.near,dk.at,dk.ghost);
    dk_cancel();
  }
  if(moved)ui.wake=1,ui.cur=CUR_MOVE,ui.last=0;
  return moved;
}
static void dk_feedback(void) {
  if(!dk.moving || !dk.hold || u_win.paint || (u_win.sec && dk.area==DK_FLOAT))return;
  u_sec(Z_DRAG);
  R r=dk.target;
  const char *name=dk_name[dk.hold-1];
  int side=dk_mirror(dk.area);
  const char *label=side==DK_FLOAT?u_f("Float   %s",name):side==DK_TAB?u_f("Tab with %s",dk_name[dk.near]):side==DK_LEFT?"Dock left":side==DK_RIGHT?"Dock right":"Dock below";
  if(dk.near>=0 && side<DK_FLOAT)label=dk.at?side==DK_BOTTOM?"Split right":"Split below":side==DK_BOTTOM?"Split left":"Split above";
  u_box(r,4,0,0,HX(0x006ada)),u_box(u_in(r,ui.lw),3,0,0,HX(0x80d2ff)),u_box(u_in(r,2*ui.lw),2,0,0,HX(0x1778c6));
  r.y1=MIN(r.y1,r.y0+DP(54));
  R tab=u_mid(r,MIN((r.x1-r.x0)/ui.k-8,u_tw(label,ui.em)/ui.k+20),ui.big?34:24);
  u_box(tab,3,HX(0x3498e8),HX(0x0261bc),HX(0x005392)),u_text(tab,label,1,0xffffff);
  ui.cur=CUR_MOVE;
}
static const char *dk_label(int id) {
  if(id==DK_TOOLS && BASIC && (dk_link(DK_COLOR)||dk_link(DK_OPTIONS)))return "Draw";
  if(id==DK_PALETTE)return "Palette";
  if(id==DK_FX && (unsigned)D.lay<CS.nl)return u_f("Layer style    %s",LY.name);
  if(ui.big && id==DK_OPTIONS)return "Settings";
  return dk_name[id];
}
static int dk_tabs(R h,const u8 *list,int n,int active,int sub) {
  int chosen=active,first=0,len=n;
  int width=h.x1-h.x0;
  int widest=sub==2?n:MAX(1,width/DP(ui.big?74:52));
  if(n>widest) {
    len=widest;
    FR(i,n)if(active==list[i])first=CL(i-len/2,0,n-len);
    FR(i,n)if(i<first || i>=first+len)dk.hint[list[i]]=(R){0};
  }
  int need=0;
  FR(j,len)need+=u_tw(dk_label(list[first+j]),ui.em)+DP(12);
  int total=MAX(need,width),x=h.x0;
  FR(j,len) {
    int id=list[first+j],on=id==active;
    const char *s=dk_label(id);
    int size=u_tw(s,ui.em)+DP(12)+(total-need)/len;
    R q=h; q.x0=x,q.x1=x=j+1==len?h.x1:x+(int)((int64_t)size*width/total);
    int f=dk_hook(u_wid(q),q,id,0);
    if(f&W_CLICK && sub)chosen=id;
    u_tabskin(q,on?5:f&W_HOT?1:6,!j);
    int tw=u_tw(s,ui.em);
    float em=MIN(ui.em,ui.em*MAX(1,q.x1-q.x0-DP(4))/MAX(1,tw));
    u_textx(u_in(q,ui.lw),s,1,HX(on?0x123957:0x294964),MAX(ui.em*.83f,em));
  }
  return chosen;
}
static int dk_sub(R *r,int id) {
  Desk *w=dk_desk();
  int k=id==DK_LAYERS;
  u8 list[3]={id};
  int n=1;
  int j=k?DK_PROPS:DK_TEXTURE;
  FR(i,2)if(dk_link(j+i))list[n++]=j+i;
  if(n<2)return id;
  int active=w->sub[k];
  if(active!=id && (active<j || active>j+1 || !dk_link(active)))active=id;
  w->sub[k]=dk_tabs(u_cut(r,'t',23),list,n,active,1),u_cut(r,'t',5);
  return active;
}
static int dk_mobiletabs(R r,int g,int cur) {
  static const u8 tab[][3]={{DK_COLOR,DK_SWATCH,DK_GRAD},{DK_OPTIONS,DK_BRUSH,DK_TEXTURE},{DK_PROPS,DK_SYMBOLS,DK_STYLE},{DK_COLOR,DK_PALETTE,DK_GRAD}};
  const u8 *list=tab[!g&&PIXMODE?3:g];
  int id=dk_tabs(r,list,3,list[cur],2);
  FR(j,3)if(list[j]==id)return j;
  return cur;
}
static void dk_body(R r,int id) {
  if(empty(r))return;
  R old=u_scissor(isect(ui.clip,r));
  if(id==DK_BRUSH||id==DK_LAYERS)id=dk_sub(&r,id);
  int height=(r.y1-r.y0)/ui.k;
  float row=ui.row;
  if(ui.big && height<252)ui.row=32;
  int min=id==DK_FX?(ui.big?190:142):id==DK_INFO?(ui.big?190:147):id==DK_HISTORY?(ui.big?111:87):id==DK_LAYERS?(ui.big?164:154):id==DK_TIME?(ui.big?135:81):id==DK_NAV?(ui.big?126:113):id==DK_PALETTE?(ui.big?263:179):id==DK_SYMBOLS?(ui.big?156:86):id==DK_STYLE?(ui.big?188:111):id>=DK_SWATCH && id<=DK_TEXTURE?(ui.big?135:86):0;
  int wrap=height<min;
  R v=r;
  if(wrap)r=u_scroll(36+id,v),r.y1=r.y0+DP(min),height=min;else ui.id++;
  R content=r;
  if(id==DK_TOOLS && BASIC && (dk_link(DK_COLOR)||dk_link(DK_OPTIONS))) u_simple(r);
  else if(id==DK_TOOLS || id==DK_OPTIONS || id==DK_COLOR || id==DK_PROPS) {
    int sc=id==DK_COLOR?3:id==DK_OPTIONS?4:id==DK_PROPS?5:10;
    R q=u_scroll(sc,r);
    if(id==DK_TOOLS)u_toolgrid(&q);
    else if(id==DK_OPTIONS)u_settings(&q);
    else if(id==DK_COLOR)u_color(&q,0);
    else u_props(&q);
    u_cut(&q,'t',4),u_scrolled(sc,r,q,old);
  }
  else if(id==DK_LAYERS) {
    if(dk_link(DK_NAV) && height>360) {
      u_nav(&r),dk_handle(u_cut(&r,'t',7),DK_NAV);
      height=(r.y1-r.y0)/ui.k;
    }
    u_layers(&r,height);
  }
  else if(id==DK_NAV)u_nav(&r);
  else if(id==DK_SYMBOLS)u_symbols(r);
  else if(id==DK_PALETTE)lib_pixel(r);
  else if(id==DK_TIME)u_time(r);
  else if(id==DK_HISTORY)hist_panel(r);
  else if(id==DK_INFO)info_panel(r);
  else if(id==DK_FX)fi_panel(r);
  else FR(i,LEN(dk_lib))if(id==dk_lib[i])u_library(i,r);
  if(wrap)content.y0=content.y1,u_scrolled(36+id,v,content,old);
  ui.row=row,u_scissor(old);
}
static void dk_head(R h,int id) {
  R q=u_cut(&h,'r',ui.big?37:21);
  int f=u_tip(u_btn(q,I_DOWN,0,FLAT),"Panel options. Dock, float or hide");
  if(f&(W_CLICK|W_RIGHT))dk_menu(id,q);
  int g=ui.sheet==SH_COLOR?0:ui.sheet==SH_BRUSH?1:ui.sheet==SH_PROPS?2:-1;
  R grip=u_cut(&h,'l',g<0?24:20),move=g<0?join(grip,h):grip;
  dk_hook(u_wid(move),move,id,0);
  dk_grip(grip,1,0);
  if(g<0)u_caption(h,dk_label(id),0,0x1e486c);
  else {
    int old=ui.o.tab[g]; h.y0+=DP(3);
    ui.o.tab[g]=dk_mobiletabs(h,g,old);
    if(g==1 && !ui.o.tab[g] && old)ui.o.basic|=16;
  }
}
static void dk_frame(int k) {
  DBox *p=dk.box+k;
  int id=p->d.active,win=k>=dk.free,section=Z_PANEL+id;
  R r=p->r,frame=r;
  if((u_win.paint>0 && u_win.paint!=section) || u_win.paint==-section || !u_visible(u_in(r,-DP(win?6:3))))return;
  dk.group=k+1;
  u_sec(section);
  if(win) {
    u_frame(r),u_wid(r),r=u_in(r,DP(5));
    if(ui.mode==M_ACT && ui.ev==E_DOWN && ui.hot/U_ID==section && k+1<dk.n) {
      int sub=dk_desk()->sub[id==DK_LAYERS];
      dk_queue(id,DK_PICK+(dk_link(sub) && dk_parent[sub]==id?sub:id));
    }
  }
  R h=p->head=u_cut(&r,'t',ui.big?38:25);
  if(!win) {
    int d=u_edge(),one=p->d.n==1;
    R body={r.x0-DP(3),one?h.y0:h.y1-d,r.x1+DP(3),r.y1+DP(2)};
    if(p->d.area==DK_BOTTOM) {
      if(k && dk.box[k-1].d.area==DK_BOTTOM)body.x0=r.x0-d;
      if(!empty(p->bar))body.x1=r.x1+d;
    } else if(!empty(p->bar))body.y1=r.y1+d;
    u_paneview(body,-1);
    if(one)u_glass((R){body.x0+d,h.y0+d,body.x1-d,h.y1},0);
  }
  if(win) {
    R c=u_cut(&h,'r',ui.big?38:25);
    c.y1-=DP(3);
    int hit=u_tip(u_wid(c),"Close panel");
    u_skin(c,hit&W_HOT?8:7),u_iconx(c,I_CLOSE,~0u,0);
    if(hit&W_CLICK)dk_queue(id,DK_CLOSE);
    u_cut(&h,'r',3);
  }
  R menu=u_cut(&h,'r',ui.big?36:19);
  int rolled=win && p->d.space<0;
  if(win && (p->d.n==1 || h.x1-h.x0>=DP(ui.big?235:160))) {
    R flip=u_cut(&h,'l',ui.big?34:20);
    if(u_tip(u_btn(flip,rolled?I_RIGHT:I_DOWN,0,FLAT),rolled?"Restore panel":"Roll up panel")&W_CLICK)dk_queue(id,DK_ROLL);
  }
  if((win && p->d.n>1) || (!win && p->d.n==1)) {
    R g=u_cut(&h,'l',ui.big?26:14);
    int f=dk_hook(u_wid(g),g,id,1);
    dk_grip(g,1,f&W_HOT);
  }
  int done=ui.big && (ui.edit/U_ID==section || (ui.grab==IN_UI && ui.tap/U_ID==section));
  int f=u_tip(u_btn(menu,done?I_CHECK:win?I_MENU:I_DOWN,0,FLAT),done?"Finish editing":"Panel options. Dock, float or hide");
  if(!done && (f&(W_CLICK|W_RIGHT)))dk_menu(id,menu);
  if(p->d.n==1) {
    f=dk_hook(u_wid(h),h,id,1);
    h.x0+=DP(4);
    u_caption(h,dk_label(id),0,f&W_HOT?ACC:0x12446f);
  } else dk_tabs(h,p->d.tab,p->d.n,id,0);
  if(rolled){dk.group=0;return;}
  ui.id=section*U_ID+32;
  if(win) {
    u_paneview(r,0),r=u_in(r,DP(6));
    R sz={r.x1-DP(ui.big?23:8),r.y1-DP(ui.big?23:8),frame.x1,frame.y1};
    u_cut(&r,'b',ui.big?17:8);
    dk_body(r,id);
    ui.id=section*U_ID+U_ID-3;
    f=ui.o.fixed?0:u_tip(u_wid(sz),"Resize panel");
    if(f&W_DOWN)ui.own=1,dk.tx=frame.x1,dk.ty=frame.y1;
    if(f&W_DRAG) {
      int a=dk_find(id);
      if(a>=0) {
        Dock *d=dk_desk()->d+a;
        int x=frame.x0,y=frame.y0;
        d->w=CL((dk.tx-x+ui.x-ui.px)/ui.k,ui.big?262:206,(ui.w-x)/ui.k-4);
        d->h=CL((dk.ty-y+ui.y-ui.py)/ui.k,ui.big?202:108,(ui.h-y)/ui.k-(ui.big?4:22));
        dk_changed();
      }
    }
    int b=ui.big?5:3;
    if(!ui.o.fixed)FR(i,b)u_line((V){sz.x1-DP(8+4*i),sz.y1-DP(5)},(V){sz.x1-DP(5),sz.y1-DP(8+4*i)},ui.lw,HX(f?ACC:0x6993b6),0,0,0);
  } else {
    u_cut(&r,'t',ui.big?5:6);
    dk_body(r,id);
  }
  dk.group=0;
}
static void dk_draw(void) {
  u_sec(Z_DOCK);
  FR(i,3)if(!empty(dk.side[i]))u_ground(dk.side[i]),dk_split(i,-1);
  FR(j,dk.free)dk_split(dk.box[j].d.area,j);
  FR(i,dk.n)dk_frame(i);
  if(ui.mode==M_HASH && fx_stage.on && !dk_on(DK_FX)) {
    fi_leave();
    if(dk_find(DK_FX)<0)su_close(0);
  }
}

static void dk_pick(int n) { dk_queue(dk.menu,dk.list[n]),ui.pop=0; }
static void dk_restore(void) { dk_queue(0,DK_RESET),dk_apply(); }
