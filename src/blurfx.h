static V blur_center={.5f,.5f};
static int blur_ink(int k) { (void)k;return 0; }
static int blur_pad(int k,float a,float b,float c) {
  switch(k) {
    case F_BOXBLUR:return ceilf(128*a);
    case F_SURFACE:return roundf(64*a);
    case F_SMARTBLUR:return roundf(32*a)+(c>.5f);
    case F_LENSBLUR:case F_BOKEH:return roundf(60*a);
    case F_SHAPEBLUR:return roundf(48*a);
    case F_SPINBLUR:return -1;
    case F_PATHBLUR:return ceilf(90.51f*a);
    case F_FRAGMENT:return ceilf(100*a);
    case F_SKETCHBLUR:return roundf(48*a)+ceilf(2*c);
    case F_FIELD:a=MAX(a,b);break;
  }
  return 3*(int)ceilf(48*a);
}
static inline I4 bf_int(u32 p) {
  B4 v;memcpy(&v,&p,4);return __builtin_convertvector(v,I4);
}
static int bf_focus(int k,Fx s,int left,int top,float a,float b,float c) {
  int w=s.w,h=s.h,box=k==F_BOXBLUR,r=roundf(128*128*a);
  int pad=box?1+r/128:49;
  I4 *buf=malloc((MAX(w,h)+2*pad+1)*sizeof *buf);
  u16 *map=box?0:malloc((size_t)w*h*sizeof *map);
  if(!buf || (!box && !map))return free(buf),free(map),0;
  if(map) {
    float co=cosf(c*3.14159265f),si=sinf(c*3.14159265f),cx=blur_center.x*D.w-.5f-left,cy=blur_center.y*D.h-.5f-top;
    float span=MAX(1,fabsf(co)*D.w+fabsf(si)*D.h),unit=2.f/MIN(D.w,D.h),ratio=exp2f(c);
    FR(y,h)FR(x,w) {
      float u=x-cx,v=y-cy,z;
      if(k==F_FIELD)z=a+(b-a)*fx_smooth(.5f+(u*co+v*si)/span);
      else {
        float d=k==F_TILT?fabsf(v*co-u*si):sqrtf(u*u/ratio+v*v*ratio);
        z=a*fx_smooth((d*unit-b*.9f)/.55f);
      }
      map[y*w+x]=roundf(6144*z);
    }
  }
  I4 *p=buf+pad;p[0]=(I4){0};
  FR(pass,box?2:6) {
    int vert=pass&1,n=vert?h:w,stride=vert?w:1;
    FR(i,vert?w:h) {
      int start=vert?i:i*w;
      FR(j,n)p[j+1]=p[j]+bf_int(s.p[start+j*stride]);
      I4 first=p[1],last=p[n]-p[n-1];
      for(int j=1;j<=pad;j++)p[-j]=first*(-j),p[n+j]=p[n]+last*j;
      if(box && !(r&127)) {
        int e=r/128;
        FR(j,n)s.p[start+j*stride]=r_out(__builtin_convertvector(p[j+e+1]-p[j-e],F4)*(1.f/(2*e+1)));
        continue;
      }
      FR(j,n) {
        int t=start+j*stride,f=box?r:map[t];
        if(!f)continue;
        int e=f/128,lo=j-e,hi=j+e+1;
        I4 sum=(p[hi]-p[lo])*128+(p[lo]-p[lo-1]+p[hi+1]-p[hi])*(f&127);
        s.p[t]=r_out(__builtin_convertvector(sum,F4)*(1.f/(2*f+128)));
      }
    }
  }
  return free(buf),free(map),1;
}
static inline float bf_match(F4 a,F4 b,float threshold,int smart) {
  F4 d=a-b;d*=d;
  float x=smart?r_hi(d):r_lum(d);
  float v=fx_sat(1-x*threshold);
  return smart?v*v:v;
}
static inline F4 bf_channel(I4 p,int shift) {
  return __builtin_convertvector((p>>shift)&255,F4);
}
static inline F4 bf_weights(I4 x,I4 y,float threshold,int smart) {
  F4 a=bf_channel(x,0)-bf_channel(y,0),b=bf_channel(x,8)-bf_channel(y,8),c=bf_channel(x,16)-bf_channel(y,16);
  a*=a,b*=b,c*=c;
  F4 t=smart?r_max(a,r_max(b,c)):a*.299f+b*.587f+c*.114f;
  t=r_max(1-t*threshold,r_all(0));
  return smart?t*t:t;
}
static inline F4 bf_mix(I4 p,I4 l,I4 r,F4 a,F4 b,int shift) {
  return bf_channel(p,shift)*2+bf_channel(l,shift)*a+bf_channel(r,shift)*b;
}
static int bf_surface(Fx s,int r,float b,int smart,int edges) {
  int w=s.w,h=s.h;
  u32 *p=malloc((size_t)w*h*4);if(!p)return 0;
  float threshold=1/MAX(1.f,65025*b*b);
  for(int step=1;r>0;step*=2) {
    int e=MIN(step,r);r-=e;
    FR(axis,2) {
      int dx=axis?0:e,dy=axis?e:0;
      FR(y,h)for(int x=0;x<w;) {
        int i=y*w+x;
        if(x<dx || x+dx+4>w) {
          F4 v=r_in(s.p[i]),l=fx_get(s,x-dx,y-dy),u=fx_get(s,x+dx,y+dy);
          float a=bf_match(v,l,threshold,smart),c=bf_match(v,u,threshold,smart);
          p[i]=r_out(fx_color(fx_straight(v*2+l*a+u*c),v[3]));
          x++;continue;
        }
        I4 v,l,u;
        memcpy(&v,s.p+i,16),memcpy(&l,s.p+MAX(0,y-dy)*w+x-dx,16),memcpy(&u,s.p+MIN(h-1,y+dy)*w+x+dx,16);
        F4 a=bf_weights(v,l,threshold,smart),c=bf_weights(v,u,threshold,smart);
        F4 scale=255/r_max(r_all(1),bf_mix(v,l,u,a,c,24)),alpha=bf_channel(v,24)/255;
        I4 z=v&~0xffffff;
        for(int k=0;k<24;k+=8) {
          F4 rgb=r_min(bf_mix(v,l,u,a,c,k)*scale,r_all(255));
          z|=__builtin_convertvector(rgb*alpha+.5f,I4)<<k;
        }
        memcpy(p+i,&z,16),x+=4;
      }
      u32 *tmp=p;p=s.p;s.p=tmp;
    }
  }
  if(edges) {
    FR(y,h)FR(x,w) {
      F4 v=r_in(s.p[y*w+x]);
      float a=bf_match(fx_get(s,x-1,y),fx_get(s,x+1,y),threshold,1);
      float z=bf_match(fx_get(s,x,y-1),fx_get(s,x,y+1),threshold,1);
      p[y*w+x]=r_out(fx_color(r_all(255*(1-a*z)),v[3]));
    }
    memcpy(s.p,p,(size_t)w*h*4);
  }
  return free(p),1;
}
typedef u32 BlurSum __attribute__((vector_size(16)));
typedef struct { int y,l,h; } BlurSpan;
static int bf_spans(BlurSpan *sp,int k,int r,float b,float c) {
  V p[24];
  int n=roundf(b*12),star=k==F_SHAPEBLUR,m=0;
  n=CL(n,3,12)*(star?2:1);
  FR(i,n) {
    float angle=6.2831853f*i/n,d=(r+.5f)*(star && (i&1)?1-.9f*c:1);
    p[i]=(V){sinf(angle)*d,-cosf(angle)*d};
  }
  for(int y=-r;y<=r;y++) {
    if(k==F_BOKEH) {
      int e=sqrtf((r+.5f)*(r+.5f)-y*y);
      sp[m++]=(BlurSpan){y,-e,e+1};
      continue;
    }
    int cut[24],cnt=0;
    FR(i,n) {
      V a=p[i],u=p[(i+1)%n];
      if((a.y>y)==(u.y>y))continue;
      int x=ceilf(a.x+(u.x-a.x)*(y-a.y)/(u.y-a.y)),j=cnt++;
      while(j && cut[j-1]>x)cut[j]=cut[j-1],j--;
      cut[j]=x;
    }
    for(int j=0;j+1<cnt;j+=2)if(cut[j+1]>cut[j])sp[m++]=(BlurSpan){y,cut[j],cut[j+1]};
  }
  return m;
}
static int bf_aperture(Fx s,int k,int r,float b,float c) {
  int w=s.w,h=s.h,rows=MIN(2*r+1,h),n=w+2*r+1,area=0;
  BlurSpan *sp=malloc((2*r+1)*12*sizeof *sp);
  BlurSum *buf=malloc(((size_t)n*rows+w)*sizeof *buf);
  u8 *rev=malloc(65536);
  if(!sp || !buf || !rev)return free(sp),free(buf),free(rev),0;
  int count=bf_spans(sp,k,r,b,c);
  FR(i,count)area+=sp[i].h-sp[i].l;
  float gamma=k==F_BOKEH?MAX(1.f,b*5):k==F_LENSBLUR?2.2f:1;
  float boost=k==F_SHAPEBLUR?0:c*3;
  int lut[256];
  FR(i,256) {
    float t=i/255.f,v=.96f*powf(t,gamma)+.04f*t;
    lut[i]=roundf(65535*(v+boost*fx_smooth((t-.8f)*5))/(1+boost));
  }
  for(int i=0,j=0;i<65536;i++) {
    while(j<255 && 2*i>lut[j]+lut[j+1])j++;
    rev[i]=j;
  }
  BlurSum *sum=buf+n*rows;
  int next=0;
  FR(y,h) {
    while(next<h && next<=y+r) {
      BlurSum *row=buf+next%rows*n;
      row[0]=(BlurSum){0};
      FR(x,n-1) {
        u32 p=unpremul(s.p[next*w+CL(x-r,0,w-1)]),a=p>>24;
        BlurSum z={lut[CH(p,0)],lut[CH(p,1)],lut[CH(p,2)],65535};
        row[x+1]=row[x]+(z*a+127u)/255u;
      }
      next++;
    }
    memset(sum,0,w*sizeof *sum);
    FR(i,count) {
      BlurSpan e=sp[i];BlurSum *p=buf+CL(y+e.y,0,h-1)%rows*n+r;
      FR(x,w)sum[x]+=p[x+e.h]-p[x+e.l];
    }
    FR(x,w) {
      BlurSum z=sum[x];u32 a=z[3];
      if(!a){s.p[y*w+x]=0;continue;}
      float f=65535.f/a;
      u32 p=RGBA(rev[(int)(z[0]*f+.5f)],rev[(int)(z[1]*f+.5f)],rev[(int)(z[2]*f+.5f)],(a+area*257/2)/(area*257));
      s.p[y*w+x]=premul(p);
    }
  }
  return free(rev),free(sp),free(buf),1;
}
static int bf_spin(Fx s,float a,float b,float c) {
  int w=s.w,h=s.h,n=2;
  float cx=(w-1)*(.5f+.5f*b),cy=(h-1)*(.5f+.5f*c),angle=a*3.14159265f;
  while(n<512 && n<angle*MAX(w,h))n*=2;
  u32 *base=s.p,*p=malloc((size_t)w*h*4);if(!p)return 0;
  for(;n>=2;n/=2) {
    float si=sinf(angle/(2*n)),co=cosf(angle/(2*n))-1;
    FR(y,h)FR(x,w) {
      float u=x-cx,v=y-cy;
      F4 t=fx_offset(s,x,y,u*co-v*si,v*co+u*si)+fx_offset(s,x,y,u*co+v*si,v*co-u*si);
      p[y*w+x]=r_out(t*.5f);
    }
    u32 *q=s.p;s.p=p;p=q;
  }
  if(base!=s.p)memcpy(base,s.p,(size_t)w*h*4),p=s.p;
  return free(p),1;
}
static int bf_trail(Fx s,int k,float a,float b,float c) {
  int frag=k==F_FRAGMENT,n=frag?CL((int)roundf(b*16),2,16):CL((int)ceilf(a*128),2,128);
  float angle=(frag?c:b)*3.14159265f,co=cosf(angle),si=sinf(angle);
  int w=s.w,h=s.h,m=0;
  struct { int x,y,weight; } tap[512];
  FR(i,n) {
    float t=(i+.5f)/n-.5f,u=t*a*128,v=c*a*128*(2*t*t-1.f/6);
    if(frag)u=a*100*cosf(i*6.2831853f/n),v=a*100*sinf(i*6.2831853f/n);
    float x=u*co-v*si,y=u*si+v*co;
    int ix=floorf(x),iy=floorf(y),fx=roundf((x-ix)*128),fy=roundf((y-iy)*128);
    FR(j,4) {
      int weight=(j&1?fx:128-fx)*(j&2?fy:128-fy);
      if(!weight)continue;
      int dx=ix+(j&1),dy=iy+(j>>1),l=0;
      while(l<m && (tap[l].x!=dx || tap[l].y!=dy))l++;
      if(l==m)m++,tap[l].x=dx,tap[l].y=dy,tap[l].weight=0;
      tap[l].weight+=weight;
    }
  }
  u32 *p=r_dup(s.p,(size_t)w*h*4);I4 *sum=malloc(w*sizeof *sum);
  if(!p || !sum)return free(p),free(sum),0;
  FR(y,h) {
    memset(sum,0,w*sizeof *sum);
    FR(j,m) {
      u32 *row=p+CL(y+tap[j].y,0,h-1)*w;
      int d=tap[j].x,v=tap[j].weight,x=0;
      for(;x<MIN(-d,w);x++)sum[x]+=bf_int(row[0])*v;
      for(;x<MIN(w-d,w);x++)sum[x]+=bf_int(row[x+d])*v;
      for(;x<w;x++)sum[x]+=bf_int(row[w-1])*v;
    }
    FR(x,w)s.p[y*w+x]=r_out(__builtin_convertvector(sum[x],F4)*(1.f/(n*16384)));
  }
  return free(sum),free(p),1;
}
static inline void bf_swap(I4 *a,I4 *b) {
  I4 x=*a,y=*b,m=x<y;*a=(m&x)|(~m&y),*b=(m&y)|(~m&x);
}
static inline void bf_sort4(I4 *p) {
  bf_swap(p,p+1),bf_swap(p+2,p+3),bf_swap(p,p+2),bf_swap(p+1,p+3),bf_swap(p+1,p+2);
}
static inline void bf_sort8(I4 *p) {
  bf_sort4(p),bf_sort4(p+4);
  FR(j,4)bf_swap(p+j,p+7-j);
  FR(i,2) {
    I4 *q=p+4*i;
    bf_swap(q,q+2),bf_swap(q+1,q+3),bf_swap(q,q+1),bf_swap(q+2,q+3);
  }
}
static int bf_sketch(Fx s,int left,int top,int r,float b,float c) {
  int w=s.w,h=s.h;
  u32 *p=malloc((size_t)w*h*4);if(!p)return 0;
  enum { N=15 };
  int dx[32][N],dy[32][N],offset[32][N],idx=roundf(b*(N-1));
  FR(i,32)FR(j,N) {
    float d=r*sqrtf(j/(N-1.f)),q=i*.19634954f+j*2.39996323f;
    dx[i][j]=roundf(d*cosf(q)),dy[i][j]=roundf(d*sinf(q));
    offset[i][j]=dy[i][j]*w+dx[i][j];
  }
  FR(y,h)for(int x=0;x<w;x+=4) {
    u32 values[4][N];I4 rank[16];
    FR(j,4) {
      int u=MIN(x+j,w-1),t=((u+left)*73856093u^(y+top)*19349663u)>>27;
      if(u>=r && u+r<w && y>=r && y+r<h) {
        FR(i,N)values[j][i]=s.p[y*w+u+offset[t][i]];
      } else FR(i,N)values[j][i]=s.p[CL(y+dy[t][i],0,h-1)*w+CL(u+dx[t][i],0,w-1)];
    }
    FR(i,N) {
      I4 v={values[0][i],values[1][i],values[2][i],values[3][i]};
      rank[i]=((v&255)*77+((v>>8)&255)*150+((v>>16)&255)*29)*16+i;
    }
    rank[15]=(I4){0}+(1<<20);
    bf_sort8(rank),bf_sort8(rank+8);
    FR(i,8){bf_swap(rank+i,rank+15-i);if(idx>=8)rank[i]=rank[15-i];}
    for(int d=4;d;d>>=1)FR(i,d){bf_swap(rank+i,rank+i+d);if(idx&d)rank[i]=rank[i+d];}
    FR(j,MIN(w-x,4))p[y*w+x+j]=values[j][rank[0][j]&15];
  }
  memcpy(s.p,p,(size_t)w*h*4),free(p);
  return !c || bf_focus(F_BOXBLUR,s,0,0,c/64,0,0);
}
static int blur_filter(int k,Fx s,int left,int top,float a,float b,float c) {
  if(!s.p || !s.w || !s.h)return 0;
  if(a<=0 && k!=F_FIELD)return 1;
  int r=blur_pad(k,a,b,c);
  if(!r)return 1;
  switch(k) {
    case F_SURFACE:case F_SMARTBLUR:return bf_surface(s,roundf(a*(k==F_SURFACE?64:32)),b,k==F_SMARTBLUR,k==F_SMARTBLUR && c>.5f);
    case F_LENSBLUR:case F_BOKEH:case F_SHAPEBLUR:return bf_aperture(s,k,r,b,c);
    case F_SPINBLUR:return bf_spin(s,a,b,c);
    case F_FRAGMENT:case F_PATHBLUR:return bf_trail(s,k,a,b,c);
    case F_SKETCHBLUR:return bf_sketch(s,left,top,roundf(a*48),b,c);
    default:return bf_focus(k,s,left,top,a,b,c);
  }
}
