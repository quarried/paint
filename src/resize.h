enum { RS_AUTO, RS_NEAREST, RS_LINEAR, RS_CUBIC, RS_LANCZOS, RS_AREA };
static int resize_method,resize_anchor=4;
static M image_resize_matrix(int w,int h,int scale) {
  if(scale)return (M){(float)w/D.w,0,0,(float)h/D.h,0,0};
  return (M){1,0,0,1,r_div((w-D.w)*(resize_anchor%3),2),r_div((h-D.h)*(resize_anchor/3),2)};
}
typedef struct { int first,n; float *weight; } ResizeTap;
static float resize_kernel(int mode,float t) {
  t=fabsf(t);
  if(mode==RS_LINEAR)return MAX(0,1-t);
  if(mode==RS_CUBIC)return t<1?1+t*t*(1.5f*t-2.5f):.5f*(2-t)*(2-t)*(1-t);
  if(t<1e-5f)return 1;
  float x=t*3.14159265f;
  return sinf(x)*sinf(x/3)*3/(x*x);
}
static ResizeTap *resize_axis(int from,int to) {
  int mode=resize_method==RS_AUTO?(from>to?RS_LANCZOS:RS_CUBIC):resize_method;
  int radius=mode==RS_LANCZOS?3:mode==RS_CUBIC?2:1;
  float span=(float)from/to,scale=MAX(1,span);
  int stride=MIN(from,(int)ceilf(2*radius*scale)+1);
  ResizeTap *t=malloc(to*(sizeof *t+stride*sizeof(float)));
  if(!t)return 0;
  float *w=(float *)(t+to);
  FR(i,to) {
    float a=(float)(i*from)/to,b=(float)((i+1)*from)/to;
    float mid=((float)((2*i+1)*from)/to-1)*.5f;
    int lo,hi;
    if(from==to)lo=i,hi=i+1;
    else if(mode==RS_AREA)lo=(int)a,hi=(int)ceilf(b);
    else lo=(int)floorf(mid-radius*scale)+1,hi=(int)ceilf(mid+radius*scale);
    int first=MAX(lo,0),n=MIN(from,hi)-first;
    t[i]=(ResizeTap){first,n,w};
    if(n==1)w[0]=1;
    else {
      double sum=0;
      FR(j,n) {
        int x=first+j;
        w[j]=mode==RS_AREA?MIN(b,x+1)-MAX(a,x):resize_kernel(mode,(x-mid)/scale);
        sum+=w[j];
      }
      float invsum=(float)(1/sum);
      FR(j,n)w[j]*=invsum;
    }
    w+=n;
  }
  return t;
}
static void resize_load(F4 *row,const Cel *src,const u8 *mask,int w,int y,float weight) {
  if(mask) {
    mask+=y*w;
    FR(i,w)row[i]+=r_all(mask[i])*weight;
    return;
  }
  if((u32)(y/TS)>=GRID(src)>>16)return;
  int gw=GRID(src)&65535;
  w=MIN(w,gw*TS);
  Tile **tiles=src->t+y/TS*gw;
  for(int x=0;x<w;x+=TS)if(tiles[x/TS]) {
    const u32 *p=tiles[x/TS]->px+y%TS*TS;
    FR(i,MIN(TS,w-x))row[x+i]+=r_in(p[i])*weight;
  }
}
static void resize_horizontal(F4 *out,const F4 *row,const ResizeTap *t,int w) {
  if(w==D.w)return (void)memcpy(out,row,w*sizeof *out);
  FR(i,D.w) {
    const F4 *p=row+t[i].first;
    F4 sum=r_all(0);
    FR(j,t[i].n)sum+=p[j]*t[i].weight[j];
    out[i]=sum;
  }
}
static int resize_store(Cel *dst,const u32 *row,int y) {
  for(int x=0;x<D.w;x+=TS) {
    int n=MIN(TS,D.w-x);
    u32 any=0;
    FR(i,n)any|=row[x+i];
    if(!any)continue;
    u32 *p=tile_own(dst,x/TS,y/TS);
    if(!p)return 0;
    memcpy(p+y%TS*TS,row+x,n*4);
  }
  return 1;
}
static int resize_nearest(Cel *dst,const Cel *src,u8 *d,const u8 *s,int w,int h,const int *rows) {
  int *col=malloc(D.w*sizeof *col);
  u32 *row=dst?malloc(D.w*4):0;
  if(!col || (dst && !row))return free(col),free(row),0;
  FR(x,D.w)col[x]=(2*x+1)*w/(2*D.w);
  int prev=-1,ok=1;
  FR(y,D.h) {
    int j=(2*y+1)*h/(2*D.h);
    if(d) {
      if(prev==j)memcpy(d+y*D.w,d+(y-1)*D.w,D.w);
      else FR(x,D.w)d[y*D.w+x]=s[j*w+col[x]];
    } else {
      if(rows[j/TS]==rows[j/TS+1])continue;
      if(prev!=j) {
        int gw=GRID(src)&65535;
        Tile **tiles=src->t+(j/TS)*gw;
        FR(x,D.w) {
          int i=col[x];
          const Tile *t=i/TS<gw?tiles[i/TS]:0;
          row[x]=t?t->px[j%TS*TS+i%TS]:0;
        }
      }
      if(!resize_store(dst,row,y)) { ok=0;break; }
    }
    prev=j;
  }
  return free(col),free(row),ok;
}
static int resize_pixels(Cel *dst,const Cel *src,u8 *d,const u8 *s,int w,int h) {
  int rows[IMG_MAX/TS+1];
  if(src) {
    int gw=GRID(src)&65535,gh=GRID(src)>>16,n=(h+TS-1)/TS;
    rows[0]=0;
    FR(i,n) {
      rows[i+1]=rows[i];
      if(i<gh)FR(j,gw)if(src->t[i*gw+j]) { rows[i+1]++;break; }
    }
    if(!rows[n])return 1;
  }
  if(resize_method==RS_NEAREST || (w==D.w && h==D.h))return resize_nearest(dst,src,d,s,w,h,rows);
  ResizeTap *tx=resize_axis(w,D.w),*ty=resize_axis(h,D.h);
  int ring=h<D.h?6:0;
  F4 *line=malloc((w+(ring+1)*D.w)*sizeof(F4)+D.w*sizeof(u32));
  int ok=tx && ty && line;
  if(ok) {
    F4 *out=line+w,*cache=out+D.w;
    int last=-1;
    FR(y,D.h) {
      const ResizeTap *v=ty+y;
      if(src && rows[(v->first+v->n-1)/TS+1]==rows[v->first/TS])continue;
      if(!ring) {
        memset(line,0,w*sizeof *line);
        FR(j,v->n)resize_load(line,src,s,w,v->first+j,v->weight[j]);
        resize_horizontal(out,line,tx,w);
      } else {
        memset(out,0,D.w*sizeof *out);
        FR(j,v->n) {
          int r=v->first+j;
          F4 *buf=cache+(r%ring)*D.w;
          if(r>last) {
            memset(line,0,w*sizeof *line);
            resize_load(line,src,s,w,r,1),resize_horizontal(buf,line,tx,w);
            last=r;
          }
          float a=v->weight[j];
          FR(x,D.w)out[x]+=buf[x]*a;
        }
      }
      if(d)FR(x,D.w)d[y*D.w+x]=r_out(out[x])>>24;
      else {
        u32 *row=(u32 *)(cache+ring*D.w);
        FR(x,D.w)row[x]=r_out(r_min(out[x],r_all(out[x][3])));
        if(!resize_store(dst,row,y)) { ok=0;break; }
      }
    }
  }
  return free(line),free(tx),free(ty),ok;
}
static int image_rescale(Cel *dst,const Cel *src,int oldw,int oldh) {
  return resize_pixels(dst,src,0,0,oldw,oldh);
}
static int image_rescale_mask(u8 *dst,const u8 *src,int oldw,int oldh) {
  return resize_pixels(0,0,dst,src,oldw,oldh);
}
