static const char *const pd_modes[B_N]={
  [B_NORMAL]="Normal",[B_MULTIPLY]="Multiply",[B_SCREEN]="Screen",[B_OVERLAY]="Overlay",
  [B_DARKEN]="Darken",[B_LIGHTEN]="Lighten",[B_DIFF]="Difference",[B_HARD]="HardLight",
  [B_SOFT]="SoftLight",[B_HUE]="Hue",[B_SAT]="Saturation",[B_COLOR]="Color",
  [B_DODGE]="ColorDodge",[B_BURN]="ColorBurn",[B_EXCLUDE]="Exclusion",[B_LIGHT]="Luminosity",[B_PASS]="Normal"};
typedef struct { Buf *b,off,im,gs,pat,cmd; int state,eps,flat; } PDW;
static int pd_ready(PDW *o) {
  return io_ok() && o->b->cap>=0 && o->cmd.cap>=0 && o->off.cap>=0 && o->im.cap>=0 && o->gs.cap>=0 && o->pat.cap>=0;
}
static int pd_pagesize(int pages) {
  return io_ok() && pages>0 && pages<=16384 && z_dim(D.w,D.h) && (u64)D.w*D.h*pages<=1ull<<33;
}
static int pd_obj(PDW *o,int id) {
  if (!id) id=o->off.n/4,put32(&o->off,o->b->n);
  else i2_put32(&o->off,id*4,o->b->n);
  if (o->off.cap<0 || id>=262144) o->b->cap=-1;
  return putfmt(o->b,"%d 0 obj\n",id),id;
}
static void pd_stream(Buf *b,const u8 *p,int n,int zip) {
  if (b->cap<0 || !io_ok() || n<0 || (!p && n)) { b->cap=-1; return; }
  Buf z={0};
  if (zip) {
    zlib(&z,p,n,0);
    if (z.cap<0) b->cap=-1;
    else if (z.n<n) p=z.p,n=z.n,putfmt(b,"/Filter /FlateDecode ");
  }
  putfmt(b,"/Length %d >>\nstream\n",n),put(b,p,n),putfmt(b,"\nendstream\nendobj\n"),free(z.p);
}
static void pd_num(Buf *b,float x) {
  char s[64]; int n=snprintf(s,sizeof s,"%.6f",x);
  if (n<1 || n>=64 || !(fabsf(x)<1e9f)) { b->cap=-1; return; }
  while (n && s[n-1]=='0') n--;
  if (n && s[n-1]=='.') n--;
  s[n++]=' '; put(b,s,n);
}
static void pd_mat(Buf *b,M m) {
  pd_num(b,m.a),pd_num(b,m.b),pd_num(b,m.c),pd_num(b,m.d),pd_num(b,m.e),pd_num(b,m.f);
}
static void pd_col(Buf *b,u32 c) { FR(k,3) pd_num(b,CH(c,k)/255.f); }
static void pd_alpha(PDW *o,float fill,float stroke,int mode) {
  if (fill==1 && stroke==1 && (!mode || mode==B_PASS)) return;
  if (o->eps) { o->flat=1; return; }
  putfmt(&o->gs,"/G%d << /ca %.6f /CA %.6f /BM /%s >> ",++o->state,CL(fill,0.f,1.f),CL(stroke,0.f,1.f),pd_modes[mode]?pd_modes[mode]:"Normal");
  putfmt(&o->cmd,"/G%d gs\n",o->state);
}
static void pd_shading(Buf *b,const Paint *p) {
  int lin=p->kind==P_LINEAR;
  putfmt(b,"<< /ShadingType %d /ColorSpace /DeviceRGB /Coords [%s] /Extend [true true] /Function ",lin?2:3,lin?"0 0 1 0":"0 0 0 0 0 1");
  if (p->n) putfmt(b,"<< /FunctionType 3 /Domain [0 1] /Functions [");
  FR(i,p->n+1) {
    putfmt(b,"<< /FunctionType 2 /Domain [0 1] /N 1 /C0 ["),pd_col(b,i?p->cx[i-1]:p->c[0]);
    putfmt(b,"] /C1 ["),pd_col(b,i==p->n?p->c[1]:p->cx[i]),putfmt(b,"] >> ");
  }
  if (p->n) {
    putfmt(b,"] /Bounds ["); FR(i,p->n) pd_num(b,p->at[i]/255.f);
    putfmt(b,"] /Encode ["); FR(i,p->n+1) put(b,"0 1 ",4);
    putfmt(b,"] >> ");
  }
  put(b,">> ",3);
}
static void pd_ink(PDW *o,const Paint *p,M m,int line) {
  Buf *b=&o->cmd; if (!p->kind) return;
  if (p->kind==P_SOLID) { pd_col(b,p->c[0]),putfmt(b,line?"RG\n":"rg\n"); return; }
  if (o->eps) { if (line) o->flat=1; return; }
  b=o->b; int id=pd_obj(o,0);
  putfmt(&o->pat,"/P%d %d 0 R ",id,id);
  putfmt(b,"<< /Type /Pattern /PatternType 2 /Matrix ["); pd_mat(b,mul(m,p->g));
  putfmt(b,"] /Shading "),pd_shading(b,p);
  putfmt(b,">>\nendobj\n"),putfmt(&o->cmd,line?"/Pattern CS /P%d SCN\n":"/Pattern cs /P%d scn\n",id);
}
static void pd_hexout(Buf *b,const char *s,int utf) {
  put8(b,'<');
  if (utf) {
    put(b,"FEFF",4);
    while (*s) { u32 a=utf_read(&s); if (a<65536) putfmt(b,"%04X",a); else putfmt(b,"%04X%04X",0xd800+((a-65536)>>10),0xdc00+(a&1023)); }
  } else while (*s) putfmt(b,"%02X",(u8)*s++);
  put8(b,'>');
}
static int pd_tip(int n) { return n==2?2:!n; }
static LineStyle pd_line(LineStyle p) {
  float total=0; p.n=MIN(p.n,8);
  FR(i,p.n) { if (!(p.dash[i]>0)) p.dash[i]=0; total+=p.dash[i]; }
  if (!(total>1e-5f)) p.n=0;
  return p;
}
static void pd_pen(Buf *b,LineStyle pen) {
  pen=pd_line(pen);
  if (pen.cap) putfmt(b,"%d J\n",pd_tip(pen.cap));
  if (pen.join) putfmt(b,"%d j\n",pd_tip(pen.join));
  if (pen.limit>=1) pd_num(b,pen.limit),put(b,"M\n",2);
  if (pen.n) {
    put8(b,'[');
    FR(i,pen.n) pd_num(b,pen.dash[i]);
    put8(b,']'),pd_num(b,pen.offset),put(b,"d\n",2);
  }
}
static void ai_path(PDW *,const Shape *,M);
static void ai_photo(Buf *,Img,int,int,M);
static void pd_shape(PDW *o,const Shape *s,M m,M base,float alpha,int mode) {
  if (!pd_ready(o)) { o->b->cap=-1; return; }
  Buf *b=&o->cmd; int text=s->kind==S_TEXT,ink=text && !s->nn;
  if(text && o->eps==2) {
    for(int i=s->line.kind && s->width>0;i>=0;i--) {
      Shape q=f_typepath(s,i);
      if(q.line.kind) {
        Shape t;
        if(!f_expand(&q,&t)){free(q.n),b->cap=-1;return;}
        free(q.n),q=t;
        if(q.nn<8192)pb_even(&q);
      }
      pd_shape(o,&q,m,base,alpha,mode),free(q.n);
    }
    return;
  }
  if(text && s->line.kind && s->width>0) {
    Shape q=f_typepath(s,1);
    pd_shape(o,&q,m,base,alpha,mode),free(q.n);
  }
  if(ink && o->eps && s->fill.kind>=P_LINEAR) {
    Shape q=f_typepath(s,0);
    pd_shape(o,&q,m,base,alpha,mode),free(q.n);return;
  }
  if(f_varies(s) || (o->eps && s->kind==S_PATH && s->line.kind>=P_LINEAR)) {
    Shape line,basefill=*s;
    if(!f_expand(s,&line)){b->cap=-1;return;}
    basefill.line=(Paint){0};
    if(s->fill.kind)pd_shape(o,&basefill,m,base,alpha,mode);
    pd_shape(o,&line,m,base,alpha,mode);
    free(line.n);return;
  }
  float z=text?s->size:1; Paint nil={0}; const Paint *fill=ink?&nil:&s->fill,*line=ink?&s->fill:text?&nil:&s->line;
  int gradient=o->eps && fill->kind>=P_LINEAR;
  if (gradient && line->kind) {
    Shape q=*s; q.line=(Paint){0}; pd_shape(o,&q,m,base,alpha,mode);
    q=*s,q.fill=(Paint){0}; pd_shape(o,&q,m,base,alpha,mode); return;
  }
  m=mul(m,s->m),alpha*=s->alpha;
  if (!vg_valid(m) || alpha<=0 || !(fill->kind||line->kind)) return;
  if(o->eps==2) {
    if(alpha!=1 || (fill->kind && fill->c[0]>>24!=255) || (line->kind && line->c[0]>>24!=255) || mode)o->flat=1;
    else ai_path(o,s,m);
    return;
  }
  put(b,"q ",2),pd_mat(b,m),put(b,"cm\n",3);
  pd_alpha(o,alpha*(fill->kind?(fill->c[0]>>24)/255.f:1),alpha*(line->kind?(line->c[0]>>24)/255.f:1),mode);
  pd_ink(o,fill,mul(base,m),0),pd_ink(o,line,mul(base,m),1);
  if (line->kind) pd_num(b,text?s->size*t_width(s):s->width),put(b,"w\n",2),pd_pen(b,ink?(LineStyle){0}:s->stroke);
  if (text) {
    putfmt(b,"/Span << /ActualText "),pd_hexout(b,t_str(s),1),putfmt(b," /PaintText "),pd_hexout(b,t_str(s),0);
    putfmt(b," /PaintType [%u %.6f %d %.6f %.6f %.6f] >> BDC\n",s->font,s->size,s->align,s->track,s->leading,s->line.kind?s->width:0);
    if (!o->eps) putfmt(b,"BT /F0 %.6f Tf 3 Tr 1 0 0 -1 0 0 Tm ",s->size),pd_hexout(b,t_str(s),0),putfmt(b," Tj ET\n");
  }
  if (ink) {
    f_fl.n=0,f_text(s,ID,T_MAX,0);
    FR(i,f_fl.n) pd_num(b,f_fl.p[i].x),pd_num(b,f_fl.p[i].y),put(b,f_fl.p[i].brk?"m\n":"l\n",2);
  } else FR(i,s->nn) {
    Node *a=s->n+i; Shape q=*s; if (text) q.closed=1; int j=f_next(&q,i);
    if (!i || a->brk) pd_num(b,a->x*z),pd_num(b,a->y*z),put(b,"m\n",2);
    if (j<0) continue;
    V v[4]; f_ctl(s,i,j,v);
    if (!f_flatseg(v)) {
      for (int k=1;k<4;k++) pd_num(b,v[k].x*z),pd_num(b,v[k].y*z);
      put(b,"c\n",2);
    } else if (j>i) pd_num(b,v[3].x*z),pd_num(b,v[3].y*z),put(b,"l\n",2);
    if (j<i) put(b,"h\n",2);
  }
  if (gradient) {
    putfmt(b,s->nonzero||text?"W n ":"W* n "),pd_mat(b,fill->g),putfmt(b,"cm "),pd_shading(b,fill),putfmt(b,"shfill\n%sQ\n",text?"EMC\n":"");
    return;
  }
  putfmt(b,"%s%s\n%sQ\n",fill->kind ? line->kind?"B":"f":"S",fill->kind && !s->nonzero && !text?"*":"",text?"EMC\n":"");
}
static void eps_photo(Buf *b,Img m,int x,int y,M k);
static void pd_image(PDW *o,Img m,int x,int y,M k,float alpha,int mode) {
  if (!pd_ready(o) || !m.p || !z_dim(m.w,m.h)) { free(m.p); o->b->cap=-1; return; }
  if (o->eps) {
    if (m.w==1 && m.h==1 && !(*m.p>>24)) free(m.p);
    else if (alpha!=1 || mode || !i2_opaque(&m)) o->flat=1,free(m.p);
    else (o->eps==2?ai_photo:eps_photo)(&o->cmd,m,x,y,k);
    return;
  }
  Buf *b=o->b; int n=m.w*m.h;
  u8 *s=malloc(3*n); if (!s) { free(m.p); b->cap=-1; return; }
  int mask=0,id=0;
  for (int a=!i2_opaque(&m);a>=0 && pd_ready(o);a--) {
    id=pd_obj(o,0);
    putfmt(b,"<< /Type /XObject /Subtype /Image /Width %d /Height %d /BitsPerComponent 8 /ColorSpace /Device%s ",m.w,m.h,a?"Gray":"RGB");
    if (a) { mask=id; FR(i,n) s[i]=m.p[i]>>24; }
    else { if (mask) putfmt(b,"/SMask %d 0 R ",mask); FR(i,n) memcpy(s+i*3,m.p+i,3); }
    pd_stream(b,s,a?n:3*n,1);
  }
  free(s),free(m.p),putfmt(&o->im,"/I%d %d 0 R ",id,id);
  put(&o->cmd,"q ",2),pd_alpha(o,alpha,alpha,mode),pd_mat(&o->cmd,mul(k,(M){m.w,0,0,-m.h,x,y+m.h}));
  putfmt(&o->cmd,"cm /I%d Do Q\n",id);
}
static int pd_fade(const Paint *p) {
  if (p->kind<P_LINEAR) return 0;
  FR(i,p->n) if ((p->cx[i]>>24)!=(p->c[0]>>24) || !p->at[i] || p->at[i]==255 || (i && p->at[i]<=p->at[i-1])) return 1;
  return (p->c[0]>>24)!=(p->c[1]>>24);
}
static void pd_layers(PDW *o,int lo,int hi,int f,M k,M base,int level) {
  if (level>48) { o->b->cap=-1; return; }
  int d=hi>lo?CS.l[hi-1].depth:0;
  for (int i=lo,j; i<hi && pd_ready(o); i=j+1) {
    j=r_next(CS.l,i,hi,d); Layer *l=CS.l+j; if (!l->vis || !l->op) continue;
    float alpha=l->op/255.f,a=1; M m=ID; Cel *c=0;
    if(o->eps!=2)putfmt(&o->cmd,"/PaintLayer << /Name "),pd_hexout(&o->cmd,l->name,0),putfmt(&o->cmd," >> BDC\n");
    else if(l->clip || (l->blend && l->blend!=B_PASS)){o->flat=1;return;}
    int path=l->kind==L_VECTOR && !fx_active(l) && !l->mask && key_eval(l,f,&c,&m,&a);
    if (path) FR(t,c->ns) {
      Shape *s=c->s+t;
      if ((s->tint>>24) || s->glow || s->shadow || s->blur || pd_fade(&s->fill) || pd_fade(&s->line)) path=0;
      if (s->kind==S_SYM && (s->alpha!=1 || l->op!=255 || l->blend)) path=0;
    }
    if (l->kind==L_FOLDER) {
      if (!fx_active(l) && !l->mask && l->op==255 && (!l->blend || l->blend==B_PASS)) pd_layers(o,i,j,f,k,base,level+1);
      else {
        Surf g=r_surf(D.w,D.h);
        if (g.p) { r_item(CS.l,i,j,f,ID,255,0,0,&g); FR(p,D.w*D.h) g.p[p]=unpremul(g.p[p]); }
        pd_image(o,(Img){g.p,D.w,D.h},0,0,k,alpha,l->blend);
      }
    } else if (path && (c->ns<2 || (a==1 && alpha==1 && !l->blend))) {
      int frame=f-key_at(l,f)->f;
      for (int t=0;t<c->ns && pd_ready(o);t++) {
        Shape *s=c->s+t;
        if (s->kind!=S_SYM) pd_shape(o,s,mul(k,m),base,a*alpha,l->blend);
        else {
          if ((unsigned)s->sym>=(u32)D.ns) { o->b->cap=-1; return; }
          int old=D.cur; D.cur=s->sym;
          pd_layers(o,0,CS.nl,f_frame(s,frame),mul(k,mul(m,s->m)),base,level+1),D.cur=old;
        }
      }
    } else {
      int x,y; Img img=j_img(j,f,&x,&y); pd_image(o,img,x,y,k,alpha,l->blend);
    }
    if(o->eps!=2)put(&o->cmd,"EMC\n",4);
  }
}
static u32 pd_sign(const u8 *p,int n,int at) {
  u32 x=crc(p,at),y=crc(p+at+10,n-at-10);
  return x^((y<<13)|(y>>19));
}
enum { PD_PDF,PD_EPS,PD_ODG };
static int pd_flat(int type) {
  for(int i=CS.nl;i;) {
    Layer *l=CS.l+--i;
    int group=l->kind==L_FOLDER,filtered=group && fx_active(l);
    if(l->vis && (l->clip || (type==PD_PDF?!pd_modes[l->blend]:l->blend && l->blend!=B_PASS) ||
        (type==PD_ODG && group && !filtered && (l->mask || l->op!=255))))return 1;
    if(filtered)i=j_group_start(i);
  }
  return 0;
}
static int pd_write(Buf *b,int pages) {
  if (!pd_pagesize(pages)) return 0;
  PDW o={b}; double w=D.w*.75,h=D.h*.75; M base={.75f,0,0,-.75f,0,h};
  putfmt(b,"%%PDF-1.7\n%%\303\251\377\375\n"),put(&o.off,0,4*(pages+3));
  int flat=pd_flat(PD_PDF);
  FR(page,pages) {
    int f=pages>1?page:D.f;
    o.im.n=o.gs.n=o.pat.n=o.cmd.n=0,o.state=0;
    putfmt(&o.cmd,"q 1 J 1 j 4 M "),pd_mat(&o.cmd,base),put(&o.cmd,"cm\n",3);
    if (flat) pd_image(&o,i2_frame(f),0,0,ID,1,0);
    else {
      if (D.bg>>24) {
        put(&o.cmd,"q ",2),pd_alpha(&o,(D.bg>>24)/255.f,1,0),pd_col(&o.cmd,D.bg);
        putfmt(&o.cmd,"rg 0 0 %d %d re f Q\n",D.w,D.h);
      }
      pd_layers(&o,0,CS.nl,f,ID,base,0);
    }
    put(&o.cmd,"Q\n",2);
    if (!pd_ready(&o)) goto fail;
    int content=pd_obj(&o,0); put(b,"<< ",3),pd_stream(b,o.cmd.p,o.cmd.n,1);
    pd_obj(&o,page+3);
    putfmt(b,"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 %.2f %.2f] /Contents %d 0 R /Resources << /Font << /F0 << /Type /Font /Subtype /Type1 /BaseFont /Helvetica >> >> ",w,h,content);
    putfmt(b,"/XObject << "),put(b,o.im.p,o.im.n),putfmt(b,">> /ExtGState << "),put(b,o.gs.p,o.gs.n);
    putfmt(b,">> /Pattern << "),put(b,o.pat.p,o.pat.n),putfmt(b,">> >> >>\nendobj\n");
  }
  if (!pd_ready(&o)) goto fail;
  pd_obj(&o,2),putfmt(b,"<< /Type /Pages /Kids ["); FR(i,pages) putfmt(b,"%d 0 R ",i+3);
  putfmt(b,"] /Count %d >>\nendobj\n",pages);
  int attachment=0,raw=0,size=0,mark=0;
  if (A.embed) {
    Buf ptm={0}; if (!j_ptm_save(&ptm) || ptm.cap<0 || !ptm.n || !io_ok()) { free(ptm.p); goto fail; }
    int id=pd_obj(&o,0); size=ptm.n;
    putfmt(b,"<< /Type /EmbeddedFile /Subtype /application#2Fx-paint /Length %d >>\nstream\n",size),raw=b->n,put(b,ptm.p,size),free(ptm.p);
    putfmt(b,"\nendstream\nendobj\n"),attachment=pd_obj(&o,0);
    putfmt(b,"<< /Type /Filespec /F (Drawing.paint) /EF << /F %d 0 R >> >>\nendobj\n",id);
  }
  pd_obj(&o,1),putfmt(b,"<< /Type /Catalog /Pages 2 0 R /PaintCanvas true ");
  if (attachment) putfmt(b,"/Names << /EmbeddedFiles << /Names [(Drawing.paint) %d 0 R] >> >> ",attachment);
  putfmt(b,">>\nendobj\n");
  if (!pd_ready(&o)) goto fail;
  int xref=b->n,nobj=o.off.n/4;
  putfmt(b,"xref\n0 %d\n0000000000 65535 f \n",nobj);
  for (int i=1;i<nobj;i++) putfmt(b,"%010u 00000 n \n",i2_word(o.off.p+i*4,4,0));
  putfmt(b,"trailer\n<< /Size %d /Root 1 0 R ",nobj);
  if (attachment) putfmt(b,"/PaintV1 [%010d %010d ",raw,size),mark=b->n,putfmt(b,"0000000000] ");
  putfmt(b,">>\nstartxref\n%d\n%%%%EOF\n",xref);
  if (mark && b->cap>=0) { char num[12]; snprintf(num,sizeof num,"%010u",pd_sign(b->p,b->n,mark)),memcpy(b->p+mark,num,10); }
  goto done;
fail: b->cap=-1;
done: free(o.off.p),free(o.im.p),free(o.pat.p),free(o.gs.p),free(o.cmd.p); return b->cap>=0 && io_ok();
}
static int pd_save(Buf *b) { return pd_write(b,1); }
static int pd_pages(Buf *b) { return pd_write(b,CS.nf); }
typedef struct { const u8 *p; int n; } PD;
typedef struct { PD v,raw; u8 *keep; } PObj;
typedef struct { PD contents,res; float box[4],unit; int rot,w,h; M m; } PPage;
typedef struct {
  PObj *o; int cap,n,pages,flags,w,h,nodes,shapes,ops,lost; PD root; PPage *page; u64 mem,pixels;
} PDF;
static int pd_mem(PDF *f,u64 bytes) {
  return (f->mem+=bytes)<=MEM_MAX/2 ? io_ok() : io_limit();
}
static int pd_budget;
static int pd_white(int c) { return c==0 || c==9 || c==10 || c==12 || c==13 || c==32; }
static int pd_sep(int c) { return pd_white(c) || c=='/' || c=='<' || c=='>' || c=='[' || c==']' || c=='(' || c==')' || c=='%'; }
static int pd_digit(int c) { return c>='0' && c<='9'; }
static int pd_nib(int c) { return pd_digit(c)?c-'0':(c|32)>='a'&&(c|32)<='f'?(c|32)-87:-1; }
static int pd_same(PD a,PD b) { return a.n==b.n && a.n && !memcmp(a.p,b.p,a.n); }
static int pd_is(PD a,const char *s) { return a.n==(int)strlen(s) && a.n && !memcmp(a.p,s,a.n); }
static int pd_first(PD a) { return a.n?*a.p:0; }
static Rd pd_rd(PD a) { return (Rd){a.p,a.n}; }
static Rd pd_arr(PD a) { return a.n>=2 && *a.p=='[' ? (Rd){a.p,a.n-1,1} : pd_rd(a); }
static void pd_space(Rd *r) {
  while (r->i<r->n) {
    if (pd_white(r->p[r->i])) r->i++;
    else if (r->p[r->i]=='%') { while (r->i<r->n && r->p[r->i]!=10 && r->p[r->i]!=13) r->i++; }
    else break;
  }
}
static PD pd_tok(Rd *r,int depth) {
  if (r->err || r->i>=r->n) return (PD){0};
  if (depth>48 || --pd_budget<0) goto bad;
  pd_space(r); if (r->i>=r->n) return (PD){0};
  int a=r->i,ch=r->p[r->i++],dict=ch=='<' && r->i<r->n && r->p[r->i]=='<';
  if (ch=='(') {
    int k=1;
    while (r->i<r->n && k) {
      int c=r->p[r->i++];
      if (c=='\\') { if (r->i<r->n) r->i++; }
      else k+=(c=='(')-(c==')');
    }
    if (k) goto bad;
  } else if (dict || ch=='[') {
    r->i+=dict;
    for (;;) {
      pd_space(r); if (r->i>=r->n) goto bad;
      if (r->p[r->i]==(dict?'>':']')) {
        r->i++; if (dict && rd8(r)!='>') goto bad; break;
      }
      if (!pd_tok(r,depth+1).n) goto bad;
    }
  } else if (ch=='<') {
    while (r->i<r->n && r->p[r->i]!='>') r->i++;
    if (r->i==r->n) goto bad;
    r->i++;
  } else if (ch=='/' || !pd_sep(ch)) while (r->i<r->n && !pd_sep(r->p[r->i])) r->i++;
  return (PD){r->p+a,r->i-a};
bad: r->err=1,r->i=r->n; return (PD){0};
}
static PD pd_val(Rd *r) {
  PD a=pd_tok(r,0);
  if (pd_digit(pd_first(a))) {
    Rd t=*r; pd_space(&t);
    if (t.i<t.n && pd_digit(t.p[t.i])) {
      pd_tok(&t,0),pd_space(&t);
      if (t.i<t.n && t.p[t.i]=='R' && (t.i+1==t.n || pd_sep(t.p[t.i+1]))) t.i++,a.n+=t.i-r->i,*r=t;
    }
  }
  return a;
}
static int pd_index(PD a) {
  int v=0;
  FR(i,a.n) {
    int c=a.p[i]; if (!pd_digit(c)) return i && pd_white(c) ? v : -1;
    if (v>214748363) return -1;
    v=v*10+c-'0';
  }
  return a.n?v:-1;
}
static int pd_ref(PD a) { return a.n>=5 && a.p[a.n-1]=='R' && pd_digit(*a.p) ? pd_index(a) : -1; }
static float pd_f(PD a,float def) {
  if (!a.n || a.n>32) return def;
  double n=0,base=1; int neg=*a.p=='-',i=neg || *a.p=='+',dot=0;
  for (;i<a.n;i++) {
    int c=a.p[i];
    if (c=='.' && !dot) dot=1;
    else if (!pd_digit(c)) return def;
    else n=n*10+c-'0',base*=dot?10:1;
  }
  n/=base; return n>1e7 ? def : neg ? -n : n;
}
static PD pd_named(PD d,PD name) {
  if (d.n<4 || *d.p!='<' || d.p[1]!='<') return (PD){0};
  Rd r={d.p,d.n-2,2};
  while (r.i<r.n) {
    PD key=pd_tok(&r,0); if (!key.n) break;
    PD v=pd_val(&r); if (pd_same(key,name)) return v;
  }
  return (PD){0};
}
static PD pd_get(PD d,const char *name) { return pd_named(d,(PD){(const u8 *)name,(int)strlen(name)}); }
static PObj *pd_objref(PDF *f,PD ref) {
  int i=pd_ref(ref); return i>0 && i<f->cap && f->o[i].v.n ? f->o+i:0;
}
static PD pd_deref(PDF *f,PD v) {
  FR(i,12) { PObj *o=pd_objref(f,v); if (!o) break; v=o->v; }
  return v;
}
static PD pd_key(PDF *f,PD d,const char *key) { return pd_deref(f,pd_get(d,key)); }
static float pd_number(PDF *f,PD d,const char *key,float def) { return pd_f(pd_key(f,d,key),def); }
static int pd_array(PDF *f,PD a,float *v,int n) {
  Rd r=pd_arr(pd_deref(f,a)); int i=0;
  while (i<n) { PD t=pd_val(&r); if (!t.n) break; v[i++]=pd_f(pd_deref(f,t),0); }
  return i;
}
static M pd_matrix(PDF *f,PD d) {
  float a[6]; return pd_array(f,pd_get(d,"/Matrix"),a,6)==6 ? (M){a[0],a[1],a[2],a[3],a[4],a[5]} : ID;
}
static int pd_string(PD x,u8 *s,int cap) {
  int n=0;
  if (x.n<2) return 0;
  if (*x.p=='<') {
    int a=-1;
    for (int i=1; i<x.n-1 && n<cap; i++) {
      int c=pd_nib(x.p[i]); if (c<0) continue;
      if (a<0) a=c; else s[n++]=(a<<4)|c,a=-1;
    }
    if (a>=0 && n<cap) s[n++]=a<<4;
  } else if (*x.p=='(') {
    for (int i=1; i<x.n-1 && n<cap; i++) {
      int c=x.p[i];
      if (c=='\\' && i+1<x.n-1) {
        c=x.p[++i]; const char *esc="nrtbf",*k=c?strchr(esc,c):0;
        if (k) c="\n\r\t\b\f"[k-esc];
        else if (c==10 || c==13) { if (c==13 && x.p[i+1]==10) i++; continue; }
        else if (c>='0' && c<='7') {
          int z=c-'0'; FR(j,2) { c=x.p[i+1]; if (c<'0' || c>'7') break; z=z*8+c-'0',i++; }
          c=z;
        }
      }
      s[n++]=c;
    }
  }
  return n;
}
static int pd_ensure(PDF *f,int id) {
  if (id<=0) return 0;
  if (id>=262144) return io_limit();
  if (id>=f->cap) {
    int n=MIN(262144,MAX(id+1,MAX(f->cap*2,128))); PObj *p=realloc(f->o,n*sizeof *p);
    if (!p) return 0;
    memset(p+f->cap,0,(n-f->cap)*sizeof *p),f->cap=n,f->o=p;
  }
  f->n=MAX(f->n,id+1); return 1;
}
static Buf pd_data(PDF *f,PObj *o,int *jpg,int max);
static int pd_objects(PDF *f,const u8 *p,int n) {
  Rd r={p,n}; PD trailer={0},cat={0};
  while (r.i<n && !r.err) {
    PD a=pd_tok(&r,0);
    if (pd_is(a,"trailer")) { trailer=pd_tok(&r,0); continue; }
    int id=pd_index(a); if (id<=0) continue;
    Rd t=r; if (pd_index(pd_tok(&t,0))<0 || !pd_is(pd_tok(&t,0),"obj")) continue;
    r=t; if (!pd_ensure(f,id)) return 0;
    PD v=pd_val(&r); if (!v.n) return 0;
    PObj *o=f->o+id; *o=(PObj){v}; PD type=pd_get(v,"/Type");
    if (pd_is(type,"/Catalog")) cat=v;
    if (pd_is(type,"/XRef")) trailer=v;
    t=r; if (!pd_is(pd_tok(&t,0),"stream")) continue;
    while (t.i<n && (p[t.i]==32 || p[t.i]==9)) t.i++;
    if (t.i<n && p[t.i]==13) t.i++;
    if (t.i<n && p[t.i]==10) t.i++;
    int len=pd_index(pd_key(f,v,"/Length")),end=t.i;
    if (len>=0 && len<=n-t.i) end+=len;
    while (end<n && pd_white(p[end])) end++;
    if (end>n-9 || memcmp(p+end,"endstream",9)) {
      end=t.i;
      while (end<=n-9 && memcmp(p+end,"endstream",9)) end++;
      if (end>n-9) return 0;
      len=end-t.i;
      if (len && p[t.i+len-1]==10) len--;
      if (len && p[t.i+len-1]==13) len--;
    }
    o->raw=(PD){p+t.i,len},r.i=end+9;
  }
  if (r.err || pd_get(trailer,"/Encrypt").n) return 0;
  int count=f->n;
  FR(i,count) {
    PObj *o=f->o+i;
    if (!o->raw.n || !pd_is(pd_get(o->v,"/Type"),"/ObjStm")) continue;
    int k=pd_index(pd_key(f,o->v,"/N")),start=pd_index(pd_key(f,o->v,"/First"));
    if (k<1 || k>65535 || start<0) return 0;
    Buf d=pd_data(f,o,0,1<<26); o->keep=d.p;
    if (start>d.n || !d.p || (f->mem+=d.n)>MEM_MAX/4) return 0;
    Rd z={d.p,start};
    FR(j,k) {
      int id=pd_index(pd_tok(&z,0)),off=pd_index(pd_tok(&z,0));
      if (off<0 || off>=d.n-start || !pd_ensure(f,id)) return 0;
      PD v=pd_val(&(Rd){d.p,d.n,start+off});
      if (!f->o[id].v.n) f->o[id].v=v;
      if (pd_is(pd_get(v,"/Type"),"/Catalog")) cat=v;
    }
  }
  f->root=pd_key(f,trailer,"/Root"); if (!f->root.n) f->root=cat;
  return f->root.n && pd_budget>0;
}
static int pd_tree(PDF *f,PD ref,PPage state,int depth) {
  if (depth>48 || f->pages>=16384 || ++f->ops>65535) return io_limit();
  PD d=pd_deref(f,ref),res=pd_key(f,d,"/Resources"),box=pd_key(f,d,"/CropBox");
  if (res.n) state.res=res;
  if (!box.n) box=pd_key(f,d,"/MediaBox");
  if (box.n && pd_array(f,box,state.box,4)!=4) return 0;
  state.unit=CL(pd_number(f,d,"/UserUnit",state.unit),.01f,1000.f);
  state.rot=((int)pd_number(f,d,"/Rotate",state.rot)%360+360)%360;
  PD kids=pd_key(f,d,"/Kids");
  if (kids.n) {
    Rd r=pd_arr(kids); PD v;
    while ((v=pd_val(&r)).n) if (!pd_tree(f,v,state,depth+1)) return 0;
    return !r.err;
  }
  if (!pd_is(pd_get(d,"/Type"),"/Page")) return 0;
  float z=state.unit*(4.f/3),x=state.box[0],y=state.box[1],X=state.box[2],Y=state.box[3];
  float w=(X-x)*z,h=(Y-y)*z;
  if (!(w>0 && h>0 && w<=IMG_MAX && h<=IMG_MAX)) return io_limit();
  int turn=state.rot/90;
  state.w=ceilf((turn&1?h:w)-1e-4f),state.h=ceilf((turn&1?w:h)-1e-4f);
  state.m=(M[]){{z,0,0,-z,-z*x,z*Y},{0,z,z,0,-z*y,-z*x},{-z,0,0,z,z*X,-z*y},{0,-z,-z,0,z*Y,z*X}}[turn];
  state.contents=pd_get(d,"/Contents");
  if (!vg_valid(state.m) || !z_dim(state.w,state.h)) return 0;
  f->w=MAX(f->w,state.w),f->h=MAX(f->h,state.h);
  if (!z_dim(f->w,f->h) || (u64)f->w*f->h*(f->pages+1)>1ull<<33) return io_limit();
  return R_PUSH(f->page,f->pages,state);
}
static PD pd_abbr(PD v,const char *key,const char *alt) { PD d=pd_get(v,key); return d.n?d:pd_get(v,alt); }
static int pd_pred(PDF *f,PD d,u8 *p,int n) {
  int predictor=pd_number(f,d,"/Predictor",1); if (predictor<=1) return n;
  int w=pd_number(f,d,"/Columns",1),ch=pd_number(f,d,"/Colors",1),b=pd_number(f,d,"/BitsPerComponent",8);
  if (w<1 || w>65536 || ch<1 || ch>8 || b<1 || b>16) return 0;
  int row=(w*ch*b+7)/8,step=(ch*b+7)/8;
  if (predictor==2 && b==8 && n%row==0) {
    for (int y=0;y<n;y+=row) for (int x=step;x<row;x++) p[y+x]+=p[y+x-step];
    return n;
  }
  if (predictor<10 || predictor>15 || n%(row+1)) return 0;
  int h=n/(row+1);
  FR(y,h) {
    u8 *d=p+y*row,*s=d+y; int k=*s++;
    if (k>4) return 0;
    FR(x,row) d[x]=s[x]+z_pred(k,x>=step?d[x-step]:0,y?d[x-row]:0,x>=step&&y?d[x-row-step]:0);
  }
  return h*row;
}
static Buf pd_ascii(PD s,int a85,int max) {
  Buf b={0}; u64 v=0; int k=0;
  if (a85 && s.n>=2 && !memcmp(s.p,"<~",2)) s.p+=2,s.n-=2;
  FR(i,s.n) {
    int c=s.p[i]; if (pd_white(c)) continue;
    if (c==(a85?'~':'>')) break;
    if (a85 && c=='z' && !k) put32(&b,0);
    else if (a85 && c>=33 && c<=117) {
      v=v*85+c-33;
      if (++k==5) { if (v>0xffffffffu) goto fail; put32b(&b,v),k=0,v=0; }
    } else if (!a85 && pd_nib(c)>=0) {
      v=v*16+pd_nib(c); if (++k==2) put8(&b,v),k=0,v=0;
    } else goto fail;
    if (b.cap<0 || b.n>max) goto fail;
  }
  if (k && !a85) put8(&b,v*16);
  else if (k>1) { for (int j=k;j<5;j++) v=v*85+84; FR(j,k-1) put8(&b,v>>(24-8*j)); }
  else if (k) goto fail;
  if (b.cap>=0 && b.n<=max) return b;
fail: free(b.p); return (Buf){0};
}
static Buf pd_run(PD s,int max) {
  Buf b={0}; Rd r=pd_rd(s);
  while (r.i<r.n) {
    int x=rd8(&r); if (x==128) break;
    int n=x>128?257-x:x+1;
    const u8 *p=rdn(&r,x>128?1:n);
    if (!p || b.n>max-n || !z_room(&b,n)) return free(b.p),(Buf){0};
    if (x>128) memset(b.p+b.n,*p,n); else memcpy(b.p+b.n,p,n);
    b.n+=n;
  }
  return b;
}
static Buf pd_data(PDF *f,PObj *o,int *jpg,int max) {
  Buf b={0}; if (!io_ok() || !o || !o->raw.p) return b;
  PD s=o->raw,d=o->v; Rd filters=pd_arr(pd_deref(f,pd_abbr(d,"/Filter","/F"))),parms=pd_arr(pd_deref(f,pd_abbr(d,"/DecodeParms","/DP")));
  FR(i,8) {
    PD filter=pd_deref(f,pd_val(&filters)),params=pd_deref(f,pd_val(&parms));
    if (!filter.n) break;
    int fl=pd_is(filter,"/FlateDecode")||pd_is(filter,"/Fl");
    if (jpg && (pd_is(filter,"/DCTDecode")||pd_is(filter,"/DCT"))) { *jpg=1; break; }
    Buf z={0};
    if (fl || pd_is(filter,"/LZWDecode") || pd_is(filter,"/LZW")) {
      z.p=fl ? z_inflate(s.p,s.n,0,&z.n,max) : z_unlzw(s.p,s.n,8,1,&z.n,max);
      if (z.p && params.n) z.n=pd_pred(f,params,z.p,z.n);
    } else if (pd_is(filter,"/CCITTFaxDecode") || pd_is(filter,"/CCF")) {
      int w=pd_index(pd_deref(f,pd_abbr(d,"/Width","/W"))),h=pd_index(pd_deref(f,pd_abbr(d,"/Height","/H")));
      int k=pd_number(f,params,"/K",0),align=pd_is(pd_key(f,params,"/EncodedByteAlign"),"true");
      int inv=!pd_is(pd_key(f,params,"/BlackIs1"),"true");
      if (z_dim(w,h) && pd_number(f,params,"/Columns",w)==w && (w+7)/8*h<=max) {
        z.p=i2_fax(s.p,s.n,w,h,k,align,0,inv),z.n=(w+7)/8*h;
      }
    } else if (pd_is(filter,"/ASCII85Decode")||pd_is(filter,"/A85")) z=pd_ascii(s,1,max);
    else if (pd_is(filter,"/ASCIIHexDecode")||pd_is(filter,"/AHx")) z=pd_ascii(s,0,max);
    else if (pd_is(filter,"/RunLengthDecode")||pd_is(filter,"/RL")) z=pd_run(s,max);
    free(b.p),b=z;
    if (!b.p) return (Buf){0};
    s=(PD){b.p,b.n};
  }
  if (!b.p && s.n<=max) put(&b,s.p,s.n);
  if (b.cap<0) return free(b.p),(Buf){0};
  return b;
}
static int pd_channels(PDF *f,PD color) {
  if (pd_is(color,"/DeviceGray") || pd_is(color,"/G") || pd_is(color,"/CalGray")) return 1;
  if (pd_is(color,"/DeviceCMYK")||pd_is(color,"/CMYK")) return 4;
  if (pd_first(color)=='[') {
    Rd r=pd_arr(color); PD t=pd_val(&r);
    if (pd_is(t,"/ICCBased")) { int n=pd_number(f,pd_deref(f,pd_val(&r)),"/N",3); return CL(n,1,4); }
    if (pd_is(t,"/CalGray") || pd_is(t,"/Separation")) return 1;
  }
  return 3;
}
static u32 pd_rgba(const u8 *s,int n) {
  if (n==1) return RGBA(*s,*s,*s,255);
  if (n==4) return scale8(RGBA(255-s[0],255-s[1],255-s[2],255),255-s[3])|0xff000000;
  return RGBA(s[0],s[1],s[2],255);
}
static Img pd_pixels(PDF *f,PObj *o,PD res,u32 tint,int alpha) {
  Img m={0}; if (!o) return m;
  PD d=o->v;
  int w=pd_index(pd_deref(f,pd_abbr(d,"/Width","/W"))),h=pd_index(pd_deref(f,pd_abbr(d,"/Height","/H")));
  int stencil=pd_is(pd_abbr(d,"/ImageMask","/IM"),"true"),bits=pd_f(pd_deref(f,pd_abbr(d,"/BitsPerComponent","/BPC")),stencil?1:8);
  if (bits<1 || bits>16 || (bits&(bits-1)) || w<=0 || h<=0) return m;
  if (!z_dim(w,h) || (f->pixels+=(u64)w*h)>1ull<<31) return io_limit(),m;
  PD space=pd_deref(f,pd_abbr(d,"/ColorSpace","/CS"));
  if (pd_first(space)=='/') { PD c=pd_named(pd_key(f,res,"/ColorSpace"),space); if (c.n) space=pd_deref(f,c); }
  Rd r=pd_arr(space); PD model=pd_val(&r);
  int indexed=pd_is(model,"/Indexed") || pd_is(model,"/I"), ch=stencil||indexed?1:pd_channels(f,space),jpg=0;
  if (ch==2) return m;
  int pitch=(w*bits*ch+7)/8; if ((u64)pitch*h>MEM_MAX/2) return io_limit(),m;
  Buf b=pd_data(f,o,&jpg,MEM_MAX/2); if (!b.p) return m;
  float dec[8],key[8]; int nd=pd_array(f,pd_abbr(d,"/Decode","/D"),dec,8),nk=pd_array(f,pd_get(d,"/Mask"),key,8);
  if (jpg) {
    if (!jpg_read(b.p,b.n,&m) || m.w!=w || m.h!=h) goto fail;
    if (ch!=4 && nd>=2 && dec[0]>dec[1]) FR(i,w*h) m.p[i]^=0xffffff;
  } else {
    if (b.n<pitch*h || !(m=i2_img(w,h)).p) goto fail;
    u32 table[256]={0};
    if (indexed) {
      int nc=pd_channels(f,pd_deref(f,pd_val(&r))),hi=pd_index(pd_val(&r)); PD lookup=pd_val(&r); u8 pal[1024];
      if (nc==2 || hi<0 || hi>255) goto fail;
      int count=(hi+1)*nc;
      if (pd_objref(f,lookup) && pd_objref(f,lookup)->raw.p) {
        Buf z=pd_data(f,pd_objref(f,lookup),0,4096); if (z.n<count) { free(z.p); goto fail; }
        memcpy(pal,z.p,count),free(z.p);
      } else if (pd_string(pd_deref(f,lookup),pal,sizeof pal)<count) goto fail;
      FR(i,hi+1) table[i]=pd_rgba(pal+i*nc,nc);
    }
    int high=(1<<bits)-1;
    FR(y,h) FR(x,w) {
      u8 color[4]; const u8 *row=b.p+y*pitch; int transparent=nk==2*ch;
      FR(k,ch) {
        int bit=(x*ch+k)*bits;
        int v=bits==16 ? (int)i2_word(row+bit/8,2,1) : (row[bit/8]>>(8-bits-(bit&7)))&high;
        if (transparent && (v<key[2*k] || v>key[2*k+1])) transparent=0;
        color[k]=indexed ? (v&255) : (v*255+high/2)/high;
        if (nd>=2*ch && dec[2*k]>dec[2*k+1]) color[k]=255-color[k];
      }
      m.p[y*w+x]=transparent ? 0 : stencil ? *color ? 0 : tint : indexed ? table[*color] : pd_rgba(color,ch);
    }
  }
  free(b.p); b.p=0;
  if (!alpha) {
    PObj *mask=pd_objref(f,pd_get(d,"/SMask"));
    if (!mask) mask=pd_objref(f,pd_get(d,"/Mask"));
    if (mask) {
      Img a=pd_pixels(f,mask,res,~0u,1);
      if (a.p) {
        FR(y,h) FR(x,w) {
          u32 c=a.p[(y*a.h/h)*a.w+x*a.w/w];
          m.p[y*w+x]=(m.p[y*w+x]&0xffffff)|(c&255)<<24;
        }
        free(a.p);
      } else f->lost=1;
    }
  }
  return m;
fail: free(b.p),free(m.p); return (Img){0};
}
typedef struct PDClip { Shape s; Box box; u8 *mask; struct PDClip *parent,*next; } PDClip;
typedef struct { PD name; Paint p; } AIFill;
typedef struct { AIFill *g; int n,compound,op,even,lock,hide,text; Paint save; } AIRead;
typedef struct PDFont PDFont;
typedef struct {
  M m,tm,tl; Paint p[2]; float a[2],width,size,scale,word,track,rise,lead; int mode,render; PDClip *clip; PDFont *font; LineStyle stroke;
} PDState;
typedef struct {
  PDF *f; int page,layer,depth,tag,force; PDClip *clips; PDFont *fonts; M base; char layername[24]; Shape text; AIRead *ai;
} PDraw;
static u32 pd_rgb(float *a,int n) {
  u8 b[4]; FR(i,n) b[i]=(int)(CL(a[i],0.f,1.f)*255+.5f);
  return pd_rgba(b,n);
}
static u32 pd_stop(PDF *f,PD d,const char *tag,u32 fallback) {
  float v[4]; int n=pd_array(f,pd_get(d,tag),v,4);
  return n==1 || n==3 || n==4 ? pd_rgb(v,n) : fallback;
}
static Paint pd_gradient(PDF *f,PD d,M m) {
  float a[6]={0}; int kind=pd_number(f,d,"/ShadingType",0),count=pd_array(f,pd_get(d,"/Coords"),a,6);
  PD func=pd_key(f,d,"/Function"); int type=pd_number(f,func,"/FunctionType",-1);
  Paint p={0}; if ((kind!=2 && kind!=3) || count!=(kind==2?4:6)) return p;
  p.kind=kind==2?P_LINEAR:P_RADIAL;
  if (kind==2) p.g=mul(m,(M){a[2]-a[0],a[3]-a[1],a[1]-a[3],a[2]-a[0],a[0],a[1]});
  else p.g=mul(m,(M){a[5],0,0,a[5],a[3],a[4]});
  if (!vg_valid(p.g)) return (Paint){0};
  if (type==3) {
    float bounds[PX]; int n=pd_array(f,pd_get(func,"/Bounds"),bounds,PX);
    Rd r=pd_arr(pd_key(f,func,"/Functions")); PD v; int i=0;
    while ((v=pd_val(&r)).n && i<4096) {
      v=pd_deref(f,v);
      if (!i) p.c[0]=pd_stop(f,v,"/C0",0xff000000);
      p.c[1]=pd_stop(f,v,"/C1",~0u);
      if (i<n) p.at[p.n]=(int)(CL(bounds[i],0.f,1.f)*255+.5f),p.cx[p.n++]=p.c[1];
      i++;
    }
  } else if (type==2) p.c[0]=pd_stop(f,func,"/C0",0xff000000),p.c[1]=pd_stop(f,func,"/C1",~0u);
  else f->lost=1,p=f_solid(0xff000000);
  return p;
}
static Paint pd_apply(Paint p,float alpha,M m) {
  if (p.kind>=P_LINEAR) p.g=mul(inv(m),p.g);
  FR(i,2) p.c[i]=vg_al(p.c[i],alpha);
  FR(i,p.n) p.cx[i]=vg_al(p.cx[i],alpha);
  return p;
}
static Box pd_rectbox(const Shape *s) {
  if (s->nn!=4) return f_nil;
  V a[4]; Box b=f_nil;
  FR(i,4) {
    Node p=s->n[i];
    if ((i && p.brk) || p.ix || p.iy || p.ox || p.oy) return f_nil;
    a[i]=app(s->m,(V){p.x,p.y}),b=f_ext(b,a[i]);
  }
  FR(i,4) {
    V x=a[i],y=a[(i+1)&3],z=a[(i+2)&3];
    if ((x.x!=y.x && x.y!=y.y) || x.x==z.x || x.y==z.y) return f_nil;
  }
  return b;
}
static int pd_contains(Box a,Box b) {
  return a.a.x<=b.a.x && a.a.y<=b.a.y && a.b.x>=b.b.x && a.b.y>=b.b.y;
}
static int pd_clip(PDraw *d,PDState *g,Shape *path,int nonzero) {
  if (path->nn<2) return 1;
  int n=0; for (PDClip *p=g->clip;p;p=p->parent) if (++n>=48) return 0;
  PDClip *c=calloc(1,sizeof *c); if (!c) return 0;
  c->s=*path,c->s.m=g->m,c->s.fill=f_solid(~0u),c->s.line=(Paint){0},c->s.alpha=1,c->s.closed=1,c->s.nonzero=nonzero;
  c->box=pd_rectbox(&c->s);
  if (pd_contains(c->box,(Box){{0,0},{D.w,D.h}})) return free(c),1;
  if (!pd_mem(d->f,sizeof(Node)*path->nn+sizeof *c)) return free(c),0;
  c->s.n=malloc(sizeof(Node)*path->nn); if (!c->s.n) return free(c),0;
  memcpy(c->s.n,path->n,sizeof(Node)*path->nn);
  c->next=d->clips,c->parent=g->clip,d->clips=g->clip=c;
  return 1;
}
static int pd_mask(PDraw *d,PDClip *c) {
  if (!c || c->mask) return 1;
  if (!pd_mask(d,c->parent) || !pd_mem(d->f,(u64)D.w*D.h) || !(c->mask=r_mask(0))) return 0;
  Surf s=r_surf(D.w,MIN(D.h,128)); if (!s.p) return 0;
  for (int y=0;y<D.h;y+=s.h) {
    int n=MIN(D.h-y,s.h)*D.w; memset(s.p,0,s.w*s.h*4);
    shapes_draw(&c->s,1,(M){1,0,0,1,0,-y},1,0,&s);
    if (!io_ok()) return free(s.p),0;
    FR(i,n) {
      int a=s.p[i]>>24,j=y*D.w+i;
      c->mask[j]=c->parent ? (a*c->parent->mask[j]+127)/255 : a;
    }
  }
  return free(s.p),1;
}
static Cel *pd_layer(PDraw *d,PDState *g,int kind) {
  if (!io_ok() || !pd_mask(d,g->clip) || j_full()) return 0;
  u8 *mask=g->clip?g->clip->mask:0;
  const char *label=*d->layername?d->layername:kind==L_VECTOR?"Paths":"Image";
  int op=kind==L_RASTER?(int)(255*g->a[0]+.5f):255;
  int i=MAX(0,d->layer+(d->force||kind==L_RASTER)); d->force=0;
  for (;i<CS.nl;i++) {
    Layer *l=CS.l+i;
    if (l->kind==kind && l->mask==mask && l->op==op && l->blend==g->mode && !strcmp(l->name,label)) break;
  }
  if (i==CS.nl) {
    if (!pd_mem(d->f,(u64)TW*TH*sizeof(Tile *)) || i>=9999) return 0;
    Layer *l=j_lay(kind,label,0,g->mode,op,!d->ai || !d->ai->hide);
    if (!l || !io_ok()) return 0;
    if(d->ai)l->lock=d->ai->lock;
    if (mask) ++*SELH(mask),l->mask=mask;
  }
  Layer *l=CS.l+i; if (!l->k || !l->nk) return 0;
  Key *k=l->k+l->nk-1; d->layer=i;
  if (k->f!=d->page) {
    if (!pd_mem(d->f,(u64)TW*TH*sizeof(Tile *)) || !(k=j_key(l,d->page))) return 0;
  }
  return k->c;
}
static int pd_add(PDraw *d,PDState *g,Shape *s) {
  if (!vg_valid(s->m) || !vg_valid(s->fill.g) || !vg_valid(s->line.g) || s->nn>1<<20 ||
      (++d->f->shapes)>131072 || (u64)(d->f->nodes+=s->nn)*sizeof(Node)+(u64)d->f->shapes*sizeof(Shape)>(MEM_MAX/8-(1<<22))) return shape_free(s),0;
  PDState k=*g;
  if (k.clip) {
    Box b=f_box(s,ID,0,0);
    while (k.clip && pd_contains(k.clip->box,b)) k.clip=k.clip->parent;
  }
  Cel *c=pd_layer(d,&k,L_VECTOR); if (!c) return shape_free(s),0;
  if(s->kind==S_TEXT && !s->line.kind)f_typeedge(c,s,s->width);
  if (!io_ok() || !R_PUSH(c->s,c->ns,*s)) return shape_free(s),0;
  return 1;
}
static int pd_path(PDraw *d,PDState *g,Shape *s,int fill,int stroke,int nonzero) {
  Shape q=*s; s->n=0,s->nn=0;
  q.m=g->m,q.width=CL(g->width,.01f,1e4f),q.alpha=1,q.nonzero=nonzero;
  if (fill) q.fill=pd_apply(g->p[0],g->a[0],q.m);
  if (stroke) q.stroke=g->stroke,q.line=pd_apply(g->p[1],g->a[1],q.m);
  if (d->text.kind) {
    q.kind=S_TEXT,q.size=d->text.size,q.font=d->text.font,q.align=d->text.align,q.track=d->text.track,q.leading=d->text.leading;
    q.text=d->text.text,q.width=d->text.width;
    if (!fill) q.fill=q.line;
    q.line=(Paint){0},d->text=(Shape){0};
    if (q.font<T_FACES) free(q.n),q.n=0,q.nn=0;
    else FR(i,q.nn) { Node *p=q.n+i; p->x/=q.size,p->y/=q.size,p->ix/=q.size,p->iy/=q.size,p->ox/=q.size,p->oy/=q.size; }
  } else if (q.nn<2 || !(q.fill.kind || q.line.kind)) return free(q.n),1;
  return pd_add(d,g,&q);
}
static int pd_place(PDraw *d,PDState *g,PD res,PObj *o) {
  Img m=pd_pixels(d->f,o,res,g->p[0].c[0],0);
  if (!m.p) return d->f->lost=1,io_ok();
  M a=mul(g->m,(M){1.f/m.w,0,0,-1.f/m.h,0,1});
  Cel *c=vg_valid(a)?pd_layer(d,g,L_RASTER):0;
  if (!c) return free(m.p),0;
  return vg_stamp(c,m,a);
}
static PD pd_res(PDF *f,PD r,const char *type,PD name) { return pd_named(pd_key(f,r,type),name); }
static int pd_blend(PD name) {
  if (pd_first(name)=='[') { Rd a=pd_arr(name); name=pd_tok(&a,0); }
  FR(i,B_N) if (pd_modes[i] && name.n && pd_is((PD){name.p+1,name.n-1},pd_modes[i])) return i;
  return 0;
}
struct PDFont { PDFont *next; PD dict; int n,style,def; u32 *map; u16 *width; Buf file,gids; TFont face; };
static u32 pd_hexcode(PD a) {
  u8 s[4]; int n=pd_string(a,s,4); u32 x=0; FR(i,n) x=x<<8|s[i];
  if (n==4 && x>>26==54 && ((x>>10)&63)==55) x=65536+((x>>16&1023)<<10)+(x&1023);
  return x;
}
static void pd_cmap(PDFont *font,Buf b) {
  Rd r={b.p,b.n}; int count=0; PD tok;
  while ((tok=pd_tok(&r,0)).n) {
    int range=pd_is(tok,"beginbfrange");
    if (!range && !pd_is(tok,"beginbfchar")) { count=pd_index(tok); continue; }
    if (count<1 || count>65536) continue;
    FR(i,count) {
      u32 start=pd_hexcode(pd_tok(&r,0)),end=range ? pd_hexcode(pd_tok(&r,0)) : start;
      PD val=pd_tok(&r,0); int arr=pd_first(val)=='['; Rd t=pd_arr(val);
      if (end>=(u32)font->n || end<start || (pd_budget-=end-start+1)<0) return;
      u32 code=arr?0:pd_hexcode(val);
      for (u32 k=start;k<=end;k++) font->map[k]=arr ? pd_hexcode(pd_tok(&t,0)) : code++;
    }
  }
}
static u32 pd_char(PDFont *font,int id);
static void pd_glyphs(PDFont *font) {
  TCff *c=&font->face.cff;
  Rd r=c->data; int custom=c->set>=3,wide=font->n==65536;
  if (custom) r.i=c->set;
  int fmt=custom ? rd8(&r) : -1;
  u16 *out=font->width+font->n,map[229]={0};
  if (!wide) {
    const char *s="¡¢£⁄¥ƒ§¤'“«‹›ﬁﬂ–†‡·¶•‚„”»…‰¿`´ˆ˜¯˘˙¨˚¸˝˛ˇ—ÆªŁØŒºæıłøœß¹¬µ™Ð½±Þ¼÷¦°þ¾²®−ð×³©ÁÂÄÀÅÃÇÉÊËÈÍÎÏÌÑÓÔÖÒÕŠÚÛÜÙÝŸŽáâäàåãçéêëèíîïìñóôöòõšúûüùýÿž";
    for (int i=1;i<229;i++) map[i]=i==8?8217:i==65?8216:i<=95?(u32)(i+31):utf_read(&s);
  }
  for (int g=1;g<c->chars.n && !r.err;) {
    int k=custom?rd16b(&r):g,n=fmt==1?rd8(&r):fmt==2?rd16b(&r):0;
    if (n>=c->chars.n-g || n>65535-k) return;
    for (;n>=0;n--,g++,k++) {
      if (wide) out[k]=g;
      else if (k<229) {
        FR(i,256) if (map[k]==pd_char(font,i)) out[i]=g;
        if (k==8 && !out[39]) out[39]=g;
        if (k==65 && !out[96]) out[96]=g;
      }
    }
  }
  if (!wide && c->enc>=2 && c->enc<r.n) {
    r.i=c->enc; int kind=rd8(&r)&127,num=rd8(&r),g=1;
    FR(i,num) {
      int start=rd8(&r),n=kind==1?rd8(&r):0;
      if (r.err || start+n>255 || g+n>=c->chars.n) break;
      for (int j=0;j<=n;j++) if (!out[start+j]) out[start+j]=g+j;
      g+=n+1;
    }
  }
}
static PDFont *pd_font(PDraw *d,PD ref) {
  PDF *f=d->f; PD dict=pd_deref(f,ref); if (!dict.n) return 0;
  for (PDFont *t=d->fonts;t;t=t->next) if (dict.p==t->dict.p) return t;
  PD list=pd_key(f,dict,"/DescendantFonts"); Rd x=pd_arr(list); int two=!!list.n, n=two?65536:256;
  PD obj=two?pd_deref(f,pd_val(&x)):dict, base=pd_key(f,dict,"/BaseFont");
  if (!pd_mem(f,sizeof(PDFont)+8*n)) return 0;
  PDFont *font=calloc(1,sizeof *font); if (!font) return 0;
  font->map=calloc(n,8); if (!font->map) return free(font),(PDFont *)0;
  font->width=(u16 *)(font->map+n),font->n=n,font->dict=dict,font->next=d->fonts,d->fonts=font;
  char name[128]={0}; if (base.n) memcpy(name,base.p,MIN(base.n,127));
  font->style=strstr(name,"Courier") ? 6 : strstr(name,"Bold") ? 1 : strstr(name,"Italic")||strstr(name,"Oblique") ? 2 : 0;
  font->def=CL((int)pd_number(f,obj,"/DW",two?1000:0),0,10000);
  Rd widths=pd_arr(pd_key(f,obj,two?"/W":"/Widths"));
  int id=two?0:CL((int)pd_number(f,obj,"/FirstChar",0),0,255);
  if (!two) {
    PD val; while (id<n && (val=pd_val(&widths)).n) font->width[id++]=CL((int)pd_f(pd_deref(f,val),0),0,10000);
  } else while (widths.i<widths.n) {
    id=pd_index(pd_val(&widths)); if (id<0 || id>=n) break;
    PD q=pd_deref(f,pd_val(&widths));
    if (pd_first(q)=='[') {
      Rd r=pd_arr(q); PD v;
      while (id<n && (v=pd_val(&r)).n) font->width[id++]=CL((int)pd_f(v,0),0,10000);
    } else {
      int end=pd_index(q),w=pd_f(pd_val(&widths),0); w=CL(w,0,10000);
      if (end<id || end>=n || (pd_budget-=end-id+1)<0) break;
      while (id<=end) font->width[id++]=w;
    }
  }
  Buf map=pd_data(f,pd_objref(f,pd_get(dict,"/ToUnicode")),0,1<<22);
  if (map.p) pd_cmap(font,map),free(map.p);
  PD fd=pd_key(f,obj,"/FontDescriptor");
  font->file=pd_data(f,pd_objref(f,pd_get(fd,"/FontFile2")),0,1<<24);
  if (!font->file.p) font->file=pd_data(f,pd_objref(f,pd_get(fd,"/FontFile3")),0,1<<24);
  if (font->file.p) {
    TFont *t=&font->face; Rd r={font->file.p,font->file.n};
    if (r.n && (r.p[0]==1 || r.p[0]==2)) {
      if (t_cff(&t->cff,r)) t->ng=t->cff.chars.n,t->em=1000;
    } else if (!t_face(t,r,0,"Embedded") &&
      (t->em<16 || t->em>16384 || !t->ng || !t->glyf.n || (unsigned)t->longloc>1 || t->loca.n<(t->ng+1)*(t->longloc?4:2))) t->ng=0;
    if (t->ng && t->cff.chars.n) pd_glyphs(font);
    if (t->ng) {
      font->gids=pd_data(f,pd_objref(f,pd_get(obj,"/CIDToGIDMap")),0,131072);
      t->id=crc(font->file.p,font->file.n)|0x80000000;
    }
    if (!pd_mem(f,(u64)font->file.n+font->gids.n)) return 0;
  }
  return font;
}
static u32 pd_char(PDFont *font,int id) {
  static const u16 win[]={8364,0,8218,402,8222,8230,8224,8225,710,8240,352,8249,338,0,381,0,0,8216,8217,8220,8221,8226,8211,8212,732,8482,353,8250,339,0,382,376};
  u32 u=font && font->map[id] ? font->map[id] : id>=128 && id<160 ? win[id-128] : (u32)id;
  return u<32 || u>0x10ffff || (u>=0xd800 && u<=0xdfff) ? 0xfffd:u;
}
static float pd_adv(PDFont *font,int id,u32 u) {
  if (font && (font->width[id] || font->def)) return (font->width[id]?font->width[id]:font->def)/1000.f;
  if (font && font->style==6) return .6f;
  if (u>=128) return .58f;
  return strchr("iIl!|.,:;' ",u)?.26f : strchr("ftjr()[]",u)?.335f : strchr("mwMW@",u)?.84f : u>='A'&&u<='Z'?.685f:.55f;
}
static int pd_runtext(PDraw *d,PDState *g,Shape *q,float x,int stroke) {
  float scale=g->scale;
  char *t=realloc(q->text,strlen(t_str(q))+1); if(t) q->text=t;
  if (q->nn) q->font=g->font->face.id;
  else {
    float w=0; t_layout(q,ID,T_MAX,&w,0); if (w>0 && x>0) scale*=CL(x*g->size/w,.05f,20.f);
  }
  q->m=mul(g->m,mul(g->tm,(M){scale,0,0,-1,0,g->rise})),q->fill=pd_apply(g->p[stroke],g->a[stroke],q->m);
  return pd_add(d,g,q);
}
static int pd_words(PDraw *d,PDState *g,PD text) {
  PDFont *font=g->font; int wide=font && font->n>256,draw=(g->render&3)!=3,stroke=(g->render&3)==1;
  if (!draw || g->size<=0) return 1;
  Rd r=pd_arr(text); PD t; float x=0; Shape q={.kind=S_TEXT,.size=g->size,.alpha=1,.font=font?font->style:0}; int n=0;
  while ((t=pd_tok(&r,0)).n) {
    if (*t.p!='<' && *t.p!='(') { x-=pd_f(t,0)*.001f; continue; }
    if (t.n>1<<20) return shape_free(&q),0;
    u8 *a=malloc(t.n); if (!a) return shape_free(&q),0;
    int len=pd_string(t,a,t.n);
    for (int i=0;i+wide<len;) {
      int id=wide?a[i]*256+a[i+1]:a[i]; i+=wide+1;
      u32 u=pd_char(font,id);
      if (!n && !(q.text=malloc(1024))) return free(a),shape_free(&q),0;
      n+=utf_write(q.text+n,u),q.text[n]=0;
      if (font && font->face.ng) {
        int gly=font->face.cff.chars.n ? font->width[font->n+id] : wide ? id : 0;
        if (!gly && !wide && font->face.nc) gly=t_find(&font->face,u);
        if (wide && id<font->gids.n/2) gly=i2_word(font->gids.p+id*2,2,1);
        if (!gly && !wide && font->face.nc) gly=t_find(&font->face,id);
        if (gly>0 && gly<font->face.ng) t_outline(&q,&font->face,gly,x,0);
        if (q.nn>1<<20 || !io_ok()) return free(a),shape_free(&q),0;
      }
      x+=pd_adv(font,id,u)+(g->track+(u==32?g->word:0))/g->size;
      if (n>1019) {
        if (!pd_runtext(d,g,&q,x,stroke)) return free(a),0;
        g->tm=mul(g->tm,(M){1,0,0,1,x*g->size*g->scale,0}),x=0,n=0;
        q=(Shape){.kind=S_TEXT,.size=g->size,.alpha=1,.font=font?font->style:0};
      }
    }
    free(a);
  }
  if (n && !pd_runtext(d,g,&q,x,stroke)) return 0;
  g->tm=mul(g->tm,(M){1,0,0,1,x*g->size*g->scale,0});
  return vg_valid(g->tm);
}
static int pd_exec(PDraw *d,PDState g,PD res,Rd r,int depth);
static int pd_xobject(PDraw *d,PDState g,PD res,PD name,int depth) {
  PDF *f=d->f; PObj *o=pd_objref(f,pd_res(f,res,"/XObject",name));
  if (!o) return f->lost=1,1;
  PD type=pd_get(o->v,"/Subtype");
  if (pd_is(type,"/Image")) return pd_place(d,&g,res,o);
  if (!pd_is(type,"/Form")) return f->lost=1,1;
  if (depth>=24) return 0;
  PD inner=pd_key(f,o->v,"/Resources");
  g.m=mul(g.m,pd_matrix(f,o->v)); if (!vg_valid(g.m)) return 0;
  Buf code=pd_data(f,o,0,1<<26); if (!code.p && o->raw.n) return f->lost=1,1;
  int ok=pd_exec(d,g,inner.n?inner:res,(Rd){code.p,code.n},depth+1);
  return free(code.p),ok;
}
static int pd_inline(PDraw *d,PDState *g,PD res,Rd *r) {
  int start=r->i; PD t;
  while ((t=pd_tok(r,0)).n && !pd_is(t,"ID")) {}
  if (!t.n || r->i>=r->n) return 0;
  Buf dict={0}; put(&dict,"<< ",3),put(&dict,r->p+start,r->i-2-start),put(&dict," >>",3);
  if (r->p[r->i]==13 && r->i<r->n-1 && r->p[r->i+1]==10) r->i++;
  int i=++r->i;
  while (i<r->n-2 && !(pd_white(r->p[i]) && r->p[i+1]=='E' && r->p[i+2]=='I' && (i+3==r->n || pd_white(r->p[i+3])))) i++;
  PObj im={{dict.p,dict.n},{r->p+r->i,i-r->i}};
  int ok=dict.cap>=0 && i<r->n-2 && pd_place(d,g,res,&im);
  return r->i=MIN(i+3,r->n),free(dict.p),ok;
}
static void pd_rect(Shape *s,float x,float y,float w,float h) {
  vg_node(s,(V){x,y},1),vg_node(s,(V){x+w,y},0),vg_node(s,(V){x+w,y+h},0),vg_node(s,(V){x,y+h},0),s->closed=1;
}
static int pd_shade(PDraw *d,PDState g,PD res,PD name) {
  PD sh=pd_first(name)=='<'?name:pd_deref(d->f,pd_res(d->f,res,"/Shading",name));
  g.p[0]=pd_gradient(d->f,sh,g.m);
  if (!g.p[0].kind) return d->f->lost=1,1;
  Shape p={0}; int nz=1;
  if (g.clip) {
    p=g.clip->s,p.n=malloc(p.nn*sizeof(Node)); if (!p.n) return 0;
    memcpy(p.n,g.clip->s.n,p.nn*sizeof(Node)),g.m=p.m,nz=p.nonzero,g.clip=g.clip->parent;
  } else pd_rect(&p,0,0,D.w,D.h),g.m=ID;
  return pd_path(d,&g,&p,1,0,nz);
}
static float pd_limit(float v) { return v==4?0:CL(v,1.f,1e4f); }
static void pd_dash(PDF *f,LineStyle *p,PD list,float offset) {
  if (pd_first(list)!='[') return;
  Rd r=pd_arr(list); PD a; int n=0; float len=0;
  while ((a=pd_val(&r)).n) {
    if (n==8) { f->lost=1; break; }
    float v=pd_f(pd_deref(f,a),0);
    p->dash[n++]=CL(v,0.f,1e6f),len+=p->dash[n-1];
  }
  p->n=len>0?n:0,p->offset=p->n?CL(offset,-1e6f,1e6f):0;
}
static void pd_ext(PDF *f,PDState *g,PD a) {
  g->a[0]=CL(pd_number(f,a,"/ca",g->a[0]),0.f,1.f),g->a[1]=CL(pd_number(f,a,"/CA",g->a[1]),0.f,1.f);
  g->width=pd_number(f,a,"/LW",g->width); PD bm=pd_key(f,a,"/BM");
  if (bm.n) g->mode=pd_blend(bm);
  LineStyle *p=&g->stroke; PD a0=pd_key(f,a,"/LC"),a1=pd_key(f,a,"/LJ"),a2=pd_key(f,a,"/ML"),dash=pd_key(f,a,"/D");
  if (a0.n) p->cap=pd_tip(pd_f(a0,0));
  if (a1.n) p->join=pd_tip(pd_f(a1,0));
  if (a2.n) p->limit=pd_limit(pd_f(a2,10));
  if (dash.n) {
    Rd r=pd_arr(dash); PD list=pd_deref(f,pd_val(&r));
    pd_dash(f,p,list,pd_f(pd_deref(f,pd_val(&r)),0));
  }
  PD sm=pd_get(a,"/SMask"); if (sm.n && !pd_is(sm,"/None")) f->lost=1;
}
static int pd_mark(PDraw *d,PD label,PD attr) {
  if (pd_is(label,"/PaintLayer")) {
    int n=pd_string(pd_get(attr,"/Name"),(u8 *)d->layername,23);
    d->layername[n]=0,d->force=1; return 1;
  }
  PD text=pd_get(attr,"/PaintText");
  if (text.n) {
    Shape *s=&d->text; free(s->text),*s=(Shape){.kind=S_TEXT};
    char atext[T_MAX+1]; int n=pd_string(text,(u8 *)atext,T_MAX);
    s->text=t_copy(atext,n);
    Rd a=pd_arr(pd_get(attr,"/PaintType")); PD id=pd_tok(&a,0);
    FR(k,id.n) if (pd_digit(id.p[k])) s->font=s->font*10+id.p[k]-48;
    s->size=pd_f(pd_tok(&a,0),12),s->size=CL(s->size,.01f,1e4f);
    int align=pd_f(pd_tok(&a,0),0); s->align=CL(align,0,2);
    s->track=pd_f(pd_tok(&a,0),0),s->leading=pd_f(pd_tok(&a,0),0);
    s->width=pd_f(pd_tok(&a,0),0);
    s->track=CL(s->track,-1.f,1.f),s->leading=CL(s->leading,0.f,5.f);
    return 2;
  }
  return 0;
}
#include "ai.h"
static int pd_exec(PDraw *d,PDState g,PD res,Rd r,int depth) {
  PDF *f=d->f; PDState *stack=0;
  PD a[48],op; int n=0,ns=0,marks[64],nm=0,clip=0,first=0,ok=0; Shape path={0};
  while ((op=pd_tok(&r,0)).n) {
    int c=*op.p;
    if (c=='/' || c=='<' || c=='(' || c=='[' || c=='-' || c=='+' || c=='.' || pd_digit(c) || pd_is(op,"true") || pd_is(op,"false") || pd_is(op,"null")) {
      if (n<LEN(a)) a[n++]=op;
      continue;
    }
    if (!io_ok() || ++f->ops>2000000 || path.nn>1<<20 || f->mem>MEM_MAX/2) { io_limit(); goto done; }
    float v[6]={0}; FR(i,MIN(n,6)) v[i]=pd_f(a[i],0);
    if(d->ai) {
      if(pd_is(op,"dup") && n>0 && n<LEN(a)){a[n]=a[n-1];n++;continue;}
      int q=ai_op(d,&g,&path,&op,a,n,v,&r,first);
      if(q<0)goto done;
      if(q){n=0;continue;}
      c=*op.p;
    }
#define PD_OP(s) pd_is(op,s)
    if (PD_OP("q")) { if (ns>=256 || !R_PUSH(stack,ns,g)) goto done; }
    else if (PD_OP("Q")) { if (ns) g=stack[--ns]; }
    else if (PD_OP("cm") && n==6) {
      g.m=mul(g.m,(M){v[0],v[1],v[2],v[3],v[4],v[5]}); if (!vg_valid(g.m)) goto done;
    } else if (PD_OP("w")) g.width=fabsf(v[0]);
    else if (PD_OP("J") || PD_OP("setlinecap")) g.stroke.cap=pd_tip(v[0]);
    else if (PD_OP("j") || PD_OP("setlinejoin")) g.stroke.join=pd_tip(v[0]);
    else if (PD_OP("M")) g.stroke.limit=pd_limit(v[0]);
    else if (PD_OP("d") && n==2) pd_dash(f,&g.stroke,a[0],v[1]);
    else if (PD_OP("gs") && n) pd_ext(f,&g,pd_deref(f,pd_res(f,res,"/ExtGState",a[0])));
    else if (PD_OP("m")) first=path.nn,vg_node(&path,(V){v[0],v[1]},1);
    else if (PD_OP("l")) vg_node(&path,(V){v[0],v[1]},!path.nn);
    else if (PD_OP("c")) vg_cubic(&path,(V){v[0],v[1]},(V){v[2],v[3]},(V){v[4],v[5]});
    else if (PD_OP("v") && path.nn) {
      Node p=path.n[path.nn-1]; vg_cubic(&path,(V){p.x,p.y},(V){v[0],v[1]},(V){v[2],v[3]});
    } else if (PD_OP("y")) vg_cubic(&path,(V){v[0],v[1]},(V){v[2],v[3]},(V){v[2],v[3]});
    else if (PD_OP("h")) vg_close(&path,first);
    else if (PD_OP("re")) first=path.nn,pd_rect(&path,v[0],v[1],v[2],v[3]);
    else if (PD_OP("W") || PD_OP("W*")) clip=op.n;
    else if (PD_OP("n")||PD_OP("S")||PD_OP("s")||PD_OP("F")||PD_OP("f")||PD_OP("f*")||PD_OP("B")||PD_OP("B*")||PD_OP("b")||PD_OP("b*")) {
      if (c=='s' || c=='b') vg_close(&path,first);
      PDState k=g;
      if (clip && !pd_clip(d,&g,&path,clip==1)) goto done;
      if (c!='n' && !pd_path(d,&k,&path,(c|32)!='s',(c|32)!='f',op.n==1)) goto done;
      free(path.n),path=(Shape){0},first=clip=0;
    } else if (PD_OP("rg")||PD_OP("RG")||PD_OP("g")||PD_OP("G")||PD_OP("k")||PD_OP("K")) {
      g.p[c<'a']=f_solid(pd_rgb(v,(c|32)=='g'?1:(c|32)=='k'?4:3));
    } else if (PD_OP("sc")||PD_OP("SC")||PD_OP("scn")||PD_OP("SCN")) {
      if (n && pd_first(a[n-1])=='/') {
        PD pat=pd_deref(f,pd_res(f,res,"/Pattern",a[n-1]));
        g.p[c<'a']=pd_gradient(f,pd_key(f,pat,"/Shading"),mul(d->base,pd_matrix(f,pat)));
        if (!g.p[c<'a'].kind) f->lost=1;
      } else if (n==1 || n==3 || n==4) g.p[c<'a']=f_solid(pd_rgb(v,n));
    } else if ((PD_OP("sh") || PD_OP("shfill")) && n) { if (!pd_shade(d,g,res,a[0])) goto done; }
    else if (PD_OP("Do") && n) { if (!pd_xobject(d,g,res,a[0],depth)) goto done; }
    else if (PD_OP("BI")) { if (!pd_inline(d,&g,res,&r)) goto done; }
    else if (PD_OP("BT")) g.tm=g.tl=ID;
    else if (PD_OP("Tf") && n==2) g.font=pd_font(d,pd_res(f,res,"/Font",a[0])),g.size=CL(fabsf(v[1]),.001f,1e4f);
    else if (PD_OP("Tc")) g.track=v[0];
    else if (PD_OP("Tw")) g.word=v[0];
    else if (PD_OP("Ts")) g.rise=v[0];
    else if (PD_OP("TL")) g.lead=v[0];
    else if (PD_OP("Tr")) g.render=(int)v[0]&7;
    else if (PD_OP("Tz")) g.scale=CL(v[0]/100,-1000.f,1000.f);
    else if (PD_OP("Tm") && n==6) g.tm=g.tl=(M){v[0],v[1],v[2],v[3],v[4],v[5]};
    else if (PD_OP("Td")||PD_OP("TD")) {
      if (PD_OP("TD")) g.lead=-v[1];
      g.tm=g.tl=mul(g.tl,(M){1,0,0,1,v[0],v[1]});
    } else if (PD_OP("T*")||PD_OP("'")||PD_OP("\"")||PD_OP("Tj")||PD_OP("TJ")) {
      if (c=='"') g.word=v[0],g.track=v[1];
      if (c!='T' || PD_OP("T*")) g.tm=g.tl=mul(g.tl,(M){1,0,0,1,0,-g.lead});
      if (n && !pd_words(d,&g,a[n-1])) goto done;
    } else if (PD_OP("BDC")||PD_OP("BMC")) {
      if (nm>=LEN(marks)) goto done;
      marks[nm++]=n==2?pd_mark(d,a[0],a[1]):0;
    } else if (PD_OP("EMC") && nm) {
      int mark=marks[--nm];
      if (mark==1) *d->layername=0,d->force=1;
      if (mark==2) free(d->text.text),d->text=(Shape){0};
    }
#undef PD_OP
    n=0;
  }
  ok=io_ok() && !r.err && pd_budget>0;
done: free(stack),free(path.n); return ok;
}
static int pd_page_end(PDraw *d) {
  PDF *f=d->f;
  FR(i,CS.nl) {
    Layer *l=CS.l+i; if (!l->nk) continue;
    Key *k=l->k+l->nk-1;
    if (k->f!=d->page || !k->c) continue;
    if (l->kind==L_VECTOR) {
      if (!k->c->ns) continue;
      vec_cache(k->c);
    } else {
      int j=0; while (j<TW*TH && !k->c->t[j]) j++;
      if (j==TW*TH) continue;
    }
    if (!io_ok() || j_full()) return 0;
    if (d->page+1<CS.nf && (!pd_mem(f,(u64)TW*TH*sizeof(Tile *)) || !j_key(l,d->page+1))) return 0;
  }
  return 1;
}
static int pd_execute(PDraw *d,PPage p,Rd code) {
  d->layer=-1,d->base=p.m,d->force=0,*d->layername=0,free(d->text.text),d->text=(Shape){0};
  PDState g={.m=p.m,.tm=ID,.tl=ID,.p={f_solid(0xff000000),f_solid(0xff000000)},.a={1,1},.width=1,.size=12,.scale=1,.stroke={.cap=1,.join=1,.limit=10}};
  int ok=pd_exec(d,g,p.res,code,0);
  free(d->text.text),d->text=(Shape){0};
  while (d->clips) { PDClip *c=d->clips; d->clips=c->next,r_unmask(c->mask),free(c->s.n),free(c); }
  if (!ok) return 0;
  return pd_page_end(d);
}
static int pd_page(PDraw *d,PPage p) {
  Buf code={0}; PDF *f=d->f; PD refs=pd_deref(f,p.contents),a; if (pd_first(refs)!='[') refs=p.contents;
  Rd r=pd_arr(refs);
  while ((a=pd_val(&r)).n) {
    PObj *o=pd_objref(f,a);
    Buf piece=pd_data(f,o,0,1<<26);
    if (o && o->raw.n && !piece.p) f->lost=1;
    if (!io_ok() || piece.n>=MEM_MAX/8-code.n) return free(piece.p),free(code.p),io_limit();
    put(&code,piece.p,piece.n),put8(&code,10),free(piece.p);
    if (code.cap<0) return free(code.p),0;
  }
  int ok=code.cap>=0 && pd_execute(d,p,(Rd){code.p,code.n});
  return free(code.p),ok;
}
static int pd_source(const char *name,const u8 *p,int n) {
  if (as_image()) return 0;
  for (int i=n-44;i>=MAX(0,n-256);i--) if (!memcmp(p+i,"/PaintV1 [",10) || !memcmp(p+i,"/" PREVIOUS_NAME " [",10)) {
    u64 a[3]={0};
    FR(k,3) FR(j,10) {
      int c=p[i+10+k*11+j]; if (!pd_digit(c)) return 0;
      a[k]=a[k]*10+c-'0';
    }
    return a[1]>=41 && a[0]+a[1]<=(u32)i && a[2]==pd_sign(p,n,i+32) && j_ptm_load(name,p+a[0],a[1]);
  }
  return 0;
}
static int pd_load(const char *name,const u8 *p,int n) {
  if (n<32 || memcmp(p,"%PDF-",5)) return 0;
  if (pd_source(name,p,n)) return 1;
  PDF f={0}; PDraw d={.f=&f}; pd_budget=1<<25;
  int ok=pd_objects(&f,p,n) && pd_tree(&f,pd_get(f.root,"/Pages"),(PPage){.box={0,0,612,792},.unit=1},0) && f.pages;
  if (ok) {
    doc_begin(f.w,f.h);
    if (!io_ok()) doc_end(0),ok=0;
    else {
      D.bg=0,D.fps=1,CS.nf=as_image()?1:f.pages;
      FR(i,CS.nf) { d.page=i; if (!pd_page(&d,f.page[i])) { ok=0; break; } }
      if (ok && !CS.nl && !f.lost) ok=!!lay_new(L_VECTOR,"Page");
      ok=j_end(ok && io_ok(),(pd_is(pd_get(f.root,"/PaintCanvas"),"true") || pd_is(pd_get(f.root,"/" PREVIOUS_NAME "Canvas"),"true"))?0:~0u) && io_ok();
    }
    if (ok && f.lost && !as_image()) toast("Some PDF paints or images were unavailable"),j_lost=1;
  }
  while (d.fonts) { PDFont *t=d.fonts; d.fonts=t->next; free(t->file.p),free(t->gids.p),free(t->map),free(t); }
  FR(i,f.n) free(f.o[i].keep);
  return free(f.o),free(f.page),ok;
}
static void eps_photo(Buf *b,Img m,int x,int y,M k) {
  if (!m.p) { b->cap=-1; return; }
  int n=m.w*m.h; u8 *d=(u8 *)m.p;
  FR(i,n) {
    u32 c=m.p[i]; if ((c>>24)!=255) c=over(~0u,premul(c));
    memcpy(d+i*3,&c,3);
  }
  Buf z={0}; zlib(&z,d,n*3,0),free(m.p);
  put(b,"q ",2),pd_mat(b,mul(k,(M){m.w,0,0,-m.h,x,y+m.h}));
  putfmt(b,"cm\nBI /Width %d /Height %d /BitsPerComponent 8 /ColorSpace /DeviceRGB /Filter [/ASCIIHexDecode /FlateDecode] ID\n",m.w,m.h);
  if (z.cap<0 || z.n>MEM_MAX/3 || !z_room(b,2*z.n+z.n/40+8)) b->cap=-1;
  else {
    static const char h[]="0123456789abcdef";
    FR(i,z.n) {
      b->p[b->n++]=h[z.p[i]>>4],b->p[b->n++]=h[z.p[i]&15];
      if (i%40==39) b->p[b->n++]=10;
    }
    putfmt(b,">\nEI Q\n");
  }
  free(z.p);
}
static int eps_write(Buf *b,int eps) {
  int pages=eps?1:CS.nf; double w=.75*D.w,h=.75*D.h;
  if (!pd_pagesize(pages)) return 0;
  putfmt(b,"%%!PS-Adobe-3.0%s\n%%%%Creator: Paint\n%%%%LanguageLevel: 3\n%%%%Pages: %d\n%%%%BoundingBox: 0 0 %d %d\n%%%%HiResBoundingBox: 0 0 %.2f %.2f\n%%%%EndComments\n%%%%BeginProlog\n",eps?" EPSF-3.0":"",pages,(int)ceil(w),(int)ceil(h),w,h);
  putfmt(b,"48 dict begin\n/q /gsave load def /Q /grestore load def /cm {6 array astore concat} bind def\n"
    "/m /moveto load def /l /lineto load def /c /curveto load def /h /closepath load def /w /setlinewidth load def\n"
    "/J /setlinecap load def /j /setlinejoin load def /M /setmiterlimit load def /d /setdash load def\n"
    "/FC [0 0 0] def /SC FC def /rg {3 array astore /FC exch def} bind def /RG {3 array astore /SC exch def} bind def\n"
    "/f {FC aload pop setrgbcolor fill} bind def /f* {FC aload pop setrgbcolor eofill} bind def\n"
    "/S {SC aload pop setrgbcolor stroke} bind def /B {q f Q S} bind def /B* {q f* Q S} bind def\n"
    "/W /clip load def /W* /eoclip load def /n /newpath load def /BDC {pop pop} bind def /EMC {} def\n"
    "/BI {mark} bind def /ID {counttomark 2 idiv {def} repeat pop Width Height 8 [Width 0 0 Height neg 0 Height]\n"
    " currentfile /ASCIIHexDecode filter /FlateDecode filter false 3 colorimage} bind def /EI {} def\n%%%%EndProlog\n");
  if (!eps) putfmt(b,"<< /PageSize [%.2f %.2f] >> setpagedevice\n",w,h);
  int flat=pd_flat(PD_EPS);
  FR(i,pages) {
    PDW o={.b=b,.eps=1,.flat=flat}; int f=eps?D.f:i;
    putfmt(b,"%%%%Page: %d %d\nq 1 J 1 j 4 M .75 0 0 -.75 0 %.2f cm\n",i+1,i+1,h);
    if (!o.flat && D.bg>>24) {
      pd_col(&o.cmd,over(~0u,premul(D.bg)));
      putfmt(&o.cmd,"rg 0 0 m %d 0 l %d %d l 0 %d l h f\n",D.w,D.w,D.h,D.h);
    }
    if (!o.flat) pd_layers(&o,0,CS.nl,f,ID,ID,0);
    if (!pd_ready(&o)) b->cap=-1;
    else if (o.flat) eps_photo(b,i2_frame(f),0,0,ID);
    else put(b,o.cmd.p,o.cmd.n);
    free(o.cmd.p),putfmt(b,"Q showpage\n");
    if (b->cap<0) return 0;
  }
  return putfmt(b,"%%%%Trailer\nend\n%%%%EOF\n"),b->cap>=0;
}
static int eps_save(Buf *b) { return eps_write(b,1); }
static int eps_pages(Buf *b) { return eps_write(b,0); }
static void eps_numbers(Buf *b,float *v,int n,const char *op) {
  FR(i,n) pd_num(b,v[i]);
  putfmt(b,"%s\n",op);
}
static void eps_arc(Buf *b,float *p,int cw) {
  float a=fmodf(p[3],360)*.01745329252f,d=p[4]-p[3];
  if (cw && d>0) d=fmodf(d,360)-360;
  if (!cw && d<0) d=fmodf(d,360)+360;
  d=CL(d,-360.f,360.f);
  int n=MAX(1,(int)ceilf(fabsf(d)/90)); float z=d*.01745329252f/n,h=4.f/3*tanf(z*.25f);
  float x=p[0],y=p[1],r=p[2],u=cosf(a)*r,v=sinf(a)*r;
  eps_numbers(b,(float[]){x+u,y+v},2,"m");
  FR(i,n) {
    a+=z; float j=cosf(a)*r,k=sinf(a)*r;
    eps_numbers(b,(float[]){x+u-h*v,y+v+h*u,x+j+h*k,y+k-h*j,x+j,y+k},6,"c");
    u=j,v=k;
  }
}
static int eps_convert(Rd r,Buf *b,int *lost) {
  static const struct { const char *name,*op; int n; } a[]={
    {"moveto","m",2},{"lineto","l",2},{"curveto","c",6},{"closepath","h",0},{"fill","f",0},{"eofill","f*",0},
    {"stroke","S",0},{"setlinewidth","w",1},{"gsave","q",0},{"grestore","Q",0},{"newpath","n",0},
    {"clip","W n",0},{"eoclip","W* n",0},{"rectfill","re f",4},{"rectstroke","re S",4},{"rectclip","re W n",4},
    {"setgray","g",1},{"setrgbcolor","rg",3},{"setcmykcolor","k",4},{"m","m",2},{"l","l",2},{"c","c",6},
    {"setlinecap","J",1},{"setlinejoin","j",1},{"setmiterlimit","M",1},{"J","J",1},{"j","j",1},{"M","M",1},
    {"h","h",0},{"f","f",0},{"f*","f*",0},{"w","w",1},{"S","S",0},{"s","s",0},{"re","re",4},{"q","q",0},{"Q","Q",0},
    {"g","g",1},{"rg","rg",3},{"k","k",4},{"G","G",1},{"RG","RG",3},{"K","K",4},{"B","B",0},{"b","b",0},{"n","n",0},{"W","W n",0},{"W*","W* n",0},{"cm","cm",6},{"L","l",2},{"C","c",6},{"F","f",0}};
  PD t,word={0}; int depth=0,n=0,iw=0,ih=0,bits=0; float v[12]={0},x=0,y=0;
  while ((t=pd_tok(&r,0)).n) {
    int ch=*t.p;
    if (ch!='(' && ch!='<') FR(i,t.n) depth+=(t.p[i]=='{')-(t.p[i]=='}');
    if (depth || ch=='}') continue;
    if (pd_digit(ch)||ch=='.'||ch=='-'||ch=='+') { if (n<LEN(v)) v[n++]=pd_f(t,0); continue; }
    if (ch=='(' || ch=='<' || ch=='[') {
      if (ch=='[' && n==3) iw=v[0],ih=v[1],bits=v[2];
      word=t; continue;
    }
#define PS_IS(x) pd_is(t,x)
    M matrix;
    if (ps_matrix(t,word,v,n,&matrix)) {
      pd_mat(b,matrix),put(b,"cm\n",3);
    } else if ((PS_IS("setdash") || PS_IS("d")) && n==1 && pd_first(word)=='[') {
      put(b,word.p,word.n),put8(b,' '),eps_numbers(b,v,1,"d"),word=(PD){0};
    } else if ((PS_IS("SC") || PS_IS("sc")) && pd_first(word)=='[') {
      float u[4]; int k=0; Rd nums=pd_arr(word); PD z;
      while (k<4 && (z=pd_tok(&nums,0)).n) u[k++]=pd_f(z,0);
      if (k==1 || k==3 || k==4) eps_numbers(b,u,k,ch=='S'?(k==1?"G":k==3?"RG":"K"):(k==1?"g":k==3?"rg":"k"));
      word=(PD){0};
    } else if ((PS_IS("arc") || PS_IS("arcn")) && n==5) eps_arc(b,v,t.n==4);
    else if (n==1 && PS_IS("scalefont")) putfmt(b,"/F "),eps_numbers(b,v,1,"Tf");
    else if (PS_IS("show") && (pd_first(word)=='(' || pd_first(word)=='<')) {
      putfmt(b,"1 0 0 1 "),eps_numbers(b,(float[]){x,y},2,"Tm"),put(b,word.p,word.n),put(b," Tj\n",4);
    } else if (PS_IS("image")||PS_IS("colorimage")) {
      int rgb=PS_IS("colorimage"),start=r.i;
      if (!z_dim(iw,ih) || bits!=8) return 0;
      int left=iw*ih*(rgb?6:2);
      while (left && r.i<r.n) {
        int c=rd8(&r); if (pd_white(c)) continue;
        if (pd_nib(c)<0) return 0;
        left--;
      }
      if (left) return 0;
      putfmt(b,"BI /W %d /H %d /BPC 8 /CS /%s /F /AHx ID\n",iw,ih,rgb?"RGB":"G"),put(b,r.p+start,r.i-start),put(b,"\nEI\n",4);
    } else {
      FR(i,LEN(a)) if (n==a[i].n && PS_IS(a[i].name)) {
        eps_numbers(b,v,n,a[i].op);
        if (*a[i].op=='m') x=v[0],y=v[1];
        if (i>=16 && i<=18) eps_numbers(b,v,n,i==16?"G":i==17?"RG":"K");
        break;
      }
      if (PS_IS("radialSH") || PS_IS("axialSH")) {
        while ((t=pd_tok(&r,0)).n && !PS_IS("Q")) {}
        put(b,"Q\n",2),*lost=1;
      }
    }
#undef PS_IS
    n=0;
    if (b->cap<0 || b->n>MEM_MAX/8) return 0;
  }
  return !r.err && !depth;
}
static int eps_prefix(PD line,const char *s) { int n=strlen(s); return line.n>=n && !memcmp(line.p,s,n); }
static int eps_load(const char *name,const u8 *p,int n) {
  (void)name;
  if (n>=30 && i2_word(p,4,0)==0xc6d3d0c5) {
    u32 off=i2_word(p+4,4,0),size=i2_word(p+8,4,0);
    if (off>(u32)n || size>n-off) return 0;
    p+=off,n=size;
  }
  if (n<20 || memcmp(p,"%!PS",4)) return 0;
  int start=0,own=0,ai=0,box=0,np=0,stop=n; float v[4]={0,0,612,792}; int *pages=0;
  pd_budget=1<<25;
  for (int i=0;i<n;) {
    int a=i; while (i<n && p[i]!=10 && p[i]!=13) i++;
    PD line={p+a,i-a}; if (i<n) i++;
    if(eps_prefix(line,"%AI5_FileFormat") || eps_prefix(line,"%%Creator: Adobe Illustrator") || eps_prefix(line,"%AI5_BeginLayer"))ai=1;
    if (!eps_prefix(line,"%%")) continue;
    if (eps_prefix(line,"%%Creator: Paint")) own=1;
    else if (eps_prefix(line,"%%HiResBoundingBox:") || (!box && eps_prefix(line,"%%BoundingBox:"))) {
      Rd r=pd_rd(line); while (r.i<r.n && rd8(&r)!=':') {}
      float z[4]; FR(j,4) z[j]=pd_f(pd_tok(&r,0),0);
      if (z[0]<z[2] && z[1]<z[3]) memcpy(v,z,sizeof z),box=1;
    } else if (eps_prefix(line,"%%EndProlog") || eps_prefix(line,"%%EndSetup")) start=i;
    else if (eps_prefix(line,"%%Trailer")) stop=a;
    else if (eps_prefix(line,"%%Page:")) {
      if (np>=16384 || !R_PUSH(pages,np,i)) return free(pages),io_limit();
    }
  }
  if (!np && !R_PUSH(pages,np,start)) return 0;
  int w=ceilf((v[2]-v[0])*4/3-1e-4f),h=ceilf((v[3]-v[1])*4/3-1e-4f);
  if (!z_dim(w,h) || (u64)w*h*np>1ull<<33) return free(pages),0;
  AIRead art={0};
  if(ai)ai_paints(&art,(Rd){p,pages[0]});
  PDF f={0}; PDraw draw={.f=&f,.ai=ai?&art:0}; int ok=1;
  doc_begin(w,h);
  if (!io_ok()) return free(pages),free(art.g),doc_end(0),0;
  D.fps=1,CS.nf=as_image()?1:np;
  FR(i,CS.nf) {
    int hi=i+1<np?pages[i+1]:stop; if (hi<pages[i]) { ok=0; break; }
    draw.page=i; Buf code={0}; Rd r={p+pages[i],hi-pages[i]};
    if (!own && !ai) ok=eps_convert(r,&code,&f.lost),r=(Rd){code.p,code.n};
    if (ok) ok=pd_execute(&draw,(PPage){.m={4.f/3,0,0,-4.f/3,-v[0]*4/3,v[3]*4/3}},r);
    free(code.p);
    if (!ok) break;
  }
  free(pages),free(art.g);
  if (ok && own && !CS.nl) ok=!!lay_new(L_VECTOR,"Page");
  ok=j_end(ok && io_ok(),~0u) && io_ok();
  if(ok && ai && !as_image() && (f.lost || !own))toast(f.lost?"Some Illustrator objects were approximated":"Imported legacy Illustrator artwork"),j_lost=1;
  else if (ok && !own && !as_image()) toast(f.lost?"Some PostScript paints were unavailable":"Imported static PostScript artwork"),j_lost=1;
  return ok;
}
static int ai_load(const char *name,const u8 *p,int n) {
  return n>4 && !memcmp(p,"%!PS",4)?eps_load(name,p,n):pd_load(name,p,n);
}
static const Fmt pdf_fmts[]={
  {"pdf","PDF drawing",FM_VECTOR|FM_OPEN|FM_SAVE,pd_load,pd_save},
  {"pdf","PDF pages",FM_ANIM|FM_SAVE,0,pd_pages},
  {"eps epsf","Encapsulated PostScript",FM_VECTOR|FM_OPEN|FM_SAVE,eps_load,eps_save},
  {"ps","PostScript pages",FM_ANIM|FM_OPEN|FM_SAVE,eps_load,eps_pages},
  {"ai","Illustrator 7 artwork",FM_VECTOR|FM_OPEN|FM_SAVE,ai_load,ai_save},{0}};
