static int k_gbr(Rd *r, Brush *b, int grain) {
  int i=r->i, off=rd32b(r), v=rd32b(r), w=rd32b(r), h=rd32b(r), bp=rd32b(r), space=10;
  if (off<20 || off>r->n-i || !z_dim(w,h) || bp<1 || bp>4 || (v!=1 && (grain || v!=2))) return 0;
  if (v==2 || grain) {
    const u8 *tag=rdn(r,4); if (!tag || memcmp(tag,grain?"GPAT":"GIMP",4)) return 0;
    if (!grain) space=rd32b(r);
  }
  int len=off+i-r->i; const u8 *s=rdn(r,len), *p=rdn(r,w*h*bp);
  if (!p || !s) return 0;
  if (len>0 && *s) { const u8 *end=memchr(s,0,len); c_copy(b->name,sizeof b->name,(const char *)s,end?(int)(end-s):len); }
  b->size=MIN(512,MAX(w,h)), b->space=CL(space,2,200)*.01f;
  if (bp==1 && !grain) b->tip=tip_add(p,0,w,h);
  else {
    Img m={malloc((size_t)w*h*4),w,h}; if (!m.p) return 0;
    int translucent=0, mono=1;
    FR(j,w*h) {
      const u8 *x=p+j*bp; int a=bp&1?255:x[bp-1];
      m.p[j]=RGBA(x[0],bp<3?x[0]:x[1],bp<3?x[0]:x[2],a);
      if (bp>2 && (x[1]!=x[2] || x[0]!=x[1])) mono=0;
      if (a<255) translucent=1;
    }
    int id=b_img(&m,!grain?IT_COLOR:translucent&&mono?IT_ALPHA:IT_DARK,grain); free(m.p);
    if (grain) b->grain=id; else b->tip=id;
  }
  return grain?b->grain:b->tip;
}
static int k_vbr(Rd *r, Brush *b) {
  char s[96]; c_line(r,s,96);
  if (strcmp(s,"GIMP-VBR") || !c_line(r,s,96)) return 0;
  int alt=!strcmp(s,"1.5"); if ((!alt && strcmp(s,"1.0")) || !c_line(r,b->name,40)) return 0;
  if (alt && c_line(r,s,96)) b->tip=!strcmp(s,"square")?1:!strcmp(s,"diamond")?3:0;
  float x[6]={0,0,2}; FR(i,6) if (i!=2 || alt) {
    char *end; if (!c_line(r,s,96)) return 0; x[i]=c_num(strtod(s,&end)); if (s==end) return 0;
  }
  b->space=x[0]*.01f, b->size=x[1]*2, b->hard=x[3], b->round=1/MAX(1,x[4]), b->angle=-x[5]/360;
  if (x[2]>=3) b->tip=x[2]==5?57:59,b->round=1;
  return b->size>0;
}
static const char *const k_modes[]={"constant","incremental","random","pressure","angular","xtilt","ytilt"};
static int k_hose(const char *s,const Brush *b,int n) {
  BPipe *p=calloc(1,sizeof *p+2*n); p->n=n;
  FR(i,n) p->frame[i]=b[i].tip;
  int product=1;
  FR(i,4) {
    const char *q=strstr(s,u_f("rank%d:",i)); if (!q) break;
    long rank=strtol(q+6,0,10); if (rank<1 || rank>n/product) break;
    product*=rank,p->rank[i]=rank;
    q=strstr(s,u_f("sel%d:",i));
    q=q?q+5:!i && (q=strstr(s,"selection:"))?q+10:"incremental";
    p->mode[i]=1;
    FR(j,LEN(k_modes)) if (!strncmp(q,k_modes[j],strlen(k_modes[j]))) p->mode[i]=j;
  }
  if (product!=n) memset(p->rank,0,sizeof p->rank),p->rank[0]=n,p->mode[0]=1;
  return b_animated(p);
}
static int k_gimp(const char *name, const u8 *d, int n) {
  int grain=i_ext("pat",name), hose=i_ext("gih",name), k=grain?LB_GRAIN:LB_BRUSH;
  if (!i_ext("pat gbr gih vbr",name)) return 0;
  int old[]={b_store[0].n,b_store[1].n}; Buf out={0}; Rd r={d,n}; char title[40]; i_stem(title,40,name);
  char s[512]; long count=1; if (hose) { c_line(&r,title,40),c_line(&r,s,sizeof s); count=strtol(s,0,10); if (count<=0 || count>4096) return 0; }
  FR(i,count) {
    Brush b=b_new(title,32,0);
    if (!(i_ext("vbr",name)?k_vbr(&r,&b):k_gbr(&r,&b,grain))) return free(out.p),b_revert(old),0;
    if (hose && !strcmp(b.name,title)) snprintf(b.name,40,"%.30s %d",title,i+1);
    if (grain) { Grain x={b.grain}; c_copy(x.name,28,b.name,strlen(b.name)),put(&out,&x,sizeof x); }
    else b_push(&out,b);
  }
  if (hose && count>1 && out.cap>=0) {
    Brush b=*(Brush *)out.p;
    int id=k_hose(s,(Brush *)out.p,count);
    if (id && z_room(&out,sizeof b)) {
      b.tip=id,b.minsize=b.mindens=1,b.psize=b.pdens=0;
      memset(b.name,0,sizeof b.name),snprintf(b.name,40,"%s",title);
      memmove(out.p+sizeof b,out.p,out.n),memcpy(out.p,&b,sizeof b),out.n+=sizeof b;
    }
  }
  return l_register(k,name,&out) || (b_revert(old),0);
}
static int k_gsave(Buf *o,int grain,Brush b) {
  u8 *a=0; Tip t=grain?*grain_get(b.grain):b_tip(b,&a);
  if (!t.a) return free(a),0;
  const char *name=grain?b_surface(b.grain):*b.name?b.name:"PaintTM"; int len=strlen(name)+1;
  put32b(o,(grain?24:28)+len), put32b(o,grain?1:2), put32b(o,t.w), put32b(o,t.h), put32b(o,t.c?4:1), put(o,grain?"GPAT":"GIMP",4);
  if (!grain) put32b(o,MAX(1,(int)(b.space*100+.5f)));
  put(o,name,len);
  if (grain && t.c)put(o,t.c,t.w*t.h*4);
  else if (t.c) { FR(i,t.w*t.h) put32(o,unpremul(t.c[i])); }
  else if (grain) { FR(i,t.w*t.h) put8(o,255-t.a[i]); }
  else put(o,t.a,t.w*t.h);
  return free(a),1;
}
static int k_gih(Buf *o) {
  Brush b=b_current(); const BPipe *p=b_pipe(b.tip); int g=b.tip-B_SINGLE;
  int n=p?p->n:b_trail(b.tip)?g?12:24:1;
  const Tip *t=tip_get(b.tip);
  putfmt(o,"%s\n%d ncells:%d cellwidth:%d cellheight:%d step:%d dim:",b.name,n,n,t->w,t->h,MAX(1,(int)(b.space*100+.5f)));
  int dim=1; while (p && dim<4 && p->rank[dim]) dim++;
  putfmt(o,"%d cols:1 rows:1 placement:constant",dim);
  FR(i,dim) putfmt(o," rank%d:%d sel%d:%s",i,p?p->rank[i]:n,i,p?k_modes[p->mode[i]]:"incremental");
  put8(o,'\n');
  FR(i,n) {
    Brush a=b;
    if (p) a.tip=p->frame[i]; else if (b_trail(b.tip)) a.tip=b_sticker(b.tip,i);
    if (!k_gsave(o,0,a)) return 0;
  }
  return o->cap>=0;
}
static int k_gbrush(Buf *o) { return k_gsave(o,0,b_current()); }
static int k_gpat(Buf *o) { return k_gsave(o,1,(Brush){.grain=l_texture()}); }
static int k_gvbr(Buf *o) {
  Brush b=b_current(); int spikes=b.tip==57?5:b.tip==59?8:2;
  putfmt(o,"GIMP-VBR\n1.5\n%s\n%s\n%f\n%f\n%d\n%f\n%f\n%f\n",b.name,b.tip==1?"square":b.tip==3 || spikes>2?"diamond":"circle",b.space*100,b.size*.5f,spikes,b.hard,b.round?1/b.round:1,(1-b.angle)*360);
  return 1;
}
static const char *k_param(const char *s, const char *name, char delim) {
  int n=strlen(name);
  while ((s=strstr(s,name))) { if (s[n]==delim) return s+n+1; s+=n; }
  return 0;
}
static float k_my(const char *s, const char *key, float def, float *lo, float *hi) {
  int json=*s=='{'; const char *p=json?c_key(s,key):k_param(s,key,' ');
  if (!p) return def;
  float val=json?c_val(p,"base_value",def):c_num(strtod(p,0));
  if (lo && hi) {
    const char *e=strchr(p,json?'}':'\n'); if (!e) return val;
    const char *q=strstr(p,"pressure");
    if (!q || q>=e) return val;
    q+=8; int first=1;
    while (q<e && *q!='|' && *q!='}') {
      q+=strspn(q,"\r\n \t\":(,)["); if (q>=e) break;
      char *stop; double pressure=strtod(q,&stop); if (q==stop) break;
      q=stop+strspn(stop,", \t\n\r"); float y=c_num(strtod(q,&stop)); if (q==stop) break;
      if (first && (json || pressure<=0)) *lo=y;
      *hi=y, first=0, q=stop; if (pressure>=1.) break;
      if (*q==']') { q++; if (*q==']') break; }
    }
  }
  return val;
}
static int k_myb(Brush *b, const char *s) {
  if (!strstr(s,"radius_logarithmic") || !strstr(s,"opaque")) return 0;
#define MY(key,def) k_my(s,key,def,0,0)
  float lo=0, hi=0, size=k_my(s,"radius_logarithmic",1,&lo,&hi), step=MY("dabs_per_actual_radius",0)+MY("dabs_per_basic_radius",0);
  b->size=2*expf(CL(size+hi,-3,7)), b->minsize=expf(CL(lo-hi,-8,0)), b->psize=lo<hi;
  lo=0,hi=0; float op=k_my(s,"opaque_multiply",1,&lo,&hi); b->dens=MY("opaque",1)*MAX(.01f,op+hi), b->pdens=lo<hi, b->mindens=(op+lo)/MAX(.01f,op+hi);
  b->hard=MY("hardness",.8f), b->scatter=MY("offset_by_random",0)*.5f, b->space=step>0?.5f/step:.1f, b->jsize=fabsf(MY("radius_by_random",0));
  float ratio=MY("elliptical_dab_ratio",1); b->round=1/MAX(ratio,1), b->angle=MY("elliptical_dab_angle",0)/360;
  b->blend=MY("smudge",0), b->dilute=b->blend*.6f, b->persist=MY("smudge_length",.5f);
  b->tool=MY("eraser",0)>.5f?T_ERASER:b->blend>.98f?T_BLUR:b->blend>0?T_WATER:T_PENCIL;
#undef MY
  return 1;
}
static int k_mysave(Buf *o) {
  Brush b=b_current(); float lo=logf(MAX(.001f,b.minsize));
  putfmt(o,"{\"version\":3,\"comment\":\"MyPaint brush file\",\"settings\":{");
  const struct { const char *key; float base; } t[]={
    {"hardness",b.hard},{"opaque",b.dens},{"dabs_per_actual_radius",.5f/MAX(.02f,b.space)},{"offset_by_random",2*b.scatter},{"radius_by_random",b.jsize},
    {"elliptical_dab_ratio",1/(b.round?b.round:1)},{"elliptical_dab_angle",360*b.angle},{"eraser",b.tool==T_ERASER},
    {"smudge",b.tool==T_WATER || b.tool==T_BRUSH?b.blend:b.tool==T_BLUR},{"smudge_length",b.persist},{"radius_logarithmic",logf(b.size*.5f)},{"opaque_multiply",b.pdens?0:1}
  };
  FR(i,LEN(t)) {
    putfmt(o,"%s\"%s\":{\"base_value\":%.8g,\"inputs\":{",i?",":"",t[i].key,t[i].base);
    if (i==LEN(t)-2 && b.psize) putfmt(o,"\"pressure\":[[0,%.8g],[1,0]]",lo);
    if (i==LEN(t)-1 && b.pdens) putfmt(o,"\"pressure\":[[0,%.8g],[1,1]]",b.mindens);
    putfmt(o,"}}");
  }
  return putfmt(o,"}}"),1;
}
static int k_gtp(Brush *b, const char *s) {
  if (!strstr(s,"GIMP tool preset") || !strstr(s,"(brush-size ")) return 0;
  const char *p=k_param(s,"(name",' '); if (p && *p=='"') c_copy(b->name,40,p+1,strcspn(p+1,"\""));
  if ((p=k_param(s,"(brush",' '))) { char n[60]; c_copy(n,60,p,strcspn(p,")")), b->tip=b_guess(n); }
  if ((p=k_param(s,"(brush-size",' '))) b->size=c_num(strtod(p,0));
  if ((p=k_param(s,"(brush-angle",' '))) b->angle=-c_num(strtod(p,0))/360;
  if ((p=k_param(s,"(opacity",' '))) b->dens=c_num(strtod(p,0));
  if ((p=k_param(s,"(jitter-amount",' '))) b->scatter=c_num(strtod(p,0));
  b->tool=strstr(s,"GimpEraser")?T_ERASER:strstr(s,"GimpSmudge")?T_BLUR:strstr(s,"GimpAirbrush")?T_AIR:T_PENCIL;
  b->pdens=!!strstr(s,"Pressure Opacity"), b->psize=!!strstr(s,"Pressure Size");
  return 1;
}
static int k_sai(Brush *b, const char *s) {
  if (!strstr(s,"[ToolParam]") || !strstr(s,"brsize=")) return 0;
  int id=0;
  while (*s) {
    int n=strcspn(s,"\r\n"); const char *p=memchr(s,'=',n);
    if (p) {
      int k=(int)(p-s); p++; float x=c_num(strtod(p,0)); char name[64]; c_copy(name,64,p,n-k-1);
#define SAI(key) (k==sizeof(key)-1 && !memcmp(s,key,k))
      if (SAI("id")) id=(int)x;
      if (SAI("name") && *name) c_copy(b->name,40,name,strlen(name));
      if (SAI("brsize")) b->size=x*.1f;
      if (SAI("brwav")) b->hard=x/3;
      if (SAI("depth")) b->dens=x*.01f;
      if (SAI("szmin")) b->minsize=x*.01f;
      if (SAI("dpmin")) b->mindens=x*.01f;
      if (SAI("f_prs2dp")) b->pdens=x>0;
      if (SAI("f_prs2sz")) b->psize=x>0;
      if (SAI("blend")) b->blend=x*.01f;
      if (SAI("stretch")) b->persist=x*.01f;
      if (SAI("water")) b->dilute=x*.01f;
      if (SAI("txval")) b->tex=x*.01f;
      if (SAI("brfnam")) b->tip=b_guess(name);
      if (SAI("texnam") && *name) b->grain=u_match(name,"canvas")?13:2;
#undef SAI
    }
    s+=n, s+=strspn(s,"\r\n");
  }
  if (id>=1 && id<=5) b->tool=id-1;
  else if (id==16 || id==18) b->tool=T_ERASER;
  else if (id==23) b->pixel=1, b->size*=10;
  else if (id!=17) return 0;
  return 1;
}
static int k_text(const char *name, const u8 *d, int n) {
  if (!i_ext("myb gtp ini",name) || n<=0 || n>1<<20) return 0;
  char *p=malloc(n+1); if (!p) return 0; memcpy(p,d,n),p[n]=0;
  Brush b=b_new("",24,0); i_stem(b.name,40,name);
  int ok=i_ext("myb",name)?k_myb(&b,p+strspn(p," \n\r\t")):i_ext("gtp",name)?k_gtp(&b,p):k_sai(&b,p);
  Buf out={0}; free(p); if (ok) b_push(&out,b);
  return l_register(LB_BRUSH,name,&out);
}
static int k_img(const u8 *d, int n, int grain, int how, float *size) {
  if (n<24) return 0;
  if (!memcmp(d,"\x89PNG",4)) {
    Rd r={d,n,16}; int w=rd32b(&r),h=rd32b(&r); if (!z_dim(w,h) || w*h>1<<24) return 0;
  }
  Img m={0};
  if (!png_read(d,n,&m) && !(d[0]==255 && jpg_read(d,n,&m))) return 0;
  if (size) *size=MAX(m.w,m.h);
  if (how==-1) { how=IT_DARK; FR(i,m.w*m.h) if (m.p[i]>>24<250) { how=IT_ALPHA; break; } }
  int id=b_img(&m,how,grain); return free(m.p),id;
}
static int k_b64(char *s) {
  int j=0, k=0; u32 a=0;
  for (char *p=s;*p && *p!='=';p++) {
    int c=*p, v=c>='A'&&c<='Z'?c-'A':c>='a'&&c<='z'?c-'a'+26:c>='0'&&c<='9'?c-'0'+52:c=='+'?62:c=='/'?63:-1;
    if (v>=0) { a=a<<6|v, k+=6; if (k>=8) k-=8,s[j++]=(char)(a>>k); }
  }
  return s[j]=0,j;
}
static int k_resource(const u8 *zip,int n,const char *file,Brush *b,int mask) {
  if (!zip || !*file) return 0;
  int z=0; char path[288]; snprintf(path,sizeof path,"brushes/%s",file);
  u8 *p=c_zip(zip,n,path,&z,32<<20); if (!p) return 0;
  if (i_ext("gbr gih",file)) {
    Rd r={p,z}; if (i_ext("gih",file)) { char s[32]; c_line(&r,s,32), c_line(&r,s,32); }
    Brush t=*b; if (k_gbr(&r,&t,0)) b->size=t.size, b->tip=t.tip;
  } else b->tip=k_img(p,z,0,mask?-1:IT_AUTO,&b->size);
  return free(p),!!b->tip;
}
static void k_def(Brush *b,const char *p,const u8 *zip,int n) {
  char file[256]={0}; const char *brush=strstr(p,"<Brush "), *mask=strstr(p,"<MaskGenerator "); if (!brush) return;
  b->angle=c_attr(brush,"angle",0)/6.2831853f, b->space=c_attr(brush,"spacing",.1f), b->jdens=c_attr(brush,"randomness",0);
  if (mask) {
    b->size=c_attr(mask,"diameter",32), b->round=c_attr(mask,"ratio",1);
    b->hard=(c_attr(mask,"hfade",1)+c_attr(mask,"vfade",1))*.5f;
    if (strstr(mask,"type=\"rect")) b->tip=1;
    if (c_attr(mask,"spikes",2)>2) b->tip=57;
    if (strstr(mask,"gauss")) b->hard=0;
  } else if (xml_attr(brush,"filename",file,256)) {
    if (!k_resource(zip,n,file,b,c_attr(brush,"ColorAsMask",0)>0)) b->tip=b_guess(file), b->size=74;
    b->size*=c_attr(brush,"scale",1);
  }
}
static int k_preset(Buf *o,const char *name,const u8 *d,int n,const u8 *zip,int zn) {
  int len=0; char *s=(char *)png_text(d,n,"preset",&len);
  if (!s || len<10 || len>24<<20) return free(s),0;
  char *p=strstr(s,"<Preset "), op[64]={0}; if (!p || !xml_attr(p,"paintopid",op,64)) return free(s),0;
  Brush b=b_new("",30,0); if (!xml_attr(p,"name",b.name,40)) i_stem(b.name,40,name);
  for (char *q=b.name; *q; q++) if (*q=='_') *q=' ';
  if (strstr(op,"smudge")) b.tool=T_WATER, b.blend=.75f, b.dilute=.4f;
  if (strstr(op,"spray")) b.tool=T_AIR, b.scatter=.4f;
  if (strstr(op,"hairy")) b.tip=12;
  float flow=1, size=1, jitter=0, tex=.5f; int use=0, texture=0, invert=0;
  char *pat=0;
  while ((p=strstr(p,"<param "))) {
    char key[80]={0}; xml_attr(p,"name",key,80);
    char *q=strchr(p,'>'); if (!q) break;
    if (q[-1]=='/') { p=q+1; continue; }
    q++; char *end=strstr(q,"</param>"); if (!end) break; p=end+8, *end=0;
    if (!strncmp(q,"<![CDATA[",9)) q+=9;
    if (end-q>=3 && !memcmp(end-3,"]]>",3)) end[-3]=0;
    float x=c_num(strtod(q,0)); int on=x!=0 || !strcmp(q,"true");
#define KP(a) !strcmp(key,a)
    if (KP("brush_definition")) k_def(&b,q,zip,zn);
    else if (KP("EraserMode") && on) b.tool=T_ERASER;
    else if (KP("CompositeOp")) {
      if (!strcmp(q,"erase")) b.tool=T_ERASER;
      else b.mode=!strcmp(q,"multiply")?B_MULTIPLY:!strcmp(q,"screen")?B_SCREEN:!strcmp(q,"overlay")?B_OVERLAY:!strcmp(q,"addition")?B_LUMI:0;
    } else if ((KP("PaintOpSettings/isAirbrushing") || KP("AirbrushOption/isAirbrushing")) && on && b.tool==T_PENCIL) b.tool=T_AIR;
    else if (KP("OpacityValue")) b.dens=x;
    else if (KP("FlowValue")) flow=x;
    else if (KP("PressureSize")) b.psize=on;
    else if (KP("SizeValue")) size=x;
    else if (KP("SizeSensor") && strstr(q,"fuzzy")) b.jsize=.6f;
    else if ((KP("OpacityUseCurve") || KP("PressureOpacity") || KP("FlowUseCurve")) && on) b.pdens=1;
    else if (KP("PressureMirror")) b.flip=on;
    else if (KP("PressureRotation") && on) b.follow=1;
    else if (KP("PressureScatter")) use=on;
    else if (KP("ScatterValue")) jitter=x;
    else if (KP("SmudgeRateValue") || KP("SmudgeRate")) b.blend=x;
    else if (KP("Texture/Pattern/Enabled")) texture=on;
    else if (KP("Texture/Pattern/Invert")) invert=on;
    else if (KP("Texture/Pattern/Pattern")) pat=q;
    else if (KP("Texture/Pattern/Scale")) b.gscale=x;
    else if (KP("Texture/Strength/Value")) tex=x;
    else if (KP("Pressureh") && on) b.jhue=.12f;
    else if (KP("Pressures") && on) b.jsat=.2f;
    else if (KP("Pressurev") && on) b.jval=.2f;
#undef KP
  }
  if (texture) {
    if (pat) {
      int z=k_b64(pat); if (!strncmp(pat,"iVBOR",5) || !strncmp(pat,"/9j/",4)) z=k_b64(pat);
      b.grain=k_img((u8 *)pat,z,1,invert?IT_LIGHT:IT_DARK,0);
    }
    if (!b.grain) b.grain=2;
    b.tex=tex;
  }
  b.scatter=use?jitter*.5f:b.scatter, b.size*=size, b.dens*=flow;
  return free(s),b_push(o,b),1;
}
static int k_krita(const char *name,const u8 *d,int n) {
  if (!i_ext("kpp bundle",name)) return 0;
  int old[]={b_store[0].n,b_store[1].n}; Buf out={0};
  if (i_ext("kpp",name)) k_preset(&out,name,d,n,0,0);
  else {
    Rd dir=z_dir(d,n),raw; char path[256]; int m,z=0,cap=4096,total=0;
    while (cap-- && total<(128<<20) && z_entry(&dir,n,path,&raw,&m)) if (i_ext("kpp",path)) {
      u8 *p=c_zip(d,n,path,&z,24<<20); if (p) total+=z,k_preset(&out,path,p,z,d,n),free(p);
    }
  }
  return l_register(LB_BRUSH,name,&out) || (b_revert(old),0);
}
static int k_kwrite(Buf *o) {
  Brush b=b_current(); Buf x={0},z={0}; Surf s=r_surf(200,200); l_stroke(&s,b,HX(0x174878),2);
  putfmt(&x,"<Preset paintopid=\"%s\" name=\"",b.tool==T_WATER?"colorsmudge":"paintbrush");
  for (const char *q=b.name;*q;q++) if (*q=='&') putfmt(&x,"&amp;"); else if (*q=='"') putfmt(&x,"&quot;"); else if (*q=='<') putfmt(&x,"&lt;"); else put8(&x,*q);
  putfmt(&x,"\"><param name=\"brush_definition\" type=\"string\"><![CDATA[<Brush type=\"auto_brush\" BrushVersion=\"2\" spacing=\"%g\" angle=\"%g\" density=\"1\"><MaskGenerator type=\"%s\" diameter=\"%g\" ratio=\"%g\" hfade=\"%g\" vfade=\"%g\" spikes=\"2\" id=\"default\"/></Brush>]]></param>",b.space,b.angle*6.2831853,b.tip==1?"rect":"circle",b.size,b.round?b.round:1,b.hard,b.hard);
  const struct { const char *name; float v; } a[]={{"EraserMode",b.tool==T_ERASER},{"OpacityValue",b.dens},{"PressureSize",b.psize},{"OpacityUseCurve",b.pdens},{"PressureMirror",b.flip},{"PressureRotation",b.follow==1},{"PressureScatter",b.scatter>0},{"ScatterValue",2*b.scatter},{"SmudgeRateValue",b.blend}};
  FR(i,LEN(a)) putfmt(&x,"<param name=\"%s\" type=\"string\"><![CDATA[%g]]></param>",a[i].name,a[i].v);
  putfmt(&x,"</Preset>"),put(&z,"preset\0",8),zlib(&z,x.p,x.n,0),free(x.p);
  z_pnghead(o,200,200,4),z_png(o,"zTXt",z.p,z.n),z_png(o,"tEXt","version\0" "2.2",11),free(z.p);
  return z_pngdata(o,&(Img){s.p,200,200},4,-1),z_png(o,"IEND",0,0),free(s.p),1;
}
typedef struct { const u8 *p; int k,n; } KObj;
typedef struct { const u8 *p; int off,sz,ref,n; KObj list,brush; } KPlist;
static u64 k_be(const u8 *p,int n) { u64 v=0; FR(i,n) v=(v<<8)|p[i]; return v; }
static KObj k_obj(const KPlist *z,u64 id) {
  if (id>=(u64)z->n) return (KObj){0};
  u64 at=k_be(z->p+z->off+id*z->sz,z->sz);
  if (at>=(u64)z->off) return (KObj){0};
  Rd r={z->p,z->off,at}; int t=rd8(&r), k=t>>4, n=t&15, unit=1;
  if (!k) return (KObj){z->p+at,k,n};
  if (k==1 || k==2) n=n>3?0:1<<n;
  else if (k==8) n=n<8?n+1:0;
  else {
    if (n==15) {
      int m=rd8(&r)-16; if ((u32)m>3) return (KObj){0};
      const u8 *v=rdn(&r,1<<m); if (!v) return (KObj){0};
      u64 len=k_be(v,1<<m); if (len>(u64)r.n) return (KObj){0}; n=len;
    }
    unit=k==6?2:k==10?z->ref:k==13?2*z->ref:1;
  }
  const u8 *p=rdn(&r,n*unit); return p?(KObj){p,k,n}:(KObj){0};
}
static KObj k_lookup(const KPlist *z,KObj o,const char *s) {
  if (o.k==13 && o.n<=4096) {
    int n=strlen(s);
    FR(i,o.n) {
      KObj key=k_obj(z,k_be(o.p+i*z->ref,z->ref));
      if (key.k==5 && key.n==n && !memcmp(key.p,s,n)) return k_obj(z,k_be(o.p+(i+o.n)*z->ref,z->ref));
    }
  }
  return (KObj){0};
}
static KObj k_ref(const KPlist *z,u64 i) {
  return z->list.k==10 && i<(u64)z->list.n ? k_obj(z,k_be(z->list.p+i*z->ref,z->ref)) : (KObj){0};
}
static KObj k_prop(const KPlist *z,const char *name) {
  KObj o=k_lookup(z,z->brush,name); return o.k==8?k_ref(z,k_be(o.p,o.n)):o;
}
static void k_string(const KPlist *z,const char *key,char *s,int cap) {
  KObj v=k_prop(z,key); if (v.k==5 || v.k==7) c_copy(s,cap,(const char *)v.p,v.n);
  if (v.k==6) c_utf16(&(Rd){v.p,v.n*2},v.n,s,cap);
}
static float k_num(const KPlist *z,const char *key,float def) {
  KObj x=k_prop(z,key);
  if (x.k==2 && x.n==4) return c_float(k_be(x.p,4));
  if (x.k==2 && x.n==8) return c_num(rdf64b(&(Rd){x.p,8}));
  if (x.k==1) return c_num((int64_t)k_be(x.p,x.n));
  return x.p && !x.k ? x.n==9 : def;
}
static int k_plist(KPlist *z,const u8 *d,int n) {
  if (n<41 || n>8<<20 || memcmp(d,"bplist00",8)) return 0;
  const u8 *e=d+n-32; int a=e[6],b=e[7]; u64 m=k_be(e+8,8),off=k_be(e+24,8);
  if (a<1 || a>8 || b<1 || b>8 || off>(u64)n-32 || !m || m>((u64)n-32-off)/a) return 0;
  *z=(KPlist){d,off,a,b,m};
  KObj root=k_obj(z,k_be(e+16,8)); z->list=k_lookup(z,root,"$objects");
  KObj top=k_lookup(z,k_lookup(z,root,"$top"),"root");
  z->brush=k_ref(z,top.k==8?k_be(top.p,top.n):1);
  return z->brush.k==13;
}
static int k_pcimage(const u8 *d,int n,const char *base,int grain,int invert) {
  char path[272]; snprintf(path,sizeof path,"%s%s.png",base,grain?"Grain":"Shape");
  int size=0; u8 *p=c_zip(d,n,path,&size,32<<20); if (!p) return 0;
  int id=k_img(p,size,grain,invert?IT_DARK:IT_LIGHT,0); return free(p),id;
}
static void k_archive(Buf *out,const char *name,const u8 *d,int n,const char *path) {
  int size=0; u8 *p=c_zip(d,n,path,&size,8<<20); KPlist z;
  if (!p || !k_plist(&z,p,size) || !k_prop(&z,"plotSpacing").p) { free(p); return; }
  char base[256],shape[96]={0},grain[96]={0}; c_copy(base,256,path,strlen(path)-13);
  KObj own=k_prop(&z,"paintPreset1");
  if (own.k==4) {
    Brush a; Rd r={own.p,own.n}; l_in(&r,LB_BRUSH,&a);
    if (!r.err && *a.name) {
      if (a.tip>=l_own[0]) a.tip=k_pcimage(d,n,base,0,0);
      if (a.grain>=l_own[1]) a.grain=k_pcimage(d,n,base,1,0);
      free(p),b_push(out,a); return;
    }
  }
  Brush b=b_new("",48,0); k_string(&z,"name",b.name,40);
  if (!*b.name || !strcmp(b.name,"$null")) i_stem(b.name,40,name);
  k_string(&z,"bundledShapePath",shape,96), k_string(&z,"bundledGrainPath",grain,96);
#define PC(k) k_num(&z,k,0)
  b.tip=k_pcimage(d,n,base,0,PC("shapeInverted")!=0), b.grain=k_pcimage(d,n,base,1,PC("textureInverted")!=0);
  if (!b.tip) b.tip=b_guess(shape);
  if (!b.grain && *grain && *grain!='$' && !u_match(grain,"blank")) b.grain=u_match(grain,"canvas")?13:2;
  if (b.grain) b.tex=k_num(&z,"grainDepth",.6f), b.gscale=.5f+2*PC("textureScale");
  float m=k_num(&z,"maxSize",1), paint=k_num(&z,"paintSize",.18f);
  b.size=CL(180*paint*paint*m+180*PC("minSize"),2,512);
  if (u_match(shape,"point") && b.size>25) b.size=14;
  if (b.tip && b.size<24) b.size=64;
  b.psize=PC("dynamicsPressureSize")!=0, b.minsize=1-fabsf(PC("dynamicsPressureSize")), b.pdens=PC("dynamicsPressureOpacity")!=0;
  b.hard=u_match(shape,"soft")?.1f:1, b.dens=k_num(&z,"paintOpacity",1)*k_num(&z,"maxOpacity",1);
  b.round=k_num(&z,"shapeRoundness",1), b.angle=PC("shapeAngle"), b.space=.03f+PC("plotSpacing")*1.4f;
  b.scatter=PC("plotJitter"), b.jangle=PC("shapeRandomise")?1:PC("shapeScatter"), b.jsize=PC("dynamicsJitterSize");
  b.jhue=PC("dynamicsJitterHue"), b.jsat=PC("dynamicsJitterSaturation"), b.jval=PC("dynamicsJitterLightness")+PC("dynamicsJitterDarkness");
  b.flip=PC("shapeFlipXJitter") || PC("shapeFlipYJitter"), b.follow=PC("shapeAzimuth")?2:PC("shapeRotation")>.95f;
  b.wet=c_byte(PC("wetEdgesAmount")), b.tsize=PC("dynamicsTiltSize"), b.tdens=PC("dynamicsTiltOpacity");
  b.count=1+(int)(15*c_unit(PC("shapeCount"))), b.taperi=PC("taperStartLength")*PC("taperSize"), b.tapero=PC("taperEndLength")*PC("taperSize");
  b.blend=PC("dynamicsMix"), b.dilute=PC("dynamicsWetness");
  if (b.blend>0 || b.dilute>0) b.tool=T_BRUSH;
#undef PC
  free(p), b_push(out,b);
}
static int k_procreate(const char *name,const u8 *d,int n) {
  if (!i_ext("brush brushset",name)) return 0;
  int old[]={b_store[0].n,b_store[1].n}; Buf out={0};
  Rd dir=z_dir(d,n),raw; char path[256]; int m,cap=4096;
  while (cap-- && z_entry(&dir,n,path,&raw,&m)) {
    const char *base=strrchr(path,'/'); base=base?base+1:path;
    if (!strcmp(base,"Brush.archive") && !strstr(path,"Reset/")) k_archive(&out,name,d,n,path);
    if (i_ext("brush",path)) { int z=0; u8 *p=c_zip(d,n,path,&z,32<<20); if (p) k_archive(&out,base,p,z,"Brush.archive"),free(p); }
  }
  return l_register(LB_BRUSH,name,&out) || (b_revert(old),0);
}
typedef struct { Buf b,off,objs; const char *key[80]; int ref[80],n,root,none,yes,no; } KOut;
static int ko_start(KOut *k,int type,int n) {
  int i=k->off.n/4; put32b(&k->off,k->b.n),put8(&k->b,type+MIN(n,15));
  if (n>=15) put8(&k->b,0x12),put32b(&k->b,n);
  return i;
}
static int ko_int(KOut *k,u32 x) { int i=ko_start(k,x<256?0x10:0x12,0); if (x<256) put8(&k->b,x); else put32b(&k->b,x); return i; }
static int ko_float(KOut *k,float x) { u32 v; memcpy(&v,&x,4); int i=ko_start(k,0x22,0); return put32b(&k->b,v),i; }
static int ko_data(KOut *k,const void *p,int n) { int i=ko_start(k,0x40,n); return put(&k->b,p,n),i; }
static int ko_str(KOut *k,const char *s) {
  int n=strlen(s);
  FR(j,n) if ((u8)s[j]>127) {
    int i=ko_start(k,0x60,c_u16(0,s)-1); c_u16(&k->b,s); if (k->b.cap>=0) k->b.n-=2; return i;
  }
  int i=ko_start(k,0x50,n); return put(&k->b,s,n),i;
}
static int ko_uid(KOut *k,int x) { int i=ko_start(k,0x83,0); return put32b(&k->b,x),i; }
static int ko_add(KOut *k,int value) { int i=k->objs.n/4; return put32b(&k->objs,value),ko_uid(k,i); }
static int ko_text(KOut *k,const char *s) { return ko_add(k,ko_str(k,s)); }
static int ko_array(KOut *k,const Buf *v) {
  int i=ko_start(k,0xa0,v->n/4);
  if (v->cap<0) k->b.cap=-1;
  return put(&k->b,v->p,v->n),i;
}
static int ko_dict(KOut *k,...) {
  va_list a; va_start(a,k); int ids[80],refs[80],n=0;
  for (;;) {
    const char *s=va_arg(a,const char *); if (!s) break;
    int i=0; while (i<k->n && strcmp(k->key[i],s)) i++;
    if (n==LEN(ids) || i==LEN(k->key)) { k->b.cap=-1; break; }
    if (i==k->n) k->key[i]=s,k->ref[i]=ko_str(k,s),k->n++;
    ids[n]=k->ref[i],refs[n++]=va_arg(a,int);
  }
  va_end(a);
  int id=ko_start(k,0xd0,n); FR(j,n) put32b(&k->b,ids[j]); FR(j,n) put32b(&k->b,refs[j]); return id;
}
static int ko_class(KOut *k,const char *type,const char *base) {
  int name=ko_str(k,type),list,p[3]={name,0,0};
  if (base) p[1]=ko_str(k,base);
  p[2]=ko_str(k,"NSObject");
  list=ko_start(k,0xa0,base?3:2);
  FR(i,3) if (i!=1 || base) put32b(&k->b,p[i]);
  return ko_add(k,ko_dict(k,"$classname",name,"$classes",list,(char *)0));
}
static void ko_begin(KOut *k) {
  put(&k->b,"bplist00",8);
  k->none=ko_add(k,ko_str(k,"$null")),k->root=ko_add(k,0),k->yes=ko_start(k,9,0),k->no=ko_start(k,8,0);
}
static int ko_end(KOut *k,Zip *z,const char *name,int obj) {
  if (k->objs.n>=8) { u32 v=__builtin_bswap32(obj); memcpy(k->objs.p+4,&v,4); }
  int root=ko_dict(k,"$version",ko_int(k,100000),"$archiver",ko_str(k,"NSKeyedArchiver"),"$objects",ko_array(k,&k->objs),
                     "$top",ko_dict(k,"root",k->root,(char *)0),(char *)0);
  Buf *b=&k->b; int off=b->n;
  put(b,k->off.p,k->off.n),put(b,0,6),put16(b,0x404),put32(b,0),put32b(b,k->off.n/4),put32(b,0),put32b(b,root),put32(b,0),put32b(b,off);
  int ok=b->cap>=0 && k->off.cap>=0 && b->n<=(8<<20);
  if (ok) zip_add(z,name,b->p,b->n,0);
  return free(b->p),free(k->off.p),free(k->objs.p),ok && z->b.cap>=0;
}
static int k_saiwrite(Buf *b) {
  Brush p=b_current(); int id=p.pixel?23:p.tool==T_ERASER?16:p.tool==T_BLUR?17:p.tool+1;
  putfmt(b,"[ToolParam]\r\nid=%d\r\nname=%.*s\r\nbrsize=%.0f\r\nbrwav=%.0f\r\ndepth=%.0f\r\nszmin=%.0f\r\ndpmin=%.0f\r\n",
    id,(int)strcspn(p.name,"\r\n"),p.name,p.size*(p.pixel?1:10),p.hard*3,p.dens*100,p.minsize*100,p.mindens*100);
  putfmt(b,"f_prs2sz=%d\r\nf_prs2dp=%d\r\nblend=%.0f\r\nstretch=%.0f\r\nwater=%.0f\r\ntxval=%.0f\r\n",
    p.psize,p.pdens,p.blend*100,p.persist*100,p.dilute*100,p.tex*100);
  return b->cap>=0;
}
static int k_pcout(Zip *z,const char *base,Brush b) {
  char path[80]; Brush q=b; q.round=1,q.size=MAX(q.size,128);
  FR(i,2) {
    if (i && !b.grain) continue;
    u8 *a=0; Tip t=i?*grain_get(b.grain):b_tip(q,&a);
    if (!t.a) return free(a),0;
    Img m={malloc((size_t)t.w*t.h*4),t.w,t.h};
    if (!m.p) return free(a),0;
    FR(j,t.w*t.h) m.p[j]=0xff000000u|t.a[j]*65793;
    free(a),snprintf(path,sizeof path,"%s%s.png",base,i?"Grain":"Shape");
    if (!j_png(z,path,m)) return 0;
  }
  Surf s=r_surf(384,96); if (!s.p) return 0;
  l_stroke(&s,b,HX(0x174878),2),snprintf(path,sizeof path,"%sQuickLook/Thumbnail.png",base);
  if (!j_png(z,path,(Img){s.p,s.w,s.h})) return 0;
  KOut v={0},*k=&v; ko_begin(k);
  Buf own={0}; l_out(&own,LB_BRUSH,&b);
  int value=ko_data(k,own.p,own.n); free(own.p);
#define KF(x) ko_float(k,x)
  int root=ko_dict(k,"$class",ko_class(k,"SilicaBrush","ValkyrieBrush"),"name",ko_text(k,b.name),"version",ko_int(k,2),
    "plotSpacing",KF(c_unit((b.space-.03f)/1.4f)),"plotJitter",KF(c_unit(b.scatter)),"paintSize",KF(sqrtf(b.size/2880.f)),
    "minSize",KF(0),"maxSize",KF(16),"previewSize",KF(.15f),"paintOpacity",KF(b.dens),"maxOpacity",KF(1),"minOpacity",KF(b.mindens),
    "bundledShapePath",k->none,"bundledGrainPath",k->none,"shapeRoundness",KF(b.round?b.round:1),"shapeAngle",KF(b.angle),
    "shapeCount",KF(b.count?(b.count-1)/15.f:0),"shapeScatter",KF(b.jangle),"shapeRotation",KF(b.follow==1),"shapeAzimuth",b.follow==2?k->yes:k->no,
    "shapeFlipXJitter",b.flip?k->yes:k->no,"shapeFlipYJitter",b.flip?k->yes:k->no,"shapeInverted",k->no,"textureInverted",k->no,
    "grainDepth",KF(b.tex),"textureScale",KF(c_unit(((b.gscale?b.gscale:1)-.5f)*.5f)),
    "dynamicsPressureSize",KF(b.psize?1-b.minsize:0),"dynamicsPressureOpacity",KF(b.pdens?1-b.mindens:0),
    "dynamicsJitterSize",KF(b.jsize),"dynamicsJitterHue",KF(b.jhue),"dynamicsJitterSaturation",KF(b.jsat),
    "dynamicsJitterLightness",KF(.5f*b.jval),"dynamicsJitterDarkness",KF(.5f*b.jval),"dynamicsJitterOpacity",KF(b.jdens),
    "dynamicsTiltSize",KF(b.tsize),"dynamicsTiltOpacity",KF(b.tdens),"dynamicsMix",KF(b.blend),"dynamicsWetness",KF(b.dilute),
    "taperStartLength",KF(b.taperi),"taperEndLength",KF(b.tapero),"taperSize",KF(1),"wetEdgesAmount",KF(b.wet/255.f),
    "paintPreset1",value,(char *)0);
#undef KF
  snprintf(path,sizeof path,"%sBrush.archive",base);
  return ko_end(k,z,path,root);
}
static int k_pcbrush(Buf *b) {
  Zip z={0}; int ok=k_pcout(&z,"",b_current());
  return zip_end(&z),*b=z.b,ok && b->cap>=0;
}
static int k_pcset(Buf *b) {
  int s=lib_set(LB_BRUSH);
  if (s<0 || !L.set[s].n || L.set[s].n>1024) return 0;
  Zip z={0}; int ok=1;
  FR(i,L.set[s].n) {
    char base[24]; snprintf(base,sizeof base,"%d/",i);
    if (!k_pcout(&z,base,L.brush[L.set[s].first+i])) { ok=0; break; }
  }
  return zip_end(&z),*b=z.b,ok && b->cap>=0;
}
static const Fmt kpp_fmts[]={
  {"brush","Procreate brush",FM_OPEN|FM_SAVE|FM_BRUSH,k_procreate,k_pcbrush},
  {"brushset","Procreate brush set",FM_OPEN|FM_SAVE|FM_BRUSH,k_procreate,k_pcset},
  {"kpp","Krita brush settings",FM_OPEN|FM_SAVE|FM_BRUSH,k_krita,k_kwrite},
  {"bundle","Krita brushes",FM_OPEN|FM_BRUSH,k_krita,0},
  {"myb","MyPaint brush",FM_OPEN|FM_SAVE|FM_BRUSH,k_text,k_mysave},
  {"ini","SAI tool settings",FM_OPEN|FM_SAVE|FM_BRUSH,k_text,k_saiwrite},
  {"gtp","GIMP tool preset",FM_OPEN|FM_BRUSH,k_text,0},
  {"gbr","GIMP brush tip",FM_OPEN|FM_SAVE|FM_BRUSH,k_gimp,k_gbrush},
  {"gih","GIMP image hose",FM_OPEN|FM_SAVE|FM_BRUSH,k_gimp,k_gih},
  {"vbr","GIMP parametric brush",FM_OPEN|FM_SAVE|FM_BRUSH,k_gimp,k_gvbr},
  {"pat","GIMP pattern",FM_OPEN|FM_SAVE|FM_BRUSH,k_gimp,k_gpat},{0}
};
