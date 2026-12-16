static int st_repeat(u8 *p,int i,int distance,int len,int end) {
  if (distance<1 || distance>i || len<1 || len>end-i) return 0;
  p+=i;
  if (distance==1) memset(p,p[-1],len);
  else if (distance>=len) memcpy(p,p-distance,len);
  else FR(j,len) p[j]=p[j-distance];
  return 1;
}
static int st_lzo_len(Rd *r,int v,int mask,int cap) {
  if (v&mask) return v&mask;
  int n=mask, a=0;
  while (!r->err && n<=cap && !(a=rd8(r))) n+=255;
  return n+a;
}
static int st_lzo(Rd r,u8 *out,int end) {
  int i=0,state=0;
  while (r.i<r.n && !r.err) {
    int t=rd8(&r),n=0,off=0,lit=0;
    if (r.i==1 && t>17) lit=t-17;
    else if (t<16 && !state) lit=3+st_lzo_len(&r,t,15,end-i);
    else if (t<16) n=2+(state==4), off=1+2048*(state==4)+(t>>2)+4*rd8(&r),lit=t&3;
    else if (t>=64) n=1+(t>>5), off=1+((t>>2)&7)+8*rd8(&r),lit=t&3;
    else {
      n=2+st_lzo_len(&r,t,t>=32?31:7,end-i);
      int q=rd16(&r); lit=q&3,off=(q>>2)+(t>=32?1:16384+((t&8)<<11));
      if (t<32 && off==16384) return !r.err && i==end;
    }
    if (n && !st_repeat(out,i,off,n,end)) return 0;
    i+=n;
    if (lit) {
      const u8 *p=rdn(&r,lit); if (!p || lit>end-i) return 0;
      memcpy(out+i,p,lit),i+=lit;
    }
    state=MIN(4,lit);
  }
  return 0;
}
static int st_lz4_len(Rd *r,int n,int cap) {
  if (n==15) { int k; do { k=rd8(r),n+=k; } while (k==255 && n<=cap); }
  return n;
}
static int st_lz4(Rd f,u8 *out,int end) {
  int i=0;
  while (f.i<f.n) {
    const u8 *t=rdn(&f,4); if (!t || memcmp(t,"bv4",3)) return 0;
    if (t[3]=='$') return i==end;
    u32 size=rd32(&f); if (!size || size>(u32)(end-i)) return 0;
    if (t[3]=='-') {
      const u8 *p=rdn(&f,size); if (!p) return 0;
      memcpy(out+i,p,size),i+=size; continue;
    }
    if (t[3]!='1') return 0;
    int n=rd32(&f),top=i+size; const u8 *p=rdn(&f,n); if (!p) return 0;
    Rd r={p,n};
    while (r.i<n) {
      int token=rd8(&r), lit=st_lz4_len(&r,token>>4,top-i);
      const u8 *s=rdn(&r,lit); if (!s || lit>top-i) return 0;
      memcpy(out+i,s,lit),i+=lit;
      if (r.i==n) break;
      int off=rd16(&r),len=4+st_lz4_len(&r,token&15,top-i);
      if (!st_repeat(out,i,off,len,top)) return 0;
      i+=len;
    }
    if (r.err || i!=top) return 0;
  }
  return i==end;
}
typedef struct { const u8 *data; int n,w,h,tile,rot,fx,fy,seen; u8 *src; u32 *dst; size_t masks; const u8 *active; int chosen; } StPro;
static void st_blit(StPro *a,Layer *l,int x,int y,int w,int h,int mask) {
  int rot=a->rot, W=rot>=3?h:w,H=rot>=3?w:h;
  int X=a->fx?a->w-x-w:x,Y=a->fy?y:a->h-y-h;
  int u=rot==2?a->w-X-w:rot==3?Y:rot==4?a->h-Y-h:X;
  int v=rot==2?a->h-Y-h:rot==3?a->w-X-w:rot==4?X:Y;
  FR(j,h) FR(i,w) {
    int f=a->fx?w-1-i:i,g=a->fy?j:h-1-j;
    int dx=rot==2?w-1-f:rot==3?g:rot==4?h-1-g:f;
    int dy=rot==2?h-1-g:rot==3?w-1-f:rot==4?f:g;
    if (mask) l->mask[(v+dy)*D.w+u+dx]=a->src[j*w+i];
    else a->dst[dy*W+dx]=((u32 *)a->src)[j*w+i];
  }
  if (!mask) r_stamp(l->k->c,&(Surf){a->dst,W,H},u,v,255,B_NORMAL,0);
}
static int st_tiles(StPro *a,KPlist z,Layer *l,int mask,int required) {
  char id[80]={0},path[256]; k_string(&z,"UUID",id,sizeof id);
  if (!*id || !strcmp(id,"$null")) return 0;
  int len=strlen(id),m,n=0,count=0;
  Rd dir=z_dir(a->data,a->n),raw; const u8 *e;
  while ((e=z_entry(&dir,a->n,path,&raw,&m))) {
    if (strncmp(path,id,len) || path[len]!='/') continue;
    char *p=path+len+1,*q; long x=strtol(p,&q,10); if (q==p || *q!='~') continue;
    p=q+1; long y=strtol(p,&q,10); int lz4=!strcmp(q,".lz4"); if (q==p || (!lz4 && strcmp(q,".chunk"))) continue;
    if (x<0 || y<0 || x>(a->w-1)/a->tile || y>(a->h-1)/a->tile || j_full()) return 0;
    x*=a->tile,y*=a->tile;
    int w=MIN(a->tile,a->w-x),h=MIN(a->tile,a->h-y),need=w*h*(mask?1:4);
    if (rd32(&(Rd){e,46,24})>(u32)need*2+4096) return 0;
    u8 *d=z_extract(e,raw,m,&n); if (!d) return 0;
    int ok=lz4?st_lz4((Rd){d,n},a->src,need):st_lzo((Rd){d,n},a->src,need);
    free(d); if (!ok) return 0;
    st_blit(a,l,x,y,w,h,mask), count++;
  }
  return !required || count;
}
static const u8 st_pmode[]={B_NORMAL,B_MULTIPLY,B_SCREEN,B_LUMI,B_LIGHTEN,B_EXCLUDE,B_DIFF,B_SUB,B_SHADE,B_DODGE,B_BURN,B_OVERLAY,B_HARD,B_COLOR,B_LIGHT,B_HUE,B_SAT,B_SOFT,B_NORMAL,B_DARKEN,B_HMIX,B_VIVID,B_LUMISHADE,B_PIN,B_LIGHTER,B_DARKER,B_DIVIDE};
static int st_layers(StPro *a,KPlist z,const char *name,int depth) {
  KObj list=k_prop(&z,name); if (list.k==13) list=k_lookup(&z,list,"NS.objects");
  if (list.k!=10 || list.n>9999 || depth>60) return 0;
  for (int i=list.n-1;i>=0;i--) {
    KObj ref=k_obj(&z,k_be(list.p+i*z.ref,z.ref)); if (ref.k!=8 || ++a->seen>9999 || j_full()) return 0;
    KPlist t=z; t.brush=k_ref(&z,k_be(ref.p,ref.n)); if (t.brush.k!=13) return 0;
    int group=k_prop(&t,"children").k==13;
    if (group && !st_layers(a,t,"children",depth+1)) return 0;
    char label[32]={0}; k_string(&t,"name",label,sizeof label);
    if (!*label || !strcmp(label,"$null")) strcpy(label,group?"Group":"Layer");
    int blend=k_num(&t,"extendedBlend2",k_num(&t,"extendedBlend",k_num(&t,"blend",0)));
    Layer *l=j_lay(group?L_FOLDER:L_RASTER,label,depth,(u32)blend<LEN(st_pmode)?st_pmode[blend]:0,c_byte(k_num(&t,"opacity",1)),!k_num(&t,group?"isHidden":"hidden",0));
    if (group && k_num(&t,"paintPass",0)) l->blend=B_PASS;
    if (t.brush.p==a->active) a->chosen=CS.nl;
    l->open=!k_num(&t,"isCollapsed",0),l->clip=!!k_num(&t,group?"isClipped":"clipped",0),l->lock=!!k_num(&t,group?"isLocked":"locked",0),l->alock=!!k_num(&t,"preserve",0);
    if (!group && !st_tiles(a,t,l,0,0)) return 0;
    KObj mask=k_prop(&t,"mask");
    if (mask.k==13) {
      if (a->active==mask.p) a->chosen=CS.nl,l->medit=1;
      t.brush=mask,l->mhide=!!k_num(&t,"hidden",0);
      if ((a->masks+=(size_t)D.w*D.h)>MEM_MAX/2) return 0;
      l->mask=r_mask(0);
      memset(l->mask,255,D.w*D.h);
      if (!st_tiles(a,t,l,1,0)) return 0;
    }
  }
  return 1;
}
static int st_procreate(const char *name,const u8 *d,int n) {
  if (!i_ext("procreate",name)) return 0;
  int len=0; u8 *p=c_zip(d,n,"Document.archive",&len,8<<20); KPlist z;
  if (!p || !k_plist(&z,p,len)) return free(p),0;
  char sz[64]={0},*end; k_string(&z,"size",sz,sizeof sz);
  long w=strtol(sz+(*sz=='{'),&end,10),h=*end==','?strtol(end+1,0,10):0;
  int tile=k_num(&z,"tileSize",256),rot=k_num(&z,"orientation",1);
  if (w<1 || h<1 || w>IMG_MAX || h>IMG_MAX || !z_dim(w,h) || tile<1 || tile>2048) return free(p),0;
  StPro a={d,n,w,h,tile,rot,!!k_num(&z,"flippedHorizontally",0),!!k_num(&z,"flippedVertically",0)};
  a.active=k_prop(&z,"selectedLayer").p;
  a.src=malloc(tile*tile*4),a.dst=malloc(tile*tile*4);
  if (!a.src || !a.dst) return free(p),free(a.src),free(a.dst),0;
  KObj color=k_prop(&z,"backgroundColor"); u32 bg=0;
  if (!k_num(&z,"backgroundHidden",0) && color.k==4 && color.n==16) {
    Rd r={color.p,16}; FR(i,4) bg|=(u32)c_byte(c_float(rd32(&r)))<<(8*i);
  }
  int width=rot>=3?h:w,height=rot>=3?w:h;
  doc_begin(width,height);
  int ok=st_layers(&a,z,k_prop(&z,"unwrappedLayers").k==13?"unwrappedLayers":"layers",0);
  ok=j_finish(ok,bg,a.chosen);
  if (!ok && (z.brush=k_prop(&z,"composite")).k==13) {
    doc_begin(width,height);
    ok=j_done(st_tiles(&a,z,j_lay(L_RASTER,"Composite",0,0,255,1),0,1));
    if (ok && !as_image()) toast("Opened the Procreate composite"), j_lost=1;
  }
  return free(p),free(a.src),free(a.dst),ok;
}
typedef struct { float value[36]; int v[36],n[36]; const u8 *p[36]; } StFields;
typedef struct { const char *name,*fields; int root; u8 map[768]; } StTable;
typedef struct { const u8 *p; int page,usable,pages,limit; u8 *seen; StTable *table; void *ctx; int (*onrow)(void *,int,StFields *); } StDB;
static u64 st_var(Rd *r) {
  u64 v=0; FR(i,8) { u8 b=rd8(r); v=v*128+(b&127); if (b<128) return v; }
  return (v<<8)|rd8(r);
}
static void st_columns(StTable *t,const char *s,int n) {
  int i=0; while (i<n && s[i]!='(') i++;
  for (int j=0;i<n && j<LEN(t->map);j++) {
    for (i++; i<n && strchr(" \t\r\n[\"`",s[i]);i++);
    int a=i; while (i<n && !strchr(" \t\r\n,\"`]",s[i])) i++;
    const char *p=t->fields;
    for (int k=1;*p && k<=LEN(((StFields *)0)->v);k++) {
      int len=strcspn(p," ");
      if (len==i-a && !memcmp(s+a,p,len)) { t->map[j]=k; break; }
      p+=len+!!p[len];
    }
    while (i<n && s[i]!=',') i++;
  }
}
static int st_record(StDB *db,int t,const u8 *p,int n) {
  Rd r={p,n}; u64 len=st_var(&r); if (len>(u64)n) return 0;
  Rd h={p,len,r.i}; r.i=len; StFields y={0};
  for (int j=0; h.i<h.n && j<LEN(db->table[t].map); j++) {
    u64 v=st_var(&h);
    static const int bytes[]={0,1,2,3,4,6,8,8,0,0,0,0};
    if (h.err || v>2ull*n+13) return 0;
    int m=v<12?bytes[v]:(int)((v-12)>>1); const u8 *s=rdn(&r,m); if (!s) return 0;
    int k=t?db->table[t].map[j]-1:j;
    if (!v || k<0 || k>=LEN(y.v)) continue;
    y.p[k]=s,y.n[k]=m;
    if (v>=12) continue;
    if (v==7) {
      double x=rdf64b(&(Rd){s,m}); if (x>=-2147483647. && x<=2147483647.) y.v[k]=(int)x,y.value[k]=x;
    } else if (v==9) y.value[k]=y.v[k]=1;
    else if (m) { u64 x=k_be(s,m); if (m<4 && (*s&128)) x|=~0ull<<(8*m); y.value[k]=y.v[k]=(int)x; }
  }
  if (t) return db->onrow(db->ctx,t,&y);
  if (y.p[1] && y.p[4]) for (int i=1;db->table[i].name;i++) {
    StTable *q=db->table+i;
    if (y.n[1]==(int)strlen(q->name) && !memcmp(y.p[1],q->name,y.n[1])) q->root=y.v[3],st_columns(q,(const char *)y.p[4],y.n[4]);
  }
  return 1;
}
static const u8 *st_page(StDB *db,int page) {
  if (page<=0 || page>db->pages || db->seen[page]) return 0;
  return db->seen[page]=1,db->p+(page-1)*db->page;
}
static int st_tree(StDB *db,int page,int table,int depth) {
  const u8 *p=st_page(db,page); if (!p || depth>20) return 0;
  Rd b={p,db->usable,page==1?100:0}; int type=rd8(&b); rd16b(&b);
  if (type!=5 && type!=13) return 0;
  int count=rd16b(&b); rdn(&b,3); int last=type==5?rd32b(&b):0;
  FR(i,count) {
    Rd r={p,b.n,rd16b(&b)}; if (b.err) return 0;
    if (type==5) { if (!st_tree(db,rd32b(&r),table,depth+1)) return 0; continue; }
    u64 size=st_var(&r); st_var(&r);
    if (r.err || size<1 || size>(64u<<20) || --db->limit<0) return 0;
    int n=size,k=n,over=b.n-4;
    if (n>b.n-35) { int floor=(over-8)*32/255-23; k=floor+(n-floor)%over; if (k>b.n-35) k=floor; }
    const u8 *q=rdn(&r,k); if (!q) return 0;
    if (k==n) { if (!st_record(db,table,q,n)) return 0; continue; }
    u8 *tmp=malloc(n); if (!tmp) return 0;
    memcpy(tmp,q,k);
    while (k<n) {
      const u8 *u=st_page(db,rd32b(&r)); if (!u) break;
      int take=MIN(over,n-k); memcpy(tmp+k,u+4,take),k+=take,r=(Rd){u,4};
    }
    int ok=k==n && st_record(db,table,tmp,n); free(tmp); if (!ok) return 0;
  }
  return !last || st_tree(db,last,table,depth+1);
}
static int st_db(const u8 *d,int n,StTable *t,void *ctx,int (*onrow)(void *,int,StFields *)) {
  if (n<100 || memcmp(d,"SQLite format 3",16)) return 0;
  int size=d[16]*256+d[17]; if (size==1) size=65536;
  if (size<512 || size>n || (size&(size-1)) || size-d[20]<480) return 0;
  StDB db={d,size,size-d[20],n/size,500000,calloc(n/size+1,1),t,ctx,onrow};
  int ok=db.seen && st_tree(&db,1,0,0);
  for (int i=1;ok && t[i].name;i++) if (t[i].root) ok=st_tree(&db,t[i].root,i,0);
  return free(db.seen),ok;
}
typedef struct { int id,next,child,kind,folder,x,y,maskx,masky,mip,mask,lock,clip,op,vis,mode,used; u32 paper,solid,edge; float border; char name[24]; int path,dx,dy,at,len; } StLayer;
typedef struct { int id,target; } StLink;
typedef struct { int id,w,h,cols,rows,planes; u32 bg; u8 key[40]; } StPlane;
typedef struct { const u8 *key; Rd data; } StChunk;
typedef struct { int id; u8 key[40]; } StPath;
typedef struct { int w,h,root,missing,objects,work,current,chosen; size_t masks; Buf layers,mips,info,planes,chunks,preview,paths,text; } StClip;
static u32 st_rgb(const u8 *p) { return RGBA(p[0],p[4],p[8],255); }
static int st_key(const u8 *p,const char *s) {
  for (;*s;s++,p+=2) if (*p || p[1]!=*s) return 0;
  return 1;
}
static int st_cb(void *ctx,int t,StFields *f) {
  StClip *c=ctx; const int *v=f->v;
  if (t==1 && !c->w) c->w=v[0], c->h=v[1], c->root=v[2],c->current=v[3];
  if (t==2) {
    StLayer l={v[0],v[2],v[3],v[4],v[5],CL(v[6],-65536,65536),CL(v[7],-65536,65536),CL(v[8],-65536,65536),CL(v[9],-65536,65536),v[10],v[11],v[12],v[13],v[14],v[15],v[16]};
    l.dx=l.x,l.dy=l.y,l.path=v[29];
    if (f->n[30] && f->n[31] && f->n[30]<8192 && c->text.n<(16<<20)) {
      l.at=c->text.n;
      for (int i=30;i<34;i++) {
        if (f->n[i]>(1<<20)) return 0;
        put32(&c->text,f->n[i]),put(&c->text,f->p[i],f->n[i]);
      }
      l.len=c->text.n-l.at;
    }
    l.maskx+=l.x+CL(v[20],-65536,65536),l.masky+=l.y+CL(v[21],-65536,65536);
    l.x+=CL(v[17],-65536,65536), l.y+=CL(v[18],-65536,65536);
    if (v[22]) l.paper=RGBA((u32)v[23]>>24,(u32)v[24]>>24,(u32)v[25]>>24,255);
    if (v[4]==2 && f->n[26]>=70) {
      const u8 *a=f->p[26]+f->n[26]-24;
      if (k_be(a,4)==20 && k_be(a+4,4)==1 && st_key(a-46,"GradationSettingAdd0001")) l.solid=st_rgb(a+8);
    }
    if (v[27] && f->n[28]>=56 && st_key(f->p[28]+12,"EffectEdge") && k_be(f->p[28]+32,4)==1) {
      float w=c_num(rdf64b(&(Rd){f->p[28]+36,8}));
      if (w>0) l.border=MIN(w,128),l.edge=st_rgb(f->p[28]+44);
    }
    if (f->n[1]) c_copy(l.name,24,(const char *)f->p[1],f->n[1]);
    put(&c->layers,&l,sizeof l);
  }
  if (t==3 || t==4) put(t==3?&c->mips:&c->info,&(StLink){v[0],v[1]},sizeof(StLink));
  if (t==5 && f->n[1]>=70) {
    Rd r={f->p[1],f->n[1],38}; StPlane s={.id=v[0]};
    s.w=rd32b(&r),s.h=rd32b(&r),s.cols=rd32b(&r),s.rows=rd32b(&r),rdn(&r,8),s.planes=rd32b(&r);
    if (s.cols<1 || s.rows<1 || s.cols>2048 || s.rows>2048 || s.w<1 || s.h<1 || s.w>s.cols*256 || s.h>s.rows*256) return 1;
    r.i=144; if (rd32b(&r)) { u32 value=rd32b(&r); s.bg=__builtin_bswap32(value); }
    if (f->n[2]==40) memcpy(s.key,f->p[2],40);
    put(&c->planes,&s,sizeof s);
  }
  if (t==6 && f->n[0] && !c->preview.n) put(&c->preview,f->p[0],f->n[0]);
  if (t==7 && f->n[1]==40) { StPath a={v[0]}; memcpy(a.key,f->p[1],40),put(&c->paths,&a,sizeof a); }
  return c->layers.n<=10000*(int)sizeof(StLayer);
}
static int st_cmp(const void *a,const void *b) { int x=*(const int *)a,y=*(const int *)b; return (x>y)-(x<y); }
static int st_chunkcmp(const void *a,const void *b) { return memcmp(((const StChunk *)a)->key,((const StChunk *)b)->key,40); }
static void *st_index(Buf b,int size,int id) { return b.n?bsearch(&id,b.p,b.n/size,size,st_cmp):0; }
static int st_link(Buf b,int id) { StLink *p=st_index(b,sizeof *p,id); return p?p->target:0; }
static int st_plane(StClip *c,Layer *l,int id,int X,int Y,int mask,u32 paper) {
  int ix=st_link(c->info,st_link(c->mips,id)); StPlane *p=st_index(c->planes,sizeof *p,ix);
  if (!p || (mask?p->planes!=0:p->planes!=4 && p->planes!=1)) return 0;
  StChunk *q=c->chunks.n?bsearch(&(StChunk){p->key},c->chunks.p,c->chunks.n/sizeof(StChunk),sizeof(StChunk),st_chunkcmp):0;
  Rd r=q?q->data:(Rd){0};
  u32 bg=paper?paper:p->bg;
  if (mask && (c->masks+=(size_t)D.w*D.h)>MEM_MAX/2) return 0;
  if (mask) { l->mask=r_mask(0); if (bg) memset(l->mask,bg>>24,D.w*D.h); }
  if (!q && !bg) return 1;
  if (p->cols*p->rows>65536) return 0;
  int ok=1; u32 *px=mask?0:malloc(256*256*4); if (!mask && !px) return 0;
  for (int i=0;ok && i<p->cols*p->rows;i++) {
    int x=(i%p->cols)*256,y=(i/p->cols)*256, w=MIN(256,p->w-x),h=MIN(256,p->h-y); x+=X,y+=Y;
    Rd rec={0};
    if (q) {
      int size=rd32b(&r); if (size<104) { ok=0; break; }
      const u8 *bytes=rdn(&r,size-4); if (!bytes) { ok=0; break; }
      rec=(Rd){bytes,size-4,42}; if ((int)rd32b(&rec)!=i) { ok=0; break; }
    }
    R box=isect(CANVAS,(R){x,y,x+w,y+h}); if (empty(box)) continue;
    u8 *s=0;
    if (q) {
      int raw=rd32b(&rec); rdn(&rec,8);
      if (rd32b(&rec)) {
        u32 pack=rd32b(&rec); int n=rd32(&rec),z=0; const u8 *d=rdn(&rec,n);
        if (!d || pack-4!=(u32)n || raw<65536 || raw>5*65536 || !(s=z_inflate(d,n,0,&z,raw)) || z!=(p->planes+1)*65536) { free(s); ok=0; break; }
      }
    }
    if (!s && (mask || !bg)) continue;
    if (mask) {
      for (int j=box.y0;j<box.y1;j++) memcpy(l->mask+j*D.w+box.x0,s+(j-y)*256+box.x0-x,box.x1-box.x0);
    } else {
      FR(j,h) FR(k,w) {
        int pos=j*256+k; u32 v=bg;
        if (s && p->planes==4) { const u8 *b=s+65536+pos*4; v=RGBA(b[2],b[1],b[0],s[pos]); }
        else if (s) v=(s[pos+65536]*0x10101u)|((u32)s[pos]<<24);
        px[j*w+k]=v;
      }
      cel_blit(l->k->c,&(Img){px,w,h},x,y);
    }
    free(s); if (j_full()) ok=0;
  }
  return free(px),ok;
}
static void st_fill(Layer *l,u32 color) {
  Shape s={.kind=S_PATH,.closed=1,.fill=f_solid(color),.m=ID,.alpha=1};
  FR(i,4) f_node(&s,(Node){i==1||i==2?D.w:0,i>=2?D.h:0,0,0,0,0,1,!i});
  l->kind=L_VECTOR,f_put(l->k->c,0,s),vec_cache(l->k->c);
}
static void st_edge(Layer *l,u32 color,float size) {
  Cel *c=l->k->c; R b=r_bounds(c); if (empty(b)) return;
  int pad=(int)ceilf(size)+2; b=isect(RR(b,pad),CANVAS);
  int w=b.x1-b.x0,h=b.y1-b.y0,n=w*h;
  if (n>MEM_MAX/24) return;
  float *z=malloc(n*sizeof(float)); if (!z) return;
  u32 *a=r_flat(c,b);
  FR(i,n) z[i]=(a[i]>>24)?.5f-(a[i]>>24)/255.f:size+2;
  FR(pass,2) {
    int f=pass?-1:1;
    FR(i,n) {
      int x=i%w,j=pass?n-1-i:i;
      float v=z[j];
      if (x) v=MIN(v,z[j-f]+1);
      if (i>=w) {
        v=MIN(v,z[j-f*w]+1);
        if (x) v=MIN(v,z[j-f*(w+1)]+1.41421356f);
        if (x<w-1) v=MIN(v,z[j-f*(w-1)]+1.41421356f);
      }
      z[j]=v;
    }
  }
  FR(i,n) if (z[i]<size+1) a[i]=over(scale8(color,c_byte(.5f+(size-z[i])*.5f)),a[i]);
  cel_free(c),l->k->c=cel_new(),r_stamp(l->k->c,&(Surf){a,w,h},b.x0,b.y0,255,0,0),free(a),free(z);
}
static int st_cpath(Cel *o,Rd r,StLayer *l) {
  while (r.i<r.n) {
    int at=r.i,n=rd32b(&r); if (n!=88 || rd32b(&r)!=72 || rd32b(&r)!=88 || rd32b(&r)!=88) return 0;
    int m=rd32b(&r),flag=rd32b(&r);
    if (m<2 || m>65535 || o->ns>8192 || n>r.n-at || m>(r.n-at-n)/88) return 0;
    r.i=at+40; const u8 *color=rdn(&r,24); if (!color) return 0;
    float alpha=c_unit(c_num(rdf64b(&r))); rd32b(&r);
    float size=c_num(rdf64b(&r));
    if (size<=0 || size>4096 || !alpha) return 0;
    Shape s={.kind=S_PATH,.closed=!!(flag&16),.line=f_solid(st_rgb(color)),.width=size,.m=ID,.alpha=alpha};
    r.i=at+n;
    FR(j,m) {
      int k=r.i; double x=rdf64b(&r),y=rdf64b(&r);
      if (!(x>=-1e6 && x<=1e6 && y>=-1e6 && y<=1e6)) return free(s.n),0;
      r.i=k+36; float pressure=c_float(rd32b(&r));r.i=k+88;
      f_node(&s,(Node){x+l->dx,y+l->dy,0,0,0,0,pressure>0?MIN(pressure,1):1,!j});
    }
    if ((flag&128) && m>2) {
      FR(j,m) {
        Node *t=s.n+j,*u=j?t-1:s.closed?s.n+m-1:t,*v=j+1<m?t+1:s.closed?s.n:t;
        t->ox=(v->x-u->x)*.25f,t->oy=(v->y-u->y)*.25f,t->ix=-t->ox,t->iy=-t->oy;
      }
    }
    f_put(o,o->ns,s);
  }
  return o->ns>0;
}
static void st_glyphs(StClip *c,Shape *s,Cel *src,float wide,float pitch) {
  if (s->nn || !src || !src->t) return;
  float em=s->size,z=CL(2.5f*hypotf(s->m.c,s->m.d),.05f,8.f),lo=.375f*em+pitch*.5f;
  int w=ceilf((wide+.5f*em)*z),h=ceilf(pitch*z);
  if (w<2 || h<2 || w>32768 || h>32768 || w*h>1<<21 || w*h+c->work>1<<24 || f_scale(s->m)<.01f) return;
  c->work+=w*h;
  Surf t=r_surf(w,h);
  if (!t.p) return;
  M m=mul((M){z,0,0,z,.25f*em*z,lo*z},inv(s->m));
  cel_draw(src,m,1,&t);
  u32 ink=0; double sum=0,sq=0;
  FR(i,w*h) { int a=t.p[i]>>24; sum+=a,sq+=a*a; if (t.p[i]>ink) ink=t.p[i]; }
  if (ink>>24>32) {
    int iso=CL((int)(sq/sum)-31,48,117),n=0; FR(i,w*h) n+=(int)(t.p[i]>>24)>iso;
    f_trace(&t,iso,(V){-.25f,-lo/em},1/(z*em),.1f/em,s);
    if (s->nn && n) s->alpha=MIN(1,sum/(235*n)),s->fill=f_solid(unpremul(ink)|0xff000000);
  }
  free(t.p);
}
static int st_ctext(StClip *c,Cel *o,Cel *src,Rd str,Rd a,const StLayer *l) {
  if (!str.p || !a.p || str.n<=0 || str.n>=8192 || o->ns>4096) return 0;
  Shape base={.kind=S_TEXT,.alpha=1,.size=12,.fill=f_solid(HX(0)),.m=ID};
  float pos[4]={0},p[8]={0};
  while (a.n-a.i>=8) {
    int id=rd32(&a),n=rd32(&a); Rd val={rdn(&a,n),n}; if (!val.p) return 0;
    if (id==31) {
      char name[72]; c_copy(name,72,(const char *)val.p,n);
      FR(j,font_count) if (!strcmp(name,font_names[j])) { base.font=font_id(j); break; }
    } else if (id==32) { float size=rd32(&val)*.01f; base.size=CL(size,1,4096); }
    else if (id==34 && n>=12) base.fill=f_solid(st_rgb(val.p+1));
    else if (id==42 && n==16) FR(j,4) pos[j]=(int)rd32(&val);
    else if (id==64 && n==32) FR(j,8) p[j]=(int)rd32(&val)*.01f;
  }
  V u={p[2]-p[0],p[3]-p[1]},v={p[6]-p[0],p[7]-p[1]};
  float w=hypotf(u.x,u.y),h=hypotf(v.x,v.y),x=l->dx+(pos[0]+pos[2])*.5f,y=l->dy+(pos[1]+pos[3])*.5f;
  if (!w || !h) w=pos[2]-pos[0],h=pos[3]-pos[1],u=(V){w},v=(V){0,h};
  if (w<=0 || h<=0 || w>65536 || h>65536 || fabsf(x)>1e6f || fabsf(y)>1e6f) return 0;
  int at=o->ns,rows=0;
  float wide=0;
  while (str.i<str.n) {
    int start=str.i;
    while (str.i<str.n && str.p[str.i]!='\n' && str.p[str.i]!='\r' && str.p[str.i]) str.i++;
    int n=str.i-start; if (n>T_MAX || rows>=256) return 0;
    if (n) {
      Shape s=base; s.text=t_copy((const char *)str.p+start,n);
      t_layout(&s,ID,T_MAX,&wide,0),s.m.f=rows,f_put(o,o->ns,s);
    }
    rows++;
    if (str.i>=str.n || !str.p[str.i]) break;
    if (str.p[str.i++]=='\r' && str.i<str.n && str.p[str.i]=='\n') str.i++;
  }
  if (wide<.1f || o->ns==at) return 0;
  float pitch=rows>1?CL((h-base.size)/(rows-1),base.size*.65f,base.size*4):base.size;
  float sy=base.size+pitch*(rows-1);
  for (int i=at;i<o->ns;i++) {
    Shape *s=o->s+i; float k=(base.size*.75f+pitch*s->m.f)/sy-.5f;
    s->m=(M){u.x/wide,u.y/wide,v.x/sy,v.y/sy,x-u.x*.5f+v.x*k,y-u.y*.5f+v.y*k};
    t_bake(s),st_glyphs(c,s,src,wide,rows>1?pitch:base.size*1.4f);
    if (l->edge) {
      if (!s->nn || f_scale(s->m)<.01f) return 0;
      s->line=f_solid(l->edge),s->width=(l->border*2.16f+.72f)/f_scale(s->m);
    }
  }
  return 1;
}
static Rd st_part(Rd *r) {
  int n=rd32(r); const u8 *v=rdn(r,n);
  return (Rd){v,v?n:0};
}
static int st_objects(StClip *c,Layer *l,StLayer *p) {
  Cel o={0}; int ok=0;
  if (p->path) {
    StPath *a=st_index(c->paths,sizeof *a,p->path);
    StChunk *b=a && c->chunks.n?bsearch(&(StChunk){a->key},c->chunks.p,c->chunks.n/sizeof(StChunk),sizeof(StChunk),st_chunkcmp):0;
    if (b) ok=st_cpath(&o,b->data,p);
  } else if (p->len && c->text.cap>0) {
    Rd r={c->text.p+p->at,p->len},str=st_part(&r),a=st_part(&r),ss=st_part(&r),aa=st_part(&r);
    ok=!r.err && st_ctext(c,&o,l->k->c,str,a,p);
    while (ok && ss.i<ss.n && aa.i<aa.n) ok=st_ctext(c,&o,l->k->c,st_part(&ss),st_part(&aa),p);
    if (ss.err || aa.err || ss.i<ss.n || aa.i<aa.n) ok=0;
  }
  if (!ok) { FR(i,o.ns) shape_free(o.s+i); free(o.s); return 0; }
  Cel *g=l->k->c; g->s=o.s,g->ns=o.ns,l->kind=L_VECTOR,c->objects+=o.ns,vec_cache(g);
  return 1;
}
static const u8 cl_modes[]={B_NORMAL,B_DARKEN,B_MULTIPLY,B_BURN,B_SHADE,B_SUB,B_DARKER,B_LIGHTEN,B_SCREEN,B_DODGE,B_DODGE,B_LUMI,B_LUMI,B_LIGHTER,B_OVERLAY,B_SOFT,B_HARD,B_VIVID,B_LUMISHADE,B_PIN,B_HMIX,B_DIFF,B_EXCLUDE,B_HUE,B_SAT,B_COLOR,B_LIGHT,[30]=B_PASS,[36]=B_DIVIDE};
static int st_clayers(StClip *c,int id,int depth) {
  while (id) {
    StLayer *p=st_index(c->layers,sizeof *p,id); if (!p || p->used || depth>60 || j_full()) return 0;
    p->used=1; int group=p->folder&1;
    if (group && !st_clayers(c,p->child,depth+1)) return 0;
    Layer *l=j_lay(group?L_FOLDER:L_RASTER,*p->name?p->name:group?"Group":"Layer",depth,(u32)p->mode<LEN(cl_modes)?cl_modes[p->mode]:0,(CL(p->op,0,256)*255+128)/256,p->vis&1);
    if (p->id==c->current) c->chosen=CS.nl;
    l->lock=p->lock&1,l->alock=!!(p->lock&16),l->clip=!!p->clip,l->open=!(p->folder&16);
    if (!group) {
      int have=!p->solid && st_plane(c,l,p->mip,p->x,p->y,0,p->kind==1584?p->paper:0);
      if (p->solid) st_fill(l,p->solid);
      else if (!as_image() && ((p->path && !p->edge) || p->len) && st_objects(c,l,p)) {}
      else if (!have) c->missing++;
      else if (p->edge) st_edge(l,p->edge,p->border*1.08f+.36f);
    }
    if (p->mask) {
      l->mhide=!(p->vis&2); if (!st_plane(c,l,p->mask,p->maskx,p->masky,1,0)) c->missing++;
    }
    id=p->next;
  }
  return 1;
}
static int st_roomref(void) { return !as_image() && !j_full() && CS.nl<9999 && D.w*D.h<=MEM_MAX/32 && r_ntile+TW*TH<MEM_MAX/(int)sizeof(Tile); }
static void st_reference(Img m) {
  Layer *l=j_lay(L_RASTER,"Original preview",0,0,255,0);
  cel_blit(l->k->c,&m,0,0),l->lock=1;
}
static int st_clip(const char *name,const u8 *d,int n) {
  (void)name; if (n<64 || memcmp(d,"CSFCHUNK",8)) return 0;
  StClip c={0}; Rd r={d,n,24},db={0};
  while (r.n-r.i>=16) {
    const u8 *t=rdn(&r,8); if (!t || memcmp(t,"CHNK",4) || rd32b(&r)) break;
    int size=rd32b(&r); const u8 *v=rdn(&r,size); if (!v) break;
    if (!memcmp(t+4,"SQLi",4)) { db=(Rd){v,size}; break; }
    if (size>=56 && !memcmp(t+4,"Exta",4) && k_be(v,8)==40 && k_be(v+48,8)<=(u64)size-56) put(&c.chunks,&(StChunk){v+8,{v+56,size-56}},sizeof(StChunk));
  }
  StTable t[]={{0},{"Canvas","CanvasWidth CanvasHeight CanvasRootFolder CanvasCurrentLayer"},
    {"Layer","MainId LayerName LayerNextIndex LayerFirstChildIndex LayerType LayerFolder LayerOffsetX LayerOffsetY LayerMaskOffsetX LayerMaskOffsetY LayerRenderMipmap LayerLayerMaskMipmap LayerLock LayerClip LayerOpacity LayerVisibility LayerComposite LayerRenderOffscrOffsetX LayerRenderOffscrOffsetY DrawToRenderOffscreenType LayerMaskOffscrOffsetX LayerMaskOffscrOffsetY DrawColorEnable DrawColorMainRed DrawColorMainGreen DrawColorMainBlue GradationFillInfo LayerEffectAttached LayerEffectInfo VectorNormalStrokeIndex TextLayerString TextLayerAttributes TextLayerStringArray TextLayerAttributesArray"},
    {"Mipmap","MainId BaseMipmapInfo"},{"MipmapInfo","MainId Offscreen"},{"Offscreen","MainId Attribute BlockData"},{"CanvasPreview","ImageData"},{"VectorObjectList","MainId VectorData"},{0}};
  int ok=db.n && st_db(db.p,db.n,t,&c,st_cb) && z_dim(c.w,c.h);
  if (ok) {
    if (c.chunks.n) qsort(c.chunks.p,c.chunks.n/sizeof(StChunk),sizeof(StChunk),st_chunkcmp);
    Buf b[]={c.layers,c.mips,c.info,c.planes,c.paths}; const int sz[]={sizeof(StLayer),sizeof(StLink),sizeof(StLink),sizeof(StPlane),sizeof(StPath)};
    FR(i,5) if (b[i].n) qsort(b[i].p,b[i].n/sz[i],sz[i],st_cmp);
    StLayer *root=st_index(c.layers,sizeof *root,c.root);
    doc_begin(c.w,c.h);
    ok=root && st_clayers(&c,root->child,0);
    int original=0;
    if (ok && (c.missing || c.objects) && c.preview.n>24 && st_roomref()) {
      Rd f={c.preview.p,c.preview.n,16}; Img m={0};
      if (rd32b(&f)==(u32)c.w && rd32b(&f)==(u32)c.h && png_read(c.preview.p,c.preview.n,&m)) {
        st_reference(m),free(m.p),original=1;
      }
    }
    ok=j_finish(ok,0,c.chosen);
    if (ok && (c.missing || c.objects)) {
      toast(c.missing?(original?"Unavailable layers. See Original preview":"Some layers were unavailable in this file"):original?"Fonts and brushes may differ. See Original preview":"Editable text and strokes may look different"),j_lost=1;
    }
    if (!ok && c.preview.n) {
      Img m={0}; if (png_read(c.preview.p,c.preview.n,&m)) { if (m.w==c.w && m.h==c.h) ok=j_flat(&m); else free(m.p); }
    }
  }
  free(c.layers.p),free(c.mips.p),free(c.info.p),free(c.planes.p),free(c.chunks.p),free(c.preview.p),free(c.text.p),free(c.paths.p);
  return ok;
}
typedef struct { const u8 *p; int n,cache,old,lost; u32 links[1024]; } StFs;
static u32 st_word(const u8 *p) { u32 x; memcpy(&x,p,4); return x; }
static u32 st_sai_mix(u32 v) {
  static const u32 mix[256]={
    0x9913d29e,0x83f58d3d,0xd0be1526,0x86442eb7,0x7ec69bfb,0x89d75f64,0xfb51b239,0xff097c56,
    0xa206ef1e,0x973d668d,0xc383770d,0x1cb4cceb,0x36f7108b,0x40336bcd,0x84d123bd,0xafef5df3,
    0x90326747,0xcbffa8dd,0x25b94703,0xd7c5a4ba,0xe40a17a0,0xeadae6f2,0x6b738250,0x76ecf24a,
    0x6f2746cc,0x9bf95e24,0x1eca68c5,0xe71c5929,0x7817e56c,0x2f99c471,0x395a32b9,0x61438343,
    0x5e3e4f88,0x80a9332c,0x1879c69f,0x7a03d354,0x12e89720,0xf980448e,0x03643576,0x963c1d7b,
    0xbbed01d6,0xc512a6b1,0x51cb492b,0x44badec9,0xb2d54bc1,0x4e7c2893,0x1531c9a3,0x43a32ca5,
    0x55b25a87,0x70d9fa79,0xef5b4ae3,0x8ae7f495,0x923a8505,0x1d92650c,0xc94a9a5c,0x27d4bb14,
    0x1372a9f7,0x0c19a7fe,0x64fa1a53,0xf1a2eb6d,0x9feb910f,0x4ce10c4e,0x20825601,0x7dfc98c4,
    0xa046c808,0x8e90e7be,0x601de357,0xf360f37c,0x00cd6f77,0xcc6ab9d4,0x24cc4e78,0xab1e0bfc,
    0x6a8bc585,0xfd70abf0,0xd4a75261,0x1abf5834,0x45dcfe17,0x5f67e136,0x948fd915,0x65ad9ef5,
    0x81ab20e9,0xd36eaf42,0x0f7f45c7,0x1bae72d9,0xbe116ac6,0xdf58b4d5,0x3f0b960e,0xc2613f98,
    0xb065f8b0,0x6259f975,0xc49aee84,0x29718963,0x0b6d991d,0x09cf7a37,0x692a6df8,0x67b68b02,
    0x2e10dbc2,0x6c34e93c,0xa84b50a1,0xac6fc0bb,0x5ca6184c,0x34e46183,0x42b379a9,0x79883ab6,
    0x08750921,0x35af2b19,0xf7aa886a,0x49f281d3,0xa1768059,0x14568cfd,0x8b3625f6,0x3e1b2d9d,
    0xf60e14ce,0x1157270a,0xdb5c7eb3,0x738a0afa,0x19c248e5,0x590cbd62,0x7b37c312,0xfc00b148,
    0xd808cf07,0xd6bd1c82,0xbd50f1d8,0x91dea3b8,0xfa86b340,0xf5df2a80,0x9a7bea6e,0x1720b8f1,
    0xed94a56b,0xbf02be28,0x0d419fa8,0x073b4dbc,0x829e3144,0x029f43e1,0x71e6d51f,0xa9381f09,
    0x583075e0,0xe398d789,0xf0e31106,0x75073eb5,0x5704863e,0x6ef1043b,0xbc407f33,0x8dbcfb25,
    0x886c8f22,0x5af4dd7a,0x2ceaca35,0x8fc969dc,0x9db8d6b4,0xc65edc2f,0xe60f9316,0x0a84519a,
    0x3a294011,0xdcf3063f,0x41621623,0x228cb75b,0x28e9d166,0xae631b7f,0x06d8c267,0xda693c94,
    0x54a5e860,0x7c2170f4,0xf2e294cb,0x5b77a0f9,0xb91522a6,0xec549500,0x10dd78a7,0x3823e458,
    0x77d3635a,0x018e3069,0xe039d055,0xd5c341bf,0x9c2400ea,0x85c0a1d1,0x66059c86,0x0416ff1a,
    0xe27e05c8,0xb19c4c2d,0xfe4df58f,0xd2f0ce2a,0x32e013c0,0xeed637d7,0xe9fec1e8,0xa4890dca,
    0xf4180313,0x7291738c,0xe1b053a2,0x9801267e,0x2da15bdb,0xadc4da4f,0xcf95d474,0xc0265781,
    0x1f226ced,0xa7472952,0x3c5f0273,0xc152ba68,0xdd66f09b,0x93c7edcf,0x4f147404,0x3193425d,
    0x26b5768a,0x0e683b2e,0x952fdf30,0x2a6bae46,0xa3559270,0xb781d897,0xeb4ecb51,0xde49394d,
    0x483f629c,0x2153845e,0xb40d64e2,0x47db0ed0,0x302d8e4b,0x4bf8125f,0x2bd2b0ac,0x3dc836ec,
    0xc7871965,0xb64c5cde,0x9ea8bc27,0xd1853490,0x3b42ec6f,0x63a4fd91,0xaa289d18,0x4d2b1e49,
    0xb8a060ad,0xb5f6c799,0x6d1f7d1c,0xba8daae6,0xe51a0fc3,0xd94890e7,0x167df6d2,0x879bcd41,
    0x5096ac1b,0x05acb5da,0x375d24ee,0x7f2eb6aa,0xa535f738,0xcad0ad10,0xf8456e3a,0x23fd5492,
    0xb3745532,0x53c1a272,0x469dfcdf,0xe897bf7d,0xa6bbe2ae,0x68ce38af,0x5d783d0b,0x524f21e4,
    0x4a257b31,0xce7a07b2,0x562ce045,0x33b708a4,0x8cee8aef,0xc8fb71ff,0x74e52fab,0xcdb18796,
  };
  return v^(mix[v>>24]+mix[CH(v,2)]+mix[CH(v,1)]+mix[v&255]);
}
static u32 st_sai_page(const u8 *p,u32 *a,u32 v,int index) {
  u32 sum=0;
  FR(i,1024) {
    u32 m=st_sai_mix(v);
    v=st_word(p+i*4);
    if (index) m^=v,a[i]=(m<<16)|(m>>16);
    else a[i]=v-m,sum=((sum<<1)|(sum>>31))^a[i];
  }
  return sum|1;
}
static int st_file(StFs *f,const u8 *e,Buf *out) {
  if (!e) return 0;
  u32 i=st_word(e+40), size=st_word(e+44);
  out->n=0;
  if (size>f->n*4096u || size>MEM_MAX/2 || !z_room(out,(size+4095)&~4095u)) return 0;
  while ((u32)out->n<size) {
    if (!(i&511) || i>=(u32)f->n) return 0;
    int start=i&~511;
    if (start!=f->cache) {
      const u8 *a=f->p+4096*start; f->cache=start;
      if (f->old && (start&4095)) memcpy(f->links,a,4096);
      else st_sai_page(a,f->links,start,1);
    }
    int k=2*(i&511); u32 check=f->links[k];
    if (!check || st_sai_page(f->p+i*4096,(u32 *)(out->p+out->n),check,0)!=check) return 0;
    i=f->links[k+1],out->n+=4096;
  }
  return out->n=size,1;
}
static const u8 *st_find(Buf dir,const char *key) {
  FR(i,dir.n/64) {
    const u8 *p=dir.p+i*64;
    if ((p[3]&128) && !strncmp((const char *)p+4,key,32)) return p;
  }
  return 0;
}
static int st_raster(Rd r,Layer *l,int mask,int binary) {
  int X=st_word(r.p+8),Y=st_word(r.p+12),w=st_word(r.p+16),h=st_word(r.p+20);
  if (X< -65536 || X>65536 || Y< -65536 || Y>65536 || (u32)w>65536 || (u32)h>65536 || ((w|h)&31)) return 0;
  int n=(w>>5)*(h>>5);
  const u8 *tiles=rdn(&r,n); if (!tiles) return 0;
  FR(i,n) if (tiles[i]) {
    int x=X-8+(i%(w>>5))*32,y=Y-8+(i/(w>>5))*32;
    u8 a[4][1024]; int visible=x<D.w && y<D.h && x> -32 && y> -32;
    FR(c,mask?2:8) {
      int len=rd16(&r); const u8 *b=rdn(&r,len);
      if (!b || (visible && c<4 && !p_unpack(b,len,a[c],1024))) return 0;
    }
    if (!visible) continue;
    if (mask) {
      FR(k,1024) {
        int u=x+k%32,v=y+k/32,c=a[1][k]*256+a[0][k];
        if ((u32)u<D.w && (u32)v<D.h) l->mask[v*D.w+u]=MIN(255,(c*255+8192)>>14);
      }
    } else {
      u32 p[1024];
      FR(k,1024) {
        int t=a[3][k]; p[k]=RGBA(MIN(t,a[2][k]),MIN(t,a[1][k]),MIN(t,a[0][k]),t);
        if (binary) p[k]=t?0xff000000:0;
      }
      r_stamp(l->k->c,&(Surf){p,32,32},x,y,255,0,0);
      if (j_full()) return 0;
    }
  }
  return 1;
}
static int st_linework(Rd r,Cel *c) {
  int count=0;
  while (rd32(&r)) {
    int type=rd32(&r),n=rd32(&r);
    const u8 *p=rdn(&r,30);
    if (!p || type!=16 || n<1 || n>1000000 || (count+=n)>2000000 || r.n-r.i<16*n || c->ns>=65535) return 0;
    float w=st_word(p+4)/65536.f;
    u32 col=RGBA(p[23],p[21],p[19],p[25]);
    if (!(c->ns&31)) c->s=realloc(c->s,(c->ns+32)*sizeof(Shape));
    Shape *s=c->s+c->ns++;
    *s=(Shape){.n=calloc(n,sizeof(Node)),.nn=n,.line=f_solid(col),.width=CL(w,.125f,4096),.m=ID,.alpha=1};
    FR(j,n) {
      int x=rd32(&r),y=rd32(&r),pressure=rd16(&r),flags=rd16(&r);
      rd32(&r);
      s->n[j]=(Node){x/65536.f-8,y/65536.f-8,.w=MAX(.001f,pressure/65535.f),.brk=flags&1};
    }
    FR(j,n) {
      Node *v=s->n+j; int corner=v->brk; v->brk=0;
      if (corner || !j || j==n-1) continue;
      v->ox=(v[1].x-v[-1].x)/6,v->oy=(v[1].y-v[-1].y)/6,v->ix=-v->ox,v->iy=-v->oy;
    }
  }
  return !r.err;
}
static int st_open1(StFs *f,Buf dir,Buf tbl,Buf *file,int *ids,int source,int sub) {
  Rd list={tbl.p,tbl.n}; int count=rd32(&list),stack[64],depth=0;
  if (count<=0 || count>9999 || count>(tbl.n-4)/8) return 0;
  size_t masks=0;
  FR(i,count+1) {
    int id=0,type=0,parent=0,open=1,flags=3;
    char name[32]={0}; Rd r={0};
    if (i<count) {
      id=rd32(&list),type=rd16(&list),rd16(&list);
      char key[12]; snprintf(key,sizeof key,"%08x",id);
      if (!st_file(f,st_find(dir,key),file) || file->n<41 || j_full()) return 0;
      r=(Rd){file->p,file->n,37};
      if ((u32)type!=st_word(r.p) || (u32)id!=st_word(r.p+4)) return 0;
      for (;;) {
        const u8 *tag=rdn(&r,4); if (!tag) return 0;
        if (!st_word(tag)) break;
        int len=rd32(&r); const u8 *p=rdn(&r,len); if (!p) return 0;
        if (!memcmp(tag,"eman",4)) {
          int k=0;
          for (int j=0;j<len && k<29 && p[j];j++) {
            if (p[j]>=128) name[k++]=192|(p[j]>>6),name[k++]=128|(p[j]&63);
            else name[k++]=MAX(32,p[j]);
          }
        }
        if (len>=4 && !memcmp(tag,sub?"dilp":"difp",4)) parent=st_word(p);
        if (len>=4 && !memcmp(tag,"lfml",4)) flags=st_word(p);
        if (len && !memcmp(tag,"npof",4)) open=!!*p;
        if (len && (!memcmp(tag,"nxet",4) || (!memcmp(tag,"ffep",4) && *p))) f->lost=1;
      }
    }
    if (sub) {
      if (type!=6 || !parent) continue;
      FR(j,CS.nl) if (ids[j]==parent && !CS.l[j].mask) {
        if ((masks+=(size_t)D.w*D.h)>MEM_MAX/2) return 0;
        Layer *l=CS.l+j; l->mask=r_mask(0),memset(l->mask,255,D.w*D.h),l->mhide=!(flags&1);
        if (!st_raster(r,l,1,0)) return 0;
        break;
      }
      continue;
    }
    while (depth && ids[stack[depth-1]]!=parent) {
      int a=stack[--depth],b=CS.nl-1,k=ids[a]; Layer l=CS.l[a];
      memmove(CS.l+a,CS.l+a+1,(b-a)*sizeof l),CS.l[b]=l;
      memmove(ids+a,ids+a+1,(b-a)*sizeof *ids),ids[b]=k;
    }
    if (i==count) break;
    if (type!=3 && type!=8 && type!=5) { f->lost=1; continue; }
    u32 tag=__builtin_bswap32(st_word(r.p+33)); int mode=p_mode((const u8 *)&tag);
    if (!memcmp(&tag,"add ",4)) mode=B_LUMI;
    if (!memcmp(&tag,"sub ",4)) mode=B_SHADE;
    if (!memcmp(&tag,"adsb",4)) mode=B_LUMISHADE;
    ids[CS.nl]=id;
    Layer *l=j_lay(type==8?L_FOLDER:type==5?L_VECTOR:L_RASTER,*name?name:type==8?"Group":"Layer",depth,mode,(r.p[28]*255+50)/100,r.p[29]);
    l->alock=!!r.p[30],l->clip=!!r.p[31],l->open=open,l->src=source==id,l->lock=id==1 && !strcmp(name,"Paper");
    if (type==8) {
      if (depth>=64) return 0;
      stack[depth++]=CS.nl-1;
    } else if (type==5) { if (!st_linework(r,l->k->c)) return 0; vec_cache(l->k->c); }
    else if (!st_raster(r,l,0,!memcmp(&tag,"cbin",4))) return 0;
  }
  return 1;
}
static int st_sai(const char *name,const u8 *d,int n) {
  if (!i_ext("sai",name) || n<12288 || (n&4095)) return 0;
  StFs f={d,n/4096,-1}; u32 page[1024];
  st_sai_page(d,f.links,0,1),f.cache=0;
  if (!f.links[2] || st_sai_page(d+4096,page,f.links[2],0)!=f.links[2] || memcmp(page+2,"VFS-000",7)) return 0;
  f.old=((u8 *)page)[15]=='0';
  Buf root={0},file={0},dir={0},tbl={0}; int ok=0,chosen=0,src=0,*ids=0;
  if (st_file(&f,(u8 *)page+64,&root) && st_file(&f,st_find(root,"canvas"),&file) && file.n>=12) {
    Rd r={file.p,file.n,4}; int w=rd32(&r),h=rd32(&r);
    while (r.n-r.i>=8) {
      const u8 *tag=rdn(&r,4); int len=rd32(&r); const u8 *p=rdn(&r,len); if (!p || len<4) break;
      if (!memcmp(tag,"ryal",4)) chosen=st_word(p);
      if (!memcmp(tag,"crsw",4)) src=st_word(p);
    }
    if (z_dim(w,h) && st_file(&f,st_find(root,"layers"),&dir) && st_file(&f,st_find(root,"laytbl"),&tbl)) {
      ids=calloc(10000,sizeof *ids),doc_begin(w,h);
      ok=st_open1(&f,dir,tbl,&file,ids,src,0);
      if (ok && st_find(root,"subtbl")) ok=st_file(&f,st_find(root,"sublayers"),&dir) && st_file(&f,st_find(root,"subtbl"),&tbl) && st_open1(&f,dir,tbl,&file,ids,src,1);
      int active=0;
      if (ok && chosen) FR(i,CS.nl) if (ids[i]==chosen) active=i+1;
      ok=j_finish(ok,0,active);
      if (ok && !as_image() && f.lost) toast("Some SAI layer effects are unavailable"),j_lost=1;
    }
  }
  free(ids),free(root.p),free(file.p),free(dir.p),free(tbl.p);
  return ok;
}
typedef struct { Buf *out,root,dir[2],table[2],file; int source,loss; } StWriter;
static void st_set(Buf *b,int pos,u32 v) { if (b->cap>=0 && pos>=0 && pos<=b->n-4) memcpy(b->p+pos,&v,4); }
static void st_len(Buf *b,int pos) { if (b->cap>=0) { int v=b->n-pos-2; b->p[pos]=v,b->p[pos+1]=v>>8; } }
static int st_next(int j) { return j+1+((j&511)==511); }
static int st_write(Buf *out,Buf *dir,const char *name,int folder,Buf *b) {
  if (b->cap<0 || dir->cap<0 || out->cap<0) return 0;
  int first=st_next(out->n/4096-1);
  put32(dir,0x80000000),put(dir,name,strlen(name)),put(dir,0,34-strlen(name)),put16(dir,folder?16:128);
  put32(dir,first),put32(dir,b->n),put(dir,0,16);
  for (int i=0;i<b->n;i+=4096) {
    if (out->cap<0) return 0;
    if (!(out->n&(512*4096-1))) put(out,0,4096);
    int j=out->n/4096,k=MIN(4096,b->n-i);
    if (i+k<b->n) st_set(out,(j&~511)*4096+(j&511)*8+4,st_next(j));
    put(out,b->p+i,k),put(out,0,4096-k);
  }
  b->n=0;
  return dir->cap>=0 && out->cap>=0;
}
static u32 st_sum(const u32 *p,int from) {
  u32 c=0;
  for (int i=from;i<1024;i++) c=((c<<1)|(c>>31))^p[i];
  return c|1;
}
static int st_finish(Buf *b,Buf root) {
  if (b->cap<0 || b->n<12288 || root.cap<0 || root.n>4096) return 0;
  int n=b->n/4096,t=(n+511)/512;
  u32 *a=(u32 *)b->p,*h=a+1024;
  h[0]=crc(root.p,root.n),h[1]=crc(b->p+12288,b->n-12288),memcpy(h+2,"VFS-0001",8);
  h[4]=st_next(n-1),h[5]=t*512,h[6]=n-1-t,h[26]=2,h[27]=root.n;
  memcpy(a+2048,root.p,root.n);
  for (int i=0;i<n;i+=512) {
    u32 *table=a+i*1024;
    table[1]=4096;
    for (int j=1;j<512;j++) {
      int at=i+j;
      if (at>=n) { table[2*j+1]=st_next(at); continue; }
      u32 *p=a+at*1024,v=st_sum(p,0); table[2*j]=v;
      if (at==1) table[2*j+1]=2;
      FR(k,1024) p[k]=v=p[k]+st_sai_mix(v);
    }
    table[0]=st_sum(table,1);
    u32 v=i;
    FR(k,1024) table[k]=v=st_sai_mix(v)^((table[k]<<16)|(table[k]>>16));
  }
  return 1;
}
static int st_pixels(int id,int x,int y,Img m,int ox,int oy,int mask,u32 *p) {
  int any=0;
  FR(j,32) FR(i,32) {
    int u=x+i,v=y+j; u32 a=0;
    if (mask) { if ((u32)u<D.w && (u32)v<D.h) a=CS.l[id].mask[v*D.w+u]; }
    else if ((u32)(u-ox)<m.w && (u32)(v-oy)<m.h) a=premul(m.p[(v-oy)*m.w+u-ox]);
    p[j*32+i]=a,any|=a;
  }
  return any;
}
static int st_plane1(Buf *b,int id,int cols,int rows,int mask) {
  int ox=0,oy=0,start=b->n; Img m=mask?(Img){0}:j_paint(id,D.f,&ox,&oy,1);
  if (!mask && !m.p) return 0;
  put(b,0,cols*rows);
  int first=mask?0:(oy+8)/32,last=mask?rows:(oy+8+m.h+31)/32;
  for (int y=first;y<last && b->cap>=0;y++) for (int x=mask?0:(ox+8)/32;x<(mask?cols:(ox+8+m.w+31)/32) && b->cap>=0;x++) {
    u32 p[1024];
    if (!st_pixels(id,x*32-8,y*32-8,m,ox,oy,mask,p) && !mask) continue;
    b->p[start+y*cols+x]=1;
    FR(c,mask?2:8) {
      u8 d[1024]; int at=b->n;
      FR(j,1024) {
        if (mask) d[j]=((p[j]*16384+127)/255)>>(8*c);
        else { int a=CH(p[j],(c%4)^((c&1)?0:2)); d[j]=c<4?a:a&252; }
      }
      put16(b,0),p_pack(b,d,1024),st_len(b,at);
    }
  }
  return free(m.p),b->cap>=0;
}
static void st_attr(Buf *b,const char *tag,int len) { put(b,tag,4),put32(b,len); }
static void st_vattr(Buf *b,const char *tag,u32 value) { st_attr(b,tag,4),put32(b,value); }
static int st_ascii(Buf *b,const char *s) {
  Buf u={0}; c_u16(&u,s);
  int lost=0;
  for (int i=0;i<u.n;i+=2) {
    int v=u.p[i]*256+u.p[i+1];
    if (v>255) v='?',lost=1;
    put8(b,v);
  }
  put(b,0,256-u.n/2); free(u.p); return lost;
}
static const Cel *st_ink(const Layer *l) {
  M ident=ID;
  if (l->kind!=L_VECTOR || l->nk!=1 || l->k->f || l->k->alpha!=1 || memcmp(&l->k->m,&ident,sizeof ident)) return 0;
  const Cel *c=l->k->c;
  if (!c || !c->ns) return 0;
  FR(i,c->ns) {
    const Shape *s=c->s+i;
    if (s->kind!=S_PATH || s->nn<2 || s->closed || s->fill.kind || s->line.kind!=P_SOLID || s->alpha!=1 || memcmp(&s->m,&ident,sizeof ident) || s->blur || s->glow || s->shadow) return 0;
    FR(j,s->nn) {
      const Node *p=s->n+j;
      if ((j && p->brk) || fabsf(p->x)>32000 || fabsf(p->y)>32000) return 0;
      if (!(p->ix || p->ox || p->iy || p->oy)) continue;
      if (!j || j==s->nn-1 || p->ix!=-p->ox || p->iy!=-p->oy || fabsf(p->ox*6-p[1].x+p[-1].x)>.01f || fabsf(p->oy*6-p[1].y+p[-1].y)>.01f) return 0;
    }
  }
  return c;
}
static void st_lines(Buf *b,const Cel *c) {
  FR(i,c->ns) {
    const Shape *s=c->s+i; u32 v=s->line.c[0];
    put32(b,i+1),put32(b,16),put32(b,s->nn),put32(b,3),put32(b,CL(s->width,.125f,4096)*65536);
    put32(b,256),put32(b,0),put16(b,256);
    FR(k,4) put16(b,128+256*CH(v,k&1?k:2-k));
    put32(b,0);
    FR(k,s->nn) {
      Node *a=s->n+k;
      put32(b,(int)roundf((a->x+8)*65536)),put32(b,(int)roundf((a->y+8)*65536));
      put16(b,CL(a->w,0,1)*65535+.5f),put16(b,k && k<s->nn-1 && !a->ox && !a->oy),put32(b,32768);
    }
  }
  put32(b,0);
}
static int st_one_layer(StWriter *s,int i,int parent,int mask) {
  int id=mask?CS.nl+3+i:i+2,cols=(D.w+47)/32,rows=(D.h+47)/32;
  const Layer *l=J_LAY(i); Buf *b=&s->file,*t=s->table+mask;
  const Cel *line=mask?0:st_ink(l); int kind=mask?6:l->kind==L_FOLDER?8:line?5:3;
  put32(t,id),put16(t,kind),put16(t,kind==8 || kind==5?1:rows);
  put32(b,kind),put32(b,id),put(b,0,8),put32(b,cols*32),put32(b,rows*32),put32(b,0);
  put8(b,mask?100:(l->op*100+127)/255),put8(b,mask||l->vis),put8(b,!mask&&l->alock),put8(b,!mask&&l->clip),put8(b,0);
  int m=mask?0:l->blend;
  if (m>B_LUMISHADE && m!=B_PASS) m=0,s->loss=1;
  const char *blend=m==B_LUMI?"add ":m==B_SHADE?"sub ":m==B_LUMISHADE?"adsb":p_blend[m];
  put32b(b,st_word((const u8 *)blend)),st_attr(b,"grol",8),put(b,0,8),st_attr(b,"eman",256);
  s->loss|=st_ascii(b,mask?"Mask":l->name);
  if (parent) st_vattr(b,mask?"dilp":"difp",parent);
  if (mask) st_vattr(b,"lfml",l->mhide?2:3);
  if (kind==8) st_attr(b,"npof",1),put8(b,l->open);
  st_attr(b,"pxet",3),put16(b,100),put8(b,20),st_attr(b,"ffep",3),put16(b,25600),put8(b,1);
  st_attr(b,"krmv",1),put8(b,0),put32(b,0);
  if (line) st_lines(b,line);
  else if (kind!=8 && !st_plane1(b,i,cols,rows,mask)) return 0;
  char key[9]; snprintf(key,sizeof key,"%08x",id);
  if (!st_write(s->out,s->dir+mask,key,0,b)) return 0;
  if (!mask && l->src) s->source=id;
  if (l->kind==L_VECTOR && !mask && !line) s->loss=1;
  return mask || !l->mask || st_one_layer(s,i,id,1);
}
static int st_group1(StWriter *s,int first,int end,int depth,int parent) {
  if (depth>64) return 0;
  for (int i=first;i<end;i++) {
    int j=i;
    while (j<end && J_LAY(j)->depth>depth) j++;
    if (j==end || J_LAY(j)->depth!=depth || (j!=i && J_LAY(j)->kind!=L_FOLDER)) return 0;
    if (!st_one_layer(s,j,parent,0) || (j!=i && !st_group1(s,i,j,depth+1,j+2))) return 0;
    i=j;
  }
  return 1;
}
static int st_thumb1(StWriter *s) {
  Img m=i2_flat(); if (!m.p) return 0;
  int k=16; while (k>1 && MAX(D.w,D.h)<97*k) k/=2;
  int w=MAX(1,D.w/k),h=MAX(1,D.h/k); Buf *b=&s->file;
  put32(b,w),put32(b,h),put(b,"BM32",4);
  FR(y,h) FR(x,w) {
    int sum[3]={0},n=0;
    FR(j,MIN(k,D.h)) FR(i,MIN(k,D.w)) {
      u32 c=over(~0u,premul(m.p[(y*k+j)*D.w+x*k+i])); n++;
      FR(t,3) sum[t]+=CH(c,2-t);
    }
    FR(t,3) put8(b,(sum[t]+n/2)/n);
    put8(b,255);
  }
  free(m.p);
  return st_write(s->out,&s->root,"thumbnail",0,b);
}
static int st_write1(Buf *out) {
  StWriter s={out}; Buf *b=&s.file;
  if (CS.nl-J_LO>9999) return 0;
  put(out,0,12288); FR(i,2) put32(s.table+i,0);
  int ok=st_group1(&s,J_LO,CS.nl,0,0);
  if (ok) {
    put32(b,16),put32(b,D.w),put32(b,D.h),st_attr(b,"oser",8),put32(b,72<<16),put32(b,0);
    st_vattr(b,"diyl",2*CS.nl+3),st_vattr(b,"ryal",D.lay+2);
    if (s.source) st_vattr(b,"crsw",s.source);
    put32(b,0),ok=st_write(out,&s.root,"canvas",0,b);
  }
  FR(i,2) {
    Buf *t=s.table+i,*dir=s.dir+i;
    if (ok && t->n>4) {
      st_set(t,0,(t->n-4)/8);
      ok=st_write(out,&s.root,i?"subtbl":"laytbl",0,t) && st_write(out,&s.root,i?"sublayers":"layers",1,dir);
    }
    free(t->p),free(dir->p);
  }
  ok=ok && st_thumb1(&s) && st_finish(out,s.root);
  if (ok && (s.loss || CS.nf>1)) toast("SAI saved the current frame. Some features were rasterised or approximated");
  return free(s.root.p),free(s.file.p),ok;
}
typedef struct { int id; char name[40]; } StTool;
typedef struct { Buf names,brushes; int sorted,approx; } StSut;
static void st_dynamics(const u8 *p,int n,u8 *press,float *min,float *tilt,float *jitter) {
  if (n<28) return;
  Rd r={p,n,8}; int flags=rd32b(&r);
  float a=rd32b(&r)*.01f,t=rd32b(&r)*.01f;
  rd32b(&r);
  *press=!!(flags&16),*min=*press?a:1,*tilt=flags&32?1-t:0,*jitter=flags&128?1-rd32b(&r)*.01f:0;
}
static int st_cbtool(void *ctx,int t,StFields *r) {
  StSut *s=ctx; int *v=r->v; float *x=r->value;
  if (!v[0]) return 1;
  if (t==1) {
    if (r->n[1]>0 && s->names.n<65535*(int)sizeof(StTool)) {
      StTool a={v[0]}; c_copy(a.name,sizeof a.name,(const char *)r->p[1],r->n[1]),put(&s->names,&a,sizeof a);
    }
    return 1;
  }
  if (!s->sorted && s->names.n) qsort(s->names.p,s->names.n/sizeof(StTool),sizeof(StTool),st_cmp),s->sorted=1;
  StTool *name=st_index(s->names,sizeof *name,v[0]); if (!name || !(x[1]>0)) return 1;
  Brush b=b_new(name->name,x[1],0);
  b.dens=r->p[3]?x[3]*.01f:1,b.hard=r->p[4]?x[4]*.01f:1,b.space=r->p[5]?x[5]*.01f:.1f;
  b.round=r->p[6]?x[6]*.01f:1,b.angle=-x[7]/360;
  b.follow=v[8]&64?1:v[8]&16?2:v[8]&32?3:0,b.jangle=v[8]&128?x[9]*.01f:0;
  st_dynamics(r->p[2],r->n[2],&b.psize,&b.minsize,&b.tsize,&b.jsize);
  st_dynamics(r->p[27],r->n[27],&b.pdens,&b.mindens,&b.tdens,&b.jdens);
  if (v[10]) b.scatter=.5f*x[11]/MAX(1,b.size),b.count=CL(v[12],1,16);
  if (v[13]) b.jhue=fabsf(x[14])/180,b.jsat=fabsf(x[15])*.01f,b.jval=fabsf(x[16])*.01f;
  if (v[17]) b.tool=T_BRUSH,b.blend=x[18]*.01f,b.dilute=x[19]*.01f,b.persist=x[20]*.01f;
  if (v[24]>0) b.dens*=x[24]*.01f;
  if (v[21] && r->n[26]>16) b.tex=x[21]*.01f,b.gscale=x[22]*.01f,b.grain=2,s->approx=1;
  if (v[25] && r->n[23]>16) b.tip=b_guess(name->name),s->approx=1;
  return b_push(&s->brushes,b),s->brushes.cap>=0;
}
static int st_sut(const char *name,const u8 *d,int n) {
  if (!i_ext("sut sutg",name)) return 0;
  StTable t[]={{0},{"Node","NodeVariantID NodeName"},
    {"Variant","VariantID BrushSize BrushSizeEffector BrushFlow BrushHardness BrushInterval BrushThickness BrushRotation BrushRotationEffector BrushRotationRandomScale BrushUseSpray BrushSpraySize BrushSprayDensity BrushChangePatternColor BrushHueChange BrushSaturationChange BrushValueChange BrushUseWaterColor BrushMixColor BrushMixAlpha BrushMixColorExtension TextureDensity TextureScale2 BrushPatternImageArray BrushOpacity BrushUsePatternImage TextureImage BrushFlowEffector"},{0}};
  StSut s={0}; int ok=st_db(d,n,t,&s,st_cbtool); free(s.names.p);
  if (!ok || !s.brushes.n) return free(s.brushes.p),0;
  ok=l_register(LB_BRUSH,name,&s.brushes);
  if (ok && s.approx) toast("Brush settings imported. Material tips and textures are approximated"),j_lost=1;
  return ok;
}
static float st_real(const u8 *p) { double v; memcpy(&v,p,8); return c_num(v); }
static float st_width2(const u8 *p) {
  float x=c_float(st_word(p))*c_float(st_word(p+4));
  return CL(x,.001f,8.f);
}
static void st_pressure2(Shape *s,Rd tail,const u8 *points) {
  int cursor=0,added=0,n=s->nn;
  while (tail.n-tail.i>=32 && n+added<4096) {
    u32 start=rd32(&tail); if (!start) break;
    while (cursor+1<n && st_word(points+cursor*64)!=start) cursor++;
    if (cursor+1>=n) return;
    float prev=0;
    while (rd32(&tail)) {
      const u8 *p=rdn(&tail,20); if (!p || ++added>1024) return;
      float t=st_real(p); if (t<=prev || t>=1) return;
      int i=f_split(s,cursor+added-1,(t-prev)/(1-prev));
      s->n[i].w=st_width2(p+8),prev=t;
    }
    cursor++;
  }
}
static int st_vector2(Cel *c,Rd data,int fill,size_t *total) {
  while (data.n-data.i>=8) {
    const u8 *tag=rdn(&data,4); int len=rd32(&data);
    if (!st_word(tag)) break;
    Rd r={rdn(&data,len),len,8};
    if (!r.p || len<16 || memcmp(tag,fill?"shap":"strk",4)) return 0;
    u32 color=0xff000000; float width=1,density=1;
    while (r.n-r.i>=4) {
      const u8 *key=rdn(&r,4); if (!st_word(key)) break;
      int n=rd32(&r); const u8 *p=rdn(&r,n); if (!p) return 0;
      if (!memcmp(key,fill?"fcol":"scol",4) && n>=8) {
        Rd v={p,n}; color=0;
        FR(i,4) { int x=rd16(&v); color|=(u32)((MIN(x,16384)*255+8192)>>14)<<(8*(i&1?i:2-i)); }
      } else if (!fill && !memcmp(key,"inkd",4) && n>=4) {
        float x=c_float(st_word(p)); width=CL(x,.125f,4096);
        if (n>=8) density=c_unit(c_float(st_word(p+4)));
      }
    }
    int count=rd32(&r),paths=fill?count:1;
    if (r.err || paths<1 || paths>65535 || c->ns>=65535) return 0;
    if (!(c->ns&31)) {
      Shape *a=realloc(c->s,sizeof *a*(c->ns+32)); if (!a) return 0; c->s=a;
    }
    Shape *s=c->s+c->ns++;
    *s=(Shape){.alpha=density,.width=width,.m=ID,.closed=fill};
    if (fill) s->fill=f_solid(color); else s->line=f_solid(color);
    FR(j,paths) {
      const u8 *h=rdn(&r,32); if (!h || (!fill && st_word(h)!=(u32)count)) return 0;
      float ox=st_real(h+12),oy=st_real(h+20);
      const u8 *points=r.p+r.i;
      int first=s->nn;
      while (rd32(&r)) {
        const u8 *p=rdn(&r,60);
        if (!p || s->nn>=262144 || (*total+=sizeof(Node))>MEM_MAX/2) return 0;
        if (!(s->nn&63)) {
          Node *a=realloc(s->n,sizeof *a*(s->nn+64)); if (!a) return 0; s->n=a;
        }
        float x=st_real(p),y=st_real(p+8);
        Node v={ox+x,oy+y,st_real(p+16)-x,st_real(p+24)-y,st_real(p+32)-x,st_real(p+40)-y,fill?1:st_width2(p+48),j && first==s->nn};
        if (fabsf(v.x)>1e6f || fabsf(v.y)>1e6f || fabsf(v.ix)+fabsf(v.iy)+fabsf(v.ox)+fabsf(v.oy)>2e6f) return 0;
        s->n[s->nn++]=v;
      }
      if (r.err || first==s->nn) return 0;
      if (!fill) st_pressure2(s,r,points);
    }
  }
  return !data.err;
}
static int st_dpcm(Rd *r,int16_t *v,int n,int planes) {
  int left=0; u32 bits=0;
  FR(c,planes) for (int i=0;i<n;) {
    while (left<24 && r->i<r->n) bits|=(u32)r->p[r->i++]<<left,left+=8;
    if (!(bits&255)) return 0;
    int z=__builtin_ctz(bits), op=z*2+((bits>>(z+1))&1), take=z+2;
    u32 payload=bits>>take;
    int count=1,delta=0;
    if (op==15) count=8+(payload&127),take+=7;
    else if (op) {
      int base=1<<op, mag=base-1+(payload&(base-1));
      delta=payload&base?-mag:mag,take+=op+1;
    }
    if (take>left || count>n-i) return 0;
    bits>>=take,left-=take;
    do v[planes*(i++)+c]=delta; while (--count);
  }
  r->i-=left/8;
  return 1;
}
static void st_predict(int16_t *v,const int16_t *above,int width,int planes,int max) {
  FR(c,planes) {
    int left=0,diag=0;
    FR(x,width) {
      int i=x*planes+c,up=above?above[i]:0;
      left=CL(left+up-diag,0,max)+v[i],diag=up,v[i]=CL(left,0,max);
    }
  }
}
static int st_cache(Rd r,Img m,int planes) {
  int cols=(m.w+255)/256,rows=(m.h+255)/256, count=cols*rows*4;
  if (r.n<4+count || memcmp(r.p,"dpcm",4)) return 0;
  Rd sizes={r.p+4,count}; r.i=4+count;
  FR(y,rows) {
    FR(x,cols) {
      int w=MIN(256,m.w-x*256),h=MIN(256,m.h-y*256),n=rd32(&sizes);
      Rd t={rdn(&r,n),n}; if (!t.p || rd16(&t)!=255+x*256) return 0;
      int16_t a[2][1024];
      FR(j,h) {
        int16_t *v=a[j&1]; if (!st_dpcm(&t,v,w,planes)) return 0;
        st_predict(v,j?a[1-(j&1)]:0,w,planes,255);
        u32 *row=m.p+(y*256+j)*m.w+x*256;
        FR(i,w) row[i]=RGBA(v[i*planes+2],v[i*planes+1],v[i*planes],planes==3?255:v[i*planes+3]);
      }
      if (t.i!=n) return 0;
    }
    if (rd16(&r)!=255+cols*256) return 0;
  }
  return !r.err && r.n-r.i<4;
}
typedef struct { int id; Rd r; } StSai;
static int st_blocks(Buf entries,int id,Layer *l,Rd meta,int mask) {
  int X=rd32(&meta),Y=rd32(&meta),cols=rd32(&meta),rows=rd32(&meta),planes=mask?1:4;
  if (meta.err || X< -65536 || X>65536 || Y< -65536 || Y>65536 || (u32)rows>65536 || (u32)cols>65536) return 0;
  if (!cols || !rows) return 1;
  StSai *e=st_index(entries,sizeof *e,id); if (!e) return 0;
  Rd r=e->r; if (r.n<4+rows*4 || memcmp(r.p,"dpcm",4)) return 0;
  Rd sizes={r.p+4,rows*4}; r.i=4+rows*4;
  FR(j,rows) {
    int n=rd32(&sizes),x=X,y=(Y+j)*32;
    Rd t={rdn(&r,n),n}; if (!t.p) return 0;
    while (x<X+cols) {
      int op=rd16(&t); if ((op&4095)!=255+((x&15)<<8)) return 0;
      op>>=12;
      if (!op) { x+=1+rd16(&t); continue; }
      int16_t v[4096];
      if (op==5) {
        FR(i,planes) v[i]=rd16(&t);
      } else if (op==10) {
        int len=rd16(&t); Rd b={rdn(&t,len),len};
        if (!b.p || !st_dpcm(&b,v,1024,planes) || b.i!=len) return 0;
        FR(i,32) st_predict(v+i*32*planes,i?v+(i-1)*32*planes:0,32,planes,16384);
      } else return 0;
      int u=x++*32;
      if (u<0 || u>=D.w || y<0 || y>=D.h) continue;
      u32 px[1024];
      FR(i,1024) {
        int16_t *p=v+(op==5?0:i*planes);
        if (mask) {
          if (u+i%32<D.w && y+i/32<D.h) l->mask[(y+i/32)*D.w+u+i%32]=255-((p[0]*255+8192)>>14);
        } else {
          int a=CL(p[3],0,16384);
          px[i]=RGBA((CL(p[2],0,a)*255+8192)>>14,(CL(p[1],0,a)*255+8192)>>14,(CL(p[0],0,a)*255+8192)>>14,(a*255+8192)>>14);
        }
      }
      if (!mask) r_stamp(l->k->c,&(Surf){px,32,32},u,y,255,B_NORMAL,0);
    }
    if (x!=X+cols || rd16(&t)!=0xf0ff+((x&15)<<8) || t.i!=t.n || j_full()) return 0;
  }
  return !r.err;
}
static const char st_modes[]="normmultscrnoveradd sub sbaddarklitndiffhlitslithue sat col ddgeburnexclfsubfdivlum bndgilithmixdrkclitcpass";
static int st_sailayers(Buf layers,Buf px,Buf masks,int *lost) {
  size_t total=0;
  if (px.n) qsort(px.p,px.n/sizeof(StSai),sizeof(StSai),st_cmp);
  if (masks.n) qsort(masks.p,masks.n/sizeof(StSai),sizeof(StSai),st_cmp);
  for (int i=layers.n/(int)sizeof(StSai)-1;i>=0;i--) {
    StSai e=((StSai *)layers.p)[i]; Rd b=e.r,mask={0};
    if (b.n<56 || memcmp(b.p,"layr",4) || j_full()) return 0;
    const u8 *type=b.p+16; int group=!memcmp(type,"fold",4);
    if (!memcmp(type,"symm",4)) { *lost|=1; continue; }
    int shape=!memcmp(type,"shap",4),vector=shape || !memcmp(type,"liwk",4);
    if (!group && !vector && memcmp(type,"norm",4)) { *lost|=2; continue; }
    b.i=48; u32 alpha=rd32(&b),flags=rd32(&b);
    int mode=p_mode(b.p+44); FR(k,B_N) if (!memcmp(b.p+44,st_modes+4*k,4)) mode=k;
    char name[32]={0};
    while (b.n-b.i>=8) {
      const u8 *key=rdn(&b,4); int n=rd32(&b); Rd value={rdn(&b,n),n};
      if (!value.p) return 0;
      if (!memcmp(key,"name",4)) {
        int len=rd16(&value); u8 be[64]; len=MIN(len,32);
        FR(k,len) { int v=rd16(&value); be[k*2]=v>>8,be[k*2+1]=v; }
        c_utf16(&(Rd){be,len*2},len,name,sizeof name);
      } else if (!memcmp(key,"lmsk",4)) mask=value;
    }
    Layer *l=j_lay(group?L_FOLDER:vector?L_VECTOR:L_RASTER,*name?name:group?"Folder":"Layer",flags&255,mode,(MIN(alpha,100u)*255+50)/100,flags&65536);
    l->open=!(flags&0x40000000),l->alock=!!(flags&256),l->clip=!!(flags&0x1000000);
    l->lock=e.id==1 && !strcmp(name,"Paper");
    b.i=28;
    if (vector) {
      StSai *q=st_index(px,sizeof *q,e.id);
      if (!q || !st_vector2(l->k->c,q->r,shape,&total)) return 0;
      vec_cache(l->k->c);
    } else if (!group && !st_blocks(px,e.id,l,b,0)) return 0;
    if (mask.n>=20) {
      if ((total+=(size_t)D.w*D.h)>MEM_MAX/2) return 0;
      l->mask=r_mask(0),memset(l->mask,255,D.w*D.h);
      l->mhide=mask.n>=24 && st_word(mask.p+20)==0x10100;
      int id=rd32(&mask); if (!st_blocks(masks,id,l,mask,1)) return 0;
    }
  }
  return CS.nl>0;
}
static int st_sai2(const char *name,const u8 *d,int n) {
  if (n<64 || memcmp(d,"SAI-CANVAS-TYPE0",16)) return 0;
  Rd h={d,n,16},cache={0}; int flags=rd32(&h),w=rd32(&h),height=rd32(&h);
  h.i=32; int count=rd32(&h); if (!z_dim(w,height) || count<1 || count>65536 || 64+count*16>n) return 0;
  Buf layers={0},px={0},masks={0}; int ok=1,planes=(flags&256)?3:4;
  h.i=64;
  FR(i,count) {
    const u8 *tag=rdn(&h,4); int id=rd32(&h),pos=rd32(&h); Rd next={d,n,h.i+12};
    int end=i==count-1?n:(int)rd32(&next);
    if (rd32(&h) || pos<64+count*16 || end<pos || end>n) { ok=0; break; }
    StSai e={id,{d+pos,end-pos}};
    if (!memcmp(tag,"intg",4)) cache=e.r;
    else if (!memcmp(tag,"layr",4)) put(&layers,&e,sizeof e);
    else if (!memcmp(tag,"lpix",4) || !memcmp(tag,"liwk",4) || !memcmp(tag,"shap",4)) put(&px,&e,sizeof e);
    else if (!memcmp(tag,"mpix",4)) put(&masks,&e,sizeof e);
  }
  if (ok && layers.n && (!as_image() || !cache.n)) {
    int lost=0,original=0;
    doc_begin(w,height);
    ok=st_sailayers(layers,px,masks,&lost);
    if (ok && (lost&2) && cache.n) {
      Img m={st_roomref()?malloc((size_t)w*height*4):0,w,height};
      if (m.p && st_cache(cache,m,planes)) st_reference(m),original=1;
      else ok=0;
      free(m.p);
    }
    ok=j_end(ok,planes==3?0xffffffff:0);
    if (ok && lost && !as_image()) toast(original?"Unsupported layers. See Original preview":lost&2?"Some SAI 2 layers were unavailable":"SAI 2 symmetry rulers were skipped"),j_lost=1;
  } else ok=0;
  free(layers.p),free(px.p),free(masks.p);
  if (!ok && cache.n) {
    Img m={malloc((size_t)w*height*4),w,height};
    if (m.p && st_cache(cache,m,planes)) ok=j_flat(&m); else free(m.p);
  }
  return ok;
}
static void st_encode(Buf *b,int16_t *v,const int16_t *up,int w,int h,int planes) {
  int n=w*h,step=w*planes,peak=h==1?255:16384;
  for (int y=h-1;y>=0;y--) {
    int16_t *p=v+step*y; const int16_t *a=y?p-step:up;
    for (int j=step-1;j>=0;j--) {
      int d=j>=planes?p[j-planes]:0;
      if (a) d+=a[j]-(j>=planes?a[j-planes]:0);
      p[j]-=CL(d,0,peak);
    }
  }
  z_out out={b};
  FR(c,planes) for (int i=0;i<n;) {
    int x=v[i++*planes+c];
    if (!x) {
      int start=i;
      while (i<n && i-start<134 && !v[i*planes+c]) i++;
      if (i-start>=7) z_bits(&out,0x180|((i-start-7)<<9),16);
      else z_bits(&out,0x5555>>((7-i+start)*2),2*(1+i-start));
    } else {
      int mag=abs(x)+1,k=31-__builtin_clz(mag),z=k>>1;
      u32 code=(1|((k&1)<<1))<<z, rest=mag-(1<<k)+((x<0)<<k);
      z_bits(&out,code|(rest<<(z+2)),z+3+k);
    }
  }
  z_flush(&out);
}
static void st_chunk(Buf *b,int *at,const char *key,int id) {
  put(b,0,(-b->n)&3);
  st_set(b,*at,st_word((const u8 *)key)),st_set(b,*at+4,id),st_set(b,*at+8,b->n),*at+=16;
}
static int st_merged2(Buf *b,int planes) {
  Img m=i2_flat(); if (!m.p) return 0;
  int cols=(m.w+255)/256,rows=(m.h+255)/256,pos=b->n+4;
  put(b,"dpcm",4),put(b,0,cols*rows*4);
  FR(y,rows) {
    for (int x=0;x<cols && b->cap>=0;x++) {
      int w=MIN(256,m.w-x*256),h=MIN(256,m.h-y*256),start=b->n;
      int16_t row[1024],prev[1024],copy[1024]; put16(b,255+x*256);
      FR(j,h) {
        u32 *p=m.p+(y*256+j)*m.w+x*256;
        FR(k,w) FR(c,planes) row[k*planes+c]=CH(p[k],c&1?c:2-c);
        int size=w*planes*2;
        memcpy(copy,row,size),st_encode(b,row,j?prev:0,w,1,planes),memcpy(prev,copy,size);
      }
      st_set(b,pos,b->n-start),pos+=4;
    }
    put16(b,255+cols*256);
  }
  return free(m.p),b->cap>=0;
}
static int st_pixels2(Buf *b,int id,int mask,int cols,int rows) {
  int ox=0,oy=0,planes=mask?1:4,pos=b->n+4; Img m=mask?(Img){0}:j_paint(id,D.f,&ox,&oy,1);
  if (!mask && !m.p) return 0;
  put(b,"dpcm",4),put(b,0,rows*4);
  for (int y=0;y<rows && b->cap>=0;y++) {
    int start=b->n,gap=0;
    FR(x,cols+1) {
      u32 p[1024]; int16_t v[4096]; int any=0,same=1;
      if (x<cols && (mask || (x*32<ox+m.w && x*32+32>ox && y*32<oy+m.h && y*32+32>oy))) {
        any=st_pixels(id,x*32,y*32,m,ox,oy,mask,p);
        if (mask) {
          any=0;
          FR(i,1024) p[i]=x*32+i%32<D.w && y*32+i/32<D.h?255-p[i]:0,any|=p[i];
        }
      }
      if (x<cols && !any) continue;
      if (x>gap) put16(b,255+((gap&15)<<8)),put16(b,x-gap-1);
      int code=255+((x&15)<<8);
      if (x==cols) { put16(b,0xf000+code); break; }
      gap=x+1;
      FR(i,1024) if (p[i]!=p[0]) { same=0; break; }
      FR(i,same?1:1024) FR(c,planes) v[i*planes+c]=(CH(p[i],mask?0:c&1?c:2-c)*16384+127)/255;
      if (same) put16(b,0x5000+code),put(b,v,2*planes);
      else {
        put16(b,0xa000+code);
        int at=b->n; put16(b,0),st_encode(b,v,0,32,32,planes),st_len(b,at);
      }
    }
    st_set(b,pos,b->n-start),pos+=4;
  }
  return free(m.p),b->cap>=0;
}
static int st_kind2(const Layer *l) {
  if (l->kind!=L_VECTOR || l->nk!=1 || l->k->f || l->k->alpha!=1) return 0;
  const Cel *c=l->k->c; if (!c || !c->ns || c->ns>65535) return 0;
  int fill=!!c->s->fill.kind;
  FR(i,c->ns) {
    const Shape *s=c->s+i;
    if (s->kind!=S_PATH || s->nn<2+fill || s->nn>262144 || s->blur || s->shadow || s->glow || s->tint>>24 || s->closed!=fill ||
        s->fill.kind!=fill || s->line.kind==fill || s->line.kind>P_SOLID || (fill && (s->alpha!=1 || s->nonzero))) return 0;
    M m=mul(l->k->m,s->m); float width=s->width*f_scale(m);
    if (!fill && (width<.125f || width>4096)) return 0;
    FR(j,s->nn) {
      Node a=s->n[j]; V p=app(m,(V){a.x,a.y});
      if ((j && a.brk) || fabsf(p.x)>1e6f || fabsf(p.y)>1e6f || (!fill && (a.w<0 || a.w>8))) return 0;
    }
  }
  return 1+fill;
}
static void st_paths2(Buf *b,const Layer *l,int fill) {
  const Cel *c=l->k->c;
  FR(i,c->ns) {
    const Shape *s=c->s+i; M m=mul(l->k->m,s->m); int pos=b->n,id=i+1;
    u32 v=(fill?s->fill:s->line).c[0];
    st_attr(b,fill?"shap":"strk",0),put32(b,id),put32(b,id+1),st_attr(b,fill?"fcol":"scol",8);
    FR(k,4) put16(b,(CH(v,k&1?k:2-k)*16384+127)/255);
    if (!fill) st_attr(b,"inkd",24),put(b,(float[]){s->width*f_scale(m),s->alpha,1,0,0,0},24);
    put32(b,0),put32(b,fill?1:id),put32(b,id),put32(b,id+1),put(b,0,20),put32(b,s->nn);
    FR(j,s->nn) {
      Node p=s->n[j];
      V a=app(m,(V){p.x,p.y}),u={p.ix*m.a+p.iy*m.c,p.ix*m.b+p.iy*m.d},t={p.ox*m.a+p.oy*m.c,p.ox*m.b+p.oy*m.d};
      put32(b,j+1),put(b,(double[]){a.x,a.y,(double)a.x+u.x,(double)a.y+u.y,(double)a.x+t.x,(double)a.y+t.y},48);
      put(b,(float[]){fill?1:p.w,1},8),put32(b,0);
    }
    put(b,0,fill?4:8),st_set(b,pos+4,b->n-pos-8);
  }
  put32(b,0);
}
static int st_write2(Buf *b) {
  int white=D.bg==0xffffffff,lo=white?0:J_LO,n=2,at=64,cols=(D.w+31)/32,rows=(D.h+31)/32,loss=CS.nf>1;
  if (CS.nl-lo>9999) return 0;
  for (int i=lo;i<CS.nl;i++) { const Layer *l=J_LAY(i); n+=1+(l->kind!=L_FOLDER)+!!l->mask; }
  put(b,"SAI-CANVAS-TYPE0",16),put32(b,white<<8),put32(b,D.w),put32(b,D.h),put32(b,0x1c58b1);
  put32(b,n),put32(b,CS.nl-lo),put(b,0,16),put32(b,0xff808080),put(b,"norm",4),put(b,0,16*n);
  st_chunk(b,&at,"hist",0),put(b,"P\0a\0i\0n\0t\0T\0M",14),put(b,0,74);
  st_chunk(b,&at,"intg",0); if (!st_merged2(b,4-white)) return 0;
  for (int i=CS.nl-1;i>=lo;i--) {
    const Layer *l=J_LAY(i); int fold=l->kind==L_FOLDER,v=st_kind2(l);
    int flags=l->depth+((!!l->alock)<<8)+((!!l->vis)<<16)+((!!l->clip)<<24)+((fold&&!l->open)<<30);
    st_chunk(b,&at,"layr",i+2),put(b,"layr",4),put32(b,i+2),put32(b,0),put32(b,i-lo+1);
    put(b,fold?"fold":v==1?"liwk":v?"shap":"norm",4),put(b,0,16),put32(b,fold||v?0:cols),put32(b,fold||v?0:rows);
    put(b,st_modes+4*l->blend,4),put32(b,(l->op*100+127)/255),put32(b,flags);
    int len=c_u16(0,l->name)-1;
    st_attr(b,"name",(2*len+5)&~3),put16(b,len);
    int start=b->n; c_u16(b,l->name);
    if (b->cap<0) return 0;
    FR(k,len) { u8 *p=b->p+start+2*k,t=*p; *p=p[1],p[1]=t; }
    if (len&1) b->n-=2;
    if (l->mask) {
      st_attr(b,"lmsk",24),put32(b,CS.nl+3+i),put(b,0,8),put32(b,cols),put32(b,rows),put32(b,0x10101-!!l->mhide);
      loss|=l->mhide;
    }
    put32(b,0),loss|=l->kind==L_VECTOR&&!v;
  }
  for (int i=CS.nl-1;i>=lo;i--) {
    const Layer *l=J_LAY(i);
    int v=st_kind2(l);
    if (v) st_chunk(b,&at,v==1?"liwk":"shap",i+2),st_paths2(b,l,v==2);
    else if (l->kind!=L_FOLDER) { st_chunk(b,&at,"lpix",i+2); if (!st_pixels2(b,i,0,cols,rows)) return 0; }
    if (l->mask) { st_chunk(b,&at,"mpix",CS.nl+3+i); if (!st_pixels2(b,i,1,cols,rows)) return 0; }
  }
  put(b,0,(-b->n)&3);
  if (loss) toast("SAI 2 saved the current frame. Some features were rasterised or approximated");
  return at==64+16*n && b->cap>=0;
}
static void st_extra(Buf *b,int n) { for (n-=15;n>=0;n-=255) put8(b,MIN(n,255)); }
static void st_frame4(Buf *b,const u8 *p,int size) {
  for (int n;size;size-=n,p+=n) {
    n=MIN(size,65536); int at=b->n,l=0;
    put(b,"bv41",4),put32(b,n),put32(b,0);
    u16 table[4096]={0};
    for (int i=0;i<=n-12;) {
      u32 key=st_word(p+i),h=(key*2654435761u)>>20; int q=table[h]; table[h]=i;
      if (i==q || key!=st_word(p+q)) { i++; continue; }
      int k=4; while (i+k<n-5 && p[i+k]==p[q+k]) k++;
      put8(b,(MIN(i-l,15)<<4)|MIN(k-4,15)),st_extra(b,i-l),put(b,p+l,i-l),put16(b,i-q),st_extra(b,k-4);
      i+=k,l=i;
    }
    put8(b,MIN(n-l,15)<<4),st_extra(b,n-l),put(b,p+l,n-l);
    if (b->cap<0) return;
    if (b->n-at-12<n) st_set(b,at+8,b->n-at-12);
    else b->p[at+3]='-',b->n=at+8,put(b,p,n);
  }
  put(b,"bv4$",4);
}
typedef struct {
  KOut k; Zip zip; int layer,group,array,mutable,w,h,transform,bounds,selected,loss,failed;
  Buf tile; u32 *raw;
} StPack;
static int st_list(StPack *s,Buf *a,int fixed) {
  KOut *k=&s->k;
  FR(i,a->n/8) { u32 *v=(u32 *)a->p,t=v[i]; v[i]=v[a->n/4-1-i],v[a->n/4-1-i]=t; }
  int list=ko_add(k,ko_dict(k,"$class",fixed?s->array:s->mutable,"NS.objects",ko_array(k,a),(char *)0));
  return free(a->p),*a=(Buf){0},list;
}
static int st_pdraw(StPack *s,int id,int kind,const char *uuid) {
  int ox=0,oy=0,mask=kind==3;
  Img m=mask?(Img){0,D.w,D.h}:kind==1?i2_flat():j_paint(id,D.f,&ox,&oy,1);
  if (!mask && !m.p) return 0;
  int count=0;
  for (int y=(D.h-oy-m.h)/256;y*256<D.h-oy;y++) {
    for (int x=ox/256;x*256<ox+m.w;x++) {
      int w=MIN(256,D.w-x*256),h=MIN(256,D.h-y*256),any=0;
      u8 *raw=(u8 *)s->raw;
      FR(j,h) FR(i,w) {
        int u=x*256+i,v=D.h-y*256-j-1;
        if (mask) { u8 a=CS.l[id].mask[v*D.w+u]; raw[j*w+i]=a,any|=a^255; }
        else {
          u32 c=(u32)(u-ox)<m.w && (u32)(v-oy)<m.h?premul(m.p[(v-oy)*m.w+u-ox]):0;
          s->raw[j*w+i]=c,any|=c;
        }
      }
      if (!any && !mask && !(kind==1 && !count && x*256+w==D.w && y*256+h==D.h)) continue;
      char path[80]; snprintf(path,sizeof path,"%s/%d~%d.lz4",uuid,x,y);
      s->tile.n=0,st_frame4(&s->tile,raw,w*h*(mask?1:4)),count++;
      if (s->tile.cap<0) return free(m.p),0;
      zip_add(&s->zip,path,s->tile.p,s->tile.n,1);
      if (s->zip.b.cap<0) return free(m.p),0;
    }
  }
  if (kind==1) {
    float k=MIN(1,512.f/MAX(D.w,D.h));
    int w=MAX(1,(int)(D.w*k+.5f)),h=MAX(1,(int)(D.h*k+.5f));
    FR(y,h) FR(x,w) {
      int v=y*D.h/h,u=x*D.w/w,n=0,sum[4]={0};
      for (int j=v;j<(y+1)*D.h/h;j++) for (int i=u;i<(x+1)*D.w/w;i++) {
        u32 c=premul(m.p[j*D.w+i]); FR(t,4) sum[t]+=CH(c,t);
        n++;
      }
      u32 c=0; FR(t,4) c|=(u32)((sum[t]+n/2)/n)<<(8*t);
      m.p[y*w+x]=unpremul(c);
    }
    return j_png(&s->zip,"QuickLook/Thumbnail.png",(Img){m.p,w,h});
  }
  return free(m.p),1;
}
static int st_packlayer(StPack *s,int id,int kind,int mask,int children) {
  const Layer *l=kind?&j_paper:CS.l+id; KOut *k=&s->k;
  int label=kind==3?ko_text(k,"Layer Mask"):kind?k->none:ko_text(k,l->name);
  int op=ko_float(k,l->op/255.f),lock=!kind&&l->lock?k->yes:k->no,clip=l->clip?k->yes:k->no;
  int hide=(kind==3?CS.l[id].mhide:!l->vis)?k->yes:k->no,blend=0;
  FR(i,LEN(st_pmode)) if (l->blend==st_pmode[i]) { blend=i; break; }
  int mode=ko_int(k,blend);
  if (children) {
    s->loss|=l->blend || l->mask;
    return ko_add(k,ko_dict(k,"$class",s->group,"children",children,"name",label,"document",k->root,
      "isHidden",hide,"isLocked",lock,"isClipped",clip,"isCollapsed",l->open?k->no:k->yes,
      "opacity",op,"extendedBlend",mode,"paintPass",l->blend==B_PASS?k->yes:k->no,"mask",mask,(char *)0));
  }
  char uuid[48]; u32 x=(id+1)*2654435761u+kind+1,y=D.w*65536u+D.h,z=crc((const u8 *)l->name,strlen(l->name));
  snprintf(uuid,sizeof uuid,"%08X-%04X-4%03X-8%03X-%04X%08X",x,z>>16,z&4095,D.rev&4095,(kind*16384+id+1)&65535,y);
  if (kind!=2 && !st_pdraw(s,id,kind,uuid)) s->failed=1;
  return ko_add(k,ko_dict(k,"$class",s->layer,"name",label,"type",ko_int(k,kind),"UUID",ko_text(k,uuid),
    "document",k->root,"sizeWidth",s->w,"sizeHeight",s->h,"version",ko_int(k,4),"mask",mask,
    "hidden",hide,"locked",lock,"preserve",l->alock?k->yes:k->no,"clipped",clip,"opacity",op,
    "contentsRectValid",k->no,"contentsRect",s->bounds,"transform",s->transform,
    "extendedBlend",mode,"extendedBlend2",mode,"blend",blend<20?mode:ko_int(k,0),(char *)0));
}
static int st_writepro(Buf *b) {
  StPack s={0}; KOut *k=&s.k; Buf all={0},tree[62]={0};
  if (CS.nl>9999 || !(s.raw=malloc(256*256*4))) return 0;
  ko_begin(k);
  s.layer=ko_class(k,"SilicaLayer","ValkyrieLayer"),s.group=ko_class(k,"SilicaGroup","ValkyrieGroup");
  s.array=ko_class(k,"NSArray",0),s.mutable=ko_class(k,"NSMutableArray","NSArray");
  s.w=ko_int(k,D.w),s.h=ko_int(k,D.h);
  double matrix[16]={0}; s.bounds=ko_add(k,ko_data(k,matrix,32));
  FR(i,4) matrix[i*5]=1;
  s.transform=ko_add(k,ko_data(k,matrix,128));
  for (int i=0;i<CS.nl && !s.failed;i++) {
    Layer *l=CS.l+i; int depth=l->depth,fold=l->kind==L_FOLDER;
    if (depth>60) { s.failed=1; break; }
    int mask=l->mask?st_packlayer(&s,i,3,k->none,0):k->none;
    int id=st_packlayer(&s,i,0,mask,fold?st_list(&s,tree+depth+1,1):0);
    put32b(tree+depth,id);
    if (!fold) { put32b(&all,id); if (D.lay==i || !s.selected) s.selected=l->medit && l->mask?mask:id; }
    s.loss|=l->kind==L_VECTOR;
  }
  int top=st_list(&s,tree,1),flat=st_list(&s,&all,0),empty=st_list(&s,&all,0);
  for (int i=1;i<LEN(tree);i++) if (tree[i].p) free(tree[i].p),s.failed=1;
  int comp=s.failed?k->none:st_packlayer(&s,-1,1,k->none,0),sel=st_packlayer(&s,-1,2,k->none,0);
  float rgb[4],hsb[4]; u32 c=D.bg>>24?D.bg:~0u; FR(i,4) rgb[i]=CH(c,i)/255.f;
  float r=rgb[0],g=rgb[1],a=rgb[2],v=MAX(r,MAX(g,a)),d=v-MIN(r,MIN(g,a));
  hsb[0]=d?fmodf((v==r?(g-a)/d:v==g?2+(a-r)/d:4+(r-g)/d)/6+1,1):0;
  hsb[1]=v?d/v:0,hsb[2]=v,hsb[3]=rgb[3];
  char size[48]; snprintf(size,sizeof size,"{%d, %d}",D.w,D.h);
  int root=ko_dict(k,"$class",ko_class(k,"SilicaDocument","ValkyrieDocument"),"name",ko_text(k,*A.file?A.file:"Untitled"),
    "tileSize",ko_int(k,256),"size",ko_text(k,size),"layers",flat,"unwrappedLayers",top,"version",ko_int(k,2),
    "selectedLayer",s.selected,"primaryItem",s.selected,"composite",comp,"mask",sel,"orientation",ko_int(k,1),
    "featureSet",ko_int(k,1),"backgroundHidden",D.bg>>24?k->no:k->yes,"backgroundColor",ko_add(k,ko_data(k,rgb,16)),
    "backgroundColorHSBA",ko_add(k,ko_data(k,hsb,16)),"videoEnabled",k->no,"userSavedSelectionMasks",empty,
    "SilicaDocumentArchiveDPIKey",ko_float(k,72),"SilicaDocumentArchiveUnitKey",ko_int(k,0),(char *)0);
  int ok=ko_end(k,&s.zip,"Document.archive",root) && !s.failed && s.selected;
  free(s.raw),free(s.tile.p),zip_end(&s.zip),*b=s.zip.b;
  if (ok && (s.loss || CS.nf>1)) toast("Procreate saved the current frame. Some features were rasterised or approximated");
  return ok && b->cap>=0;
}
#include "clip.h"
static const Fmt studio_fmts[]={
  {"sut","Clip Studio brush settings",FM_OPEN|FM_BRUSH,st_sut,0},
  {"procreate","Procreate document",FM_OPEN|FM_SAVE|FM_PROJECT,st_procreate,st_writepro},
  {"clip","Clip Studio Paint",FM_OPEN|FM_SAVE|FM_PROJECT,st_clip,cl_save},
  {"sai","PaintTool SAI",FM_OPEN|FM_SAVE|FM_PROJECT,st_sai,st_write1},
  {"sai2","PaintTool SAI 2",FM_OPEN|FM_SAVE|FM_PROJECT,st_sai2,st_write2},{0}
};
