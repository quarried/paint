typedef struct { int id; char name[40]; } StTool;
typedef struct { int at,n,kind,id[3]; char path[320],leaf[100],uuid[64]; } StMaterial;
typedef struct { Buf names,brushes,mats,data; int sorted,approx,pixels; } StSut;
typedef struct { Img m; int *budget,planes; } StSource;
static int st_original(void *ctx,int t,StFields *r) {
  StSource *s=ctx;
  if(r->n[0]<70 || r->n[1]<104 || !st_key(r->p[0]+20,"Parameter"))return 1;
  Rd a={r->p[0],r->n[0],38},b={r->p[1],r->n[1]};
  int w=rd32b(&a),h=rd32b(&a),cols=rd32b(&a),rows=rd32b(&a);
  rdn(&a,8);int planes=rd32b(&a);
  if(!z_dim(w,h) || w*h>1<<24)return io_limit();
  if(w*h<=s->m.w*s->m.h || cols!=(w+255)/256 || rows!=(h+255)/256 || (planes!=0 && planes!=1 && planes!=4))return 1;
  if(w*h>*s->budget)return io_limit();
  a.i=144;
  u32 bg=rd32b(&a)?__builtin_bswap32(rd32b(&a)):0;
  int used=0;
  u32 *out=malloc(w*h*4);
  if(!out)return io_limit();
  *s->budget-=w*h;
  FR(i,cols*rows) {
    int x=i%cols*256,y=i/cols*256;
    u8 *v=0;
    if(!st_block(&b,i,planes,&v))return free(out),io_ok();
    if(v)used=1;
    FR(j,MIN(h-y,256))FR(k,MIN(w-x,256))out[(y+j)*w+x+k]=v?st_rgba(v,j*256+k,planes):bg;
    free(v);
  }
  if(used)free(s->m.p),s->m=(Img){out,w,h},s->planes=planes;
  else free(out);
  return 1;
}
static int st_leaf(const u8 *p,int n) {
  if(p[0]!=13)return 0;
  int count=p[3]*256+p[4],start=p[5]*256+p[6];
  return count>0 && start>=8+2*count && start<n;
}
static void st_c2f(StSource *s,const u8 *p,int n) {
  if(n<32 || memcmp(p,"\211C2F\r\n\032\n",8))return;
  Rd r={p,n,8};Buf b={0};
  while(io_ok() && r.i<=n-12) {
    int len=rd32(&r);
    const u8 *tag=rdn(&r,4),*data=rdn(&r,len);
    if(!data || r.i>n-4 || crc(tag,len+4)!=rd32(&r))goto end;
    if(memcmp(tag,"dATA",4))continue;
    if(len<2)goto end;
    if(!data[0] && !data[1])put(&b,data+2,len-2);
    else if(len>=10)put(&b,0,len-10);
    else goto end;
    if(b.cap<0)goto end;
  }
  if(!io_ok())goto end;
  if(b.n>=100 && !memcmp(b.p,"SQLite format 3",16)) {
    StTable tables[]={{0},{"Offscreen","Attribute BlockData"},{0}};
    if(st_db(b.p,b.n,tables,s,st_original) && s->m.p)goto end;
    if(!io_ok())goto end;
  }
  int size=0,best=0;
  for(int j=512;j<=65536 && j<=b.n;j*=2)if(!(b.n%j)) {
    int hits=0;
    for(int k=0;k<b.n;k+=j)hits+=st_leaf(b.p+k,j);
    if(hits>best)best=hits,size=j;
  }
  if(size) {
    StTable t[2]={0};
    t[1].map[4]=1,t[1].map[5]=2;
    StDB d={b.p,size,size,b.n/size,100000,calloc(b.n/size+1,1),t,s,st_original};
    if(!d.seen)io_limit();
    else for(int i=1;i<=d.pages && d.limit>0 && *s->budget>0 && io_ok();i++)
      if(st_leaf(b.p+(i-1)*size,size))st_tree(&d,i,1,0);
    free(d.seen);
  }
end:
  free(b.p);
}
static int st_material(StSut *s,StFields *f) {
  if(f->n[1]<512)return 1;
  if(s->mats.n>=4096*(int)sizeof(StMaterial))return io_limit();
  Rd r={f->p[1],f->n[1]};
  StMaterial m={0};const u8 *layer=0,*png=0;int size=0;
  if(f->n[0])c_copy(m.path,sizeof m.path,(const char *)f->p[0],f->n[0]);
  if(f->n[2])c_copy(m.uuid,sizeof m.uuid,(const char *)f->p[2],f->n[2]);
  while(r.n-r.i>=512) {
    const u8 *h=rdn(&r,512);
    if(!*h)break;
    u64 n=0;
    for(int j=124;j<136;j++)if(h[j]>='0' && h[j]<='7')n=n*8+h[j]-'0';
    if(n>(u32)(r.n-r.i))break;
    const u8 *p=rdn(&r,(n+511)&~511);
    if(!p)break;
    char file[101];memcpy(file,h,100),file[100]=0;
    if(!strncmp(file,"data/",5) && i_ext("layer",file))layer=p,m.n=n,strcpy(m.leaf,file+5);
    else if(!strcmp(file,"thumbnail/thumbnail.png"))png=p,size=n;
    else if(!strcmp(file,"icedata/layerData.xml") && n<=65536) {
      char *xml=malloc(n+1);
      if(!xml)return io_limit();
      memcpy(xml,p,n),xml[n]=0;
      m.kind=strstr(xml,"PaperTexture")?2:strstr(xml,"BrushPattern")?1:0;
      free(xml);
    }
  }
  if(!layer && png)layer=png,m.n=size;
  if(!layer || m.n<=0)return 1;
  if(m.n>(128<<20)-s->data.n)return io_limit();
  m.at=s->data.n,put(&s->data,layer,m.n),put(&s->mats,&m,sizeof m);
  return s->data.cap>=0 && s->mats.cap>=0;
}
static int st_match(StSut *s,const char *path,int grain,int invert) {
  const char *leaf=path;
  for(const char *p=path;*p;p++)if(*p==':' || *p=='/' || *p=='\\')leaf=p+1;
  StMaterial *m=0;
  int matches=0;
  FR(i,s->mats.n/(int)sizeof(StMaterial)) {
    StMaterial *a=(StMaterial *)s->mats.p+i;
    if((*a->path && !strcmp(path,a->path)) || (*a->uuid && strstr(path,a->uuid))) {m=a;matches=-1;break;}
    if(!*a->path && (!a->kind || a->kind==grain+1) && (!*a->leaf || !strcmp(leaf,a->leaf)))m=a,matches++;
  }
  if(!m || matches>1)return 0;
  if(matches>0)s->approx=1;
  int *id=m->id+(grain?1+!!invert:0);
  if(*id)return MAX(*id,0);
  const u8 *d=s->data.p+m->at;
  StSource src={.budget=&s->pixels};
  if(*m->leaf)st_c2f(&src,d,m->n);
  else if(m->n>=24 && !memcmp(d,"\211PNG",4)) {
    Rd r={d,m->n,16};int w=rd32b(&r),h=rd32b(&r);
    if(!z_dim(w,h) || w*h>1<<24 || w*h>s->pixels)return io_limit();
    if(png_read(d,m->n,&src.m))s->approx=1,s->pixels-=w*h,src.planes=4;
  }
  Img a=src.m;
  if(a.p) {
    if(!src.planes) {
      u8 *p=(u8 *)a.p;
      FR(i,a.w*a.h)p[i]=(a.p[i]>>24)^(invert?255:0);
      *id=b_add(grain,p,0,a.w,a.h);
    } else *id=b_img(&a,grain?(invert?IT_LIGHT:IT_DARK):IT_AUTO,grain);
    free(a.p);
  }
  if(!*id)*id=-1;
  return MAX(*id,0);
}
static int st_refs(StSut *s,const u8 *p,int len,int grain,int invert,int random) {
  if(len<16 || !io_ok())return 0;
  Rd r={p,len};
  if(rd32b(&r)!=8)return 0;
  unsigned n=rd32b(&r);
  if(!n)return 0;
  if(n>256)return io_limit();
  BPipe *a=calloc(1,sizeof(BPipe)+n*2);
  if(!a)return io_limit();
  FR(i,(int)n) {
    int start=r.i,k=rd32b(&r),l=rd32b(&r);
    if(k<8 || k>len-start || l<=0 || l>k-8 || l>1024 || l&1)break;
    u8 wide[1024];char path[320];
    FR(j,l)wide[j]=p[r.i+(j^1)];
    c_utf16(&(Rd){wide,l},l/2,path,sizeof path);
    int id=st_match(s,path,grain,invert);
    if(!io_ok())return free(a),0;
    if(id)a->frame[a->n++]=id;
    else s->approx=1;
    r.i=start+k;
    if(grain && id)break;
  }
  if(a->n<2) { int id=a->n?a->frame[0]:0;return free(a),id; }
  a->rank[0]=a->n,a->mode[0]=random?2:1;
  return b_animated(a);
}
static void st_dynamics(const u8 *p,int n,u8 *press,float *min,float *tilt,float *jitter) {
  if (n<28) return;
  Rd r={p,n,8}; int flags=rd32b(&r);
  float a=rd32b(&r)*.01f,t=rd32b(&r)*.01f;
  rd32b(&r);
  *press=!!(flags&16),*min=*press?a:1,*tilt=flags&32?1-t:0,*jitter=flags&128?1-rd32b(&r)*.01f:0;
}
static int st_cbtool(void *ctx,int t,StFields *r) {
  StSut *s=ctx; int *v=r->v; float *x=r->value;
  if(!io_ok())return 0;
  if(t==2)return st_material(s,r);
  if (!v[0]) return 1;
  if (t==1) {
    if (r->n[1]>0) {
      if(s->names.n>=65535*(int)sizeof(StTool))return io_limit();
      StTool a={v[0]}; c_copy(a.name,sizeof a.name,(const char *)r->p[1],r->n[1]),put(&s->names,&a,sizeof a);
    }
    return s->names.cap>=0;
  }
  if (!s->sorted && s->names.n) qsort(s->names.p,s->names.n/sizeof(StTool),sizeof(StTool),st_cmp),s->sorted=1;
  StTool *name=st_index(s->names,sizeof *name,v[0]); if (!name || !(x[1]>0)) return 1;
  Brush b=b_new(name->name,x[1],0);
  b.dens=r->p[3]?x[3]*.01f:1,b.hard=r->p[4]?x[4]*.01f:1,b.space=r->p[5]?x[5]*.01f:.1f;
  b.round=r->p[6]?x[6]*.01f:1,b.angle=-x[7]/360;
  b.follow=v[8]&64?1:v[8]&16?2:v[8]&32?3:0,b.jangle=v[8]&128?x[9]*.01f:0;
  st_dynamics(r->p[2],r->n[2],&b.psize,&b.minsize,&b.tsize,&b.jsize);
  st_dynamics(r->p[27],r->n[27],&b.pdens,&b.mindens,&b.tdens,&b.jdens);
  if (v[10]) b.scatter=.5f*x[11]/MAX(1,b.size),b.count=CL(v[12],1,16);
  if (v[13]) b.jhue=fabsf(x[14])/180,b.jsat=fabsf(x[15])*.01f,b.jval=fabsf(x[16])*.01f;
  if (v[17]) b.tool=T_BRUSH,b.blend=x[18]*.01f,b.dilute=x[19]*.01f,b.persist=x[20]*.01f;
  if (r->p[24])b.dens*=x[24]*.01f;
  if (r->p[30])b.dens*=x[30]*.01f;
  if (r->p[31])b.pixel=!v[31];
  if ((u32)v[33]<LEN(cl_modes) && cl_modes[v[33]]!=B_PASS)b.mode=cl_modes[v[33]];
  b.taperi=x[34]*.01f,b.tapero=x[35]*.01f;
  if(!b.pdens && r->n[32]>=28) {
    u8 press=0;float lo=0,tilt=0,jitter=0;
    st_dynamics(r->p[32],r->n[32],&press,&lo,&tilt,&jitter);
    if(press)b.pdens=1,b.mindens=lo;
    b.tdens=MAX(tilt,b.tdens),b.jdens=MAX(jitter,b.jdens);
  }
  if(v[21] && r->n[26]>16) {
    b.tex=x[21]*.01f,b.gscale=x[22]*.01f,b.grain=st_refs(s,r->p[26],r->n[26],1,v[28],0);
    if(!b.grain)b.grain=2,s->approx=1;
  }
  if(v[25] && r->n[23]>16) {
    b.tip=st_refs(s,r->p[23],r->n[23],0,0,v[29]);
    if(!b.tip)b.tip=b_guess(name->name),s->approx=1;
  }
  return b_push(&s->brushes,b),s->brushes.cap>=0;
}
static int st_sut(const char *name,const u8 *d,int n) {
  if (!i_ext("sut sutg",name)) return 0;
  StTable t[]={{0},{"Node","NodeVariantID NodeName"},{"MaterialFile","OriginalPath FileData MaterialUuid"},
    {"Variant","VariantID BrushSize BrushSizeEffector BrushFlow BrushHardness BrushInterval BrushThickness BrushRotation BrushRotationEffector BrushRotationRandomScale BrushUseSpray BrushSpraySize BrushSprayDensity BrushChangePatternColor BrushHueChange BrushSaturationChange BrushValueChange BrushUseWaterColor BrushMixColor BrushMixAlpha BrushMixColorExtension TextureDensity TextureScale2 BrushPatternImageArray BrushOpacity BrushUsePatternImage TextureImage BrushFlowEffector TextureReverseDensity BrushPatternOrderType2 Opacity AntiAlias BrushOpacityEffector CompositeMode BrushInRatio BrushOutRatio"},{0}};
  int old[]={b_store[0].n,b_store[1].n};
  StSut s={.pixels=1<<26};
  int ok=st_db(d,n,t,&s,st_cbtool);
  free(s.names.p),free(s.mats.p),free(s.data.p);
  if(!ok || !io_ok() || !s.brushes.n)return free(s.brushes.p),b_revert(old),0;
  if(!l_register(LB_BRUSH,name,&s.brushes))return b_revert(old),0;
  if(s.approx)toast("Imported brush settings. Some material links were approximated"),j_lost=1;
  return 1;
}
enum { SU_INFO=1,SU_SEQ,SU_NODE,SU_VARIANT,SU_DATA };
static const ClTable su_tables[]={
  {"sqlite_schema",""},
  {"Manager","p_PW_ID iToolType iVersion bRootUuid bCurrentNodeUuid iMaxVariantID iCommonVariantID bObjectNodeUuid uPressureGraph iSavedCount iPressureGraphInitialized iUsePressureFile"},
  {"sqlite_sequence","uname useq"},
  {"Node","p_PW_ID bNodeUuid tNodeName iNodeShortCutKey iNodeLock iNodeInputOp iNodeOutputOp iNodeRangeOp iNodeIcon iNodeIconColor iNodeHidden iNodeInstalledState iNodeInstalledVersion iNodeHideByGrade iNodeDefaultIdentifier iNodeMaterialIDExists iNodeMaterialContentID tNodeMaterialUuid bNodeNextUuid bNodeFirstChildUuid bNodeSelectedUuid iNodeVariantID iNodeInitVariantID uNodeCustomIcon"},
  {"Variant","p_PW_ID iVariantID iVariantShowSeparator bVariantShowParam iOpacity iAntiAlias iCompositeMode iFlickerReduction iFlickerReductionBySpeed iFlickerReductionBySpeedType iStickness bTextureImage iTextureCompositeMode iTextureReverseDensity iTextureStressDensity rTextureScale2 rTextureRotate iTextureBrightness iTextureContrast rBrushSize iBrushSizeUnit bBrushSizeEffector iBrushSizeSyncViewScale iBrushAtLeast1Pixel bBrushOpacityEffector iBrushFlow bBrushFlowEffector iBrushAdjustFlowByInterval iBrushHardness rBrushInterval bBrushIntervalEffector iBrushAutoIntervalType iBrushContinuousPlot iBrushThickness bBrushThicknessEffector iBrushVerticalThicknes rBrushRotation iBrushRotationEffector iBrushRotationRandomScale rBrushRotationInSpray iBrushRotationEffectorInSpray iBrushRotationRandomInSpray iBrushUsePatternImage bBrushPatternImageArray iBrushPatternOrderType iBrushPatternOrderType2 iBrushPatternReverseHorizontal iBrushPatternReverseVertical iBrushPatternNameVersion iTextureForPlot iTextureDensity bTextureDensityEffector iBrushUseWaterColor iBrushUseWaterColor2 iBrushWaterColor iBrushMixColor bBrushMixColorEffector iBrushColorMixingMode iBrushLMSLinearity iBrushMixAlpha bBrushMixAlphaEffector iBrushMixColorExtension iBrushBlurLinkSize rBrushBlur iBrushBlurUnit bBrushBlurEffector iBrushChangePatternColor iBrushHueChange bBrushHueChangeEffector iBrushSaturationChange bBrushSaturationChangeEffector iBrushValueChange bBrushValueChangeEffector iBrushSubColor bBrushSubColorEffector iBrushChangeStrokeColor iBrushStrokeHueChange iBrushStrokeSaturationChange iBrushStrokeValueChange iBrushStrokeSubColor iBrushChangeColorTarget iBrushRibbon iBrushBlendPatternByDarken iBrushUseSpray rBrushSpraySize iBrushSpraySizeUnit bBrushSpraySizeEffector iBrushSpraySizeSyncBrushSize iBrushSprayDensity bBrushSprayDensityEffector iBrushSprayBias iBrushSprayUseFixedPoint uBrushSprayFixedPointArray iBrushUseRevision iBrushRevision iBrushRevisionBySpeed iBrushRevisionByViewScale iBrushRevisionBezier bBrushInOutTarget iBrushInOutType iBrushInOutBySpeed iBrushUseIn rBrushInLength iBrushInLengthUnit rBrushInRatio iBrushUseOut rBrushOutLength iBrushOutLengthUnit rBrushOutRatio iBrushSharpenCorner iBrushUseWaterEdge rBrushWaterEdgeRadius iBrushWaterEdgeRadiusUnit iBrushWaterEdgeAlphaPower iBrushWaterEdgeValuePower iBrushWaterEdgeAfterDrag rBrushWaterEdgeBlur iBrushWaterEdgeBlurUnit iBrushUseVectorEraser iBrushVectorEraserType iBrushVectorEraserReferAllLayer iBrushEraseAllLayer iBrushEnableSnap iBrushUseVectorMagnet iBrushVectorMagnetPower iBrushUseReferLayer iBrushAdjustVelocity iUseDualBrush iDualBrushCompositeMode iChangeRGBByDual iSyncDualBrushSize iDualAntiAlias rDualSize iDualSizeUnit bDualSizeEffector iDualFlow bDualFlowEffector iDualAdjustFlowByInterval iDualHardness rDualInterval bDualIntervalEffector iDualAutoIntervalType iDualContinuousPlot iDualThickness bDualThicknessEffector iDualVerticalThicknes rDualRotation iDualRotationEffector iDualRotationRandomScale rDualRotationInSpray iDualRotationEffectorInSpray iDualRotationRandomInSpray iDualUsePatternImage bDualPatternImageArray iDualPatternOrderType iDualPatternReverseHorizontal iDualPatternReverseVertical bDualTextureImage iDualTextureCompositeMode iDualTextureReverseDensity iDualTextureStressDensity rDualTextureScale rDualTextureRotate iDualTextureBrightness iDualTextureContrast iDualTextureForPlot iDualTextureDensity bDualTextureDensityEffector iDualRibbon iDualBlendPatternByDarken iDualBlendPatternByDarken2 iDualUseSpray rDualSpraySize iDualSpraySizeUnit bDualSpraySizeEffector iDualSpraySizeSyncBrushSize iDualSprayDensity bDualSprayDensityEffector iDualSprayBias iDualSprayUseFixedPoint uDualSprayFixedPointArray iFillReferVectorCenter iFillUseExpand rFillExpandLength iFillExpandLengthUnit iFillExpandType rFillColorMargin"},
  {"MaterialFile","p_PW_ID iInstallFolder tOriginalPath iOldMaterial bFileData tCatalogPath tMaterialUuid"},
};
static void su_tar(Buf *b,const char *file,Buf p) {
  if(!p.n || p.cap<0 || b->cap<0 || !io_ok()){b->cap=-1;return;}
  char h[512]={0};
  snprintf(h,100,"%s",file);
  memcpy(h+100,"0000644\0000000000\0000000000",24);
  snprintf(h+124,12,"%011o",(unsigned)p.n);
  memcpy(h+136,"00000000000\0        0",21);
  memcpy(h+257,"ustar\00000",8);
  unsigned sum=0;FR(i,512)sum+=(u8)h[i];
  snprintf(h+148,7,"%06o",sum);
  put(b,h,512),put(b,p.p,p.n),put(b,0,(-p.n)&511);
}
static void su_chunk(Buf *b,const char *type,Buf *data) {
  if(b->cap<0 || (data && data->cap<0)){b->cap=-1;return;}
  int start=b->n;
  put32(b,data?data->n+2:0),put(b,type,4);
  if(data)put16(b,0),put(b,data->p,data->n);
  if(b->cap>=0)put32(b,crc(b->p+start+4,b->n-start-4));
}
static int su_layer(Buf *out,const Tip *t,int grain,const char *uuid) {
  Img m={malloc(t->w*t->h*4),t->w,t->h};
  if(!m.p || !t->a)return free(m.p),io_limit();
  FR(i,m.w*m.h)m.p[i]=grain?b_pattern(t,i):t->c?unpremul(t->c[i]):(u32)t->a[i]<<24;
  ClWriter *s=calloc(1,sizeof *s);
  if(!s || !(s->raw=malloc(327680)))return free(m.p),free(s),io_limit();
  Buf b={0},pixels={0};
  s->canvas=m,s->b=&pixels,s->serial=crc((const u8 *)uuid,36);
  int ok=cl_build(s) && io_ok();
  if(ok) {
    put(&b,"\211C2F\r\n\032\n",8),su_chunk(&b,"HEAD",0),su_chunk(&b,"dATA",&s->db.db),su_chunk(&b,"TAIL",0);
    su_tar(out,"data/material.layer",b),b.n=0;
    putfmt(&b,"<?xml version=\"1.0\" encoding=\"UTF-8\"?><infolist><version>2.0.0</version><info uuid=\"%s\">"
       "<datalist key=\"systemtag\"><data>Resizable</data><data>%s</data></datalist><datalist key=\"isTiling\"><data>%d</data></datalist></info></infolist>",
       uuid,grain?"PaperTexture":"BrushPattern",grain);
    su_tar(out,"icedata/layerData.xml",b),b.n=0;
    png_write(&b,&m),su_tar(out,"thumbnail/thumbnail.png",b),put(out,0,1024);
  }
  free(s->db.db.p),free(s),free(pixels.p),free(m.p),free(b.p);
  return ok && out->cap>=0 && io_ok();
}
static void su_wide(Buf *b,const char *s) {
  int n=c_u16(0,s)-1;
  put32b(b,n*2);
  int start=b->n;
  c_u16(b,s);
  if(b->cap<0)return;
  b->n-=2;
  FR(i,n) {
    u8 *p=b->p+start+i*2,a=p[0];p[0]=p[1],p[1]=a;
  }
}
typedef struct { int id; char uuid[37]; } SuLink;
typedef struct { ClDB db; Buf links; u32 seed; int bytes,pixels; } SuWriter;
static void su_refs(SuWriter *s,Buf *b,Brush a,int grain) {
  if(!grain && !a.tip)return;
  if(grain && (!a.grain || !a.tex))return;
  const BPipe *p=grain?0:b_pipe(a.tip);
  int n=grain?1:p?p->n:b_trail(a.tip)?a.tip==B_SINGLE?24:12:1;
  if(n>256){io_limit(),s->db.fail=1;return;}
  CL_WORDS(b,8,n);
  for(int i=0;i<n && !s->db.fail && io_ok();i++) {
    int id=grain?-a.grain:p?p->frame[i]:b_trail(a.tip)?b_sticker(a.tip,i):a.tip;
    SuLink *link=(SuLink *)s->links.p;int m=s->links.n/sizeof *link,j=0;
    while(j<m && link[j].id!=id)j++;
    char catalog[80],path[112];
    SuLink item={id};
    if(j<m)item=link[j];
    else {
      const Tip *t=grain?grain_get(a.grain):tip_get(id);
      u8 u[16];cl_uuid(m+1,s->seed,crc(t->a,t->w*t->h),u,item.uuid,0);
      put(&s->links,&item,sizeof item);
      if(m>=4096 || s->links.cap<0){io_limit(),s->db.fail=1;break;}
    }
    snprintf(catalog,sizeof catalog,".:User:%s",item.uuid);
    snprintf(path,sizeof path,"%s:data:material.layer",catalog);
    if(j==m) {
      Buf data={0};
      const Tip *t=grain?grain_get(a.grain):tip_get(id);
      if(!io_ok() || (s->pixels+=t->w*t->h)>1<<26 || !su_layer(&data,t,grain,item.uuid) ||
         (s->bytes+=data.n)>128<<20 || s->db.db.cap<0)io_limit(),s->db.fail=1;
      else CL_ROW(&s->db,SU_DATA,CL_NULL,CL_I(0),CL_T(path),CL_I(0),CL_B(data.p,data.n),CL_T(catalog),CL_T(item.uuid));
      free(data.p);
      if(s->db.fail || s->db.db.cap<0)break;
    }
    int start=b->n;
    put32b(b,0),su_wide(b,path),put32b(b,2),su_wide(b,grain?b_surface(a.grain):a.name);
    put32b(b,1),su_wide(b,catalog),put32b(b,0);
    if(b->cap<0){s->db.fail=1;break;}
    cl_word(b->p+start,b->n-start);
  }
}
static int su_pct(float v) { return (int)(c_unit(v)*100+.5f); }
static void su_effector(Buf *b,int press,float min,float tilt,float jitter) {
  CL_WORDS(b,44,240,(press?16:0)|(tilt>0?32:0)|(jitter>0?128:0),su_pct(min),su_pct(1-tilt),0,su_pct(1-jitter),0,press?44:0,0,100);
  if(press)CL_WORDS(b,12,2,16,0,0,0,0,0x3ff00000,0,0x3ff00000,0);
}
static void su_variant(SuWriter *s,int id,Brush b) {
  Buf tip={0},tex={0},size={0},flow={0},off={0};
  b_bound(&b);
  su_refs(s,&tip,b,0),su_refs(s,&tex,b,1);
  su_effector(&size,b.psize,b.minsize,b.tsize,b.jsize),su_effector(&flow,b.pdens,b.mindens,b.tdens,b.jdens);
  su_effector(&off,0,1,0,0);
  if(tip.cap<0 || tex.cap<0 || size.cap<0 || flow.cap<0 || off.cap<0 || !io_ok())s->db.fail=1;
  int mode=0,mix=b.tool==T_BRUSH || b.tool==T_WATER || b.tool==T_BLUR;
  FR(i,LEN(cl_modes))if(cl_modes[i]==b.mode){mode=i;break;}
  const BPipe *p=b_pipe(b.tip);
  ClValue row[187]={CL_NULL,CL_I(id),[3]=CL_NULL,CL_I(100),CL_I(b.pixel?0:2),CL_I(mode),
    [11]=tex.n?CL_B(tex.p,tex.n):CL_NULL,CL_I(5),[15]=CL_D((b.gscale?b.gscale:1)*100),
    [19]=CL_D(b.size),[21]=CL_B(size.p,size.n),[23]=CL_I(b.pixel),
    [25]=CL_I(su_pct(b.dens)),CL_B(flow.p,flow.n),CL_I(1),CL_I(su_pct(b.hard)),CL_D(100*b.space),
    [32]=CL_I(b.tool==T_AIR),CL_I(su_pct(b.round?b.round:1)),
    [36]=CL_D((b.angle?1-b.angle:0)*360),CL_I((b.follow==1?64:b.follow==2?16:b.follow==3?32:3)|(b.jangle>0?128:0)),CL_I(su_pct(b.jangle)),
    [42]=CL_I(!!tip.n),tip.n?CL_B(tip.p,tip.n):CL_NULL,[45]=CL_I(p && p->mode[0]==2),[48]=CL_I(1),
    [50]=CL_I(su_pct(b.tex)),[52]=CL_I(mix),CL_I(mix),[55]=CL_I(su_pct(b.blend)),
    [59]=CL_I(su_pct(b.dilute)),[61]=CL_I(su_pct(b.persist)),
    [66]=CL_I(b.jhue || b.jsat || b.jval),CL_I((int)(180*c_unit(b.jhue)+.5f)),[69]=CL_I(su_pct(b.jsat)),[71]=CL_I(su_pct(b.jval)),
    [83]=CL_I(b.scatter>0 || b.count>1),CL_D(2*b.size*b.scatter),[88]=CL_I(MAX(1,b.count)),[92]=CL_NULL,
    [98]=CL_NULL,[101]=CL_I(b.taperi>0),[104]=CL_D(100*b.taperi),CL_I(b.tapero>0),[108]=CL_D(100*b.tapero),
    [110]=CL_I(!!b.wet),CL_D(1),[113]=CL_I(su_pct(b.wet/255.f)),[122]=CL_I(1),
    [153]=CL_NULL,[157]=CL_NULL,[180]=CL_NULL};
  static const u8 defaults[]={24,30,34,51,56,60,65,68,70,72,74,86,89,134,136,140,144,167,174,177};
  FR(i,LEN(defaults))row[defaults[i]]=CL_B(off.p,off.n);
  cl_row(&s->db,SU_VARIANT,row),row[1]=CL_I(id+1),cl_row(&s->db,SU_VARIANT,row);
  free(tip.p),free(tex.p),free(size.p),free(flow.p),free(off.p);
}
static int su_write(Buf *o,const Brush *a,int n,const char *group) {
  if(!a || n<1 || o->n || o->cap<0 || !io_ok())return 0;
  if(n>1024)return io_limit();
  SuWriter *s=calloc(1,sizeof *s);
  if(!s)return io_limit();
  ClDB *d=&s->db;
  cl_create(d,su_tables,LEN(su_tables));
  const char *name=group?group:a->name;
  u8 root[16],object[16],zero=0;
  s->seed=crc((const u8 *)name,strlen(name));
  FR(i,n) {
    l_out(&s->links,LB_BRUSH,a+i);
    if(s->links.cap<0){d->fail=1;break;}
    s->seed=s->seed*16777619u^crc(s->links.p,s->links.n),s->links.n=0;
  }
  cl_uuid(1,s->seed,0,root,0,0),cl_uuid(2,s->seed,0,object,0,0);
  CL_ROW(d,SU_INFO,CL_NULL,CL_I(0),CL_I(142),CL_B(root,16),CL_B(&zero,1),CL_I(2*n),CL_I(0),CL_B(object,16),CL_NULL,CL_I(1),CL_I(0),CL_I(1));
  for(int i=group?-1:0;i<n && !d->fail && io_ok();i++) {
    int folder=i<0,id=folder?0:1+2*i;
    u8 node[16],next[16];
    if(!group || folder)memcpy(node,root,16);else cl_uuid(i+3,s->seed,0,node,0,0);
    cl_uuid(i+4,s->seed,0,next,0,0);
    ClValue none=CL_B(&zero,1),child=folder?CL_B(next,16):none;
    const char *label=folder?group:*a[i].name?a[i].name:"Brush";
    CL_ROW(d,SU_NODE,CL_NULL,CL_B(node,16),CL_T(label),CL_I(0),CL_I(0),CL_I(10),CL_I(10),CL_I(0),CL_I(110),CL_I(0),CL_I(0),CL_I(0),
      CL_I(139),CL_I(0),CL_I(0),CL_I(0),CL_I(0),CL_T(""),!folder && i+1<n?CL_B(next,16):none,child,child,CL_I(id),CL_I(id?id+1:0),CL_NULL);
    if(!folder)su_variant(s,id,a[i]);
    if(d->db.cap<0)d->fail=1;
  }
  for(int i=SU_INFO;i<=SU_DATA;i++)if(i!=SU_SEQ && d->tree[i].n)CL_ROW(d,SU_SEQ,CL_T(su_tables[i].name),CL_I(d->tree[i].n));
  if(!io_ok() || d->db.cap<0)d->fail=1;
  int ok=cl_finish(d) && d->db.cap>=0 && io_ok();
  if(ok)free(o->p),*o=d->db;else free(d->db.p);
  return free(s->links.p),free(s),ok;
}
static int su_brush(Buf *o) { Brush b=b_current(); return su_write(o,&b,1,0); }
static int su_group(Buf *o) {
  int i=lib_set(LB_BRUSH); if(i<0)return 0;
  Set *t=L.set+i;
  return su_write(o,L.brush+t->first,t->n,t->name);
}
