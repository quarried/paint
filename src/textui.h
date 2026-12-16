static void u_typebuttons(R r,int first) {
  static const char *const tips[]={
    "Faux bold (Ctrl+B)", "Faux italic (Ctrl+I)", "Underline (Ctrl+U)", "Strikethrough",
    "All caps", "Small caps", "Superscript", "Subscript"
  };
  static const char *const label[]={"B","I","U","S","TT","Tt","x2","x2"};
  int flags=f_typeflags();
  FR(j,4) {
    int i=first+j;
    R q=u_col(r,j,4,2);
    if(u_tip(u_btn(q,-1,0,flags&(1<<i)?ON:0),tips[i])&W_CLICK)f_typetoggle(1<<i);
    if(ui.mode<M_HASH || !u_show(q,UH(i,ui.big,ui.em)))continue;
    float em=MIN(ui.em,(q.y1-q.y0)*.68f),x=(q.x0+q.x1)*.5f,y=(q.y0+q.y1)*.5f;
    int pair=i>=4;
    FR(h,1+pair) {
      V p[128];u8 b[128];float adv;
      int n=glyph(label[i][h],p,b,LEN(p),&adv);
      float z=h && i>=5?em*.72f:em;
      float l=x+(pair?(h?.37f:-.37f)*em:0)-adv*z*.5f;
      float k=y+em*(h && i==6?.12f:h && i==7?.53f:.35f);
      FR(a,n) {
        p[a]=(V){l+z*(p[a].x-(i==1?.27f*(p[a].y+.35f):0)),k+p[a].y*z};
        if(a&&!b[a])u_line(p[a-1],p[a],MAX(ui.lw,z*(i==0?.18f:.105f)),HX(TXT),0,0,0);
      }
    }
    if(i==1)FR(j,2) {
      float k=y+(j?-.34f:.34f)*em,a=x+(j?.11f:-.11f)*em;
      u_line((V){a-.18f*em,k},(V){a+.18f*em,k},MAX(ui.lw,.09f*em),HX(TXT),0,0,0);
    }
    if(i==2 || i==3) {
      float k=y+(i==2?.51f:0)*em;
      u_line((V){x-.39f*em,k},(V){x+.39f*em,k},ui.lw,HX(TXT),0,0,0);
    }
  }
}
static void u_typestrip(R r) { u_typebuttons(r,0); }
static void u_textstyles(R *r) {
  static int open;
  u_typestrip(u_row(r));
  u_typebuttons(u_row(r),4);
  R q=u_row(r),reset=u_cut(&q,'r',ui.big?74:57);
  u_cut(&q,'r',2);
  if(u_btn(q,open?I_DOWN:I_RIGHT,"Character",0)&W_CLICK)open^=1;
  if(u_tip(u_btn(reset,-1,"Reset",0),"Reset type effects, spacing and line height")&W_CLICK) {
    A.type=(TypeStyle){0},A.track=A.leading=0,F.co=0;
    u_restyle(FS_TYPE|FS_SPACE|FS_LEAD|(255<<16)|FS_TYPERESET);
  }
  Shape *s=u_selected();
  if(s && s->kind==S_TEXT && s->curve) {
    float offset=100*s->curve->offset;
    int f=u_slide(u_row(r),"Path offset",&offset,-100,100,"%.1f%%",1);
    q=u_row(r);
    int flip=u_tip(u_btn(u_col(q,0,2,2),-1,"Reverse",s->curve->reverse?ON:0),"Reverse the direction and side of the path")&W_CLICK;
    int clear=u_tip(u_btn(u_col(q,1,2,2),-1,"Straighten",0),"Detach text from the path")&W_CLICK;
    if((f || flip || clear) && (s=u_shape(f|(flip||clear?W_DOWN:0))) && s->curve) {
      if(clear) {
        V o=t_curvept(s,0,0);
        s->m=mul(s->m,(M){1,0,0,1,o.x,o.y}),free(s->curve),s->curve=0;
      } else s->curve->offset=.01f*offset,s->curve->reverse^=!!flip;
      t_bake(s),f_fitpaint(s,&s->fill),f_fitpaint(s,&s->line),u_shaped();
    }
  }
  if(!open)return;
  static const char *const name[]={"Horizontal","Vertical","Baseline","Word space","Bend","Indent","Line gap"};
  float *v[]={&A.type.sx,&A.type.sy,&A.type.shift,&A.type.word,&A.type.bend,&A.type.indent,&A.type.gap};
  FR(i,LEN(v)) {
    float z=*v[i]*100;
    if(i<2 && !z)z=100;
    int f=u_slide(u_row(r),name[i],&z,i<2?10:i==3?-20:i==6?0:-150,i<2 || i>=5?300:150,"%.0f%%",1);
    if(f) {
      *v[i]=i<2 && z==100?0:z*.01f;
      if(f&W_DOWN)F.co=0;
      u_restyle(FS_TYPE);
    }
  }
}
static void u_textedit(Shape *);
static int u_can_curve(void) {
  Shape *s=u_selected();
  return s && s->kind==S_PATH && s->nn>=2 && !LY.pedit && r_editable();
}
static void u_oncurve(void) {
  if(!u_can_curve())return;
  TypeCurve *c=t_samplepath(u_selected());
  if(!c)return toast("Choose a longer path");
  Shape t=f_shape(S_TEXT);
  t.curve=c,t.size=CL(MIN(t.size,c->len/9),2,640);
  if(c->closed) {
    int top=0;
    FR(i,T_SAMPLES)if(c->p[i].y<c->p[top].y)top=i;
    c->offset=(float)top/T_SAMPLES-.5f,t.align=1;
    c->reverse=c->p[(top+1)%T_SAMPLES].x<c->p[top].x;
  }
  t_assign(&t,"Type on curve"),t_bake(&t);
  f_fitpaint(&t,&t.fill),f_fitpaint(&t,&t.line);
  Key *k=f_selkey();
  if(!k || !t.text)return shape_free(&t);
  Cel *cel=k->c;
  if(!f_put(cel,cel->ns,t))return;
  f_touch(cel,f_area(&t,ID,0)),u_textedit(cel->s+cel->ns-1);
}
