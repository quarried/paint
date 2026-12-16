static LayerStyle su_clip;
static int su_copied;
static struct { int page,tab,colour,stop,drag; } su;
static const char *const su_names[]={"Drop shadow","Outer glow","Pattern overlay","Gradient overlay","Colour overlay","Satin","Inner glow","Inner shadow","Bevel and emboss","Stroke","All effects","Blend if"};
static const char *const su_groups[]={"Shadows","Light","Overlays","Overlays","Overlays","Surface","Light","Shadows","Surface",0,0,0};
static int su_count(void) {
  int n=0;
  FR(i,LS_N)n+=!!ls_stage.style.e[i].on;
  return n;
}
static void su_pages(R *c) {
  int filters=fi.dlg==DLG_FILT && fx_stage.on,next=filters;
  R row=u_cut(c,'t',ui.big?(u_fshort()?34:38):24);
  u_cut(c,'t',4);
  FR(i,2) {
    int on=i==filters,n=i?fx_stage.n:su_count();
    const char *name=i?"Filters":"Effects";
    R q=u_col(row,i,2,0);
    int f=u_tip(u_wid(q),on?(i?"Add, reorder and adjust filters on this layer":"Edit layer effects, fill opacity and blending ranges"):
      i?"Switch to layer filters    Tab":"Switch to layer effects    Tab");
    if(f&W_CLICK)next=i;
    u_tabskin(q,on?5:f&W_HOT?1:6,!i);
    int icon=ui.big?32:26,badge=ui.big?28:24;
    int label=u_tw(name,ui.em)+DP(6);
    if(q.x1-q.x0<label+DP(icon+badge+6))badge=0;
    q=u_mid(q,icon+badge+label/ui.k,(q.y1-q.y0)/ui.k);
    u_icon(u_cut(&q,'l',icon),i?I_GALLERY:I_LSTYLE,0);
    if(badge) {
      R b=u_mid(u_cut(&q,'r',badge),badge-2,ui.big?21:16);
      u_box(b,3,HX(on?0xd7ebff:0xe9f1f8),HX(on?0xf1f9ff:0xf5faff),HX(on?0x93bddf:0xb8cbdc));
      u_text(b,u_f("%d",n),1,on?0x134777:DIM);
    }
    u_text(q,name,0,on?0x123957:0x294964);
  }
  if(next!=filters)ui.hot=ui.act=0,u_fxpage(next);
}
static Adjust su_stack[FX_LIMIT];
static int su_nfx;
static int su_empty(const LayerStyle *p) {
  LayerStyle def=ls_default();
  return !p || !memcmp(p,&def,sizeof def);
}
static int fi_same(void) {
  return fx_stage.on && D.s==fi.doc && (unsigned)D.cur<D.ns && (unsigned)D.lay<CS.nl && fi.target==&LY && fi.tab==tab_index();
}
static int fi_bound(void) { return fi_same() && D.rev==fx_stage.rev; }
static void su_copy(void) {
  int stage=fi_bound();
  if(stage && u_missing())return toast(u_missing());
  const LayerStyle *s=stage?&ls_stage.style:LY.style;
  fx_release(su_stack,su_nfx);
  su_clip=s?*s:ls_default(),su_copied=1,su_nfx=stage?fx_stage.n:LY.nfx;
  fx_copy(su_stack,stage?fx_stage.fx:LY.fx,su_nfx);
  toast("Layer style copied");
}
static int su_apply(const LayerStyle *s,const Adjust *fx,int n) {
  if(LY.lock)return 0;
  if(su_empty(s))s=0;
  if((s?LY.style&&!memcmp(s,LY.style,sizeof *s):!LY.style) && n==LY.nfx && (!n || !memcmp(fx,LY.fx,n*sizeof *fx)))return 1;
  if(!uf_ready(fx,n))return 0;
  Doc back;
  if(!r_start(&back))return 0;
  LayerStyle *p=r_dup(s,s?sizeof *s:0);
  Adjust *q=fx_dup(fx,n);
  if((s && !p) || (n && !q))io_limit();
  free(LY.style),fx_free(LY.fx,LY.nfx);
  LY.style=p,LY.fx=q,LY.nfx=q?n:0;
  return r_finish(back);
}
static void su_preview(void) {
  ls_stage.empty=su_empty(&ls_stage.style);
  fi.dirty=fi.dv[0]=1,fx_compare=0;
  ls_stage.layer=fx_stage.layer=&LY;
  fx_stage.failed=0,r_damage(CANVAS);
  if(LY.depth)for(int i=D.lay+1;i<CS.nl;i++)if(CS.l[i].kind==L_FOLDER && fx_active(CS.l+i)){r_contentgen++;break;}
}
static void su_paste(void) {
  if(!su_copied)return;
  if(!fi_bound()){su_apply(&su_clip,su_stack,su_nfx);return;}
  ls_stage.style=su_clip;
  fx_release(fx_stage.fx,fx_stage.n),fx_stage.n=su_nfx;
  fx_copy(fx_stage.fx,su_stack,su_nfx),fx_stage.at=MAX(0,su_nfx-1),su_preview();
}
static void su_clear(void) { su_apply(0,0,0); }
static void su_page(int page) {
  su.page=page,su.tab=su.colour=su.stop=ui.edit=0,u_sc[SC_FX].off=0;
}
static int su_close(int ok);
static void su_open(int arg) {
  if(fx_stage.on)su_close(0);
  fi.target=&LY,fi.doc=D.s,fi.tab=tab_index(),fi.frame=D.f,fi.dirty=fi.done=0;
  fi.style=LY.style?*LY.style:ls_default();
  fx_prior=(Layer){.style=LY.style?&fi.style:0,.fx=fi.saved,.nfx=LY.nfx};
  fx_copy(fi.saved,LY.fx,LY.nfx);
  ls_stage.style=LY.style?*LY.style:ls_default();
  int k=LS_N;
  FR(i,LS_N)if(ls_stage.style.e[i].on)k=i;
  if(arg>0 && arg<=LS_N)k=arg-1,ls_stage.style.e[k].on=1,ls_stage.style.mute=0;
  fx_stage.on=1,fx_stage.at=MAX(0,LY.nfx-1),fx_stage.rev=D.rev;
  fx_stage.n=LY.nfx,fx_copy(fx_stage.fx,LY.fx,LY.nfx);
  su_page(k),fi.dv[0]=1,fi.dv[3]=fi.dv[7]=0,fi.fk=F_HUE;
  if(arg>0)su_preview();
}
static int su_publish(void) {
  if(fi_bound()) {
    const char *why=u_missing();
    if(why)return toast(why),0;
    int changed=fx_stage.n && (fx_stage.n!=LY.nfx || memcmp(fx_stage.fx,LY.fx,fx_stage.n*sizeof(Adjust)));
    if(!su_apply(&ls_stage.style,fx_stage.fx,fx_stage.n))return su_preview(),0;
    if(changed) {
      Adjust *a=fx_stage.fx+fx_stage.at;
      fx_unref(uf_last.asset),uf_last=*a,uf_last.mask=0,fx_ref(a->asset);
      u_flast=a->kind,fg_remember(a->kind);
      if(fi.dlg==DLG_FILT && a->kind==fi.fk) {
        u_fhist[fi.fk].set=1,memcpy(u_fhist[fi.fk].v,fi.fv,sizeof fi.fv),uf_save(fi.fk);
      }
    }
  }
  fx_stage.rev=D.rev,fi.dirty=0,ls_stage.layer=fx_stage.layer=0;
  return 1;
}
static int su_close(int ok) {
  if(!fx_stage.on)return 1;
  if(ok && !su_publish())return 0;
  if(uf.browse)fg_free();
  if(fx_compare || fx_stage.layer)r_damage(CANVAS);
  fx_release(fi.saved,fx_prior.nfx),fx_prior=(Layer){0};
  fx_compare=ls_stage.layer=fx_stage.layer=fi.target=0,fi.dirty=fi.done=fx_stage.failed=0;
  fx_release(fx_stage.fx,fx_stage.n),fx_stage.n=fx_stage.on=fx_brush.on=0;
  return 1;
}
static void su_byte(R *r,const char *name,u8 *v,int lo,int hi,const char *fmt) {
  int x=*v;
  if(u_slidei(u_row(r),name,&x,lo,hi,fmt))*v=x;
}
static void su_op(R *r,const char *name,u8 *v) {
  float x=*v/2.55f;
  if(u_slide(u_row(r),name,&x,0,100,"%.0f%%",1))*v=(int)(x*2.55f+.5f);
}
static void su_pick(R *r,const char *name,u8 *v,const char *const *list,int n) {
  int i=u_combo(u_row(r),name,list,n,*v);
  if(i>=0)*v=i;
}
#define SU_PICK(name,v,list) su_pick(r,name,&(v),list,LEN(list))
static void su_blend(R *r,const char *name,u8 *v) {
  R q=u_row(r);
  u_text(u_cut(&q,'l',ui.big?96:70),name,0,TXT);
  int i=u_groupcombo(q,u_blends,u_mixgroups,B_PASS,*v);
  if(i>=0)*v=i;
}
static void su_colour(R *r,const char *name,u32 *c,int id) { u_inkfield(r,name,c,id,&su.colour); }
static void su_gradient(R *r,LayerEffect *e) {
  Paint p=e->ink;
  p.kind=P_LINEAR,p.c[0]=e->color,p.c[1]=e->color2;
  Paint orig=p;
  R q=u_cut(r,'t',ui.big?47:31);
  if(u_tip(u_btn(u_cut(&q,'r',ui.big?40:30),I_LGRAD,0,0),"Use the current gradient or foreground and fill colours")&W_CLICK) {
    if(A.fill.kind>=P_LINEAR)p=A.fill;
    else p=(Paint){P_LINEAR,{A.col[0],A.col[1]}};
    p.kind=P_LINEAR,su.stop=0;
  }
  int d=DP(ui.big?9:6);
  q.x0+=d,q.x1-=d+DP(4);
  R bar=q;bar.y1-=d*2;
  int w=MAX(1,q.x1-q.x0),at=CL((int)((ui.x-q.x0)*255/w),1,254);
  int f=u_tip(u_wid((R){q.x0-d,q.y0,q.x1+d,q.y1}),"Click to add a stop. Drag to move or right-click for options");
  static const char *const actions[]={"Use foreground","Use fill colour","Restore opacity","Remove stop"};
  if((f&(W_DOWN|W_RIGHT)) || (ui.big && (f&W_CLICK) && !ui.own)) {
    int best=w+1,hit=0;
    FR(i,p.n+2) {
      int x=i==0?0:i>p.n?255:p.at[i-1],dist=abs(at-x)*w/255;
      if(dist<best)best=dist,hit=i;
    }
    if(best<d*2 || (f&W_RIGHT))su.stop=hit;
    if(f&W_DOWN)su.drag=best<d*2 || !ui.big,ui.own=!ui.big;
    if(f&W_RIGHT)u_popup(ui.id,q,actions,su.stop && su.stop<=p.n?4:3,-1);
    else if(best>=d*2 && p.n<PX && (!ui.big || (f&W_CLICK))) {
      p.g=ID;
      u32 c=paint_at(&p,ID,at/255.f,0);
      int i=p.n++;
      while(i && p.at[i-1]>at)p.at[i]=p.at[i-1],p.cx[i]=p.cx[i-1],i--;
      p.at[i]=at,p.cx[i]=c,su.stop=i+1;
    }
  }
  PICKS(actions,I_FILLFG,I_FILLBG,I_RESET,I_TRASH);
  int action=u_picked(ui.id);
  if(action>=0 && action<2)*u_stop(&p,su.stop)=A.col[action];
  if(action==2)*u_stop(&p,su.stop)|=0xff000000;
  int j=su.stop-1;
  if((f&W_DRAG) && su.drag && fabsf(ui.x-ui.px)>DP(3))ui.own=1;
  if((((f&W_DRAG) && ui.own)||action==3) && j>=0 && j<p.n) {
    if(action==3 || ui.y<q.y0-DP(20)||ui.y>q.y1+DP(20)) {
      for(int i=j;i<p.n-1;i++)p.at[i]=p.at[i+1],p.cx[i]=p.cx[i+1];
      p.n--,su.stop=0;
    } else p.at[j]=CL(at,j?p.at[j-1]:1,j+1<p.n?p.at[j+1]:254);
  }
  u_miniink(bar,&p);
  FR(i,p.n+2) {
    int x=q.x0+(i==0?0:i>p.n?w:p.at[i-1]*w/255);
    u_chip((R){x-d,bar.y1,x+d,q.y1},*u_stop(&p,i),i==su.stop);
  }
  u_cut(r,'t',3);
  u32 *stop=u_stop(&p,su.stop);
  su_colour(r,u_f("Stop %d",su.stop+1),stop,1);
  u8 opacity=*stop>>24;
  su_op(r,"Stop alpha",&opacity);
  *stop=(*stop&0xffffff)|((u32)opacity<<24);
  if(su.stop>0 && su.stop<=p.n) {
    int i=su.stop-1;
    su_byte(r,"Location",p.at+i,i?p.at[i-1]:1,i+1<p.n?p.at[i+1]:254,"%.0f");
  }
  if(ui.mode==M_ACT && memcmp(&orig,&p,sizeof p))
    e->ink=p,e->color=p.c[0],e->color2=p.c[1];
}
static void su_capture(void) {
  R box=D.sel?r_maskbox(D.sel):CANVAS;
  if(empty(box))return;
  const u32 *p=composite();if(!p)return;
  FR(y,16)FR(x,16) {
    int a=box.x0+(box.x1-box.x0)*(2*x+1)/32,b=box.y0+(box.y1-box.y0)*(2*y+1)/32;
    u32 c=p[b*D.w+a];
    ls_stage.style.tile[y*16+x]=(CH(c,0)*54+CH(c,1)*183+CH(c,2)*19)>>8;
  }
}
static void su_pattern(R *r,LayerEffect *e,int bevel) {
  static const char *const patterns[]={"None","Checker","Dots","Stripes","Weave","Noise","Diamonds","Bricks","Custom"};
  int n=u_combo(u_row(r),bevel?"Texture":"Pattern",patterns+!bevel,LEN(patterns)-!bevel,e->pattern-!bevel);
  if(n>=0)e->pattern=n+!bevel;
  if(e->pattern==8) {
    R q=u_row(r);
    R t=u_cut(&q,'l',ui.big?56:44);
    if(u_show(t,u_hash(ls_stage.style.tile,256)))FR(y,16)FR(x,16) {
      int a=ls_stage.style.tile[16*y+x];
      R z=u_col(t,x,16,0);
      z.y0=t.y0+(t.y1-t.y0)*y/16,z.y1=t.y0+(t.y1-t.y0)*(y+1)/16;
      u_rawfill(z,0,RGBA(a,a,a,255),RGBA(a,a,a,255));
    }
    u_cut(&q,'l',5);
    if(u_tip(u_btn(q,-1,D.sel?"Capture selection":"Capture canvas",0),"Sample the visible image as a shared 16 x 16 texture")&W_CLICK)su_capture();
  }
  if(!e->pattern && bevel)return;
  u_slide(u_row(r),"Scale",&e->scale,1,1000,"%.0f%%",2);
  if(bevel)su_byte(r,"Depth",&e->texture,0,100,"%.0f%%");
  else su_colour(r,"Dark",&e->color,1),su_colour(r,"Light",&e->color2,2);
}
static void su_angle(R *r,LayerEffect *e) { u_slide(u_row(r),"Angle",&e->angle,-180,180,"%.0f deg",1); }
static void su_size(R *r,LayerEffect *e) { u_slide(u_row(r),"Size",&e->size,0,250,"%.1f px",2); }
static void su_contour(R *r,LayerEffect *e) {
  static const char *const contours[]={"Linear","Cone","Ring","Cove","Gaussian","Steps"};
  SU_PICK("Contour",e->contour,contours);
}
static void su_tabs(R *r,const char *const *names,int n) {
  int i=u_tabs(u_cut(r,'t',ui.big?36:23),names,n,su.tab);
  if(i!=su.tab)su.tab=i,su.colour=ui.edit=0,u_sc[SC_FX].off=0;
  u_cut(r,'t',5);
}
static void su_bevel(R *r,LayerEffect *e) {
  static const char *const types[]={"Inner bevel","Outer bevel","Emboss","Pillow emboss","Stroke emboss"};
  static const char *const techniques[]={"Smooth","Chisel hard","Chisel soft"};
  static const char *const tabs[]={"Structure","Lighting","Texture"};
  su_tabs(r,tabs,3);
  if(su.tab==2)su_pattern(r,e,1);
  else if(su.tab==1) {
    su_angle(r,e);
    u_slide(u_row(r),"Altitude",&e->altitude,0,90,"%.0f deg",1);
    su_contour(r,e);
    su_blend(r,"Highlight",&e->mode),su_op(r,"Opacity",&e->op),su_colour(r,"Colour",&e->color,1);
    su_blend(r,"Shadow",&e->mode2),su_op(r,"Opacity",&e->op2),su_colour(r,"Colour",&e->color2,2);
  } else {
    SU_PICK("Style",e->type,types);
    SU_PICK("Technique",e->technique,techniques);
    u_slide(u_row(r),"Depth",&e->depth,1,1000,"%.0f%%",2);
    su_size(r,e),su_byte(r,"Soften",&e->soften,0,16,"%.0f px");
    if(u_check(u_row(r),"Reverse direction",e->reverse))e->reverse^=1;
  }
}
static int su_hasgradient(int k,const LayerEffect *e) {
  return k==LS_GRADIENT || ((k==LS_STROKE || k==LS_INNER || k==LS_OUTER) && e->paint==1);
}
static void su_effect(R *r,int k,LayerEffect *e) {
  static const char *const pos[]={"Outside","Inside","Centre"},*const paint[]={"Colour","Gradient","Pattern"};
  static const char *const shapes[]={"Linear","Radial","Angle","Reflected","Diamond","Shape burst"};
  static const char *const source[]={"Edge","Centre"},*const methods[]={"Softer","Precise"};
  int glow=k==LS_INNER||k==LS_OUTER,shadow=k==LS_DROP||k==LS_SHADOW;
  if(k==LS_BEVEL)return su_bevel(r,e);
  if(k==LS_STROKE)su_size(r,e),SU_PICK("Position",e->type,pos);
  su_blend(r,"Blend",&e->mode),su_op(r,"Opacity",&e->op);
  if(k==LS_STROKE||glow)su_pick(r,"Fill",&e->paint,paint,glow?2:3);
  if(k==LS_PATTERN || (k==LS_STROKE && e->paint==2)) {
    su_pattern(r,e,0),su_angle(r,e);
    return;
  }
  if(su_hasgradient(k,e)) {
    su_gradient(r,e);
    if(!glow) {
      u8 *v=k==LS_STROKE?&e->shape:&e->type;
      su_pick(r,"Style",v,shapes,5+(k==LS_STROKE));
      su_angle(r,e),u_slide(u_row(r),"Scale",&e->scale,1,1000,"%.0f%%",2);
    }
    if(u_check(u_row(r),"Reverse gradient",e->reverse))e->reverse^=1;
  } else su_colour(r,"Colour",&e->color,1);
  if(glow) {
    SU_PICK("Technique",e->technique,methods);
    if(k==LS_INNER)SU_PICK("Source",e->type,source);
  }
  if(shadow||k==LS_SATIN)su_angle(r,e),u_slide(u_row(r),"Distance",&e->distance,0,250,"%.1f px",2);
  if(shadow||glow)su_byte(r,k==LS_INNER||k==LS_SHADOW?"Choke":"Spread",&e->spread,0,100,"%.0f%%");
  if(glow||shadow||k==LS_SATIN)su_size(r,e),su_contour(r,e);
  if(glow)su_byte(r,"Range",&e->range,1,100,"%.0f%%");
  if(glow||shadow)su_byte(r,"Noise",&e->noise,0,100,"%.0f%%");
  if(k==LS_SATIN && u_check(u_row(r),"Invert",e->reverse))e->reverse^=1;
}
static void su_range(R *r,const char *title,u8 *lo,u8 *hi) {
  R q=u_row(r);
  u_text(u_cut(&q,'l',ui.big?96:70),title,0,TXT);
  u_ramp(u_in(q,DP(4)),(u32[]){HX(0),~0u},2);
  su_byte(r,"Black",lo,0,*hi,"%.0f"),su_byte(r,"White",hi,*lo,255,"%.0f");
}
static const int su_icons[]={I_F_SHADOW,I_F_BLOOM,I_LGRAIN,I_LGRAD,I_LCOLOR,I_SHADES,I_F_RADIAL,I_F_VIGNETTE,I_F_EMBOSS,I_F_STROKE,I_SLIDERS,I_LGRAD};
static void su_overview(R *r,LayerStyle *s) {
  static const char *const channel[]={"Grey","Red","Green","Blue"};
  su_op(r,"Fill opacity",&s->fill);
  if(su.tab) {
    SU_PICK("Channel",s->channel,channel);
    su_range(r,"This layer",&s->lo,&s->hi);
    su_range(r,"Underlying",&s->under_lo,&s->under_hi);
    su_byte(r,"Feather",&s->feather,0,255,"%.0f");
    return;
  }
  static const int order[]={LS_BEVEL,LS_STROKE,LS_SHADOW,LS_INNER,LS_SATIN,LS_COLOR,LS_GRADIENT,LS_PATTERN,LS_OUTER,LS_DROP};
  FR(i,LS_N) {
    int k=order[i];
    R q=u_row(r);
    LayerEffect *e=s->e+k;
    if(u_check(u_cut(&q,'l',ui.big?40:24),"",e->on))e->on^=1,s->mute=0;
    if(ui.hot==ui.id)u_tip(W_HOT,u_f("Toggle %s",su_names[k]));
    int f=u_tip(u_cell(q,e->on),u_f("Edit %s    Right-click for options",su_names[k]));
    static const char *const choices[]={"Edit effect","Toggle effect","Reset effect","Show only this effect"};
    if(f&W_RIGHT)u_popup(ui.id,q,choices,LEN(choices),-1);
    PICKS(choices,I_SLIDERS,I_EYE,I_RESET,I_LAYERS);
    int pick=u_picked(ui.id);
    if(pick==1)e->on^=1,s->mute=0;
    if(pick==2)*e=ls_default().e[k];
    if(pick==3) {
      FR(j,LS_N)s->e[j].on=j==k;
      s->mute=0;
    }
    u_icon(u_cut(&q,'l',ui.big?40:26),su_icons[k],0);
    u_iconx(u_cut(&q,'r',21),I_RIGHT,HX(DIM),0);
    if(e->on)u_text(u_cut(&q,'r',ui.big?47:44),u_f("%.0f%%  ",e->op/2.55f),2,DIM);
    u_text(q,su_names[k],0,TXT);
    if((f&W_CLICK)||pick==0)su_page(k),e->on=1,s->mute=0;
  }
}
#undef SU_PICK
static void su_preset(int n) {
  LayerStyle s=ls_default();LayerEffect *e=s.e;
  int k=LS_N;
  if(n==1||n==2) {
    k=LS_GRADIENT,e[k].on=e[LS_BEVEL].on=e[LS_DROP].on=1;
    e[k].color=HX(n==1?0x1b70b4:0x985317),e[k].color2=HX(n==1?0xe0fbff:0xffec92);
    e[k].ink=(Paint){.kind=P_LINEAR,.n=2,.at={123,132},.cx={HX(n==1?0x429adb:0xf6b433),HX(n==1?0xa7deff:0xfff4b5)}};
    e[LS_BEVEL].size=4,e[LS_BEVEL].op2=92,e[LS_DROP].distance=3,e[LS_DROP].op=94;
  }
  if(n==3) {
    k=LS_OUTER,e[k].on=e[LS_STROKE].on=e[LS_INNER].on=1;
    e[k].color=HX(0x00d9ff),e[k].op=255,e[k].size=24,e[k].spread=12;
    e[LS_INNER].color=HX(0x5cedff),e[LS_STROKE].color=~0u,e[LS_STROKE].size=2;
  }
  if(n==4) {
    k=LS_STROKE,e[k].on=e[LS_DROP].on=1,e[k].color=~0u,e[k].size=6;
    e[LS_DROP].op=106,e[LS_DROP].distance=8,e[LS_DROP].size=10;
  }
  if(n==5)k=LS_BEVEL,e[k].on=e[LS_SHADOW].on=1,e[k].reverse=1,e[k].size=4,e[LS_SHADOW].op=110;
  if(n==6)k=LS_PATTERN,e[k].on=1,e[k].pattern=2,e[k].mode=B_MULTIPLY,e[k].op=162;
  ls_stage.style=s,su_page(k);
}
static void su_panel(R c) {
  static const char *const presets[]={"Presets","Aero glass","Polished gold","Neon ice","Sticker","Letterpress","Halftone"};
  LayerStyle *s=&ls_stage.style,before=*s;
  R q=u_row(&c);
  float w=ui.big?39:26;
  int n,k;
  int compact=(ui.big && c.y1-c.y0<DP(344)) || c.x1-c.x0<DP(ui.big?307:282);
  if(compact) {
    static const char *const more[]={"All effects","Aero glass","Polished gold","Neon ice","Sticker","Letterpress","Halftone","Reset section","Clear effects","Copy style","Paste style"};
    static const char *const groups[]={0,"Presets","Presets","Presets","Presets","Presets","Presets",0,0,0,0};
    R b=u_cut(&q,'r',w);
    if(u_tip(u_btn(b,I_MENU,0,FLAT),"Presets and effect actions")&W_DOWN)
      u_popup(ui.id,b,more,LEN(more)-!su_copied,-1),ui.groups=groups;
    PICKS(more,I_SLIDERS,I_F_BLOOM,I_SHADES,I_F_RADIAL,I_F_STROKE,I_F_EMBOSS,I_F_HALFTONE,I_RESET,I_TRASH,I_DUP,I_PASTE);
    n=u_picked(ui.id);
    if(n==0)su_page(LS_N);
    if(n>0 && n<7)su_preset(n);
    if(n==8)su_preset(0);
    if(n==9)su_copy();
    if(n==10)su_paste(),su_page(LS_N);
  } else {
    if(u_tip(u_btn(u_cut(&q,'r',w),I_TRASH,0,FLAT),"Clear all effects and blending options")&W_CLICK)su_preset(0);
    if(u_tip(u_btn(u_cut(&q,'r',w),I_PASTE,0,su_copied?FLAT:OFF),"Paste layer style")&W_CLICK)su_paste(),su_page(LS_N);
    if(u_tip(u_btn(u_cut(&q,'r',w),I_DUP,0,FLAT),"Copy layer style")&W_CLICK)su_copy();
    if(u_tip(u_btn(u_cut(&q,'r',w),I_SLIDERS,0,FLAT|(su.page==LS_N&&su.tab?ON:0)),"Blend if    Limit visibility by brightness")&W_CLICK)su_page(LS_N),su.tab=1;
    n=u_combo(q,0,presets,LEN(presets),0);
    PICKS(presets,I_LSTYLE,I_F_BLOOM,I_SHADES,I_F_RADIAL,I_F_STROKE,I_F_EMBOSS,I_F_HALFTONE);
    if(n>0)su_preset(n);
    q=u_row(&c);
    n=(u_tip(u_btn(u_cut(&q,'r',w),I_RESET,0,FLAT),"Reset this section")&W_CLICK)?7:-1;
  }
  k=su.page;
  if(n==7) {
    LayerStyle def=ls_default();
    int tab=su.tab;
    if(k<LS_N)def.e[k].on=s->e[k].on,s->e[k]=def.e[k];
    else memcpy(s,&def,offsetof(LayerStyle,e));
    su_page(k),su.tab=tab;
  }
  if(k!=LS_N || su.tab) {
    if(u_tip(u_btn(u_cut(&q,'l',w),I_LEFT,0,FLAT),"Back to all effects")&W_CLICK)su_page(LS_N),k=LS_N;
  } else ui.id++;
  if(u_check(u_cut(&q,'l',ui.big?52:46),"On",k==LS_N?!s->mute:s->e[k].on)) {
    if(k==LS_N)s->mute^=1;
    else s->e[k].on^=1,s->mute=0;
  }
  if(ui.hot==ui.id)u_tip(W_HOT,k==LS_N?"Toggle all layer effects":u_f("Toggle %s",su_names[k]));
  n=u_groupcombo(q,su_names,su_groups,LEN(su_names),k==LS_N?k+su.tab:k);
  if(ui.pop==2 && ui.pl==su_names) {
    u_pic.n=LEN(su_names);
    FR(i,LEN(su_names))u_pic.id[i]=i<LS_N&&s->e[i].on?I_CHECK:su_icons[i];
  }
  if(n>=0) {
    k=MIN(n,LS_N),su_page(k),su.tab=n>LS_N;
    if(k<LS_N)s->e[k].on=1,s->mute=0;
  }
  u_cut(&c,'t',4);
  R old=ui.clip,r=u_scroll(SC_FX,c);
  float row=ui.row;
  int fixed=k==LS_BEVEL?41:k<LS_N && su_hasgradient(k,s->e+k)?50:0;
  int height=(c.y1-c.y0)/ui.k+2-fixed,lines=height/34;
  if(ui.big && lines>0)ui.row=MIN(42,height/lines-2);
  if(k==LS_N)su_overview(&r,s);
  else {
    LayerEffect original=s->e[k];
    su_effect(&r,k,s->e+k);
    if(memcmp(&original,s->e+k,sizeof original))s->e[k].on=1,s->mute=0;
  }
  ui.row=row;
  if(c.y1-r.y0>=DP(ui.big?56:37) && !u_sc[SC_FX].off) {
    static const char *const hints[]={
      "Angle sets the light direction. Distance offsets the shadow.",
      "Spread creates a solid edge before the glow fades.",
      "Use Custom to sample a tile from your artwork.",
      "Add stops on the gradient. Drag away to remove.",
      "Mix a colour or type a hex code.",
      "Adjust the angle and distance to shape the highlights.",
      "Choose Centre to move the glow away from the edges.",
      "Choke hardens the edge of the shadow.",
      "Lighting sets the highlights, shadows and contour.",
      "Position places the stroke inside or outside the edge.",
      "Tick an effect to toggle it. Select its name to edit."
    };
    R h=c;
    h=u_cut(&h,'b',ui.big?48:36);
    u_box(h,2,HX(0xf5fbff),HX(0xe6f2fd),HX(0xbbd1e5));
    h.x0+=DP(8),h.x1-=DP(6);
    int count=su_count();
    u_text(u_cut(&h,'t',ui.big?24:18),u_f("%s    %d effect%s%s",LY.name,count,count==1?"":"s",s->mute?" off":""),0,0x225481);
    const char *hint=k==LS_N&&su.tab?"Set the visible brightness range.":k==LS_GRADIENT&&ui.big?"Tap to add a stop. Hold it for options.":hints[k];
    u_textx(h,hint,0,HX(DIM),MIN(ui.em*.93f,ui.em*(h.x1-h.x0)/u_tw(hint,ui.em)));
  }
  u_scrolled(SC_FX,c,r,old);
  if(ui.mode==M_ACT && memcmp(&before,s,sizeof before))su_preview();
}
