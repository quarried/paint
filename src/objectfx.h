static int obj_ink(int k) { return k==F_STICKER || k==F_INSHADOW || k==F_LONGSHADOW || k==F_KEYCOLOUR; }
static int obj_pad(int k,float a,float b,float c) {
  switch(k) {
  case F_FEATHER:return 3*(int)ceilf(a*60);
  case F_SHIFTEDGE:return 2+(int)ceilf(fabsf(a)*64+b*12);
  case F_STICKER:return 2+(int)ceilf(a*96+b*48+c*12);
  case F_INSHADOW:return 2+(int)ceilf(a*96)+3*(int)ceilf(c*60);
  case F_LONGSHADOW:return 2+(int)ceilf(a*384);
  case F_BEVEL:return 2+(int)ceilf(a*64);
  case F_REFLECT:case F_ISLANDS:return -1;
  case F_DEFRINGE:return 1+(int)ceilf(a*48);
  case F_AAEDGE:return 2;
  case F_DUST:return 2*MAX(1,(int)roundf(a*6));
  case F_MINIMUM:case F_MAXIMUM:return MAX(1,(int)roundf(a*64));
  default:return 0;
  }
}
static void obj_alpha(Fx s,int k,float a,float b,float c) {
  int key=k==F_KEYCOLOUR;
  F4 matte=k==F_WALPHA?r_all(255):key?r_in(FX_COL[0]):r_all(0);
  float lo=MAX(0.f,a-b*.5f),hi=MIN(1.f,a+b*.5f),gain=1/MAX(.00001f,key?b:1-a);
  FR(i,s.w*s.h) {
    if(!s.p[i])continue;
    F4 p=r_in(s.p[i]);float al=p[3],u=al/255;
    if(k==F_ALPHACUT) {
      float v=b?fx_smooth((u-lo)/(hi-lo)):al>=roundf(255*a);
      s.p[i]=r_out(p*(1+c*(v/u-1)));
    } else {
      F4 d=p-matte*u;
      float x=MAX(r_hi(d),-r_lo(d))/al;
      float t=fx_sat((x-a)*gain);
      if(t==1)continue;
      F4 v=p*t+d*((1-t)*(key?c:b));
      v=r_min(v,r_all(al*t)),v[3]=al*t;
      v=r_max(v,r_all(0));
      s.p[i]=r_out(key?v:p+(v-p)*c);
    }
  }
}
static int obj_smooth(Fx s,float a,float b) {
  if(!a)return 1;
  Fx t={s.w,s.h,.p=r_dup(s.p,(size_t)s.w*s.h*4)};
  if(!t.p)return 0;
  FR(y,s.h)FR(x,s.w) {
    int i=y*s.w+x;
    F4 l=fx_get(t,x-1,y),r=fx_get(t,x+1,y),u=fx_get(t,x,y-1),d=fx_get(t,x,y+1);
    if(r_hi(r_max(l,r_max(r,r_max(u,d)))-r_min(l,r_min(r,r_min(u,d))))<b*255 &&
       MAX(MAX(l[3],r[3]),MAX(u[3],d[3]))-MIN(MIN(l[3],r[3]),MIN(u[3],d[3]))<b*255)continue;
    F4 v=fx_get(t,x+1,y+1)-fx_get(t,x-1,y-1),w=fx_get(t,x+1,y-1)-fx_get(t,x-1,y+1);
    F4 gx=v+w+(r-l)*2,gy=v-w+(d-u)*2,z=gx*gx+gy*gy;
    int j=0;
    for(int q=1;q<4;q++)if(z[q]>z[j])j=q;
    float dx=gx[j],dy=gy[j],g=z[j];
    if(!dx||!dy||g<1)continue;
    float m=fx_sat(2.5f*fabsf(dx*dy)/g)*a,k=.8f/sqrtf(g);
    F4 p=r_in(t.p[i]),q=fx_offset(t,x,y,-dy*k,dx*k)+fx_offset(t,x,y,dy*k,-dx*k);
    s.p[i]=r_out(p+(q*.5f-p)*m);
  }
  return free(t.p),1;
}
static int obj_blur(Fx s,int k,float a,float b,float c) {
  int shadow=k==F_INSHADOW;
  if(!shadow && (!a||!b))return 1;
  Fx t={s.w,s.h,.p=r_dup(s.p,(size_t)s.w*s.h*4)};
  if(!t.p)return 0;
  if(!fx_blur(t,(shadow?c:a)*60))return free(t.p),0;
  float dx=-cosf(b*3.14159265f)*a*96,dy=-sinf(b*3.14159265f)*a*96;
  F4 ink=r_in(premul(FX_COL[0]));
  FR(y,s.h)FR(x,s.w) {
    int i=y*s.w+x;
    F4 p=r_in(s.p[i]),q=r_in(t.p[i]);float al=p[3];
    if(shadow) {
      if(!al)continue;
      float m=x+dx<0||x+dx>=s.w||y+dy<0||y+dy>=s.h?0:fx_offset(t,x,y,dx,dy)[3];
      float shade=fx_sat(1-m/al);
      s.p[i]=r_out(p+(ink*al-p*ink[3])*(shade/255));
    } else {
      if(c>.5f && q[3]>=al)continue;
      if(al && al>=q[3])q=p*(q[3]/al);
      s.p[i]=r_out(p+(q-p)*b);
    }
  }
  return free(t.p),1;
}
static int obj_specks(Fx s,int limit,int cut,int corners) {
  int w=s.w,n=w*s.h;
  u8 *keep=calloc((n+7)/8,1);
  if(!keep)return 0;
  struct { int i;u32 p; } q[2048];
  u32 min=(u32)cut<<24;
  FR(i,n) {
    if(s.p[i]<min || keep[i>>3]&(1<<(i&7)))continue;
    int len=1,large=0;
    q[0].i=i,q[0].p=s.p[i],s.p[i]=0;
    for(int j=0;j<len && !large;j++) {
      int u=q[j].i,x=u%w;
      for(int v=u-w;v<=u+w && !large;v+=w) {
        if((unsigned)v>=(unsigned)n)continue;
        int side=corners || v==u;
        for(int m=v-(side&&x);m<=v+(side&&x+1<w);m++) {
          if(s.p[m]<min)continue;
          if(len==limit || keep[m>>3]&(1<<(m&7))) {large=1;break;}
          q[len].i=m,q[len++].p=s.p[m],s.p[m]=0;
        }
      }
    }
    if(large)FR(j,len) {
      int u=q[j].i;
      s.p[u]=q[j].p,keep[u>>3]|=1<<(u&7);
    }
  }
  return free(keep),1;
}
static inline u32 obj_max(u32 a,u32 b) {
  B4 i,j;
  memcpy(&i,&a,4),memcpy(&j,&b,4);
  i^=(i^j)&(B4)(i<j);
  return memcpy(&a,&i,4),a;
}
static inline u32 obj_rank(u32 a,u32 b,u32 c,u32 d,u32 e) {
  u32 x=obj_max(a,b),y=obj_max(d,e);
  u32 l=obj_max(a^b^x,d^e^y),h=x^y^obj_max(x,y),u=obj_max(l,h);
  return obj_max(l^h^u,u^c^obj_max(u,c));
}
static int obj_dust(Fx s,int r,int threshold,float strength) {
  if(!strength || threshold==255)return 1;
  int w=s.w,h=s.h,span=2*r+1,m=(r+1)/2,row=0;
  u32 *ring=malloc((size_t)w*MIN(span,h)*4);
  if(!ring)return 0;
  FR(y,h) {
    for(;row<h && row<=y+r;row++) {
      u32 *p=s.p+row*w,*t=ring+row%span*w;
      FR(x,w)t[x]=obj_rank(p[MAX(x-r,0)],p[MAX(x-m,0)],p[x],p[MIN(x+m,w-1)],p[MIN(x+r,w-1)]);
    }
    u32 *a=ring+MAX(0,y-r)%span*w,*b=ring+MAX(0,y-m)%span*w,*c=ring+y%span*w;
    u32 *d=ring+MIN(h-1,y+m)%span*w,*e=ring+MIN(h-1,y+r)%span*w,*p=s.p+y*w;
    FR(x,w)if(p[x]) {
      u32 u=p[x],v=obj_rank(a[x],b[x],c[x],d[x],e[x]);
      if(u==v || !v)continue;
      u32 f=(u>>24)==255?u:unpremul(u),g=(v>>24)==255?v:unpremul(v);
      u32 hi=obj_max(f,g),diff=hi-(hi^f^g);
      int delta=(int)MAX(CH(diff,0),MAX(CH(diff,1),CH(diff,2)))-threshold;
      if(delta<=0)continue;
      F4 dy=r_in(a[x])-r_in(e[x]),dx=r_in(c[MAX(0,x-r)])-r_in(c[MIN(w-1,x+r)]);
      F4 edge=r_max(r_max(dx,-dx),r_max(dy,-dy));
      float blend=strength*fx_smooth(delta/(1+2*MAX(r_hi(edge),edge[3])));
      if((u>>24)!=255)v=premul((g&0xffffff)|(u&0xff000000));
      else v=g|0xff000000;
      p[x]=blend==1?v:r_out(r_in(u)*(1-blend)+r_in(v)*blend);
    }
  }
  return free(ring),1;
}
static void obj_line(u32 *p,int n,int r,u32 *out) {
  int span=2*r+1;
  u32 *l=p+n,*h=l+n;
  for(int i=0;i<n;i+=span) {
    int end=MIN(n,i+span);
    u32 a=0,b=0;
    for(int j=i,k=end-1;j<end;j++,k--)l[j]=a=obj_max(a,p[j]),h[k]=b=obj_max(b,p[k]);
  }
  int tail=(n-1)/span*span;
  FR(i,n)out[i]=i<=r?l[MIN(n-1,i+r)]:i-r>=tail?h[i-r]:obj_max(h[i-r],l[MIN(n-1,i+r)]);
}
static int obj_extrema(Fx s,int radius,float strength,int alpha,int minimum) {
  if(!strength)return 1;
  int n=MAX(s.w,s.h);
  u32 *p=malloc(((size_t)s.w*s.h+4*n)*4);
  if(!p)return 0;
  u32 *out=p+3*n,*tmp=out+n,flip=minimum?~0u:0;
  FR(y,s.h) {
    FR(x,s.w) {
      u32 c=s.p[y*s.w+x];
      p[x]=((c>>24)==255?c:c?unpremul(c):flip&0xffffff)^flip;
    }
    obj_line(p,s.w,radius,tmp+y*s.w);
  }
  FR(x,s.w) {
    FR(y,s.h)p[y]=tmp[y*s.w+x];
    obj_line(p,s.h,radius,out);
    FR(y,s.h) {
      int i=y*s.w+x;
      u32 v=out[y]^flip,o=s.p[i];
      if(!alpha)v=(v&0xffffff)|(o&0xff000000u);
      if((v>>24)!=255)v=premul(v);
      if(o!=v)s.p[i]=strength==1?v:r_out(r_in(o)*(1-strength)+r_in(v)*strength);
    }
  }
  return free(p),1;
}
static int *obj_near(Fx s,int cut,int inverse) {
  int w=s.w,h=s.h;
  int *map=malloc(((size_t)w*h+4*h)*sizeof(int));
  if(!map)return 0;
  FR(y,h) {
    int *r=map+y*w,left=-1,right=w*2;
    FR(x,w) {
      if(((int)(s.p[y*w+x]>>24)>=cut)^inverse)left=x;
      r[x]=left;
    }
    for(int x=w-1;x>=0;x--) {
      if(r[x]==x)right=x;
      else if(right<w && (r[x]<0 || right-x<x-r[x]))r[x]=right;
    }
  }
  int *row=map+w*h,*cost=row+h,*site=cost+h;
  float *at=(float *)(site+h);
  FR(x,w) {
    int n=0;
    FR(y,h) {
      int j=map[y*w+x];
      if(j<0)continue;
      int d=(j-x)*(j-x);
      float cross=0;
      while(n) {
        int u=row[n-1];
        cross=.5f*((float)(d-cost[n-1])/(y-u)+(y+u));
        if(n==1 || cross>at[n-1])break;
        n--;
      }
      row[n]=y,cost[n]=d,site[n]=y*w+j,at[n++]=cross;
    }
    if(n) {
      int j=0;
      FR(y,h) {
        while(j+1<n && at[j+1]<y)j++;
        map[y*w+x]=site[j];
      }
    }
  }
  return map;
}
static void obj_bevel(Fx s,float *height,float angle,float depth) {
  float dx=-cosf(angle*3.14159265f)*depth,dy=-sinf(angle*3.14159265f)*depth;
  int w=s.w;
  FR(y,s.h)FR(x,w) {
    int i=y*w+x;
    if(!s.p[i])continue;
    float l=x?height[i-1]:0,r=x+1<w?height[i+1]:0;
    float t=y?height[i-w]:0,b=y+1<s.h?height[i+w]:0;
    float tl=x&&y?height[i-w-1]:0,tr=x+1<w&&y?height[i-w+1]:0;
    float bl=x&&y+1<s.h?height[i+w-1]:0,br=x+1<w&&y+1<s.h?height[i+w+1]:0;
    float gx=2*(r-l)+tr-tl+br-bl,gy=2*(b-t)+bl-tl+br-tr;
    float f=(gx*dx+gy*dy)/sqrtf(64+gx*gx+gy*gy);
    if(!f)continue;
    F4 p=r_in(s.p[i]),q=p*(1-fabsf(f))+p[3]*MAX(f,0.f);
    q[3]=p[3],s.p[i]=r_out(q);
  }
}
static int obj_edge(Fx s,int k,float a,float b,float c) {
  int sticker=k==F_STICKER,bevel=k==F_BEVEL,fringe=k==F_DEFRINGE;
  if(!sticker && (!a||!c))return 1;
  int inside=bevel||a<0,cut=fringe?MAX(1,(int)roundf(b*255)):sticker?8:128;
  int *map=obj_near(s,cut,inside);
  u32 *out=(u32 *)map;
  if(!map)return 0;
  float radius=sticker?a*96:fringe?a*48:fabsf(a)*64;
  float gap=b*48,falloff=1/(1+24*(sticker?c:b));
  F4 ink=r_in(premul(FX_COL[0]));
  FR(y,s.h)FR(x,s.w) {
    int i=y*s.w+x,j=map[i];
    if(!bevel)out[i]=s.p[i];
    if(!inside && j<0)continue;
    int u=j%s.w-x,v=j/s.w-y;
    float d=j<0?1e6f:sqrtf((float)(u*u+v*v));
    float w=j<0?0:(s.p[j]>>24)/255.f;
    if(inside) {
      float edge=MIN(MIN(x+1,s.w-x),MIN(y+1,s.h-y));
      if(edge<=d)d=edge,w=0;
    }
    F4 p=r_in(s.p[i]);
    if(bevel) {
      float l=CL(d+w-.5f,0.f,radius);
      ((float *)map)[i]=l*(2-l/radius);
    } else if(sticker) {
      float z=d+.5f-w;
      float mask=fx_sat(.5f+(gap+radius-z)*falloff);
      if(gap>0)mask-=fx_sat(.5f+(gap-z)*falloff);
      if(mask>0)out[i]=r_out(p+ink*(mask*(1-p[3]/255)));
    } else if(fringe) {
      if(!p[3] || p[3]>=cut || d>radius)continue;
      F4 v=fx_color(fx_straight(r_in(s.p[j])),p[3]);
      out[i]=r_out(p+(v-p)*c);
    } else if(inside) {
      if(!p[3])continue;
      float al=fx_sat(.5f+(d+w-.5f-radius)*falloff)*255;
      if(al<p[3])out[i]=r_out(p*(1-c*(1-al/p[3])));
    } else if(p[3]<255) {
      float al=fx_sat(.5f+(radius+w-.5f-d)*falloff)*255;
      if(al>p[3])out[i]=r_out(p+fx_color(fx_straight(r_in(s.p[j])),(al-p[3])*c));
    }
  }
  if(bevel)obj_bevel(s,(float *)map,b,c);
  else memcpy(s.p,out,(size_t)s.w*s.h*4);
  return free(map),1;
}
static int obj_shadow(Fx s,float a,float b,float c) {
  int w=s.w,h=s.h;
  u16 *p=malloc((size_t)w*h*2);
  if(!p)return 0;
  FR(i,w*h)p[i]=(s.p[i]>>24)*257;
  float dx=cosf(b*3.14159265f),dy=sinf(b*3.14159265f);
  int vert=fabsf(dx)<fabsf(dy),reverse=(vert?dy:dx)>0;
  float m=MAX(fabsf(dx),fabsf(dy));
  int n=MAX(1,(int)roundf(m*a*384));
  for(int len=1;len<=n;len*=2) {
    int step=MIN(len,n+1-len),along=reverse?step:-step;
    float side=(vert?dx:dy)*step/m,loss=c*65535*step/n;
    int across=(int)floorf(side);
    float f=side-across;
    FR(j,h) {
      int y=dy>0?h-j-1:j,v=y-(vert?along:across);
      if((unsigned)v>=(unsigned)h && (unsigned)(v-!vert)>=(unsigned)h)continue;
      FR(i,w) {
        int x=dx>0?w-i-1:i,u=x-(vert?across:along);
        int z=y*w+x,t=v*w+u;
        float q=(unsigned)u<(unsigned)w&&(unsigned)v<(unsigned)h?p[t]*(1-f):0;
        if(f && (unsigned)(u-vert)<(unsigned)w && (unsigned)(v-!vert)<(unsigned)h)q+=f*p[t-(vert?1:w)];
        if(q-loss>p[z])p[z]=(u16)(q-loss+.5f);
      }
    }
  }
  F4 ink=r_in(premul(FX_COL[0]));
  FR(i,w*h)if(p[i]&&(s.p[i]>>24)!=255) {
    F4 v=r_in(s.p[i]);
    s.p[i]=r_out(v+ink*((255-v[3])*p[i]/(255.f*65535)));
  }
  return free(p),1;
}
static void obj_reflect(Fx s,float a,float b,float c) {
  int n=s.w*s.h,lo=0;
  while(n&&!s.p[n-1])n--;
  if(!n || !c)return;
  int bottom=(n-1)/s.w+1,y=bottom+(int)roundf(b*160);
  if(y>=s.h)return;
  while(!s.p[lo])lo++;
  int h=bottom-lo/s.w,len=MAX(1,(int)roundf(h*a));
  FR(i,MIN(len,s.h-y)) {
    int start=i*h,end=start+h;
    float gain=c*(len-i)/(len*(float)h);
    FR(x,s.w) {
      F4 sum=r_all(0);
      for(int j=start/len;j*len<end;j++)
        sum+=r_in(s.p[(bottom-j-1)*s.w+x])*(float)(MIN(end,(j+1)*len)-MAX(start,j*len));
      s.p[(y+i)*s.w+x]=r_out(sum*gain);
    }
  }
}
static int obj_filter(int k,Fx s,int left,int top,float a,float b,float c) {
  if(!s.p || s.w<=0 || s.h<=0)return 0;
  switch(k) {
  case F_ALPHACUT:case F_WALPHA:case F_BALPHA:case F_KEYCOLOUR:obj_alpha(s,k,a,b,c);break;
  case F_DUST:return obj_dust(s,MAX(1,(int)roundf(a*6)),(int)roundf(b*255),c);
  case F_FEATHER:case F_INSHADOW:return obj_blur(s,k,a,b,c);
  case F_SHIFTEDGE:case F_STICKER:case F_DEFRINGE:case F_BEVEL:return obj_edge(s,k,a,b,c);
  case F_ISLANDS:return obj_specks(s,CL((int)roundf(a*2048),1,2048),MAX(1,(int)roundf(b*255)),c>.5f);
  case F_MINIMUM:case F_MAXIMUM:return obj_extrema(s,MAX(1,(int)roundf(a*64)),b,c>.5f,k==F_MINIMUM);
  case F_AAEDGE:return obj_smooth(s,a,b);
  case F_LONGSHADOW:return obj_shadow(s,a,b,c);
  case F_REFLECT:obj_reflect(s,a,b,c);break;
  default:return 0;
  }
  return 1;
}
