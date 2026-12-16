static void vg_b64(Buf *b, const u8 *p, int n) {
  static const char t[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  if (n > MEM_MAX/4*3 || !z_room(b, (n+2)/3*4)) return;
  for (int i = 0; i < n; i += 3) {
    u32 a = p[i] << 16 | (i+1 < n ? p[i+1] << 8 : 0) | (i+2 < n ? p[i+2] : 0);
    b->p[b->n++] = t[a>>18], b->p[b->n++] = t[a>>12&63], b->p[b->n++] = i+1 < n ? t[a>>6&63] : '=', b->p[b->n++] = i+2 < n ? t[a&63] : '=';
  }
}
static void vg_data(Buf *b, Img m) {
  Buf p = {0}; if (m.p) png_write(&p, &m), free(m.p);
  if (p.cap < 0 || !p.n) b->cap = -1;
  else putfmt(b, "data:image/png;base64,"), vg_b64(b, p.p, p.n);
  free(p.p);
}
static void vg_matrix(Buf *b, M m) { putfmt(b, "matrix(%.9g %.9g %.9g %.9g %.9g %.9g)", m.a,m.b,m.c,m.d,m.e,m.f); }
static void vg_xform(Buf *b, M m) { if (memcmp(&m, &ID, sizeof m)) putfmt(b, " transform=\""), vg_matrix(b, m), put8(b,'"'); }
static void vg_color(Buf *b, const char *tag, u32 c) {
  putfmt(b, " %s=\"#%02x%02x%02x\"",tag,CH(c,0),CH(c,1),CH(c,2));
  if (c >> 24 != 255) putfmt(b, " %s-opacity=\"%.6g\"", !strcmp(tag,"stop-color") ? "stop" : tag, (c>>24)/255.);
}
static int vg_gradient(Buf *b, const Paint *p, int *count) {
  if (p->kind < P_LINEAR) return 0;
  int id = ++*count, lin = p->kind == P_LINEAR; const char *type = lin ? "linear" : "radial";
  putfmt(b, "<defs><%sGradient id=\"g%d\" gradientUnits=\"userSpaceOnUse\" %s gradientTransform=\"", type,id,lin ? "x1=\"0\" y1=\"0\" x2=\"1\" y2=\"0\"" : "cx=\"0\" cy=\"0\" r=\"1\"");
  vg_matrix(b,p->g), putfmt(b, "\">");
  FR(i,p->n+2) {
    int j = i-1; putfmt(b, "<stop offset=\"%.9g\"", !i ? 0. : j == p->n ? 1. : p->at[j]/255.);
    vg_color(b, "stop-color", !i ? p->c[0] : j == p->n ? p->c[1] : p->cx[j]), putfmt(b,"/>");
  }
  return putfmt(b,"</%sGradient></defs>\n",type), id;
}
static void vg_ink(Buf *b, const char *tag, const Paint *p, int id) {
  if (!p->kind) putfmt(b, " %s=\"none\"",tag);
  else if (id) putfmt(b, " %s=\"url(#g%d)\"",tag,id);
  else vg_color(b,tag,p->c[0]);
}
static void vg_geometry(Buf *b,const Shape *s) {
  int text=s->kind==S_TEXT,ink=text && !s->nn;
  float z=text?s->size:1;
  if (ink) {
    f_fl.n = 0, f_text(s,ID,T_MAX,0);
    FR(i,f_fl.n) putfmt(b,"%c%.9g %.9g", f_fl.p[i].brk ? 'M':'L', f_fl.p[i].x,f_fl.p[i].y);
  } else FR(i,s->nn) {
    Node *a = s->n + i; Shape q = *s; if (text) q.closed=1; int j = f_next(&q,i);
    if (!i || a->brk) putfmt(b,"M%.9g %.9g",a->x*z,a->y*z);
    if (j >= 0) {
      V c[4]; f_ctl(s,i,j,c); if (text) FR(k,4) c[k].x*=z,c[k].y*=z;
      if (!f_flatseg(c)) putfmt(b,"C%.9g %.9g %.9g %.9g %.9g %.9g", c[1].x,c[1].y,c[2].x,c[2].y,c[3].x,c[3].y);
      else if (j > i) putfmt(b,"L%.9g %.9g",c[3].x,c[3].y);
      if (j < i) put8(b,'Z');
    }
  }
}
static void vg_path(Buf *b,const Shape *src,M k,float alpha,int *count) {
  const Shape *s=src;Shape outline;
  if(f_varies(src)) {
    if (!f_expand(src,&outline)){b->cap=-1;return;}
    if (src->fill.kind) {
      Shape q=*src;q.line=(Paint){0};
      vg_path(b,&q,k,alpha,count);
    }
    s=&outline;
  }
  int text=s->kind==S_TEXT,ink=text && !s->nn;
  if(ink && s->line.kind && s->width>0) {
    Shape q=f_typepath(s,1);
    vg_path(b,&q,k,alpha,count),free(q.n);
  }
  Paint nil={0};
  const Paint *fill=ink?&nil:&s->fill,*stroke=ink?&s->fill:&s->line;
  int f = vg_gradient(b,fill,count), l = vg_gradient(b,stroke,count);
  putfmt(b,"<path"), vg_xform(b,mul(k,s->m)), vg_ink(b,"fill",fill,f);
  if (stroke->kind) vg_ink(b,"stroke",stroke,l);
  if (text && !ink && stroke->kind) putfmt(b," paint-order=\"stroke fill\"");
  if (stroke->kind || s!=src) {
    putfmt(b," stroke-width=\"%.9g\"",ink?s->size*t_width(s):src->width);
    const LineStyle *q=ink?&(const LineStyle){0}:&src->stroke;
    if(q->cap!=1)putfmt(b," stroke-linecap=\"%s\"",q->cap==2?"square":"round");
    if(q->join!=1)putfmt(b," stroke-linejoin=\"%s\"",q->join==2?"bevel":"round");
    if(q->limit>0)putfmt(b," stroke-miterlimit=\"%.9g\"",q->limit);
    if(q->n) {
      putfmt(b," stroke-dasharray=\"");
      FR(i,q->n)putfmt(b,"%s%.9g",i?" ":"",q->dash[i]);
      putfmt(b,"\" stroke-dashoffset=\"%.9g\"",q->offset);
    }
  }
  const LineStyle *p=&src->stroke;
  if(src->line.kind && (p->placement || p->profile || p->head || p->tail || p->headscale || p->tailscale))
    putfmt(b," data-nib=\"%d %d %d %d %.9g %.9g\"",p->placement,p->profile,p->head,p->tail,p->headscale,p->tailscale);
  if (alpha*s->alpha != 1) putfmt(b," opacity=\"%.9g\"",alpha*s->alpha);
  if (!s->nonzero && !text) putfmt(b," fill-rule=\"evenodd\"");
  if (text) putfmt(b," data-align=\"%d\" data-font=\"%x\" data-track=\"%.9g\" data-leading=\"%.9g\"",s->align,s->font,s->track,s->leading);
  if(text) {
    TypeStyle a=s->type;
    const TypeCurve *c=s->curve;
    if(c) {
      putfmt(b," data-curve=\"%.9g %.9g %d %d",c->len,c->offset,c->closed,c->reverse);
      FR(i,T_SAMPLES+1)putfmt(b," %.9g %.9g",c->p[i].x,c->p[i].y);
      put8(b,'"');
    }
    if(a.flags || *s->runs || a.sx || a.sy || a.shift || a.word || a.bend || a.indent || a.gap) {
      putfmt(b," data-type=\"%d %.9g %.9g %.9g %.9g %.9g %.9g %.9g",a.flags,a.sx,a.sy,a.shift,a.word,a.bend,a.indent,a.gap);
      for(int i=0;i<LEN(s->runs)&&s->runs[i];i++)putfmt(b," %u",s->runs[i]);
      put8(b,'"');
    }
  }
  if (ink && s->line.kind)putfmt(b," data-edge=\"%.9g\"",s->width);
  if (text) putfmt(b, " data-size=\"%.9g\" data-text=\"",s->size), j_escape(b,t_str(s)), put8(b,'"');
  putfmt(b, " d=\"");
  int pos=b->n;
  vg_geometry(b,s);
  if(s!=src) {
    if(b->cap>=0) {
      putfmt(b,"\" data-pen=\"%08x\" data-under=\"%d\" data-center=\"",crc(b->p+pos,b->n-pos),!!src->fill.kind);
      vg_geometry(b,src);
      putfmt(b,"\" data-widths=\"");
      FR(i,src->nn)putfmt(b,"%s%.9g",i?" ":"",src->n[i].w);
    }
    free(outline.n);
  }
  putfmt(b,"\"/>\n");
}
static void vg_image(Buf *b, Img m, int x, int y) {
  putfmt(b, "<image x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" xlink:href=\"",x,y,m.w,m.h), vg_data(b,m), putfmt(b, "\"/>\n");
}
static float vg_sigma(float width) {
  float r=f_radius(width);
  return sqrtf(r*(r+1));
}
static void vg_rgba(Buf *b,const char *name,u32 c) {
  putfmt(b," data-%s=\"#%02x%02x%02x%02x\"",name,CH(c,0),CH(c,1),CH(c,2),CH(c,3));
}
static void vg_filter(Buf *b,const Shape *s,M m,float el,float opacity,int id) {
  R a=f_area(s,m,el);
  float k=f_scale(m),blur=k*s->blur,glow=k*s->glow,shadow=k*s->shadow;
  putfmt(b,"<defs><filter id=\"e%d\" filterUnits=\"userSpaceOnUse\" color-interpolation-filters=\"sRGB\" x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" data-blur=\"%.9g\" data-glow=\"%.9g\" data-shadow=\"%.9g\"",id,a.x0,a.y0,MAX(1,a.x1-a.x0),MAX(1,a.y1-a.y0),blur,glow,shadow);
  vg_rgba(b,"tint",s->tint),vg_rgba(b,"fx",s->fxcol),put8(b,'>');
  const char *in="SourceGraphic";
  if(s->tint>>24) {
    float f=(s->tint>>24)/255.f,h=1-f;
    putfmt(b,"<feColorMatrix type=\"matrix\" values=\"%.7g 0 0 0 %.7g 0 %.7g 0 0 %.7g 0 0 %.7g 0 %.7g 0 0 0 1 0\" result=\"t\"/>",h,f*CH(s->tint,0)/255,h,f*CH(s->tint,1)/255,h,f*CH(s->tint,2)/255);
    in="t";
  }
  if(blur>0) {
    putfmt(b,"<feGaussianBlur in=\"%s\" stdDeviation=\"%.9g\" result=\"b\"/>",in,vg_sigma(blur));
    in="b";
  }
  if(shadow>0 || glow>0) {
    u32 c=s->fxcol>>24?s->fxcol:0xff000000;
    putfmt(b,"<feFlood flood-color=\"#%02x%02x%02x\" flood-opacity=\"%.7g\" result=\"col\"/>",CH(c,0),CH(c,1),CH(c,2),(c>>24)/255.);
    FR(j,2) {
      float radius=j?glow:shadow;
      if(radius<=0)continue;
      putfmt(b,"<feGaussianBlur in=\"%s\" stdDeviation=\"%.9g\"/>",in,vg_sigma(radius));
      if(j)putfmt(b,"<feComponentTransfer><feFuncA type=\"table\" tableValues=\"0 1 1\"/></feComponentTransfer>");
      int t=j?0:(int)(MIN(300,radius)*.7f+.5f);
      putfmt(b,"<feOffset dx=\"%d\" dy=\"%d\" result=\"a%d\"/><feComposite in=\"col\" in2=\"a%d\" operator=\"in\" result=\"l%d\"/>",t,t,j,j,j);
    }
    putfmt(b,"<feMerge>");
    if(shadow>0)putfmt(b,"<feMergeNode in=\"l0\"/>");
    if(glow>0)putfmt(b,"<feMergeNode in=\"l1\"/>");
    putfmt(b,"<feMergeNode in=\"%s\"/></feMerge>",in);
  }
  putfmt(b,"</filter></defs>\n<g filter=\"url(#e%d)\" opacity=\"%.9g\">",id,opacity);
}
typedef struct { int id,frame; } VGInstance;
static void vg_layers(Buf *b, int lo, int hi, int f, int *count, int depth,VGInstance *symbols) {
  if (depth > 48) { b->cap = -1; return; }
  int d = hi > lo ? CS.l[hi-1].depth : 0;
  for (int i = lo, j; i < hi && b->cap >= 0; i = j+1) {
    j = r_next(CS.l,i,hi,d); Layer *l = CS.l+j; int filtered=fx_active(l),dir = l->kind == L_FOLDER && !filtered;
    Cel *c = 0; M k = ID; float a = 1; int path = l->kind == L_VECTOR && !filtered && key_eval(l,f,&c,&k,&a);
    int bake=filtered && l->style && !l->style->mute;
    int mask=0,clip=0,vm=!bake && l->path.c && !l->phide && l->pdensity;
    int simple=vm && l->pdensity==100 && !l->pinvert && !l->pfeather && l->path.c->ns;
    if(simple)FR(n,l->path.c->ns)if(l->path.c->s[n].pathop)simple=0;
    if(simple) {
      clip=++*count,vm=0;
      putfmt(b,"<defs><clipPath id=\"v%d\">",clip);
      FR(n,l->path.c->ns) {
        Shape q=l->path.c->s[n];
        q.closed=1;
        putfmt(b,"<path clip-rule=\"%s\"",q.nonzero?"nonzero":"evenodd"),vg_xform(b,q.m);
        putfmt(b," d=\""),vg_geometry(b,&q),putfmt(b,"\"/>");
      }
      putfmt(b,"</clipPath></defs>\n");
    }
    if(!bake && (l->mask || vm)) {
      mask=++*count;
      Img m={malloc((size_t)D.w*D.h*4),D.w,D.h};
      if(!m.p){b->cap=-1;return;}
      u8 *a=(u8 *)m.p;
      if(vm && !path_clip(l,ID,0,a)){free(m.p);b->cap=-1;return;}
      for(int n=D.w*D.h-1;n>=0;n--) {
        int v=vm?a[n]:255;
        if(l->mask && (!vm || !l->mhide))v=(v*l->mask[n]+127)/255;
        m.p[n]=0xffffff|(u32)v<<24;
      }
      putfmt(b,"<defs><mask id=\"m%d\" maskUnits=\"userSpaceOnUse\" x=\"0\" y=\"0\" width=\"%d\" height=\"%d\" mask-type=\"alpha\">",mask,D.w,D.h);
      vg_image(b,m,0,0),putfmt(b,"</mask></defs>\n");
    }
    putfmt(b,"<g inkscape:groupmode=\"layer\" inkscape:label=\""),j_escape(b,l->name);
    putfmt(b,"\" data-kind=\"%d\" data-blend=\"%d\"",dir ? L_FOLDER : path ? L_VECTOR : L_RASTER,l->blend);
    if(mask)putfmt(b," %s=\"url(#m%d)\"",l->mhide && !vm?"data-mask-hidden":"mask",mask);
    if(clip)putfmt(b," clip-path=\"url(#v%d)\"",clip);
    if (l->clip) putfmt(b," data-clip=\"1\"");
    if (l->lock) putfmt(b," data-lock=\"1\"");
    if (!l->vis) putfmt(b," display=\"none\"");
    if (l->op != 255) putfmt(b," opacity=\"%.9g\"",l->op/255.);
    if (l->blend && l->blend != B_PASS) putfmt(b," style=\"mix-blend-mode:%s\"",j_svg[l->blend]);
    putfmt(b,">\n");
    if (dir) vg_layers(b,i,j,f,count,depth+1,symbols);
    else if (path) {
      int el = f - key_at(l,f)->f;
      FR(q,c->ns) {
        Shape *s=c->s+q,tmp;
        int effect=s->tint>>24 || s->glow>0 || s->blur>0 || s->shadow>0;
        int group=effect || (a*s->alpha<1 && s->line.kind && s->fill.kind && (s->kind==S_TEXT || f_varies(s)));
        if(effect)vg_filter(b,s,k,el,a*s->alpha,++*count);
        else if(group)putfmt(b,"<g data-shape=\"1\" opacity=\"%.9g\">",a*s->alpha);
        if(group)tmp=*s,tmp.alpha=1,s=&tmp;
        float alpha=group?1:a;
        if (s->kind == S_SYM) {
          if(s->sym<=0 || s->sym>=D.ns) {b->cap=-1;return;}
          VGInstance *r=symbols+s->sym;
          int frame=f_frame(s,el);
          if(!r->id || r->frame!=frame) {
            int before=D.cur;D.cur=s->sym;
            r->id=++*count,r->frame=frame;
            putfmt(b,"<defs><g id=\"s%d\" data-symbol=\"",r->id),j_escape(b,CS.name),putfmt(b,"\">\n");
            vg_layers(b,0,CS.nl,frame,count,depth+1,symbols),D.cur=before,putfmt(b,"</g></defs>\n");
          }
          putfmt(b,"<use xlink:href=\"#s%d\"",r->id),vg_xform(b,mul(k,s->m));
          if(alpha*s->alpha!=1)putfmt(b," opacity=\"%.9g\"",alpha*s->alpha);
          putfmt(b,"/>\n");
        } else vg_path(b,s,k,alpha,count);
        if(group)putfmt(b,"</g>\n");
      }
    } else {
      int x, y; Img m = j_paint(j,f,&x,&y,bake?0:2);
      vg_image(b,m,x,y);
    }
    putfmt(b,"</g>\n");
  }
}
static int vg_save(Buf *b) {
  int g = 0;
  putfmt(b, "<svg xmlns=\"http://www.w3.org/2000/svg\" xmlns:xlink=\"http://www.w3.org/1999/xlink\" xmlns:inkscape=\"http://www.inkscape.org/namespaces/inkscape\" width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\">\n", D.w,D.h,D.w,D.h);
  if (D.bg>>24) putfmt(b,"<rect data-paper=\"1\" width=\"%d\" height=\"%d\"",D.w,D.h), vg_color(b,"fill",D.bg), putfmt(b,"/>\n");
  VGInstance *symbols=calloc(D.ns,sizeof *symbols);
  if(!symbols)return 0;
  vg_layers(b,0,CS.nl,D.f,&g,0,symbols),free(symbols),putfmt(b,"</svg>\n");
  return b->cap >= 0;
}
static int vg_zip(Buf *b) {
  Buf s = {0}; int ok = vg_save(&s);
  if (ok) put(b,"\x1f\x8b\x08\0\0\0\0\0\0\xff",10), zlib(b,s.p,s.n,1), put32(b,crc(s.p,s.n)), put32(b,s.n);
  return free(s.p), ok && b->cap >= 0;
}
static const char *vg_space(const char *s) { return s + strspn(s, " \n\t\r,"); }
static int vg_value(const char **s, float *x) {
  char *e; const char *p = vg_space(*s); double f = strtod(p,&e);
  if (p == e || !(fabs(f) <= 1e6)) return 0;
  return *s = e, *x = f, 1;
}
static float vg_len(float x,const char *u,float unit,float em) {
  return x*(*u=='%'?unit*.01f:!strcmp(u,"pt")?96.f/72:!strcmp(u,"mm")?96.f/25.4f:!strcmp(u,"cm")?96.f/2.54f:!strcmp(u,"in")?96:!strcmp(u,"pc")?16:!strcmp(u,"em")?em:!strcmp(u,"ex")?em*.5f:1);
}
static float vg_at(const char *tag, const char *key, float def, float unit) {
  char a[64]; if (!xml_attr(tag,key,a,sizeof a)) return def;
  const char *p = a; float x; if (!vg_value(&p,&x)) return def;
  return vg_len(x,p,unit,16);
}
static M vg_matrix_in(const char *tag, const char *key) {
  char s[512]; M m = ID; if (!xml_attr(tag,key,s,sizeof s)) return m;
  const char *p = vg_space(s);
  while (*p) {
    const char *q = strchr(p,'('); if (!q) break;
    q++; float v[6]={0}; int n = 0; while (n < 6 && vg_value(&q,v+n)) n++;
    M k = ID;
    if (n == 6 && !strncmp(p,"matrix",6)) memcpy(&k,v,sizeof k);
    else if (n && !strncmp(p,"translate",9)) k.e = v[0], k.f = v[1];
    else if (n && !strncmp(p,"scale",5)) k.a = v[0], k.d = n > 1 ? v[1] : v[0];
    else if (n) {
      float r = v[0] * .0174532925f;
      if (!strncmp(p,"rotate",6)) k = f_about((M){cosf(r),sinf(r),-sinf(r),cosf(r),0,0},(V){v[1],v[2]});
      else if (!strncmp(p,"skewX",5)) k.c = tanf(r);
      else if (!strncmp(p,"skewY",5)) k.b = tanf(r);
    }
    m = mul(m,k); q = vg_space(q); if (*q != ')') break; p = vg_space(q+1);
  }
  return m;
}
static int vg_valid(M m) {
  return fabsf(m.a)+fabsf(m.b)+fabsf(m.c)+fabsf(m.d) < 1e5f && fabsf(m.e)+fabsf(m.f)<1e7f;
}
static void vg_node(Shape *s, V q, int brk) { R_PUSH(s->n,s->nn,(Node){.x = q.x,.y = q.y,.w = 1,.brk = brk}); }
static void vg_cubic(Shape *s, V a, V b, V c) {
  if (!s->nn) return;
  Node *n = s->n+s->nn-1; n->ox = a.x-n->x, n->oy = a.y-n->y;
  R_PUSH(s->n,s->nn,(Node){c.x,c.y,b.x-c.x,b.y-c.y,0,0,1,0});
}
static void vg_arc(Shape *s, V a, V z, float rx, float ry, float deg, int large, int cw) {
  if (a.x == z.x && a.y == z.y) return;
  rx = fabsf(rx), ry = fabsf(ry); if (rx < 1e-4f || ry < 1e-4f) return vg_node(s,z,0);
  double an = deg * .017453292519943295, c = cos(an), d = sin(an);
  double x = ((a.x-z.x)*c + (a.y-z.y)*d) / (2*rx), y = ((a.y-z.y)*c - (a.x-z.x)*d) / (2*ry);
  double j = x*x + y*y; if (!(j > 0)) return;
  if (j > 1) { double t = sqrt(j); x /= t, y /= t, rx *= t, ry *= t, j = 1; }
  if (rx > 1e7 || ry > 1e7) return vg_node(s,z,0);
  double k = (large == cw ? -1 : 1)*sqrt((1-j)/j), u = k*y, v = -k*x;
  M m = {rx*c,rx*d,-ry*d,ry*c,(a.x+z.x)*.5+u*rx*c-v*ry*d,(a.y+z.y)*.5+u*rx*d+v*ry*c};
  double p = atan2(y-v,x-u), span = atan2(-y-v,-x-u)-p;
  if (cw && span < 0) span += 6.283185307179586;
  if (!cw && span > 0) span -= 6.283185307179586;
  int n = 1+(int)(fabs(span)/1.570796327); double step = span/n, w = 4./3*tan(step/4);
  FR(i,n) {
    double q = p+step;
    vg_cubic(s,app(m,(V){cos(p)-w*sin(p),sin(p)+w*cos(p)}),app(m,(V){cos(q)+w*sin(q),sin(q)-w*cos(q)}),i+1 == n ? z : app(m,(V){cos(q),sin(q)}));
    p = q;
  }
}
static void vg_close(Shape *s, int first) {
  if (first < 0 || first >= s->nn) return;
  Node *a = s->n+first, *q = s->n+s->nn-1;
  if (q > a+1 && a->x == q->x && a->y == q->y) a->ix = q->ix, a->iy = q->iy, s->nn--;
  s->closed = 1;
}
static int vg_parse(Shape *s, const char *p, int points) {
  int cmd = points ? 'M' : 0, last = 0, first = -1; V pos = {0}, handle = {0};
  while (*(p = vg_space(p))) {
    if (!io_ok() || s->nn > 262144) return 0;
    if (strchr("MmLlHhVvQqTtSsCcAaZz",*p)) cmd = *p++;
    int k = cmd & ~32, rel = cmd & 32; if (!cmd) return 0;
    if (k == 'Z') {
      if ((u32)first>=(u32)s->nn) return 0;
      vg_close(s,first), pos = (V){s->n[first].x,s->n[first].y}, last = k, cmd = 0;
      continue;
    }
    int n = k == 'H' || k == 'V' ? 1 : k == 'Q' || k == 'S' ? 4 : k == 'C' ? 6 : k == 'A' ? 7 : 2;
    float a[7]={0};
    FR(i,n) {
      if (k == 'A' && (i == 3 || i == 4)) { p = vg_space(p); if (*p != '0' && *p != '1') return 0; a[i] = *p++-'0'; }
      else if (!vg_value(&p,a+i)) return 0;
    }
    V o = rel ? pos : (V){0}, q = {a[0]+o.x,a[1]+o.y}, b = {a[2]+o.x,a[3]+o.y}, z = q, h = {2*pos.x-handle.x,2*pos.y-handle.y};
    if (k == 'M') first = s->nn, vg_node(s,q,1), cmd = rel ? 'l' : 'L';
    else if (first < 0) return 0;
    else switch (k) {
      case 'H': z.y = pos.y; vg_node(s,z,0); break;
      case 'V': z = (V){pos.x,a[0]+o.y}; vg_node(s,z,0); break;
      case 'Q': case 'T':
        handle = k == 'Q' ? q : last == 'Q' || last == 'T' ? h : pos, z = k == 'Q' ? b : q;
        vg_cubic(s, f_lv(pos,handle,2.f/3), f_lv(z,handle,2.f/3), z); break;
      case 'S': z = b, handle = q; vg_cubic(s,last == 'S' || last == 'C' ? h : pos,q,z); break;
      case 'C': z = (V){a[4]+o.x,a[5]+o.y}, handle = b; vg_cubic(s,q,b,z); break;
      case 'A': z = (V){a[5]+o.x,a[6]+o.y}; vg_arc(s,pos,z,a[0],a[1],a[2],(int)a[3],(int)a[4]); break;
      default: vg_node(s,q,0);
    }
    if (!(fabsf(z.x) <= 1e6 && fabsf(z.y) <= 1e6)) return 0;
    pos = z, last = k;
  }
  return s->nn > 0;
}
static const char *vg_end(const char *p) {
  while((p=strpbrk(p,"\"'>"))) {
    if(*p=='>')return p;
    p=strchr(p+1,*p);if(!p)return 0;
    p++;
  }
  return 0;
}
static char *vg_large(const char *p, const char *key) {
  const char *e=vg_end(p);if(!e || e-p>MEM_MAX/4)return 0;size_t n=e-p;
  char *v = malloc(n+1); if (v && xml_attr(p,key,v,n+1)) return v;
  return free(v), (char *)0;
}
static int vg_shape(const char *p,Shape *s,float vw,float vh) {
  if (j_tag(p,"<path") || j_tag(p,"<polyline") || j_tag(p,"<polygon")) {
    int point = p[2] == 'o'; char *d = vg_large(p,point?"points":"d");
    int ok = d && vg_parse(s,d,point); if (point && j_tag(p,"<polygon")) vg_close(s,0);
    return free(d), ok;
  }
  if (j_tag(p,"<line")) {
    vg_node(s,(V){vg_at(p,"x1",0,vw),vg_at(p,"y1",0,vh)},1),vg_node(s,(V){vg_at(p,"x2",0,vw),vg_at(p,"y2",0,vh)},0);
    return 1;
  }
  int rect=j_tag(p,"<rect");if(!rect&&!j_tag(p,"<circle")&&!j_tag(p,"<ellipse"))return 0;
  float r=vg_at(p,"r",0,hypotf(vw,vh)*.70710678f),rx=vg_at(p,"rx",r,vw),ry=vg_at(p,"ry",rx,vh);if(!rx)rx=ry;
  float w=rect?vg_at(p,"width",0,vw):rx*2,h=rect?vg_at(p,"height",0,vh):ry*2;
  float x=rect?vg_at(p,"x",0,vw):vg_at(p,"cx",0,vw)-rx,y=rect?vg_at(p,"y",0,vh):vg_at(p,"cy",0,vh)-ry;
  if (w <= 0 || h <= 0 || w > 2e6f || h > 2e6f) return 0;
  rx = CL(rx,0,w/2), ry = CL(ry,0,h/2);
  V v[4]={{x,y},{x+w,y},{x+w,y+h},{x,y+h}}; s->closed = 1;
  FR(i,4) {
    V a = v[(i+3)%4], b = v[i], c = v[(i+1)%4];
    V q = {b.x+(a.x-b.x)*rx/w,b.y+(a.y-b.y)*ry/h}, z = {b.x+(c.x-b.x)*rx/w,b.y+(c.y-b.y)*ry/h};
    if (!i || rect) vg_node(s,q,!i);
    if (rx && ry) vg_cubic(s,f_lv(q,b,.55228475f),f_lv(z,b,.55228475f),z);
  }
  vg_close(s,0);
  if(rx && ry && s->nn>=4){
    int n=rect?1:2;Node a[2];
    s->n->brk=0;memcpy(a,s->n,n*sizeof *a);
    memmove(s->n,s->n+n,(s->nn-n)*sizeof *a);
    memcpy(s->n+s->nn-n,a,n*sizeof *a);s->n->brk=1;
  }
  return 1;
}
static int vg_form(const char *p,Shape *s) { return vg_shape(p,s,D.w,D.h); }
typedef struct { const char *tag; int end, next; char id[64]; int parent; char *css,*cls;int symbol; } VGTag;
typedef struct { VGTag *t; int n, used, points, budget, head[2048],floor,nm; u32 bg; } VG;
typedef struct {
  M m; char fill[96], ink[96], color[64]; float fa, ia, alpha, w, size; int vis, align, nz, d, layer, blend, part, ref, fx; float vw,vh,uw,uh; LineStyle stroke;
} VGState;
static unsigned vg_hash(const char *s) { u32 h = 0; while (*s) h = 33*h + (u8)*s++; return h&2047; }
static int vg_find(VG *g, const char *s) {
  if (*s != '#') return -1;
  char a[64]; int n = strcspn(++s," \r\n\t'\")"); if (!n || n >= (int)sizeof a) return -1;
  memcpy(a,s,n), a[n] = 0;
  for (int i = g->head[vg_hash(a)]-1; i >= 0; i = g->t[i].next-1) if (!strcmp(a,g->t[i].id)) return i;
  return -1;
}
static int vg_tags(VG *g, const char *s) {
  int stack[64], d = 0;
  while ((s = strchr(s,'<'))) {
    if (!strncmp(s,"<!--",4)) { s = strstr(s+4,"-->"); if (!s) break; s+=3; continue; }
    if (!strncmp(s,"<![CDATA[",9)) { s=strstr(s+9,"]]>"); if (!s) break; s+=3;continue; }
    const char *e = vg_end(s); if (!e) break;
    if (s[1] == '/') {
      if (d) g->t[stack[--d]].end = g->n;
      if (!d && g->n) return 1;
    } else if (s[1] != '!' && s[1] != '?') {
      if (!g->n && !j_tag(s,"<svg")) return 0;
      if (g->n >= 65535 || d >= LEN(stack)) return 0;
      int i=g->n;if(!R_PUSH(g->t,g->n,(VGTag){s,i+1}))return 0;
      VGTag *t = g->t+i;t->parent=d?stack[d-1]:-1;
      if (xml_attr(s,"id",t->id,sizeof t->id)) { unsigned k = vg_hash(t->id); t->next = g->head[k], g->head[k] = i+1; }
      if (e[-1] != '/') stack[d++] = i; else if (!d) return 1;
    }
    s = e+1;
  }
  return 0;
}
static void vg_free(VG *g) { FR(i,g->n)free(g->t[i].css); free(g->t); }
static const char vg_ws[]=" \t\r\n";
static int vg_simple(VGTag *t,const char *s,const char *end) {
  int n=end-s;
  if(n==1 && *s=='*')return 1;
  if(n==5 && !memcmp(s,":root",5))return t->parent<0;
  if(!n)return 0;
  while(s<end) {
    char key=*s;
    if(key=='#'||key=='.')s++;
    else if(key=='*'){s++;continue;}
    const char *a=s;
    while(s<end && *s!='.' && *s!='#')s++;
    n=s-a;
    if(!n)return 0;
    if(key=='#') { if(strlen(t->id)!=(size_t)n||memcmp(t->id,a,n))return 0; }
    else if(key=='.') {
      const char *p=t->cls;
      if(!p)return 0;
      for(;;) {
        p+=strspn(p,vg_ws); if(!*p)return 0;
        int l=strcspn(p,vg_ws);if(l==n&&!memcmp(p,a,l))break;
        p+=l;
      }
    } else if(strncmp(t->tag+1,a,n)||!strchr(" \r\n\t/>",t->tag[1+n]))return 0;
  }
  return 1;
}
static int vg_match(VG *g,int i,const char *s,const char *e) {
  int next=1;
  for(;;) {
    while(e>s && strchr(vg_ws,e[-1]))e--;
    const char *a=e;
    while(a>s && !strchr(" \r\n\t>",a[-1]))a--;
    if(a==e)return 0;
    while(i>=0 && !vg_simple(g->t+i,a,e)) {
      if(next)return 0;
      i=g->t[i].parent;
    }
    if(i<0)return 0;
    i=g->t[i].parent,e=a;
    while(e>s && strchr(vg_ws,e[-1]))e--;
    if(e==s)return 1;
    if((next=e[-1]=='>'))e--;
  }
}
typedef struct { const char *sel,*end,*rule; int n,key; } VGRule;
static int vg_cmp(const void *a,const void *b) {
  const VGRule *x=a,*y=b;
  return x->key!=y->key ? x->key-y->key : (x->sel>y->sel)-(x->sel<y->sel);
}
static int vg_styles(VG *g) {
  Buf text={0};VGRule *r=0;int nr=0;
  FR(i,g->n) if(j_tag(g->t[i].tag,"<style")) {
    const char *s=vg_end(g->t[i].tag)+1,*end=strstr(s,"</style");
    if(!end || end-s>1<<20)continue;
    while(s<end) {
      if(!strncmp(s,"/*",2)) {s=strstr(s+2,"*/");if(!s)break;s+=2;}
      else if(!strncmp(s,"<![CDATA[",9))s+=9;
      else if(!strncmp(s,"]]>",3))s+=3;
      else put8(&text,*s++);
    }
  }
  put8(&text,0);
  if(text.cap<0)return free(text.p),0;
  const char *p=(char*)text.p;
  while(*p && nr<4096) {
    const char *q=strchr(p,'{'),*e=q?strchr(q+1,'}'):0;if(!e)break;
    while(p<q && nr<4096) {
      const char *a=p;int k=0;
      while(p<q && *p!=',') {
        if(k<10000000)k+=*p=='#'?10000:*p=='.'?100:(p==a||strchr(" \n\t\r>",p[-1]))&&*p!='*'&&!strchr(" \n\t\r>",*p);
        p++;
      }
      if(!R_PUSH(r,nr,(VGRule){a,p,q+1,(int)(e-q-1),k}))return free(text.p),free(r),0;
      p++;
    }
    p=e+1;
  }
  if(nr>1)qsort(r,nr,sizeof *r,vg_cmp);
  int total=0,ok=1;
  if(nr)FR(i,g->n) {
    char c[512];
    if(xml_attr(g->t[i].tag,"class",c,sizeof c)) {
      int n=(int)strlen(c)+1;
      if((g->t[i].cls=malloc(n)))memcpy(g->t[i].cls,c,n);
    }
  }
  FR(i,g->n) {
    VGTag *t=g->t+i; Buf b={0};char css[4096];
    FR(j,nr)if(vg_match(g,i,r[j].sel,r[j].end)){
      put(&b,r[j].rule,r[j].n),put8(&b,';');
      if(b.n>65536)break;
    }
    if(xml_attr(t->tag,"style",css,sizeof css))put(&b,css,strlen(css));
    if(b.n)put8(&b,0);
    total+=b.n;t->css=(char*)b.p;
    if(total>1<<24 || b.cap<0){ok=0;break;}
  }
  FR(i,g->n)free(g->t[i].cls),g->t[i].cls=0;
  return free(text.p),free(r),ok;
}
static int vg_prop(const VGTag *t,const char *key,char *v,int cap) {
  if(t->css) {
    int k=strlen(key),locked=0,n=0;
    const char *value=0;
    for(const char *p=vg_space(t->css); *p;) {
      const char *e=p+strcspn(p,";"),*q=p+strcspn(p,":; \r\n\t"),*end=e;
      if(q-p==k && !memcmp(p,key,k) && *(q=vg_space(q))==':') {
        q=vg_space(q+1);
        while(end>q && strchr(vg_ws,end[-1]))end--;
        int imp=end-q>=10&&!memcmp(end-10,"!important",10);
        if(imp) {end-=10;while(end>q && strchr(vg_ws,end[-1]))end--;}
        if(end>q && (!locked||imp))value=q,n=MIN(cap-1,(int)(end-q)),locked=imp;
      }
      p=vg_space(e+(*e==';'));
    }
    if(value) {
      if(n==7 && !memcmp(value,"inherit",7))return 0;
      memcpy(v,value,n),v[n]=0;return 1;
    }
  }
  char a[256];
  if(cap>256)return xml_attr(t->tag,key,v,cap);
  if(!xml_attr(t->tag,key,a,cap)||!strcmp(a,"inherit"))return 0;
  strcpy(v,a);
  return 1;
}
static float vg_number(const VGTag *s,const char *key,float def) {
  char a[64]; const char *p = a; float x;
  if (!vg_prop(s,key,a,sizeof a) || !vg_value(&p,&x)) return def;
  return *p == '%' ? x*.01f : x;
}
static float vg_csslen(const VGTag *t,const char *key,float def,float unit,float em) {
  char b[48];const char *p=b;float f;
  if(!vg_prop(t,key,b,sizeof b)||!vg_value(&p,&f))return def;
  return vg_len(f,p,unit,em);
}
static void vg_line(const VGTag *t,VGState *v) {
  char a[256];LineStyle *s=&v->stroke;
  float d=hypotf(v->vw,v->vh)*.70710678f;
  v->size=vg_csslen(t,"font-size",v->size,v->size,v->size);
  v->w=vg_csslen(t,"stroke-width",v->w,d,v->size);
  if(vg_prop(t,"stroke-linejoin",a,sizeof a))s->join=!strcmp(a,"bevel")?2:!strcmp(a,"round")?0:1;
  if(vg_prop(t,"stroke-linecap",a,sizeof a))s->cap=!strcmp(a,"square")?2:!strcmp(a,"round")?0:1;
  s->limit=CL(vg_number(t,"stroke-miterlimit",s->limit),0,1000);
  s->offset=CL(vg_csslen(t,"stroke-dashoffset",s->offset,d,v->size),-1e6,1e6);
  if(vg_prop(t,"stroke-dasharray",a,sizeof a)) {
    const char *p=a;float x;int n=0;
    while(n<8 && vg_value(&p,&x)){
      if(x<0){n=0;break;}
      char u[8]={0};int k=strspn(p,"%abcdefghijklmnopqrstuvwxyz");
      if(k>=8){n=0;break;}memcpy(u,p,k);p+=k;
      s->dash[n++]=MIN(1e6f,vg_len(x,u,d,v->size));
    }
    s->n=n;
  }
}
static u32 vg_al(u32 c,float a) { return (c&0xffffff) | (u32)((c>>24)*CL(a,0.f,1.f)+.5f)<<24; }
static u32 vg_rgb(const char *v,float a) {
  char s[96]; int k = 0;
  for (;v[k] && k+1 < (int)sizeof s;k++) s[k] = v[k]>='A'&&v[k]<='Z' ? v[k]+32 : v[k];
  s[k] = 0; const char *p = vg_space(s); u32 c = 0xff000000;
  if (*p == '#') {
    int n = strspn(++p,"0123456789abcdef"); if (n!=3 && n!=4 && n!=6 && n!=8) return 0;
    int j = n >= 6 ? 2 : 1; u32 ch[4]={0,0,0,255};
    FR(i,n/j) {
      int d = *p >= 'a' ? *p-'a'+10 : *p-'0'; p++;
      if (j == 2) d = d*16+(*p >= 'a' ? *p-'a'+10 : *p-'0'),p++; else d *= 17;
      ch[i] = d;
    }
    c = RGBA(ch[0],ch[1],ch[2],ch[3]);
  } else if (!strncmp(p,"rgb",3)||!strncmp(p,"hsl",3)) {
    int hsl = *p=='h'; p = strchr(p,'('); if (!p) return 0;
    float f[]={0,0,0,1}; p++;
    FR(i,4) {
      p = vg_space(p); if (*p=='/') p++;
      float x; if (!vg_value(&p,&x)) break;
      if (*p == '%') x /= 100,p++; else if (hsl && !i) {
        if (!strncmp(p,"turn",4)) p+=4;
        else if (!strncmp(p,"rad",3)) p+=3,x/=6.2831853f;
        else { if (!strncmp(p,"deg",3)) p+=3; x/=360; }
        x -= floorf(x);
      } else if (!hsl && i<3) x /= 255;
      f[i] = CL(x,0.f,1.f);
    }
    if (hsl) { float t = f[2]+f[1]*MIN(f[2],1-f[2]); c = u_hsv(f[0],t>0 ? 2-2*f[2]/t:0,t); }
    else c = RGBA(f[0]*255+.5f,f[1]*255+.5f,f[2]*255+.5f,255);
    a *= f[3];
  } else {
    static const char names[] =
      "alicebluef0f8ff\0""antiquewhitefaebd7\0""aqua00ffff\0""aquamarine7fffd4\0""azuref0ffff\0"
      "beigef5f5dc\0""bisqueffe4c4\0""black000000\0""blanchedalmondffebcd\0""blue0000ff\0"
      "blueviolet8a2be2\0""browna52a2a\0""burlywooddeb887\0""cadetblue5f9ea0\0""chartreuse7fff00\0"
      "chocolated2691e\0""coralff7f50\0""cornflowerblue6495ed\0""cornsilkfff8dc\0""crimsondc143c\0"
      "cyan00ffff\0""darkblue00008b\0""darkcyan008b8b\0""darkgoldenrodb8860b\0""darkgraya9a9a9\0"
      "darkgreen006400\0""darkgreya9a9a9\0""darkkhakibdb76b\0""darkmagenta8b008b\0""darkolivegreen556b2f\0"
      "darkorangeff8c00\0""darkorchid9932cc\0""darkred8b0000\0""darksalmone9967a\0""darkseagreen8fbc8f\0"
      "darkslateblue483d8b\0""darkslategray2f4f4f\0""darkslategrey2f4f4f\0""darkturquoise00ced1\0""darkviolet9400d3\0"
      "deeppinkff1493\0""deepskyblue00bfff\0""dimgray696969\0""dimgrey696969\0""dodgerblue1e90ff\0"
      "firebrickb22222\0""floralwhitefffaf0\0""forestgreen228b22\0""fuchsiaff00ff\0""gainsborodcdcdc\0"
      "ghostwhitef8f8ff\0""goldffd700\0""goldenroddaa520\0""gray808080\0""green008000\0"
      "greenyellowadff2f\0""grey808080\0""honeydewf0fff0\0""hotpinkff69b4\0""indianredcd5c5c\0"
      "indigo4b0082\0""ivoryfffff0\0""khakif0e68c\0""lavendere6e6fa\0""lavenderblushfff0f5\0"
      "lawngreen7cfc00\0""lemonchiffonfffacd\0""lightblueadd8e6\0""lightcoralf08080\0""lightcyane0ffff\0"
      "lightgoldenrodyellowfafad2\0""lightgrayd3d3d3\0""lightgreen90ee90\0""lightgreyd3d3d3\0""lightpinkffb6c1\0"
      "lightsalmonffa07a\0""lightseagreen20b2aa\0""lightskyblue87cefa\0""lightslategray778899\0""lightslategrey778899\0"
      "lightsteelblueb0c4de\0""lightyellowffffe0\0""lime00ff00\0""limegreen32cd32\0""linenfaf0e6\0"
      "magentaff00ff\0""maroon800000\0""mediumaquamarine66cdaa\0""mediumblue0000cd\0""mediumorchidba55d3\0"
      "mediumpurple9370db\0""mediumseagreen3cb371\0""mediumslateblue7b68ee\0""mediumspringgreen00fa9a\0""mediumturquoise48d1cc\0"
      "mediumvioletredc71585\0""midnightblue191970\0""mintcreamf5fffa\0""mistyroseffe4e1\0""moccasinffe4b5\0"
      "navajowhiteffdead\0""navy000080\0""oldlacefdf5e6\0""olive808000\0""olivedrab6b8e23\0"
      "orangeffa500\0""orangeredff4500\0""orchidda70d6\0""palegoldenrodeee8aa\0""palegreen98fb98\0"
      "paleturquoiseafeeee\0""palevioletreddb7093\0""papayawhipffefd5\0""peachpuffffdab9\0""perucd853f\0"
      "pinkffc0cb\0""plumdda0dd\0""powderblueb0e0e6\0""purple800080\0""rebeccapurple663399\0"
      "redff0000\0""rosybrownbc8f8f\0""royalblue4169e1\0""saddlebrown8b4513\0""salmonfa8072\0"
      "sandybrownf4a460\0""seagreen2e8b57\0""seashellfff5ee\0""siennaa0522d\0""silverc0c0c0\0"
      "skyblue87ceeb\0""slateblue6a5acd\0""slategray708090\0""slategrey708090\0""snowfffafa\0"
      "springgreen00ff7f\0""steelblue4682b4\0""tand2b48c\0""teal008080\0""thistled8bfd8\0"
      "tomatoff6347\0""turquoise40e0d0\0""violetee82ee\0""wheatf5deb3\0""whiteffffff\0"
      "whitesmokef5f5f5\0""yellowffff00\0""yellowgreen9acd32\0";
    if (!strcmp(p,"transparent") || !strcmp(p,"none")) return 0;
    size_t n = strcspn(p," \n\r\t");
    for (const char *q = names; *q; q += strlen(q)+1)
      if (strlen(q) == n+6 && !memcmp(p,q,n)) { u32 rgb = strtoul(q+n,0,16); c = HX(rgb); break; }
  }
  return vg_al(c,a);
}
static Paint vg_paint(VG *g,const char *v,float alpha,Box b,VGState *st) {
  if (!strcmp(v,"none"))return (Paint){0};
  if (!strcmp(v,"currentColor")||!strcmp(v,"currentcolor"))v=st->color;
  if (strncmp(v,"url(",4))return f_solid(vg_rgb(v,alpha));
  int i=vg_find(g,v+4+strspn(v+4," '\""));
  if(i<0)return (Paint){0};
  const char *s=g->t[i].tag;
  int lin=j_tag(s,"<linearGradient");
  if(!lin && !j_tag(s,"<radialGradient"))return (Paint){0};
  int chain[12],depth=0,ob=1,n=0,stop[256];u32 c[256];M xf=ID;
  for(;i>=0 && depth<LEN(chain);) {
    chain[depth++]=i;
    s=g->t[i].tag;
    char a[96];
    if(!n)for(int k=i+1;k<g->t[i].end && n<LEN(c) && --g->budget>=0;k=g->t[k].end) {
      VGTag *t=g->t+k;
      if(!j_tag(t->tag,"<stop"))continue;
      char col[96]="black";vg_prop(t,"stop-color",col,sizeof col);
      if(!strcmp(col,"currentColor") && !vg_prop(t,"color",col,sizeof col) && !vg_prop(g->t+i,"color",col,sizeof col))strcpy(col,st->color);
      c[n]=vg_rgb(col,alpha*vg_number(t,"stop-opacity",1));
      float pos=vg_number(t,"offset",0);
      stop[n]=CL((int)(pos*255+.5f),n?stop[n-1]:0,255),n++;
    }
    i=(xml_attr(s,"href",a,sizeof a)||xml_attr(s,"xlink:href",a,sizeof a))?vg_find(g,a):-1;
  }
  if(!n)return (Paint){0};
  for(int j=depth-1;j>=0;j--) {
    char a[32];s=g->t[chain[j]].tag;
    if(xml_attr(s,"gradientUnits",a,sizeof a))ob=strcmp(a,"userSpaceOnUse")!=0;
    if(xml_attr(s,"gradientTransform",a,sizeof a))xf=vg_matrix_in(s,"gradientTransform");
  }
  float w=ob?1:st->vw,h=ob?1:st->vh,r=ob?1:hypotf(w,h)*.70710678f;
  float x=lin?0:w*.5f,y=lin?0:h*.5f,u=lin?w:r*.5f,z=0;
  for(int j=depth-1;j>=0;j--) {
    s=g->t[chain[j]].tag;
    if(lin)x=vg_at(s,"x1",x,w),y=vg_at(s,"y1",y,h),u=vg_at(s,"x2",u,w),z=vg_at(s,"y2",z,h);
    else x=vg_at(s,"cx",x,w),y=vg_at(s,"cy",y,h),u=vg_at(s,"r",u,r);
  }
  if(lin)u-=x,z-=y;
  if(n==1||(!u&&!z))return f_solid(c[n-1]);
  M m=mul(xf,(M){u,z,-z,u,x,y});
  if(ob)m=mul((M){b.b.x-b.a.x,0,0,b.b.y-b.a.y,b.a.x,b.a.y},m);
  if(!vg_valid(m))return (Paint){0};
  Paint p={.kind=lin?P_LINEAR:P_RADIAL,.g=m};
  p.c[0]=c[0],p.c[1]=c[n-1];
  int lo=stop[0]==0,hi=n-(stop[n-1]==255),use=MIN(PX,hi-lo);
  FR(j,use) {
    int a=lo+(use>1?(hi-lo-1)*j/(use-1):0);
    p.at[j]=stop[a],p.cx[j]=c[a],p.n++;
  }
  return p;
}
static int vg_layer(VGState v,const char *p,int k) {
  if (v.d > 32 || j_full() || (u64)(CS.nl+1)*TW*TH*sizeof(Tile*) > MEM_MAX/8) return -1;
  char name[96]="";
  if (p) {
    if (!xml_attr(p,"inkscape:label",name,sizeof name)) xml_attr(p,"id",name,sizeof name);
  }
  int blend = j_num(p,"data-blend",v.blend);
  Layer *l = j_lay(k,*name ? name : k == L_FOLDER ? "Group" : k == L_RASTER ? "Image" : "Paths",v.d,CL(blend,0,B_N-1),v.alpha*255+.5f,v.vis);
  if(!l)return -1;
  if (p) l->clip = j_eq(p,"data-clip","1"), l->lock = j_eq(p,"data-lock","1"),l->mhide=xml_attr(p,"data-mask-hidden",name,sizeof name);
  return CS.nl-1;
}
static int vg_stamp(Cel *c, Img m, M a) {
  int ok=1;
  if (r_int(a)) cel_blit(c,&m,roundf(a.e),roundf(a.f));
  else {
    int W = m.w+2, H = m.h+2; u32 *rgba = calloc((size_t)W*H,4);
    if (!rgba) return free(m.p),0;
    FR(j,m.h) FR(k,m.w) rgba[(j+1)*W+k+1]=premul(m.p[j*m.w+k]);
    R b = isect(CANVAS,r_bbox(a,(R){0,0,m.w,m.h}));
    if (!empty(b)) {
      a.e -= b.x0, a.f -= b.y0;
      M u=inv(a); float h[9]={u.a,u.c,u.e+1,u.b,u.d,u.f+1,0,0,1};
      Surf o = r_surf(b.x1-b.x0,b.y1-b.y0);
      if (o.p) r_warp(rgba,W,H,h,hypotf(u.a,u.c),hypotf(u.b,u.d),1,&o,o.clip),r_stamp(c,&o,b.x0,b.y0,255,0,0),free(o.p);
      else ok = 0;
    }
    free(rgba);
  }
  return free(m.p),ok;
}
static int vg_viewbox(const char *s,float *v) {
  char b[192];if(!xml_attr(s,"viewBox",b,sizeof b))return 0;
  const char *p=b;FR(i,4)if(!vg_value(&p,v+i))return -1;
  return v[2]>0&&v[3]>0?1:-1;
}
static M vg_fit(const char *s,float w,float h,float *v) {
  if(!v[2])return ID;
  float x=w/v[2],y=h/v[3],dx=0,dy=0;
  char a[64]="xMidYMid";
  xml_attr(s,"preserveAspectRatio",a,sizeof a);
  if(!strstr(a,"none")) {
    x=y=strstr(a,"slice")?MAX(x,y):MIN(x,y);
    dx=(w-v[2]*x)*(strstr(a,"xMin")?0:strstr(a,"xMax")?1:.5f);
    dy=(h-v[3]*y)*(strstr(a,"YMin")?0:strstr(a,"YMax")?1:.5f);
  }
  return (M){x,0,0,y,dx-v[0]*x,dy-v[1]*y};
}
static int vg_bitmap(VGState v,const char *s) {
  char *raw = vg_large(s,"xlink:href"); if (!raw) raw = vg_large(s,"href");
  char *p = raw && !strncmp(raw,"data:image/",11) ? strstr(raw,";base64,") : 0;
  if (!p) return free(raw),0;
  p+=8; int len = strlen(p); Img m = {0}; u8 *d = malloc(len); int n = d ? j_un64(p,len,d,len) : 0; free(raw);
  int ok = n && (png_read(d,n,&m) || jpg_read(d,n,&m)); free(d);
  if (!ok || !m.p) return free(m.p),0;
  float x=vg_at(s,"x",0,v.vw),y=vg_at(s,"y",0,v.vh),w=vg_at(s,"width",m.w,v.vw),h=vg_at(s,"height",m.h,v.vh);
  M a=mul(mul(v.m,(M){1,0,0,1,x,y}),vg_fit(s,w,h,(float[]){0,0,m.w,m.h}));
  if (!vg_valid(a) || w<=0 || h<=0) return free(m.p),0;
  int i = v.layer;
  if (i<0 || CS.l[i].kind!=L_RASTER) i = vg_layer(v,s,L_RASTER);
  if (i<0) return free(m.p),0;
  Cel *c = CS.l[i].k->c;
  return vg_stamp(c,m,a);
}
static int vg_textbody(const char *s, char *out, int cap) {
  const char *p = strchr(s,'>'); if (!p) return 0;
  int n = 0; char t[T_MAX*6+9] = "<t a=\""; int j = 6;
  for (++p; *p && j < (int)sizeof t-9; p++) {
    if (*p == '<') {
      if (j_tag(p,"</text")) break;
      if (!(p = strchr(p,'>'))) break;
    } else if (*p == '"') memcpy(t+j,"&quot;",6),j+=6;
    else if (*p == '\t' || *p == '\n' || *p == '\r' || *p == ' ') { if (j>6 && t[j-1]!=' ') t[j++] = ' '; }
    else t[j++] = *p;
  }
  strcpy(t+j,"\">"); if (xml_attr(t,"a",out,cap)) n = strlen(out);
  if (n && out[n-1]==' ') out[--n] = 0;
  return n;
}
static int vg_ref(VG *g,const VGTag *t,const char *key) {
  char a[128];
  return vg_prop(t,key,a,sizeof a)&&!strncmp(a,"url(",4)?vg_find(g,a+4+strspn(a+4,"'\" \t")):-1;
}
static void vg_fxread(const VG *g,int i,Shape *s) {
  if(i<1 || !j_tag(g->t[i].tag,"<filter"))return;
  VGTag *t=g->t+i;
  char a[96];
  if(xml_attr(t->tag,"data-fx",a,sizeof a)) {
    s->fxcol=vg_rgb(a,1);
    if(xml_attr(t->tag,"data-tint",a,sizeof a))s->tint=vg_rgb(a,1);
    s->blur=CL(vg_number(t,"data-blur",0),0,1e4f);
    s->glow=CL(vg_number(t,"data-glow",0),0,1e4f);
    s->shadow=CL(vg_number(t,"data-shadow",0),0,1e4f);
    return;
  }
  for(int j=i+1;j<t->end && j<i+32;j=g->t[j].end) {
    VGTag *q=g->t+j;
    float r=CL(vg_number(q,"stdDeviation",0)*f_scale(s->m),0,5000);
    if(j_tag(q->tag,"<feGaussianBlur"))s->blur=2*r;
    if(j_tag(q->tag,"<feDropShadow")) {
      float a=vg_number(q,"flood-opacity",1);
      char c[96];
      s->shadow=2*r,s->fxcol=vg_rgb(vg_prop(q,"flood-color",c,sizeof c)?c:"black",a);
    }
  }
}
static int vg_visit(VG *,int,VGState,int);
static int vg_mask(VG *g,VGState v,int at,int ref,int clip,int depth) {
  if(ref<0 || at>=CS.nl)return 1;
  const VGTag *t=g->t+ref;const char *s=t->tag;
  if(!j_tag(s,clip?"<clipPath":"<mask"))return 1;
  int n=D.w*D.h,base=CS.nl,floor=g->floor;
  if((u64)n*++g->nm>MEM_MAX/4)return 0;
  int ob=j_eq(s,clip?"clipPathUnits":"maskContentUnits","objectBoundingBox"),rel=!clip&&!j_eq(s,"maskUnits","userSpaceOnUse");
  Box b=f_nil; M mi=inv(v.m);
  if(ob||rel)for(int j=at;j<base;j++){
    Layer *l=CS.l+j;
    if(l->nk)b=f_jbox(b,f_celbox(l->k->c,mul(mi,l->k->m),0,1));
  }
  M box={MAX(0,b.b.x-b.a.x),0,0,MAX(0,b.b.y-b.a.y),b.a.x,b.a.y};
  char a[32];
  int alpha=vg_prop(t,"mask-type",a,sizeof a)&&!strcmp(a,"alpha");
  VGState w={.m=ob?mul(v.m,box):v.m,.fill="black",.ink="none",.color="black",.fa=1,.ia=1,.alpha=1,.w=1,.size=16,.vis=1,.layer=-1,.nz=1,.part=clip?1:alpha?2:3,.ref=ref,.stroke={1,1},.vw=ob?1:v.vw,.vh=ob?1:v.vh};
  g->floor=base;
  int ok=vg_visit(g,ref,w,depth+1);
  g->floor=floor;
  for(int j=base;ok&&j<CS.nl;j++)if(CS.l[j].kind==L_VECTOR)vec_cache(CS.l[j].k->c),ok=!j_full();
  if(ok) {
    Layer *l=CS.l+base-1;int prev=!!l->mask;
    if(!prev)l->mask=r_mask(0);
    float uw=rel?1:v.vw,uh=rel?1:v.vh;
    float x=vg_at(s,"x",-.1f*uw,uw),y=vg_at(s,"y",-.1f*uh,uh),x1=x+vg_at(s,"width",1.2f*uw,uw),y1=y+vg_at(s,"height",1.2f*uh,uh);
    if(rel)mi=mul(inv(box),mi);
    int cut=!clip && (xml_attr(s,"x",a,sizeof a)||xml_attr(s,"y",a,sizeof a)||xml_attr(s,"width",a,sizeof a)||xml_attr(s,"height",a,sizeof a));
    int rows=MIN(D.h,MAX(1,(1<<20)/D.w));
    Surf mask=r_surf(D.w,rows);ok=mask.p!=0;
    for(int y0=0;ok&&y0<D.h;y0+=rows){
      mask.clip.y1=mask.h=MIN(rows,D.h-y0);
      memset(mask.p,0,4*mask.w*mask.h);
      r_stack(CS.l,base,CS.nl,0,(M){1,0,0,1,0,-y0},&mask);
      FR(j,mask.w*mask.h) {
        u32 c=mask.p[j];
        int a=clip||alpha?c>>24:(54*CH(c,0)+183*CH(c,1)+19*CH(c,2)+128)>>8;
        if(cut&&a) {
          V p=app(mi,(V){j%D.w+.5f,y0+j/D.w+.5f});
          if(p.x<x||p.x>=x1||p.y<y||p.y>=y1)a=0;
        }
        int k=y0*D.w+j;l->mask[k]=prev?(l->mask[k]*a+127)/255:a;
      }
    }
    free(mask.p);
  }
  while(CS.nl>base)r_lfree(CS.l+--CS.nl);
  return ok;
}
static int vg_masks(VG *g,VGState v,int at,int clip,int mask,int depth) {
  return vg_mask(g,v,at,clip,1,depth)&&vg_mask(g,v,at,mask,0,depth);
}
static int vg_center(Shape *q,const char *tag) {
  char nib[128];
  if(q->kind==S_PATH && xml_attr(tag,"data-nib",nib,sizeof nib)) {
    const char *u=nib;float v[6]={0};
    FR(i,6)if(!vg_value(&u,v+i))break;
    q->stroke.placement=CL(v[0],0,2),q->stroke.profile=CL(v[1],0,5);
    q->stroke.head=CL(v[2],0,5),q->stroke.tail=CL(v[3],0,5);
    q->stroke.headscale=CL(v[4],0,3),q->stroke.tailscale=CL(v[5],0,3);
  }
  char h[16];
  if(q->kind!=S_PATH || q->line.kind || !q->fill.kind || !xml_attr(tag,"data-pen",h,sizeof h))return 0;
  char *d=vg_large(tag,"d");
  int ok=d && crc((u8 *)d,(int)strlen(d))==(u32)strtoul(h,0,16);
  free(d);
  if(!ok)return 0;
  char *a=vg_large(tag,"data-center"),*w=vg_large(tag,"data-widths");
  const char *p=w;Shape s=*q;
  s.nn=0,s.n=0,s.closed=0,s.nonzero=0;
  ok=a && w && vg_parse(&s,a,0);
  if (ok) FR(i,s.nn) {
    if(!vg_value(&p,&s.n[i].w) || s.n[i].w<0 || s.n[i].w>1) {ok=0;break;}
  }
  if(ok && *vg_space(p))ok=0;
  free(a),free(w);
  if(!ok)return free(s.n),0;
  s.line=s.fill,s.fill=(Paint){0};
  free(q->n),*q=s;
  return j_eq(tag,"data-under","1");
}
static int vg_joinfill(Shape *a,Shape *s) {
  if(a->kind!=S_PATH || a->line.kind || a->nn!=s->nn || a->closed!=s->closed || a->alpha!=s->alpha || memcmp(&a->m,&s->m,sizeof(M)))return 0;
  FR(i,s->nn) if(a->n[i].brk!=s->n[i].brk || memcmp(a->n+i,s->n+i,offsetof(Node,w)))return 0;
  a->line=s->line,a->width=s->width,a->stroke=s->stroke;
  FR(i,a->nn)a->n[i].w=s->n[i].w;
  return free(s->n),1;
}
static int vg_append(VG *g,VGState v,const char *s,int separate,Shape q,int own,int pair) {
  int l = v.layer;
  if(separate)l=vg_layer(v,s,L_VECTOR),q.alpha=1;
  else if (l < 0 || CS.l[l].kind!=L_VECTOR || l!=CS.nl-1) {
    l = CS.nl-1;
    if (l<g->floor || CS.l[l].mask || CS.l[l].blend || CS.l[l].op!=255 || CS.l[l].depth!=v.d || CS.l[l].kind!=L_VECTOR || strcmp(CS.l[l].name,"Paths") || !CS.l[l].vis) l=vg_layer((VGState){.d=v.d,.vis=1,.alpha=1},0,L_VECTOR);
  }
  if (l<0) return shape_free(&q),0;
  Cel *c=CS.l[l].k->c;
  if(v.fx)vg_fxread(g,v.fx,&q);
  if(own)f_typeedge(c,&q,j_num(s,"data-edge",0));
  if((!pair || !c->ns || !vg_joinfill(c->s+c->ns-1,&q)) && !R_PUSH(c->s,c->ns,q))return shape_free(&q),0;
  return 1;
}
static int vg_instance(VG *g,int ref,const char *name,VGState parent,int depth) {
  VGTag *tag=g->t+ref;
  if(tag->symbol)return tag->symbol;
  if(D.ns>=65535 || depth>32 || (u64)(D.ns+1)*TW*TH*sizeof(Tile*)>MEM_MAX/8)return -1;
  int before=D.cur,floor=g->floor,lay=D.lay,id=D.ns;
  if(!GROW(D.s,D.ns))return -1;
  tag->symbol=-1,g->floor=0,D.cur=id,D.lay=0,D.ns++;
  CS=(Sym){.nf=1};
  u_copy(CS.name,sizeof CS.name,*name?name:"Symbol");
  VGState v={.m=ID,.fill="black",.ink="none",.color="black",.fa=1,.ia=1,.alpha=1,.w=1,.size=16,.vis=1,.layer=-1,.nz=1,.vw=parent.vw,.vh=parent.vh,.stroke={1,1}};
  int ok=1;
  for(int j=ref+1;ok && j<tag->end;j=g->t[j].end)ok=vg_visit(g,j,v,depth+1);
  if(ok && !CS.nl)ok=vg_layer(v,0,L_VECTOR)>=0;
  D.cur=before,D.lay=lay,g->floor=floor;
  return tag->symbol=ok?id:-1;
}
static int vg_visit(VG *g,int i,VGState v,int depth) {
  if (!io_ok() || i < 0 || i>=g->n || depth>42 || --g->budget<0) return 0;
  VGTag t = g->t[i]; const char *s=t.tag; char a[96];
  v.m = mul(v.m,vg_matrix_in(s,"transform")); if (!vg_valid(v.m)) return 0;
  vg_prop(&t,"fill",v.fill,sizeof v.fill), vg_prop(&t,"stroke",v.ink,sizeof v.ink), vg_prop(&t,"color",v.color,sizeof v.color);
  vg_line(&t,&v);
  v.blend=vg_prop(&t,"mix-blend-mode",a,sizeof a)?j_mode(a,0):0;
  v.alpha *= CL(vg_number(&t,"opacity",1),0,1), v.fa = vg_number(&t,"fill-opacity",v.fa), v.ia = vg_number(&t,"stroke-opacity",v.ia);
  if (vg_prop(&t,"visibility",a,sizeof a)) v.vis = !strcmp(a,"visible");
  if (vg_prop(&t,"display",a,sizeof a) && !strcmp(a,"none")) v.vis = 0;
  if (vg_prop(&t,"text-anchor",a,sizeof a)) v.align = !strcmp(a,"end") ? 2 : !strcmp(a,"middle");
  if (vg_prop(&t,"fill-rule",a,sizeof a)) v.nz = strcmp(a,"evenodd")!=0;
  int clip=vg_ref(g,&t,"clip-path"),mask=vg_ref(g,&t,"mask"),base=CS.nl;
  if(mask<0)mask=vg_ref(g,&t,"data-mask-hidden");
  int effect=vg_ref(g,&t,"filter");
  if(effect>0)v.fx=effect;
  int separate=clip>=0||mask>=0||v.blend;
  if(v.part==1) {
    if(vg_prop(&t,"clip-rule",a,sizeof a))v.nz=strcmp(a,"evenodd")!=0;
    strcpy(v.fill,"white"),strcpy(v.ink,"none"),v.alpha=v.fa=1;
  }
  if (j_tag(s,"<use")) {
    if (!xml_attr(s,"href",a,sizeof a) && !xml_attr(s,"xlink:href",a,sizeof a)) return 0;
    int ref=vg_find(g,a);if(ref<0)return 1;
    v.m=mul(v.m,(M){1,0,0,1,vg_at(s,"x",0,v.vw),vg_at(s,"y",0,v.vh)});
    v.ref=ref,v.uw=vg_at(s,"width",0,v.vw),v.uh=vg_at(s,"height",0,v.vh);
    char name[96];
    if(!v.part && j_tag(g->t[ref].tag,"<g") && xml_attr(g->t[ref].tag,"data-symbol",name,sizeof name)) {
      int id=vg_instance(g,ref,name,v,depth);
      if(id<1 || ++g->used>65535 || !vg_valid(v.m))return 0;
      Shape q={.kind=S_SYM,.sym=id,.m=v.m,.alpha=v.alpha,.loop=1};
      return vg_append(g,v,s,separate,q,0,0) && vg_masks(g,v,base,clip,mask,depth);
    }
    if(!separate)return vg_visit(g,ref,v,depth+1);
    VGState group=v;
    v.d++,v.layer=-1,v.vis=1,v.alpha=1;
    return vg_visit(g,ref,v,depth+1)&&vg_layer(group,s,L_FOLDER)>=0&&vg_masks(g,group,base,clip,mask,depth);
  }
  if (!i || j_tag(s,"<g") || j_tag(s,"<svg") || j_tag(s,"<symbol") || j_tag(s,"<a") || (v.part && i==v.ref && (j_tag(s,"<clipPath")||j_tag(s,"<mask")))) {
    if(i && (j_tag(s,"<svg")||j_tag(s,"<symbol"))) {
      if(j_tag(s,"<symbol") && v.ref!=i)return 1;
      float view[4]={0},x=vg_at(s,"x",0,v.vw),y=vg_at(s,"y",0,v.vh);
      float w=v.ref==i&&v.uw?v.uw:vg_at(s,"width",v.vw,v.vw),h=v.ref==i&&v.uh?v.uh:vg_at(s,"height",v.vh,v.vh);
      if(vg_viewbox(s,view)<0||w<=0||h<=0)return 1;
      v.m=mul(mul(v.m,(M){1,0,0,1,x,y}),vg_fit(s,w,h,view));
      v.vw=view[2]?view[2]:w,v.vh=view[3]?view[3]:h;
      if(!vg_valid(v.m))return 0;
    }
    int kind = i ? j_num(s,"data-kind",-1) : -1;
    if (kind < 0 && (separate || (v.alpha!=1 && effect<1 && !j_eq(s,"data-shape","1")) || !v.vis || (i && (j_eq(s,"inkscape:groupmode","layer")||(*t.id && !v.part))))) kind=L_FOLDER;
    VGState group = v;
    if (kind == L_FOLDER) v.d++,v.layer=-1;
    else if (kind==L_VECTOR || kind==L_RASTER) { v.layer=vg_layer(v,s,kind); if (v.layer<0) return 0; }
    if (kind>=0) v.vis=1,v.alpha=1;
    for (int j=i+1;j<t.end;j=g->t[j].end) if (!vg_visit(g,j,v,depth+1)) return 0;
    if(kind==L_FOLDER && vg_layer(group,s,L_FOLDER)<0)return 0;
    return vg_masks(g,group,base,clip,mask,depth);
  }
  if (j_tag(s,"<image")) { if(separate)v.layer=-1; return vg_bitmap(v,s)&&vg_masks(g,v,base,clip,mask,depth); }
  if (!v.part && j_tag(s,"<rect") && j_eq(s,"data-paper","1")) return g->bg=vg_rgb(v.fill,v.fa*v.alpha),1;
  if (!v.vis || v.alpha<=0) return 1;
  Shape q = {.kind=S_PATH,.alpha=v.alpha,.m=ID,.width=CL(v.w,0,1e4f),.nonzero=v.nz,.stroke=v.stroke};
  static char label[T_MAX+1];
  int text=j_tag(s,"<text"), own=xml_attr(s,"data-text",label,sizeof label);
  if (text || own) {
    if (text && !vg_textbody(s,label,sizeof label)) return 1;
    t_assign(&q,label);
    q.kind=S_TEXT, q.align=CL((int)j_num(s,"data-align",v.align),0,2), q.size=CL(vg_number(&t,"data-size",v.size),.1f,10000);
    q.track=CL(j_num(s,"data-track",0),-1,1), q.leading=CL(j_num(s,"data-leading",0),0,5);
    if(own && xml_attr(s,"data-curve",label,sizeof label)) {
      const char *u=label;
      TypeCurve c={0};
      float loop=0,reverse=0;
      int ok=vg_value(&u,&c.len) && vg_value(&u,&c.offset) && vg_value(&u,&loop) && vg_value(&u,&reverse);
      c.closed=!!loop,c.reverse=!!reverse;
      FR(i,T_SAMPLES+1)ok=ok && vg_value(&u,&c.p[i].x) && vg_value(&u,&c.p[i].y);
      if(ok && t_validcurve(&c))q.curve=r_dup(&c,sizeof c);
    }
    char attrs[288];
    if(xml_attr(s,"data-type",attrs,sizeof attrs)) {
      const char *u=attrs;
      float z[8]={0};
      FR(i,8)if(!vg_value(&u,z+i))break;
      q.type=(TypeStyle){CL(z[1],0,5),CL(z[2],0,5),CL(z[3],-4,4),CL(z[4],-4,4),CL(z[5],-4,4),CL(z[6],-8,8),CL(z[7],0,8),CL(z[0],0,255)};
      FR(i,LEN(q.runs)) {
        float r;
        char *end;
        r=strtod(vg_space(u),&end);
        if(!(r>=256 && r<T_MAX*256))break;
        u=end;
        q.runs[i]=(u32)r;
      }
    }
    if (xml_attr(s,"data-font",a,sizeof a)) q.font = (u32)strtoul(a,0,16);
    else if (vg_prop(&t,"font-family",a,sizeof a)) { FR(k,font_count) if (!strcmp(font_names[k],a)) q.font = font_id(k); }
    if (text) {
      v.m = mul(v.m,(M){1,0,0,1,j_num(s,"x",0),j_num(s,"y",0)});
      if (!q.font) q.font = j_eq(s,"font-weight","bold") ? 1 : j_eq(s,"font-style","italic") ? 2 : 0;
      t_bake(&q);
    } else if (q.font>=T_FACES) {
      if (!vg_form(s,&q)) return shape_free(&q),0;
      FR(k,q.nn) { Node *z=q.n+k; z->x/=q.size,z->y/=q.size,z->ix/=q.size,z->iy/=q.size,z->ox/=q.size,z->oy/=q.size; }
    } else strcpy(v.fill,v.ink), v.fa=v.ia;
  } else if (!vg_shape(s,&q,v.vw,v.vh)) return shape_free(&q),1;
  if ((g->points+=q.nn)>1<<20 || ++g->used>65535 || !vg_valid(v.m)) return shape_free(&q),0;
  Box b = f_box(&q,ID,0,0); q.m=v.m;
  q.fill = vg_paint(g,v.fill,v.fa,b,&v);
  if ((q.kind==S_PATH || text || q.nn) && q.width>0) q.line=vg_paint(g,v.ink,v.ia,b,&v);
  int pair=!v.part && vg_center(&q,s);
  if (!q.fill.kind && !q.line.kind) return shape_free(&q),1;
  return vg_append(g,v,s,separate,q,own,pair) && vg_masks(g,v,base,clip,mask,depth);
}
static int vg_setup(VG *g,const char *s,VGState *initial,int *width,int *height) {
  if (!vg_tags(g,s) || !vg_styles(g)) return 0;
  const char *t=g->t->tag;float view[4]={0},w,h;
  if(vg_viewbox(t,view)<0)return 0;
  w=vg_at(t,"width",view[2]?view[2]:300,view[2]?view[2]:300),h=vg_at(t,"height",view[3]?view[3]:150,view[3]?view[3]:150);
  if(!(w>0&&w<=IMG_MAX&&h>0&&h<=IMG_MAX))return 0;
  int W = (int)ceilf(w), H = (int)ceilf(h);
  if (!z_dim(W,H)) return 0;
  VGState v={.m=ID,.fill="black",.ink="none",.color="black",.fa=1,.ia=1,.alpha=1,.w=1,.size=16,.vis=1,.layer=-1,.nz=1,.vw=view[2]?view[2]:w,.vh=view[3]?view[3]:h,.stroke={1,1}};
  v.m=vg_fit(t,w,h,view);
  return *initial=v,*width=W,*height=H,g->budget=1<<18,1;
}
static int j_ksvg(const u8 *d,int n,const char *root,const char *file,int x,int y) {
  char path[512]; snprintf(path,sizeof path,"%s/layers/%s.shapelayer/content.svg",root,file);
  int size=0; char *s=(char *)zip_get(d,n,path,&size); if (!s) return 0;
  if (!size || size>MEM_MAX/4) return free(s),!size;
  int i=CS.nl-1,w,h; VG g={.floor=i}; VGState v;
  int ok=vg_setup(&g,s,&v,&w,&h);
  if (ok) {
    float box[4]={0};
    v.m=vg_viewbox(g.t->tag,box)>0 ? vg_fit(g.t->tag,D.w,D.h,box) : (M){(float)D.w/w,0,0,(float)D.h/h};
    v.layer=i,v.d=CS.l[i].depth,v.m.e+=x,v.m.f+=y;
    FR(j,g.n) if (j_tag(g.t[j].tag,"<g")) { v.part=2;break; }
    ok=vg_valid(v.m) && vg_visit(&g,0,v,0) && CS.nl==i+1 && io_ok();
    if (ok) vec_cache(CS.l[i].k->c);
  }
  return vg_free(&g),free(s),ok && io_ok();
}
static int j_kpath(Zip *z,const Layer *l,int num) {
  if (l->nk!=1 || l->style || fx_active(l) || l->path.c || l->mask || l->k->f || l->k->alpha!=1) return 0;
  Cel *c=l->k->c; if (!c || (!c->ns && c->t && !empty(r_bounds(c)))) return 0;
  FR(i,c->ns) {
    Shape *s=c->s+i;
    if (s->kind==S_SYM || s->blur || s->glow || s->shadow || s->tint>>24) return 0;
  }
  char path[96]; snprintf(path,sizeof path,"Paint/layers/layer%d.shapelayer/content.svg",num);
  Buf b={0}; int count=0;
  putfmt(&b,"<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.9gpt\" height=\"%.9gpt\" viewBox=\"0 0 %d %d\">\n",D.w*.75,D.h*.75,D.w,D.h);
  FR(i,c->ns) vg_path(&b,c->s+i,l->k->m,1,&count);
  putfmt(&b,"</svg>\n");
  if (b.cap<0) z->b.cap=-1; else zip_add(z,path,b.p,b.n,0);
  return free(b.p),1;
}
static int vg_document(VG *g,const char *s) {
  VGState v; int W,H;
  if (!vg_setup(g,s,&v,&W,&H)) return 0;
  doc_begin(W,H);
  int ok=D.s && io_ok() && vg_visit(g,0,v,0);
  if (ok && !CS.nl && g->bg) vg_layer(v,0,L_VECTOR);
  if(ok && D.ns>1) {
    int *cost=calloc(D.ns,sizeof(int));
    ok=cost && j_graph(0,0,cost);
    free(cost);
  }
  for(int j=D.ns-1;ok && j>=0;j--) {
    Sym *d=D.s+j;
    for(int i=0;ok && i<d->nl;i++) if(d->l[i].kind==L_VECTOR)vec_cache(d->l[i].k->c),ok=!j_full();
  }
  return j_end(ok,g->bg);
}
static int vg_load(const char *name,const u8 *d,int n) {
  if (n < 6 || n>MEM_MAX/4) return 0;
  char *s=0;
  if (n>=20 && !memcmp(d,"\x1f\x8b\x08",3)) {
    int flags=d[3],size=0; Rd r={d,n-8,10},t={d+n-8,8};
    if (flags&224) return 0;
    if (flags&4) { int a=rd16(&r);rdn(&r,a); }
    FR(i,2) if (flags&(8<<i)) while (!r.err && rd8(&r)) {}
    if (flags&2) rdn(&r,2);
    u32 check=rd32(&t),len=rd32(&t);
    if (r.err || len>MEM_MAX/4) return 0;
    s=(char*)z_inflate(d+r.i,r.n-r.i,1,&size,len);
    if (!s || size!=(int)len || crc(s,size)!=check) return free(s),0;
    n=size;
  } else {
    int k = n>=3 && !memcmp(d,"\xef\xbb\xbf",3) ? 3:0;
    while (k<n && (d[k]==' ' || d[k]=='\n' || d[k]=='\r' || d[k]=='\t')) k++;
    if (k>=n || d[k]!='<' || !(s=malloc(n+1))) return 0;
    memcpy(s,d,n),s[n]=0;
  }
  if (i_svg(s,n)) return free(s),1;
  VG g={0}; int ok=vg_document(&g,s); return vg_free(&g),free(s),ok;
}
static const Fmt vector_fmts[] = {
  {"svg", "SVG drawing", FM_VECTOR|FM_OPEN|FM_SAVE,vg_load,vg_save},
  {"svgz", "Compressed SVG", FM_VECTOR|FM_OPEN|FM_SAVE,vg_load,vg_zip},
  {0}};
