enum { VP_EDIT,VP_PAINT,VP_CLONE,VP_ERASE,VP_PASTE,VP_COUNT=6,VP_STEPS=16 };
typedef struct { float a,b,c,d,e,f,g,h,k; } VPMap;
typedef struct {
  V q[4],at;
  VPMap map,back;
  Cel *ink;
  int w,h,paste;
  float size,angle,opacity;
} VPPlane;
typedef struct { VPPlane p[VP_COUNT]; int n,active; } VPScene;
static struct {
  VPScene scene[VP_STEPS];
  int pos,top,mode,grid,guides,handle,adding,source,sample,stroke,failed,colour;
  V corners[4],start,last,anchor,offset;
  float radius,soft,opacity;
  R pending;
  Cel *wet;
  Surf clip;
  Fx levels[14];
  int nlevels;
  u32 color;
} vp;
static VPScene *vp_scene(void) { return vp.scene+vp.pos; }
static VPPlane *vp_current(void) { return vp_scene()->p+vp_scene()->active; }
static V vp_map(VPMap m,V v) {
  float w=m.g*v.x+m.h*v.y+m.k;
  if(fabsf(w)<1e-8f)return (V){-1e6f,-1e6f};
  return (V){(m.a*v.x+m.b*v.y+m.c)/w,(m.d*v.x+m.e*v.y+m.f)/w};
}
static int vp_quad(VPPlane *p,const V *q) {
  FR(i,4) {
    V a=q[i],b=q[(i+1)%4],c=q[(i+2)%4];
    if(!((b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x)>.1f))return 0;
  }
  V a=f_add(q[1],q[2],-1),b=f_add(q[3],q[2],-1),d=f_add(f_add(q[0],q[3],-1),a,-1);
  float den=a.x*b.y-a.y*b.x,g=(d.x*b.y-b.x*d.y)/den,h=(a.x*d.y-a.y*d.x)/den;
  if(MIN(1+g,MIN(1+h,1+g+h))<.015f || MAX(g,h)>66)return 0;
  VPMap m={(1+g)*q[1].x-q[0].x,(1+h)*q[3].x-q[0].x,q[0].x,
           (1+g)*q[1].y-q[0].y,(1+h)*q[3].y-q[0].y,q[0].y,g,h,1};
  p->map=m,p->back=(VPMap){m.e-m.f*h,m.c*h-m.b,m.b*m.f-m.c*m.e,
                            m.f*g-m.d,m.a-m.c*g,m.c*m.d-m.a*m.f,
                            m.d*h-m.e*g,m.b*g-m.a*h,m.a*m.e-m.b*m.d};
  memcpy(p->q,q,sizeof p->q);
  if(!p->ink && !p->paste) {
    p->w=CL((int)ceilf(MAX(f_dist(q[0],q[1]),f_dist(q[2],q[3]))),1,D.w);
    p->h=CL((int)ceilf(MAX(f_dist(q[0],q[3]),f_dist(q[2],q[1]))),1,D.h);
  }
  return 1;
}
static int vp_inside(V p) { return p.x>=0 && p.y>=0 && p.x<=1 && p.y<=1; }
static void vp_drop(VPScene *s) {
  FR(i,s->n)cel_free(s->p[i].ink);
  *s=(VPScene){0};
}
static void vp_dirty(VPPlane *p) {
  if(p->ink || p->paste)vp.pending=join(vp.pending,isect(CANVAS,RR(r_vbox(p->q,4),1)));
  ui_dirty();
}
static void vp_history(int delta) {
  VPScene *s=vp_scene();
  FR(i,s->n)vp_dirty(s->p+i);
  vp.pos=CL(vp.pos+delta,0,vp.top),vp.source=-1,vp.adding=0;
  s=vp_scene();
  FR(i,s->n)vp_dirty(s->p+i);
  if(vp.mode==VP_PASTE && !vp_current()->paste)vp.mode=VP_EDIT;
}
static VPPlane *vp_step(void) {
  while(vp.top>vp.pos)vp_drop(vp.scene+vp.top--);
  if(vp.pos==VP_STEPS-1) {
    vp_drop(vp.scene);
    memmove(vp.scene,vp.scene+1,(VP_STEPS-1)*sizeof(VPScene));
    vp.pos--;
  }
  VPScene *s=vp_scene();
  s[1]=*s;
  FR(i,s->n)cel_ref(s->p[i].ink);
  vp.top=++vp.pos;
  return vp_current();
}
static inline u32 vp_pixel(const Cel *c,int x,int y) {
  const Tile *t=c->t[y/TS*TW+x/TS];
  return t?t->px[y%TS*TS+x%TS]:0;
}
static u32 vp_sample(const Cel *c,float x,float y,int w,int h) {
  x=CL(x-.5f,0,w-1),y=CL(y-.5f,0,h-1);
  int i=x,j=y,r=MIN(i+1,w-1),d=MIN(j+1,h-1);
  x-=i,y-=j;
  F4 a=r_in(vp_pixel(c,i,j)),b=r_in(vp_pixel(c,r,j)),e=r_in(vp_pixel(c,i,d)),f=r_in(vp_pixel(c,r,d));
  return r_out((a+(b-a)*x)*(1-y)+(e+(f-e)*x)*y);
}
static int vp_clip(void) {
  if(vp.clip.p)return 1;
  if(!r_cb.c)return toast("Copy a picture or selection first"),0;
  R b=r_bbox(r_cb.m,r_bounds(r_cb.c));
  if(empty(b))return toast("The copied image is empty"),0;
  Surf t=r_surf(b.x1-b.x0,b.y1-b.y0);
  if(!t.p)return toast("Not enough memory for the copied picture"),0;
  M m=r_cb.m;m.e-=b.x0,m.f-=b.y0;
  r_draw(r_cb.c,m,1,&t,r_cb.fx,r_cb.nfx);
  vp.clip=t,vp.levels[0]=(Fx){t.w,t.h,t.p},vp.nlevels=1;
  while(vp.nlevels<LEN(vp.levels)) {
    Fx src=vp.levels[vp.nlevels-1];
    if(src.w<4 || src.h<4)break;
    int w=(src.w+1)/2,h=(src.h+1)/2;
    u32 *pixels=malloc((size_t)w*h*4);
    if(!pixels)break;
    FR(j,h)FR(i,w)pixels[j*w+i]=r_out(fx_offset(src,2*i,2*j,.5f,.5f));
    vp.levels[vp.nlevels++]=(Fx){w,h,pixels};
  }
  return 1;
}
static M vp_stamp(const VPPlane *p) {
  float z=.01f*p->size*MIN((float)p->w/vp.clip.w,(float)p->h/vp.clip.h);
  float t=p->angle*.01745329252f,c=z*cosf(t),s=z*sinf(t);
  return (M){c,s,-s,c,p->at.x*p->w-.5f*(c*vp.clip.w-s*vp.clip.h),p->at.y*p->h-.5f*(s*vp.clip.w+c*vp.clip.h)};
}
static u32 vp_content(const VPPlane *p,M stamp,V pt) {
  VPMap m=p->back;
  V uv=vp_map(m,pt);
  if(!vp_inside(uv))return 0;
  float x=uv.x*p->w,y=uv.y*p->h;
  u32 col=0;
  if(p->paste) {
    V a=app(stamp,(V){x,y});
    float invz=1/fabsf(m.g*pt.x+m.h*pt.y+m.k);
    float dx=(fabsf(m.a-uv.x*m.g)+fabsf(m.b-uv.x*m.h))*invz;
    float dy=(fabsf(m.d-uv.y*m.g)+fabsf(m.e-uv.y*m.h))*invz;
    float du=MAX(1e-5f,fabsf(stamp.a)*dx*p->w+fabsf(stamp.c)*dy*p->h);
    float dv=MAX(1e-5f,fabsf(stamp.b)*dx*p->w+fabsf(stamp.d)*dy*p->h);
    float edge=MIN(MIN(a.x,vp.clip.w-a.x)/du,MIN(a.y,vp.clip.h-a.y)/dv);
    if(edge>-.5f) {
      int level=0;
      for(float z=MIN(du,dv);z>1.85f && level+1<vp.nlevels;z*=.5f)level++;
      Fx f=vp.levels[level];
      float u=a.x*f.w/vp.clip.w-.5f,v=a.y*f.h/vp.clip.h-.5f;
      edge=MIN(edge,MIN(MIN(uv.x,1-uv.x)/dx,MIN(uv.y,1-uv.y)/dy));
      col=r_out(fx_offset(f,0,0,u,v)*(p->opacity*.01f*fx_sat(edge+.5f)));
    }
  }
  return p->ink?over(col,vp_sample(p->ink,x,y,p->w,p->h)):col;
}
static void vp_flush(void) {
  R b=vp.pending;
  if(empty(b) || vp.failed || !r_op.c)return;
  VPScene *s=vp_scene();
  M stamps[VP_COUNT];
  FR(i,s->n)stamps[i]=s->p[i].paste?inv(vp_stamp(s->p+i)):ID;
  vp.pending=(R){0},r_op.last=join(r_op.last,b),fx_dirty(b);
  for(int y=b.y0;y<b.y1;y++)for(int x=b.x0,e;x<b.x1;x=e) {
    e=MIN(b.x1,x+TS-x%TS);
    u8 buf[TS];const u8 *cv=r_cov(D.sel,x,y,e-x,buf);
    u32 *tile=0;
    FR(i,e-x) {
      if(!cv[i])continue;
      int u=x+i;
      u32 src=vp_pixel(r_op.src,u,y),col=0;
      if(LY.alock && !src)continue;
      FR(j,s->n) {
        VPPlane *p=s->p+j;
        if(!p->paste && !p->ink)continue;
        col=over(col,vp_content(p,stamps[j],(V){u+.5f,y+.5f}));
      }
      if(cv[i]!=255)col=scale8(col,cv[i]);
      u32 dst=LY.alock?scale8(col,src>>24)+scale8(src,255-(col>>24)):over(src,col);
      if(dst==vp_pixel(r_op.c,u,y))continue;
      if(!tile && !(tile=tile_own(r_op.c,x/TS,y/TS))) { vp.failed=1;return; }
      tile[y%TS*TS+u%TS]=dst;
    }
  }
}
static void vp_preview(void) {
  if(!ui.dv[0])fx_restore();
  VPScene *s=vp_scene();
  FR(i,s->n)vp_dirty(s->p+i);
  ui_dirty();
}
static void vp_tick(void) { if(ui.dv[0])vp_flush(); }
static int vp_open(void) {
  if(!r_begin(O_FILT,0))return 0;
  if(!r_op.src || !r_op.c)return ras_cancel(),0;
  vp=(__typeof__(vp)){.grid=8,.guides=1,.source=-1,.radius=14,.soft=30,.opacity=100,.color=A.col[0]};
  vp_scene()->n=1;
  R b=D.sel?isect(CANVAS,r_bbox(r_op.mi,r_maskbox(D.sel))):CANVAS;
  if(b.x1-b.x0<3 || b.y1-b.y0<3)b=CANVAS;
  float x=b.x0,y=b.y0,w=b.x1-x,h=b.y1-y;
  V q[]={{x+w*.2f,y+h*.15f},{x+w*.8f,y+h*.15f},{x+w*.92f,y+h*.85f},{x+w*.08f,y+h*.85f}};
  if(!vp_quad(vp_current(),q))return ras_cancel(),0;
  return ui_dirty(),1;
}
static void vp_close(int ok) {
  if(ok)vp_flush();
  if(vp.failed)ok=0,toast("Not enough memory to apply perspective edits");
  int edited=0;
  FR(i,vp_scene()->n)edited|=vp_scene()->p[i].ink!=0 || vp_scene()->p[i].paste;
  FR(i,vp.top+1)vp_drop(vp.scene+i);
  cel_free(vp.wet),vp.wet=0;
  FR(i,vp.nlevels)free(vp.levels[i].p);
  vp.clip=(Surf){0},vp.nlevels=0;
  if(r_op.k==O_FILT) {
    if(ok && edited)r_end();
    else ras_cancel();
  }
}
static V vp_tex(const VPPlane *p,V uv) { return (V){uv.x*p->w,uv.y*p->h}; }
static V vp_project(const VPPlane *p,float x,float y) { return vp_map(p->map,(V){x/p->w,y/p->h}); }
static int vp_brushstart(void) {
  VPPlane *p=vp_step();
  Cel *ink=p->ink?r_clone(p->ink):cel_new();
  if(!ink || !(vp.wet=cel_new())) {
    cel_free(ink),vp_history(-1),vp_drop(vp.scene+vp.top--);
    return toast("Not enough memory for this stroke"),0;
  }
  cel_free(p->ink),p->ink=ink;
  return 1;
}
static void vp_brush(V a,V b) {
  VPPlane *p=vp_current(),*old=vp.scene[vp.pos-1].p+vp_scene()->active;
  V d=f_add(b,a,-1);
  float r=vp.radius,step=1/MAX(.0001f,d.x*d.x+d.y*d.y),feather=MAX(1.f,r*vp.soft*.01f);
  R area=isect((R){0,0,p->w,p->h},RR(r_vbox((V[]){a,b},2),(int)ceilf(r+1)));
  if(empty(area))return;
  float l=MAX(0,area.x0-1),u=MAX(0,area.y0-1),h=MIN(p->w,area.x1+1),v=MIN(p->h,area.y1+1);
  V q[]={vp_project(p,l,u),vp_project(p,h,u),vp_project(p,h,v),vp_project(p,l,v)};
  vp.pending=join(vp.pending,isect(CANVAS,RR(r_vbox(q,4),1)));
  for(int y=area.y0;y<area.y1;y++)for(int x=area.x0;x<area.x1;x++) {
    V loc={x+.5f,y+.5f},w=f_add(loc,a,-1);
    float t=CL((w.x*d.x+w.y*d.y)*step,0.f,1.f);
    float dist=hypotf(w.x-t*d.x,w.y-t*d.y);
    int al=roundf(2.55f*vp.opacity*fx_sat((r+.5f-dist)/feather));
    if(!al || al<=(int)vp_pixel(vp.wet,x,y))continue;
    u32 ink=premul(vp.color);
    if(vp.mode==VP_CLONE) {
      VPPlane *src=vp_scene()->p+vp.source;
      V uv={loc.x/p->w+vp.offset.x,loc.y/p->h+vp.offset.y};
      if(!vp_inside(uv))continue;
      V z=vp_map(src->map,uv);
      if(z.x<0 || z.x>=D.w || z.y<0 || z.y>=D.h)continue;
      ink=vp_sample(r_op.src,z.x,z.y,D.w,D.h);
    }
    u32 *mask=tile_own(vp.wet,x/TS,y/TS),*tile=tile_own(p->ink,x/TS,y/TS);
    if(!mask || !tile) { vp.failed=1;return; }
    int j=y%TS*TS+x%TS;
    u32 base=old->ink?vp_pixel(old->ink,x,y):0;
    mask[j]=al,tile[j]=vp.mode==VP_ERASE?scale8(base,255-al):over(base,scale8(ink,al));
  }
  ui_dirty();
}
static int vp_add(V *q) {
  VPPlane add={0};
  if(vp_scene()->n>=VP_COUNT || !vp_quad(&add,q))return 0;
  vp_step();
  VPScene *s=vp_scene();
  s->active=s->n,s->p[s->n++]=add,vp.adding=0,vp.mode=VP_EDIT;
  return ui_dirty(),1;
}
static void vp_extend(int side) {
  VPPlane *p=vp_current();
  int a=(side+3)%4,b=side;
  float size=.5f;
  FR(k,6) {
    V q[4];
    FR(i,4) {
      float u=i==1 || i==2,v=i>=2;
      if(side==0)u=(u-1)*size;
      if(side==1)v=(v-1)*size;
      if(side==2)u=1+u*size;
      if(side==3)v=1+v*size;
      q[i]=vp_map(p->map,(V){u,v});
    }
    q[(a+2)%4]=p->q[b],q[(b+2)%4]=p->q[a];
    if(vp_add(q))return;
    size*=.5f;
  }
  toast("Move the corners before extending this plane");
}
static void vp_remove(void) {
  if(vp_scene()->n<2)return;
  VPPlane *p=vp_step();
  VPScene *s=vp_scene();
  vp_dirty(p),cel_free(p->ink);
  memmove(p,p+1,(s->n-1-s->active)*sizeof *p);
  s->n--,s->active=MIN(s->active,s->n-1),vp.mode=VP_EDIT,vp.source=-1,vp.adding=0;
}
static void vp_tool(int mode) {
  vp.adding=0,vp.sample=0;
  if(mode==VP_PASTE && !vp_current()->paste) {
    if(!vp_clip())return;
    VPPlane *p=vp_step();
    p->paste=1,p->at=(V){.5f,.5f},p->size=85,p->opacity=100,p->angle=0;
    vp_dirty(p);
  }
  if(mode==VP_EDIT)vp.guides=1;
  vp.mode=mode,ui_dirty();
}
