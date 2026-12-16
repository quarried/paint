#include "inkfield.h"
static struct {
  int field,channel,knot,kernel,browse;
  Tone curves,mixer,inks;
  ToneCurve shear;
  float weights[25];
  int pattern;
} uf;
static int uf_colours(int k) { return k==F_GRAYALPHA && !ui.fv[2]?0:fx_ink(k); }
static int uf_note(int k) {
  return k==F_DISPLACE || k==F_PASTEALPHA || k==F_LAYERALPHA || k==F_MATCHCOLOUR;
}
static const char *uf_need(int k) {
  if(fx_stage.on && fx_stage.n && fx_stage.fx[fx_stage.at].kind==k && fx_stage.fx[fx_stage.at].asset)return 0;
  if(k==F_LAYERALPHA || (k==F_MATCHCOLOUR && ui.fv[2]))
    return fx_reference()>=0?0:"Choose a layer with artwork below";
  if(uf_note(k) && (!r_cb.c || empty(r_bounds(r_cb.c))))return "Copy pixels in Paint first";
  return 0;
}
static Tone *uf_data(int k) {
  return k==F_CURVES?&uf.curves:k==F_MIXER?&uf.mixer:&uf.inks;
}
static void uf_load(int k,int recall) {
  uf.field=uf.channel=uf.knot=uf.kernel=0;
  fx_brush.on=1;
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
}
static void uf_save(int k) {
  u_fhist[k].point=blur_center;
  memcpy(u_fhist[k].col,fx_brush.c,sizeof fx_brush.c);
  if(k>=F_CURVES && k<=F_MIXER)*uf_data(k)=fx_data;
  if(k==F_SHEAR)uf.shear=fx_shear;
  if(k==F_CUSTOM)memcpy(uf.weights,fx_weights,sizeof uf.weights);
  if(k==F_TEXTURIZER)uf.pattern=material_pattern;
}
