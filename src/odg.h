static const char od_ns[]=" xmlns:office=\"urn:oasis:names:tc:opendocument:xmlns:office:1.0\" xmlns:style=\"urn:oasis:names:tc:opendocument:xmlns:style:1.0\" xmlns:text=\"urn:oasis:names:tc:opendocument:xmlns:text:1.0\" xmlns:draw=\"urn:oasis:names:tc:opendocument:xmlns:drawing:1.0\" xmlns:fo=\"urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0\" xmlns:xlink=\"http://www.w3.org/1999/xlink\" xmlns:svg=\"urn:oasis:names:tc:opendocument:xmlns:svg-compatible:1.0\" office:version=\"1.3\"";
typedef struct { Zip zip; Buf style,doc,manifest,grad; int id,pic,flat; } ODW;
static int od_ready(ODW *o) {
  return io_ok() && o->doc.cap>=0 && o->style.cap>=0 && o->manifest.cap>=0 && o->grad.cap>=0 && o->zip.b.cap>=0 && o->zip.dir.cap>=0;
}
static double od_mm(float pixels) { return pixels*(25.4/96); }
static int od_unit(float v) { return (int)roundf(CL(v,-4e7f,4e7f)*(2540.f/96)); }
static u32 od_rgb(u32 c) { return __builtin_bswap32(c)>>8; }
static void od_box(Buf *b,float x,float y,float w,float h) {
  putfmt(b," svg:x=\"%.6fmm\" svg:y=\"%.6fmm\" svg:width=\"%.6fmm\" svg:height=\"%.6fmm\"",od_mm(x),od_mm(y),od_mm(w),od_mm(h));
}
static void od_graphic(ODW *o,Paint fill,Paint line,M m,float alpha,float width,LineStyle pen) {
  Buf *s=&o->style; int id=++o->id; pen=pd_line(pen);
  if (fill.kind>=P_LINEAR) {
    M v=mul(m,fill.g); int radial=fill.kind==P_RADIAL;
    int angle=(int)roundf(atan2f(v.a,v.b)*(1800/3.14159265f));
    putfmt(&o->grad,"<draw:gradient draw:name=\"g%d\" draw:style=\"%s\" draw:start-color=\"#%06x\" draw:end-color=\"#%06x\" draw:angle=\"%.2fdeg\" draw:cx=\"50%%\" draw:cy=\"50%%\" draw:border=\"0%%\"/>",id,radial?"radial":"linear",od_rgb(fill.c[radial]),od_rgb(fill.c[!radial]),(angle+3600)%3600/10.);
  }
  putfmt(s,"<style:style style:name=\"s%d\" style:family=\"graphic\"><style:graphic-properties draw:fill=\"%s\" draw:stroke=\"%s\"",id,fill.kind>=P_LINEAR?"gradient":fill.kind?"solid":"none",line.kind?(pen.n?"dash":"solid"):"none");
  if (fill.kind>=P_LINEAR) putfmt(s," draw:fill-gradient-name=\"g%d\"",id);
  else if (fill.kind) putfmt(s," draw:fill-color=\"#%06x\"",od_rgb(fill.c[0]));
  if (fill.kind || !line.kind) putfmt(s," draw:opacity=\"%.4f%%\"",alpha*(fill.kind?(fill.c[0]>>24):255)*(100./255));
  if (line.kind) {
    const char *join=pen.join==1?"miter":pen.join==2?"bevel":"round",*cap=pen.cap==1?"butt":pen.cap==2?"square":"round";
    putfmt(s," svg:stroke-color=\"#%06x\" svg:stroke-opacity=\"%.4f%%\" svg:stroke-width=\"%.6fmm\" draw:stroke-linejoin=\"%s\" svg:stroke-linecap=\"%s\"",od_rgb(line.c[0]),alpha*(line.c[0]>>24)*(100./255),od_mm(width),join,cap);
    if (pen.n) {
      int n=pen.n,pairs=n&1?n:n/2,k=0;
      double scale=od_mm(f_scale(m)),gap=0,other=0;
      FR(j,pairs) {
        float d=pen.dash[(2*j)%n];
        if (j==k && d==pen.dash[0]) k++; else other+=d;
        gap+=pen.dash[(2*j+1)%n];
      }
      putfmt(s," draw:stroke-dash=\"d%d\"",id);
      putfmt(&o->grad,"<draw:stroke-dash draw:name=\"d%d\" draw:style=\"%s\" draw:distance=\"%.6fmm\" draw:dots1=\"%d\" draw:dots1-length=\"%.6fmm\"",id,pen.cap?"rect":"round",scale*gap/pairs,k,scale*pen.dash[0]);
      if (k<pairs) putfmt(&o->grad," draw:dots2=\"%d\" draw:dots2-length=\"%.6fmm\"",pairs-k,scale*other/(pairs-k));
      put(&o->grad,"/>",2);
    }
  }
  putfmt(s,"/></style:style>");
}
static void od_text(ODW *o,const Shape *s,M m) {
  Buf *b=&o->doc; int id=++o->id;
  double z=s->size*m.d;
  const char *name=font_index(s->font)>=T_FACES ? font_names[font_index(s->font)] : s->font==6 ? "Liberation Mono":"Liberation Sans";
  putfmt(&o->style,"<style:style style:family=\"paragraph\" style:name=\"p%d\"><style:paragraph-properties fo:margin=\"0mm\" fo:text-align=\"%s\" fo:line-height=\"%.6f%%\"/>",id,s->align==1?"center":s->align==2?"end":"start",100*(s->leading>0?s->leading:1.25f));
  putfmt(&o->style,"<style:text-properties fo:color=\"#%06x\" fo:font-size=\"%.7fpt\" fo:letter-spacing=\"%.7fpt\" fo:font-weight=\"%s\" fo:font-style=\"%s\" fo:font-family=\"",od_rgb(s->fill.c[0]),z*.75,s->track*z*.75,s->font==1?"bold":"normal",s->font==2||s->font==3?"italic":"normal");
  j_escape(&o->style,name),putfmt(&o->style,"\"/></style:style>");
  float w=0,rows=t_layout(s,ID,T_MAX,&w,0).y;
  double width=MAX(z,w*m.a*1.45f+z);
  putfmt(b,"<draw:frame draw:style-name=\"text\" svg:x=\"%.8fpt\" svg:y=\"%.8fpt\" svg:width=\"%.8fpt\" svg:height=\"%.8fpt\"",
         (m.e-width*s->align*.5)*.75,(m.f-z)*.75,width*.75,(1.45*z+rows*m.d)*.75);
  putfmt(b,"><draw:text-box><text:p text:style-name=\"p%d\">",id);
  const char *a=t_str(s);
  while (*a && b->cap>=0) {
    int n=strcspn(a,"\n\t ");
    if (n>T_MAX) { b->cap=-1; return; }
    if (n) { char t[T_MAX+1]; memcpy(t,a,n),t[n]=0,j_escape(b,t),a+=n; }
    if (*a) { int c=*a++; putfmt(b,c=='\n'?"<text:line-break/>":c=='\t'?"<text:tab/>":"<text:s/>"); }
  }
  putfmt(b,"</text:p></draw:text-box></draw:frame>");
}
static void od_shape(ODW *o,const Shape *shape,M m,float alpha) {
  Buf *b=&o->doc;
  Shape p=*shape; int text=p.kind==S_TEXT;
  if(f_varies(shape) || (shape->kind==S_PATH && shape->line.kind>=P_LINEAR)) {
    Shape line;
    if(!f_expand(shape,&line)){b->cap=-1;return;}
    p.line=(Paint){0};
    if (p.fill.kind)od_shape(o,&p,m,alpha);
    pb_even(&line),od_shape(o,&line,m,alpha);
    free(line.n);return;
  }
  if(text && (p.line.kind || p.fill.kind>=P_LINEAR)) {
    if(p.line.kind) {
      Shape edge=f_typepath(shape,1);
      od_shape(o,&edge,m,alpha),free(edge.n);
    }
    if(p.fill.kind) {
      Shape ink=f_typepath(shape,0);
      od_shape(o,&ink,m,alpha),free(ink.n);
    }
    return;
  }
  alpha=CL(alpha*p.alpha,0.f,1.f),m=mul(m,p.m);
  if (!vg_valid(m) || !od_ready(o)) { b->cap=-1; return; }
  if (text && (!p.nn || font_index(p.font)>=T_FACES) && m.a>0 && m.a==m.d && !m.b && !m.c && p.fill.kind==P_SOLID && !p.line.kind && alpha==1 && (p.fill.c[0]>>24)==255) { od_text(o,&p,m); return; }
  if (text && p.nn) {
    p=t_path(&p),m=mul(m,p.m),p.line=(Paint){0};
  } else if (text) {
    f_fl.n=0,f_text(&p,ID,T_MAX,0);
    p=(Shape){.kind=S_PATH,.width=t_width(shape)*shape->size,.line=shape->fill};
    FR(i,f_fl.n) vg_node(&p,(V){f_fl.p[i].x,f_fl.p[i].y},f_fl.p[i].brk);
  }
  p.m=m;
  if (p.nn>1) {
    Box box=f_box(&p,ID,0,1);
    V a=box.a; int w=MAX(1,od_unit(box.b.x-a.x)),h=MAX(1,od_unit(box.b.y-a.y));
    od_graphic(o,p.fill,p.line,m,alpha,p.width*f_scale(m),p.stroke);
    putfmt(b,"<draw:path draw:style-name=\"s%d\"",o->id);
    od_box(b,a.x,a.y,w*(96.f/2540),h*(96.f/2540));
    putfmt(b," svg:viewBox=\"0 0 %d %d\" svg:d=\"",w,h);
    for (int i=0;i<p.nn && b->cap>=0;i++) {
      int j=f_next(&p,i);
      if (!i || p.n[i].brk) {
        V u=app(m,(V){p.n[i].x,p.n[i].y});
        putfmt(b,"M%d %d",od_unit(u.x-a.x),od_unit(u.y-a.y));
      }
      if (j<0) continue;
      V v[4]; f_ctl(&p,i,j,v);
      int line=f_flatseg(v);
      if (!line || j>i) {
        put8(b,line?'L':'C');
        for (int k=line?3:1;k<=3;k++) {
          V u=app(m,v[k]); putfmt(b,"%d %d ",od_unit(u.x-a.x),od_unit(u.y-a.y));
        }
      }
      if (j<i) put8(b,'Z');
    }
    putfmt(b,"\"/>");
  }
  if (text && !shape->nn) free(p.n);
}
static void od_entry(ODW *o,const char *name,const char *mime) {
  putfmt(&o->manifest,"<manifest:file-entry manifest:full-path=\"%s\" manifest:media-type=\"%s\"/>",name,mime);
}
static void od_image(ODW *o,Img m,int x,int y,float alpha) {
  Buf *b=&o->doc,p={0};
  if (m.p) png_write(&p,&m),free(m.p);
  if (!p.n || p.cap<0 || !io_ok() || (o->flat && p.n>MEM_MAX/4*3)) { b->cap=-1; free(p.p); return; }
  od_graphic(o,(Paint){0},(Paint){0},ID,alpha,0,(LineStyle){0});
  putfmt(b,"<draw:frame draw:style-name=\"s%d\"",o->id),od_box(b,x,y,m.w,m.h);
  if (o->flat) putfmt(b,"><draw:image><office:binary-data>"),vg_b64(b,p.p,p.n),putfmt(b,"</office:binary-data></draw:image>");
  else {
    char file[48]; snprintf(file,sizeof file,"Pictures/%d.png",++o->pic);
    zip_add(&o->zip,file,p.p,p.n,1),od_entry(o,file,"image/png");
    putfmt(b,"><draw:image xlink:href=\"%s\" xlink:type=\"simple\" xlink:show=\"embed\" xlink:actuate=\"onLoad\"/>",file);
  }
  putfmt(b,"</draw:frame>"),free(p.p);
}
static void od_layers(ODW *o,int lo,int hi,int f) {
  int depth=hi>lo?CS.l[hi-1].depth:0; Buf *b=&o->doc;
  if (depth>48) { b->cap=-1; return; }
  for (int i=lo,j;i<hi && od_ready(o);i=j+1) {
    j=r_next(CS.l,i,hi,depth); Layer *l=CS.l+j; if (!l->vis || !l->op) continue;
    if (l->kind==L_FOLDER) { od_layers(o,i,j,f); continue; }
    Cel *c=0; M m; float a=1,op=l->op/255.f;
    if (!key_eval(l,f,&c,&m,&a) || !c) continue;
    int path=l->kind==L_VECTOR && !l->mask && (c->ns<2 || (a==1 && op==1));
    if (path) FR(t,c->ns) {
      Shape *s=c->s+t;
      if (s->kind==S_SYM || s->tint>>24 || s->glow || s->shadow || s->blur || pd_fade(&s->line) || pd_fade(&s->fill)) path=0;
    }
    putfmt(b,"<draw:g draw:name=\""),j_escape(b,l->name),putfmt(b,"\">");
    if (path) for (int t=0;t<c->ns && od_ready(o);t++) od_shape(o,c->s+t,m,a*op);
    else { int x,y; Img img=j_img(j,f,&x,&y); od_image(o,img,x,y,op); }
    putfmt(b,"</draw:g>");
  }
}
static int od_write(Buf *b,int flat,int pres) {
  if (!pd_pagesize(CS.nf)) return 0;
  const char *mime=pres?"application/vnd.oasis.opendocument.presentation":"application/vnd.oasis.opendocument.graphics";
  const char *kind=pres?"presentation":"drawing", *xml="<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
  ODW d={.flat=flat}; Zip *z=&d.zip; Buf *s=&d.grad,*p=&d.doc,*e=&d.manifest,*q=&d.style,x={0};
  if (!flat) {
    zip_add(z,"mimetype",mime,strlen(mime),1);
    putfmt(e,"%s<manifest:manifest xmlns:manifest=\"urn:oasis:names:tc:opendocument:xmlns:manifest:1.0\" manifest:version=\"1.3\">",xml);
    od_entry(&d,"/",mime),od_entry(&d,"content.xml","text/xml"),od_entry(&d,"styles.xml","text/xml");
    if (A.embed) od_entry(&d,"PaintTM/project.ptm","application/x-painttm");
    putfmt(s,"%s<office:document-styles%s>",xml,od_ns);
  } else putfmt(s,"%s<office:document office:mimetype=\"%s\"%s>",xml,mime,od_ns);
  putfmt(s,"<office:styles>"),putfmt(q,"<style:style style:family=\"graphic\" style:name=\"text\"><style:graphic-properties draw:fill=\"none\" draw:stroke=\"none\" draw:auto-grow-width=\"true\" fo:wrap-option=\"no-wrap\" draw:textarea-horizontal-align=\"left\" draw:auto-grow-height=\"true\" fo:padding-left=\"0mm\" fo:padding-top=\"0mm\" fo:padding-right=\"0mm\" fo:padding-bottom=\"0mm\"/></style:style>");
  putfmt(p,"<office:body><office:%s>",kind);
  int flatpage=0;
  FR(i,CS.nl) {
    Layer *l=CS.l+i;
    if (l->vis && (l->clip || (l->blend && l->blend!=B_PASS) || (l->kind==L_FOLDER && (l->mask || l->op!=255)))) flatpage=1;
  }
  FR(f,CS.nf) {
    putfmt(p,"<draw:page draw:name=\"Page %d\" draw:master-page-name=\"Default\">",f+1);
    if (flatpage) od_image(&d,i2_frame(f),0,0,1);
    else {
      if (D.bg>>24) {
        od_graphic(&d,f_solid(D.bg),(Paint){0},ID,1,0,(LineStyle){0});
        putfmt(p,"<draw:rect draw:style-name=\"s%d\"",d.id),od_box(p,0,0,D.w,D.h),putfmt(p,"/>");
      }
      od_layers(&d,0,CS.nl,f);
    }
    putfmt(p,"</draw:page>\n");
    if (!od_ready(&d)) goto fail;
  }
  putfmt(p,"</office:%s></office:body></office:document%s>",kind,flat?"":"-content");
  putfmt(s,"</office:styles><office:automatic-styles><style:page-layout style:name=\"Page\"><style:page-layout-properties fo:page-width=\"%.6fmm\" fo:page-height=\"%.6fmm\" style:print-orientation=\"%s\" fo:margin=\"0mm\"/></style:page-layout>",od_mm(D.w),od_mm(D.h),D.w>D.h?"landscape":"portrait");
  if (flat) put(s,q->p,q->n);
  putfmt(s,"</office:automatic-styles><office:master-styles><style:master-page style:name=\"Default\" style:page-layout-name=\"Page\"/></office:master-styles>");
  if (!od_ready(&d)) goto fail;
  if (flat) *b=*s,put(b,p->p,p->n);
  else {
    putfmt(s,"</office:document-styles>"),putfmt(e,"</manifest:manifest>");
    putfmt(&x,"%s<office:document-content%s><office:automatic-styles>",xml,od_ns),put(&x,q->p,q->n),putfmt(&x,"</office:automatic-styles>"),put(&x,p->p,p->n);
    if (x.cap<0 || !od_ready(&d)) goto fail;
    zip_add(z,"styles.xml",s->p,s->n,0),zip_add(z,"content.xml",x.p,x.n,0),zip_add(z,"META-INF/manifest.xml",e->p,e->n,0),zip_end(z);
    *b=z->b,free(s->p);
  }
  goto done;
fail: free(s->p),free(z->b.p),free(z->dir.p),b->cap=-1;
done: free(p->p),free(e->p),free(q->p),free(x.p); return b->cap>=0 && io_ok();
}
static int od_save(Buf *b) { return od_write(b,0,0); }
static int od_slides(Buf *b) { return od_write(b,0,1); }
static int od_flat(Buf *b) { return od_write(b,1,0); }
typedef struct {
  VG tags; PDraw draw; PDF limit; const u8 *z; int n,flat,doc; u64 bytes;
} ODR;
typedef struct {
  u32 fg,line,color,font; float alpha,la,w,size,leading,spacing; int fill,stroke,grad,align,center,dash; LineStyle pen;
} ODStyle;
static int od_tags(ODR *o,const char *s) {
  int stack[64],depth=0; VG *g=&o->tags;
  while ((s=strchr(s,'<'))) {
    if (!strncmp(s,"<!--",4)) { s=strstr(s+4,"-->"); if (!s) return 0; s+=3; continue; }
    const char *e=strchr(s,'>'); if (!e) return 0;
    if (s[1]=='/') {
      if (!depth) return 0;
      g->t[stack[--depth]].end=g->n;
    } else if (s[1]!='?' && s[1]!='!') {
      if (g->n>=524288 || depth==LEN(stack)) return 0;
      int i=g->n; if (!R_PUSH(g->t,g->n,(VGTag){s,i+1})) return 0;
      VGTag *t=g->t+i;
      if (j_tag(s,"<office:presentation") || j_tag(s,"<office:drawing")) o->doc=i;
      const char *attr=(j_tag(s,"<draw:gradient")||j_tag(s,"<draw:stroke-dash"))?"draw:name":!strncmp(s,"<style:",7)?"style:name":0;
      if (attr && xml_attr(s,attr,t->id,sizeof t->id)) { int k=vg_hash(t->id); t->next=g->head[k],g->head[k]=i+1; }
      if (e[-1]!='/') stack[depth++]=i;
    }
    s=e+1;
  }
  return !depth;
}
static int od_lookup(ODR *o,const char *s,const char *key,const char *type) {
  char name[64]; if (!s || !xml_attr(s,key,name,sizeof name)) return -1;
  VG *g=&o->tags;
  for (int i=g->head[vg_hash(name)]-1;i>=0;i=g->t[i].next-1) {
    if (++o->limit.ops>4000000) return -1;
    if (j_tag(g->t[i].tag,type) && !strcmp(g->t[i].id,name)) return i;
  }
  return -1;
}
static int od_child(ODR *o,int i,const char *type) {
  if (i<0) return -1;
  VGTag *t=o->tags.t;
  for (int j=i+1;j<t[i].end;j=t[j].end) {
    if (++o->limit.ops>4000000) return -1;
    if (j_tag(t[j].tag,type)) return j;
  }
  return -1;
}
static float od_percent(const char *s,const char *name,float def) {
  float a=vg_at(s,name,def,1); return CL(a,0.f,1.f);
}
static u32 od_color(const char *s,const char *key,u32 def) {
  char a[48]; return xml_attr(s,key,a,sizeof a)?vg_rgb(a,1):def;
}
static LineStyle od_pen(ODR *o,ODStyle *v) {
  LineStyle p=v->pen;
  if (v->stroke==2 && v->dash) {
    const char *a=o->tags.t[v->dash-1].tag;
    float gap=vg_at(a,"draw:distance",v->w,v->w),len=0;
    FR(i,2) {
      int count=vg_at(a,i?"draw:dots2":"draw:dots1",!i,1);
      float d=vg_at(a,i?"draw:dots2-length":"draw:dots1-length",p.cap?v->w:0,v->w);
      while (count-->0 && p.n<8) {
        p.dash[p.n++]=CL(d,0.f,1e6f),p.dash[p.n++]=CL(gap,0.f,1e6f);
        len+=p.dash[p.n-2]+p.dash[p.n-1];
      }
    }
    if (!len) p.n=0;
  }
  return p;
}
static void od_style(ODR *o,ODStyle *v,const char *s,const char *key,int depth) {
  if (depth>12 || o->limit.ops>4000000) return;
  int idx=od_lookup(o,s,key,"<style:style"); if (idx<0) return;
  VGTag *t=o->tags.t;
  od_style(o,v,t[idx].tag,"style:parent-style-name",depth+1);
  for (int i=idx+1;i<t[idx].end;i=t[i].end) {
    if (++o->limit.ops>4000000) return;
    const char *a=t[i].tag; char name[80];
    if (j_tag(a,"<style:graphic-properties") || j_tag(a,"<style:drawing-page-properties")) {
      if (xml_attr(a,"draw:fill",name,sizeof name)) v->fill=strcmp(name,"none")!=0;
      if (xml_attr(a,"draw:stroke",name,sizeof name)) v->stroke=!strcmp(name,"dash")?2:strcmp(name,"none")!=0;
      if (xml_attr(a,"draw:stroke-dash",name,sizeof name)) {
        v->dash=od_lookup(o,a,"draw:stroke-dash","<draw:stroke-dash")+1;
        if (v->dash && j_eq(t[v->dash-1].tag,"draw:style","round")) v->pen.cap=0;
      }
      if (xml_attr(a,"draw:stroke-linejoin",name,sizeof name)) v->pen.join=!strcmp(name,"miter")?1:!strcmp(name,"round")?0:2;
      if (xml_attr(a,"svg:stroke-linecap",name,sizeof name)) v->pen.cap=!strcmp(name,"butt")?1:!strcmp(name,"square")?2:0;
      v->fg=od_color(a,"draw:fill-color",v->fg),v->line=od_color(a,"svg:stroke-color",v->line);
      v->alpha=od_percent(a,"draw:opacity",v->alpha),v->la=od_percent(a,"svg:stroke-opacity",v->la);
      float w=vg_at(a,"svg:stroke-width",v->w,1); v->w=CL(w,.5f,1e4f);
      if (j_eq(a,"draw:fill","gradient")) v->grad=od_lookup(o,a,"draw:fill-gradient-name","<draw:gradient")+1;
      if (j_eq(a,"draw:textarea-vertical-align","middle")) v->center=1;
    } else if (j_tag(a,"<style:text-properties")) {
      v->color=od_color(a,"fo:color",v->color);
      float size=vg_at(a,"fo:font-size",v->size,v->size); v->size=CL(size,.1f,1e4f);
      v->spacing=vg_at(a,"fo:letter-spacing",v->spacing,v->size);
      if (j_eq(a,"fo:font-weight","bold")) v->font=1;
      else if (j_eq(a,"fo:font-style","italic")) v->font=2;
      if (xml_attr(a,"fo:font-family",name,sizeof name) || xml_attr(a,"style:font-name",name,sizeof name)) {
        if (strstr(name,"Mono") || strstr(name,"Courier")) v->font=6;
        for (int k=T_FACES;k<font_count;k++) if (!strcmp(name,font_names[k])) v->font=font_id(k);
      }
    } else if (j_tag(a,"<style:paragraph-properties")) {
      if (xml_attr(a,"fo:line-height",name,sizeof name) && strchr(name,'%')) v->leading=CL(j_num(a,"fo:line-height",125)/100,.1f,5);
      if (xml_attr(a,"fo:text-align",name,sizeof name)) v->align=!strcmp(name,"center")?1:(!strcmp(name,"end") || !strcmp(name,"right"))?2:0;
    }
  }
}
static M od_matrix(const char *s) {
  char buf[512]; M m=ID; if (!xml_attr(s,"draw:transform",buf,sizeof buf)) return m;
  const char *p=vg_space(buf);
  while (*p) {
    const char *q=strchr(p,'('); if (!q) break;
    q++; float v[6]={0}; int n=0;
    while (n<6 && vg_value(&q,v+n)) {
      int mm=!strncmp(q,"mm",2),cm=!strncmp(q,"cm",2),pt=!strncmp(q,"pt",2),in=!strncmp(q,"in",2);
      if (mm || cm || pt || in) v[n]*=mm?96/25.4f:cm?96/2.54f:pt?96/72.f:96,q+=2;
      else if (!strncmp(q,"deg",3)) v[n]*=.0174532925f,q+=3;
      n++;
    }
    M k=ID;
    if (!strncmp(p,"matrix",6) && n==6) memcpy(&k,v,sizeof k);
    else if (!strncmp(p,"translate",9)) k.e=v[0],k.f=v[1];
    else if (!strncmp(p,"rotate",6)) k.a=k.d=cosf(v[0]),k.c=sinf(v[0]),k.b=-k.c;
    else if (!strncmp(p,"scale",5)) k.a=v[0],k.d=n>1?v[1]:v[0];
    else if (!strncmp(p,"skewX",5)) k.c=tanf(v[0]);
    else if (!strncmp(p,"skewY",5)) k.b=tanf(v[0]);
    m=mul(k,m),q=vg_space(q); if (*q!=')') break;
    p=vg_space(q+1);
  }
  return m;
}
static int od_dimensions(ODR *o,int page) {
  VGTag *t=o->tags.t;
  int master=od_lookup(o,t[page].tag,"draw:master-page-name","<style:master-page");
  int layout=master<0?-1:od_lookup(o,t[master].tag,"style:page-layout-name","<style:page-layout");
  int i=od_child(o,layout,"<style:page-layout-properties");
  if (i<0) i=o->tags.points-1;
  float w=i<0?0:vg_at(t[i].tag,"fo:page-width",0,1),h=i<0?0:vg_at(t[i].tag,"fo:page-height",0,1);
  if (w<=0 || h<=0) w=794,h=1123;
  if (!(w<IMG_MAX+.5f && h<IMG_MAX+.5f)) return io_limit();
  o->limit.w=MAX(o->limit.w,(int)roundf(w)),o->limit.h=MAX(o->limit.h,(int)roundf(h));
  return 1;
}
static Paint od_fill(ODR *o,const ODStyle *v,Shape *s) {
  if (!v->fill) return (Paint){0};
  if (!v->grad) return f_solid(vg_al(v->fg,v->alpha));
  const char *p=o->tags.t[v->grad-1].tag; int radial=j_eq(p,"draw:style","radial") || j_eq(p,"draw:style","ellipsoid");
  Paint ink={.kind=radial?P_RADIAL:P_LINEAR};
  ink.c[radial]=vg_al(od_color(p,"draw:start-color",~0u),v->alpha);
  ink.c[!radial]=vg_al(od_color(p,"draw:end-color",0xff000000),v->alpha);
  Box b=f_box(s,ID,0,1); float w=b.b.x-b.a.x,h=b.b.y-b.a.y;
  if (radial) {
    float x=b.a.x+w*od_percent(p,"draw:cx",.5f),y=b.a.y+h*od_percent(p,"draw:cy",.5f),r=hypotf(w,h)*.5f;
    ink.g=(M){r,0,0,r,x,y};
  } else {
    char a[32]; float r=j_num(p,"draw:angle",0);
    if (xml_attr(p,"draw:angle",a,sizeof a)) r*=strstr(a,"rad")?1:strstr(a,"deg")?.0174532925f:.00174532925f;
    float x=sinf(r),y=cosf(r),z=fabsf(x*w)+fabsf(y*h); x*=z,y*=z;
    ink.g=(M){x,y,-y,x,b.a.x+(w-x)/2,b.a.y+(h-y)/2};
  }
  return ink;
}
static int od_svg(ODR *o,const char *s,M m,float x,float y,float w,float h,float alpha) {
  VG g={0}; VGState v; int W,H,start=CS.nl;
  if (!vg_setup(&g,s,&v,&W,&H) || !z_dim(W,H) || !io_ok()) return vg_free(&g),0;
  M a=mul(m,(M){w>0?w/W:1,0,0,h>0?h/H:1,x,y});
  v.m=mul(a,v.m),v.alpha*=alpha;
  v.layer=vg_layer((VGState){.alpha=1,.vis=1},0,L_VECTOR);
  int ok=v.layer>=0 && vg_valid(v.m) && vg_visit(&g,0,v,0);
  vg_free(&g);
  if (!ok || !io_ok()) { while (CS.nl>start) r_lfree(CS.l+--CS.nl); return 0; }
  if (g.bg) {
    Cel *c=CS.l[start].k->c;
    Shape q={.kind=S_PATH,.m=a,.alpha=1,.fill=f_solid(g.bg)}; pd_rect(&q,0,0,W,H);
    if (!io_ok() || !R_PUSH(c->s,c->ns,q)) return shape_free(&q),0;
    memmove(c->s+1,c->s,(c->ns-1)*sizeof *c->s),*c->s=q;
  }
  int page=o->draw.page;
  if (page) for (int i=start;i<CS.nl;i++) {
    Layer *l=CS.l+i; if (!l->nk) continue;
    Key *k=j_key(l,page); if (!k || !k->c || !io_ok()) return 0;
    Cel *blank=k->c; k->c=l->k->c,l->k->c=blank;
  }
  o->draw.layer=CS.nl-1,o->draw.force=1;
  return 1;
}
static int od_bitmap(ODR *o,int idx,M m,float x,float y,float w,float h,ODStyle v) {
  const char *s=o->tags.t[idx].tag; char name[256]; int n=0; u8 *p=0;
  if (!o->flat && xml_attr(s,"xlink:href",name,sizeof name)) {
    p=zip_get(o->z,o->n,!strncmp(name,"./",2)?name+2:name,&n);
  } else {
    int bin=od_child(o,idx,"<office:binary-data");
    if (bin>=0) {
      const char *b=strchr(o->tags.t[bin].tag,'>')+1; int len=strcspn(b,"<");
      if (len>=1<<28) return io_limit();
      int cap=3*(len/4+1);
      if (!(p=malloc(cap+1))) return 0;
      n=j_un64(b,len,p,cap),p[n]=0;
    }
  }
  Img im={0};
  if (!io_ok() || (o->bytes+=n)>MEM_MAX) return free(p),io_limit();
  if (!p) return o->limit.lost=1,1;
  if (n>6 && (*p=='<' || *p==239 || pd_white(*p))) {
    int ok=od_svg(o,(const char *)p,m,x,y,w,h,v.alpha);
    if (!ok) o->limit.lost=1;
    return free(p),io_ok();
  }
  int ok=n>8 && (*p==137 ? png_read(p,n,&im) : *p==255 ? jpg_read(p,n,&im) : *p=='R' ? i2_webp(p,n,&im) :
         *p=='I' || *p=='M' ? i2_tif(p,n,&im) : i2_bmp(p,n,&im));
  free(p);
  if (!ok || !im.p) return free(im.p),o->limit.lost=1,io_ok();
  if ((o->limit.pixels+=(u64)im.w*im.h)>1ull<<31) return free(im.p),io_limit();
  if (w<=0) w=im.w;
  if (h<=0) h=im.h;
  M k=mul(m,(M){w/im.w,0,0,h/im.h,x,y});
  PDState g={.a={v.alpha,1}};
  Cel *c=vg_valid(k)?pd_layer(&o->draw,&g,L_RASTER):0;
  if (!c) return free(im.p),0;
  return vg_stamp(c,im,k);
}
static int od_text_in(ODR *o,int idx,M m,float x,float y,float w,float h,ODStyle v) {
  VGTag *t=o->tags.t; float at=y;
  for (int i=idx+1;i<t[idx].end;i++) if (j_tag(t[i].tag,"<text:p") || j_tag(t[i].tag,"<text:h")) {
    ODStyle z=v; od_style(o,&z,t[i].tag,"text:style-name",0);
    for (int j=i+1;j<t[i].end;j++) if (j_tag(t[j].tag,"<text:span")) { od_style(o,&z,t[j].tag,"text:style-name",0); break; }
    const char *p=strchr(t[i].tag,'>'); if (!p) return 0;
    if (p[-1]=='/') { at+=z.size*1.2f; continue; }
    char raw[T_MAX*6+9]="<s a=\""; int n=6;
    for (p++;*p && n<T_MAX*6;p++) {
      if (*p=='<') {
        if (j_tag(p,"</text:p") || j_tag(p,"</text:h")) break;
        if (j_tag(p,"<text:s")) {
          int count=j_num(p,"text:c",1); count=CL(count,1,T_MAX);
          while (count-- && n<T_MAX*6) raw[n++]=' ';
        } else if (j_tag(p,"<text:line-break")) raw[n++]='\n';
        else if (j_tag(p,"<text:tab")) raw[n++]=' ';
        p=strchr(p,'>'); if (!p) return 0;
      } else if (*p=='"') memcpy(raw+n,"&quot;",6),n+=6;
      else raw[n++]=*p;
    }
    strcpy(raw+n,"\">");
    Shape q={.kind=S_TEXT,.size=z.size,.font=z.font,.align=z.align,.alpha=1,.fill=f_solid(z.color),.track=CL(z.spacing/z.size,-1,1),.leading=z.leading};
    char text[T_MAX+1];
    if (xml_attr(raw,"a",text,sizeof text) && *text) {
      t_assign(&q,text); if (!q.text) return 0;
      float lead=z.size*(z.center?.38f:1);
      q.m=mul(m,(M){1,0,0,1,x+w*z.align*.5f,at+(z.center?h*.5f:0)+lead});
      if (q.font>=T_FACES) t_layout(&q,ID,T_MAX,0,&q);
      if (!pd_add(&o->draw,&(PDState){0},&q)) return 0;
    }
    at+=z.size*1.2f;
  }
  return 1;
}
static int od_form(ODR *o,int i,Shape *q,float x,float y,float w,float h,int custom) {
  const char *s=o->tags.t[i].tag;
  if (j_tag(s,"<draw:line") || j_tag(s,"<draw:connector")) {
    for (int k=0;k<2;k++) {
      V a={vg_at(s,k?"svg:x2":"svg:x1",0,D.w),vg_at(s,k?"svg:y2":"svg:y1",0,D.h)};
      vg_node(q,a,!k);
    }
    return 1;
  }
  int points=j_tag(s,"<draw:polygon") || j_tag(s,"<draw:polyline");
  if (points || j_tag(s,"<draw:path")) {
    char *d=vg_large(s,points?"draw:points":"svg:d"); if (!d) return 0;
    int ok=vg_parse(q,d,points); free(d); if (!ok) return 0;
    if (j_tag(s,"<draw:polygon")) vg_close(q,0);
    char view[128]; const char *p=view; float u[4]={0};
    if (xml_attr(s,"svg:viewBox",view,sizeof view)) FR(k,4) if (!vg_value(&p,&u[k])) return 0;
    float a=u[2] && w?w/u[2]:1,b=u[3] && h?h/u[3]:1;
    if (!(fabsf(a)+fabsf(b)<1e5f)) return 0;
    FR(k,q->nn) {
      Node *v=q->n+k;
      v->x=x+a*(v->x-u[0]),v->y=y+b*(v->y-u[1]),v->ix*=a,v->iy*=b,v->ox*=a,v->oy*=b;
      if (!(fabsf(v->x)+fabsf(v->y)<1e7f)) return 0;
    }
    return 1;
  }
  char type[80]={0};
  if (custom) {
    int g=od_child(o,i,"<draw:enhanced-geometry");
    if (g>=0) xml_attr(o->tags.t[g].tag,"draw:type",type,sizeof type);
    if (strstr(type,"diamond") || strstr(type,"triangle") || strstr(type,"star") || strstr(type,"pentagon") || strstr(type,"hexagon")) {
      int star=!!strstr(type,"star"),n=star?10:strstr(type,"triangle")?3:strstr(type,"pentagon")?5:strstr(type,"hexagon")?6:4;
      FR(k,n) {
        float u=6.28318531f*k/n,r=star && (k&1)?.42f:1;
        vg_node(q,(V){x+w*(1+sinf(u)*r)*.5f,y+h*(1-cosf(u)*r)*.5f},!k);
      }
      return q->closed=1,1;
    }
  }
  int ellipse=j_tag(s,"<draw:ellipse") || j_tag(s,"<draw:circle") || strstr(type,"ellipse") || strstr(type,"circle");
  if (ellipse || custom || j_tag(s,"<draw:rect") || j_tag(s,"<draw:frame") || j_tag(s,"<draw:caption")) {
    char tmp[240];
    if (ellipse) snprintf(tmp,sizeof tmp,"<ellipse cx=\"%.7g\" cy=\"%.7g\" rx=\"%.7g\" ry=\"%.7g\"/>",x+w*.5f,y+h*.5f,w*.5f,h*.5f);
    else snprintf(tmp,sizeof tmp,"<rect x=\"%.7g\" y=\"%.7g\" width=\"%.7g\" height=\"%.7g\" rx=\"%.7g\"/>",x,y,w,h,vg_at(s,"draw:corner-radius",strstr(type,"round")?MIN(w,h)*.1f:0,1));
    return vg_form(tmp,q);
  }
  return 0;
}
static int od_walk(ODR *o,int root,M parent,int depth) {
  if (depth>40) return 0;
  VGTag *t=o->tags.t; PDraw *d=&o->draw;
  for (int i=root+1;i<t[root].end;i=t[i].end) {
    const char *s=t[i].tag;
    if (strncmp(s,"<draw:",6) || j_eq(s,"presentation:placeholder","true") || j_eq(s,"draw:display","none")) continue;
    if (!io_ok() || ++o->limit.ops>4000000) return io_limit();
    M m=mul(parent,od_matrix(s)); if (!vg_valid(m)) return 0;
    if (j_tag(s,"<draw:g")) {
      char old[sizeof d->layername]; memcpy(old,d->layername,sizeof old);
      if (xml_attr(s,"draw:name",d->layername,sizeof d->layername)) d->force=1;
      if (!od_walk(o,i,m,depth+1)) return 0;
      memcpy(d->layername,old,sizeof old),d->force=1;
      continue;
    }
    int custom=j_tag(s,"<draw:custom-shape"),frame=j_tag(s,"<draw:frame");
    ODStyle v={.fg=0xffcf9f72,.line=0xff000000,.color=0xff000000,.alpha=1,.la=1,.w=1,.size=18,.fill=!frame,.stroke=!frame,.pen={.cap=1},.center=custom,.align=custom};
    od_style(o,&v,s,"draw:style-name",0),od_style(o,&v,s,"draw:text-style-name",0);
    float x=vg_at(s,"svg:x",0,D.w),y=vg_at(s,"svg:y",0,D.h),w=vg_at(s,"svg:width",0,D.w),h=vg_at(s,"svg:height",0,D.h);
    int image=od_child(o,i,"<draw:image");
    if (image>=0) {
      if (!od_bitmap(o,image,m,x,y,w,h,v)) return 0;
    } else {
      if (v.fill || v.stroke) {
        Shape q={.kind=S_PATH,.alpha=1,.m=m,.width=v.w};
        if (od_form(o,i,&q,x,y,w,h,custom)) {
          if (q.nn>1<<20) return free(q.n),0;
          q.fill=od_fill(o,&v,&q);
          if (v.stroke) q.stroke=od_pen(o,&v),q.line=f_solid(vg_al(v.line,v.la));
          if (!pd_add(d,&(PDState){0},&q)) return 0;
        } else free(q.n),o->limit.lost=1;
      }
      if (!od_text_in(o,i,m,x,y,w,h,v)) return 0;
    }
  }
  return 1;
}
static int od_document(ODR *o) {
  VGTag *t=o->tags.t; PDraw *d=&o->draw; PDF *f=&o->limit;
  if (o->doc<1) return 0;
  FR(i,o->tags.n) if (j_tag(t[i].tag,"<style:page-layout-properties")) { o->tags.points=i+1; break; }
  for (int i=o->doc+1;i<t[o->doc].end;i=t[i].end) if (j_tag(t[i].tag,"<draw:page")) {
    if (!od_dimensions(o,i) || ++f->pages>16384 || f->ops>4000000) return io_limit();
  }
  if (!f->pages) return 0;
  if (!z_dim(f->w,f->h) || (u64)f->w*f->h*f->pages>1ull<<33) return io_limit();
  doc_begin(f->w,f->h); if (!io_ok()) return doc_end(0),0;
  CS.nf=as_image()?1:f->pages,D.fps=1;
  int ok=1; *d=(PDraw){.f=f};
  for (int i=o->doc+1;ok && d->page<CS.nf && i<t[o->doc].end;i=t[i].end) if (j_tag(t[i].tag,"<draw:page")) {
    d->layer=-1,*d->layername=0,d->force=0;
    ODStyle v={.alpha=1,.fg=~0u};
    od_style(o,&v,t[i].tag,"draw:style-name",0);
    if (v.fill) {
      Shape q={.kind=S_PATH,.alpha=1,.m=ID}; pd_rect(&q,0,0,D.w,D.h),q.fill=od_fill(o,&v,&q);
      ok=pd_add(d,&(PDState){0},&q);
    }
    if (ok) ok=od_walk(o,i,ID,0) && pd_page_end(d);
    d->page++;
  }
  if (ok && !CS.nl && !f->lost) ok=!!lay_new(L_VECTOR,"Drawing");
  ok=j_end(ok && io_ok(),0) && io_ok();
  if (ok && f->lost && !as_image()) toast("Some objects could not be imported"),j_lost=1;
  return ok;
}
static int od_load(const char *name,const u8 *data,int n) {
  (void)name;
  if (n<96) return 0;
  ODR o={.z=data,.n=n}; char *content=0,*styles=0;
  if (!memcmp(data,"PK\3\4",4)) {
    char *type=(char *)zip_get(data,n,"mimetype",0);
    if (type && !strstr(type,"opendocument.graphics") && !strstr(type,"opendocument.presentation")) return free(type),0;
    free(type);
    int a=0,b=0; content=(char *)zip_get(data,n,"content.xml",&a);
    if (!content) return 0;
    styles=(char *)zip_get(data,n,"styles.xml",&b);
    if ((u64)a+b>MEM_MAX/2) return free(content),free(styles),0;
  } else {
    if (n>1<<28 || (*data!='<' && *data!=239 && !pd_white(*data))) return 0;
    char sig[2049]; int k=MIN(n,2048); memcpy(sig,data,k),sig[k]=0;
    if (!strstr(sig,"<office:document")) return 0;
    content=malloc(n+1); if (!content) return 0;
    memcpy(content,data,n),content[n]=0,o.flat=1;
  }
  int ok=io_ok() && (!styles || od_tags(&o,styles)) && od_tags(&o,content) && od_document(&o);
  return free(styles),free(content),free(o.tags.t),ok;
}
static const Fmt odg_fmts[]={
  {"odg","OpenDocument drawing",FM_VECTOR|FM_OPEN|FM_SAVE,od_load,od_save},
  {"fodg","Flat OpenDocument drawing",FM_VECTOR|FM_OPEN|FM_SAVE,od_load,od_flat},
  {"odp","OpenDocument slides",FM_ANIM|FM_OPEN|FM_SAVE,od_load,od_slides},{0}};
