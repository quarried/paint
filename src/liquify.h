enum { LQ_PUSH,LQ_TWIRL,LQ_PINCH,LQ_BLOAT,LQ_SMOOTH,LQ_RESTORE,LQ_FREEZE,LQ_THAW,LQ_HAND,LQ_SIDE=13 };
typedef struct { V d; float freeze; } LqCell;
typedef struct { int nx,ny; V pin[LQ_SIDE*LQ_SIDE]; } LqGrid;
static struct {
  int grid,step,w,h,tool,active,reverse,lines,show,clamp,history,top,failed,version,compact;
  float size,pressure,density;
  V start,prev;
  R limit,changed,pending,protected;
  LqCell *map,*temp,*backup;
  LqGrid mesh,saved;
  struct { LqGrid grid; LqCell *map; } edits[8];
} lq;
static V lq_add(V a,V b) { return (V){a.x+b.x,a.y+b.y}; }
static V lq_sub(V a,V b) { return (V){a.x-b.x,a.y-b.y}; }
static V lq_scale(V a,float s) { return (V){a.x*s,a.y*s}; }
static V lq_mix(V a,V b,float t) { return lq_add(a,lq_scale(lq_sub(b,a),t)); }
static int lq_open(int grid) {
  if(!r_begin(O_FILT,0))return 0;
  R box=r_op.src?isect(r_bounds(r_op.src),CANVAS):(R){0};
  if(empty(box) || !r_op.c)return ras_cancel(),toast("Choose a layer with pixels"),0;
  R limit=CANVAS;
  if(D.sel) {
    R sel=r_maskbox(D.sel);
    if(empty(sel))return ras_cancel(),toast("Empty selection"),0;
    limit=isect(r_bbox(r_op.mi,sel),CANVAS);
    if(empty(isect(box,limit)))return ras_cancel(),toast("No pixels in this selection"),0;
  }
  memset(&lq,0,sizeof lq);
  lq.limit=limit,lq.grid=grid,lq.mesh.nx=lq.mesh.ny=4,lq.active=-1;
  lq.lines=lq.show=lq.clamp=1,lq.pressure=75,lq.density=35;
  int w=limit.x1-limit.x0,h=limit.y1-limit.y0;
  lq.step=MAX(1,(int)ceilf(sqrtf((float)w*h/(grid?70000:340000))));
  lq.w=(w-1)/lq.step+2,lq.h=(h-1)/lq.step+2;
  lq.size=CL(MIN(w,h)*.23f,MAX(6,6*lq.step),800);
  size_t n=(size_t)lq.w*lq.h;
  lq.map=calloc(n*(grid?1:3),sizeof(LqCell));
  if(!lq.map)return ras_cancel(),toast("Not enough memory to warp this layer"),0;
  if(!grid)lq.temp=lq.map+n,lq.backup=lq.temp+n;
  return 1;
}
static void lq_dirty(R r) {
  r=isect(lq.limit,r);
  lq.pending=join(lq.pending,r),lq.changed=join(lq.changed,r);
  ui_dirty();
}
static void lq_save(void) {
  if(lq.grid)lq.saved=lq.mesh;
  else memcpy(lq.backup,lq.map,(size_t)lq.w*lq.h*sizeof(LqCell));
}
static void lq_finish(int cancel) {
  size_t n=(size_t)lq.w*lq.h*sizeof(LqCell);
  if(lq.grid?!memcmp(&lq.mesh,&lq.saved,sizeof lq.mesh):!memcmp(lq.map,lq.backup,n))return;
  if(cancel) {
    if(lq.grid)lq.mesh=lq.saved;
    else memcpy(lq.map,lq.backup,n);
    lq.version++,lq_dirty(lq.changed);
    return;
  }
  while(lq.top>lq.history)free(lq.edits[--lq.top].map);
  int cap=LEN(lq.edits);
  if(!lq.grid)cap=CL((int)(8388608/n),1,cap);
  if(lq.top==cap) {
    free(lq.edits[0].map);
    memmove(lq.edits,lq.edits+1,(cap-1)*sizeof *lq.edits);
    lq.top--,lq.history--;
  }
  LqCell *map=lq.grid?0:r_dup(lq.backup,n);
  if(!lq.grid && !map) {
    lq_finish(1),toast("Not enough memory for this warp");
    return;
  }
  lq.edits[lq.top].map=map,lq.edits[lq.top].grid=lq.saved,lq.history=++lq.top;
}
static void lq_undo(int redo) {
  if(redo?lq.history>=lq.top:lq.history==0)return;
  int n=redo?lq.history++:--lq.history;
  if(lq.grid) {
    LqGrid t=lq.mesh;lq.mesh=lq.edits[n].grid,lq.edits[n].grid=t;
  } else FR(i,lq.w*lq.h) {
    LqCell t=lq.map[i];lq.map[i]=lq.edits[n].map[i],lq.edits[n].map[i]=t;
  }
  lq.version++,lq_dirty(lq.changed);
}
static void lq_reset(void) {
  lq_save();
  memset(lq.mesh.pin,0,sizeof lq.mesh.pin);
  memset(lq.map,0,(size_t)lq.w*lq.h*sizeof(LqCell));
  lq.version++,lq_dirty(lq.changed),lq_finish(0);
}
static V lq_spacing(void) {
  return (V){(lq.limit.x1-lq.limit.x0)/(float)lq.mesh.nx,(lq.limit.y1-lq.limit.y0)/(float)lq.mesh.ny};
}
static V lq_origin(int x,int y) {
  V step=lq_spacing();
  return (V){lq.limit.x0+step.x*x,lq.limit.y0+step.y*y};
}
static V lq_cubic(V a,V b,V c,V d,float t) {
  V m=lq_scale(lq_sub(c,a),.5f),n=lq_scale(lq_sub(d,b),.5f);
  return lq_add(lq_mix(b,c,t*t*(3-2*t)),lq_scale(lq_sub(lq_scale(m,1-t),lq_scale(n,t)),t*(1-t)));
}
static V lq_surface(const LqGrid *g,float x,float y) {
  x=CL(x,0,g->nx),y=CL(y,0,g->ny);
  int ix=(int)x,iy=(int)y;
  V p[4];
  FR(i,4) {
    const V *v=g->pin+CL(iy+i-1,0,g->ny)*LQ_SIDE;
    p[i]=lq_cubic(v[MAX(0,ix-1)],v[ix],v[MIN(ix+1,g->nx)],v[MIN(ix+2,g->nx)],x-ix);
  }
  return lq_cubic(p[0],p[1],p[2],p[3],y-iy);
}
static void lq_resize(int x,int y) {
  if(x==lq.mesh.nx && y==lq.mesh.ny)return;
  lq_save();
  lq.mesh=(LqGrid){.nx=x,.ny=y};
  FR(j,y+1)FR(i,x+1)lq.mesh.pin[j*LQ_SIDE+i]=lq_surface(&lq.saved,i*lq.saved.nx/(float)x,j*lq.saved.ny/(float)y);
  if(!empty(lq.changed))lq_dirty(lq.limit);
  lq_finish(0);
}
static R lq_cells(R r) {
  int s=lq.step;
  return isect((R){(r.x0-lq.limit.x0)/s,(r.y0-lq.limit.y0)/s,(r.x1-lq.limit.x0)/s+2,(r.y1-lq.limit.y0)/s+2},(R){0,0,lq.w,lq.h});
}
static void lq_gridmap(R r) {
  V step=lq_spacing();
  R b=lq_cells(r);
  for(int y=b.y0;y<b.y1;y++)for(int x=b.x0;x<b.x1;x++) {
    float u=x*lq.step+.5f,v=y*lq.step+.5f;
    V d={0};
    FR(i,9) {
      V f=lq_surface(&lq.mesh,(u+d.x)/step.x,(v+d.y)/step.y);
      V error=lq_add(f,d);
      d=lq_sub(d,lq_scale(error,i?.8f:1));
      if(fabsf(error.x)+fabsf(error.y)<.015f)break;
    }
    lq.map[y*lq.w+x].d=d;
  }
}
static V lq_get(float x,float y) {
  x=CL(x,0,lq.w-1),y=CL(y,0,lq.h-1);
  int i=MIN((int)x,lq.w-2),j=MIN((int)y,lq.h-2);
  LqCell *p=lq.map+j*lq.w+i;
  return lq_mix(lq_mix(p[0].d,p[1].d,x-i),lq_mix(p[lq.w].d,p[lq.w+1].d,x-i),y-j);
}
static void lq_dab(V at,V delta,int mode,float pressure) {
  float rad=lq.size*.5f,step=lq.step;
  R r=isect(lq.limit,(R){floorf(at.x-rad),floorf(at.y-rad),ceilf(at.x+rad),ceilf(at.y+rad)});
  if(empty(r))return;
  R b=lq_cells(r);
  float inv=1/(rad*rad),soft=1/MAX(.01f,1-lq.density*.01f);
  int mask=mode==LQ_FREEZE || mode==LQ_THAW;
  for(int y=b.y0;y<b.y1;y++)for(int x=b.x0;x<b.x1;x++) {
    int i=y*lq.w+x;
    LqCell p=lq.map[i];
    float dx=lq.limit.x0+x*step+.5f-at.x,dy=lq.limit.y0+y*step+.5f-at.y;
    float weight=fx_smooth((1-(dx*dx+dy*dy)*inv)*soft)*pressure;
    if(mask) {
      p.freeze+=((mode==LQ_FREEZE)-p.freeze)*weight;
    } else if((weight*=1-p.freeze)>0) {
      if(mode==LQ_SMOOTH) {
        V avg=lq_add(lq_add(lq_get(x-1,y),lq_get(x+1,y)),lq_add(lq_get(x,y-1),lq_get(x,y+1)));
        p.d=lq_mix(p.d,lq_scale(avg,.25f),weight);
      } else if(mode==LQ_RESTORE)p.d=lq_scale(p.d,1-weight);
      else {
        V off=lq_scale(delta,-weight);
        if(mode==LQ_TWIRL) {
          float a=(lq.reverse?1:-1)*weight*.27f,s=sinf(a),c=cosf(a)-1;
          off=(V){dx*c-dy*s,dx*s+dy*c};
        } else if(mode==LQ_PINCH || mode==LQ_BLOAT)off=lq_scale((V){dx,dy},weight*(mode==LQ_PINCH?.24f:-.2f));
        p.d=lq_add(off,lq_get(x+off.x/step,y+off.y/step));
      }
    }
    lq.temp[i]=p;
  }
  for(int y=b.y0;y<b.y1;y++) {
    int i=y*lq.w+b.x0;
    memcpy(lq.map+i,lq.temp+i,(b.x1-b.x0)*sizeof(LqCell));
  }
  int pad=lq.step+1;
  if(mask)lq.version++,lq.protected=join(lq.protected,RR(r,pad)),ui_dirty();
  else lq_dirty(RR(r,pad));
}
static u32 lq_pixel(int x,int y) {
  Tile *t=r_op.src->t[y/TS*TW+x/TS];
  return t?t->px[y%TS*TS+x%TS]:0;
}
static F4 lq_sample(float x,float y) {
  x=CL(x,0,D.w-1),y=CL(y,0,D.h-1);
  int i=(int)x,j=(int)y;
  if(i%TS<TS-1 && j%TS<TS-1) {
    Tile *t=r_op.src->t[j/TS*TW+i/TS];
    return t?r_texel(t->px,TS,x-i+i%TS,y-j+j%TS):r_all(0);
  }
  int a=MIN(i+1,D.w-1),b=MIN(j+1,D.h-1);
  x-=i,y-=j;
  return (r_in(lq_pixel(i,j))*(1-x)+r_in(lq_pixel(a,j))*x)*(1-y)+(r_in(lq_pixel(i,b))*(1-x)+r_in(lq_pixel(a,b))*x)*y;
}
static void lq_render(void) {
  R r=lq.pending;lq.pending=(R){0};
  if(empty(r) || lq.failed || r_op.k!=O_FILT)return;
  if(lq.grid)lq_gridmap(r);
  float inv=1.f/lq.step;
  for(int y=r.y0;y<r.y1;y++)for(int x=r.x0,e;x<r.x1;x=e) {
    e=MIN(x+TS-x%TS,r.x1);
    u8 buf[TS];const u8 *mask=r_cov(D.sel,x,y,e-x,buf);
    int tile=y/TS*TW+x/TS,off=y%TS*TS+x%TS;
    Tile *from=r_op.src->t[tile],*to=r_op.c->t[tile];
    const u32 *orig=(from?from->px:r_none)+off;
    u32 *dst=to && to!=from?to->px+off:0;
    int col=(x-lq.limit.x0)/lq.step,row=(y-lq.limit.y0)/lq.step;
    int cell=col*lq.step+lq.limit.x0;
    float fy=(y-lq.limit.y0-row*lq.step)*inv;
    const LqCell *p=lq.map+row*lq.w+col;
    V a=lq_mix(p[0].d,p[lq.w].d,fy),b=lq_mix(p[1].d,p[lq.w+1].d,fy);
    FR(i,e-x) {
      if(x+i>=cell+lq.step) {
        cell+=lq.step,p++,a=b,b=lq_mix(p[1].d,p[lq.w+1].d,fy);
      }
      if(!mask[i])continue;
      V d=lq_mix(a,b,(x+i-cell)*inv);
      u32 out=orig[i];
      if(d.x || d.y) {
        F4 v=lq_sample(x+i+d.x,y+d.y);
        if(LY.alock)v=v[3]?fx_color(fx_straight(v),out>>24):r_in(out);
        out=mask[i]==255?r_out(v):mix(out,r_out(v),mask[i]);
      }
      if(!dst && out!=orig[i]) {
        dst=tile_own(r_op.c,x/TS,y/TS);
        if(!dst) { lq.failed=1;toast("Not enough memory for this warp");return; }
        dst+=off;
      }
      if(dst)dst[i]=out;
    }
  }
  r_op.last=join(r_op.last,r),fx_dirty(r);
}
static int lq_changed(void) {
  FR(i,TW*TH) {
    Tile *a=r_op.src->t[i],*b=r_op.c->t[i];
    if(a!=b && memcmp(a?a->px:r_none,b?b->px:r_none,sizeof r_none))return 1;
  }
  return 0;
}
static void lq_close(int ok) {
  if(r_op.k==O_FILT) {
    if(ok)lq_render();
    if(ok && !lq.failed && lq_changed())r_end();else ras_cancel();
  }
  FR(i,lq.top)free(lq.edits[i].map);
  free(lq.map),memset(&lq,0,sizeof lq);
}
