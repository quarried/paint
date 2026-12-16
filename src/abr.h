typedef struct { int id; char key[48]; } AAsset;
typedef struct { Buf asset[2],brush; Brush b; char sample[48],grain[48]; int active; } ABr;
static Rd a_block(Rd *r,int pad) {
  int n=rd32b(r); const u8 *p=rdn(r,n);
  if (p && pad && r->i<r->n) rdn(r,(-n)&3);
  return (Rd){p,p?n:0,0,!p};
}
static void a_name(Rd *r,char *s,int cap) { u32 n=rd32b(r); c_utf16(r,n,s,cap); }
static void a_string(Rd *r,char *s,int cap,int n) {
  const u8 *p=rdn(r,n); if (p) c_copy(s,cap,(const char *)p,n); else *s=0;
}
static u8 *a_pixels(Rd *r,int *w,int *h) {
  u32 top=rd32b(r), left=rd32b(r); int y=rd32b(r)-top, x=rd32b(r)-left;
  int bits=rd16b(r), method=rd8(r);
  if (r->err || x<1 || y<1 || (bits!=1 && bits!=8 && bits!=16 && bits!=32)) return 0;
  if (!z_dim(x,y) || x*y>1<<25) return io_limit(),NULL;
  int pitch=(x*bits+7)/8, n=pitch*y; u8 *a=0;
  if (!method) {
    const u8 *p=rdn(r,n); if (!p) return 0;
    if (!(a=malloc(n))) return io_limit(),NULL;
    memcpy(a,p,n);
  } else if (method==1) {
    if (y>(r->n-r->i)/2) return 0;
    int z=0; FR(i,y) z+=rd16b(r);
    const u8 *p=rdn(r,z); if (p) a=unpackbits(p,z,n);
  } else if (method==2) {
    int z=0; a=z_inflate(r->p+r->i,r->n-r->i,0,&z,n); if (!a || z!=n) return free(a),(u8 *)0;
  }
  if (!a) return 0;
  if (bits==1) {
    u8 *out=malloc(x*y); if (!out) return free(a),io_limit(),NULL;
    FR(j,y) FR(i,x) out[j*x+i]=a[j*pitch+i/8]&(128>>(i&7))?255:0;
    free(a),a=out;
  } else if (bits==16) FR(i,x*y) a[i]=a[2*i];
  else if (bits==32) {
    Rd f={a,n}; FR(i,x*y) a[i]=c_byte(c_float(rd32b(&f)));
  }
  if (bits>8) { u8 *p=realloc(a,(size_t)x*y); if (p) a=p; }
  return *w=x,*h=y,a;
}
static int a_sample(Rd *r,float *size) {
  int w,h; u8 *a=a_pixels(r,&w,&h); if (!a) return 0;
  int id=tip_add(a,0,w,h); return *size=MIN(512,MAX(w,h)),free(a),id;
}
static int a_pattern(Rd *r,char *s,char *key) {
  if (rd32b(r)!=1) return 0;
  int mode=rd32b(r); rdn(r,4),a_name(r,s,28); int len=rd8(r); a_string(r,key,48,len);
  const u8 *pal=mode==2?rdn(r,768):0;
  int version=rd32b(r),packed=pal && version!=3;
  if ((packed?rd32b(r):version)!=3)return 0;
  Rd b=a_block(r,0);rdn(&b,16);int channels=rd32b(&b);
  if(channels<1 || channels>64)return 0;
  u8 *ch[5]={0};int w=0,h=0,m=0;
  for (int i=0;i<channels+2 && io_ok();i++) if(rd32b(&b)) {
    Rd q=a_block(&b,0);
    if(m==4 && i<channels)continue;
    rd32b(&q);int x,y;u8 *p=a_pixels(&q,&x,&y);
    if(!p || (m && (x!=w || y!=h))){free(p);continue;}
    int slot=i>=channels?4:m++;
    free(ch[slot]),ch[slot]=p,w=x,h=y;
  }
  int id=0;
  if(m && !b.err && io_ok()) {
    int color=pal || ((mode==3 || mode==4) && m>=3) || ch[4];
    u32 *pixels=color?malloc((size_t)w*h*4):0;
    if(pixels || !color) {
      FR(i,w*h) {
        int v=ch[0][i],r=v,g=v,b=v,a=ch[4]?ch[4][i]:255;
        if(pal) {
          int j=packed?3*v:v,step=packed?1:256;
          r=pal[j],g=pal[j+step],b=pal[j+step*2];
        } else if((mode==3 || mode==4) && m>=3) {
          g=ch[1][i],b=ch[2][i];
          if(mode==4 && m==4) {
            int k=ch[3][i];
            r=r*k/255,g=g*k/255,b=b*k/255;
          }
        }
        ch[0][i]=(255-((r*77+g*150+b*29)>>8))*a/255;
        if(pixels)pixels[i]=RGBA(r,g,b,a);
      }
      id=b_add(1,ch[0],pixels,w,h);
    }
    else io_limit();
    free(pixels);
  }
  FR(i,5)free(ch[i]);
  return id;
}
static void b_digest(char *hex,const void *p,int n,int uuid) {
  static const char d[]="0123456789abcdef";
  u8 z[16];md5(p,n,z);
  FR(i,16) {
    if(uuid && (i==4 || i==6 || i==8 || i==10))*hex++='-';
    *hex++=d[z[i]>>4],*hex++=d[z[i]&15];
  }
  *hex=0;
}
static int a_patwrite(Buf *b) {
  int id=l_texture();
  const Tip *t=grain_get(id);
  if(!t->a)return 0;
  const char *name=b_surface(id);
  int n=t->w*t->h,colors=t->c?3:1,alpha=0;
  char key[37];b_digest(key,t->c?(const void*)t->c:t->a,t->c?4*n:n,1);
  const u32 *pix=t->c;
  if(pix)FR(i,n)alpha|=pix[i]>>24!=255;
  put(b,"8BPT",4),put16b(b,1),put32b(b,1),put32b(b,1),put32b(b,colors);
  put16b(b,t->h),put16b(b,t->w),put32b(b,c_u16(0,name)),c_u16(b,name),put8(b,36),put(b,key,36);
  put32b(b,3),put32b(b,20+26*4+(colors+alpha)*(27+n));
  put(b,0,8),put32b(b,t->h),put32b(b,t->w),put32b(b,24);
  FR(j,26) {
    if(j>=colors && !(j==25 && alpha)){put32b(b,0);continue;}
    put32b(b,1),put32b(b,23+n),put32b(b,8),put(b,0,8),put32b(b,t->h),put32b(b,t->w),put16b(b,8),put8(b,0);
    if(!z_room(b,n))break;
    int k=j==25?3:j;
    FR(i,n)b->p[b->n++]=pix?CH(pix[i],k):255-t->a[i];
  }
  return b->cap>=0;
}
static int a_pat(const char *name,const u8 *d,int n) {
  if (n<10 || memcmp(d,"8BPT\0\1",6)) return 0;
  Rd r={d,n,6}; u32 count=rd32b(&r); if (!count || count>4096) return count?io_limit():0;
  int old[]={b_store[0].n,b_store[1].n}; Buf out={0};
  FR(i,(int)count) {
    Grain t={0}; char id[48]; t.id=a_pattern(&r,t.name,id);
    if (!t.id || out.cap<0 || !io_ok()) return free(out.p),b_revert(old),0;
    put(&out,&t,sizeof t);
  }
  return l_register(LB_GRAIN,name,&out) || (b_revert(old),0);
}
static int a_find(Buf *b,const char *key) {
  AAsset *a=(AAsset *)b->p; int n=b->n/sizeof *a; FR(i,n) if (!strcmp(a[i].key,key)) return a[i].id;
  return 0;
}
static void a_key(Rd *r,char s[48]) { int n=rd32b(r); a_string(r,s,48,n?n:4); }
static void a_value(ABr *z,const char *obj,const char *k,float x) {
  Brush *b=&z->b; float f=x*.01f;
#define AK(a) !strcmp(k,a)
#define AOJ(a) !strcmp(obj,a)
  if (AOJ("Brsh")) {
    if (AK("Dmtr")) b->size=x;
    if (AK("Hrdn")) b->hard=f;
    if (AK("Rndn")) b->round=MAX(.02f,f);
    if (AK("Angl")) b->angle=-x/360;
    if (AK("Spcn")) b->space=f;
    if ((AK("flipX") || AK("flipY")) && x) b->flip=1;
  } else if (AK("jitter")) {
    if (AOJ("szVr")) b->jsize=f;
    if (AOJ("angleDynamics")) b->jangle=f;
    if (AOJ("roundnessDynamics")) b->jround=f;
    if (AOJ("scatterDynamics")) b->scatter=f*.5f;
    if (AOJ("opVr") || AOJ("prVr")) b->jdens=MAX(b->jdens,f);
  } else if (AK("bVTy")) {
    if (AOJ("szVr")) b->psize=x==2,b->tsize=x==3;
    if ((AOJ("opVr") || AOJ("prVr")) && x==2) b->pdens=1;
    if (AOJ("angleDynamics")) b->follow=x==6?1:x==8?3:x==3?2:0;
  } else if (AK("minimumDiameter")) b->minsize=f;
  else if (AK("Wtdg")) b->wet=x?180:0;
  else if (AK("textureDepth")) b->tex=f;
  else if (AK("textureScale")) b->gscale=f;
  else if (AK("Cnt")) b->count=(u8)CL(x,1,16);
  else if (AK("Opct") || AK("flow")) b->dens*=f;
  else if (AK("H") || AK("hueJitter")) b->jhue=f;
  else if (AK("Strt") || AK("saturationJitter")) b->jsat=f;
  else if (AK("Brgh") || AK("brightnessJitter")) b->jval=f;
  else if (AK("usePressureOverridesSize") && x) b->psize=1;
  else if (AK("usePressureOverridesOpacity") && x) b->pdens=1;
#undef AK
#undef AOJ
}
static int a_desc(Rd *r,ABr *z,const char *parent,const char *key,const char *type,int level) {
  if (level>18 || r->err || !io_ok() || (z && z->brush.cap<0)) return 0;
  char s[48]; int skip=!z || !strcmp(key,"dualBrush");
#define AT(a) !memcmp(type,a,4)
  if (AT("Objc") || AT("GlbO") || AT("VlLs")) {
    int list=AT("VlLs"), preset=0;
    if (!list) {
      a_name(r,s,48),a_key(r,s);
      if (!skip && !z->active && !strcmp(s,"brushPreset")) {
        preset=z->active=1, z->b=b_new("Brush",32,0), z->b.minsize=0, *z->sample=*z->grain=0;
      }
    }
    u32 count=rd32b(r); if (count>(u32)(r->n-r->i)/4) return 0;
    FR(i,(int)count) {
      char k[48]=""; if (!list) a_key(r,k);
      const u8 *t=rdn(r,4); if (!t || !a_desc(r,skip?0:z,key,k,(const char *)t,level+1)) return 0;
    }
    if (preset) {
      if (*z->sample) z->b.tip=a_find(&z->asset[0],z->sample);
      if (*z->grain) z->b.grain=a_find(&z->asset[1],z->grain);
      b_push(&z->brush,z->b),z->active=0;
    }
  } else if (AT("TEXT")) {
    a_name(r,s,48);
    if (!skip && z->active) {
      if (!strcmp(key,"Nm") && !*parent) c_copy(z->b.name,40,s,strlen(s));
      if (!strcmp(key,"sampledData")) strcpy(z->sample,s);
      if (!strcmp(key,"Idnt") && !strcmp(parent,"Txtr")) strcpy(z->grain,s);
    }
  } else if (AT("enum")) {
    a_key(r,s),a_key(r,s);
    if (!skip && !strcmp(key,"Md")) z->b.mode=!strcmp(s,"Mltp")?B_MULTIPLY:!strcmp(s,"Scrn")?B_SCREEN:!strcmp(s,"Ovrl")?B_OVERLAY:0;
  } else if (AT("type") || AT("GlbC")) a_name(r,s,48),a_key(r,s);
  else if (AT("tdta") || AT("alis") || AT("Pth ")) a_block(r,0);
  else if (AT("comp")) rdn(r,8);
  else {
    float v;
    if (AT("long")) v=(int)rd32b(r);
    else if (AT("bool")) v=rd8(r);
    else if (AT("UntF") || AT("doub")) { if (AT("UntF")) rdn(r,4); v=c_num(rdf64b(r)); }
    else return 0;
    if (!skip && z->active) a_value(z,parent,key,v);
  }
#undef AT
  return !r->err;
}
static int a_abr(const char *name,const u8 *d,int n) {
  if (!i_ext("abr",name) || n<10) return 0;
  Rd r={d,n},desc={0}; int v=rd16b(&r), ver=rd16b(&r), old[]={b_store[0].n,b_store[1].n};
  ABr z={0}; char title[40]; i_stem(title,40,name);
  if (v==1 || v==2) {
    for (int i=0;i<ver && z.brush.cap>=0 && io_ok();i++) {
      int type=rd16b(&r); Rd q=a_block(&r,0); if (r.err) break;
      Brush b=b_new(title,32,0); rd32b(&q),b.space=rd16b(&q)*.01f;
      if (v==2 && (type==2 || q.n>14)) a_name(&q,b.name,40);
      if (type==1) b.size=rd16b(&q), b.round=rd16b(&q)*.01f, b.angle=-(int16_t)rd16b(&q)/360.f, b.hard=rd16b(&q)*.01f;
      else if (type==2) { rdn(&q,9), b.tip=a_sample(&q,&b.size); if (!b.tip) continue; }
      else continue;
      if (!q.err) b_push(&z.brush,b);
    }
  } else if ((v==6 || v==7 || v==10) && (ver==1 || ver==2)) {
    while (r.n-r.i>=12 && io_ok()) {
      const u8 *t=rdn(&r,8); if (!t || memcmp(t,"8BIM",4)) break;
      Rd b=a_block(&r,0); if (r.err) break;
      if (!memcmp(t+4,"desc",4)) { desc=b; continue; }
      int g=!memcmp(t+4,"patt",4); if (!g && memcmp(t+4,"samp",4)) continue;
      while (!b.err && b.n-b.i>4 && io_ok()) {
        Rd q=a_block(&b,1); AAsset a={0}; char s[28];
        if (g) a.id=a_pattern(&q,s,a.key);
        else if (q.n>=(ver==1?66:320)) {
          int len=rd8(&q); a_string(&q,a.key,48,len); q.i=ver==1?47:301;
          float size=0; if (!q.err) a.id=a_sample(&q,&size);
        }
        if (a.id) {
          if (z.asset[g].n>=65535*(int)sizeof a) { z.brush.cap=-1,io_limit(); break; }
          put(&z.asset[g],&a,sizeof a);
          if (z.asset[g].cap<0) { z.brush.cap=-1; break; }
        }
      }
    }
    if (desc.n>4 && rd32b(&desc)==16) a_desc(&desc,&z,"","","Objc",0);
    if (!z.brush.n && z.brush.cap>=0 && io_ok()) {
      AAsset *a=(AAsset *)z.asset[0].p; int count=z.asset[0].n/sizeof *a;
      FR(i,count) { const Tip *t=tip_get(a[i].id); Brush b=b_new("",MIN(512,MAX(t->w,t->h)),a[i].id); snprintf(b.name,40,"%.28s %d",title,i+1), b_push(&z.brush,b); }
    }
  }
  free(z.asset[0].p), free(z.asset[1].p);
  return l_register(LB_BRUSH,name,&z.brush) || (b_revert(old),0);
}
static int a_write(Buf *o) {
  Brush b=b_current(); u8 *p; Tip t=b_tip(b,&p); int n=c_u16(0,b.name);
  if (!t.a) return free(p),0;
  put16b(o,2),put16b(o,1),put16b(o,2),put32b(o,38+2*n+t.w*t.h),put32b(o,0),put16b(o,MAX(1,(int)(b.space*100+.5f)));
  put32b(o,n),c_u16(o,b.name),put8(o,1),put32b(o,0),put16b(o,t.h),put16b(o,t.w),put32b(o,0),put32b(o,0),put32b(o,t.h),put32b(o,t.w);
  return put16b(o,8),put8(o,0),put(o,t.a,t.w*t.h),free(p),o->cap>=0;
}
static const Fmt abr_fmts[]={
  {"abr","Photoshop brush tip",FM_OPEN|FM_SAVE|FM_BRUSH,a_abr,a_write},
  {"pat","Photoshop pattern",FM_OPEN|FM_SAVE|FM_BRUSH,a_pat,a_patwrite},{0}
};
