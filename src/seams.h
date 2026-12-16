typedef struct { u32 color; u8 mask; } SeamPixel;
typedef struct { int cost,index; } SeamNode;
typedef struct {
  int w,h,removed,mode,target;
  SeamPixel *src;
  SeamNode *row;
  u16 *rank;
  int8_t *step;
  float *map;
} SeamPlan;
static struct {
  SeamPlan x,y;
  R box;
  int w,h,dw,dh,mode,original,sym,layer,frame;
  u32 rev;
  Cel *src;
} seam;
static int seam_ready(void) {
  return r_editable() && LY.kind==L_RASTER && !LY.alock && !LY.pedit && !LY.medit;
}
static void seam_free(SeamPlan *p) {
  free(p->src),free(p->row),free(p->rank),free(p->step),free(p->map),*p=(SeamPlan){0};
}
static void seam_done(void) {
  seam_free(&seam.x),seam_free(&seam.y),memset(&seam,0,sizeof seam);
}
static int seam_alloc(SeamPlan *p,int w,int h) {
  int n=w*h;
  seam_free(p);
  p->w=w,p->h=h,p->src=malloc(n*sizeof *p->src),p->row=malloc(n*sizeof *p->row);
  p->rank=calloc(n,sizeof *p->rank),p->step=malloc(n),p->map=malloc(2*n*sizeof(float));
  if(p->src && p->row && p->rank && p->step && p->map)return 1;
  return seam_free(p),0;
}
static inline u32 seam_pixel(const Cel *c,int x,int y) {
  const Tile *t=c->t[y/TS*(GRID(c)&65535)+x/TS];
  return t?t->px[y%TS*TS+x%TS]:0;
}
static int seam_init(void) {
  seam_done();
  if(!seam_ready())return 0;
  Key *key=key_at(&LY,D.f);
  if(!key || !key->c || empty(seam.box=r_bounds(key->c)))return toast("The current layer is empty"),0;
  R b=seam.box;
  if(b.x0<0 || b.y0<0 || b.x1>D.w || b.y1>D.h)return toast("Layer content extends outside the canvas"),0;
  seam.sym=D.cur,seam.layer=D.lay,seam.frame=D.f,seam.rev=D.rev,seam.src=key->c;
  seam.dw=seam.w=b.x1-b.x0,seam.dh=seam.h=b.y1-b.y0,seam.mode=!!D.sel;
  int w=seam.w,h=seam.h;
  float scale=MIN(1,320.f/MAX(w,h));
  int nx=MAX(1,(int)roundf(w*scale)),ny=MAX(1,(int)roundf(h*scale));
  if(!seam_alloc(&seam.x,nx,ny))return toast("Not enough memory for the preview"),0;
  M m=r_keymatrix();
  int aligned=r_int(m),dx=(int)roundf(CL(m.e,-1e7f,1e7f)),dy=(int)roundf(CL(m.f,-1e7f,1e7f));
  FR(y,ny)FR(x,nx) {
    int l=b.x0+x*w/nx,r=b.x0+(x+1)*w/nx,t=b.y0+y*h/ny,d=b.y0+(y+1)*h/ny;
    F4 sum=r_all(0);int mask=0;
    for(int j=t;j<d;j++)for(int i=l;i<r;i++) {
      sum+=r_in(seam_pixel(key->c,i,j));
      if(D.sel) {
        int value=aligned?((u32)(i+dx)<(u32)D.w && (u32)(j+dy)<(u32)D.h?D.sel[(j+dy)*D.w+i+dx]:0):
          r_maskval(D.sel,app(m,(V){i+.5f,j+.5f}),D.w,D.h);
        mask=MAX(mask,value);
      }
    }
    seam.x.src[y*nx+x]=(SeamPixel){r_out(sum/(float)((r-l)*(d-t))),mask};
  }
  return 1;
}
static int seam_diff(u32 a,u32 b) {
  int d=0;FR(i,4)d+=abs((int)CH(a,i)-(int)CH(b,i));return d;
}
static int seam_cost(SeamPlan *p,int x,int y,int w) {
  int i=y*p->w+x;
  SeamNode *u=p->row+i;
  SeamPixel v=p->src[u->index];
  u32 l=p->src[u[-(x>0)].index].color,r=p->src[u[x+1<w].index].color;
  u32 a=p->src[u[y?-p->w:0].index].color,b=p->src[u[y+1<p->h?p->w:0].index].color;
  int energy=seam_diff(l,r)+seam_diff(a,b)+seam_diff(v.color,l)+seam_diff(v.color,r);
  return energy+(p->mode==1?1:p->mode==2?-1:0)*v.mask*4096;
}
static void seam_rank(SeamPlan *p,int n,int mode) {
  int stride=p->w,h=p->h;
  if(!p->removed || p->mode!=mode) {
    p->mode=mode,p->removed=0;
    memset(p->rank,0,stride*h*sizeof *p->rank);
    FR(i,stride*h)p->row[i].index=i;
    FR(y,h)FR(x,stride)p->row[y*stride+x].cost=seam_cost(p,x,y,stride);
  }
  int cost[2][322],path[640];
  while(p->removed<n) {
    int w=stride-p->removed;
    int *a=cost[0]+1,*b=cost[1]+1;
    FR(x,w)a[x]=p->row[x].cost;
    for(int y=1;y<h;y++) {
      a[-1]=a[w]=1<<30;
      FR(x,w) {
        int m=a[x-1]<a[x]?-1:0;
        if(a[x+1]<a[x+m])m=1;
        int i=y*stride+x;
        p->step[i]=m,b[x]=p->row[i].cost+a[x+m];
      }
      int *z=a;a=b,b=z;
    }
    int target=(int)((u32)(p->removed+1)*0x9e3779b9u*(1.f/4294967296.f)*w),x=0;
    FR(i,w)if(a[i]<a[x] || (a[i]==a[x] && abs(i-target)<abs(x-target)))x=i;
    p->removed++;
    for(int y=h-1;y>=0;y--) {
      int i=y*stride+x;
      path[y]=x,p->rank[p->row[i].index]=p->removed;
      memmove(p->row+i,p->row+i+1,(w-x-1)*sizeof *p->row);
      if(y)x+=p->step[i];
    }
    FR(y,h)for(int j=MAX(0,path[y]-1);j<=MIN(path[y],w-2);j++)
      p->row[y*stride+j].cost=seam_cost(p,j,y,w-1);
  }
}
static int seam_target(int size,int from,int to) {
  return CL((int)roundf((float)size*to/from),1,2*size-1);
}
static void seam_plan(SeamPlan *p,int target,int mode) {
  int n=abs(p->w-target),grow=target>p->w;
  if(n)seam_rank(p,n,grow && mode?1:mode);
  int j=0;
  FR(i,p->w*p->h) {
    int mark=p->rank[i] && p->rank[i]<=n,x=i%p->w;
    if(!mark)p->map[j++]=x;
    else if(grow)p->map[j++]=x-.25f,p->map[j++]=x+.25f;
  }
  p->target=target;
}
static int seam_build(void) {
  SeamPlan *x=&seam.x,*y=&seam.y;
  int w=seam_target(x->w,seam.w,seam.dw),h=seam_target(x->h,seam.h,seam.dh);
  if(!y->src || x->target!=w || (w!=x->w && x->mode!=(w>x->w && seam.mode?1:seam.mode))) {
    if(!seam_alloc(y,x->h,w))return 0;
    seam_plan(x,w,seam.mode);
    FR(j,x->h)FR(i,w) {
      int col=(int)(x->map[j*w+i]+.5f);
      y->src[i*x->h+j]=x->src[j*x->w+col];
    }
  }
  seam_plan(y,h,seam.mode);
  return 1;
}
static inline float seam_coord(const SeamPlan *p,float x,float row) {
  int w=p->target;
  if(w==p->w)return x;
  x=x*w-.5f,row=CL(row*p->h-.5f,0,p->h-1);
  int i=CL((int)x,0,w-1),j=(int)row,k=i+1<w;
  const float *a=p->map+j*w+i,*b=j+1<p->h?a+w:a;
  float u=x-i,v=row-j;
  float s=a[0]+(b[0]-a[0])*v,t=a[k]+(b[k]-a[k])*v;
  if(t-s>1.5f)return (u<.5f?s+u+.5f:t+u-.5f)/p->w;
  return (s+(k?u*(t-s):u)+.5f)/p->w;
}
static inline V seam_source(float x,float y) {
  float v=seam_coord(&seam.y,y,x);
  return (V){seam_coord(&seam.x,x,v),v};
}
static inline u32 seam_read(V uv) {
  float x=CL(uv.x*seam.w-.5f,0,seam.w-1),y=CL(uv.y*seam.h-.5f,0,seam.h-1);
  int i=(int)x,j=(int)y,r=i+1<seam.w,d=j+1<seam.h;
  x-=i,y-=j,i+=seam.box.x0,j+=seam.box.y0;
  u32 a=seam_pixel(seam.src,i,j);
  if(x<.0001f && y<.0001f)return a;
  return r_out((r_in(a)*(1-x)+r_in(seam_pixel(seam.src,i+r,j))*x)*(1-y)+
    (r_in(seam_pixel(seam.src,i,j+d))*(1-x)+r_in(seam_pixel(seam.src,i+r,j+d))*x)*y);
}
static int seam_apply(void) {
  if(!seam_ready() || seam.sym!=D.cur || seam.layer!=D.lay || seam.frame!=D.f || seam.rev!=D.rev)return 0;
  Key *key=key_at(&LY,D.f);
  if(!key || key->c!=seam.src)return 0;
  int w=seam.dw,h=seam.dh;
  if(w==seam.w && h==seam.h)return 1;
  if(!seam_build())return 0;
  int left=CL(seam.box.x0+(seam.w-w)/2,0,D.w-w),top=CL(seam.box.y0+(seam.h-h)/2,0,D.h-h);
  Cel *c=cel_new();
  if(!c)return 0;
  FR(y,h)for(int x=0,n;x<w;x+=n) {
    int i=left+x,j=top+y;
    n=MIN(TS-i%TS,w-x);
    u32 row[TS],any=0;
    FR(k,n) {
      V v=seam_source((x+k+.5f)/w,(y+.5f)/h);
      row[k]=seam_read(v),any|=row[k];
    }
    if(any) {
      u32 *p=tile_own(c,i/TS,j/TS);
      if(!p)return cel_free(c),0;
      memcpy(p+j%TS*TS+i%TS,row,n*4);
    }
  }
  Doc back=r_snapshot();
  if(!back.s)return cel_free(c),0;
  return r_record(back),cel_free(key->c),key->c=c,dirty_all(),1;
}
