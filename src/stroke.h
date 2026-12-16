static void f_marker(FP a,FP b,float r,int kind,float zoom,Shape *out) {
  V p={a.x,a.y},u=f_unit((V){b.x,b.y},p),v={-u.y,u.x};
  r*=f_markerzoom(zoom);
  if(kind==3) {
    if(out)f_borderarc(out,p,2.4f*r,0,6.2831853f,1);
    else f_wedge(p,2.4f*r,0,6.2831853f);
    return;
  }
  static const V styles[][4]={
    {{4,0},{-2,2.8f},{-2,-2.8f}},
    {{4,0},{-2.5f,3},{-.6f,0},{-2.5f,-3}},
    {{3,0},{0,2.4f},{-3,0},{0,-2.4f}},
    {{.65f,3},{-.65f,3},{-.65f,-3},{.65f,-3}}
  };
  const V *m=styles[kind<3?kind-1:kind-2];
  V poly[4];int n=kind==1?3:4;
  FR(i,n) {
    poly[i]=f_add(f_add(p,u,r*m[i].x),v,r*m[i].y);
    if(out)f_borderpt(out,poly[i],!i);
  }
  if(!out)f_poly(poly,n);
}
static int f_bias(FP *q,int n,int end,int placement,int *budget) {
  double area=0;
  for(int i=1;i<n;i++)area+=(double)(q[i].x-q[0].x)*(q[i-1].y-q[0].y)-(double)(q[i-1].x-q[0].x)*(q[i].y-q[0].y);
  int right=(area>0)^(placement==2);
  if(f_fl.n>n && *budget>f_fl.n-n) {
    *budget-=f_fl.n-n;
    for(int i=0;i<f_fl.n;i++) {
      if(f_fl.p+i==q){i=end;continue;}
      if(!i)continue;
      FP a=f_fl.p[i-1],b=f_fl.p[i];
      if(!b.brk && (a.y>q->y)!=(b.y>q->y) && q->x<a.x+(q->y-a.y)*(b.x-a.x)/(b.y-a.y))right^=1;
    }
  }
  return right?1:2;
}
static float f_profile(int id,float t,int closed) {
  if(closed && (id==1 || id==2))t=t<.9f?t/.9f:10*(1-t);
  if(id==1)return 1-t;
  if(id==2)return t;
  if(id==3)return 4*t*(1-t);
  if(id==4)return 1-3*t*(1-t);
  return .15f+.85f*fabsf(sinf(6.2831853f*t));
}
static void f_styled(FP *q,int n,int end,float r,int closed,const LineStyle *s,float scale,int *budget,Shape *out) {
  LineStyle pen=*s;
  if(pen.placement)pen.placement=closed && n>3?f_bias(q,n,end,pen.placement,budget):0;
  if(!closed && n>1) {
    if(s->head)f_marker(q[0],q[1],r,s->head,s->headscale,out);
    if(s->tail)f_marker(q[n-1],q[n-2],r,s->tail,s->tailscale,out);
  }
  FP local[128],*p=q;
  if(s->profile && n>1) {
    double len=0,d=0;
    for(int i=1;i<n;i++)len+=hypot(q[i].x-q[i-1].x,q[i].y-q[i-1].y);
    int slices=s->profile<3?(closed?30:16):32;
    p=n+slices<=LEN(local)?local:malloc((n+slices)*sizeof(FP));
    if(!p){if(out)out->nn=-1;return;}
    p[0]=q[0],p[0].w*=f_profile(s->profile,0,closed);
    int j=1,k=1;
    for(int i=1;i<n;i++) {
      FP a=q[i-1],b=q[i];
      double step=hypot(b.x-a.x,b.y-a.y);
      while(k<slices && k*len/slices<=d+step) {
        double x=k*len/slices-d;
        if(x>.001 && step-x>.001) {
          float u=x/step;
          p[j++]=(FP){a.x+(b.x-a.x)*u,a.y+(b.y-a.y)*u,(a.w+(b.w-a.w)*u)*f_profile(s->profile,(float)k/slices,closed)};
        }
        k++;
      }
      d+=step,b.w*=f_profile(s->profile,d/len,closed),p[j++]=b;
    }
    n=j;
  }
  if(pen.n && pen.n<=8)f_dashed(p,n,r,closed,&pen,scale,budget,out);
  else f_penrun(p,n,r,closed,&pen,out);
  if(p!=q && p!=local)free(p);
}
