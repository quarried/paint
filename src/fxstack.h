static Cel *fx_pixels(const Cel *src) {
  Cel *dst=cel_new();
  if(dst && src && src->t) {
    int gw=GRID(src)&65535,gh=GRID(src)>>16;
    FR(y,MIN(TH,gh))FR(x,MIN(TW,gw))dst->t[y*TW+x]=r_ref(src->t[y*gw+x]);
  }
  return dst;
}
static FxAsset *fx_fitmask(FxAsset *a) {
  if(!a || (a->w==D.w && a->h==D.h))return fx_ref(a);
  FxAsset *b=fx_asset(FA_MASK,D.w,D.h,ID);
  if(!b)return 0;
  u8 *d=(u8 *)b->p,*s=(u8 *)a->p;
  FR(y,D.h) {
    int j=(2*y+1)*a->h/(2*D.h);
    FR(x,D.w)d[y*D.w+x]=s[j*a->w+(2*x+1)*a->w/(2*D.w)];
  }
  return b;
}
static Cel *fx_chain(const Cel *src,const Adjust *q,int n) {
  Cel *out=0;
  for(int i=0;i<n && io_ok();i++) {
    if(q[i].mute || !q[i].mix || (fx_stage.on && fx_assetkind(q+i) && !q[i].asset))continue;
    const Cel *a=out?out:src;
    Cel *b=fx_pixels(a);
    R touched;
    FxAsset *mask=fx_fitmask(q[i].mask);
    const u8 *sel=mask?(u8 *)mask->p:0;
    int ok=b && (!q[i].mask || mask) && fx_render(q+i,a,b,isect(r_bounds(a),CANVAS),sel?r_maskbox(sel):CANVAS,sel,0,&touched);
    fx_unref(mask);
    if(!ok)
      return cel_free(b),cel_free(out),io_limit(),(Cel *)0;
    cel_free(out),out=b;
    if(!empty(touched))for(int y=touched.y0/TS;y<=(touched.y1-1)/TS;y++)
      for(int x=touched.x0/TS;x<=(touched.x1-1)/TS;x++) {
        Tile **p=out->t+y*TW+x;
        if(*p && (*p)->rc==1 && !r_any((*p)->px,sizeof (*p)->px))r_drop(*p),*p=0;
      }
  }
  if(!io_ok())return cel_free(out),(Cel *)0;
  return out?out:fx_pixels(src);
}
static Cel *fx_source(Layer *L,int lo,int j,float f,const Cel *c) {
  if(c && c->t && !c->ns)return fx_pixels(c);
  Cel *raw=cel_new();
  if(!raw)return 0;
  int onion=r_onion;r_onion=0;
  Surf t=r_surf(D.w,D.h);
  if(t.p) {
    if(c)shapes_draw(c->s,c->ns,ID,1,f-key_at(L+j,(int)f)->f,&t);
    else r_stack(L,lo,j,f,ID,&t);
    if(io_ok())r_stamp(raw,&t,0,0,255,0,0);
    free(t.p);
  }
  r_onion=onion;
  if(!io_ok())return cel_free(raw),(Cel *)0;
  return raw;
}
typedef struct {
  const Layer *l;
  const Cel *c;
  Cel *result;
  float f;
  int w,h,n;
  size_t count;
  u32 gen,age;
  Adjust *fx;
  R bounds;
} FilterCache;
static FilterCache fx_cache[8];
static R fx_bounds(const Cel *c) {
  FR(i,LEN(fx_cache))if(fx_cache[i].result==c) {
    R *r=&fx_cache[i].bounds;
    if(r->x0<0)*r=r_bounds(c);
    return *r;
  }
  return r_bounds(c);
}
static u32 fx_age;
static size_t fx_bytes;
static void fx_evict(FilterCache *p) {
  fx_bytes-=p->count,cel_free(p->result),fx_free(p->fx,p->n),*p=(FilterCache){0};
}
static FilterCache *fx_oldest(void) {
  FilterCache *a=fx_cache;
  FR(i,LEN(fx_cache))if(fx_cache[i].age<a->age)a=fx_cache+i;
  return a;
}
static void fx_prune(void) { FR(i,LEN(fx_cache))fx_evict(fx_cache+i); }
static Cel *fx_resolve(Layer *L,int lo,int j,float f,const Cel *src,const Adjust *q,int n) {
  const Layer *l=L+j;
  const Cel *key=src;
  int raster=src && src->t && !src->ns;
  u32 gen=raster?src->serial:r_contentgen;
  FilterCache *prefix=0;
  FR(i,LEN(fx_cache)) {
    FilterCache *e=fx_cache+i;
    if(!e->result || gen!=e->gen || e->c!=src || (!raster && (e->l!=l || f!=e->f)) ||
       e->w!=D.w || e->h!=D.h || e->n>n || (e->n && memcmp(e->fx,q,e->n*sizeof *q)))continue;
    if(e->n==n)return e->age=++fx_age,e->result;
    if(!prefix || e->n>prefix->n)prefix=e;
  }
  int split=q==fx_stage.fx && fx_stage.at<n?fx_stage.at:0;
  int start=prefix?prefix->n:0;
  Cel *held=0;
  if(split>start) {
    Cel *p=fx_resolve(L,lo,j,f,src,q,split);
    if(!p)return 0;
    held=cel_ref(p),start=split;
  } else if(prefix)held=cel_ref(prefix->result),prefix->age=++fx_age;
  if(held)src=held;
  size_t limit=MIN((size_t)96*MIB,io.limit/6);
  if(io.live>=io.limit-MIN(io.limit,(size_t)D.w*D.h*12))fx_prune();
  int ok=io_begin(0);
  Cel *raw=0;
  if(ok && (!src || src->ns || !src->t || GRID(src)!=(TW|(u32)TH<<16)))src=raw=fx_source(L,lo,j,f,src);
  Cel *out=ok && src?fx_chain(src,q+start,n-start):0;
  Adjust *copy=out?fx_dup(q,n):0;
  cel_free(raw),cel_free(held);
  if(!io_end() || !out || (n && !copy)) {
    cel_free(out),fx_free(copy,n);
    if(!fx_stage.failed || fx_stage.on)toast("Not enough memory for layer filters");
    return fx_stage.failed=1,(Cel *)0;
  }
  size_t count=sizeof(Cel)+TW*TH*sizeof(Tile *)+n*sizeof(Adjust);
  FR(i,TW*TH)if(out->t[i])count+=sizeof(Tile);
  FR(i,n) {
    const FxAsset *a=q[i].asset,*b=q[i].mask;
    if(a)count+=fx_assetbytes(a->kind,a->w,a->h);
    if(b)count+=fx_assetbytes(b->kind,b->w,b->h);
  }
  if(q==fx_stage.fx)FR(i,LEN(fx_cache)) {
    FilterCache *e=fx_cache+i;
    if(e->l==l && key==e->c && n==e->n && e->f==f && (l->nfx!=n || memcmp(e->fx,l->fx,n*sizeof *q)))fx_evict(e);
  }
  while(fx_bytes && (count>limit || fx_bytes>limit-count)) {
    FilterCache *o=0;
    FR(i,LEN(fx_cache))if(fx_cache[i].result && (!o || fx_cache[i].age<o->age))o=fx_cache+i;
    if(!o)break;
    fx_evict(o);
  }
  FilterCache *e=fx_oldest();fx_evict(e);
  *e=(FilterCache){l,key,out,f,D.w,D.h,n,count,gen,++fx_age,copy,{.x0=-1}};
  return fx_bytes+=count,out;
}
