static void ai_point(Buf *b,M m,V v) {
  V p=app(m,v);
  pd_num(b,p.x),pd_num(b,p.y);
}
static int ai_gradient(PDW *o,const Paint *p,M m) {
  Buf *b=&o->pat;
  int id=++o->state;
  putfmt(b,"%%AI5_BeginGradient: (G%d)\n(G%d) %d %d Bd\n",id,id,p->kind==P_RADIAL,p->n+2);
  FR(i,p->n+2) {
    u32 c=i==0?p->c[0]:i>p->n?p->c[1]:p->cx[i-1];
    FR(k,3)pd_num(b,1-CH(c,k)/255.f);
    put(b,"0 ",2),pd_col(b,c);
    putfmt(b,"2 50 "),pd_num(b,i==0?0:i>p->n?100:p->at[i-1]*100.f/255);
    putfmt(b,"%%_Bs\n");
  }
  putfmt(b,"BD\n%%AI5_EndGradient\n/G%d [",id),pd_shading(b,p),put8(b,91),pd_mat(b,m),put(b,"]] def\n",7);
  return id;
}
static void ai_path(PDW *o,const Shape *s,M m) {
  if(s->nn<2)return;
  Buf *b=&o->cmd;
  int fill=!!s->fill.kind,line=s->line.kind && s->width>0,compound=0;
  if(!fill && !line)return;
  for(int i=1;fill && i<s->nn;i++)if(s->n[i].brk){compound=1;break;}
  int grad=s->fill.kind>=P_LINEAR?ai_gradient(o,&s->fill,mul(m,s->fill.g)):0;
  if(fill && !grad)pd_col(b,s->fill.c[0]),put(b,"Xa\n",3);
  if(line) {
    float z=f_scale(m);
    LineStyle p=pd_line(s->stroke);
    pd_col(b,s->line.c[0]),put(b,"XA\n",3);
    pd_num(b,z*s->width),putfmt(b,"w\n%d J\n%d j\n",pd_tip(p.cap),pd_tip(p.join));
    pd_num(b,p.limit>=1?p.limit:4),put(b,"M\n[",3);
    FR(i,p.n)pd_num(b,p.dash[i]*z);
    put8(b,']'),pd_num(b,p.offset*z),put(b,"d\n",2);
  }
  putfmt(b,"%d XR\n",!s->nonzero);
  if(compound)put(b,"*u\n",3);
  char op=(fill?line?'B':'F':'S')+(s->closed?32:0);
  FR(i,s->nn) {
    Node *p=s->n+i;
    if(!i || p->brk)ai_point(b,m,(V){p->x,p->y}),put(b,"m\n",2);
    int j=f_next(s,i);
    if(j>=0) {
      V v[4];f_ctl(s,i,j,v);
      if(f_flatseg(v))ai_point(b,m,v[3]),put(b,"L\n",2);
      else { for(int k=1;k<4;k++)ai_point(b,m,v[k]);put(b,"C\n",2); }
    }
    if(j<=i) {
      if(grad && i+1==s->nn) {
        M t=mul(m,s->fill.g);
        putfmt(b,"Bb\n1 (G%d) ",grad);
        float z=hypotf(t.a,t.b);
        M g={z,0,0,z,t.e,t.f};
        pd_num(b,t.e),pd_num(b,t.f);
        if(s->fill.kind==P_LINEAR) {
          float k=t.a*t.d-t.b*t.c,d=hypotf(t.c,t.d);
          pd_num(b,atan2f(-t.c*k,t.d*k)*57.2957795f),pd_num(b,d?fabsf(k)/d:z);
          pd_mat(b,ID);
        } else {
          pd_num(b,0),pd_num(b,z);
          if(t.a*t.d<t.b*t.c)t.c=-t.c,t.d=-t.d;
          pd_mat(b,z?mul(t,inv(g)):ID);
        }
        put(b,"Bg\n",3);
      }
      put8(b,op),put8(b,10);
    }
  }
  if(compound)put(b,"*U\n",3);
  if(grad)put(b,"0 BB\n",5);
}
static void ai_photo(Buf *b,Img m,int x,int y,M k) {
  int n=m.w*m.h;
  putfmt(b,"%%AI5_File:\n%%AI5_BeginRaster\n[");
  pd_mat(b,mul(k,(M){1,0,0,-1,x,y}));
  putfmt(b,"] 0 0 %d %d %d %d 8 3 0 0 0 0 XI\n",m.w,m.h,m.w,m.h);
  static const char hex[]="0123456789ABCDEF";
  if(m.p && z_room(b,n*6+2*((n+11)/12))) {
    FR(i,n) {
      if(i%12==0)b->p[b->n++]='%';
      u32 c=m.p[i];
      if((c>>24)!=255)c=over(~0u,premul(c));
      FR(j,3) {
        u8 v=c>>(j*8);
        b->p[b->n++]=hex[v>>4],b->p[b->n++]=hex[v&15];
      }
      if(i%12==11 || i==n-1)b->p[b->n++]='\n';
    }
  } else b->cap=-1;
  putfmt(b,"%%AI5_EndRaster\n"),free(m.p);
}
static void ai_begin(Buf *b,const Layer *l) {
  putfmt(b,"%%AI5_BeginLayer\n1 1 %d 1 0 0 0 79 128 255 Lb\n(",!l->lock);
  for(const u8 *p=(const u8 *)l->name;*p;p++) {
    if(strchr("()\\",*p))put8(b,'\\');
    if(*p<32 || *p>=127)putfmt(b,"\\%03o",*p);
    else put8(b,*p);
  }
  putfmt(b,") Ln\n");
}
static void ai_end(Buf *b) { putfmt(b,"LB\n%%AI5_EndLayer--\n"); }
static void ai_head(Buf *b,int layers,int grad) {
  double w=D.w*.75,h=D.h*.75;
  putfmt(b,"%%!PS-Adobe-3.0\n%%%%Creator: PaintTM (Illustrator 7.0 format)\n%%%%LanguageLevel: 3\n"
    "%%%%BoundingBox: 0 0 %d %d\n%%%%HiResBoundingBox: 0 0 %.2f %.2f\n%%AI5_FileFormat 3.0\n%%AI3_ColorUsage: Color\n"
    "%%AI3_DocumentPreview: None\n%%AI5_ArtSize: %.2f %.2f\n%%AI5_RulerUnits: 2\n%%AI5_NumLayers: %d\n"
    "%%%%EndComments\n%%%%BeginProlog\n%d dict begin\n",(int)ceil(w),(int)ceil(h),w,h,w,h,layers,grad+80);
  putfmt(b,
    "/Lb {10 {pop} repeat gsave} bind def /Ln {pop} bind def /LB {grestore} bind def\n"
    "/Xa {3 array astore /fc exch def} bind def /XA {3 array astore /sc exch def} bind def\n"
    "/w /setlinewidth load def /J /setlinecap load def /j /setlinejoin load def /M /setmiterlimit load def /d /setdash load def\n"
    "/m /moveto load def /L /lineto load def /C /curveto load def /XR {1 eq /even exch def} bind def\n"
    "/compound false def /*u {/compound true def} bind def /*U {/compound false def last} bind def\n"
    "/paint {compound {/last exch def} {exec} ifelse} bind def /grad null def\n"
    "/fillpath {grad null eq {fc aload pop setrgbcolor even {eofill} {fill} ifelse}\n"
    "{gsave even {eoclip} {clip} ifelse newpath tm concat grad shfill grestore newpath} ifelse} bind def\n"
    "/outline {sc aload pop setrgbcolor stroke} bind def /F {{fillpath} paint} bind def /S {{outline} paint} bind def\n"
    "/B {{gsave fillpath grestore outline} paint} bind def /f {closepath F} bind def /s {closepath S} bind def /b {closepath B} bind def\n"
    "/Bd {pop pop pop mark} bind def /BD {cleartomark} bind def /Bb {} def /BB {pop /grad null def} bind def\n"
    "/Bg {10 {pop} repeat cvn load aload pop /tm exch def /grad exch def pop} bind def\n"
    "/XI {6 {pop} repeat /ih exch def /iw exch def 4 {pop} repeat gsave concat 0 ih neg translate iw ih scale /buf iw 3 mul string def\n"
    "iw ih 8 [iw 0 0 ih neg 0 ih] {currentfile buf readhexstring pop} false 3 colorimage grestore} bind def\n"
    "%%%%EndProlog\n%%%%BeginSetup\n");
}
static int ai_save(Buf *b) {
  PDW o={.b=b,.eps=2};
  M m={.75f,0,0,-.75f,0,.75f*D.h};
  int layers=0,merge=0;
  for(int i=0,j;i<CS.nl && b->cap>=0 && o.cmd.cap>=0;i=j+1) {
    j=r_next(CS.l,i,CS.nl,0);
    Layer *l=CS.l+j;
    if(!l->vis || !l->op)continue;
    int at=o.cmd.n;
    ai_begin(&o.cmd,l);
    int pos=o.cmd.n;
    pd_layers(&o,i,j+1,D.f,m,ID,0);
    if(o.flat)merge=j+1,layers=o.state=o.pat.n=o.cmd.n=o.flat=0;
    else if(pos<o.cmd.n)ai_end(&o.cmd),layers++;
    else o.cmd.n=at;
  }
  if(o.pat.cap<0 || o.cmd.cap<0 || o.state>60000)b->cap=-1;
  int bg=D.bg>>24 && D.bg!=~0u;
  ai_head(b,layers+!!(merge||bg||!layers),o.state);
  put(b,o.pat.p,o.pat.n),free(o.pat.p),putfmt(b,"%%%%EndSetup\n");
  if(merge || bg || !layers) {
    ai_begin(b,merge?&(Layer){.name="Composite"}:&j_paper);
    if(merge && b->cap>=0) {
      int full=CS.nl;
      CS.nl=merge;
      Img image=i2_flat();
      CS.nl=full;
      ai_photo(b,image,0,0,m);
    } else if(bg) {
      pd_col(b,over(~0u,premul(D.bg)));
      putfmt(b,"Xa\n0 XR\n0 0 m\n%.2f 0 L\n%.2f %.2f L\n0 %.2f L\n0 0 L\nf\n",.75*D.w,.75*D.w,.75*D.h,.75*D.h);
    }
    ai_end(b);
  }
  put(b,o.cmd.p,o.cmd.n),free(o.cmd.p);
  putfmt(b,"showpage\n%%%%PageTrailer\n%%%%Trailer\nend\n%%%%EOF\n");
  if(b->cap>=0)toast(merge?"Illustrator 7 flattened transparency and layers below it":"Illustrator 7 saves the visible frame with outlined type");
  return b->cap>=0;
}
static void ai_paints(AIRead *s,Rd r) {
  int in=0,n=0;
  AIFill g={0};
  u8 at[PX+2]; u32 color[PX+2];
  while(r.i<r.n && s->n<8192) {
    int begin=r.i;
    while(r.i<r.n && r.p[r.i]!=10 && r.p[r.i]!=13)r.i++;
    Rd l={r.p+begin,r.i-begin};r.i++;
    if(l.n>=18 && !memcmp(l.p,"%AI5_BeginGradient",18)){in=1;g=(AIFill){0};n=0;continue;}
    if(!in || l.n>2048)continue;
    while(l.i<l.n && (pd_white(l.p[l.i]) || l.p[l.i]=='['))l.i++;
    PD args[16],v;int k=0;
    while(k<16 && (v=pd_tok(&l,0)).n)args[k++]=v;
    if(!k)continue;
    if(k==4 && pd_is(args[3],"Bd")) {
      g.name=args[0],g.p.kind=pd_f(args[1],0)?P_RADIAL:P_LINEAR;
    } else if(pd_is(args[0],"BD")) {
      if(g.name.n && n>=2) {
        g.p.c[0]=color[0],g.p.c[1]=color[n-1];
        FR(i,n)if(at[i] && at[i]<255 && g.p.n<PX)g.p.at[g.p.n]=at[i],g.p.cx[g.p.n++]=color[i];
        R_PUSH(s->g,s->n,g);
      }
      in=0;
    } else if(k>=4 && n<LEN(at) && g.name.n) {
      if(pd_is(args[k-1],"Bs"))k--;
      if(k<4)continue;
      int style=pd_f(args[k-3],0),rgb=style==2 || style==4;
      int offset=rgb && k>=10?4:0,count=rgb?3:style?4:1;
      if(offset+count>k-3)continue;
      float values[4]={0};
      FR(i,count)values[i]=pd_f(args[i+offset],0);
      int pos=c_byte(.01f*pd_f(args[k-1],0)),i=n++;
      while(i && at[i-1]>pos)at[i]=at[i-1],color[i]=color[i-1],i--;
      at[i]=pos,color[i]=pd_rgb(values,count);
    }
  }
}
static int ai_raster(PDraw *d,PDState *g,PD *a,int n,Rd *r) {
  float t[6]; if(n<13 || pd_array(d->f,a[0],t,6)!=6)return 0;
  int w=pd_index(a[5]),h=pd_index(a[6]),bits=pd_index(a[7]),ch=pd_index(a[8]),alpha=pd_index(a[9]);
  int binary=pd_index(a[11]),mask=pd_index(a[12]);
  if(!z_dim(w,h) || (ch!=1 && ch!=3 && ch!=4) || (bits!=8 && !(bits==1 && ch==1)) || (u32)alpha>1 || (u32)binary>1)return 0;
  int stride=bits==8?w*ch:(w+7)/8,bytes=stride*h+w*h*alpha;
  if((d->f->pixels+=(u64)w*h)>1ull<<31 || bytes>r->n-r->i)return 0;
  while(r->i<r->n && r->p[r->i]!=10 && r->p[r->i]!=13)r->i++;
  if(r->i<r->n && r->p[r->i++]==13 && r->i<r->n && r->p[r->i]==10)r->i++;
  u8 *keep=0; const u8 *v=0;
  if(binary)v=rdn(r,bytes);
  else {
    if(bytes>(r->n-r->i)/2 || !(keep=malloc(bytes)))return 0;
    int hex=-1,k=0;
    while(k<bytes && r->i<r->n) {
      u8 c=rd8(r);
      if(c=='%' || pd_white(c))continue;
      int nib=pd_nib(c);if(nib<0)break;
      if(hex<0)hex=nib;
      else keep[k++]=hex*16+nib,hex=-1;
    }
    if(k==bytes)v=keep;
  }
  if(!v)return free(keep),0;
  M m=mul(g->m,(M){t[0],t[1],-t[2],-t[3],t[4],t[5]});
  Cel *c=vg_valid(m)?pd_layer(d,g,L_RASTER):0;
  if(!c)return free(keep),0;
  Img img=i2_img(w,h);if(!img.p)return free(keep),0;
  FR(y,h)FR(x,w) {
    int k=y*w+x;
    u32 p=bits==8?pd_rgba(v+k*ch,ch):(v[y*stride+x/8]&(128>>(x&7)))?~0u:0xff000000;
    if(mask)p=(g->p[0].c[0]&0xffffff)|((255u-(p&255))<<24);
    if(alpha)p=(p&0xffffff)|((u32)v[stride*h+k]<<24);
    img.p[k]=p;
  }
  return free(keep),vg_stamp(c,img,m);
}
static int ps_matrix(PD op,PD word,float *v,int n,M *m) {
  M k=ID;
  if(n==2 && pd_is(op,"translate"))k.e=v[0],k.f=v[1];
  else if(n==2 && pd_is(op,"scale"))k.a=v[0],k.d=v[1];
  else if(n==1 && pd_is(op,"rotate")) {
    float a=v[0]*.01745329252f;
    k.a=k.d=cosf(a),k.b=sinf(a),k.c=-k.b;
  } else if(!n && pd_first(word)=='[' && (pd_is(op,"concat") || pd_is(op,"cm"))) {
    Rd r=pd_arr(word);float u[6];
    FR(i,6)u[i]=pd_f(pd_tok(&r,0),0);
    memcpy(&k,u,sizeof k);
  } else return 0;
  return *m=k,1;
}
static int ai_op(PDraw *d,PDState *g,Shape *path,PD *op,PD *a,int n,float *v,Rd *r,int first) {
  AIRead *z=d->ai;
  int c=*op->p;
#define AI_IS(s) pd_is(*op,s)
#define AI_AS(s) (*op=(PD){(const u8 *)(s),(int)strlen(s)})
  M t;
  int arr=n==1 && pd_first(*a)=='[';
  if(op->n>=5 && ps_matrix(*op,arr?*a:(PD){0},v,n-arr,&t)) {
    g->m=mul(g->m,t);return vg_valid(g->m)?1:-1;
  }
  if(AI_IS("setgray") || AI_IS("setrgbcolor") || AI_IS("setcmykcolor")) {
    if(n==1 || n==3 || n==4)g->p[0]=g->p[1]=f_solid(pd_rgb(v,n));
  } else if(AI_IS("clippath")) {
    M u=inv(g->m);if(!vg_valid(u))return -1;
    FR(i,4)vg_node(path,app(u,(V){i==1 || i==2?D.w:0,i>=2?D.h:0}),!i);
    path->closed=1;
  } else if(AI_IS("fill") || AI_IS("eofill") || AI_IS("stroke")) {
    AI_AS(c=='f'?"f":c=='e'?"f*":"S");return 0;
  } else if(AI_IS("Lb") && n>=3) {
    z->hide=!v[0],z->lock=!v[2],d->force=1,*d->layername=0;
  } else if(AI_IS("Ln") && n) {
    int k=pd_string(a[0],(u8 *)d->layername,23);
    d->layername[k]=0,d->force=1;
  } else if(AI_IS("LB"))z->lock=z->hide=0,d->force=1,*d->layername=0;
  else if(AI_IS("Xa") || AI_IS("XA"))g->p[op->p[1]=='A']=f_solid(pd_rgb(v,3));
  else if(AI_IS("x") || AI_IS("X") || AI_IS("Xx") || AI_IS("XX")) {
    int k=op->p[op->n-1]=='X',rgb=op->n==2 && n>=7;
    if(rgb)FR(i,3)v[i]=pd_f(a[i+4],0);
    g->p[k]=f_solid(pd_rgb(v,rgb?3:4));
  } else if(AI_IS("XR"))z->even=v[0]==1;
  else if(AI_IS("*u"))z->compound++,z->op=0;
  else if((op->n==1 && c && strchr("fFsSbBnN",c)) || AI_IS("*U")) {
    if(op->n==2) {
      if(z->compound && --z->compound)return 1;
      c=z->op?z->op:'N';
    } else if(c>='a')vg_close(path,first);
    c|=32;
    if(z->compound)return z->op=c,1;
    AI_AS(c=='f'?(z->even?"f*":"f"):c=='b'?(z->even?"B*":"B"):c=='s'?"S":"n");
    return 0;
  } else if(op->n==1 && c && strchr("LCVY",c)) {
    AI_AS(c=='L'?"l":c=='C'?"c":c=='V'?"v":"y");return 0;
  } else if(AI_IS("Bb"))z->save=g->p[0];
  else if(AI_IS("Bg") && n>=11) {
    int j=pd_first(a[0])=='('?0:1,hit=0;
    if(n-j==11)for(int i=z->n;i--;)if(pd_same(z->g[i].name,a[j])) {
      float angle=pd_f(a[j+3],0)*.01745329252f,len=pd_f(a[j+4],0);
      float x=cosf(angle)*len,y=sinf(angle)*len;
      M m={x,y,-y,x,pd_f(a[j+1],0),pd_f(a[j+2],0)};
      float t[6];FR(k,6)t[k]=pd_f(a[j+5+k],0);
      m=mul(g->m,mul((M){t[0],t[1],t[2],t[3],t[4],t[5]},m));
      if(vg_valid(m) && f_scale(m)>1e-5f)g->p[0]=z->g[i].p,g->p[0].g=m,hit=1;
      break;
    }
    if(!hit)d->f->lost=1;
  } else if(AI_IS("BB")) {
    if(n && v[0]>0 && d->layer>=0 && CS.l[d->layer].kind==L_VECTOR) {
      Cel *c=CS.l[d->layer].k->c;
      if(c && c->ns) {
        Shape *s=c->s+c->ns-1;
        s->line=pd_apply(g->p[1],g->a[1],s->m),s->stroke=g->stroke,s->width=CL(g->width,.01f,1e4f);
        if(v[0]==2)s->closed=1;
      }
    }
    g->p[0]=z->save;
  } else if(AI_IS("XI"))return ai_raster(d,g,a,n,r)?1:-1;
  else if(AI_IS("XF") || AI_IS("p") || AI_IS("P") || AI_IS("XG"))d->f->lost=1;
  else if(AI_IS("To"))z->text=1,g->tm=g->tl=ID;
  else if(AI_IS("TO"))z->text=0;
  else if(AI_IS("Tp") && n>=6) {
    g->tm=g->tl=(M){v[0],v[1],v[2],v[3],v[4],v[5]};
    if(!vg_valid(g->tm))return -1;
  } else if((AI_IS("Tx") || AI_IS("Tj")) && n && z->text) {
    d->f->lost=1;return pd_words(d,g,a[n-1])?1:-1;
  } else return 0;
  return 1;
#undef AI_IS
#undef AI_AS
}
