static void pt_string(Buf *b,const char *s,int cr) {
  Buf u={0};
  c_u16(&u,s);
  if(u.cap<0)b->cap=-1;
  put8(b,'('),put16b(b,0xfeff);
  FR(i,u.n-2) {
    int c=u.p[i];
    if(c=='(' || c==')' || c=='\\')put8(b,'\\');
    put8(b,c);
  }
  free(u.p);
  if(cr)put16b(b,13);
  put8(b,')');
}
static const char *pt_bool(int b) { return b?"true":"false"; }
static void pt_style(Buf *b,const Shape *s,int f) {
  u32 c=s->fill.c[0];
  putfmt(b,"/StyleSheetData << /Font 0 /FontSize %.7f /FauxBold %s /FauxItalic %s /AutoLeading false /Leading %.7f "
    "/HorizontalScale %.7f /VerticalScale %.7f /Tracking %d /AutoKerning true /Kerning 0 /BaselineShift %.7f "
    "/FontCaps %d /FontBaseline %d /Underline %s /Strikethrough %s /Ligatures true /DLigatures false /Tsume 0.0 "
    "/StyleRunAlignment 2 /Language 0 /NoBreak false /FillColor << /Type 1 /Values [ %.7f %.7f %.7f %.7f ] >> "
    "/StrokeColor << /Type 1 /Values [ 1.0 0.0 0.0 0.0 ] >> /FillFlag true /StrokeFlag false /FillFirst false /OutlineWidth 1.0 >> ",
    s->size,pt_bool(f&TF_BOLD),pt_bool(f&TF_ITALIC),t_lead(s),t_sx(s),t_sy(s),(int)roundf(s->track*1000),s->type.shift*s->size,
    f&TF_CAPS?2:!!(f&TF_SMALL),f&TF_SUB?2:!!(f&TF_SUP),pt_bool(f&TF_UNDER),pt_bool(f&TF_STRIKE),
    CH(c,3)/255.,CH(c,0)/255.,CH(c,1)/255.,CH(c,2)/255.);
}
static int pt_align(int a) { return a?3-a:0; }
static void pt_para(Buf *b,const Shape *s) {
  putfmt(b,"/DefaultStyleSheet 0 /Properties << /Justification %d /FirstLineIndent 0.0 /StartIndent 0.0 /EndIndent 0.0 "
    "/SpaceBefore 0.0 /SpaceAfter 0.0 /AutoHyphenate false /WordSpacing [ .8 1.0 1.33 ] /LetterSpacing [ 0.0 0.0 0.0 ] "
    "/GlyphSpacing [ 1.0 1.0 1.0 ] /AutoLeading 1.2 /LeadingType 0 /EveryLineComposer false >> ",pt_align(s->align));
}
static void pt_engine(Buf *b,const Shape *s,const char *text,const char *ps) {
  putfmt(b,"\n\n<< /EngineDict << /Editor << /Text "),pt_string(b,text,1),putfmt(b," >> ");
  FR(style,2) {
    const char *sheet=style?"StyleSheet":"ParagraphSheet";
    putfmt(b,"/%sRun << /DefaultRunData << /%s << %s >> >> /RunArray [ ",style?"Style":"Paragraph",sheet,
      style?"/StyleSheetData << >>":"/DefaultStyleSheet 0 /Properties << >>");
    int lengths[64],n=0;
    const char *p=text;
    for(;;) {
      int pos=p-text,words=0;
      putfmt(b,"<< /%s << ",sheet);
      if(style)pt_style(b,s,t_flags(s,pos)),putfmt(b,">> >> ");
      else pt_para(b,s),putfmt(b,">> /Adjustments << /Axis [ 1.0 0.0 1.0 ] /XY [ 0.0 0.0 ] >> >> ");
      int end=style && n<LEN(s->runs)?s->runs[n]>>8:0,last=0;
      while(*p && (!end || p-text<end)) {
        u32 c=utf_read(&p);
        words+=1+(c>65535);
        if(!style && c==13) { last=1;break; }
      }
      lengths[n++]=words+(!*p && !last);
      if(!*p && !last)break;
    }
    putfmt(b,"] /RunLengthArray [ ");
    FR(i,n)putfmt(b,"%d ",lengths[i]);
    putfmt(b,"] /IsJoinable %d >> ",style+1);
  }
  putfmt(b,"/AntiAlias 4 /UseFractionalGlyphWidths true /Rendered << /Version 1 /Shapes << /WritingDirection 0 /Children [ "
    "<< /ShapeType 0 /Procession 0 /Lines << /WritingDirection 0 /Children [ ] >> /Cookie << /Photoshop << /ShapeType 0 "
    "/PointBase [ 0.0 0.0 ] /Base << /ShapeType 0 /TransformPoint0 [ 1.0 0.0 ] /TransformPoint1 [ 0.0 1.0 ] "
    "/TransformPoint2 [ 0.0 0.0 ] >> >> >> >> ] >> >> >> ");
  FR(i,2) {
    putfmt(b,"/%s << /TheNormalStyleSheet 0 /TheNormalParagraphSheet 0 /ParagraphSheetSet [ << /Name ",i?"DocumentResources":"ResourceDict");
    pt_string(b,"Normal RGB",0),put8(b,' '),pt_para(b,s),putfmt(b,">> ] /StyleSheetSet [ << /Name ");
    pt_string(b,"Normal RGB",0),put8(b,' '),pt_style(b,s,s->type.flags),putfmt(b,">> ] /FontSet [ << /Name ");
    pt_string(b,ps,0),putfmt(b," /Script 0 /FontType 0 /Synthetic 0 >> ] /SuperscriptSize .64 /SuperscriptPosition .4 "
      "/SubscriptSize .64 /SubscriptPosition .19 /SmallCapSize .76 >> ");
  }
  putfmt(b,">>");
}
static int pt_matrix(M m) {
  return fabsf(m.a)+fabsf(m.b)+fabsf(m.c)+fabsf(m.d)<=256 && fabsf(m.e)+fabsf(m.f)<=1e6f && fabsf(m.a*m.d-m.b*m.c)>.000001f;
}
static void pt_write(Buf *b,const Layer *l) {
  if(l->kind!=L_VECTOR || l->nk!=1 || !l->k->c || l->k->c->ns!=1 || l->k->alpha!=1 || fx_active(l))return;
  const Shape *s=l->k->c->s;
  if(s->kind!=S_TEXT || s->curve || s->type.word || s->type.bend || s->type.indent || s->line.kind || s->fill.kind!=P_SOLID ||
    s->alpha!=1 || s->tint>>24 || s->blur || s->glow || s->shadow || !*t_str(s))return;
  int face=font_index(s->font);
  M m=mul(l->k->m,s->m);
  if(face<T_FACES || !*t_fonts[face].ps || !pt_matrix(m) || s->size<.1f || s->size>4096 || s->align>2 ||
     fabsf(s->track)>2 || t_step(s)<.1f || t_step(s)>8 || t_sx(s)>5 || t_sy(s)>5)return;
  char text[T_MAX+1];int lines=1;
  int n=strlen(s->text);
  if(n>T_MAX)return;
  memcpy(text,s->text,n+1);
  for(char *p=text;*p;p++) {
    if(*p=='\n')*p=13,lines++;
    else if((u8)*p<32)return;
  }
  if(lines>64)return;
  put(b,"8BIMTySh",8);
  int start=p_mark(b,0);
  put16b(b,1);
  double mat[]={m.a,m.b,m.c,m.d,m.e,m.f};
  FR(i,6) { u64 v;memcpy(&v,mat+i,8);put32b(b,v>>32),put32b(b,v); }
  put16b(b,50),put32b(b,16);
  PWrite t=pe_start(b,"TxLr");
  pe_field(&t,"Txt","TEXT"),pe_text(b,text),pe_enum(&t,"textGridding","textGridding","None");
  pe_enum(&t,"Ornt","Ornt","Hrzn"),pe_enum(&t,"AntA","Annt","antiAliasSharp"),pe_int(&t,"TextIndex",0);
  pe_field(&t,"EngineData","tdta");
  int a=p_mark(b,0);
  pt_engine(b,s,text,t_fonts[face].ps),p_len(b,a);
  put16b(b,1),put32b(b,16);
  PWrite w=pe_start(b,"warp");
  pe_enum(&w,"warpStyle","warpStyle","warpNone"),pe_num(&w,"warpValue",0,0),pe_num(&w,"warpPerspective",0,0);
  pe_num(&w,"warpPerspectiveOther",0,0),pe_enum(&w,"warpRotate","Ornt","Hrzn");
  put(b,0,16+((start-b->n)&3)),p_len(b,start);
}
static int pt_descriptor(Rd r,Shape *s,Rd *text,Rd *data) {
  if(r.n>524288 || rd16b(&r)!=1)return 0;
  float m[6];
  FR(i,6) {
    double f=rdf64b(&r);
    if(!(f>=-1e6 && f<=1e6))return 0;
    m[i]=f;
  }
  s->m=(M){m[0],m[1],m[2],m[3],m[4],m[5]};
  if(!pt_matrix(s->m) || rd16b(&r)!=50 || rd32b(&r)!=16)return 0;
  char key[64]={0};
  c_utf16(&r,rd32b(&r),key,64),pe_readid(&r,key,64);
  u32 n=rd32b(&r);
  if(strcmp(key,"TxLr") || n>64)return 0;
  PDesc d[96]={0};
  FR(i,(int)n) {
    pe_readid(&r,key,64);
    const char *type=(const char *)rdn(&r,4);
    if(!type || !strcmp(key,"TxPT") || !strcmp(key,"TxPR") || !strcmp(key,"TxMP"))return 0;
    if(!strcmp(key,"EngineData") && !memcmp(type,"tdta",4))*data=p_read(&r,0);
    else if(!strcmp(key,"Txt") && !memcmp(type,"TEXT",4)) {
      u32 k=rd32b(&r);
      if(k>T_MAX+1)return 0;
      *text=(Rd){rdn(&r,k*2),k*2};
      if(text->p && k && !t_short(*text,k*2-2))text->n-=2;
    } else {
      if(!pe_desc(&r,d,d+LEN(d),type,0))return 0;
      if((!strcmp(key,"Ornt") && strcmp(d->text,"Hrzn")) || (!strcmp(key,"substitutesUsed") && d->v) ||
         (!strcmp(key,"textGridding") && strcmp(d->text,"None")))return 0;
    }
  }
  memset(d,0,sizeof d);
  return text->p && text->n && data->p && data->n && rd16b(&r)==1 && rd32b(&r)==16 &&
    pe_desc(&r,d,d+LEN(d),"Objc",0) && !strcmp(pe_str(d,"warpStyle"),"warpNone") && r.n-r.i>=16;
}
typedef struct PTNode { const u8 *key,*p; int len,n; struct PTNode *end; } PTNode;
static int pt_next(Rd *r) {
  while(r->i<r->n && r->p[r->i]<=32)r->i++;
  return r->i<r->n?r->p[r->i]:0;
}
static int pt_parse(Rd *r,PTNode *a,PTNode *limit,int depth) {
  int c=pt_next(r);
  if(!c || depth>20 || a>=limit)return 0;
  a->p=r->p+r->i,a->end=a+1;
  r->i++;
  if(c=='<' || c=='[') {
    int dict=c=='<';
    if(dict && rd8(r)!='<')return 0;
    while(pt_next(r)!=(dict?'>':']')) {
      PTNode *v=a->end;
      if(v>=limit || r->i>=r->n)return 0;
      if(dict) {
        if(rd8(r)!='/')return 0;
        v->key=r->p+r->i;
        while(r->i<r->n && r->p[r->i]>32 && !strchr("<[(",r->p[r->i]))r->i++;
        v->len=r->p+r->i-v->key;
      }
      if(!pt_parse(r,v,limit,depth+1))return 0;
      a->end=v->end;
    }
    r->i++;
    if(dict && rd8(r)!='>')return 0;
  } else if(c=='(') {
    for(;;) {
      if(r->i>=r->n)return 0;
      int d=rd8(r);
      if(d==')')break;
      if(d=='\\')rd8(r);
    }
  } else {
    while(r->i<r->n && r->p[r->i]>32 && !strchr("]>/",r->p[r->i]))r->i++;
  }
  a->n=r->p+r->i-a->p;
  return !r->err;
}
static PTNode *pt_get(PTNode *a,const char *key) {
  if(a)for(PTNode *v=a+1;v<a->end;v=v->end)if(v->len==strlen(key) && !memcmp(v->key,key,v->len))return v;
  return 0;
}
static PTNode *pt_at(PTNode *a,int i) {
  if(a && *a->p=='[')for(PTNode *v=a+1;v<a->end;v=v->end)if(!i--)return v;
  return 0;
}
static float pt_real(PTNode *a,float def) {
  if(!a)return def;
  if(a->n==4 && !memcmp(a->p,"true",4))return 1;
  if(a->n==5 && !memcmp(a->p,"false",5))return 0;
  char buf[32],*end;
  if(a->n>=sizeof buf)return 1e7f;
  memcpy(buf,a->p,a->n),buf[a->n]=0;
  double x=strtod(buf,&end);
  return end==buf+a->n && x>=-1e6 && x<=1e6?x:1e7f;
}
static float pt_val(PTNode *a,const char *k,float def) { return pt_real(pt_get(a,k),def); }
static int pt_decode(PTNode *a,char *buf,int cap,Rd text) {
  if(!a || a->n<4 || memcmp(a->p,"(\xfe\xff",3))return 0;
  Rd r={a->p,a->n-1,3};
  int n=0,hi=0;
  while(r.i<r.n) {
    int c=0;
    FR(j,2) {
      int b=rd8(&r);
      if(b=='\\')b=rd8(&r);
      c=c*256+b;
    }
    if(text.p && r.i==r.n && c==13 && text.i==text.n)break;
    if(r.err || (text.p && c!=rd16b(&text)) || (c<32 && c!=13))return 0;
    if(hi) {
      if(c<0xdc00 || c>=0xe000)return 0;
      c=65536+(hi-0xd800)*1024+c-0xdc00,hi=0;
    } else if(c>=0xd800 && c<0xdc00) { hi=c;continue; }
    else if(c>=0xdc00 && c<0xe000)return 0;
    char u[4];int k=utf_write(u,c==13?10:c);
    if(n+k>=cap)return 0;
    memcpy(buf+n,u,k),n+=k;
  }
  buf[n]=0;
  return n && !hi && !r.err && text.i==text.n && !text.err;
}
static int pt_font(const char *ps) {
  for(int i=T_FACES;i<font_count;i++)if(!strcmp(t_fonts[i].ps,ps))return i;
  if(shaper.open)fo_request(fo_id(ps));
  int i=font_index(fo_id(ps));
  return i && !strcmp(t_fonts[i].ps,ps)?i:0;
}
static int pt_readstyle(PTNode *a,Shape *s,float lead) {
  int face=pt_val(a,"Font",-1),caps=pt_val(a,"FontCaps",0),base=pt_val(a,"FontBaseline",0);
  if(face<0 || face>255 || (u32)caps>2 || (u32)base>2 || pt_val(a,"StrokeFlag",0) || !pt_val(a,"FillFlag",1) ||
    pt_val(a,"Kerning",0) || pt_val(a,"Tsume",0) || pt_val(a,"CharacterDirection",0))return 0;
  PTNode *color=pt_get(a,"FillColor"),*values=pt_get(color,"Values");
  if(pt_val(color,"Type",-1)!=1)return 0;
  u32 c=0;
  FR(i,4) {
    float v=pt_real(pt_at(values,i),-1);
    if(v<0 || v>1)return 0;
    c|=(u32)ls_byte(v)<<((i+3)%4*8);
  }
  float size=pt_val(a,"FontSize",0);
  if(size<.1f || size>4096)return 0;
  s->fill=f_solid(c),s->size=size,s->font=face,s->track=pt_val(a,"Tracking",0)/1000;
  s->leading=pt_val(a,"AutoLeading",1)?lead:pt_val(a,"Leading",0)/size;
  s->type=(TypeStyle){pt_val(a,"HorizontalScale",1),pt_val(a,"VerticalScale",1),pt_val(a,"BaselineShift",0)/size};
  s->type.flags=(caps==2?TF_CAPS:caps?TF_SMALL:0)|(base==2?TF_SUB:base?TF_SUP:0);
  const char *names[]={"FauxBold","FauxItalic","Underline","Strikethrough"};
  FR(i,4)if(pt_val(a,names[i],0))s->type.flags|=1<<i;
  return fabsf(s->track)<=2 && s->leading>=.1f && s->leading<=8 && fabsf(s->type.shift)<=4 &&
    s->type.sx>=.01f && s->type.sx<=5 && s->type.sy>=.01f && s->type.sy<=5;
}
static int pt_read(PTNode *root,Rd text,Shape *s) {
  PTNode *eng=pt_get(root,"EngineDict"),*shapes=pt_get(pt_get(eng,"Rendered"),"Shapes"),*children=pt_get(shapes,"Children");
  PTNode *shape=pt_at(children,0),*cookie=pt_get(pt_get(shape,"Cookie"),"Photoshop");
  PTNode *base=pt_get(cookie,"PointBase");
  if(pt_real(pt_at(base,0),0) || pt_real(pt_at(base,1),0) || pt_at(children,1) ||
    pt_val(shapes,"WritingDirection",0) || pt_val(shape,"ShapeType",-1) ||
    pt_val(cookie,"ShapeType",0) || pt_get(cookie,"BoxBounds"))return 0;
  char buf[T_MAX+1],ps[96];
  if(!pt_decode(pt_get(pt_get(eng,"Editor"),"Text"),buf,sizeof buf,text))return 0;
  float lead=0;
  FR(style,2) {
    PTNode *run=pt_get(eng,style?"StyleRun":"ParagraphRun"),*list=pt_get(run,"RunArray"),*lengths=pt_get(run,"RunLengthArray");
    int n=0,words=0;
    const char *p=buf;
    for(;;) {
      PTNode *v=pt_at(list,n),*len=pt_at(lengths,n);
      if(!v && !len)break;
      int size=pt_real(len,0);
      if(!v || size<1 || size>text.n/2+1-words || n>=(style?LEN(s->runs)+1:64))return 0;
      words+=size;
      if(!style) {
        PTNode *a=pt_get(pt_get(v,"ParagraphSheet"),"Properties");
        int j=pt_val(a,"Justification",0);
        float l=pt_val(a,"AutoLeading",1.2f);
        if(!a || (u32)j>2 || pt_val(a,"FirstLineIndent",0) || pt_val(a,"StartIndent",0) || pt_val(a,"SpaceBefore",0) ||
          pt_val(a,"SpaceAfter",0) || (n && (pt_align(j)!=s->align || lead!=l)))return 0;
        s->align=pt_align(j),lead=l;
      } else {
        PTNode *a=pt_get(pt_get(v,"StyleSheet"),"StyleSheetData");
        Shape q={0};
        if(!pt_readstyle(a,n?&q:s,lead))return 0;
        if(n) {
          if(q.font!=s->font || q.fill.c[0]!=s->fill.c[0] || q.size!=s->size || q.leading!=s->leading || q.track!=s->track ||
             q.type.sx!=s->type.sx || q.type.sy!=s->type.sy || q.type.shift!=s->type.shift)return 0;
          if(*p)s->runs[n-1]=((u32)(p-buf)<<8)|q.type.flags;
        }
        while(*p && size>0)size-=1+(utf_read(&p)>65535);
        if(size<0)return 0;
      }
      n++;
    }
    if(words!=text.n/2+1)return 0;
  }
  PTNode *fonts=pt_get(pt_get(root,"ResourceDict"),"FontSet");
  if(!pt_decode(pt_get(pt_at(fonts,s->font),"Name"),ps,sizeof ps,(Rd){0}))return 0;
  int face=pt_font(ps);
  if(!face)return 0;
  TFont *f=t_fonts+face;
  if(!f->host)for(const char *p=buf;*p;) {
    u32 c=utf_read(&p);
    if(c!=10 && !t_find(f,c))return 0;
  }
  s->font=f->id,s->text=t_copy(buf,strlen(buf));
  return !!s->text;
}
static void pt_load(Layer *l,PLayer *q,PFile *p) {
  Shape s={.kind=S_TEXT,.alpha=1,.fxcol=0xff000000};
  Rd text={0},data={0};
  if(p->mode!=3 || !pt_descriptor(q->text,&s,&text,&data))return;
  int cap=MIN(data.n,4096);
  if(io_left()<cap*sizeof(PTNode)+MIB)return;
  PTNode *nodes=calloc(cap,sizeof *nodes);
  int ok=nodes && pt_parse(&data,nodes,nodes+cap,0) && pt_read(nodes,text,&s);
  free(nodes);
  if(!ok)return;
  t_bake(&s);
  Cel *c=l->k->c;
  R a=f_area(&s,ID,0),b=r_bounds(c);
  if(!s.nn || s.nn>=262144 || empty(b) || b.x0<a.x0 || b.y0<a.y0 || b.x1>a.x1 || b.y1>a.y1)return shape_free(&s);
  if(f_put(c,0,s))l->kind=L_VECTOR;
}
