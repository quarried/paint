enum { LS_DROP, LS_OUTER, LS_PATTERN, LS_GRADIENT, LS_COLOR, LS_SATIN, LS_INNER, LS_SHADOW, LS_BEVEL, LS_STROKE, LS_N };
typedef struct {
  u8 on,mode,op,mode2,op2,type,contour,pattern,reverse,noise,spread,soften,texture,technique,paint,range,shape;
  u32 color,color2;
  float size,distance,angle,altitude,depth,scale;
  Paint ink;
} LayerEffect;
typedef struct { u8 mute,fill,channel,lo,hi,under_lo,under_hi,feather; LayerEffect e[LS_N]; u8 tile[256]; } LayerStyle;
static LayerStyle ls_default(void) {
  LayerStyle s={.fill=255,.hi=255,.under_hi=255};
  FR(i,LS_N) {
    LayerEffect e={.op=191,.size=8,.distance=6,.angle=120,.altitude=30,.depth=100,.scale=100,.color=0xff000000,.color2=~0u,.range=50};
    switch(i) {
    case LS_DROP: case LS_SHADOW: e.mode=B_MULTIPLY;break;
    case LS_OUTER: case LS_INNER: e.mode=B_SCREEN,e.color=0xffb9f6ff,e.color2=0xff397eff,e.size=14;break;
    case LS_SATIN: e.mode=B_MULTIPLY,e.op=128,e.distance=11,e.angle=19,e.size=14;break;
    case LS_BEVEL: e.mode=B_SCREEN,e.color=~0u,e.color2=0xff000000,e.mode2=B_MULTIPLY,e.op2=191,e.texture=50;break;
    case LS_GRADIENT: e.angle=90,e.op=255;break;
    case LS_PATTERN: e.pattern=1,e.angle=0,e.op=128;break;
    case LS_COLOR: e.color=0xff4040ff,e.op=255;break;
    case LS_STROKE: e.size=3,e.op=255,e.angle=90,e.pattern=1;break;
    }
    s.e[i]=e;
  }
  return s;
}
