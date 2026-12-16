#include "inkfield.h"
static struct {
  int field,channel,knot,kernel,browse;
  Tone curves,mixer,inks;
  ToneCurve shear;
  float weights[25];
  int pattern;
} uf;
static int uf_focus(int k) {
  if(k==F_RADIAL || k==F_SPINBLUR || k==F_FLARE || k==F_RAYS)return 2;
  return k==F_MANDELBROT || k==F_JULIA || k==F_FIELD || k==F_IRIS || k==F_TILT || k==F_POINTLIGHT || k==F_SPOTLIGHT;
}
static int uf_colours(int k) { return k==F_GRAYALPHA && !ui.fv[2]?0:fx_ink(k); }
static int uf_note(int k) {
  return k==F_DISPLACE || k==F_PASTEALPHA || k==F_LAYERALPHA || k==F_MATCHCOLOUR;
}
static const char *uf_need(int k) {
  if(k==F_LAYERALPHA || (k==F_MATCHCOLOUR && ui.fv[2]))
    return D.lay && CS.l[D.lay-1].depth==LY.depth?0:"Choose a layer with artwork below";
  if(uf_note(k) && (!r_cb.c || empty(r_bounds(r_cb.c))))return "Copy pixels in Paint first";
  return 0;
}
static int uf_rows(int k) {
  int n=uf_colours(k);
  if(n>=uf.field && uf.field)n+=3;
  if(k==F_FLOYD && ui.fv[2])n--;
  if(k==F_CURVES)n+=2;
  if(k==F_SHEAR)n++;
  if(k==F_CUSTOM)n++;
  if(k==F_SELCOLOR || k==F_MIXER)n+=5;
  if(uf_focus(k)==1)n++;
  if(k==F_TEXTURIZER || uf_note(k))n++;
  return n;
}
static Tone *uf_data(int k) {
  return k==F_CURVES?&uf.curves:k==F_MIXER?&uf.mixer:&uf.inks;
}
static void uf_load(int k,int recall) {
  uf.field=uf.channel=uf.knot=uf.kernel=0;
  fx_brush.on=!u_adj.on;
  memcpy(fx_brush.c,A.col,sizeof fx_brush.c);
  blur_center=recall?u_fhist[k].point:(V){.5f,.5f};
  if(k==F_TEXTURIZER)material_pattern=recall?uf.pattern:A.bucket.pattern?A.bucket.pattern:13;
  if(k>=F_CURVES && k<=F_MIXER) {
    fx_data=recall?*uf_data(k):(Tone){0};
    if(!recall && k==F_MIXER) {
      FR(i,3)fx_data.m[i][i]=100;
      fx_data.m[3][0]=30,fx_data.m[3][1]=59,fx_data.m[3][2]=11;
    }
  }
  if(k==F_CUSTOM) {
    if(recall)memcpy(fx_weights,uf.weights,sizeof fx_weights),uf.kernel=1;
    else memset(fx_weights,0,sizeof fx_weights),fx_weights[12]=1;
  }
  if(k==F_SHEAR)fx_shear=recall?uf.shear:(ToneCurve){0};
  if(r_op.k==O_FILT)r_op.h=0;
}
static void uf_save(int k) {
  u_fhist[k].point=blur_center;
  memcpy(u_fhist[k].col,fx_brush.c,sizeof fx_brush.c);
  if(k>=F_CURVES && k<=F_MIXER)*uf_data(k)=fx_data;
  if(k==F_SHEAR)uf.shear=fx_shear;
  if(k==F_CUSTOM)memcpy(uf.weights,fx_weights,sizeof uf.weights);
  if(k==F_TEXTURIZER)uf.pattern=material_pattern;
}
static void uf_prepare(int k) {
  if(k==F_SHEAR) {
    fx_line(sample_curve,&fx_shear,1);
    FR(i,256)sample_curve[i]=!fx_shear.n?.5f:.5f+(sample_curve[i]-128)/(sample_curve[i]<128?256.f:254.f);
  }
}
