static float sample_curve[256];
static int sample_ink(int k) { (void)k;return 0; }
static int sample_pad(int k,float a,float b,float c) {
  if(k==F_TILES)return 2+ceilf(a*256*b);
  if(k==F_DISPLACE && c>.25f && r_int(r_cb.m))return 2+ceilf(256*MAX(fabsf(a),fabsf(b)));
  return -1;
}
static inline u32 sample_at(Fx s,float x,float y,int edges) {
  if(edges==2)return r_out(warp_clear(s,x,y));
  if(edges || (x>=0 && y>=0 && x<=s.w-1 && y<=s.h-1))return r_out(fx_offset(s,0,0,x,y));
  int i=floorf(x),j=floorf(y);
  x-=i,y-=j,i=(i%s.w+s.w)%s.w,j=(j%s.h+s.h)%s.h;
  int a=i+1<s.w?i+1:0,b=j+1<s.h?j+1:0;
  return r_out((r_in(s.p[j*s.w+i])*(1-x)+r_in(s.p[j*s.w+a])*x)*(1-y)+
               (r_in(s.p[b*s.w+i])*(1-x)+r_in(s.p[b*s.w+a])*x)*y);
}
static void sample_seam(Fx s,float width,float strength,int vertical) {
  int len=vertical?s.h:s.w,count=vertical?s.w:s.h,step=vertical?s.w:1;
  int n=MIN(len/2,(int)ceilf(width*len*.5f));
  FR(i,n) {
    float a=.5f*strength*fx_smooth(1-(float)i/n);
    FR(j,count) {
      u32 *p=s.p+(vertical?j:j*s.w),*l=p+i*step,*r=p+(len-i-1)*step;
      F4 x=r_in(*l),y=r_in(*r);
      *l=r_out(x*(1-a)+y*a),*r=r_out(y*(1-a)+x*a);
    }
  }
}
static int sample_facets(Fx s,int size,float tolerance,float strength) {
  if(!strength)return 1;
  int n=s.w*s.h,limit=size*size;
  u8 *seen=calloc(n,1);
  int *queue=malloc(limit*sizeof *queue);
  if(!seen || !queue)return free(seen),free(queue),0;
  FR(i,n)if(!seen[i] && s.p[i]>>24) {
    int count=1;
    queue[0]=i,seen[i]=1;
    F4 base=fx_straight(r_in(s.p[i])),sum=r_all(0);
    FR(j,count) {
      int at=queue[j];
      sum+=r_in(s.p[at]);
      if(count==limit)continue;
      int x=at%s.w;
      FR(d,4) {
        if((!d && !x) || (d==1 && x+1==s.w))continue;
        int q=at+(d==0?-1:d==1?1:d==2?s.w:-s.w);
        if((u32)q>=(u32)n || seen[q] || !(s.p[q]>>24))continue;
        F4 delta=fx_straight(r_in(s.p[q]))-base;
        if(r_lum(delta*delta)>tolerance*tolerance*65025)continue;
        queue[count++]=q,seen[q]=1;
        if(count==limit)break;
      }
    }
    if(count>1) {
      sum=fx_straight(sum);
      FR(j,count) {
        u32 *p=s.p+queue[j];
        F4 v=r_in(*p);
        *p=r_out(v+(fx_color(sum,v[3])-v)*strength);
      }
    }
  }
  return free(queue),free(seen),1;
}
static void sample_tiles(Fx s,Fx src,int left,int top,int size,float amount,u32 seed) {
  memset(s.p,0,(size_t)s.w*s.h*4);
  for(int j=top/size;j*size<top+s.h;j++)for(int i=left/size;i*size<left+s.w;i++) {
    u32 id=warp_id(i,j,seed);
    int dx=roundf(fx_rand(id)*size*amount),dy=roundf(fx_rand(id+1)*size*amount);
    int x=i*size-left,y=j*size-top;
    int a=MAX(x,MAX(0,-dx)),b=MIN(x+size,MIN(s.w,s.w-dx));
    if(a>=b)continue;
    for(int row=MAX(y,MAX(0,-dy));row<MIN(y+size,MIN(s.h,s.h-dy));row++)
      memcpy(s.p+(row+dy)*s.w+(a+dx),src.p+row*s.w+a,(b-a)*4);
  }
}
static int sample_map(Fx s,int left,int top) {
  if(!r_cb.c)return 0;
  R r=r_bounds(r_cb.c);
  if(empty(r))return 0;
  R box=r_bbox(r_cb.m,r);
  if(empty(box))return 0;
  int w=box.x1-box.x0,h=box.y1-box.y0;
  if(r_int(r_cb.m) && (w!=D.w || h!=D.h)) {
    float dx=(float)w/D.w,dy=(float)h/D.h;
    int x0=MAX(0,(int)(left*dx)-1),y0=MAX(0,(int)(top*dy)-1);
    int x1=MIN(w,2+(int)((left+s.w)*dx)),y1=MIN(h,2+(int)((top+s.h)*dy));
    Surf t=r_surf(x1-x0,y1-y0);
    if(!t.p)return -1;
    r_adjusted(r_cb.c,(M){1,0,0,1,-r.x0-x0,-r.y0-y0},1,0,0,&t,r_cb.fx,r_cb.nfx);
    Fx map={t.w,t.h,t.p};
    FR(y,s.h)FR(x,s.w)s.p[y*s.w+x]=r_out(fx_offset(map,0,0,(x+left+.5f)*dx-x0-.5f,(y+top+.5f)*dy-y0-.5f));
    return free(t.p),1;
  }
  float x=(float)D.w/w,y=(float)D.h/h;
  M m=mul((M){x,0,0,y,-left-box.x0*x,-top-box.y0*y},r_cb.m);
  Surf t={s.p,s.w,s.h,{0,0,s.w,s.h}};
  memset(t.p,0,(size_t)s.w*s.h*4);
  r_draw(r_cb.c,m,1,&t,r_cb.fx,r_cb.nfx);
  return 1;
}
static int sample_filter(int k,Fx s,int left,int top,float a,float b,float c) {
  if(k==F_SEAMS)return sample_seam(s,a,c,0),sample_seam(s,b,c,1),1;
  if(k==F_FACETCOLOUR)return sample_facets(s,MAX(2,(int)roundf(a*64)),b,c);
  if((k==F_TILES && !b) || ((k==F_OFFSET || k==F_DISPLACE) && !a && !b) ||
     (k==F_STRAIGHTEN && !a && !c) || ((k==F_SHEAR || k==F_POLARINV) && !a))return 1;
  Fx src=s;
  src.p=r_dup(s.p,(size_t)s.w*s.h*4);
  if(!src.p)return 0;
  int edges=roundf(c*2);
  if(k==F_OFFSET) {
    int dx=roundf(4096*a),dy=roundf(4096*b);
    if(!edges)dx=(dx%s.w+s.w)%s.w,dy=(dy%s.h+s.h)%s.h;
    FR(y,s.h) {
      int j=y-dy;
      u32 *row=s.p+y*s.w;
      if(!edges) {
        const u32 *p=src.p+(j<0?j+s.h:j)*s.w;
        memcpy(row,p+s.w-dx,dx*4),memcpy(row+dx,p,(s.w-dx)*4);
      } else FR(x,s.w) {
        int i=x-dx;
        row[x]=edges==2 && ((u32)i>=(u32)s.w || (u32)j>=(u32)s.h)?0:src.p[CL(j,0,s.h-1)*s.w+CL(i,0,s.w-1)];
      }
    }
  } else if(k==F_TILES)sample_tiles(s,src,left,top,MAX(2,(int)roundf(a*256)),b,roundf(c*100));
  else if(k==F_DISPLACE) {
    int map=sample_map(s,left,top);
    if(map<0)return free(src.p),0;
    if(map)FR(y,s.h)FR(x,s.w) {
      u32 *p=s.p+y*s.w+x;
      float mid=(*p>>24)*(128/255.f);
      *p=sample_at(src,x-2*a*(CH(*p,0)-mid),y-2*b*(CH(*p,1)-mid),edges);
    }
  } else if(k==F_SHEAR) {
    int v=b>.5f,len=v?s.w:s.h,count=v?s.h:s.w;
    FR(i,len) {
      float t=len==1?127.5f:i*255.f/(len-1);
      int j=MIN((int)t,254);
      float shift=(sample_curve[j]+(sample_curve[j+1]-sample_curve[j])*(t-j)-.5f)*count*a;
      FR(n,count) {
        int x=v?i:n,y=v?n:i;
        s.p[y*s.w+x]=sample_at(src,v?x:x-shift,v?y-shift:y,edges);
      }
    }
  } else {
    float angle=(k==F_STRAIGHTEN?a*.25f:c)*3.14159265f,co=cosf(angle),si=sinf(angle);
    float cx=(s.w-1)*.5f,cy=(s.h-1)*.5f,r=MIN(s.w,s.h)*b;
    float scale=k==F_STRAIGHTEN?1/((1+c)*(b>.5f?fabsf(co)+fabsf(si)*MAX((float)s.w/s.h,(float)s.h/s.w):1)):1;
    FR(y,s.h)FR(x,s.w) {
      float u=x-cx,v=y-cy,X=u*co+v*si,Y=v*co-u*si;
      if(k==F_STRAIGHTEN)s.p[y*s.w+x]=sample_at(src,cx+X*scale,cy+Y*scale,b>.5f?1:2);
      else {
        float k2=r*r/MAX(.25f,u*u+v*v);
        X=cx+u+(X*k2-u)*a,Y=cy+v+(Y*k2-v)*a;
        s.p[y*s.w+x]=r_out(fx_offset(src,0,0,warp_fold(X,s.w-1),warp_fold(Y,s.h-1)));
      }
    }
  }
  return free(src.p),1;
}
