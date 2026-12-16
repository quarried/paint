static int texture_ink(int k) {
  if(k==F_TRACELEVEL)return 2;
  return k==F_STAINED || k==F_TILEMOSAIC || k==F_HEXPIXEL;
}
static int texture_pad(int k,float a,float b,float c) {
  (void)c;
  switch(k) {
    case F_STAINED:case F_HEXPIXEL:return 2+ceilf(144*a);
    case F_TILEMOSAIC:case F_PATCHWORK:return 1+ceilf(a*96);
    case F_EXTRUDE:return 2+ceilf((a+b)*96);
    case F_SHATTER:return 1+ceilf(96*b);
    case F_WINDBLAST:return 2+ceilf(160*a);
    case F_DIFFUSION:return 1+ceilf(24*a);
    case F_TRACELEVEL:return 1+ceilf(16*b);
    default:return 0;
  }
}
static void texture_glass(Fx s,Fx src,int left,int top,int size,float lead,float depth,float co,float si,int crack) {
  F4 ink=r_in(FX_COL[0]);
  for(int j=top/size;j*size<top+s.h;j++)for(int i=left/size;i*size<left+s.w;i++) {
    V site[9];F4 color[9];
    FR(k,9) {
      int u=i+k%3-1,v=j+k/3-1;
      u32 id=warp_id(u,v,67);
      float x=(u+.5f+.3f*fx_rand(id))*size,y=(v+.5f+.3f*fx_rand(id+1))*size;
      site[k]=(V){x,y};
      if(!crack)color[k]=fx_straight(fx_offset(src,-left,-top,x-.5f,y-.5f));
    }
    int end=MIN((i+1)*size,left+s.w),bottom=MIN((j+1)*size,top+s.h);
    for(int y=MAX(j*size,top);y<bottom;y++)for(int x=MAX(i*size,left);x<end;x++) {
      int ix=(y-top)*s.w+x-left;
      F4 p=r_in(src.p[ix]);
      if(!p[3])continue;
      float X=x+.5f,Y=y+.5f;
      if(crack) {
        float u=X*4/size,v=Y*4/size;
        X+=size*.08f*warp_noise(u,v,32),Y+=size*.08f*warp_noise(u,v,12);
      }
      float nearest=1e10f,second=1e10f;int n=0,m=0;
      FR(k,9) {
        float u=X-site[k].x,v=Y-site[k].y,d=u*u+v*v;
        if(d<nearest)second=nearest,m=n,nearest=d,n=k;
        else if(d<second)second=d,m=k;
      }
      float u=site[m].x-site[n].x,v=site[m].y-site[n].y;
      float inv=1/sqrtf(u*u+v*v),edge=.5f*(second-nearest)*inv;
      float light=(co*u+si*v)*inv;
      F4 t=fx_straight(p);
      if(crack) {
        float groove=fx_sat(1.2f-edge),ridge=fx_sat(1-fabsf(edge-1.2f));
        t+=depth*(light*ridge*125-groove*160+fx_rand(warp_id(x,y,40))*10);
      } else {
        F4 z=color[n][3]>0?color[n]:t;
        float shine=fx_sat(1-sqrtf(nearest)/size);
        float rim=fx_sat(1-fabsf(edge-lead*.5f));
        z+=depth*((z-128)*.55f+shine*64+light*rim*105+fx_rand(warp_id(x,y,12))*14);
        t=t*.15f+z*.85f;
        if(lead>0)t+=(ink-t)*fx_sat(.5f+.5f*lead-edge);
      }
      s.p[ix]=r_out(fx_color(t,p[3]));
    }
  }
}
static void texture_wind(Fx s,int left,int top,float length,float strength,int right) {
  FR(y,s.h) {
    F4 last=r_all(0),streak=last;
    float reach=length*(.55f+.45f*fx_rand(warp_id(0,y+top,13))),fade=0;
    FR(j,s.w) {
      int x=right?s.w-1-j:j,n=y*s.w+x;
      F4 p=r_in(s.p[n]);
      float edge=MAX(fabsf(r_lum(last-p)),fabsf(last[3]-p[3]));
      if(j && edge>12+10*fx_rand(warp_id(x+left,y+top,42)))streak=last,fade=reach;
      if(fade>0) {
        s.p[n]=r_out(p+(streak-p)*(strength*fade/reach));
        fade-=1;
      }
      last=p;
    }
  }
}
static F4 texture_block(Fx src,int left,int top,int X,int Y,int size,float depth,float co,float si) {
  float z=depth,light=1;
  while(z>=0) {
    float x=X+.5f-co*z,y=Y+.5f-si*z;
    if(x<0 || x>=D.w || y<0 || y>=D.h) {
      float t=0;
      if(x<0 && co<0)t=MAX(t,x/co);
      if(x>=D.w && co>0)t=MAX(t,(x-D.w)/co);
      if(y<0 && si<0)t=MAX(t,y/si);
      if(y>=D.h && si>0)t=MAX(t,(y-D.h)/si);
      if(t<=0)break;
      z-=t+.001f;continue;
    }
    F4 p=fx_get(src,(int)x-left,(int)y-top);
    float height=depth*r_lum(p)/255;
    float dx=co==0?1e8f:((floorf(x/size)+(co>0))*size-x)/co;
    float dy=si==0?1e8f:((floorf(y/size)+(si>0))*size-y)/si;
    if(p[3] && z-height<=MIN(dx,dy)) {
      if(height<z)light=1;
      return fx_color(fx_straight(p)*light,p[3]);
    }
    z-=MIN(dx,dy)+.001f;
    light=dx<dy?.6f:.82f;
  }
  return r_all(0);
}
static inline float texture_screen(float x) {
  float t=4*fabsf(x-floorf(x+.5f));
  float y=t<1?1-t*t:(2-t)*(2-t)-1;
  return y*(.775f+.225f*fabsf(y));
}
static int texture_filter(int k,Fx s,int left,int top,float a,float b,float c) {
  float pi=3.14159265f,co=cosf(c*pi),si=sinf(c*pi);
  int size=MAX(2,(int)roundf(a*96));
  if(k==F_WINDBLAST)return texture_wind(s,left,top,160*a,b,c>.5f),1;
  Fx src=s;
  if(texture_pad(k,a,b,c)>0) {
    src.p=r_dup(s.p,(size_t)s.w*s.h*4);
    if(!src.p)return 0;
  }
  if(k==F_STAINED || k==F_CRAQUELURE) {
    texture_glass(s,src,left,top,size,MIN(b*12,size*.5f),k==F_STAINED?c:b,co,si,k==F_CRAQUELURE);
    if(src.p!=s.p)free(src.p);
    return 1;
  }
  if(k==F_PATCHWORK || k==F_TILEMOSAIC || k==F_EXTRUDE)fx_mosaic(src,left,top,size,size);
  V axes[4];
  if(k==F_COLOURSCREEN)FR(i,4) {
    float t=pi*(b+(float[]){0,1.f/3,-1.f/12,1.f/6}[i]);
    axes[i]=(V){cosf(t)/MAX(2,64*a),sinf(t)/MAX(2,64*a)};
  }
  F4 ink=r_in(FX_COL[0]),paper=r_in(FX_COL[1]);
  FR(y,s.h)FR(x,s.w) {
    int X=x+left,Y=y+top,n=y*s.w+x;
    F4 p=r_in(s.p[n]);
    if(k==F_SHATTER) {
      int i=X/size,j=Y/size;
      u32 id=warp_id(i,j,roundf(c*100));
      int dx=X%size,dy=Y%size;
      if(fx_rand(id)<0)dx=size-1-dx;
      if(dx>dy)id+=171;
      float u=96*b*fx_rand(id+1),v=96*b*fx_rand(id+2);
      s.p[n]=r_out(fx_offset(src,x,y,u,v));continue;
    }
    if(k==F_EXTRUDE) {
      s.p[n]=r_out(texture_block(src,left,top,X,Y,size,b*96,co,si));continue;
    }
    if(k==F_DIFFUSION) {
      u32 id=warp_id(X,Y,roundf(c*100));
      float t=pi*fx_rand(id),d=24*a*sqrtf(.5f+.5f*fx_rand(id+1));
      F4 z=fx_offset(src,x,y,d*cosf(t),d*sinf(t));
      if(r_lum(z-p)*b<0)z+=(p-z)*fabsf(b);
      s.p[n]=r_out(z);continue;
    }
    if(!p[3])continue;
    F4 t=fx_straight(p);float lum=r_lum(t);
    float u=X+.5f,v=Y+.5f;
    switch(k) {
      case F_PATCHWORK:case F_TILEMOSAIC: {
        float dx=X%size+.5f,dy=Y%size+.5f;
        float h=MIN(dx,size-dx),w=MIN(dy,size-dy),edge=MIN(h,w);
        float gain=h<w?(dx<size*.5f?1:-1):(dy<size*.5f?1:-1);
        F4 z=fx_straight(r_in(src.p[n]));
        float noise=fx_rand(warp_id(X/size,Y/size,13));
        if(k==F_PATCHWORK) {
          float thread=cosf(X*2.1f)*sinf(Y*2.1f);
          float seam=fx_sat(1.4f-edge),stitch=fx_sat(1-fabsf(edge-1.5f))*(((h<w?Y:X)%4)<2);
          t=z+c*(noise*28+thread*26+gain*62*fx_sat(1-3*edge/size))+b*(stitch*96-seam*123);
        } else {
          float grout=MIN(b*6,size*.24f);
          t=z*.77f+t*.23f+c*(noise*26+gain*84*fx_sat(1-(edge-grout)*4/size));
          t+=(ink-t)*fx_sat(grout+.5f-edge);
        }
        break;
      }
      case F_WOVEN: {
        float sx=(co*u+si*v)/MAX(1,a*18),sy=(co*v-si*u)/MAX(1,a*18);
        float h=sinf(sx*pi),w=sinf(sy*pi);
        float bump=h*w>=0?fabsf(h):fabsf(w);
        t+=b*(150*(bump-.65f)+fx_rand(warp_id(X,Y,7))*12);break;
      }
      case F_SANDSTONE: {
        float scale=1/MAX(1,a*24),l=u*scale,r=v*scale;
        float light=warp_noise(l+co*.45f,r+si*.45f,83)-warp_noise(l-co*.45f,r-si*.45f,83);
        t+=b*(light*122+fx_rand(warp_id(X,Y,67))*28);break;
      }
      case F_COLOURSCREEN: {
        float step=MAX(2,64*a);
        float black=(1-MAX(t[0],MAX(t[1],t[2]))/255)*c;
        FR(i,4) {
          float h=u*axes[i].x+v*axes[i].y,w=v*axes[i].x-u*axes[i].y;
          float d=.5f+.25f*(texture_screen(h)+texture_screen(w));
          float coverage=i==3?black:1-t[i]/MAX(1,255*(1-black));
          float white=fx_sat(.5f+(d-coverage)*step);
          if(coverage<.001f)white=1;
          if(coverage>.999f)white=0;
          if(i==3)t*=white;else t[i]=255*white;
        }
        break;
      }
      case F_MEZZOTINT: {
        int grain=MAX(1,(int)roundf(12*a)),run=MAX(1,(int)roundf(64*b));
        int row=Y/grain,col=(X+(int)(warp_id(row,0,25)%run))/run;
        float threshold=127.5f*(1+fx_rand(warp_id(col,row,11)));
        FR(i,3)t[i]=lum+(t[i]-lum)*c>threshold?255:0;
        break;
      }
      case F_HEXPIXEL: {
        float h=(u*co+v*si)/size,w=(v*co-u*si)/size;
        float cx=0,cy=0,best=2;
        FR(i,2) {
          float dx=h-(roundf(h-.5f*i)+.5f*i),dy=w-(roundf(w/1.7320508f-.5f*i)+.5f*i)*1.7320508f;
          if(dx*dx+dy*dy<best)cx=dx,cy=dy,best=dx*dx+dy*dy;
        }
        float ex=X-size*(cx*co-cy*si),ey=Y-size*(cy*co+cx*si);
        F4 z=fx_offset(src,-left,-top,ex,ey);
        if(z[3])t=fx_straight(z);
        float dist=MAX(fabsf(cx),.5f*fabsf(cx)+.8660254f*fabsf(cy));
        if(b>0)t+=(ink-t)*fx_sat(.5f+(dist-.5f+b*.25f)*size);
        break;
      }
      case F_TRACELEVEL: {
        int step=MAX(1,(int)roundf(16*b));
        int above=lum>=a*255,edge=0;
        if(above==(c>.5f))FR(i,4) {
          F4 z=fx_get(src,x+(i==0?step:i==1?-step:0),y+(i==2?step:i==3?-step:0));
          if((z[3] && r_lum(z)>=a*z[3])!=above){edge=1;break;}
        }
        t=edge?ink:paper;break;
      }
      case F_SOLARISE:
        FR(i,3)if(lum+(t[i]-lum)*c>a*255)t[i]+=(255-2*t[i])*b;
        break;
    }
    s.p[n]=r_out(fx_color(t,p[3]));
  }
  if(src.p!=s.p)free(src.p);
  return 1;
}
