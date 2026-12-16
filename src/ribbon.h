static int rb_room(R r) { return MAX(0,(int)((r.x1-r.x0)/ui.k)); }
static void rb_sep(R *r) {
  R q=u_mid(u_cut(r,'l',11),2,17);
  u_box(q,0,0xbaffffff,0x91ffffff,0),q.x1=q.x0+ui.lw;
  u_box(q,0,HX(0xc3d6e7),HX(0x9bb7d1),0);
}
static R rb_cut(R *r,int w) {
  R q=u_cut(r,'l',w);u_cut(r,'l',ui.big?5:4);
  return q;
}
static int rb_cmd(R q,int c,const char *label) {
  int state=u_state(c);
  int f=u_btn(q,u_cmds[c].icon,label,FLAT|(!state?OFF:state==2?ON:0));
  if(f&W_CLICK)ui.cmd=c+1;
  if(f&W_RIGHT)u_actionmenu(c);
  return u_tip(f,u_f(u_keys[c]?"%s    %s":"%s",u_label(c),u_chord(c)));
}
static int rb_label(const char *s) { return (int)ceilf(u_tw(s,ui.em)/ui.k)+(ui.big?45:32); }
static void rb_actions(R r,const int *a,int n,const char *const *labels,int m) {
  int w=ui.big?42:27,cap=rb_room(r)/w;
  if(!cap)return;
  int count=MIN(n,cap);
  if(ui.big && count<n && count>=5 && m && labels[0] && rb_room(r)-count*w<rb_label(labels[0])-w)count--;
  int more=count<n,pad=rb_room(r)-count*w;
  FR(i,count-more) {
    int extra=i<m && labels[i]?rb_label(labels[i])-w:0;
    if(extra>pad)extra=0;
    rb_cmd(u_cut(&r,'l',w+extra),a[i],extra?labels[i]:0),pad-=extra;
  }
  if(more) {
    R q=u_cut(&r,'l',w);
    if(u_tip(u_btn(q,I_MENU,0,FLAT),"More actions")&(W_DOWN|W_RIGHT))
      u_custom(a[count-1],a+count-1,n-count+1),ui.pr=q;
  }
}
#define RB_ACT(r,list,...) do{const char *l_[]={__VA_ARGS__};rb_actions(r,list,LEN(list),l_,LEN(l_));}while(0)
static void rb_type(R r) {
  int live=F.live==T_TEXT,w=rb_room(r);
  if(live) {
    if(w<82)return;
    if(u_tip(u_btn(rb_cut(&r,w<230?ui.big?43:27:72),I_CHECK,w<230?0:"Done",ON),"Finish text    Ctrl+Enter")&W_CLICK)f_finish();
  }
  w=rb_room(r);
  if(w>=65)u_fontbtn(rb_cut(&r,CL(w-100,65,ui.big?156:133)));
  if(rb_room(r)>=64)u_typeline(rb_cut(&r,MIN(84,rb_room(r))));
  if(rb_room(r)>=(ui.big?136:104))u_typestrip(rb_cut(&r,ui.big?136:104));
  if(rb_room(r)>=(ui.big?114:79) && u_alignbtn(rb_cut(&r,ui.big?114:79)))F.co=0,u_restyle(FS_ALIGN);
  if(live && rb_room(r)>=(ui.big?168:108)) {
    static const int cmds[]={UC_ALL,UC_CUT,UC_COPY,UC_PASTE};
    FR(i,4)rb_cmd(u_cut(&r,'l',ui.big?42:27),cmds[i],0);
  } else if(rb_room(r)>=(ui.big?41:27)) {
    R a=u_cut(&r,'l',ui.big?41:27);
    if(ui.big) {
      if(u_tip(u_btn(a,I_SLIDERS,0,FLAT),"Text settings")&W_CLICK)ui.sheet=SH_BRUSH,ui.o.tab[1]=0;
    } else u_cbtn(a,UC_EFFECTS,FLAT);
  }
}
static void rb_selection(R r) {
  static const int a[]={UC_NONE,UC_REFINE,UC_CROP,UC_XFORM,UC_FILL,UC_INVERT,UC_GROW,UC_SHRINK,UC_COPY,UC_CUT,UC_MSET,UC_DELETE};
  RB_ACT(r,a,"Deselect","Refine","Crop","Transform","Fill","Invert");
}
static void rb_ink(R *r,int fill) {
  static const char *const kinds[]={"None","Solid","Linear gradient","Radial gradient"};
  Paint *p=fill?&A.fill:&A.line;
  const char *title=fill?"Fill":"Line";
  R q=rb_cut(r,ui.big?64:73);
  int f=u_tip(u_btn(q,-1,0,FLAT),u_f("%s    %s    Right-click for colours",title,kinds[CL(p->kind,0,3)])),id=ui.id;
  if(f&W_DOWN) { u_popup(id,q,kinds,4,p->kind); PICS(I_CLOSE,I_LCOLOR,I_LGRAD,I_F_RADIAL); }
  if(f&W_RIGHT)ui.sp=ui.tgt=fill,u_fly(LB_COLOR);
  int k=u_picked(id);
  if(k>=0 && k<4 && k!=p->kind) {
    *p=u_variant(p,k,!fill),F.co=0,ui.sp=fill,ui.tgt=k>P_SOLID?TG_STOP:fill,ui.si=p->n+1;
    u_restyle(fill?FS_FILL:FS_INK);
  }
  if(!ui.big)q.x0+=DP(4),u_text(u_cut(&q,'l',28),title,0,TXT);
  u_iconx(u_cut(&q,'r',ui.big?22:16),I_DOWN,HX(DIM),0);
  q=u_mid(q,ui.big?34:21,ui.big?22:15);
  u_sunk(q,1),q=u_in(q,ui.lw);
  if(p->kind)u_miniink(q,p);
  else u_line((V){q.x0,q.y1},(V){q.x1,q.y0},ui.lw*1.6f,HX(0xd02d22),0,0,0);
}
static void rb_pathmask(R r) {
  if(rb_room(r)>=72)rb_cmd(rb_cut(&r,71),UC_PMEDIT,"Done");
  FR(i,2)if(rb_room(r)>=122) {
    float v=i?LY.pfeather:LY.pdensity;
    R q=rb_cut(&r,122);int f=u_slide(q,0,&v,0,i?250:100,i?"Feather %.1f px":"Density %.0f%%",i?2:1);
    if(f && r_editable()) {
      if(f&W_DOWN)path_setting(i,v);
      else { if(i)LY.pfeather=v;else LY.pdensity=v;dirty_all(); }
    }
  }
  static const int a[]={UC_PMINVERT,UC_PMTOGGLE,UC_PMSELECT,UC_PMRASTER,UC_PMAPPLY,UC_PMDROP};
  RB_ACT(r,a,"Invert","Disable");
}
static void rb_objects(R r,int tool,Shape *s) {
  int n=0;Cel *c=VEC?f_cel():0;
  if(c)FR(i,c->ns)if(c->s[i].sel && ++n==2)break;
  if(n>1) {
    static const int a[]={UC_GROUP,UC_UNION,UC_PUNCH,UC_SECT,UC_PATHXOR,UC_ALEFT,UC_ACENT,UC_ARIGHT,UC_ATOP,UC_AMID,UC_ABOT,UC_DISTH,UC_DISTV,UC_NONE};
    RB_ACT(r,a,"Group","Union","Subtract","Intersect");
    return;
  }
  if(s && s->kind==S_SYM) {
    static const int a[]={UC_BREAK,UC_FRONT,UC_FORW,UC_BACKW,UC_BACK,UC_COPY,UC_EFFECTS,UC_NONE};
    RB_ACT(r,a,"Break apart","To front","Forward","Back","To back");
    return;
  }
  if(tool==T_WIDTH && rb_room(r)>=118) {
    R q=r;R a=rb_cut(&q,MIN(242,rb_room(r)));
    if(u_pointwidth(a,F.i,F.node,1))r=q;
  }
  if(rb_room(r)>=78 && !u_lineonly(tool))rb_ink(&r,1);
  if(rb_room(r)>=78)rb_ink(&r,0);
  if(rb_room(r)>=73) {
    int f=u_slide(rb_cut(&r,MIN(rb_room(r),98)),0,&A.width,0,256,"%.1f px",2);
    if(f&W_DOWN)F.co=0;
    if(f)u_restyle(FS_WIDTH);
    if(ui.hot==ui.id)u_tip(W_HOT,"Line width    Right-click to type");
  }
  if(rb_room(r)>=71)u_linebutton(rb_cut(&r,MIN(rb_room(r),90)),tool);
  if(!s && rb_room(r)>=96) {
    if(tool==T_STAR)u_slidei(rb_cut(&r,95),0,&A.sides,3,24,"Sides %.0f");
    if(tool==T_RECT)u_slide(rb_cut(&r,95),0,&A.radius,0,200,"Corner %.0f",2);
  }
  if(s) {
    static const int a[]={UC_ONCURVE,UC_SMOOTH,UC_STRAIGHT,UC_OUTLINE,UC_PMSET,UC_FRONT,UC_BACK,UC_EFFECTS,UC_NONE};
    RB_ACT(r,a,"Type on curve","Smooth");
  } else if(!VEC && rb_room(r)>=28) {
    static const int a[]={UC_LVEC};
    RB_ACT(r,a,"New vector layer");
  }
}
static void rb_brush(R r,int t) {
  Brush *b=tool_brush(t);
  if(PIXMODE && b->pixel) {
    static const int a[]={UC_PPERF,UC_PWRAP,UC_PINK,UC_PGRID,UC_PPREV,UC_PNEXT,UC_PMAP,UC_PSLICE,UC_PSHEET};
    RB_ACT(r,a,"Pixel perfect","Wrap","Palette","Grid");
    return;
  }
  if(u_sampling(t) && rb_room(r)>=102) {
    if(u_tip(u_btn(rb_cut(&r,99),I_SOURCE,A.source_set?"Resample":"Set source",A.source_set?FLAT:ON),"Choose a source point    Alt+click")&W_CLICK)A.source_set=0;
  }
  if((BP&TB(t)) && rb_room(r)>=105) {
    int n=u_groupcombo(rb_cut(&r,MIN(rb_room(r),114)),u_blends,u_mixgroups,B_PASS,b->mode);
    if(n>=0)b->mode=n;
    if(ui.hot==ui.id)u_tip(W_HOT,"Brush blending mode");
  }
  if(rb_room(r)>=106) {
    u_slidei(rb_cut(&r,MIN(132,rb_room(r))),0,&A.stab,0,15,"Stabiliser %.0f");
    if(ui.hot==ui.id)u_tip(W_HOT,"Smooth the stroke while drawing");
  }
  if(!b->pixel && rb_room(r)>=100) {
    float v=b->hard*100;
    if(u_slide(rb_cut(&r,MIN(111,rb_room(r))),0,&v,0,100,"Edge %.0f%%",1))b->hard=v*.01f;
    if(ui.hot==ui.id)u_tip(W_HOT,"Edge hardness");
  }
  if(rb_room(r)>=28)u_symbtn(rb_cut(&r,27));
  if(rb_room(r)>=74 && u_check(rb_cut(&r,72),"Pixel",b->pixel))b->pixel^=1;
}
static void rb_gradient(R r,Shape *s) {
  Paint *p=s?f_gpaint(s):0;
  int line=p && (p==&s->line)!=(s->kind==S_TEXT);
  Paint *g=line?&A.line:&A.fill;
  if(rb_room(r)>=72) {
    R q=rb_cut(&r,MIN(118,rb_room(r)));
    int hit=u_tip(u_btn(q,-1,0,0),"Choose gradient");
    u_iconx(u_cut(&q,'r',ui.big?24:19),I_DOWN,HX(DIM),0);
    Paint paint=p?*p:u_variant(g,P_LINEAR,0);paint.kind=P_LINEAR;
    u_sunk(u_in(q,DP(3)),1),u_miniink(u_in(q,DP(3)+ui.lw),&paint);
    if(hit&(W_CLICK|W_RIGHT))ui.sp=!line,u_fly(LB_GRAD);
  }
  if(rb_room(r)>=92) {
    static const char *const names[]={"Linear","Radial"};
    int n=u_combo(rb_cut(&r,93),0,names,2,(p?p:g)->kind==P_RADIAL);
    PICKS(names,I_LGRAD,I_F_RADIAL);
    if(n>=0) {
      *g=u_variant(p?p:g,n?P_RADIAL:P_LINEAR,!line),ui.sp=!line,F.co=0;
      u_restyle(line?FS_INK:FS_FILL);
    }
  }
  int space=rb_room(r),w=rb_label("Reverse");
  if(space>=(ui.big?42:27) && (u_tip(u_btn(rb_cut(&r,MIN(space,w)),I_SWAP,space>=w?"Reverse":0,FLAT),"Reverse gradient colours")&W_CLICK))
    u_reverse(g,p?p:g,line);
  if(p && rb_room(r)>=81 && (u_btn(rb_cut(&r,80),I_FIT,"Fit",FLAT)&W_CLICK) && (s=u_shape(W_DOWN)) && (p=f_gpaint(s)))f_fitpaint(s,p),u_shaped();
}
static void rb_tools(R r) {
  int t=u_choice(A.tool);
  Shape *s=u_selected();
  if(LY.pedit)return rb_pathmask(r);
  if(u_istext(t))return rb_type(r);
  if(s && t!=T_GRAD)return rb_objects(r,t,s);
  if(D.sel)return rb_selection(r);
  if(t==T_STAMP) {
    stamp_quick(u_cut(&r,'l',MIN(rb_room(r),293)));
    if(rb_room(r)>=116)rb_cmd(u_cut(&r,'l',115),UC_LVEC,"Vector layer");
  } else if(t==T_GRAD)rb_gradient(r,s);
  else if(t==T_WAND || (t==T_BUCKET && !VEC)) {
    if(rb_room(r)>=89)u_slidei(rb_cut(&r,MIN(123,rb_room(r))),0,&A.tol,0,255,"Tolerance %.0f");
    if(rb_room(r)>=108 && u_check(rb_cut(&r,105),"Contiguous",A.contig))A.contig^=1;
    if(rb_room(r)>=87 && u_check(rb_cut(&r,84),"All layers",A.alllay))A.alllay^=1;
    if(A.contig && rb_room(r)>=103)u_slidei(rb_cut(&r,102),0,&A.gap,0,20,"Gap %.0f px");
    if(rb_room(r)>=110)u_slide(rb_cut(&r,109),0,&A.feather,0,100,"Feather %.0f px",2);
  } else if(t==T_LASSO||t==T_RECTSEL) {
    if(rb_room(r)>=86)u_pickshape(rb_cut(&r,MIN(125,rb_room(r))),t,0);
    if(rb_room(r)>=108)u_slide(rb_cut(&r,108),0,&A.feather,0,100,"Feather %.0f px",2);
    static const int a[]={UC_ALL,UC_RESELECT,UC_SELLAY};
    RB_ACT(r,a,"Select all","Reselect","Layer opacity");
  } else if(u_stroketool(t))rb_brush(r,t);
  else if(u_lineable(t)||t==T_WIDTH || (VEC && t==T_BUCKET))rb_objects(r,t,0);
  else if(t==T_HAND || t==T_ROTATE || t==T_ZOOM) {
    static const int a[]={UC_Z100,UC_VLEFT,UC_VRIGHT,UC_RULER,UC_SNAP,UC_GRID};
    RB_ACT(r,a,"Actual pixels","Left","Right","Rulers");
  } else if(t==T_PICK) {
    static const int a[]={UC_SWAP,UC_LCOLOR,UC_LGRAD};
    RB_ACT(r,a,"Swap","Swatches","Gradients");
  } else {
    static const int a[]={UC_LDUP,UC_LFLIPH,UC_LFLIPV,UC_MSET,UC_PMNEW,UC_EFFECTS};
    RB_ACT(r,a,"Duplicate","Flip horizontal","Flip vertical");
  }
}
#undef RB_ACT
static void u_quick(R r) {
  int w=rb_room(r),wide=w>=1080;
  u_wid(r),u_glass(r,2);
  r.x0+=DP(4),r.x1-=DP(6),r.y0+=DP(3),r.y1-=DP(3);
  u_workspace(u_cut(&r,'r',w>720?117:99),0),u_cut(&r,'r',4);
  if(w>790)u_cbtn(u_cut(&r,'r',26),UC_LAYOUT,FLAT);
  if(A.devices&(DEV_PEN|DEV_FORCE)||A.taper)u_cbtn(u_cut(&r,'r',26),UC_PEN,FLAT);
  R q=u_cut(&r,'r',wide?85:27);
  if(u_tip(u_btn(q,I_FILM,wide?"Timeline":0,u_istime()?ON:FLAT),u_f("Show or hide animation    %s",u_chord(UC_PTIME)))&W_CLICK)u_timeline();
  r.x1-=DP(5);
  static const int common[]={UC_NEW,UC_OPEN,UC_SAVE,UC_EXPORT,-1,UC_UNDO,UC_REDO,-1,UC_ZOUT,-2,UC_ZIN,UC_ZFIT};
  FR(i,LEN(common)) {
    int c=common[i];
    if(w<825 && (c==UC_EXPORT || c==UC_ZOUT || c==UC_ZIN))continue;
    if(c==-1)rb_sep(&r);
    else if(c!=-2)u_cbtn(u_cut(&r,'l',26),c,FLAT);
    else {
      R a=u_cut(&r,'l',50);int f=u_tip(u_wid(a),u_f("Actual pixels   %s    %s-scroll to zoom",u_chord(UC_Z100),u_apple?"Cmd":"Ctrl"));
      if(f&W_CLICK)u_zoom(1);
      if(f&W_RIGHT)u_actionmenu(UC_Z100);
      u_skin(a,f&W_HOT?1:5),u_text(a,u_f(ui.z<.1f?"%.1f%%":"%.0f%%",ui.z*100),1,TXT);
    }
  }
  if(w>=825) {
    if(!BASIC && wide)u_cbtn(u_cut(&r,'l',26),UC_VLEFT,FLAT);
    int angle=!BASIC && wide;
    int f=u_tip(u_btn(u_cut(&r,'l',angle?58:79),T_ROTATE,angle?u_f("%.0f\302\260",ui.rot*57.29578f):"Upright",ui.rot?0:FLAT),u_f("Reset rotation    %s",u_chord(UC_VZERO)));
    if(f&W_CLICK)ui.cmd=UC_VZERO+1;
    if(f&W_RIGHT)u_actionmenu(UC_VZERO);
    if(angle)u_cbtn(u_cut(&r,'l',26),UC_VRIGHT,FLAT);
  }
  if(w>=700)u_cbtn(u_cut(&r,'l',26),UC_VFLIP,FLAT);
  if(!BASIC && wide)u_cbtn(u_cut(&r,'l',26),UC_SNAP,FLAT),u_cbtn(u_cut(&r,'l',26),UC_GRID,FLAT);
  rb_sep(&r);
  if(F.live==T_TEXT)return rb_type(r);
  if(u_live(r))return;
  if(D.cur && rb_room(r)>88) {
    int f=u_tip(u_btn(rb_cut(&r,MIN(140,rb_room(r))),I_LIB,CS.name,FLAT),u_f("Back to %s",D.s->name));
    if(f&W_CLICK)sym_edit(0);
    rb_sep(&r);
  }
  if(rb_room(r)>=27)rb_tools(r);
}
