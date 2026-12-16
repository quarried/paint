static const char *const u_directions[]={"Forward","Reverse","Ping-pong","Reverse ping-pong"};
static int u_tagat(int f) {
  TimelineTag t;
  if (u_range(&t) && t.first<=f && f<=t.last) return u_anim.sel-1;
  for (int i=timeline_tags()-1;i>=0;i--) if (timeline_tag(i,&t) && t.first<=f && f<=t.last) return i;
  return -1;
}
static double u_elapsed(int frame) {
  static double seconds;
  static TimelineMeta *meta;
  static float rate;
  static int at;
  if (meta!=D.timing || D.fps!=rate || at!=frame || D.cur) {
    if (meta==D.timing && rate==D.fps && !D.cur && abs(at-frame)<64) {
      while (at<frame) seconds+=timeline_seconds(at++);
      while (at>frame) seconds-=timeline_seconds(--at);
    } else seconds=timeline_elapsed(frame);
    at=frame, rate=D.cur?0:D.fps, meta=D.timing;
  }
  return seconds;
}
static void u_tagrail(R q,int cell,int names) {
  R old=ui.clip,b=u_cut(&q,'l',names);
  TimelineTag t;
  int active=u_range(&t),nt=timeline_tags();
  if (nt) {
    if (u_tip(u_btn(u_cut(&b,'r',ui.big?34:23),I_PLUS,0,FLAT),"Add a frame tag")&W_CLICK) u_before(),u_dialog(DLG_TAG,-1);
    int hit=u_tip(u_btn(b,-1,0,FLAT|(active?ON:0)),tl_selected()?"Clear selection":"Play a tag or all frames");
    if (hit&W_CLICK) {
      if (tl_selected()) tl_sel.layers=0;
      else u_picktag(b);
    }
    if (hit&W_RIGHT) ui.cmd=UC_TAG+1;
    u_iconx(u_cut(&b,'r',18),I_DOWN,HX(DIM),0),b.x0+=DP(6);
    u_text(b,tl_selected()?"Selection":active?t.name:"All frames",0,active||tl_selected()?ACC:TXT);
  } else if (u_tip(u_btn(b,-1,"New tag...",FLAT),"Name a range of frames")&W_CLICK) u_before(),u_dialog(DLG_TAG,-1);
  int f=u_wid(q),at=CL(ui.tf0+(int)floorf((ui.x-q.x0)/cell),0,CS.nf-1);
  static int start;
  if (f&W_DOWN) start=at;
  int drag=(f&W_HELD) && at!=start && fabsf(ui.x-ui.px)>DP(4);
  if (drag && ui.mode==M_ACT) ui.own=1;
  if ((f&W_RIGHT) || ((f&W_DBL) && u_tagat(at)>=0)) u_before(),u_dialog(DLG_TAG,u_tagat(at));
  else if (f&W_CLICK) {
    int i=u_tagat(at);
    if (drag || i<0) {
      u_before(),u_dialog(DLG_TAG,-1),ui.dv[0]=MIN(start,at)+1;
      if (drag) ui.dv[1]=MAX(start,at)+1;
    } else u_selecttag(i+1==active?-1:i,0);
  }
  if (ui.mode<M_HASH) return;
  if (f&W_HOT && ui.mode==M_HASH) {
    if (timeline_tag(u_tagat(at),&t)) u_tip(f,u_f("%s    %d to %d    %s    Click to select, right-click to edit",t.name,t.first+1,t.last+1,u_directions[CL(t.dir,0,3)]));
    else u_tip(f,"Drag across frames to create a tag");
  }
  if (!u_show(q,UH((uintptr_t)D.timing,ui.tf0,cell,nt,active,drag?at:-1,start))) return;
  u_scissor(isect(old,q)),u_box(q,0,HX(0xf3f8ff),HX(0xe6eef9),0);
  int last=ui.tf0+(q.x1-q.x0)/cell;
  if (!nt) u_textx(q,"Drag to name a range",1,HX(DIM),ui.em*.9f);
  FR(j,nt+!!active) {
    int i=j==nt ? active-1:j,sel=active==i+1;
    if ((sel && j!=nt) || !timeline_tag(i,&t) || t.first>last || t.last<ui.tf0) continue;
    int x=q.x0+(t.first-ui.tf0)*cell,y=q.x0+(t.last-ui.tf0+1)*cell-ui.lw;
    R a={x,q.y0,y,q.y1-ui.lw}; u32 c=t.color|0xff000000;
    u_rawbox(a,2,mix(c,~0u,162),mix(c,~0u,92),sel?HX(0x174069):mix(c,HX(0x153453),40));
    if (sel) u_box((R){x,a.y1-ui.lw,y,a.y1},0,HX(0x174069),HX(0x174069),0);
    a.x0=MAX(a.x0,q.x0)+DP(4);
    if (sel && a.x1-a.x0>DP(15)+u_tw(t.name,ui.em*.9f)) u_iconx(u_cut(&a,'l',15),I_PLAY,HX(0x12385d),HX(0x12385d));
    if (a.x1-a.x0>DP(16)) u_textx(a,t.name,0,HX(0x102031),ui.em*.9f);
  }
  if (drag) u_box((R){q.x0+(MIN(start,at)-ui.tf0)*cell,q.y0,q.x0+(MAX(start,at)-ui.tf0+1)*cell,q.y1},1,0x5044a5f6,0x7064aafa,HX(0x874000));
  u_scissor(old);
}
static int timeline_set_span(int a,int b,int ms);
static struct { int id,from,layer,start,choose,span,copy,film; double next; } u_td;
static void u_tposition(R r,int cur) {
  int f=u_tip(u_wid(r),"Type a frame number to jump. A later frame sets the next insertion point.");
  char b[12];
  if ((f&W_DOWN) && ui.edit!=ui.id) u_before(),u_editstart(ui.id,u_f("%d",cur+1)),ui.decimal=1;
  int edit=u_edit(r,ui.id,b,sizeof b);
  if (edit==2) {
    int n=*b && !b[strspn(b,"0123456789")]?(int)MIN(strtol(b,0,10),1000000):0;
    if (n) tl_sel.layers=0,ui.cue=n>CS.nf?n-1:0,tl_goto(MIN(n,CS.nf)-1);
    else toast("Enter a frame number");
  } else if (!edit) {
    u_recess(r,2,f&W_HOT);
    u_text(r,!A.play && tl_selected()?u_f("%d - %d",tl_first()+1,tl_last()+1):u_f("%d / %d",cur+1,CS.nf),1,cur>=CS.nf?0x955b0e:TXT);
  }
}
static void u_ttools(R r,int cur) {
  int w=(r.x1-r.x0)/ui.k,b=ui.big?38:23,level=w>=b*17+272?5:w>=b*14+170?4:w>=b*12+84?3:w>=b*10+78?2:w>=b*8+16?1:0;
  int sel=tl_selected(),seq[22],n=0,id=ui.id;
  if (level>=3) seq[n++]=UC_FIRST;
  if (level>=5) seq[n++]=UC_PREVKEY;
  seq[n++]=UC_PREV,seq[n++]=UC_PLAY,seq[n++]=UC_NEXT;
  if (level>=5) seq[n++]=UC_NEXTKEY;
  if (level>=3) seq[n++]=UC_LAST;
  if (level) seq[n++]=-1,seq[n++]=UC_LOOP,seq[n++]=UC_ONION,seq[n++]=UC_SKIN;
  seq[n++]=-1;
  if (sel) {
    seq[n++]=UC_FCOPY,seq[n++]=UC_FREV;
    if (level>=2) seq[n++]=UC_FDUP,seq[n++]=UC_FPASTE;
    if (level>=4) seq[n++]=UC_FCUT;
  } else {
    seq[n++]=UC_KEY,seq[n++]=UC_BLANK;
    if (level>=2) seq[n++]=UC_FRAME,seq[n++]=UC_FDUP;
    if (level>=4) seq[n++]=UC_REMOVE;
  }
  if (level>=4) seq[n++]=sel?UC_FTRIM:UC_MOTION;
  if (level>=5 && !D.cur) seq[n++]=UC_TAG;
  FR(i,n) {
    int c=seq[i],st=i<n-1 && seq[i+1]>=0?U_JOIN:0;
    if (c<0) { u_cut(&r,'l',4);continue; }
    R q=u_cut(&r,'l',c==UC_SKIN?b*.75f:level?b:MIN(b,(w-6)/5.f));
    if (c==UC_SKIN) {
      if (u_tip(u_btn(q,I_DOWN,0,st),"Onion skin settings")&W_CLICK) ui.cmd=UC_SKIN+1;
    } else if (c==UC_PLAY && A.play) {
      if (u_tip(u_btn(q,I_PAUSE,0,st|ON),u_f("Pause    %s",u_chord(UC_PLAY)))&W_CLICK) tl_play(0);
    } else {
      int f=u_cbtn(q,c,st);
      if (c==UC_PREVKEY || c==UC_NEXTKEY) {
        int x=c==UC_PREVKEY?q.x1-DP(5):q.x0+DP(5),y=(q.y0+q.y1)/2;
        u_ring((V){x,y},2.1f*ui.k,ui.lw,HX(u_theme==2?0xe1edff:0x17314e),HX(u_theme==2?0x88c8fb:0x28537d));
      }
      if (c==UC_ONION && f&W_RIGHT) ui.pop=0,ui.cmd=UC_SKIN+1;
      if (c==UC_PLAY && (f&W_HOT)) {
        TimelineTag t;
        u_tip(f,CS.nf<2?"Add a frame or keyframe to play":u_f("Play %s    %s",sel?"selected frames":u_range(&t)?t.name:"all frames",u_chord(UC_PLAY)));
      }
      if (c==UC_FREV && sel) u_tip(f,"Reverse selected frames on this layer");
      if (c==UC_TAG && sel) u_tip(f,"Create a tag from selected frames");
    }
  }
  u_cut(&r,'l',5);
  if (r.x1-r.x0>=DP(55)) {
    int fw=CS.nf<1000?78:CS.nf<100000?99:122;
    u_tposition(u_cut(&r,'l',fw),cur),u_cut(&r,'l',4);
    if (!D.cur && r.x1-r.x0>=DP(65)) {
      R q=u_cut(&r,'l',ui.big?101:90);
      double ms=1000*timeline_seconds(D.f);
      const char *t=sel?u_f("%d frames",tl_last()-tl_first()+1):ms>=1000?u_f("%.2f s",ms/1000):u_f("%.0f ms",ms);
      if (u_tip(u_btn(q,q.x1-q.x0>=DP(86)?I_CLOCK:-1,t,cur>=CS.nf?OFF:0),sel?"Set duration for selected frames":"Set frame duration")&W_CLICK) ui.cmd=UC_DURATION+1;
      u_cut(&r,'l',4);
    }
    if (r.x1-r.x0>=DP(77)) {
      R q=u_cut(&r,'r',ui.big?100:91);
      float v=D.fps;
      int f=u_slide(q,0,&v,1,120,"%g fps",1);
      if (f) {
        if (f&W_DOWN) {
          undo_push(),hist_name(I_CLOCK,"Frame rate");
          if (sel) tl_sel.rev=D.rev;
        }
        D.fps=ui.ev==E_DOWN || ui.ev==E_MOVE?roundf(v):v;
      }
    }
    if (r.x1-r.x0>=DP(60)) {
      double t=u_elapsed(MIN(cur,CS.nf));
      int z=(int)MIN(t/60,1e9);
      u_text(r,z?u_f("%d:%05.2f",z,t-z*60.):u_f("%.2f s",t),1,DIM);
    }
  }
  ui.id=id+32;
}
static int u_tcell(void) { return MAX(DP(6),DP((u_td.film?47:ui.big?21:12)*u_anim.zoom)); }
static int u_tzoom(R r) {
  int id=ui.id,b=ui.big?31:22;
  int f=u_tip(u_btn(u_cut(&r,'l',b),I_FRAMESET,0,FLAT|(tl_selected()||u_td.choose?ON:0)),
    tl_selected()?"Clear selection":"Select a range. Drag on the timeline or Shift-click. Right-click to select all");
  if (f&W_CLICK) {
    if (tl_selected()) tl_sel.layers=0,u_td.choose=0;
    else u_td.choose^=1;
  }
  if (f&W_RIGHT) u_before(),ui.cue=u_anim.sel=0,tl_mark(0,CS.nf-1);
  f=u_tip(u_btn(u_cut(&r,'l',b),I_FILM,0,FLAT|(u_td.film?ON:0)),"Show keyframe thumbnails");
  if (f&W_CLICK) u_td.film^=1;
  if (r.x1-r.x0>=DP(2*b-4)) {
    if (u_tip(u_btn(u_cut(&r,'l',b),I_MINUS,0,FLAT),"Narrow timeline cells")&W_CLICK) u_anim.zoom=MAX(.7f,u_anim.zoom-.2f);
    if (u_tip(u_btn(u_cut(&r,'r',b),I_PLUS,0,FLAT),"Widen timeline cells")&W_CLICK) u_anim.zoom=MIN(2.4f,u_anim.zoom+.2f);
    if (r.x1-r.x0>=DP(38) && u_tip(u_btn(r,-1,u_f("%.0f%%",u_anim.zoom*100),FLAT),"Reset timeline scale")&W_CLICK) u_anim.zoom=1;
  }
  return ui.id=id+5,u_tcell();
}
static void u_tfocus(int at) {
  ui.cue=at>=CS.nf?at:0;
  tl_goto(MIN(at,CS.nf-1));
}
static void u_tpress(R r,int layer,int cell) {
  int f=u_wid(r),row=layer>=0,nf=CS.nf;
  if (!f && ui.act!=ui.id) return;
  int i=row?layer:D.lay,at=CL(ui.tf0+(int)floorf((ui.x-r.x0)/cell),0,row?999999:nf-1);
  Key *k=row?key_at(CS.l+i,at):0;
  int key=k && k->f==at;
  if ((f&W_HOT) && ui.mode==M_HASH) {
    const char *hint=!row?"Drag to scrub. Shift-click to select. Double-click for timing":
      key?u_apple?"Drag to move or swap. Option-drag to copy":"Drag to move or swap. Ctrl-drag to copy":"Double-click for a keyframe. Shift-click to select";
    u_tip(f,at<nf?u_f("Frame %d    %.1f ms    %s",at+1,1000*timeline_seconds(at),hint):u_f("Frame %d    Double-click for a keyframe",at+1));
  }
  if (f&(W_DOWN|W_RIGHT)) {
    u_before(),u_lay(i);
    int extend=(f&W_DOWN) && (ui.mods&MOD_SHIFT);
    int stay=(f&W_RIGHT) && tl_selected() && at>=tl_first() && at<=tl_last();
    u_td.id=ui.id,u_td.layer=i,u_td.from=-1,u_td.copy=0,u_td.next=0;
    u_td.span=extend || (u_td.choose && f&W_DOWN);
    u_td.start=extend?(tl_selected()?tl_sel.a:D.f):at;
    if (!stay) tl_sel.layers=0;
    if (u_td.span) at=MIN(at,nf-1),u_td.start=MIN(u_td.start,nf-1),u_anim.sel=0;
    else if (row && key && f&W_DOWN) u_td.from=at;
    u_td.choose=0,ui.dragto=at,ui.own=!ui.big || u_td.span;
    u_tfocus(at);
    if (u_td.span) tl_mark(u_td.start,at);
    if (f&W_RIGHT) u_context(MN_TIME,0);
    if (f&W_DBL && !u_td.span) ui.cmd=row && !key?UC_KEY+1:D.cur?0:UC_DURATION+1;
  }
  if (ui.act!=ui.id || ui.id!=u_td.id || ui.mode!=M_ACT) return;
  if (f&W_DRAG) {
    if (ui.big && !ui.own && fabsf(ui.x-ui.px)<DP(4)) return;
    ui.own=1;
    if (u_td.from>=0) ui.dragto=at,u_td.copy=!!(ui.mods&(MOD_CTRL|MOD_ALT));
    else {
      if (u_td.span) at=MIN(at,nf-1);
      u_tfocus(at);
      if (u_td.span) tl_mark(u_td.start,at);
    }
  }
  if (ui.ev==E_UP) {
    int src=u_td.from,to=ui.dragto;
    if (src>=0 && to!=src && fabsf(ui.x-ui.px)>cell*.4f && u_has(r,ui.x,ui.y)) {
      int swap=key_at(&LY,to) && key_at(&LY,to)->f==to;
      u32 rev=D.rev;
      if (u_td.copy) tl_dragkey(i,src,to,1); else tl_movekey(i,src,to);
      if (D.rev!=rev) hist_name(I_KEY,u_td.copy?"Copy keyframe":swap?"Swap keyframes":"Move keyframe"),ui.cue=0;
    }
    u_td.id=0;
  }
}
static void u_truler(R r,int cell,int cur) {
  u_tpress(r,-1,cell);
  if (!u_show(r,UH(cell,ui.tf0,cur,tl_first(),tl_last(),(uintptr_t)D.timing,CS.nf,(int)(D.fps*1000)))) return;
  R clip=u_scissor(isect(ui.clip,r));
  int d=ui.lw,first=ui.tf0,last=first+(r.x1-r.x0-1)/cell;
  int interval=1,min=u_tw(u_f("%d",last+1),ui.em*.84f)+DP(8);
  if (cell<min) interval=5;
  while (interval*cell<min) interval*=2;
  u_fill(r,0,HX(0xf9fcff),HX(0xdbe7f5));
  if (tl_selected()) {
    int a=r.x0+(tl_first()-first)*cell,b=r.x0+(tl_last()-first+1)*cell;
    u_rawfill((R){a,r.y0,b,r.y1},0,HX(u_theme==2?0x487c99:0xe4f5ff),HX(u_theme==2?0x154768:0x93c8f1));
    u_fill((R){a,r.y0,b,r.y0+2*d},0,HX(ACC),HX(ACC));
  }
  for (int i=first;i<=last;i++) {
    int x=r.x0+(i-first)*cell,major=(i+1)%interval==0 || !i;
    int marker=0;
    if (i<CS.nf && D.timing) {
      double scale=timeline_seconds(i)*D.fps;
      marker=scale>1.005?1:scale<.995?-1:0;
    }
    if (i==cur) {
      R q={x,r.y0+ui.lw,x+cell,r.y1};
      u_rawbox(q,2,HX(u_theme==2?0x882e26:0xffddd7),HX(u_theme==2?0x5b1a15:0xe9796d),HX(u_theme==2?0xf68c7f:0xa53d35));
    }
    if (major) {
      R q={x+d,r.y0,x+cell*interval-d,r.y1-DP(2)};
      u_textx(q,u_f("%d",i+1),interval==1,HX(i==cur?0x661d14:i<CS.nf?0x294969:PALE),ui.em*.84f);
    }
    u_fill((R){x,r.y1-DP(major?5:3),x+d,r.y1},0,HX(LINE),HX(LINE));
    if (marker) {
      u32 col=HX(marker>0?0xbd6b12:0x187b68);
      u_fill((R){x+d,r.y1-DP(3),x+cell-d,r.y1-d},0,col,col);
    }
  }
  u_fill((R){r.x0,r.y1-d,r.x1,r.y1},0,HX(LINE),HX(LINE));
  u_scissor(clip);
}
static int u_full(const Cel *c) {
  static u32 ids[512]; static u8 full[512];
  if (!c || c->ns) return c!=0;
  int z=c->serial&511;
  if (ids[z]!=c->serial) {
    ids[z]=c->serial,full[z]=0;
    FR(i,(int)(GRID(c)&65535)*(int)(GRID(c)>>16)) if (c->t[i]) {
      const u32 *p=c->t[i]->px;
      FR(j,TS*TS) if (p[j]>>24) return full[z]=1;
    }
  }
  return full[z];
}
static void u_keythumb(R r,Key *p) {
  float z=MIN((r.x1-r.x0)/(float)D.w,(r.y1-r.y0)/(float)D.h);
  if (z<=0 || !p->c) return;
  R q=u_mid(r,D.w*z/ui.k,D.h*z/ui.k),clip=isect(q,ui.s.clip);
  if (empty(clip)) return;
  Cel *c=p->c;
  M m=mul((M){z,0,0,z,q.x0,q.y0},p->m),im=inv(m);
  int step=MAX(2,DP(4)),tw=GRID(c)&65535,w=MIN(D.w,tw*TS),h=MIN(D.h,(int)(GRID(c)>>16)*TS);
  int n=z<.7f?2:1;
  for (int y=clip.y0;y<clip.y1;y++) for (int x=clip.x0;x<clip.x1;x++) {
    u32 bg=((x-q.x0)/step+(y-q.y0)/step)&1?HX(0xdde4e9):~0u;
    F4 col=r_all(0);
    if (!c->ns) FR(j,n) FR(i,n) {
      V v=app(im,(V){x+(i+.5f)/n,y+(j+.5f)/n});
      if (v.x>=0 && v.x<w && v.y>=0 && v.y<h) {
        int a=v.x,b=v.y;
        Tile *t=c->t[b/TS*tw+a/TS];
        if (t) col+=r_in(t->px[b%TS*TS+a%TS]);
      }
    }
    ui.s.p[y*ui.w+x]=over(bg,r_out(col*(p->alpha/(n*n))));
  }
  if (c->ns) {
    Surf t=ui.s;t.clip=clip;
    shapes_draw(c->s,c->ns,m,p->alpha,0,&t);
  }
}
static void u_tpaint(R c,Layer *l,int cell,int on) {
  if (ui.mode<M_HASH || (ui.mode==M_DRAW && empty(isect(c,ui.s.clip)))) return;
  int d=ui.lw,first=ui.tf0,last=first+(c.x1-c.x0-1)/cell,nf=CS.nf;
  int i=tl_left(l,first+1);
  i=MAX(0,i-1);
  u32 hash=UH(first,nf,cell,on,u_td.film,l->lock,l->vis,l->kind);
  if (u_td.film) hash^=D.rev^(l->kind==L_VECTOR?f_gen:0);
  if (ui.mode==M_HASH) for (int j=i;j<l->nk && l->k[j].f<=last;j++) {
    Key *k=l->k+j;
    hash=(hash^UH(k->f,j+1<l->nk?k[1].f:nf,k->c?k->c->serial:0,k->act,k->tween))*16777619u;
    if (u_td.film) hash^=u_hash(&k->m,sizeof k->m)^(u32)(k->alpha*65535);
  }
  if (!u_show(c,hash)) return;
  R old=u_scissor(isect(ui.clip,c));
  int y=c.y1-d,x0=c.x0;
  int dark=u_theme==2;
  u_rawfill(c,0,HX(dark?0x383d43:0xf9fbfd),HX(dark?0x2c3034:0xf1f5f9));
  for (int j=first;j<=last;j++) {
    int x=x0+(j-first+1)*cell;
    u_rawfill((R){x-d,c.y0,x,y},0,HX(dark?0x232529:0xdee6ee),HX(dark?0x232529:0xdee6ee));
  }
  for (;i<l->nk && l->k[i].f<=last;i++) {
    Key *k=l->k+i;
    int end=i+1<l->nk?k[1].f:nf,x=x0+(k->f-first)*cell,b=x0+(end-first)*cell;
    if (x>=ui.s.clip.x1 || b<=ui.s.clip.x0) continue;
    int full=u_full(k->c),mode=k->tween;
    u32 top=HX(mode==TW_MOTION?0xe2ebff:mode?0xdcf7df:full?0xf1f6fb:0xffffff);
    u32 bottom=HX(mode==TW_MOTION?0xb5c8f3:mode?0xb2e2b5:full?0xcbd8e6:0xf4f8fc);
    if (dark) {
      top=HX(mode==TW_MOTION?0x5065a2:mode?0x428059:full?0x61676d:0x464a51);
      bottom=HX(mode==TW_MOTION?0x273967:mode?0x21432e:full?0x45494e:0x34383e);
    }
    if (on) top=mix(top,HX(dark?0x4898be:0xcbefff),45),bottom=mix(bottom,HX(dark?0x19628f:0x6fc3f6),50);
    u_rawfill((R){x,c.y0,b-d,y},0,top,bottom);
    u_fill((R){x,c.y0,b-d,c.y0+d},0,~0u,~0u);
    u_fill((R){b-d,c.y0,b,y},0,HX(0x8fa4b9),HX(0x829bb5));
    int j=MAX(k->f+1,first+1);
    for (;j<end && j<=last;j++) {
      int edge=x0+(j-first)*cell,height=j%5==0?5:3;
      u_fill((R){edge-d,c.y0,edge,c.y0+DP(height)},0,HX(0xb3c5d9),HX(0xb3c5d9));
    }
    V p={x+(cell-d)*.5f,y-DP(ui.big?10:6)},q={b-cell*.5f,p.y};
    if (u_td.film) {
      p.x=x+DP(6),p.y=y-DP(5);
      if (full) u_keythumb((R){x+2*d,c.y0+2*d,x+cell-3*d,y-DP(10)},k);
    }
    u32 ink=dark?HX(l->vis?0xf0f6fc:0xaab6c2):HX(l->vis?0x203a53:0x7791aa);
    u_ring(p,MIN(2.75f*ui.k,(cell-d)*.43f),d,ink,full?ink:dark?HX(0x25282c):~0u);
    if (k->act) u_textx((R){x,c.y0,x+cell,c.y0+DP(10)},k->act==ACT_STOP?"s":"a",1,HX(ACC),ui.em*.74f);
    if (end-k->f<=1) continue;
    float g=2.45f*ui.k;
    if (mode) {
      u32 colour=dark?HX(mode==TW_MOTION?0xc3e1ff:0xaefac3):HX(mode==TW_MOTION?0x3651a4:0x24753a);
      u_line((V){MAX(p.x+4*ui.k,c.x0-3),p.y},(V){MIN(q.x,c.x1+3),p.y},d,colour,0,i+1<l->nk?0:DP(3),0);
      FR(j,2) u_line((V){q.x-g,q.y+(j?g:-g)},q,d,colour,0,0,0);
    } else {
      int z=b-MIN(DP(6),cell/2),h=DP(2),v=(int)p.y;
      u_rawbox((R){z-h,v-h,z+h+d,v+h+d},0,HX(dark?0x4f565f:0xffffff),HX(dark?0x353940:0xf1f6fc),HX(dark?0xbcc8d3:0x657c92));
    }
  }
  u_fill((R){c.x0,y,c.x1,c.y1},0,HX(0xbbcede),HX(0xbbcede));
  u_scissor(old);
}
static void u_time(R r) {
  int nf=CS.nf,cur=A.play || ui.cue<nf?D.f:ui.cue;
  R old=ui.clip;
  u_ttools(u_cut(&r,'t',ui.big?40:23),cur);
  u_cut(&r,'t',2);
  R box=r;
  u_wid(box),u_sunk(box,1),r=u_in(r,ui.lw);
  int names=CL((int)((r.x1-r.x0)*.425f/ui.k),ui.big?90:76,ui.big?150:144);
  R tags={0};
  if (!D.cur && (timeline_tags() || (nf>1 && ui.big)) && r.y1-r.y0>=DP(ui.big?107:64)) tags=u_cut(&r,'t',ui.big?27:18);
  R bar=u_cut(&r,'b',ui.big?16:10),ru=u_cut(&r,'t',ui.big?29:19),nm=u_cut(&ru,'l',names);
  int x0=ru.x0,width=ru.x1-x0-(u_sc[6].max>0?DP(ui.big?6:10):0);
  if (width<1 || empty(r)) return;
  int before=u_tcell(),cell=u_tzoom(nm),id=ui.id;
  float wheel=ui.wdy;
  if (ui.mode==M_ACT && ui.ev==E_WHEEL && ui.hot/U_ID==ui.sec && u_has(box,ui.x,ui.y)) {
    static float rem;
    if (ui.mods&MOD_CTRL) {
      float x=MAX(0,ui.x-x0);
      u_anim.zoom=CL(u_anim.zoom*expf(-.006f*wheel/ui.ds),.7f,2.4f);
      cell=u_tcell(),ui.tf0+=(int)roundf(x/before-x/cell),ui.wdy=0;
    } else {
      rem+=ui.wdx;
      if (ui.mods&MOD_SHIFT || ui.y<ru.y1 || !u_sc[6].max) rem+=ui.wdy,ui.wdy=0;
      int steps=(int)(rem/cell); rem-=steps*cell,ui.tf0+=steps;
    }
  } else if (cell!=before && cur>=ui.tf0 && cur<ui.tf0+width/before+1) {
    ui.tf0=cur-MIN((cur-ui.tf0)*before/cell,MAX(0,width/cell-1));
  }
  int shown=MAX(1,width/cell),max=MAX(0,MAX(cur+1,nf+8)-shown);
  static int focus,layout,layer=-1,height;
  static Layer *layers;
  int reveal=layers!=CS.l || layer!=D.lay || height!=(r.y1-r.y0)*2+u_td.film;
  if (cur!=focus || layout!=width || A.play) {
    int pad=MIN(2,shown-1);
    if (cur<ui.tf0) ui.tf0=cur-(A.play?shown-1-pad:pad);
    else if (cur>=ui.tf0+shown) ui.tf0=cur-(A.play?pad:shown-1);
  }
  focus=cur,layout=width,ui.tf0=CL(ui.tf0,0,max);
  if (ui.mode==M_HASH) {
    layers=CS.l,layer=D.lay,height=(r.y1-r.y0)*2+u_td.film;
    if (ui.act && ui.act==u_td.id && ui.grab==IN_UI && ui.own && fabsf(ui.x-ui.px)>DP(4)) {
      int edge=MIN(width/5,DP(14)),dir=ui.x<x0+edge?-1:ui.x>x0+width-edge;
      if (dir && (dir>0?ui.tf0<max:ui.tf0>0) && ui.x>=x0-DP(20) && ui.x<ru.x1+DP(20)) {
        if (!u_td.next) u_td.next=ui.ms+220;
        if (ui.ms>=u_td.next) ui.tf0+=dir,u_td.next=ui.ms+52,ui.moved=1;
        ui.wake=1;
      } else u_td.next=0;
    }
  }
  if (!empty(tags)) u_tagrail(tags,cell,names);
  ui.id=id+4;
  u_truler(ru,cell,cur);
  u_cut(&bar,'l',names);
  if (max) ui.tf0=(int)roundf(u_bar(bar,0,ui.tf0/(float)max,shown/(float)(shown+max))*max);
  else ui.id++,ui.tf0=0;
  R v=r,q=u_scroll(6,r);
  ui.wdy=wheel;
  int rh=MIN((v.y1-v.y0)/ui.k,u_td.film?(ui.big?56:46):ui.big?34:19);
  static int move=-1,held;
  int slot=-1,line=0;
  if (ui.mode==M_ACT && (ui.ev==E_DOWN || !ui.act || ui.act!=held)) move=-1;
  U_LAYERS(i) {
    int on=i==D.lay;
    Layer *l=CS.l+i;
    R c=u_cut(&q,'t',rh),a=c;
    a.x1=x0,c.x0=x0;
    if (on && reveal && ui.mode==M_HASH) u_sc[6].reveal=c.y0<v.y0?c.y0-v.y0:MAX(0,c.y1-v.y1);
    if (c.y1<=v.y0 || c.y0>=v.y1) { ui.id+=5; continue; }
    int f=u_tip(u_wid(a),"Drag to reorder layers. Double-click to rename. Right-click for options"),rowid=ui.id;
    if (f&W_DOWN) u_lay(i),ui.cue=0,held=rowid,ui.own=!ui.big || ui.x<a.x0+DP(28);
    if (f&W_DBL) u_editstart(rowid,l->name);
    if (f&W_RIGHT) u_lay(i),u_context(MN_LAYER,0);
    if (f&W_DRAG && ui.own && fabsf(ui.y-ui.py)>DP(4) && ui.edit!=rowid) move=i;
    if (ui.act==held && u_has(a,ui.x,ui.y)) {
      int top=ui.y<(a.y0+a.y1)*.5f;
      slot=i+top,line=top?a.y0:a.y1;
    }
    u_box(a,0,HX(on?0xe8f6ff:f&W_HOT?0xeef7fd:0xffffff),HX(on?0xb5ddf7:f&W_HOT?0xe2f1fb:0xf0f5fa),0);
    u_box((R){a.x0,a.y1-ui.lw,a.x1,a.y1},0,HX(0xc4d6e4),HX(0xc4d6e4),0);
    if (on) u_box(u_cut(&a,'l',3),0,HX(0x1a8edb),HX(0x126eb5),0); else u_cut(&a,'l',3);
    int tiny=names<(ui.big?118:98);
    FR(z,2) {
      if (!z && tiny) {ui.id++;continue;}
      R e=u_cut(&a,'r',ui.big?29:18);
      u8 *p=z?&l->vis:&l->lock;
      int hit=u_tip(u_wid(e),z?"Show or hide layer":"Lock layer");
      if (hit&W_CLICK) ras_commit(),undo_push(),hist_name(z?I_EYE:I_LOCK,z?"Layer visibility":"Layer lock"),*p^=1,dirty_all();
      if (*p || (hit&W_HOT)) u_iconx(e,z?I_EYE:I_LOCK,HX(*p?0x3a556f:PALE),HX(z?0xffffff:0xdfe8f1));
      else u_ring((V){(e.x0+e.x1)*.5f,(e.y0+e.y1)*.5f},1.3f*ui.k,ui.lw,HX(PALE),0);
    }
    u_cut(&a,'l',MIN(l->depth*8,MAX(0,(a.x1-a.x0)/ui.k-55)));
    R e=u_cut(&a,'l',tiny?13:18);
    if (l->kind==L_FOLDER) {
      if (u_tip(u_wid(e),l->open?"Collapse folder":"Expand folder")&W_CLICK) l->open^=1;
      u_icon(e,l->open?I_DOWN:I_RIGHT,0);
    } else {
      ui.id++;
      u_icon(e,l->kind==L_VECTOR?I_VECTOR:I_RASTER,!l->vis);
    }
    u_cut(&a,'l',2),u_layname(a,i,rowid);
    u_tpress(c,i,cell);
    if (ui.mode<M_HASH) continue;
    u_tpaint(c,l,cell,on);
    R clip=u_scissor(isect(ui.clip,c));
    if (on) {
      int sel=tl_selected(),x=x0+((sel?tl_first():cur)-ui.tf0)*cell,b=x0+((sel?tl_last():cur)-ui.tf0+1)*cell;
      u_box((R){x,c.y0,b,c.y1},0,u_td.film?0:0x2cf0ac52,u_td.film?0:0x5cee8c28,HX(ACC));
    }
    if (u_td.id==ui.id && u_td.from>=0 && ui.act==ui.id && ui.dragto!=u_td.from) {
      int x=x0+(ui.dragto-ui.tf0)*cell;
      Key *dst=key_at(l,ui.dragto);
      u32 col=HX(dst && dst->f==ui.dragto?0xb76c12:u_td.copy?0x18884c:ACC);
      u_box((R){x,c.y0,x+cell,c.y1},0,(col&0xffffff)|0x36000000,(col&0xffffff)|0x76000000,col);
    }
    u_scissor(clip);
  }
  if (move>=0 && ui.act==held && slot>=0 && u_has(v,ui.x,ui.y)) {
    int to=slot>move?slot-1:slot;
    if (to!=move) {
      if (ui.mode==M_ACT && ui.ev==E_UP) u_before(),ras_commit(),lay_move(move,to),move=-1;
      else u_box((R){v.x0,line-ui.lw,v.x1,line+ui.lw},0,HX(ACC),HX(ACC),0);
    }
  }
  u_scrolled(6,v,q,old);
  int x=x0+(cur-ui.tf0)*cell;
  if (x>=x0 && x<x0+width) u_box((R){x,ru.y1,x+ui.lw,v.y1},0,HX(0xd8433a),HX(0xd8433a),0);
  u_box((R){x0-ui.lw,ru.y0,x0,v.y1},0,HX(LINE),HX(LINE),0);
}
