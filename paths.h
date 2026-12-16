typedef struct { double x,y; } PBV;
typedef struct { PBV p[4];int line; } PBC;
typedef struct { PBV a,b;double u,v;int path,c; } PBE;
typedef struct { double t;int i; } PBS;
typedef struct { int first,last;PBV p; } PBJ;
typedef struct { int a,b,c,next,used;double u,v; } PBL;
typedef struct { int next,i; } PBRef;
typedef struct { int wind[2],nz; } PBPath;
typedef struct {
  PBC *cur;PBE *edge;PBS *cut;PBJ *joint;PBL *link;PBRef *ref;PBPath *path;
  int ncur,nedge,ncut,njoint,nlink,nref,npath,op,budget,mask,*hash,grid[2][128];
  double lo[2],scale[2];
} PB;
static PBV pb_add(PBV a,PBV b,double k) { return (PBV){a.x+b.x*k,a.y+b.y*k}; }
static PBV pb_sub(PBV a,PBV b) { return pb_add(a,b,-1); }
static double pb_det(PBV a,PBV b) { return a.x*b.y-a.y*b.x; }
static double pb_len(PBV a) { return a.x*a.x+a.y*a.y; }
static PBV pb_at(const PBC *c,double t,PBV *d) {
  const PBV *p=c->p;
  if(c->line)return *d=pb_sub(p[3],p[0]),pb_add(p[0],*d,t);
  double s=1-t;
  PBV a=pb_sub(p[1],p[0]),b=pb_sub(p[2],p[1]),e=pb_sub(p[3],p[2]);
  *d=pb_add(pb_add(pb_add((PBV){0},a,3*s*s),b,6*t*s),e,3*t*t);
  return pb_add(pb_add(pb_add(pb_add((PBV){0},p[0],s*s*s),p[1],3*s*s*t),p[2],3*s*t*t),p[3],t*t*t);
}
static int pb_room(void **p,int n,size_t w) {
  if(n>=524288)return 0;
  if(n && (n<64 || (n&(n-1))))return 1;
  void *a=realloc(*p,(n?2*n:64)*w);
  if(!a)return 0;
  return *p=a,1;
}
#define PB_ADD(d,k,...) (pb_room((void **)&(d)->k,(d)->n##k,sizeof *(d)->k)?((d)->k[(d)->n##k++]=(__VA_ARGS__),1):0)
static int pb_path(PB *d,const Shape *s,int owner) {
  d->path[owner].nz=s->nonzero;
  int start=0;
  FR(i,s->nn) {
    if(s->n[i].brk)start=i;
    int j=f_next(s,i);V v[4];
    if(j<0 && start==i)continue;
    f_ctl(s,i,j<0?start:j,v);
    if(j<0)v[1]=v[0],v[2]=v[3];
    PBC c={.line=f_flatseg(v)};PBV *p=c.p;
    FR(k,4){
      V a=app(s->m,v[k]);
      if(!(fabsf(a.x)<=1e7f && fabsf(a.y)<=1e7f))return 0;
      p[k]=(PBV){a.x,a.y};
    }
    if(!PB_ADD(d,cur,c))return 0;
    int n=1;
    if(!c.line) {
      double z=0;
      FR(k,2) {
        double a=pb_len(pb_sub(pb_sub(p[k+2],p[k+1]),pb_sub(p[k+1],p[k])));
        z=MAX(z,a);
      }
      n=CL((int)ceil(sqrt(48*sqrt(z))),3,1536);
    }
    PBV a=p[0],der;
    FR(k,n) {
      PBV b=k+1==n?p[3]:pb_at(&c,(k+1.)/n,&der);
      if(pb_len(pb_sub(a,b))>1e-18 && !PB_ADD(d,edge,(PBE){a,b,(double)k/n,(k+1.)/n,owner,d->ncur-1}))return 0;
      a=b;
    }
  }
  return 1;
}
static int pb_split(PB *d,int i,double t) {
  return t<=1e-10 || t>=1-1e-10 || PB_ADD(d,cut,(PBS){t,i});
}
static int pb_cross(PB *d,int i,int j) {
  PBE a=d->edge[i],b=d->edge[j];
  if(MIN(a.a.y,a.b.y)>MAX(b.a.y,b.b.y) || MAX(a.a.y,a.b.y)<MIN(b.a.y,b.b.y))return 1;
  PBV p=pb_sub(a.b,a.a),q=pb_sub(b.b,b.a),v=pb_sub(b.a,a.a);
  double h=pb_det(p,q),u=pb_det(v,q),t=pb_det(v,p);
  if(h*h>1e-26*pb_len(p)*pb_len(q)) {
    u/=h,t/=h;
    if (u>=-1e-10 && t>=-1e-10 && u<=1.0000000001 && t<=1.0000000001) return pb_split(d,i,u) && pb_split(d,j,t);
  } else if(t*t<=1e-18*pb_len(p)) {
    double x=(p.x*v.x+p.y*v.y)/pb_len(p),y=-(q.x*v.x+q.y*v.y)/pb_len(q),r=p.x*q.x+p.y*q.y;
    return pb_split(d,i,x) && pb_split(d,i,x+r/pb_len(p)) && pb_split(d,j,y) && pb_split(d,j,y+r/pb_len(q));
  }
  return 1;
}
static int pb_xsort(const void *a,const void *b) {
  const PBS *p=a,*q=b;return (p->t>q->t)-(p->t<q->t);
}
static int pb_csort(const void *a,const void *b) {
  const PBS *p=a,*q=b;return p->i!=q->i?p->i-q->i:pb_xsort(a,b);
}
static int pb_bin(const PB *d,int k,double x) { return CL((int)((x-d->lo[k])*d->scale[k]),0,127); }
static int pb_scan(PB *d) {
  int n=d->nedge;
  PBS *x=malloc(n*sizeof *x);
  if(!x)return 0;
  FR(k,2){
    double lo=1e20,hi=-1e20;
    FR(i,n) {
      PBE *e=d->edge+i;
      double a=k?e->a.y:e->a.x,b=k?e->b.y:e->b.x;
      lo=MIN(lo,MIN(a,b)),hi=MAX(hi,MAX(a,b));
      if(!k)x[i]=(PBS){MIN(a,b),i};
    }
    d->lo[k]=lo,d->scale[k]=127.99/MAX(hi-lo,.0001);
    FR(j,128)d->grid[k][j]=-1;
    FR(i,n) {
      PBE *e=d->edge+i;
      double a=k?e->a.y:e->a.x,b=k?e->b.y:e->b.x;
      if(a==b)continue;
      for(int j=pb_bin(d,k,MIN(a,b)),b0=pb_bin(d,k,MAX(a,b));j<=b0;j++){
        if(!PB_ADD(d,ref,(PBRef){d->grid[k][j],i}))return free(x),0;
        d->grid[k][j]=d->nref-1;
      }
    }
  }
  qsort(x,n,sizeof *x,pb_xsort);
  FR(i,n) {
    PBE e=d->edge[x[i].i];double hi=MAX(e.a.x,e.b.x);
    for(int j=i+1;j<n && x[j].t<=hi;j++)
      if(--d->budget<0 || !pb_cross(d,x[i].i,x[j].i))return free(x),0;
  }
  free(x);
  if(d->ncut)qsort(d->cut,d->ncut,sizeof *d->cut,pb_csort);
  return 1;
}
static int pb_vertex(PB *d,PBV p) {
  int64_t x=llround(p.x*65536),y=llround(p.y*65536);
  u32 k=(x*UINT64_C(0x9e3779b97f4a7c15)+y*UINT64_C(0xd1b54a32d192ed03))>>32;
  for(k&=d->mask;d->hash[k];k=(k+1)&d->mask) {
    int j=d->hash[k]-1;
    PBV v=d->joint[j].p;
    if(x==llround(v.x*65536)&&y==llround(v.y*65536))return j;
  }
  if(!PB_ADD(d,joint,(PBJ){-1,0,p}))return -1;
  return d->hash[k]=d->njoint,d->njoint-1;
}
static int pb_test(PB *d,int hi) {
  int a=0;
  FR(i,d->npath) {
    PBPath *p=d->path+i;
    int v=p->wind[hi],on=p->nz?v!=0:(v&1);
    if(!i)a=on;
    else if(!d->op)a|=on;
    else if(d->op==1)a&=!on;
    else if(d->op==2)a&=on;
    else a^=on;
  }
  return a;
}
static int pb_part(PB *d,int i,double t,double u) {
  PBE e=d->edge[i];
  PBV z=pb_sub(e.b,e.a),m=pb_add(e.a,z,(t+u)*.5);
  int k=fabs(z.y)>fabs(z.x);
  double x=k?m.y:m.x;
  if((d->budget-=d->npath)<0)return 0;
  FR(j,d->npath)d->path[j].wind[0]=d->path[j].wind[1]=0;
  for(int h=d->grid[k][pb_bin(d,k,x)];h>=0;h=d->ref[h].next) {
    if(--d->budget<0)return 0;
    int j=d->ref[h].i;
    PBE f=d->edge[j];
    double a=k?f.a.y:f.a.x,b=k?f.b.y:f.b.x;
    if((a>x)==(b>x))continue;
    int sign=a<b?1:-1;
    double y=pb_det(pb_sub(f.b,f.a),pb_sub(m,f.a))*(k?sign:-sign);
    double eps=fabs(b-a)*1e-8;
    if(y<-eps)continue;
    if(y<=eps && j<i)return 1;
    int *w=d->path[f.path].wind;
    w[0]+=sign;
    if(y>eps)w[1]+=sign;
  }
  int lo=pb_test(d,0),hi=pb_test(d,1);
  if(lo==hi)return 1;
  if (((k?z.y:z.x)>0)!=(k?lo:hi)) {double r=t;t=u,u=r;}
  int a=pb_vertex(d,pb_add(e.a,z,t)),b=pb_vertex(d,pb_add(e.a,z,u));
  if(a<0 || b<0)return 0;
  if(a==b)return 1;
  PBL l={a,b,e.c,d->joint[a].first,0,e.u+(e.v-e.u)*t,e.u+(e.v-e.u)*u};
  if(!PB_ADD(d,link,l))return 0;
  d->joint[a].first=d->nlink-1,d->joint[a].last++,d->joint[b].last--;
  return 1;
}
static int pb_parts(PB *d) {
  int size=64,j=0;
  while(size<4*(d->nedge+d->ncut))size*=2;
  d->mask=size-1,d->hash=calloc(size,sizeof(int));
  if(!d->hash)return 0;
  FR(i,d->nedge) {
    double t=0;
    while(j<d->ncut && d->cut[j].i==i) {
      double u=d->cut[j++].t;
      if(u>t+1e-10 && !pb_part(d,i,t,u))return 0;
      t=u;
    }
    if(!pb_part(d,i,t,1))return 0;
  }
  FR(i,d->njoint)if(d->joint[i].last)return 0;
  return 1;
}
static int pb_next(PB *d,PBL *e) {
  PBJ *j=d->joint+e->b;
  int first=-1;double best=-4;
  PBV v=pb_sub(j->p,d->joint[e->a].p);
  for(int i=j->first;i>=0;i=d->link[i].next) {
    if(--d->budget<0)return -1;
    if(d->link[i].used)continue;
    if(d->link[i].next<0 && first<0)return i;
    PBV w=pb_sub(d->joint[d->link[i].b].p,j->p);
    double a=atan2(pb_det(v,w),v.x*w.x+v.y*w.y);
    if(a>best)best=a,first=i;
  }
  return first;
}
static PBV pb_refine(const PB *d,PBL *a,PBL *b) {
  PBV p=d->joint[b->a].p;
  PBC *l=d->cur+a->c,*r=d->cur+b->c;
  if(l->line && r->line)return p;
  double t=a->v,u=b->u;
  FR(i,8) {
    PBV v,w,x=pb_at(l,t,&v),y=pb_at(r,u,&w),delta=pb_sub(y,x);
    if(pb_len(delta)<1e-15) {
      if(pb_len(pb_sub(p,x))<.04)a->v=t,b->u=u,p=x;
      break;
    }
    double h=pb_det(v,w);
    if(fabs(h)<1e-12)break;
    t+=pb_det(delta,w)/h,u+=pb_det(delta,v)/h;
    if(t<0 || t>1 || u<0 || u>1 || fabs(t-a->v)>.05 || fabs(u-b->u)>.05)break;
  }
  return p;
}
static int pb_follows(PBL a,PBL b) { return a.c==b.c && fabs(a.v-b.u)<1e-10; }
static int pb_loops(PB *d,Shape *s) {
  if(!d->nlink)return 1;
  PBL *q=malloc((d->nlink+1)*sizeof *q);
  if(!q)return 0;
  FR(i,d->nlink)if(!d->link[i].used) {
    int n=0,j=i;
    for(;;) {
      PBL *e=d->link+j;
      e->used=1;
      if(n && pb_follows(q[n-1],*e))q[n-1].b=e->b,q[n-1].v=e->v;
      else q[n++]=*e;
      if(e->b==q->a)break;
      j=pb_next(d,e);
      if(j<0)return free(q),0;
    }
    if(n>1 && pb_follows(q[n-1],q[0]))q[0].a=q[n-1].a,q[0].u=q[n-1].u,n--;
    if(n==1) {
      if(d->cur[q->c].line)continue;
      q[1]=q[0],q[1].u=q[0].v=(q[0].u+q[0].v)*.5,n=2;
    }
    int first=s->nn;
    FR(k,n) {
      PBL *e=q+k,*prev=q+(k?k-1:n-1);
      PBV p=pb_refine(d,prev,e);
      if(k && n==2 && q[0].c==q[1].c) {PBV z;p=pb_at(d->cur+e->c,e->u,&z);}
      if (!pb_room((void**)&s->n,s->nn,sizeof(Node)))return free(q),0;
      s->n[s->nn++]=(Node){.x=p.x,.y=p.y,.w=1,.brk=!k};
    }
    FR(k,n) {
      PBL l=q[k];PBC *c=d->cur+l.c;
      if(c->line)continue;
      PBV a,b;double z=(l.v-l.u)/3;
      pb_at(c,l.u,&a),pb_at(c,l.v,&b);
      Node *u=s->n+first+k,*v=s->n+first+(k+1)%n;
      u->ox=a.x*z,u->oy=a.y*z,v->ix=-b.x*z,v->iy=-b.y*z;
    }
  }
  return free(q),1;
}
static int pb_combine(Shape *out,const Shape *s,int n,int op) {
  PB d={.npath=n,.op=op,.budget=24000000};
  if(n<1||n>4096 || !(d.path=calloc(n,sizeof(PBPath))))return 0;
  int ok=1;
  FR(i,n) {
    const Shape *p=s+i;
    if (p->kind!=S_PATH){ok=0;break;}
    if(!p->closed && !p->fill.kind) {
      Shape ring;
      if(!f_expand(p,&ring)){ok=0;break;}
      ok=pb_path(&d,&ring,i),free(ring.n);
    } else ok=pb_path(&d,p,i);
    if(!ok)break;
  }
  Shape q={0};
  if(ok && d.nedge) ok=pb_scan(&d)&&pb_parts(&d)&&pb_loops(&d,&q);
  free(d.cut),free(d.edge),free(d.cur),free(d.path),free(d.joint),free(d.link),free(d.hash),free(d.ref);
  if(!ok)return free(q.n),0;
  out->m=ID,out->n=q.n,out->nn=q.nn,out->closed=1,out->nonzero=0;
  return 1;
}
#undef PB_ADD
static int pb_even(Shape *s) {
  Shape q={0},a=*s;
  a.m=ID;
  if(!pb_combine(&q,&a,1,0))return 0;
  return free(s->n),s->n=q.n,s->nn=q.nn,s->nonzero=0,1;
}
