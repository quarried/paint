static Tone fx_data;
static ToneCurve fx_shear;
static float fx_weights[25]={[12]=1};
static int fx_curvevalid(const ToneCurve *c) {
  if(!c->n)return 1;
  if(c->n<2 || c->n>LEN(c->x) || c->x[0] || c->x[c->n-1]!=255)return 0;
  FR(i,c->n-1)if(c->x[i]>=c->x[i+1])return 0;
  return 1;
}
static int fx_datavalid(const Adjust *a) {
  const Tone *t=&a->data;
  if(a->kind==F_SHEAR)return fx_curvevalid(t->curve);
  if(a->kind==F_CUSTOM) { FR(i,25)if(!(fabsf(t->weights[i])<=999))return 0; }
  if(a->kind==F_CURVES) { FR(i,4)if(!fx_curvevalid(t->curve+i))return 0; }
  if(a->kind==F_SELCOLOR) { FR(i,9)FR(j,4)if(abs(t->ink[i][j])>100)return 0; }
  if(a->kind==F_MIXER) { FR(i,4)FR(j,4)if(abs(t->m[i][j])>200)return 0; }
  return 1;
}
static void fx_line(float *p,const ToneCurve *c,int flat) {
  if(!c->n) { FR(i,256)p[i]=flat?127.5f:i;return; }
  float m[16]={0},d=0;
  FR(i,c->n-1) {
    float a=(c->y[i+1]-c->y[i])/(float)(c->x[i+1]-c->x[i]);
    m[i]=!i?a:d*a>0?2*a*d/(a+d):0,d=a;
  }
  m[c->n-1]=d;
  FR(i,c->n-1) {
    int n=c->x[i+1]-c->x[i];
    FR(j,n) {
      float a=j/(float)n,b=1-a;
      p[c->x[i]+j]=b*b*((1+2*a)*c->y[i]+n*a*m[i])+a*a*((1+2*b)*c->y[i+1]-n*b*m[i+1]);
    }
  }
  p[255]=c->y[c->n-1];
}
static void fx_curvelut(F4 *p,const Tone *t) {
  float y[256],z[256];
  fx_line(y,t->curve,0);
  FR(i,3) {
    fx_line(z,t->curve+i+1,0);
    FR(j,256) {
      float v=CL(y[j],0,255);
      int x=MIN((int)v,254);
      p[j][i]=z[x]+(z[x+1]-z[x])*(v-x);
    }
  }
}
static F4 fx_mix(F4 t,const Tone *d,int mono,int norm) {
  F4 v={0};
  FR(i,3) {
    const int16_t *m=d->m[mono?3:i];
    float sum=m[0]+m[1]+m[2];
    v[i]=(t[0]*m[0]+t[1]*m[1]+t[2]*m[2])/(norm && sum?sum:100)+2.55f*m[3];
    if(mono)return r_all(v[i]);
  }
  return v;
}
static F4 fx_selective(F4 t,const Tone *d,int relative) {
  F4 rgb=t/255;
  float lo=r_lo(rgb),hi=r_hi(rgb),mid=rgb[0]+rgb[1]+rgb[2]-lo-hi;
  float black=MAX(0.f,1-2*hi),white=MAX(0.f,2*lo-1);
  float w[]={MAX(0.f,rgb[0]-mid),MAX(0.f,mid-rgb[2]),MAX(0.f,rgb[1]-mid),
             MAX(0.f,mid-rgb[0]),MAX(0.f,rgb[2]-mid),MAX(0.f,mid-rgb[1]),white,1-white-black,black};
  F4 v={0};
  FR(i,9)if(w[i]>0) {
    const int8_t *m=d->ink[i];
    F4 z=(F4){m[0],m[1],m[2],0}*.01f;
    float k=m[3]*.01f;
    z=z+(1-z)*k;
    if(relative)z*=1-rgb;
    v+=r_min(rgb,r_max(rgb-1,z))*w[i];
  }
  return t-v*255;
}
static int fx_kernel(Fx s,float a,float b,float c) {
  int n=0,edge=roundf(c*2),dx[25],dy[25];
  float sum=0,weights[25];
  const float *m=s.q->data.weights;
  FR(i,25)if(m[i])dx[n]=i%5-2,dy[n]=i/5-2,sum+=weights[n++]=m[i];
  float div=a?999*a:sum?sum:1;
  div=1/div;
  u32 *src=r_dup(s.p,(size_t)s.w*s.h*4);
  if(!src)return 0;
  FR(y,s.h)FR(x,s.w) {
    int i=y*s.w+x;
    if(!src[i])continue;
    F4 t={0};
    FR(j,n) {
      int u=x+dx[j],v=y+dy[j];
      if((u32)u>=(u32)s.w || (u32)v>=(u32)s.h) {
        if(edge==2)continue;
        if(edge==1)u=CL(u,0,s.w-1),v=CL(v,0,s.h-1);
        else u=(u%s.w+s.w)%s.w,v=(v%s.h+s.h)%s.h;
      }
      t+=fx_straight(r_in(src[v*s.w+u]))*weights[j];
    }
    s.p[i]=r_out(fx_color(t*div+b*255,src[i]>>24));
  }
  free(src);return 1;
}
