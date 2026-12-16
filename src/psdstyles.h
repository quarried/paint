static const char *const pe_key[]={"DrSh","OrGl","patternFill","GrFl","SoFi","ChFX","IrGl","IrSh","ebbl","FrFX"};
static const char *const pe_mode[]={"Nrml","Mltp","Scrn","Ovrl","linearDodge","linearBurn","linearLight","Drkn","Lghn","Dfrn","HrdL","SftL","H","Strt","Clr","CDdg","CBrn","Xclu","blendSubtraction","blendDivide","Lmns","vividLight","pinLight","hardMix","darkerColor","lighterColor","Nrml"};
static const char *const pe_long[]={"normal","multiply","screen","overlay","linearDodge","linearBurn","linearLight","darken","lighten","difference","hardLight","softLight","hue","saturation","color","colorDodge","colorBurn","exclusion","subtract","divide","luminosity","vividLight","pinLight","hardMix","darkerColor","lighterColor"};
static const char *const pe_bevel[]={"InrB","OtrB","Embs","PlEb","strokeEmboss"};
static const char *const pe_grad[]={"Lnr","Rdl","Angl","Rflc","Dmnd","shapeburst"};
static const char *const pe_stroke[]={"OutF","InsF","CtrF"},*const pe_paint[]={"SClr","GrFl","Ptrn"};
static const char *const pe_tech[]={"SfBL","PrBL","Slmt"},*const pe_shapes[]={"Linear","Cone","Ring","Cove","Gaussian","Steps"};
typedef struct { Buf *b;int at,n; } PWrite;
static void pe_id(Buf *b,const char *key) {
  int n=strlen(key);put32b(b,n>4?n:0),put(b,key,n);
  while(n++<4)put8(b,' ');
}
static void pe_text(Buf *b,const char *s) { put32b(b,c_u16(0,s)),c_u16(b,s); }
static void pe_field(PWrite *w,const char *key,const char *type) {
  p_at(w->b,w->at,++w->n);
  if(key)pe_id(w->b,key);
  put(w->b,type,4);
}
static PWrite pe_start(Buf *b,const char *cls) {
  if(cls)pe_text(b,""),pe_id(b,cls);
  return (PWrite){b,p_mark(b,0)};
}
static PWrite pe_obj(PWrite *w,const char *key,const char *cls) {
  pe_field(w,key,cls?"Objc":"VlLs");return pe_start(w->b,cls);
}
static void pe_bool(PWrite *w,const char *k,int v) { pe_field(w,k,"bool"),put8(w->b,!!v); }
static void pe_int(PWrite *w,const char *k,int v) { pe_field(w,k,"long"),put32b(w->b,v); }
static void pe_enum(PWrite *w,const char *k,const char *t,const char *v) { pe_field(w,k,"enum"),pe_id(w->b,t),pe_id(w->b,v); }
static void pe_num(PWrite *w,const char *k,const char *unit,double v) {
  pe_field(w,k,unit?"UntF":"doub");
  if(unit)put(w->b,unit,4);
  u64 bits;memcpy(&bits,&v,8);put32b(w->b,bits>>32),put32b(w->b,bits);
}
static void pe_color(PWrite *w,const char *k,u32 c) {
  PWrite q=pe_obj(w,k,"RGBC");
  pe_num(&q,"Rd",0,CH(c,0)),pe_num(&q,"Grn",0,CH(c,1)),pe_num(&q,"Bl",0,CH(c,2));
}
static void pe_curve(PWrite *w,const char *key,int c) {
  PWrite q=pe_obj(w,key,"ShpC");
  pe_field(&q,"Nm","TEXT"),pe_text(q.b,pe_shapes[c]);
  PWrite list=pe_obj(&q,"Crv",0);
  int n=c?16:1;
  FR(i,n+1) {
    PWrite p=pe_obj(&list,0,"CrPt");
    pe_num(&p,"Hrzn",0,255.*i/n),pe_num(&p,"Vrtc",0,255*ls_curve((float)i/n,c));
  }
}
static void pe_gradient(PWrite *w,const LayerEffect *e,int shape) {
  PWrite q=pe_obj(w,"Grad","Grdn");
  pe_field(&q,"Nm","TEXT"),pe_text(q.b,"Custom"),pe_enum(&q,"GrdF","GrdF","CstS"),pe_num(&q,"Intr",0,4096);
  FR(t,2) {
    PWrite list=pe_obj(&q,t?"Trns":"Clrs",0);
    FR(i,e->ink.n+2) {
      u32 c=i==0?e->color:i>e->ink.n?e->color2:e->ink.cx[i-1];
      int pos=i==0?0:i>e->ink.n?255:e->ink.at[i-1];
      PWrite p=pe_obj(&list,0,t?"TrnS":"Clrt");
      if(t)pe_num(&p,"Opct","#Prc",(c>>24)*100./255);
      else pe_color(&p,"Clr",c),pe_enum(&p,"Type","Clry","UsrS");
      pe_int(&p,"Lctn",(pos*4096+127)/255),pe_int(&p,"Mdpn",50);
    }
  }
  if(shape>=0)pe_num(w,"Angl","#Ang",e->angle),pe_enum(w,"Type","GrdT",pe_grad[shape]),pe_bool(w,"Rvrs",e->reverse),
    pe_bool(w,"Algn",1),pe_num(w,"Scl","#Prc",e->scale);
}
static int pe_pattern(int i,const LayerEffect *e) {
  return e->on && (i==LS_PATTERN || (i==LS_STROKE && e->paint==2) || (i==LS_BEVEL && e->pattern));
}
static void pe_pid(char *id,int layer,int i,const LayerEffect *e) {
  snprintf(id,48,"7061696e-%04x-4%03x-8%03x-%06x%06x",layer&65535,i,e->pattern,e->color&0xffffff,e->color2&0xffffff);
}
static void pe_rect(Buf *b) { put(b,0,8),put32b(b,16),put32b(b,16); }
static void pe_patterns(Buf *b) {
  int start=0;
  FR(l,CS.nl)if(CS.l[l].style)FR(i,LS_N) {
    const LayerStyle *s=CS.l[l].style;
    const LayerEffect *e=s->e+i;
    if(!pe_pattern(i,e))continue;
    if(!start)put(b,"8BIMPatt",8),start=p_mark(b,0);
    char id[48];pe_pid(id,l,i,e);
    int a=p_mark(b,0);
    put32b(b,1),put32b(b,3),put16b(b,16),put16b(b,16),pe_text(b,"Paint"),put8(b,36),put(b,id,36),put32b(b,3);
    int v=p_mark(b,0);pe_rect(b),put32b(b,3);
    FR(k,3) {
      put32b(b,1),put32b(b,279),put32b(b,8),pe_rect(b),put16b(b,8),put8(b,0);
      FR(y,16)FR(x,16) {
        float h=e->pattern==8?16:8;
        int t=ls_byte(ls_pattern(s,e->pattern,(x+.5f)/h,(y+.5f)/h));
        u32 c=mix(e->color,e->color2,t);
        put8(b,i==LS_BEVEL?t:CH(c,k));
      }
    }
    put(b,0,8),p_len(b,v),p_len(b,a),put(b,0,(a-b->n)&3);
  }
  if(start)p_len(b,start);
}
static void pe_write(Buf *b,int layer,const LayerStyle *s) {
  if(!s)return;
  if(s->fill<255)put(b,"8BIMiOpa",8),put32b(b,4),put8(b,s->fill),put(b,0,3);
  put(b,"8BIMlfx2",8);
  int start=p_mark(b,0);
  put32b(b,0),put32b(b,16);
  PWrite root=pe_start(b,"null");
  pe_num(&root,"Scl","#Prc",100),pe_bool(&root,"masterFXSwitch",!s->mute);
  FR(i,LS_N)if(s->e[i].on) {
    const LayerEffect *e=s->e+i;
    int bevel=i==LS_BEVEL,glow=i==LS_INNER || i==LS_OUTER,shadow=i==LS_DROP || i==LS_SHADOW;
    PWrite w=pe_obj(&root,pe_key[i],pe_key[i]);
    pe_bool(&w,"enab",1),pe_enum(&w,bevel?"hglM":"Md","BlnM",pe_mode[e->mode]),pe_num(&w,bevel?"hglO":"Opct","#Prc",e->op*100./255);
    if(i==LS_STROKE)pe_enum(&w,"Styl","FStl",pe_stroke[MIN(2,e->type)]),pe_enum(&w,"PntT","FrFl",pe_paint[e->paint]),pe_num(&w,"Sz","#Pxl",e->size);
    if(pe_pattern(i,e)) {
      char id[48];pe_pid(id,layer,i,e);
      PWrite p=pe_obj(&w,"Ptrn","Ptrn");
      pe_field(&p,"Nm","TEXT"),pe_text(b,"Paint"),pe_field(&p,"Idnt","TEXT"),pe_text(b,id);
      pe_num(&w,"Scl","#Prc",e->scale);
      if(bevel)pe_num(&w,"textureDepth","#Prc",e->texture);
      else pe_bool(&w,"Algn",0),pe_num(&w,"Angl","#Ang",e->angle);
    }
    if(i==LS_GRADIENT || ((i==LS_STROKE || glow) && e->paint==1))pe_gradient(&w,e,glow?-1:i==LS_STROKE?e->shape:e->type);
    else if(bevel || !pe_pattern(i,e))pe_color(&w,bevel?"hglC":"Clr",e->color);
    if(shadow || glow || bevel || i==LS_SATIN) {
      pe_num(&w,"blur","#Pxl",e->size),pe_curve(&w,i==LS_SATIN?"MpgS":"TrnS",e->contour);
      if(!glow)pe_num(&w,"lagl","#Ang",e->angle),pe_bool(&w,"uglg",0);
      if(shadow || i==LS_SATIN)pe_num(&w,"Dstn","#Pxl",e->distance);
      if(shadow || glow)pe_num(&w,"Ckmt","#Pxl",e->spread),pe_num(&w,"Nose","#Prc",e->noise);
      if(glow)pe_enum(&w,"GlwT","BETE",pe_tech[MIN(1,e->technique)]),pe_num(&w,"Inpr","#Prc",e->range);
      if(i==LS_INNER)pe_enum(&w,"glwS","IGSr",e->type?"SrcC":"SrcE");
      if(i==LS_SATIN)pe_bool(&w,"Invr",e->reverse);
      if(i==LS_DROP)pe_bool(&w,"layerConceals",1);
      if(bevel) {
        pe_enum(&w,"sdwM","BlnM",pe_mode[e->mode2]),pe_color(&w,"sdwC",e->color2),pe_num(&w,"sdwO","#Prc",e->op2*100./255);
        pe_enum(&w,"bvlT","bvlT",pe_tech[e->technique]),pe_enum(&w,"bvlS","BESl",pe_bevel[e->type]),pe_enum(&w,"bvlD","BESs",e->reverse?"Out":"In");
        pe_num(&w,"Lald","#Ang",e->altitude),pe_num(&w,"srgR","#Prc",e->depth),pe_num(&w,"Sftn","#Pxl",e->soften),pe_bool(&w,"useTexture",e->pattern);
      }
    }
  }
  put(b,0,(start-b->n)&3),p_len(b,start);
}
typedef struct PDesc { char key[32],text[64]; float v; struct PDesc *end; } PDesc;
static void pe_readid(Rd *r,char *s,int cap) {
  int n=rd32b(r);if(!n)n=4;
  const u8 *p=rdn(r,n);
  if(p)c_copy(s,cap,(const char *)p,n);
}
static int pe_desc(Rd *r,PDesc *d,PDesc *end,const char *type,int depth) {
  if(depth>16 || r->err)return 0;
  d->end=d+1;
#define PE(t) !memcmp(type,t,4)
  if(PE("Objc") || PE("VlLs") || PE("GlbO")) {
    int list=PE("VlLs");
    if(!list) {
      c_utf16(r,rd32b(r),d->text,64),pe_readid(r,d->text,64);
      if(!*d->key)c_copy(d->key,32,d->text,strlen(d->text));
    }
    u32 n=rd32b(r);
    if(n>(u32)(end-d-1))return 0;
    FR(i,(int)n) {
      PDesc *v=d->end;if(v==end)return 0;
      if(!list)pe_readid(r,v->key,32);
      const char *t=(const char *)rdn(r,4);
      if(!t || !pe_desc(r,v,end,t,depth+1))return 0;
      d->end=v->end;
    }
  } else if(PE("enum"))pe_readid(r,d->text,64),pe_readid(r,d->text,64);
  else if(PE("TEXT"))c_utf16(r,rd32b(r),d->text,64);
  else if(PE("bool"))d->v=rd8(r);
  else if(PE("long"))d->v=(int)rd32b(r);
  else if(PE("doub") || PE("UntF")) { if(PE("UntF"))rdn(r,4);d->v=c_num(rdf64b(r)); }
  else if(PE("tdta") || PE("alis") || PE("Pth "))p_read(r,0);
  else if(PE("comp"))rdn(r,8);
  else return 0;
#undef PE
  return !r->err;
}
#define PE_EACH(v,p) for(const PDesc *v=(p)+1;v<(p)->end;v=v->end)
static const PDesc *pe_get(const PDesc *d,const char *k) {
  PE_EACH(v,d)if(!strcmp(k,v->key))return v;
  return 0;
}
static float pe_val(const PDesc *d,const char *k,float def) { const PDesc *v=pe_get(d,k);return v?v->v:def; }
static const char *pe_str(const PDesc *d,const char *k) { const PDesc *v=pe_get(d,k);return v?v->text:""; }
static int pe_pick(const char *v,const char *const *a,int n) { FR(i,n)if(!strcmp(v,a[i]))return i;return 0; }
#define PE_ID(d,k,a) pe_pick(pe_str(d,k),a,LEN(a))
static int pe_blend(const PDesc *d,const char *k) { int mode=PE_ID(d,k,pe_mode);return mode?mode:PE_ID(d,k,pe_long); }
static u32 pe_rgb(const PDesc *d,const char *k,u32 fallback) {
  const PDesc *c=pe_get(d,k);
  if(!c)return fallback;
  float g=pe_val(c,"Gry",0)*2.55f;
  return RGBA(ls_byte(pe_val(c,"Rd",g)/255),ls_byte(pe_val(c,"Grn",g)/255),ls_byte(pe_val(c,"Bl",g)/255),255);
}
static void pe_stops(LayerEffect *e,const PDesc *g) {
  const PDesc *colors=pe_get(g,"Clrs"),*opacity=pe_get(g,"Trns");
  if(!colors)return;
  Paint p={.kind=P_LINEAR};
  int n=0;
  PE_EACH(v,colors) {
    u32 c=pe_rgb(v,"Clr",0xff000000);
    float pos=pe_val(v,"Lctn",0);
    if(opacity) {
      float a=1,x=0;
      PE_EACH(t,opacity) {
        float b=pe_val(t,"Opct",100)*.01f,y=pe_val(t,"Lctn",0);
        if(y>=pos) { a=y>x?a+(b-a)*ls_unit((pos-x)/(y-x)):b;break; }
        a=b,x=y;
      }
      c=(c&0xffffff)|((u32)ls_byte(a)<<24);
    }
    if(!n++)p.c[0]=c;
    else if(v->end<colors->end && p.n<PX)p.at[p.n]=ls_byte(pos/4096),p.cx[p.n++]=c;
    p.c[1]=c;
  }
  if(n)e->ink=p,e->color=p.c[0],e->color2=p.c[1],e->paint=1;
}
static void pe_sample(Rd r,LayerStyle *s,LayerEffect *e,const char *id,int bevel) {
  int own=!strncmp(id,"7061696e-",9) && strlen(id)==36;
  if(own) {
    int pat=id[22]-'0';
    if(pat>=1 && pat<=8)e->pattern=pat;
    if(!bevel) {
      u32 a=0,b=0;
      FR(i,12) {
        char c=id[24+i];int v=c>='a' && c<='f'?10+c-'a':c>='0' && c<='9'?c-'0':0;
        if(i<6)a=a*16+v;else b=b*16+v;
      }
      e->color=a|0xff000000,e->color2=b|0xff000000;
    }
    if(pat!=8)return;
  }
  while(r.n-r.i>=4 && !r.err) {
    Rd q=p_read(&r,0);rdn(&r,-q.n&3);
    if(rd32b(&q)!=1)continue;
    int mode=rd32b(&q);rdn(&q,4);
    char name[64];c_utf16(&q,rd32b(&q),name,64);
    int n=rd8(&q);const u8 *key=rdn(&q,n);
    if(!key || n!=(int)strlen(id) || memcmp(key,id,n) || (mode!=1 && mode!=3) || rd32b(&q)!=3)continue;
    Rd list=p_read(&q,0);rdn(&list,20);
    int sums[256]={0};
    FR(c,mode) {
      if(!rd32b(&list))return;
      Rd ch=p_read(&list,0);if(rd32b(&ch)!=8)return;
      R box=p_box(&ch);int w=box.x1-box.x0,h=box.y1-box.y0;
      if(rd16b(&ch)!=8 || !z_dim(w,h) || w*h>4*MIB || ch.i>=ch.n)return;
      int code=rd8(&ch);
      u8 *pixels=p_sample_data(ch,&(PFile){.depth=8},w,h,1,code);if(!pixels)return;
      FR(y,16)FR(x,16) {
        int v=pixels[(y*2+1)*h/32*w+(x*2+1)*w/32];
        sums[y*16+x]+=v*(mode==1?256:c==0?54:c==1?183:19);
      }
      free(pixels);
    }
    e->pattern=8;
    if(!own && !bevel)e->color=0xff000000,e->color2=~0u;
    int a=0,b=0;
    FR(k,3) {
      int weight=k==0?54:k==1?183:19;
      a+=weight*CH(e->color,k),b+=weight*CH(e->color2,k);
    }
    FR(i,256)s->tile[i]=bevel || a==b?sums[i]>>8:ls_byte((sums[i]-a)/(float)(b-a));
    return;
  }
}
static int pe_import(LayerStyle *s,const PDesc *d,Rd patterns) {
  int i=pe_pick(d->key,pe_key,LS_N);
  if(strcmp(d->key,pe_key[i]))return 0;
  if(!pe_val(d,"enab",1) || !pe_val(d,"present",1))return 1;
  LayerEffect *e=s->e+i;
  if(e->on)return 1;
  int bevel=i==LS_BEVEL;
  e->on=1,e->mode=pe_blend(d,bevel?"hglM":"Md"),e->op=ls_byte(pe_val(d,bevel?"hglO":"Opct",100)*.01f);
  e->color=pe_rgb(d,bevel?"hglC":"Clr",e->color);
#define PE_NUM(k,v,max) do { float x=pe_val(d,k,e->v);e->v=CL(x,0,max); } while(0)
  float angle=pe_val(d,"Angl",pe_val(d,"lagl",e->angle));
  e->angle=CL(angle,-360,360);
  PE_NUM("Dstn",distance,10000);PE_NUM("Scl",scale,10000);PE_NUM("blur",size,10000);PE_NUM("Sz",size,10000);
  PE_NUM("Nose",noise,100);PE_NUM("Ckmt",spread,100);PE_NUM("Inpr",range,100);
  e->reverse=!!pe_val(d,i==LS_SATIN?"Invr":"Rvrs",0);
  const PDesc *curve=pe_get(d,i==LS_SATIN?"MpgS":"TrnS");
  if(curve)FR(k,LEN(pe_shapes))if(strstr(pe_str(curve,"Nm"),pe_shapes[k]))e->contour=k;
  if(bevel) {
    e->mode2=pe_blend(d,"sdwM"),e->op2=ls_byte(pe_val(d,"sdwO",100)*.01f),e->color2=pe_rgb(d,"sdwC",e->color2);
    e->type=PE_ID(d,"bvlS",pe_bevel),e->technique=PE_ID(d,"bvlT",pe_tech),e->reverse=!strcmp(pe_str(d,"bvlD"),"Out");
    PE_NUM("Lald",altitude,90);PE_NUM("srgR",depth,10000);PE_NUM("Sftn",soften,16);PE_NUM("textureDepth",texture,100);
  }
#undef PE_NUM
  if(i==LS_INNER || i==LS_OUTER)e->technique=PE_ID(d,"GlwT",pe_tech),e->type=!strcmp(pe_str(d,"glwS"),"SrcC");
  if(i==LS_STROKE)e->type=PE_ID(d,"Styl",pe_stroke),e->paint=PE_ID(d,"PntT",pe_paint),e->shape=PE_ID(d,"Type",pe_grad);
  if(i==LS_GRADIENT)e->type=pe_pick(pe_str(d,"Type"),pe_grad,5);
  const PDesc *g=pe_get(d,"Grad"),*p=pe_get(d,"Ptrn");
  if(g) { pe_stops(e,g);if(i==LS_GRADIENT)e->paint=0; }
  if(p && (!bevel || pe_val(d,"useTexture",0)))pe_sample(patterns,s,e,pe_str(p,"Idnt"),bevel);
  return 1;
}
#undef PE_EACH
#undef PE_ID
static u32 pe_legacy_color(Rd *r) {
  rd16b(r);u32 c=0xff000000;
  FR(i,3)c|=(u32)(rd16b(r)>>8)<<(i*8);
  rd16b(r);return c;
}
static int pe_legacy_mode(Rd *r) { rdn(r,4);return p_mode(rdn(r,4)); }
static float pe_fixed(Rd *r) { int v=rd32b(r);return v<-10000 || v>10000?v/65536.f:v; }
static void pe_legacy(Rd r,LayerStyle *s) {
  if(rd16b(&r))return;
  int n=rd16b(&r);
  FR(i,n) {
    Rd b;const u8 *id=p_block(&r,0,&b,1);
    if(!id)break;
    rd32b(&b);
    if(!memcmp(id,"cmnS",4)) { s->mute=!rd8(&b);continue; }
    const char *keys="dsdwoglw--------sofi----iglwisdwbevl";
    int k=0;
    while(keys[4*k] && memcmp(keys+4*k,id,4))k++;
    if(!keys[4*k])continue;
    LayerEffect e=s->e[k];
    if(k==LS_BEVEL) {
      e.angle=pe_fixed(&b),e.depth=pe_fixed(&b)*5,e.size=pe_fixed(&b),e.mode=pe_legacy_mode(&b),e.mode2=pe_legacy_mode(&b);
      e.color=pe_legacy_color(&b),e.color2=pe_legacy_color(&b);
      int v=rd8(&b);e.type=v==1?1:v==3?2:v==4?3:0;
      e.op=rd8(&b),e.op2=rd8(&b),e.on=!!rd8(&b),rd8(&b),e.reverse=!!rd8(&b);
    } else if(k==LS_COLOR)e.mode=pe_legacy_mode(&b),e.color=pe_legacy_color(&b),e.op=rd8(&b),e.on=!!rd8(&b);
    else {
      e.size=pe_fixed(&b),rd32b(&b);
      int shadow=k==LS_DROP || k==LS_SHADOW;
      if(shadow)e.angle=pe_fixed(&b),e.distance=pe_fixed(&b);
      e.color=pe_legacy_color(&b),e.mode=pe_legacy_mode(&b),e.on=!!rd8(&b);
      if(shadow)rd8(&b);
      e.op=rd8(&b);
      if(k==LS_INNER && b.i<b.n)e.type=!!rd8(&b);
    }
    if(!b.err && e.size>=0 && e.size<=10000 && e.depth>=0 && e.depth<=10000 && e.distance>=0 && e.distance<=10000 && fabsf(e.angle)<=360)s->e[k]=e;
  }
}
static void pe_ranges(Buf *b,const LayerStyle *s) {
  if(!s || (!s->lo && s->hi==255 && !s->under_lo && s->under_hi==255))return put32b(b,0);
  put32b(b,32);
  FR(i,4)FR(j,2) {
    int lo=j?s->under_lo:s->lo,hi=j?s->under_hi:s->hi;
    if(i!=s->channel)put32b(b,65535);
    else put8(b,MAX(0,lo-s->feather)),put8(b,lo),put8(b,hi),put8(b,MIN(255,hi+s->feather));
  }
}
static void pe_load(Layer *l,const PLayer *q,PFile *p) {
  if(!q->style.n && !q->legacy.n && q->fill==255 && !q->ranges.n)return;
  LayerStyle s=ls_default();s.fill=q->fill;
  FR(i,MIN(4,q->ranges.n/8)) {
    const u8 *r=q->ranges.p+8*i;
    if(!memcmp(r,"\0\0\xff\xff\0\0\xff\xff",8))continue;
    s.channel=i,s.lo=r[1],s.hi=r[2],s.under_lo=r[5],s.under_hi=r[6];
    FR(j,4)s.feather=MAX(s.feather,abs(r[j*2]-r[j*2+1]));
    break;
  }
  int ok=0;
  Rd r=q->style;
  if(r.n>8 && rd32b(&r)<=1 && rd32b(&r)==16) {
    int n=MIN(2048,r.n/5+1);
    PDesc *d=calloc(n,sizeof *d);
    if(d && pe_desc(&r,d,d+n,"Objc",0)) {
      s.mute=!pe_val(d,"masterFXSwitch",1);
      for(PDesc *v=d+1;v<d->end;v++)ok|=pe_import(&s,v,p->patterns);
    }
    free(d);
  }
  if(!ok && q->legacy.n)pe_legacy(q->legacy,&s);
  if(ok || q->legacy.n || s.fill!=255 || s.lo || s.hi!=255 || s.under_lo || s.under_hi!=255)ls_set(l,&s);
}
