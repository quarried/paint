static void su_preview(void),su_open(int),u_close(int),fg_open(int),fg_remember(int);
static int su_close(int);
static Adjust uf_last;
static M uf_matrix(void) {
  Cel *c;M m;float a;
  return LY.kind!=L_FOLDER && key_eval(&LY,D.f,&c,&m,&a)?m:ID;
}
static FxAsset *uf_mask(void) {
  if(!D.sel)return 0;
  M m=uf_matrix();
  if(!memcmp(&m,&ID,sizeof m))for(int i=fx_stage.n-1;i>=0;i--) {
    FxAsset *a=fx_stage.fx[i].mask;
    if(!a)continue;
    if(a->w==D.w && a->h==D.h && !memcmp(D.sel,a->p,(size_t)D.w*D.h))return fx_ref(a);
    break;
  }
  int ok=io_begin(0);
  FxAsset *a=ok?fx_asset(FA_MASK,D.w,D.h,ID):0;
  if(!io_end() || !a)return fx_unref(a),(FxAsset *)0;
  FR(y,D.h) {
    u8 *d=(u8 *)a->p+(size_t)y*D.w;
    const u8 *p=r_cov_m(m,D.sel,0,y,D.w,d);
    if(p!=d)memcpy(d,p,D.w);
  }
  return a;
}
static void u_adjsel(int i) {
  fx_stage.at=i,ui.dv[7]=0;
  if(!fx_stage.n)return;
  Adjust *q=fx_stage.fx+i;
  u_fload(q->kind,0),fx_data=q->data;
  FR(j,3)ui.fv[j]=q->v[j]*MAX(1,u_fadj[q->kind][j].hi);
  ui.dv[2]=ui.fv[0]==ui.fv[1];
  blur_center=q->point;
  memcpy(fx_brush.c,q->ink.c,sizeof fx_brush.c);
  if(q->kind==F_SHEAR)fx_shear=q->data.curve[0];
  if(q->kind==F_CUSTOM)memcpy(fx_weights,q->data.weights,sizeof fx_weights);
  if(q->kind==F_TEXTURIZER)material_pattern=q->pattern;
}
static int uf_refresh(Adjust *q) {
  if(!fx_assetkind(q))return 1;
  io_begin(0);
  FxAsset *a=fx_capture(q,uf_matrix());
  if(!io_end() || !a)return fx_unref(a),0;
  return fx_unref(q->asset),q->asset=a,1;
}
static void u_adjwrite(void) {
  if(!fx_stage.n)return;
  Adjust *p=fx_stage.fx+fx_stage.at,q=fx_adjust(ui.fk,u_fval(0),u_fval(1),u_fval(2));
  int same=p->kind==ui.fk;
  if(same) {
    FR(j,3)if(ui.fv[j]==p->v[j]*MAX(1,u_fadj[ui.fk][j].hi))q.v[j]=p->v[j];
    if(ui.fk==F_GRADMAP)q.ink=p->ink;
    if(q.pattern==p->pattern && fx_assetkind(&q)==fx_assetkind(p) && fx_below(&q)==fx_below(p) &&
      (q.kind!=F_PASTEALPHA || q.v[2]==p->v[2]))q.asset=p->asset;
  }
  if(!q.asset && fx_assetkind(&q))uf_refresh(&q);
  if(q.asset!=p->asset)fx_unref(p->asset);
  q.mix=p->mix,q.blend=p->blend,q.mute=p->mute,q.mask=p->mask;
  *p=q;
}
static int u_adjadd(int k,int recall) {
  if(fx_stage.n>=FX_LIMIT)return toast("Layer filter limit reached"),0;
  FxAsset *mask=uf_mask();
  if(D.sel && !mask)return toast("Not enough memory for the selection"),0;
  fx_stage.at=fx_stage.n++,ui.dv[7]=0;
  Adjust *p=fx_stage.fx+fx_stage.at;
  *p=(Adjust){.kind=255,.mix=1,.mask=mask};
  u_fload(k,recall),u_adjwrite();
  return 1;
}
static void uf_reset(void) {
  Adjust *a=fx_stage.fx+fx_stage.at;
  a->blend=0,a->mix=1;
  u_fload(ui.fk,0);
  if(ui.fk==F_GRADMAP)a->ink=fx_adjust(ui.fk,0,0,0).ink;
}
static void u_fpreview(void) {
  u_adjwrite(),su_preview();
}
static const char *u_missing(void) {
  FR(i,fx_stage.n) {
    const Adjust *a=fx_stage.fx+i;
    if(fx_assetkind(a) && !a->asset) {
      if(fx_assetkind(a)==FA_IMAGE)return fx_below(a)?"Choose a layer with artwork below":"Copy pixels in Paint first";
      return "Unavailable filter source";
    }
  }
  return 0;
}
static int uf_ready(const Adjust *q,int n) {
  int folder=LY.kind==L_FOLDER;
  if(!fx_any(q,n,!folder && LY.kind!=L_VECTOR))return 1;
  M m;float a;Cel *c=0;
  if(!folder && !key_eval(&LY,D.f,&c,&m,&a))return 1;
  return fx_resolve(CS.l,r_block(D.lay),D.lay,D.f,c,q,n)!=0;
}
static void u_frepeat(void) {
  if(u_flast<0 || LY.nfx>=FX_LIMIT)return;
  u_before(),ras_commit(),su_open(0);
  Adjust *p=fx_stage.fx+fx_stage.n++;
  fx_copy(p,&uf_last,1),fx_stage.at=fx_stage.n-1;
  if(D.sel && !(p->mask=uf_mask())) {su_close(0);return toast("Not enough memory for the selection");}
  if(!su_close(1))su_close(0);
  else hist_name(u_cmds[u_fcmd(u_flast)].icon,u_fnames[u_flast]);
}
static Cel *uf_source(int n) {
  Cel *c=0;M m;float a;
  int i=r_block(D.lay);
  if(LY.kind!=L_FOLDER && !key_eval(&LY,D.f,&c,&m,&a))return cel_new();
  if(!n)return fx_source(CS.l,i,D.lay,D.f,c);
  return cel_ref(fx_resolve(CS.l,i,D.lay,D.f,c,fx_stage.fx,n));
}
