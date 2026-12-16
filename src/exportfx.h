static int j_groups(void) {
  if(D.s)FR(i,CS.nl)if(CS.l[i].kind==L_FOLDER && fx_active(CS.l+i))return 1;
  return 0;
}
static int j_group_start(int i) {
  int depth=CS.l[i].depth;
  while(i && CS.l[i-1].depth>depth)i--;
  return i;
}
static int j_group_frame(Layer *l,int lo,int hi,int f) {
  int n;
  const Adjust *fx=fx_view(CS.l+hi,&n);
  Cel *c=cel_ref(fx_resolve(CS.l,lo,hi,f,0,fx,n));
  if(!c || !io_ok() || !R_PUSH(l->k,l->nk,(Key){.f=f,.c=c,.m=ID,.alpha=1}))return cel_free(c),0;
  return 1;
}
static int j_effects(Buf *b,int (*save)(Buf *),int animation) {
  Sym src=CS;
  int count=src.nl,lay=D.lay,active=0,ok=1;
  Layer *layers=calloc(count,sizeof *layers);
  u8 *owned=calloc(count,1);
  if(!layers || !owned)return free(layers),free(owned),0;
  for(int i=src.nl;ok && i;) {
    int j=--i;
    Layer *l=layers+--count;
    *l=src.l[j];
    if(l->kind==L_FOLDER && fx_active(src.l+j)) {
      i=j_group_start(j);
      l->kind=L_RASTER,l->k=0,l->nk=0,l->nfx=0,l->fx=0,owned[count]=1;
      if(l->blend==B_PASS)l->blend=B_NORMAL;
      for(int f=animation?0:D.f;f<src.nf;) {
        if(!(ok=j_group_frame(l,i,j,f)) || !animation)break;
        int next=src.nf;
        for(int k=i;k<j && next>f+1;k++) {
          int t=v_next(src.l+k,f);
          next=MIN(next,t);
        }
        f=MAX(next,f+1);
      }
    }
    if(i<=lay && lay<=j)active=count;
  }
  if(ok) {
    CS.l=layers+count,CS.nl=src.nl-count,D.lay=active-count;
    ok=save(b);
    CS=src,D.lay=lay;
  }
  for(int i=count;i<src.nl;i++)if(owned[i]) {
    FR(j,layers[i].nk)cel_free(layers[i].k[j].c);
    free(layers[i].k);
  }
  if(ok)toast("Filtered groups exported as raster layers");
  return free(owned),free(layers),ok;
}
