static int u_lineheight(void) { return ui.big?620:366; }
static void u_linedlg(R r) {
  static const char *const cap[]={"Round","Butt","Square"},*const join[]={"Round","Miter","Bevel"};
  static const char *const names[]={"Solid","Dashed","Dotted","Long dash","Dash dot","Dash two dots"};
  LineStyle a=A.stroke;
  int ink=A.line.kind;
  float width=A.width;
  R old=ui.clip,s=u_scroll(8,r),v=u_cut(&s,'t',ui.big?78:56);
  u_sunk(v,1),u_lineart(u_in(v,ui.lw),-1,a),u_cut(&s,'t',5);
  R q=u_row(&s);
  int enabled=!!A.line.kind;
  if (u_tip(u_btn(u_cut(&q,'r',90),I_UNDO,"Reset",0),"Restore a uniform solid line with round caps and joins")&W_CLICK) a=(LineStyle){0};
  if (u_needsline()) u_text(q,"Line style",0,DIM);
  else if (u_check(q,"Show line",enabled)) enabled=!enabled;
  u_slide(u_row(&s),"Width",&width,0,256,"%.1f px",2);
  static const char *const tabs[]={"Stroke","Dashes","Ends"};
  u_cut(&s,'t',4),q=u_row(&s);
  FR(i,3)if(u_btn(u_col(q,i,3,1),-1,tabs[i],ui.fk==i?ON:0)&W_CLICK)ui.fk=i,u_sc[8].off=0;
  u_cut(&s,'t',5);
  ui.form[0]=-100;
  if(!ui.fk) {
    static const char *const paints[]={"Solid","Linear","Radial"},*const align[]={"Center","Inside","Outside"};
    q=u_row(&s);u_text(u_cut(&q,'l',64),"Paint",0,TXT);
    FR(i,3)if(u_tip(u_btn(u_col(q,i,3,1),-1,paints[i],ink==i+1?ON:0),i?"Edit gradient stops in the colour panel":"Use the foreground colour")&W_CLICK)ink=i+1,enabled=1;
    q=u_row(&s);u_text(u_cut(&q,'l',64),"Align",0,TXT);
    FR(i,3)if(u_tip(u_btn(u_col(q,i,3,1),-1,align[i],a.placement==i?ON:0),"Stroke placement on closed paths")&W_CLICK)a.placement=i;
    FR(k,2) {
      q=u_row(&s);u_text(u_cut(&q,'l',64),k?"Join":"Cap",0,TXT);
      FR(i,3) {
        int hit=u_btn(u_col(q,i,3,1),-1,(k?join:cap)[i],(k?a.join:a.cap)==i?ON:0);
        u_tip(hit,k?(i==0?"Round the corner":i==1?"Meet at a sharp corner":"Cut the corner flat"):(i==0?"Round the ends":i==1?"Stop at the end points":"Extend by half the line width"));
        if (hit&W_CLICK) { if (k) a.join=i;else a.cap=i; }
      }
    }
    if (a.join==1) {
      float limit=a.limit?a.limit:4;
      if (u_slide(u_row(&s),"Miter limit",&limit,1,32,"%.1f",1)) a.limit=limit;
    } else ui.id++;
    u_text(u_row(&s),"Width profile",0,DIM);
    static const char *const profiles[]={"Uniform","Taper","Grow","Lens","Waist","Wave"};
    FR(j,2) {
      q=u_cut(&s,'t',ui.big?48:33);
      FR(i,3) {
        int id=3*j+i;
        R c=u_col(q,i,3,2);
        if(u_tip(u_btn(c,-1,0,id==a.profile?ON:0),"Vary width along each path while keeping point widths")&W_CLICK)a.profile=id;
        R label=u_cut(&c,'b',ui.big?22:15);
        u_lineart(u_in(c,DP(2)),-3,(LineStyle){.profile=id}),u_textx(label,profiles[id],1,HX(TXT),ui.em*.91f);
      }
      u_cut(&s,'t',2);
    }
  } else if(ui.fk==1) {
    u_cut(&s,'t',5);
    FR(j,2) {
      q=u_cut(&s,'t',ui.big?48:33);
      FR(i,3) {
        int id=3*j+i;
        LineStyle p=u_dash(id,width,a);
        R c=u_col(q,i,3,2);
        int on=p.n==a.n && !memcmp(p.dash,a.dash,p.n*sizeof(float));
        if (u_tip(u_btn(c,-1,0,on?ON:0),names[id])&W_CLICK) a=p;
        R l=u_cut(&c,'b',ui.big?22:15);
        u_lineart(u_in(c,DP(2)),-2,u_dash(id,2.2f,(LineStyle){0})),u_textx(l,names[id],1,HX(TXT),ui.em*.91f);
      }
      u_cut(&s,'t',2);
    }
    u_cut(&s,'t',4);
    q=u_row(&s);
    int w=ui.big?44:28;
    if (u_tip(u_btn(u_cut(&q,'r',w),I_PLUS,0,a.n>=8?OFF:0),"Add a dash and gap")&W_CLICK) {
      int k=MIN(6,(int)(a.n&~1));a.dash[k]=k?a.dash[k-2]:MAX(1,width)*3,a.dash[k+1]=k?a.dash[k-1]:MAX(1,width)*2,a.n=k+2;
    }
    if (u_tip(u_btn(u_cut(&q,'r',w),I_MINUS,0,!a.n?OFF:0),"Remove the last dash and gap")&W_CLICK) a.n=MAX(0,a.n-2);
    u_text(q,q.x1-q.x0>DP(152)?"Dashes and gaps (px)":"Pattern (px)",0,DIM);
    if (a.n) {
      ui.form[0]=ui.id+1;
      float period=0;
      for (int i=0;i<a.n;i+=2) {
        q=u_row(&s);
        u_value(u_col(q,0,2,9),"Dash",a.dash+i,.01f);
        if(i+1<a.n)u_value(u_col(q,1,2,9),"Gap",a.dash+i+1,.01f);
        period+=a.dash[i]+(i+1<a.n?a.dash[i+1]:0);
      }
      period=MAX(1,period)*(1+(a.n&1));
      u_slide(u_row(&s),"Offset",&a.offset,-period,period,"%.1f px",1);
    }
  } else {
    static const char *const ends[]={"None","Arrow","Barb","Dot","Diamond","Bar"};
    FR(j,2) {
      u8 *kind=j?&a.tail:&a.head;
      float *zoom=j?&a.tailscale:&a.headscale,z=f_markerzoom(*zoom)*100;
      q=u_row(&s);u_text(u_cut(&q,'l',56),j?"End":"Start",0,TXT);
      if(u_slide(q,"Scale",&z,50,300,"%.0f%%",1))*zoom=z*.01f;
      q=u_cut(&s,'t',ui.big?50:36);
      FR(i,6) {
        R c=u_col(q,i,6,1);
        if(u_tip(u_btn(c,-1,0,*kind==i?ON:0),ends[i])&W_CLICK)*kind=i;
        u_lineart(u_in(c,DP(3)),-2,(LineStyle){.head=j?0:i,.tail=j?i:0});
      }
      u_cut(&s,'t',6);
    }
    q=u_row(&s);
    if(u_btn(u_cut(&q,'r',86),-1,"Swap",0)&W_CLICK) {
      u8 h=a.head;a.head=a.tail,a.tail=h;
      float z=a.headscale;a.headscale=a.tailscale,a.tailscale=z;
    }
    u_text(q,"Open paths only",0,DIM);
  }
  ink=enabled?(ink?ink:ui.dv[1]):P_NONE;
  if (ui.mode==M_ACT && (memcmp(&a,&A.stroke,sizeof a) || width!=A.width || ink!=A.line.kind)) {
    if (ui.ev!=E_MOVE) F.co=0;
    int how=(width!=A.width?FS_WIDTH:0)|(memcmp(&a,&A.stroke,sizeof a)?FS_STROKE:0)|(ink!=A.line.kind?FS_INK:0);
    A.stroke=a,A.width=width;
    if(ink!=A.line.kind) {
      if(ink)ui.dv[1]=ink;
      A.line=u_variant(&A.line,ink,1);
      ui.sp=0,ui.tgt=ink>P_SOLID?TG_STOP:0,ui.si=A.line.n+1;
    }
    u_restyle(how);
  }
  u_scrolled(8,r,s,old);
}
