static int t_validcurve(const TypeCurve *c) {
  if(!(c->len>=1 && c->len<=1e6f && fabsf(c->offset)<=1) || c->reverse>1 || c->closed>1)return 0;
  FR(i,T_SAMPLES+1)if(!(fabsf(c->p[i].x)<=1e6f && fabsf(c->p[i].y)<=1e6f))return 0;
  return 1;
}
static M t_frame(const Shape *s,float x) {
  const TypeCurve *c=s->curve;
  if(!c)return (M){1,0,0,1,x,0};
  float dir=c->reverse?-1:1;
  float a=c->offset+(c->reverse?1:0)+dir*(x/c->len+s->align*.5f);
  if(c->closed)a-=floorf(a);
  float t=CL(a,0.f,1.f)*T_SAMPLES;
  int i=MIN((int)t,T_SAMPLES-1);
  const V *p=c->p;
  V l=p[i?i-1:c->closed?T_SAMPLES-1:0],r=p[i+1<T_SAMPLES?i+2:c->closed?1:T_SAMPLES];
  V o=f_lv(p[i],p[i+1],t-i),d=f_lv(f_add(p[i+1],l,-1),f_add(r,p[i],-1),t-i);
  float z=dir/MAX(.00001f,hypotf(d.x,d.y));
  d.x*=z,d.y*=z;
  o=f_add(o,d,dir*(a-CL(a,0.f,1.f))*c->len);
  return (M){d.x,d.y,-d.y,d.x,o.x,o.y};
}
static V t_curvept(const Shape *s,float x,float y) {
  if(!s->curve)return (V){x,y};
  return app(t_frame(s,x),(V){0,y});
}
static void t_wrapnode(const Shape *s,Node *p) {
  float z=MAX(.01f,s->size);
  V v=t_curvept(s,p->x*z,p->y*z);
  V a=t_curvept(s,(p->x+p->ix)*z,(p->y+p->iy)*z);
  V b=t_curvept(s,(p->x+p->ox)*z,(p->y+p->oy)*z);
  p->x=v.x/z,p->y=v.y/z,p->ix=(a.x-v.x)/z,p->iy=(a.y-v.y)/z,p->ox=(b.x-v.x)/z,p->oy=(b.y-v.y)/z;
}
static TypeCurve *t_samplepath(const Shape *path) {
  f_flat(path,ID,0);
  FP *p=f_fl.p;
  int n=1;
  while(n<f_fl.n && !p[n].brk)n++;
  if(n<2)return 0;
  TypeCurve *c=calloc(1,sizeof *c);
  if(!c)return 0;
  c->closed=!!path->closed;
  float len=0;
  for(int i=1;i<n;i++)p[i].w=len+=hypotf(p[i].x-p[i-1].x,p[i].y-p[i-1].y);
  c->len=len,p[0].w=0;
  if(!(len>=1 && len<=1e6f))return free(c),NULL;
  int k=1;
  FR(i,T_SAMPLES+1) {
    float d=i*len/T_SAMPLES;
    while(k<n-1 && p[k].w<d)k++;
    float t=(d-p[k-1].w)/MAX(1e-6f,p[k].w-p[k-1].w);
    c->p[i]=f_lv((V){p[k-1].x,p[k-1].y},(V){p[k].x,p[k].y},t);
  }
  return c;
}
