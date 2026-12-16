static int rb_room(R r) { return MAX(0,(int)((r.x1-r.x0)/ui.k)); }
static void rb_line(R r) {
  R q=u_mid(r,2,17);
  u_box(q,0,0xbaffffff,0x91ffffff,0),q.x1=q.x0+ui.lw;
  u_box(q,0,HX(0xc3d6e7),HX(0x9bb7d1),0);
}
static void rb_sep(R *r) { rb_line(u_cut(r,'l',11)); }
static R rb_cut(R *r,int w) {
  R q=u_cut(r,'l',w);u_cut(r,'l',ui.big?5:4);
  return q;
}
static int rb_cmd(R q,int c,const char *label) {
  int state=u_state(c);
  int f=u_btn(q,u_cmds[c].icon,label,FLAT|(!state?OFF:state==2?ON:0));
  if(f&W_CLICK)ui.cmd=c+1;
  return u_tip(f,u_f(u_keys[c]?"%s    %s":"%s",u_label(c),u_chord(c)));
}
static int rb_label(const char *s) { return (int)ceilf(u_tw(s,ui.em)/ui.k)+(ui.big?45:32); }
static int rb_split(int c) {
  switch(c) {
    case UC_CROP:case UC_FILL:case UC_COPY:case UC_DELETE:case UC_FRONT:
    case UC_ALEFT:case UC_ATOP:case UC_DISTH:case UC_PATHJOIN:case UC_PMSET:
    case UC_PPREV:case UC_PSLICE:case UC_PMRASTER:case UC_RULER:case UC_ALL:
    case UC_SMOOTH:case UC_OUTLINE:case UC_PMNEW:return 1;
  }
  return 0;
}
static void rb_menu(R q,int c,const int *a,int n) {
  u_custom(c,a,n),ui.pr=q,u_cx.ribbon=1;
}
static int rb_unit(R r) { return DP(ui.big?(rb_room(r)<126?38:42):27); }
static void rb_actions(R r,const int *a,int n,const char *const *labels,int m) {
  int room=r.x1-r.x0,w=rb_unit(r);
  int count=MIN(n,room/w);
  if(count<1)return;
  int more=count<n,pad=room-count*w,groups=0;
  count-=more;
  for(int i=1;i<count;i++)groups+=rb_split(a[i]);
  int first=m?DP(rb_label(labels[0]))-w:0;
  int gap=groups?MIN(DP(11),(pad-(pad>=first+groups*DP(4)?first:0))/groups):0;
  pad-=gap*groups;
  FR(i,count) {
    if(i && rb_split(a[i])) {
      R g=r;g.x1=r.x0+=gap;
      rb_line(g);
    }
    const char *name=i<m?labels[i]:u_label(a[i]);
    int extra=pad?DP(rb_label(name))-w:0;
    if(extra>pad)extra=pad=0;
    R q=r;q.x1=r.x0+=w+extra;
    if(rb_cmd(q,a[i],extra?name:0)&W_RIGHT)rb_menu(q,a[i],a,n);
    pad-=extra;
  }
  if(more) {
    r.x1=r.x0+w;
    int f=u_tip(u_btn(r,I_MENU,0,FLAT),ui.big?"More actions":"More actions    Right-click for all");
    if(f&W_DOWN)rb_menu(r,a[count],a+count,n-count);
    if(f&W_RIGHT)rb_menu(r,a[0],a,n);
  }
}
#define RB_ACT(r,list,...) do{const char *l_[]={__VA_ARGS__};rb_actions(r,list,LEN(list),l_,LEN(l_));}while(0)
static int rb_back(R *r) {
  const char *name=CS.name,*label=u_f("Exit %s",name);
  int room=rb_room(*r)-240;
  if(rb_label(label)>MIN(160,room))label="Exit";
  if(rb_label(label)>room)label=0;
  R q=rb_cut(r,label?rb_label(label):ui.big?42:27);
  if(ui.big)q=u_in(q,DP(3));
  if(u_tip(u_btn(q,I_LIB,label,FLAT),u_f("Leave %s and return to %s",name,D.s->name))&(W_CLICK|W_RIGHT)) {
    sym_edit(0);return 1;
  }
  return 0;
}
static void rb_settings(R q,int id,const char *tip) {
  if(u_tip(u_btn(q,id==DK_OPTIONS?I_SLIDERS:I_PROPS,0,FLAT),tip)&(W_CLICK|W_RIGHT)) {
    if(id==DK_OPTIONS)u_sc[4].off=u_sc[33].off=0;else u_sc[5].off=0;
    dk_focus(id);
  }
}
static void rb_multi(R r,int paths) {
  static const int all[]={UC_GROUP,UC_ALEFT,UC_ACENT,UC_ARIGHT,UC_ATOP,UC_AMID,UC_ABOT,UC_DISTH,UC_DISTV,UC_FRONT,UC_BACK,UC_SYM,UC_COPY,UC_CUT,UC_PASTE,UC_DELETE,UC_NONE};
  static const int shapes[]={UC_GROUP,UC_UNION,UC_PUNCH,UC_SECT,UC_PATHXOR,UC_ALEFT,UC_ACENT,UC_ARIGHT,UC_ATOP,UC_AMID,UC_ABOT,UC_DISTH,UC_DISTV,UC_PATHJOIN,UC_PATHCOMPOUND,UC_PMSET,UC_LINEDLG,UC_FRONT,UC_BACK,UC_COPY,UC_CUT,UC_PASTE,UC_DELETE,UC_NONE};
  if(paths)RB_ACT(r,shapes,"Group","Union","Subtract","Intersect","Exclude","Left","Centre","Right","Top","Middle","Bottom");
  else RB_ACT(r,all,"Group","Left","Centre","Right","Top","Middle","Bottom");
}
static void rb_text(R r,Shape *s,int multi) {
  int live=F.live==T_TEXT,button=ui.big?(rb_room(r)<350?38:42):27;
  static const int edit[]={UC_COPY,UC_CUT,UC_PASTE,UC_ALL};
  static const int text[]={UC_FRONT,UC_BACK,UC_COPY,UC_CUT,UC_PASTE,UC_SYM,UC_BREAK,UC_EFFECTS,UC_DELETE,UC_NONE};
  if((live || (s&&!multi)) && rb_room(r)>=button*3) {
    const char *label=rb_room(r)>=(ui.big?425:335)?live?"Done":"Edit":0;
    R q=rb_cut(&r,label?rb_label(label):button);
    int hit=u_tip(u_btn(q,live?I_CHECK:T_TEXT,label,live?ON:FLAT),live?"Finish text    Ctrl+Enter":"Edit text on the canvas");
    if(hit&W_CLICK) { if(live)f_finish();else u_textedit(s);return; }
    if(hit&W_RIGHT) { if(live)rb_menu(q,UC_ALL,edit,LEN(edit));else rb_menu(q,UC_COPY,text,LEN(text)); }
  }
  int reserve=button+((live || s)?button:0);
  if(live && rb_room(r)>=button*4+42)reserve=button*4;
  int room=rb_room(r)-reserve;
  if(room>=42) {
    int n=font_index(A.font);
    const char *name=n||!A.font?font_names[n]:"Missing font";
    int w=(int)ceilf(u_tw(name,ui.em)/ui.k)+(ui.big?40:31);
    if(MAX(w,82)<=MIN(165,room-82))u_fontbtn(rb_cut(&r,MAX(w,82)));
    else if(u_tip(u_btn(rb_cut(&r,37),-1,"Font",0),u_f("%s    Choose font",name))&(W_CLICK|W_RIGHT))u_dialog(DLG_FONTS,0);
  }
  if(rb_room(r)-reserve>=73)u_typeline(rb_cut(&r,MIN(84,rb_room(r)-reserve-5)));
  if(rb_room(r)-reserve>=(ui.big?149:109))u_typestrip(rb_cut(&r,ui.big?144:104));
  if(rb_room(r)-reserve>=(ui.big?119:84) && u_alignbtn(rb_cut(&r,ui.big?114:79)))F.co=0,u_restyle(FS_ALIGN);
  if(rb_room(r)+2>=reserve)rb_settings(u_cut(&r,'l',button),DK_OPTIONS,"Text settings");
  if(live)RB_ACT(r,edit,"Copy","Cut","Paste","Select all");
  else if(multi)rb_multi(r,0);
  else if(s)RB_ACT(r,text,"To front","To back","Copy","Cut","Paste");
}
static void rb_type(R r) { rb_text(r,0,0); }
static void rb_selection(R r) {
  static const int a[]={UC_NONE,UC_REFINE,UC_INVERT,UC_GROW,UC_SHRINK,UC_CROP,UC_XFORM,UC_FILL,UC_MSET,UC_COPY,UC_CUT,UC_DELETE};
  if(r.x1-r.x0<LEN(a)*rb_unit(r)) {
    static const int small[]={UC_NONE,UC_INVERT,UC_CROP,UC_XFORM,UC_FILL,UC_COPY,UC_CUT,UC_DELETE,UC_REFINE,UC_GROW,UC_SHRINK,UC_MSET};
    RB_ACT(r,small,"Deselect");
    return;
  }
  RB_ACT(r,a,"Deselect","Refine","Invert","Expand","Contract","Crop","Transform","Fill","Mask","Copy","Cut","Delete");
}
static void rb_ink(R *r,int fill) {
  static const char *const kinds[]={"None","Solid","Linear gradient","Radial gradient"};
  Paint *p=fill?&A.fill:&A.line;
  const char *title=fill?"Fill":"Line";
  R q=rb_cut(r,ui.big?51:73);
  int f=u_tip(u_btn(q,-1,0,FLAT),u_f("%s    %s    Right-click for colours",title,kinds[CL(p->kind,0,3)])),id=ui.id;
  if(f&(ui.big?W_CLICK:W_DOWN)) { u_popup(id,q,kinds,4,p->kind); PICS(I_CLOSE,I_LCOLOR,I_LGRAD,I_F_RADIAL); }
  if(f&W_RIGHT)ui.sp=ui.tgt=fill,u_fly(LB_COLOR);
  int k=u_picked(id);
  if(k>=0 && k<4 && k!=p->kind) {
    *p=u_variant(p,k,!fill),F.co=0,ui.sp=fill,ui.tgt=k>P_SOLID?TG_STOP:fill,ui.si=p->n+1;
    u_restyle(fill?FS_FILL:FS_INK);
  }
  if(!ui.big)q.x0+=DP(4),u_text(u_cut(&q,'l',28),title,0,TXT);
  u_iconx(u_cut(&q,'r',ui.big?20:16),I_DOWN,HX(DIM),0);
  q=u_mid(q,ui.big?28:21,ui.big?22:15);
  u_sunk(q,1),q=u_in(q,ui.lw);
  if(p->kind) {
    u_miniink(q,p);
    if(ui.big && !fill)u_box(u_in(q,DP(5)),0,~0u,~0u,HX(0x799cbd));
  }
  else u_line((V){q.x0,q.y1},(V){q.x1,q.y0},ui.lw*1.6f,HX(0xd02d22),0,0,0);
}
static void rb_pathmask(R r) {
  int keep=ui.big?38:27,w=rb_label("Done");
  int label=rb_room(r)>=keep+w+224;
  if(rb_room(r)>=keep*2+5 && (rb_cmd(rb_cut(&r,label?w:keep),UC_PMEDIT,label?"Done":0)&W_RIGHT))u_actionmenu(UC_PMEDIT);
  int width=MIN(122,(rb_room(r)-keep)/2-5);
  FR(i,2)if(width>=70) {
    float v=i?LY.pfeather:LY.pdensity;
    const char *fmt=i?(width>=119?"Feather %.1f px":width>=101?"Feather %.1f":"%.1f px"):(width>=103?"Density %.0f%%":"%.0f%%");
    int f=u_slide(rb_cut(&r,width),0,&v,0,i?250:100,fmt,i?2:1);
    if(ui.hot==ui.id)u_tip(W_HOT,i?"Mask feather":"Mask density");
    if(f && r_editable()) {
      if(f&W_DOWN)path_setting(i,v);
      else { if(i)LY.pfeather=v;else LY.pdensity=v;dirty_all(); }
    }
  }
  static const int a[]={UC_PMINVERT,UC_PMTOGGLE,UC_PMSELECT,UC_PMRASTER,UC_PMAPPLY,UC_PMDROP};
  RB_ACT(r,a,"Invert","Disable","Select","Pixel mask","Apply","Remove");
}
static void rb_objects(R r,int tool,Shape *s) {
  int n=0,kind=s?s->kind:-1,button=ui.big?38:27;
  Cel *c=s?f_cel():0;
  if(c)FR(i,c->ns)if(c->s[i].sel) {
    n++;
    if(c->s[i].kind!=kind){kind=-1;break;}
  }
  if(ui.big && s && (tool==T_ARROW || tool==T_SUBSEL)) {
    int sub=tool==T_SUBSEL;
    if(u_tip(u_btn(u_cut(&r,'l',48),-1,"Multi",ui.vmod&MOD_SHIFT?ON:0),"Add objects to the selection")&W_CLICK)ui.vmod^=MOD_SHIFT;
    if(rb_room(r)>=160 && u_tip(u_btn(u_cut(&r,'l',button),sub?I_BREAK:I_DUP,0,ui.vmod&MOD_ALT?ON:0),sub?"Split handles":"Drag a copy")&W_CLICK)ui.vmod^=MOD_ALT;
    if((sub || kind==S_PATH) && rb_room(r)>=162 && u_tip(u_btn(u_cut(&r,'l',button),sub?T_ARROW:T_SUBSEL,0,FLAT),sub?"Move objects":"Edit nodes")&W_CLICK)u_tool(sub?T_ARROW:T_SUBSEL);
    u_cut(&r,'l',2);
  }
  if(kind==S_TEXT)return rb_text(r,s,n>1);
  if(tool==T_TEXT && n<2)return rb_type(r);
  if(n>1)return rb_multi(r,kind==S_PATH);
  if(kind==S_SYM) {
    static const int a[]={UC_BREAK,UC_FRONT,UC_FORW,UC_BACKW,UC_BACK,UC_COPY,UC_CUT,UC_PASTE,UC_EFFECTS,UC_DELETE,UC_NONE};
    if(rb_room(r)>=2*button+5) {
      int label=rb_room(r)>=208;
      R q=rb_cut(&r,label?rb_label("Edit"):button);
      int f=u_tip(u_btn(q,I_LIB,label?"Edit":0,0),"Edit symbol contents");
      if(f&W_CLICK)return sym_edit(s->sym);
      if(f&W_RIGHT)rb_menu(q,UC_BREAK,a,LEN(a));
    }
    if(rb_room(r)>=2*button)rb_settings(u_cut(&r,'l',button),DK_PROPS,"Symbol properties");
    RB_ACT(r,a,"Break apart","To front","Forward","Back","To back");
    return;
  }
  int keep=s?button:0,ink=ui.big?56:77,closed=s&&s->closed;
  if(tool==T_WIDTH && rb_room(r)>=118+keep) {
    R q=r;R a=rb_cut(&q,MIN(242,rb_room(r)-keep-5));
    if(u_pointwidth(a,F.i,F.node,1))r=q;
  }
  if(rb_room(r)>=2*ink+keep && !u_lineonly(tool))rb_ink(&r,1);
  if(rb_room(r)>=ink+keep)rb_ink(&r,0);
  if(rb_room(r)>=94+keep) {
    int f=u_slide(rb_cut(&r,MIN(rb_room(r)-keep-5,98)),0,&A.width,0,256,"%.1f px",2);
    if(f&W_DOWN)F.co=0;
    if(f)u_restyle(FS_WIDTH);
    if(ui.hot==ui.id)u_tip(W_HOT,"Line width    Right-click to type");
  }
  int preview=rb_room(r)>=76+keep;
  if(preview)u_linebutton(rb_cut(&r,MIN(rb_room(r)-keep-5,90)),tool);
  if(!s && rb_room(r)>=96) {
    if(tool==T_STAR)u_slidei(rb_cut(&r,95),0,&A.sides,3,24,"Sides %.0f");
    if(tool==T_RECT)u_slide(rb_cut(&r,95),0,&A.radius,0,200,"Corner %.0f",2);
  }
  if(s) {
    int a[]={UC_LINEDLG,UC_ONCURVE,UC_SMOOTH,UC_STRAIGHT,UC_OUTLINE,closed?UC_PATHOPEN:UC_PATHCLOSE,UC_PATHREVERSE,UC_PATHSEPARATE,UC_PMSET,UC_FRONT,UC_BACK,UC_SYM,UC_COPY,UC_CUT,UC_PASTE,UC_EFFECTS,UC_DELETE,UC_NONE};
    const char *l[]={"Line","Type on curve","Smooth"};
    rb_actions(r,a+preview,LEN(a)-preview,l+preview,LEN(l)-preview);
  } else if(!VEC && rb_room(r)>=28) {
    static const int a[]={UC_LVEC};
    RB_ACT(r,a,"New vector layer");
  }
}
static void rb_brush(R r,int t) {
  Brush *b=tool_brush(t);
  if(PIXMODE && b->pixel) {
    static const int a[]={UC_PPERF,UC_PWRAP,UC_PINK,UC_PGRID,UC_PPREV,UC_PNEXT,UC_PMAP,UC_PSLICE,UC_PSHEET};
    if(rb_room(r)>=365)u_bsize(rb_cut(&r,106),b,1),rb_sep(&r);
    RB_ACT(r,a,"Pixel perfect","Wrap","Palette","Grid","Previous","Next","Map colours","Slice","Sprite sheet");
    return;
  }
  if(u_sampling(t) && rb_room(r)>=102) {
    if(u_tip(u_btn(rb_cut(&r,99),I_SOURCE,A.source_set?"Resample":"Set source",A.source_set?FLAT:ON),"Choose a source point    Alt+click")&W_CLICK)A.source_set=0;
  }
  if(t<=T_ERASER && rb_room(r)>=604) {
    const char *name=*b->name?b->name:u_tools[t].name;
    R q=rb_cut(&r,134);
    int f=u_tip(u_btn(q,-1,0,0),u_f("%s    Browse brushes",name));
    u_icon(u_cut(&q,'l',25),t,0),u_iconx(u_cut(&q,'r',17),I_DOWN,HX(DIM),0),u_text(q,name,0,TXT);
    if(f&W_CLICK)u_fly(LB_BRUSH);
    if(f&W_RIGHT)u_actionmenu(UC_N+t);
  }
  if(rb_room(r)>=96)u_bsize(rb_cut(&r,MIN(118,rb_room(r)-4)),b,1);
  if(rb_room(r)>=105) {
    float v=b->dens*100;
    if(u_slide(rb_cut(&r,106),0,&v,0,100,"Density %.0f%%",1))b->dens=v*.01f;
  }
  if(rb_room(r)>=120)rb_sep(&r);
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
  if(rb_room(r)>=74 && u_check(rb_cut(&r,72),"Pixel",b->pixel)) {
    b->pixel^=1;
    if(b->pixel)b->size=MAX(1,roundf(b->size));
  }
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
  if((s || t==T_TEXT) && t!=T_GRAD)return rb_objects(r,t,s);
  if(D.sel)return rb_selection(r);
  if(t==T_STAMP) {
    stamp_quick(u_cut(&r,'l',MIN(rb_room(r),293)));
    if(rb_room(r)>=116 && (rb_cmd(u_cut(&r,'l',115),UC_LVEC,"Vector layer")&W_RIGHT))u_actionmenu(UC_LVEC);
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
    RB_ACT(r,a,"Actual pixels","Left","Right","Rulers","Snap","Pixel grid");
  } else if(t==T_PICK) {
    static const int a[]={UC_SWAP,UC_LCOLOR,UC_LGRAD};
    RB_ACT(r,a,"Swap","Swatches","Gradients");
  } else {
    static const int a[]={UC_LDUP,UC_LFLIPH,UC_LFLIPV,UC_MSET,UC_PMNEW,UC_EFFECTS};
    RB_ACT(r,a,"Duplicate","Flip horizontal","Flip vertical","Mask","Path mask","Layer style");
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
  int spare=r.x1-r.x0-6*DP(26)-3*DP(11)-DP(50)-12*DP(27);
  static const int common[]={UC_NEW,UC_OPEN,UC_SAVE,UC_EXPORT,-1,UC_UNDO,UC_REDO,-1,UC_ZOUT,-2,UC_ZIN,UC_ZFIT};
  FR(i,LEN(common)) {
    int c=common[i];
    if(spare<5*DP(26) && (c==UC_EXPORT || c==UC_ZOUT || c==UC_ZIN))continue;
    if(c==-1)rb_sep(&r);
    else if(c!=-2)u_cbtn(u_cut(&r,'l',26),c,FLAT);
    else {
      R a=u_cut(&r,'l',50);int f=u_tip(u_wid(a),u_f("Actual pixels   %s    %s-scroll to zoom",u_chord(UC_Z100),u_apple?"Cmd":"Ctrl"));
      if(f&W_CLICK)u_zoom(1);
      if(f&W_RIGHT)u_actionmenu(UC_Z100);
      u_skin(a,f&W_HOT?1:5),u_text(a,u_f(ui.z<.1f?"%.1f%%":"%.0f%%",ui.z*100),1,TXT);
    }
  }
  if(spare>=2*DP(26)) {
    if(!BASIC && wide)u_cbtn(u_cut(&r,'l',26),UC_VLEFT,FLAT);
    int angle=!BASIC && wide;
    int label=spare>=5*DP(26)+DP(53);
    int f=u_tip(u_btn(u_cut(&r,'l',angle?58:label?79:26),T_ROTATE,angle?u_f("%.0f\302\260",ui.rot*57.29578f):label?"Upright":0,ui.rot?0:FLAT),u_f("Reset rotation    %s",u_chord(UC_VZERO)));
    if(f&W_CLICK)ui.cmd=UC_VZERO+1;
    if(f&W_RIGHT)u_actionmenu(UC_VZERO);
    if(angle)u_cbtn(u_cut(&r,'l',26),UC_VRIGHT,FLAT);
  }
  if(spare>=DP(26))u_cbtn(u_cut(&r,'l',26),UC_VFLIP,FLAT);
  if(!BASIC && wide)u_cbtn(u_cut(&r,'l',26),UC_SNAP,FLAT),u_cbtn(u_cut(&r,'l',26),UC_GRID,FLAT);
  rb_sep(&r);
  if(F.live==T_TEXT)return rb_type(r);
  if(u_live(r))return;
  if(D.cur && rb_room(r)>88 && rb_back(&r))return;
  if(rb_room(r)>=27)rb_tools(r);
}
