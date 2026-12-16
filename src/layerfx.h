static struct { const Layer *layer; LayerStyle style; int empty; } ls_stage;
static const LayerStyle *ls_view(const Layer *l) { return fx_compare==l?fx_prior.style:ls_stage.layer==l?(ls_stage.empty?0:&ls_stage.style):l->style; }
static void ls_set(Layer *l,const LayerStyle *s) {
  if(!s)free(l->style),l->style=0;
  else if(l->style || (l->style=malloc(sizeof *s))) *l->style=*s;
}
static int r_any(const void *,int);
static R ls_bounds(Layer *L,int j,float f);
static float ls_unit(float a) { return CL(a,0.f,1.f); }
static int ls_byte(float a) { return (int)(255*ls_unit(a)+.5f); }
static int ls_gradient(const LayerStyle *s) {
  return s->e[LS_GRADIENT].on || (s->e[LS_STROKE].on && s->e[LS_STROKE].paint==1);
}
static int ls_pad(const LayerStyle *s,float z) {
  int pad=0;
  FR(i,LS_N)if(s->e[i].on && (i<LS_PATTERN || i>=LS_SATIN)) {
    const LayerEffect *e=s->e+i;
    float r=e->size;
    if(i==LS_DROP || i==LS_SHADOW || i==LS_SATIN)r+=e->distance;
    if(i==LS_BEVEL)r+=e->soften+(e->type==4?s->e[LS_STROKE].size:0);
    pad=MAX(pad,(int)CL(r*z,0,768)+5);
  }
  return pad;
}
static u32 ls_hash(int x,int y) {
  u32 u=x*0x9e3779b9u+y*0x85ebca6bu;
  u=(u^(u>>16))*0x7feb352du;return u^(u>>15);
}
static float ls_pattern(const LayerStyle *s,int pat,float x,float y) {
  x=CL(x,-1e8f,1e8f),y=CL(y,-1e8f,1e8f);
  int i=(int)floorf(x),j=(int)floorf(y);
  float u=x-i,v=y-j,a=fabsf(u-.5f),b=fabsf(v-.5f);
  switch(pat) {
  case 2:return ls_unit(3.5f-32*(a*a+b*b));
  case 3:return u<.5f;
  case 4:return 1-1.8f*(((i+j)&1)?a:b);
  case 5:return (ls_hash((int)floorf(x*8),(int)floorf(y*8))&255)/255.f;
  case 6:return a+b<.5f;
  case 7:return v<.09f || fabsf(u-.5f*(j&1))<.04f;
  case 8:return s->tile[(int)(v*16)%16*16+(int)(u*16)%16]/255.f;
  default:return (i^j)&1;
  }
}
static float ls_curve(float v,int c) {
  float a=1-fabsf(2*v-1);
  switch(c) {
  case 1:return a;
  case 2:return a*a*(3-2*a);
  case 3:return v*v;
  case 4:return v*v*(3-2*v);
  case 5:return floorf(4*v+.5f)*.25f;
  default:return v;
  }
}
static void ls_dist(int *d,const Surf *t) {
  int w=t->w,h=t->h;
  FR(y,h)FR(x,w) {
    int i=y*w+x,a=t->p[i]>>24;
    d[i]=a && a<255?abs(a-128):1<<24;
    if(x && (t->p[i-1]^t->p[i])>>31)d[i]=MIN(d[i],128),d[i-1]=MIN(d[i-1],128);
    if(y && (t->p[i-w]^t->p[i])>>31)d[i]=MIN(d[i],128),d[i-w]=MIN(d[i-w],128);
  }
  FR(pass,2) {
    int k=pass?-1:1,i=pass?w*h-1:0,b=k*w;
    FR(y,h)FR(x,w) {
      int a=d[i];
      if(x)a=MIN(a,d[i-k]+256);
      if(y) {
        a=MIN(a,d[i-b]+256);
        if(x)a=MIN(a,d[i-b-k]+362);
        if(x+1<w)a=MIN(a,d[i-b+k]+362);
        if(x>1)a=MIN(a,d[i-b-2*k]+572);
        if(x+2<w)a=MIN(a,d[i-b+2*k]+572);
        if(y>1 && x)a=MIN(a,d[i-2*b-k]+572);
        if(y>1 && x+1<w)a=MIN(a,d[i-2*b+k]+572);
      }
      d[i]=a,i+=k;
    }
  }
  FR(i,w*h)if(!(t->p[i]>>31))d[i]=-d[i];
}
static void ls_blur(u16 *p,u16 *tmp,int w,int h,float radius) {
  if(radius<=0)return;
  int r=(int)ceilf(radius/3),f=(int)((radius/3-r+1)*256+.5f);
  float gain=1.f/((2*r-1)*256+2*f);
  FR(axis,2) {
    FR(y,h) {
      u16 *a=p+y*w,*b=tmp+y*w;
      FR(pass,3) {
        int sum=r*a[0];
        for(int j=1;j<r;j++)sum+=a[MIN(w-1,j)];
        FR(x,w) {
          int v=a[MIN(w-1,x+r)],u=a[MAX(0,x-r)];
          b[x]=(u16)((sum*256.f+(u+v)*f)*gain+.5f);
          sum+=v-a[MAX(0,x-r+1)];
        }
        u16 *q=a;a=b,b=q;
      }
    }
    for(int j=0;j<w;j+=16)FR(y,h)for(int x=j;x<MIN(j+16,w);x++)p[x*h+y]=tmp[y*w+x];
    int z=w;w=h,h=z;
  }
}
static int ls_if(u32 c,int ch,int lo,int hi,int feather) {
  if((!lo && hi==255) || !(c>>24))return 255;
  c=unpremul(c);
  int v=ch?CH(c,ch-1):(CH(c,0)*77+CH(c,1)*150+CH(c,2)*29)/256;
  int d=MAX(lo-v,v-hi);
  return d<=0?255:d>=feather?0:255-255*d/feather;
}
static void ls_blend(u32 *p,u32 c,int a,int mode,int lock) {
  if(a<=0)return;
  if(!mode && !lock)*p=over(*p,scale8(c,a));
  else r_blend(p,&c,1,a,mode,lock);
}
static float ls_ramp(int shape,float x,float y) {
  if(shape==1)return sqrtf(x*x+y*y)*2;
  if(shape==2)return .5f+atan2f(y,x)*.15915494f;
  if(shape==3)return 2*fabsf(x);
  if(shape==4)return 2*(fabsf(x)+fabsf(y));
  return x+.5f;
}
static float ls_stroke(float d,float w,int type) {
  return type==2?w*.5f-fabsf(d):type?w-d:w+d;
}
static void ls_effect(const LayerStyle *s,int i,Surf t,Surf fg,Surf bg,M m,R box,float z,int lock,const int *dist,u16 *p) {
  const LayerEffect *e=s->e+i,*st=s->e+LS_STROKE;
  int w=t.w,h=t.h,n=w*h,b=(w-bg.w)/2;
  float rad=e->angle*.017453293f,c=cosf(rad),sn=sinf(rad),r=CL(e->size*z,0,384);
  float k=100/MAX(1,e->scale),pitch=k*.0625f,sw=CL(st->size*z,0,384);
  float rx=(box.x0+box.x1)*.5f,ry=(box.y0+box.y1)*.5f;
  float gain=k/MAX(1,fabsf(c)*(box.x1-box.x0)+fabsf(sn)*(box.y1-box.y0));
  int glow=i==LS_INNER || i==LS_OUTER,shadow=i==LS_DROP || i==LS_SHADOW;
  int inside=i==LS_INNER || i==LS_SHADOW,shape=i==LS_STROKE?e->shape:e->type;
  int paint=i==LS_PATTERN?2:i==LS_GRADIENT?1:i==LS_STROKE || glow?e->paint:0;
  u32 ramp[256],col=premul(e->color),col2=premul(e->color2);
  if(paint==1) {
    Paint q=e->ink;q.kind=P_LINEAR,q.c[0]=e->color,q.c[1]=e->color2;
    FR(j,256)ramp[j]=premul(paint_at(&q,ID,(e->reverse?255-j:j)/255.f,0));
  }
  int shift=0;
  if(shadow || i==LS_SATIN) {
    float d=CL(e->distance*z,0,384);
    shift=(int)roundf(c*d)-w*(int)roundf(sn*d);
  }
  float spread=r*e->spread*.01f;
  if(shadow || glow || i==LS_SATIN) {
    FR(j,n) {
      float a=(t.p[j]>>24)/255.f;
      if(inside)a=1-a;
      if(spread>0 || (glow && e->technique)) {
        float v=dist[j]*(inside?-1:1)/256.f+spread;
        a=glow && e->technique?ls_curve(ls_unit(1+v/MAX(1,r-spread)),4):ls_unit(v+.5f);
      }
      p[j]=(u16)(a*65535+.5f);
    }
    if(!glow || !e->technique)ls_blur(p,p+n,w,h,r-spread);
  }
  float slope=0,light=0,height=0;
  if(i==LS_BEVEL) {
    if(r<=0 || (e->type==4 && !st->on))return;
    float angle=e->altitude*.017453293f;
    light=cosf(angle),height=sinf(angle),slope=r*e->depth*(e->reverse?-1:1)/13107000.f;
    FR(y,h)FR(x,w) {
      int j=y*w+x;
      float d=dist[j]/256.f,a=d/r;
      if(e->type==1)a+=1;
      if(e->type==2)a=.5f+.5f*a;
      if(e->type==3)a=fabsf(a);
      if(e->type==4)a=ls_stroke(d,sw,st->type)/r;
      a=ls_unit(a);
      if(!e->technique)a=sqrtf(a*(2-a));
      if(e->technique==2)a=ls_curve(a,4);
      a=ls_curve(a,e->contour);
      if(e->pattern) {
        V v=app(m,(V){x-b+.5f,y-b+.5f});
        a=ls_unit(a+(ls_pattern(s,e->pattern,v.x*pitch,v.y*pitch)-.5f)*e->texture*.01f);
      }
      p[j]=(u16)(a*65535+.5f);
    }
    ls_blur(p,p+n,w,h,MIN(384,e->soften*z));
  }
  FR(y,bg.h)FR(x,bg.w) {
    int at=y*bg.w+x,j=(b+y)*w+b+x,alpha=t.p[j]>>24;
    int out=i<LS_PATTERN,both=i==LS_BEVEL || i==LS_STROKE;
    if(!both && (out?alpha==255:!alpha))continue;
    float a=1;
    int mode=e->mode,op=e->op;
    u32 color=col;
    if(shadow || glow || i==LS_SATIN) {
      a=p[j+shift]/65535.f;
      if(i==LS_SATIN)a=fabsf(a-p[j-shift]/65535.f);
      if(glow)a=ls_unit(a*(e->technique?50.f:100.f)/MAX(1,e->range));
      if((i==LS_INNER && e->type) || (i==LS_SATIN && e->reverse))a=1-a;
      a=ls_curve(a,e->contour);
      if(glow && paint==1)color=ramp[ls_byte(a)];
    } else if(i==LS_STROKE) {
      if(sw<=0 || (!e->type && alpha==255) || (e->type==1 && !alpha))continue;
      a=ls_unit(ls_stroke(dist[j]/256.f,sw,e->type)+.5f),out=e->type==0,both=e->type==2;
    } else if(i==LS_BEVEL) {
      if(e->type<2)out=e->type,both=0;
      if(e->type==4) {
        if(st->type<2)out=st->type==0,both=0;
        a=ls_unit(ls_stroke(dist[j]/256.f,sw,st->type)+.5f);
      }
      float dx=(p[j-1]-p[j+1])*slope,dy=(p[j-w]-p[j+w])*slope;
      if(!dx && !dy)continue;
      float v=((dx*c-dy*sn)*light+height)/sqrtf(1+dx*dx+dy*dy)-height;
      if(v<0)color=col2,mode=e->mode2,op=e->op2;
      a*=ls_unit(fabsf(v)*1.6f);
    }
    if(!a)continue;
    if((paint && !glow) || e->noise) {
      V v=app(m,(V){x+.5f,y+.5f});
      if(paint==1 && !glow) {
        float u=(v.x-rx)*gain,tv=(v.y-ry)*gain;
        float t=shape==5?ls_stroke(dist[j]/256.f,sw,e->type)*(e->type==2?2:1)/sw:ls_ramp(shape,c*u-sn*tv,sn*u+c*tv);
        color=ramp[ls_byte(t)];
      } else if(paint==2)color=mix(col,col2,ls_byte(ls_pattern(s,e->pattern,(c*v.x-sn*v.y)*pitch,(sn*v.x+c*v.y)*pitch)));
      if(e->noise)a=ls_unit(a+((int)(ls_hash((int)CL(v.x,-1e8f,1e8f),(int)CL(v.y,-1e8f,1e8f))&255)-128)*e->noise/25500.f);
    }
    int amount=(int)(a*op+.5f);
    if((both || !out) && alpha)ls_blend(fg.p+at,color,amount,mode,lock);
    if((both || out) && alpha<255)ls_blend(bg.p+at,color,amount,mode,lock);
  }
}
static void r_item(Layer *,int,int,float,M,int,int,int,Surf *);
static void r_clipped(Layer *L,int lo,int j,int end,float f,M m,Surf *t) {
  r_content(L,lo,j,f,m,255,0,0,t);
  for(int i=j+1,q;i<end;i=q+1) {
    q=r_next(L,i,end,L[j].depth);
    if(L[q].vis)r_item(L,i,q,f,m,L[q].op,L[q].blend,1,t);
  }
}
static void ls_block(Layer *L,int lo,int j,int end,float f,M m,int op,int mode,int lock,Surf *o,const LayerStyle *s,float z,int b,R box,R clip) {
  int w=clip.x1-clip.x0,h=clip.y1-clip.y0;
  m.e-=clip.x0,m.f-=clip.y0;
  M k=m;k.e+=b,k.f+=b;
  Surf t=r_push(w+2*b,h+2*b);
  if(!t.p)return;
  r_clipped(L,lo,j,end,f,k,&t);
  int n=t.w*t.h;
  if(!r_any(t.p,n*4))return;
  int need=0;
  FR(i,LS_N)if(s->e[i].on)need|=i==LS_BEVEL || i==LS_STROKE || s->e[i].spread ||
    ((i==LS_INNER || i==LS_OUTER) && s->e[i].technique);
  Surf fg=r_push(w,h),bg=r_push(w,h);
  int *dist=need?(int *)r_push(t.w,t.h).p:0;
  u16 *p=b?(u16 *)r_push(t.w,t.h).p:0;
  if(!fg.p || !bg.p || (need && !dist) || (b && !p))return;
  if(need)ls_dist(dist,&t);
  FR(y,h) {
    int i=y*w;
    memcpy(bg.p+i,o->p+(y+clip.y0)*o->w+clip.x0,w*4);
    memcpy(fg.p+i,bg.p+i,w*4);
    if(s->fill)FR(x,w) {
      u32 a=t.p[(y+b)*t.w+x+b];
      if(a>>24)ls_blend(fg.p+i+x,unpremul(a)|0xff000000,s->fill,mode,lock);
    }
  }
  M mi=inv(m);
  FR(k,LS_N) {
    int i=k==LS_STROKE?LS_BEVEL:k==LS_BEVEL?LS_STROKE:k;
    if(s->e[i].on)ls_effect(s,i,t,fg,bg,mi,box,z,lock,dist,p);
  }
  FR(y,h)FR(x,w) {
    int i=y*w+x;
    u32 *d=o->p+(y+clip.y0)*o->w+x+clip.x0,a=t.p[(y+b)*t.w+x+b];
    int v=op;
    if(s->lo || s->hi<255)v=(v*ls_if(a,s->channel,s->lo,s->hi,s->feather)+127)/255;
    if(s->under_lo || s->under_hi<255)v=(v*ls_if(*d,s->channel,s->under_lo,s->under_hi,s->feather)+127)/255;
    *d=mix(*d,mix(bg.p[i],fg.p[i],a>>24),v);
  }
}
static void ls_draw(Layer *L,int lo,int j,int end,float f,M m,int op,int mode,int lock,Surf *o,const LayerStyle *s) {
  if(!o->p || !op)return;
  float z=sqrtf(fabsf(m.a*m.d-m.b*m.c));
  if(!isfinite(z) || !z)return;
  int b=ls_pad(s,z),open=r_open;
  R clip=r_clip(o),box=ls_gradient(s)?ls_bounds(L,j,f):CANVAS;
  if(!r_onion && L[j].kind==L_RASTER && r_int(m) && (clip.x1-clip.x0)*(clip.y1-clip.y0)>65536) {
    R r=ls_gradient(s)?box:ls_bounds(L,j,f);
    if(empty(r))return;
    r=r_bbox(m,r),clip=isect(clip,RR(r,b));
  }
  if(empty(box))box=CANVAS;
  for(int y=clip.y0;y<clip.y1;y+=512)for(int x=clip.x0;x<clip.x1;x+=768) {
    R c={x,y,MIN(x+768,clip.x1),MIN(y+512,clip.y1)};
    ls_block(L,lo,j,end,f,m,op,mode,lock,o,s,z,b,box,c);
    r_open=open;
  }
}
static void r_item(Layer *L,int lo,int j,float f,M m,int op,int mode,int lock,Surf *o) {
  const LayerStyle *s=ls_view(L+j);
  if(!s || s->mute)return r_content(L,lo,j,f,m,op,mode,lock,o);
  ls_draw(L,lo,j,j+1,f,m,op,mode,lock,o,s);
}
