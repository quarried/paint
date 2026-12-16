#ifdef PTM_LCMS
#include <lcms2.h>
static void uc_icc(Img *m,const u8 *p,size_t n) {
  if (!m->p || !p || n<128 || n>4*MIB) return;
  cmsHPROFILE a=cmsOpenProfileFromMem(p,n),b=cmsCreate_sRGBProfile();
  if (a && b) {
    int gray=cmsGetColorSpace(a)==cmsSigGrayData;
    cmsHTRANSFORM t=cmsCreateTransform(a,gray?TYPE_GRAY_8:TYPE_RGBA_8,b,TYPE_RGBA_8,INTENT_RELATIVE_COLORIMETRIC,gray?0:cmsFLAGS_COPY_ALPHA);
    if (t) {
      if (gray) {
        u8 v[256]; u32 lut[256]={0}; FR(i,256) v[i]=i;
        cmsDoTransform(t,v,lut,256);
        FR(i,m->w*m->h) m->p[i]=(m->p[i]&0xff000000)|(lut[m->p[i]&255]&0xffffff);
      } else cmsDoTransform(t,m->p,m->p,m->w*m->h);
      cmsDeleteTransform(t);
    }
  }
  if (a) cmsCloseProfile(a);
  if (b) cmsCloseProfile(b);
}
#endif
static int uc_room(int w,int h,int bytes) {
  return (io_ok() && z_dim(w,h) && (u64)w*h*bytes+MIB<=io_left()) || io_limit();
}
static Img uc_turn(Img m,int o) {
  if (!m.p || o<=1 || o>8) return m;
  Img a=i2_turn(&m,o);
  return m_free(m.p),a;
}
#if defined(PTM_HEIF) || defined(PTM_JXL)
static float uc_transfer(float x,int tf) {
  if (tf==16) {
    float v=powf(x,1/78.84375f);
    return 49.261f*powf(MAX(0,v-.8359375f)/(18.8515625f-18.6875f*v),1/.1593017578125f);
  }
  if (tf==18) return 4.9261f*powf(x<=.5f?x*x/3:(expf((x-.55991073f)/.17883277f)+.28466892f)/12,1.2f);
  if (tf==8) return x;
  if (tf==14 || tf==15 || tf==1) return x<.081f?x/4.5f:powf((x+.099f)/1.099f,1/.45f);
  return x<=.04045f?x/12.92f:powf((x+.055f)/1.055f,2.4f);
}
static void uc_hdr(Img *m,const u8 *p,int stride,int bits,int pri,int tf,int prem) {
  float lut[4096]; static u8 gamma[4096];
  int full=(1<<bits)-1,steps=MIN(full,4095);
  FR(i,steps+1) lut[i]=uc_transfer(i/(float)steps,tf);
  if (!gamma[4095]) FR(i,4096) gamma[i]=i2_s8(i/4095.f);
  FR(y,m->h) {
    const u8 *a=p+y*stride; const u16 *b=(const u16 *)a;
    FR(x,m->w) {
      int alpha=bits==8?a[4*x+3]:b[4*x+3]; float rgb[3],k=steps/(float)(prem && alpha?alpha:full);
      FR(j,3) {
        int v=bits==8?a[4*x+j]:b[4*x+j];
        rgb[j]=lut[MIN(steps,(int)(v*k+.5f))];
      }
      float r=rgb[0],g=rgb[1],z=rgb[2];
      if (pri==9)
        rgb[0]=1.66049f*r-.58764f*g-.07285f*z,rgb[1]=-.12455f*r+1.1329f*g-.00835f*z,rgb[2]=-.01815f*r-.10058f*g+1.11873f*z;
      else if (pri==12)
        rgb[0]=1.22494f*r-.22494f*g,rgb[1]=-.04206f*r+1.04206f*g,rgb[2]=-.01964f*r-.07864f*g+1.09828f*z;
      float t=MAX(rgb[0],MAX(rgb[1],rgb[2]));
      k=(tf==16 || tf==18) && t>.75f?4095*(1-.0625f/(t-.5f))/t:4095;
      u32 c=(u32)MIN(255,(alpha*255+full/2)/full)<<24;
      FR(j,3) c|=(u32)gamma[CL((int)(rgb[j]*k+.5f),0,4095)]<<(8*j);
      m->p[y*m->w+x]=c;
    }
  }
}
static int uc_exif(Rd r) {
  if (r.n<4) return 1;
  u32 off=rd32b(&r);
  return off<=(u32)r.n-4?z_exif((Rd){r.p+4+off,r.n-4-off}):z_exif(r);
}
#endif
#ifdef PTM_JXL
#include <jxl/decode.h>
#include <jxl/encode.h>
#include <jxl/version.h>
static void *uc_jalloc(void *p,size_t n) { (void)p; return m_alloc(n); }
static void uc_jfree(void *p,void *q) { (void)p; m_free(q); }
static const JxlMemoryManager uc_jmem={0,uc_jalloc,uc_jfree};
static const JxlPixelFormat uc_jpixels={4,JXL_TYPE_UINT8,JXL_NATIVE_ENDIAN,0};
static Img uc_jxl(const u8 *p,int n,int w,int h) {
  Img m={0}; JxlBasicInfo a={0};
  if (!uc_room(w,h,12)) return m;
  JxlDecoder *d=JxlDecoderCreate(&uc_jmem);
  if (!d) return m;
#if JPEGXL_MINOR_VERSION<9 && !JPEGXL_MAJOR_VERSION
#define UC_JD d,0
#else
#define UC_JD d
#endif
  JxlPixelFormat pixels=uc_jpixels;
  u8 *raw=0; int ok=0,o=1,tf=0,pri=0;
  if (JxlDecoderSetKeepOrientation(d,JXL_TRUE) || JxlDecoderSetUnpremultiplyAlpha(d,JXL_TRUE) ||
      JxlDecoderSubscribeEvents(d,JXL_DEC_BASIC_INFO|JXL_DEC_COLOR_ENCODING|JXL_DEC_FULL_IMAGE) ||
      JxlDecoderSetInput(d,p,n)) goto done;
  JxlDecoderCloseInput(d);
  while (io_ok()) {
    JxlDecoderStatus s=JxlDecoderProcessInput(d);
    if (s==JXL_DEC_BASIC_INFO) {
      if (JxlDecoderGetBasicInfo(d,&a) || a.xsize!=(u32)w || a.ysize!=(u32)h || a.num_extra_channels>64) break;
      o=a.orientation;
      if (o==1 && p[0]!=255) o=uc_exif(dm_get((Rd){p,n},"Exif"));
    } else if (s==JXL_DEC_COLOR_ENCODING) {
      JxlColorEncoding cs;
      if (!JxlDecoderGetColorAsEncodedProfile(UC_JD,JXL_COLOR_PROFILE_TARGET_ORIGINAL,&cs) &&
          (cs.transfer_function==16 || cs.transfer_function==18 || cs.transfer_function==8 ||
           cs.primaries==JXL_PRIMARIES_2100 || cs.primaries==JXL_PRIMARIES_P3) &&
          (a.uses_original_profile || !JxlDecoderSetPreferredColorProfile(d,&cs))) {
        tf=cs.transfer_function,pri=cs.primaries==JXL_PRIMARIES_P3?12:cs.primaries,pixels.data_type=JXL_TYPE_UINT16;
      } else {
        JxlColorEncodingSetToSRGB(&cs,a.num_color_channels==1);
        JxlDecoderSetPreferredColorProfile(d,&cs);
      }
    } else if (s==JXL_DEC_NEED_IMAGE_OUT_BUFFER) {
      size_t size;
      if (raw || JxlDecoderImageOutBufferSize(d,&pixels,&size) || size!=(size_t)w*h*(tf?8:4) ||
          !(raw=m_alloc(size)) || JxlDecoderSetImageOutBuffer(d,&pixels,raw,size)) break;
      if (!tf) m=(Img){(u32 *)raw,w,h};
    } else {
      ok=s==JXL_DEC_FULL_IMAGE && raw;
      break;
    }
  }
#ifdef PTM_LCMS
  JxlColorEncoding color; size_t size=0;
  if (ok && !tf && a.uses_original_profile &&
      (JxlDecoderGetColorAsEncodedProfile(UC_JD,JXL_COLOR_PROFILE_TARGET_DATA,&color) || color.primaries!=JXL_PRIMARIES_SRGB ||
       color.transfer_function!=JXL_TRANSFER_FUNCTION_SRGB || color.white_point!=JXL_WHITE_POINT_D65) &&
      !JxlDecoderGetICCProfileSize(UC_JD,JXL_COLOR_PROFILE_TARGET_DATA,&size) && size && size<=4*MIB) {
    u8 *icc=m_alloc(size);
    if (icc && !JxlDecoderGetColorAsICCProfile(UC_JD,JXL_COLOR_PROFILE_TARGET_DATA,icc,size)) uc_icc(&m,icc,size);
    m_free(icc);
  }
#endif
#undef UC_JD
done:
  JxlDecoderDestroy(d);
  if (tf) {
    if (ok && (m=i2_img(w,h)).p) uc_hdr(&m,raw,8*w,16,pri,tf,0);
    m_free(raw);
  }
  return ok && io_ok()?uc_turn(m,o):(m_free(m.p),(Img){0});
}
static int uc_wjxl(Buf *out,const Img *m,int q) {
  if (!uc_room(m->w,m->h,24)) return 0;
  JxlEncoder *e=JxlEncoderCreate(&uc_jmem);
  if (!e) return 0;
  int ok=0;
  JxlBasicInfo a; JxlEncoderInitBasicInfo(&a);
  a.xsize=m->w,a.ysize=m->h,a.uses_original_profile=q==100,a.num_extra_channels=1,a.alpha_bits=8;
  JxlColorEncoding color; JxlColorEncodingSetToSRGB(&color,JXL_FALSE);
  if (JxlEncoderSetBasicInfo(e,&a) || JxlEncoderSetColorEncoding(e,&color)) goto done;
  JxlEncoderFrameSettings *s=JxlEncoderFrameSettingsCreate(e,0);
  if (!s || JxlEncoderFrameSettingsSetOption(s,JXL_ENC_FRAME_SETTING_EFFORT,4)) goto done;
  if (q==100) {
    if (JxlEncoderSetFrameLossless(s,JXL_TRUE) || JxlEncoderFrameSettingsSetOption(s,JXL_ENC_FRAME_SETTING_KEEP_INVISIBLE,1)) goto done;
  } else {
#if JPEGXL_MINOR_VERSION>=11 || JPEGXL_MAJOR_VERSION
    if (JxlEncoderSetFrameDistance(s,JxlEncoderDistanceFromQuality(q)) || JxlEncoderSetExtraChannelDistance(s,0,0)) goto done;
#else
    if (JxlEncoderSetFrameDistance(s,.1f+(100-q)*.09f)) goto done;
#endif
  }
  if (JxlEncoderAddImageFrame(s,&uc_jpixels,m->p,(size_t)m->w*m->h*4)) goto done;
  JxlEncoderCloseInput(e);
  while (z_room(out,16384)) {
    u8 *ptr=out->p+out->n; size_t left=out->cap-out->n;
    JxlEncoderStatus st=JxlEncoderProcessOutput(e,&ptr,&left);
    out->n=out->cap-left;
    if (st!=JXL_ENC_NEED_MORE_OUTPUT) { ok=st==JXL_ENC_SUCCESS;break; }
  }
done:
  return JxlEncoderDestroy(e),ok && out->n && io_ok();
}
#endif
#ifdef PTM_JP2
#include <openjpeg.h>
typedef struct { const u8 *p; int n,i; Buf *b; } UCStream;
static OPJ_SIZE_T uc_read(void *p,OPJ_SIZE_T n,void *ctx) {
  UCStream *s=ctx;
  n=MIN(n,(size_t)(s->n-s->i));
  if (!n) return (OPJ_SIZE_T)-1;
  return memcpy(p,s->p+s->i,n),s->i+=n,n;
}
static OPJ_SIZE_T uc_write(void *p,OPJ_SIZE_T n,void *ctx) {
  UCStream *s=ctx; Buf *b=s->b;
  if (n>(size_t)(MEM_MAX-s->i) || !z_room(b,MAX(0,s->i+(int)n-b->n))) return (OPJ_SIZE_T)-1;
  return memcpy(b->p+s->i,p,n),s->i+=n,b->n=MAX(b->n,s->i),n;
}
static OPJ_BOOL uc_seek(OPJ_OFF_T pos,void *ctx) {
  UCStream *s=ctx;
  if (pos<0 || pos>s->n) return OPJ_FALSE;
  if (s->b && pos>s->b->n) {
    put(s->b,0,pos-s->b->n);
    if (s->b->cap<0) return OPJ_FALSE;
  }
  return s->i=pos,OPJ_TRUE;
}
static OPJ_OFF_T uc_skip(OPJ_OFF_T delta,void *ctx) {
  UCStream *s=ctx;
  return delta>=-s->i && delta<=s->n-s->i && uc_seek(s->i+delta,s)?delta:-1;
}
static opj_stream_t *uc_stream(UCStream *s) {
  opj_stream_t *a=opj_stream_create(32768,!s->b);
  if (a) {
    opj_stream_set_user_data(a,s,0),opj_stream_set_user_data_length(a,s->n);
    opj_stream_set_skip_function(a,uc_skip),opj_stream_set_seek_function(a,uc_seek);
    if (s->b) opj_stream_set_write_function(a,uc_write);
    else opj_stream_set_read_function(a,uc_read);
  }
  return a;
}
static int uc_bounds(opj_image_t *a,int w,int h) {
  if (!a || a->x1<=a->x0 || a->y1<=a->y0 || a->x1-a->x0!=(u32)w || a->y1-a->y0!=(u32)h || !a->comps || !a->numcomps || a->numcomps>5) return 0;
  FR(i,(int)a->numcomps) {
    opj_image_comp_t *c=a->comps+i;
    if (!c->dx || !c->dy || !c->w || !c->h || c->w>(u32)w || c->h>(u32)h || !c->prec || c->prec>31) return 0;
  }
  return 1;
}
static int uc_sample(opj_image_t *a,int k,int x,int y) {
  opj_image_comp_t *c=a->comps+k;
  if (c->prec==8 && !c->sgnd && c->w==a->x1-a->x0 && c->h==a->y1-a->y0) {
    int z=c->data[y*c->w+x]; return CL(z,0,255);
  }
  u32 u=(a->x0+x)/c->dx,v=(a->y0+y)/c->dy;
  int j=u<=c->x0?0:MIN(u-c->x0,c->w-1),l=v<=c->y0?0:MIN(v-c->y0,c->h-1);
  int64_t t=c->data[l*c->w+j],max=(1u<<c->prec)-1;
  if (c->sgnd) t+=(max+1)/2;
  return (CL(t,0,max)*255+max/2)/max;
}
static Img uc_jp2(const u8 *p,int n,int w,int h) {
  Img m={0};
  if (!uc_room(w,h,32)) return m;
  UCStream src={p,n}; opj_stream_t *s=uc_stream(&src);
  opj_codec_t *c=opj_create_decompress(*p==255?OPJ_CODEC_J2K:OPJ_CODEC_JP2);
  opj_dparameters_t d; opj_set_default_decoder_parameters(&d);
  opj_image_t *a=0;
  if (!s || !c || !opj_setup_decoder(c,&d) || !opj_read_header(s,c,&a) || !uc_bounds(a,w,h) ||
      !opj_decode(c,s,a) || !opj_end_decompress(c,s) || !uc_bounds(a,w,h)) goto done;
  int alpha=-1,nc=0,idx[5],cmyk=a->color_space==OPJ_CLRSPC_CMYK;
  FR(i,(int)a->numcomps) {
    if (!a->comps[i].data) goto done;
    if (a->comps[i].alpha) alpha=i;
    else idx[nc++]=i;
  }
  if (alpha<0 && (nc==2 || nc==4+cmyk)) alpha=idx[--nc];
  if (nc!=1 && nc!=3+cmyk) goto done;
  int yuv=a->color_space==OPJ_CLRSPC_SYCC || a->color_space==OPJ_CLRSPC_EYCC ||
          (nc==3 && a->color_space<=0 && a->comps[idx[1]].dx>1);
  int prem=alpha>=0 && a->comps[alpha].alpha==2;
  if (!(m=i2_img(w,h)).p) goto done;
  FR(y,h) FR(x,w) {
    int r=uc_sample(a,idx[0],x,y),g=r,b=r,t=alpha<0?255:uc_sample(a,alpha,x,y);
    if (nc>=3) {
      g=uc_sample(a,idx[1],x,y),b=uc_sample(a,idx[2],x,y);
      if (yuv) {
        int Y=r,u=g-128,v=b-128;
        r=CL(Y+((91881*v+32768)>>16),0,255),g=CL(Y-((22554*u+46802*v+32768)>>16),0,255),b=CL(Y+((116130*u+32768)>>16),0,255);
      } else if (cmyk) {
        int k=255-uc_sample(a,idx[3],x,y);
        r=((255-r)*k+127)/255,g=((255-g)*k+127)/255,b=((255-b)*k+127)/255;
      }
    }
    u32 q=RGBA(r,g,b,t);
    m.p[y*w+x]=prem?unpremul(q):q;
  }
#ifdef PTM_LCMS
  if (!cmyk) uc_icc(&m,a->icc_profile_buf,a->icc_profile_len);
#endif
done:
  if (a) opj_image_destroy(a);
  if (s) opj_stream_destroy(s);
  if (c) opj_destroy_codec(c);
  if (m.p && *p!=255) {
    Rd r={p,n},u;
    while ((u=dm_box(&r,"uuid")).p) if (u.n>16) {
      int o=z_exif((Rd){u.p+16,u.n-16});
      if (o>1) return uc_turn(m,o);
    }
  }
  return m;
}
static int uc_wjp2(Buf *out,const Img *m,int q) {
  int w=m->w,h=m->h,ok=0,nc=3;
  if (!uc_room(w,h,24) || out->n) return 0;
  FR(i,w*h) if (m->p[i]>>24!=255) { nc++;break; }
  opj_image_cmptparm_t channels[4]={0};
  FR(i,nc) channels[i]=(opj_image_cmptparm_t){.dx=1,.dy=1,.w=w,.h=h,.prec=8};
  opj_image_t *a=opj_image_create(nc,channels,OPJ_CLRSPC_SRGB);
  opj_codec_t *c=opj_create_compress(OPJ_CODEC_JP2);
  UCStream dst={0,MEM_MAX,0,out}; opj_stream_t *s=uc_stream(&dst);
  if (!a || !a->comps || !c || !s) goto done;
  a->x1=w,a->y1=h;
  if (nc==4) a->comps[3].alpha=1;
  FR(k,nc) {
    if (!a->comps[k].data) goto done;
    FR(i,w*h) a->comps[k].data[i]=CH(m->p[i],k);
  }
  opj_cparameters_t d; opj_set_default_encoder_parameters(&d);
  d.tcp_numlayers=1,d.tcp_mct=1,d.cp_fixed_quality=1,d.tcp_distoratio[0]=q==100?0:18+.38f*q;
  if (w>1024 || h>1024) d.tile_size_on=OPJ_TRUE,d.cp_tdx=d.cp_tdy=1024;
  while (d.numresolution>1 && (1<<(d.numresolution-1))>MIN(w,h)) d.numresolution--;
  ok=opj_setup_encoder(c,&d,a) && opj_start_compress(c,a,s) && opj_encode(c,s) && opj_end_compress(c,s);
done:
  if (s) opj_stream_destroy(s);
  if (a) opj_image_destroy(a);
  if (c) opj_destroy_codec(c);
  return ok && out->n && out->cap>0 && io_ok();
}
#endif
#ifdef PTM_HEIF
#include <libheif/heif.h>
#if LIBHEIF_HAVE_VERSION(1,21,0)
#include <libheif/heif_properties.h>
#endif
static struct heif_context *uc_hctx(void) {
  struct heif_context *c=heif_context_alloc();
  if (!c) return 0;
#if LIBHEIF_HAVE_VERSION(1,15,0)
  heif_context_set_max_decoding_threads(c,2);
#endif
#if LIBHEIF_HAVE_VERSION(1,19,0)
  struct heif_security_limits *l=heif_context_get_security_limits(c);
  if (!l) return heif_context_free(c),(void *)0;
  l->max_image_size_pixels=MIN((size_t)PIX_MAX,io_left()/8);
  l->max_color_profile_size=4*MIB,l->max_memory_block_size=io_left()/2;
#if LIBHEIF_HAVE_VERSION(1,20,0)
  if (l->version>=2) l->max_total_memory=io_left()*3/4;
#endif
#elif LIBHEIF_HAVE_VERSION(1,15,0)
  heif_context_set_maximum_image_size_limit(c,IMG_MAX);
#endif
  return c;
}
static int uc_horient(struct heif_context *c,struct heif_image_handle *a,const u8 *p,int n) {
  heif_item_id id;
#if LIBHEIF_HAVE_VERSION(1,21,0)
  (void)p,(void)n;
  if (!heif_context_get_primary_image_ID(c,&id).code &&
      (heif_item_get_properties_of_type(c,id,heif_item_property_type_transform_rotation,0,0)>0 ||
       heif_item_get_properties_of_type(c,id,heif_item_property_type_transform_mirror,0,0)>0)) return 1;
#else
  (void)c;
  Rd meta=dm_get((Rd){p,n},"meta"); meta.i=4;
  Rd props=dm_get(dm_get(meta,"iprp"),"ipco");
  if (dm_get(props,"irot").p || dm_get(props,"imir").p) return 1;
#endif
  if (heif_image_handle_get_list_of_metadata_block_IDs(a,"Exif",&id,1)<1) return 1;
  size_t size=heif_image_handle_get_metadata_size(a,id);
  if (size<8 || size>4*MIB) return 1;
  u8 *ex=m_alloc(size);
  int o=ex && !heif_image_handle_get_metadata(a,id,ex).code?uc_exif((Rd){ex,size}):1;
  return m_free(ex),o;
}
static Img uc_heif(const u8 *p,int n,int w,int h) {
  Img m={0}; int o=1;
  if (!uc_room(w,h,18)) return m;
  struct heif_context *c=uc_hctx();
  struct heif_image_handle *a=0; struct heif_image *img=0;
  struct heif_color_profile_nclx *color=0;
  struct heif_decoding_options *opts=heif_decoding_options_alloc();
  if (!c || !opts || heif_context_read_from_memory_without_copy(c,p,n,0).code ||
      heif_context_get_primary_image_handle(c,&a).code || !a) goto done;
  int W=heif_image_handle_get_width(a),H=heif_image_handle_get_height(a);
  if (!z_dim(W,H) || W*H>w*h) goto done;
  o=uc_horient(c,a,p,n);
  int pri=0,tf=0;
  if (!heif_image_handle_get_nclx_color_profile(a,&color).code && color)
    pri=color->color_primaries,tf=color->transfer_characteristics;
  size_t icc=0;
#ifdef PTM_LCMS
  icc=heif_image_handle_get_raw_color_profile_size(a);
  if (icc>4*MIB) icc=0;
#endif
  int map=tf==16 || tf==18 || (!icc && (pri==9 || pri==12 || tf==8));
  int deep=map && heif_image_handle_get_luma_bits_per_pixel(a)>8;
  opts->convert_hdr_to_8bit=!deep;
#if LIBHEIF_HAVE_VERSION(1,21,0)
  if (opts->version>=8) opts->num_codec_threads=2;
#endif
  if (heif_decode_image(a,&img,heif_colorspace_RGB,deep?heif_chroma_interleaved_RRGGBBAA_LE:heif_chroma_interleaved_RGBA,opts).code || !img) goto done;
  W=heif_image_get_primary_width(img),H=heif_image_get_primary_height(img);
  int stride=0,bits=heif_image_get_bits_per_pixel_range(img,heif_channel_interleaved);
  const u8 *data=heif_image_get_plane_readonly(img,heif_channel_interleaved,&stride);
  if (!data || !z_dim(W,H) || W*H>w*h || stride<W*(deep?8:4) || (u64)stride*H>MEM_MAX ||
      (deep?(bits<9 || bits>16):bits!=8) || !(m=i2_img(W,H)).p) goto done;
  int prem=heif_image_is_premultiplied_alpha(img);
  if (map) uc_hdr(&m,data,stride,bits,pri,tf,prem);
  else {
    FR(y,H) memcpy(m.p+y*W,data+y*stride,W*4);
    if (prem) FR(i,W*H) m.p[i]=unpremul(m.p[i]);
#ifdef PTM_LCMS
    if (icc) {
      u8 *buf=m_alloc(icc);
      if (buf && !heif_image_handle_get_raw_color_profile(a,buf).code) uc_icc(&m,buf,icc);
      m_free(buf);
    }
#endif
  }
done:
  if (color) heif_nclx_color_profile_free(color);
  if (opts) heif_decoding_options_free(opts);
  if (img) heif_image_release(img);
  if (a) heif_image_handle_release(a);
  if (c) heif_context_free(c);
  return io_ok()?uc_turn(m,o):(m_free(m.p),(Img){0});
}
static struct heif_error uc_hwrite(struct heif_context *ctx,const void *p,size_t n,void *dst) {
  Buf *b=dst; (void)ctx;
  if (n<=MEM_MAX) put(b,p,n);
  if (n>MEM_MAX || b->cap<0) return (struct heif_error){heif_error_Encoding_error,heif_suberror_Unspecified,"Output full"};
  return (struct heif_error){0};
}
static int uc_wheif(Buf *out,const Img *m,int q,int avif) {
  enum heif_compression_format format=avif?heif_compression_AV1:heif_compression_HEVC;
  static int avail[2];
  if (!avail[avif]) avail[avif]=heif_have_encoder_for_format(format)?1:-1;
  if (avail[avif]<0) return 0;
  if (!out || !m) return 1;
  int w=m->w,h=m->h,ok=0;
  if (!uc_room(w,h,24)) return 0;
  struct heif_context *ctx=uc_hctx(); struct heif_image *a=0; struct heif_encoder *enc=0;
  struct heif_encoding_options *opts=heif_encoding_options_alloc();
  struct heif_color_profile_nclx *color=heif_nclx_color_profile_alloc();
  if (!ctx || !opts || !color || heif_context_get_encoder_for_format(ctx,format,&enc).code || !enc ||
      heif_image_create(w,h,heif_colorspace_RGB,heif_chroma_interleaved_RGBA,&a).code || !a ||
      heif_image_add_plane(a,heif_channel_interleaved,w,h,8).code) goto done;
  int stride=0; u8 *rgb=heif_image_get_plane(a,heif_channel_interleaved,&stride);
  if (!rgb || stride<w*4 || (u64)stride*h>MEM_MAX) goto done;
  FR(y,h) memcpy(rgb+y*stride,m->p+y*w,w*4);
  opts->save_alpha_channel=0;
  FR(i,w*h) if (m->p[i]>>24!=255) { opts->save_alpha_channel=1;break; }
  color->color_primaries=1,color->transfer_characteristics=13,color->full_range_flag=1,color->matrix_coefficients=q==100?0:1;
  if (heif_image_set_nclx_color_profile(a,color).code) goto done;
  opts->output_nclx_profile=color,opts->macOS_compatibility_workaround_no_nclx_profile=0;
  if (avif) {
    heif_encoder_set_parameter_integer(enc,"threads",2);
    heif_encoder_set_parameter_boolean(enc,"lossless-alpha",1);
  } else {
    heif_encoder_set_parameter_string(enc,"preset","fast");
    heif_encoder_set_parameter(enc,"x265:pools","none");
  }
  if (q>=85) heif_encoder_set_parameter_string(enc,"chroma","444");
  if ((q==100?heif_encoder_set_lossless(enc,1):heif_encoder_set_lossy_quality(enc,q)).code) goto done;
  struct heif_writer writer={1,uc_hwrite};
  ok=!heif_context_encode_image(ctx,a,enc,opts,0).code && !heif_context_write(ctx,&writer,out).code;
done:
  if (opts) opts->output_nclx_profile=0,heif_encoding_options_free(opts);
  if (color) heif_nclx_color_profile_free(color);
  if (enc) heif_encoder_release(enc);
  if (a) heif_image_release(a);
  if (ctx) heif_context_free(ctx);
  return ok && out->n && out->cap>0 && io_ok();
}
#endif
static int h_unixcodec(const char *ext,Buf *out,const Img *m,int quality) {
  int q=CL(quality,1,100); (void)q;
  if (!ext || (m && !m->p) || (out && out->cap<0)) return 0;
#ifdef PTM_HEIF
  if (!strcmp(ext,"heic") || !strcmp(ext,"avif")) return uc_wheif(out,m,q,*ext=='a');
#endif
#ifdef PTM_JXL
  if (!strcmp(ext,"jxl")) return !out || !m || uc_wjxl(out,m,q);
#endif
#ifdef PTM_JP2
  if (!strcmp(ext,"jp2")) return !out || !m || uc_wjp2(out,m,q);
#endif
  return 0;
}
static Img h_unixdecode(const u8 *p,int n,int w,int h) {
  if (!io_ok() || !p || n<12 || !z_dim(w,h)) return (Img){0};
#ifdef PTM_HEIF
  if (!memcmp(p+4,"ftyp",4)) return uc_heif(p,n,w,h);
#endif
#ifdef PTM_JXL
  if ((p[0]==255 && p[1]==10) || !memcmp(p+4,"JXL \r\n\207\n",8)) return uc_jxl(p,n,w,h);
#endif
#ifdef PTM_JP2
  if (!memcmp(p,"\377O\377Q",4) || !memcmp(p+4,"jP  \r\n\207\n",8)) return uc_jp2(p,n,w,h);
#endif
  return (Img){0};
}
