#pragma push_macro("ID")
#undef ID
#include <initguid.h>
#include <wincodec.h>
#pragma pop_macro("ID")
#define WI(p,fn,...) ((p)->lpVtbl->fn((p),##__VA_ARGS__))
#define WI_DROP(p) do { if(p)WI(p,Release); } while(0)
static IWICImagingFactory *wi_factory(int *leave) {
  HRESULT hr=CoInitializeEx(0,COINIT_APARTMENTTHREADED);
  *leave=SUCCEEDED(hr);
  IWICImagingFactory *f=0;
  if(*leave || hr==RPC_E_CHANGED_MODE)
    CoCreateInstance(&CLSID_WICImagingFactory,0,CLSCTX_INPROC_SERVER,&IID_IWICImagingFactory,(void **)&f);
  return f;
}
static int wi_turn(const u8 *p,int n) {
  if(*p==255 && p[1]==216) {
    Rd r={p,n,2};
    while(r.i<r.n && rd8(&r)==255) {
      int k;do k=rd8(&r);while(k==255);
      if(k==0xda || k==0xd9 || !k)break;
      if(k==1 || (k&248)==208)continue;
      int l=rd16b(&r)-2;const u8 *q=rdn(&r,l);if(!q)break;
      if(k==0xe1 && l>=6 && !memcmp(q,"Exif\0",6))return z_exif((Rd){q,l});
    }
  } else if(*p=='I'||*p=='M')return z_exif((Rd){p,n});
  else if(*p==137 || *p=='R')return i2_origin(p,n);
  return 1;
}
static u32 wi_bgr(u32 x) { return (x&0xff00ff00u)|(x&255)<<16|((x>>16)&255); }
static int wi_color(IWICImagingFactory *f,IWICBitmapFrameDecode *fr,Img *m) {
  UINT n=0;
  if(FAILED(WI(fr,GetColorContexts,0,0,&n)) || !n)return 0;
  IWICColorContext *a=0,*b=0;
  IWICColorTransform *c=0;
  int ok=SUCCEEDED(WI(f,CreateColorContext,&a)) && SUCCEEDED(WI(fr,GetColorContexts,1,&a,&n)) && n &&
    SUCCEEDED(WI(f,CreateColorContext,&b)) && SUCCEEDED(WI(b,InitializeFromExifColorSpace,1)) &&
    SUCCEEDED(WI(f,CreateColorTransformer,&c)) && SUCCEEDED(WI(c,Initialize,(IWICBitmapSource *)fr,a,b,&GUID_WICPixelFormat32bppBGRA)) &&
    SUCCEEDED(WI(c,CopyPixels,0,m->w*4,m->w*m->h*4,(BYTE *)m->p));
  WI_DROP(c);WI_DROP(b);WI_DROP(a);
  return ok;
}
static Img wi_read(IWICImagingFactory *f,const u8 *p,int n,int w,int h) {
  Img m={0};
  IWICStream *in=0;
  IWICBitmapDecoder *dec=0;
  IWICBitmapFrameDecode *fr=0;
  IWICFormatConverter *conv=0;
  UINT count,X=0,Y=0;
  if(!f || n<12 || !z_dim(w,h) || !io_ok() || FAILED(WI(f,CreateStream,&in)) ||
     FAILED(WI(in,InitializeFromMemory,(BYTE *)p,n)) ||
     FAILED(WI(f,CreateDecoderFromStream,(IStream *)in,0,WICDecodeMetadataCacheOnDemand,&dec)) ||
     FAILED(WI(dec,GetFrameCount,&count)))goto done;
  if(z_word(p)!=65536 && z_word(p)!=131072)count=MIN(count,1);
  for(UINT i=0;i<count && i<65536;i++) {
    if(FAILED(WI(dec,GetFrame,i,&fr)))continue;
    if(SUCCEEDED(WI(fr,GetSize,&X,&Y)) && ((X==w&&Y==h)||(X==h&&Y==w)))break;
    WI(fr,Release);fr=0;
  }
  if(!fr || !(m=i2_img(X,Y)).p)goto done;
  if(!wi_color(f,fr,&m) && (FAILED(WI(f,CreateFormatConverter,&conv)) ||
    FAILED(WI(conv,Initialize,(IWICBitmapSource *)fr,&GUID_WICPixelFormat32bppBGRA,WICBitmapDitherTypeNone,0,0,WICBitmapPaletteTypeCustom)) ||
    FAILED(WI(conv,CopyPixels,0,X*4,X*Y*4,(BYTE *)m.p))))m_free(m.p),m=(Img){0};
done:
  WI_DROP(conv);WI_DROP(fr);WI_DROP(dec);WI_DROP(in);
  if(m.p) {
    int o=X==w?wi_turn(p,n):1;
    FR(i,w*h)m.p[i]=wi_bgr(m.p[i]);
    if(o>1) { Img a=i2_turn(&m,o);m_free(m.p),m=a; }
  }
  return m;
}
static Img h_windecode(const u8 *p,int n,int w,int h) {
  if(!p || n<12 || !z_dim(w,h) || !io_ok())return (Img){0};
  int leave;
  IWICImagingFactory *f=wi_factory(&leave);
  Img m={0};
  if(!memcmp(p,"icns",4)) {
    Rd r={p,n,8};
    while(!m.p && r.i<=n-8) {
      r.i+=4;u32 len=rd32b(&r);
      if(len<8 || len-8>(u32)(n-r.i))break;
      if(dm_boxes(p+r.i,len-8)==dm_size(w,h))m=wi_read(f,p+r.i,len-8,w,h);
      r.i+=len-8;
    }
  }
  if(!m.p)m=wi_read(f,p,n,w,h);
  WI_DROP(f);if(leave)CoUninitialize();
  return m;
}
typedef struct { IStream base; Buf *b; int pos; } WIFile;
static HRESULT STDMETHODCALLTYPE wi_query(IStream *s,REFIID id,void **out) {
  if(!out)return E_POINTER;
  *out=IsEqualIID(id,&IID_IUnknown)||IsEqualIID(id,&IID_IStream)||IsEqualIID(id,&IID_ISequentialStream)?s:0;
  return *out?S_OK:E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE wi_keep(IStream *s) { return 1; }
static HRESULT STDMETHODCALLTYPE wi_get(IStream *s,void *p,ULONG n,ULONG *got) {
  WIFile *v=(WIFile *)s;Buf *b=v->b;
  ULONG k=MIN(n,(ULONG)MAX(0,b->n-v->pos));
  if(k)memcpy(p,b->p+v->pos,k),v->pos+=k;
  if(got)*got=k;
  return k==n?S_OK:S_FALSE;
}
static HRESULT STDMETHODCALLTYPE wi_put(IStream *s,const void *p,ULONG n,ULONG *got) {
  WIFile *v=(WIFile *)s;Buf *b=v->b;
  if(got)*got=0;
  if(n>(u32)(MEM_MAX-v->pos)||!z_room(b,MAX(0,v->pos+(int)n-b->n)))return STG_E_MEDIUMFULL;
  if(v->pos>b->n)memset(b->p+b->n,0,v->pos-b->n);
  if(n)memcpy(b->p+v->pos,p,n);
  v->pos+=n,b->n=MAX(b->n,v->pos);
  if(got)*got=n;
  return S_OK;
}
static HRESULT STDMETHODCALLTYPE wi_seek(IStream *s,LARGE_INTEGER delta,DWORD from,ULARGE_INTEGER *pos) {
  WIFile *v=(WIFile *)s;
  int at=from==STREAM_SEEK_SET?0:from==STREAM_SEEK_CUR?v->pos:v->b->n;
  if(from>STREAM_SEEK_END || delta.QuadPart< -at || delta.QuadPart>MEM_MAX-at)return STG_E_INVALIDFUNCTION;
  v->pos=at+(int)delta.QuadPart;
  if(pos)pos->QuadPart=v->pos;
  return S_OK;
}
static HRESULT STDMETHODCALLTYPE wi_size(IStream *s,ULARGE_INTEGER size) {
  Buf *b=((WIFile *)s)->b;
  if(size.QuadPart>MEM_MAX)return STG_E_MEDIUMFULL;
  if((int)size.QuadPart>b->n)put(b,0,(int)size.QuadPart-b->n);else b->n=size.QuadPart;
  return b->cap<0?STG_E_MEDIUMFULL:S_OK;
}
static HRESULT STDMETHODCALLTYPE wi_copy(IStream *s,IStream *dst,ULARGE_INTEGER n,ULARGE_INTEGER *r,ULARGE_INTEGER *w) { return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE wi_commit(IStream *s,DWORD flags) { return ((WIFile *)s)->b->cap<0?STG_E_WRITEFAULT:S_OK; }
static HRESULT STDMETHODCALLTYPE wi_revert(IStream *s) { return STG_E_INVALIDFUNCTION; }
static HRESULT STDMETHODCALLTYPE wi_lock(IStream *s,ULARGE_INTEGER pos,ULARGE_INTEGER n,DWORD type) { return STG_E_INVALIDFUNCTION; }
static HRESULT STDMETHODCALLTYPE wi_stat(IStream *s,STATSTG *st,DWORD flags) {
  *st=(STATSTG){.type=STGTY_STREAM,.grfMode=STGM_READWRITE};st->cbSize.QuadPart=((WIFile *)s)->b->n;
  return S_OK;
}
static HRESULT STDMETHODCALLTYPE wi_clone(IStream *s,IStream **clone) { return E_NOTIMPL; }
static IStreamVtbl wi_vt={wi_query,wi_keep,wi_keep,wi_get,wi_put,wi_seek,wi_size,wi_copy,wi_commit,wi_revert,wi_lock,wi_lock,wi_stat,wi_clone};
static HRESULT wi_pixels(IWICBitmapFrameEncode *fr,const Img *m,int flat) {
  GUID fmt=GUID_WICPixelFormat32bppBGRA;
  if(FAILED(WI(fr,SetSize,m->w,m->h)) || FAILED(WI(fr,SetPixelFormat,&fmt)))return E_FAIL;
  #define WI_FMT(x) IsEqualGUID(&fmt,&GUID_WICPixelFormat##x)
  if(!flat && WI_FMT(32bppRGBA))return WI(fr,WritePixels,m->h,4*m->w,m->w*m->h*4,(BYTE *)m->p);
  int bgr=WI_FMT(32bppBGRA)||WI_FMT(32bppPBGRA)||WI_FMT(24bppBGR)||WI_FMT(32bppBGR);
  int step=WI_FMT(24bppBGR)||WI_FMT(24bppRGB)?3:4,pm=WI_FMT(32bppPBGRA)||WI_FMT(32bppPRGBA);
  if(!bgr && !pm && !WI_FMT(32bppRGBA) && !WI_FMT(32bppRGB) && !WI_FMT(24bppRGB))return WINCODEC_ERR_UNSUPPORTEDPIXELFORMAT;
  #undef WI_FMT
  int stride=m->w*step,rows=MIN(m->h,(1<<18)/stride);
  u8 *data=m_alloc(rows*stride);
  if(!data)return E_OUTOFMEMORY;
  HRESULT hr=S_OK;
  for(int y=0;y<m->h && SUCCEEDED(hr);y+=rows) {
    int h=MIN(rows,m->h-y);
    FR(i,m->w*h) {
      u32 c=m->p[y*m->w+i];
      if(flat)c=over(~0u,premul(c));else if(pm)c=premul(c);
      if(bgr)c=wi_bgr(c);
      memcpy(data+i*step,&c,step);
    }
    hr=WI(fr,WritePixels,h,stride,h*stride,data);
  }
  return m_free(data),hr;
}
enum { WI_HEIC,WI_AVIF,WI_JXL,WI_JP2,WI_N };
static int wi_encode(REFCLSID cls,int kind,Buf *out,const Img *m,int quality,int flat) {
  if(!m || !m->p || !z_dim(m->w,m->h) || out->cap<0 || out->n || !io_ok())return 0;
  IWICBitmapEncoder *enc=0;
  IWICBitmapFrameEncode *fr=0;
  IPropertyBag2 *opts=0;
  WIFile file={{&wi_vt},out};
  int ok=0;
  if(FAILED(CoCreateInstance(cls,0,CLSCTX_INPROC_SERVER,&IID_IWICBitmapEncoder,(void **)&enc)) ||
     FAILED(WI(enc,Initialize,&file.base,WICBitmapEncoderNoCache)) || FAILED(WI(enc,CreateNewFrame,&fr,&opts)))goto done;
  if(opts) {
    PROPBAG2 key={.pstrName=L"ImageQuality"};
    VARIANT val={0};V_VT(&val)=VT_R4,V_R4(&val)=CL(quality,1,100)*.01f;
    WI(opts,Write,1,&key,&val);
    if(kind==WI_AVIF) {
      key.pstrName=L"HeifCompressionMethod";V_VT(&val)=VT_UI1,V_UI1(&val)=3;
      WI(opts,Write,1,&key,&val);
    }
  }
  ok=SUCCEEDED(WI(fr,Initialize,opts)) && SUCCEEDED(wi_pixels(fr,m,flat)) &&
    SUCCEEDED(WI(fr,Commit)) && SUCCEEDED(WI(enc,Commit));
done:
  WI_DROP(opts);WI_DROP(fr);WI_DROP(enc);
  return ok && out->cap>=0 && out->n>0 && io_ok();
}
static int wi_matches(int kind,const Buf *b) {
  if(b->n<12 || b->cap<0)return 0;
  const u8 *p=b->p;
  if(kind==WI_JXL)return (p[0]==255 && p[1]==10) || !memcmp(p+4,"JXL \r\n\207\n",8);
  if(kind==WI_JP2)return !memcmp(p+4,"jP  \r\n\207\n",8);
  Rd a=dm_get((Rd){p,b->n},"ftyp");
  int hevc=0;
  for(int i=0;i+4<=a.n;i+=4)if(i!=4) {
    const u8 *s=a.p+i;
    if(!memcmp(s,"avif",4)||!memcmp(s,"avis",4))return kind==WI_AVIF;
    if(!memcmp(s,"heic",4)||!memcmp(s,"heix",4)||!memcmp(s,"hevc",4)||!memcmp(s,"hevx",4))hevc=1;
  }
  return kind==WI_HEIC && hevc;
}
static const char *const wi_ext[WI_N]={"heic","avif","jxl","jp2"};
static struct { CLSID id; int ok,alpha; } wi_codec[WI_N];
static int wi_probe(IWICImagingFactory *f,REFCLSID cls,int k) {
  u32 pix[64*64];Img m={pix,64,64};Buf b={0};
  FR(i,LEN(pix))pix[i]=RGBA(4*(i%64),i>>4,112,255);
  int ok=wi_encode(cls,k,&b,&m,85,0) && wi_matches(k,&b) && dm_read(b.p,b.n)==dm_size(64,64);
  if(ok) {
    wi_codec[k].ok=1,wi_codec[k].id=*cls;
    FR(i,LEN(pix)/2)pix[i]=(pix[i]&0xffffffu)|0x40000000u;
    b.n=0;
    if(wi_encode(cls,k,&b,&m,85,0) && wi_matches(k,&b)) {
      Img d=wi_read(f,b.p,b.n,64,64);
      if(d.p) {
        int a=d.p[16*64+16]>>24,c=d.p[48*64+48]>>24;
        wi_codec[k].alpha=a>44 && a<84 && c>235;
        m_free(d.p);
      }
    }
  }
  return m_free(b.p),ok;
}
static int wi_extends(const WCHAR *s,const char *ext) {
  for(;*s;s++)if(*s=='.') {
    int i=0;
    while(ext[i] && (s[i+1]|32)==ext[i])i++;
    if(!ext[i] && (!s[i+1] || s[i+1]==',' || s[i+1]==';' || s[i+1]==' '))return 1;
  }
  return 0;
}
static void wi_scan(void) {
  int leave;
  IWICImagingFactory *f=wi_factory(&leave);
  IEnumUnknown *e=0; IUnknown *p; ULONG n;
  if(f && SUCCEEDED(WI(f,CreateComponentEnumerator,WICEncoder,WICComponentEnumerateDefault,&e))) {
    while(io_ok() && WI(e,Next,1,&p,&n)==S_OK) {
      IWICBitmapEncoderInfo *info=0;
      if(SUCCEEDED(WI(p,QueryInterface,&IID_IWICBitmapEncoderInfo,(void **)&info))) {
        WCHAR s[512]={0};UINT len;CLSID cls;
        if(SUCCEEDED(WI(info,GetCLSID,&cls)) && SUCCEEDED(WI(info,GetFileExtensions,LEN(s),s,&len)) && len<=LEN(s)) {
          s[LEN(s)-1]=0;
          int heif=wi_extends(s,"heif")||wi_extends(s,"heic")||wi_extends(s,"hif");
          FR(i,WI_N)if(!wi_codec[i].ok && ((i<=WI_AVIF && heif) || wi_extends(s,wi_ext[i])))wi_probe(f,&cls,i);
        }
        WI(info,Release);
      }
      WI(p,Release);
    }
  }
  WI_DROP(e);WI_DROP(f);if(leave)CoUninitialize();
}
static int wi_find(const char *ext) {
  static int seen;
  FR(i,WI_N)if(!strcmp(ext,wi_ext[i])) {
    if(!seen && io_ok() && io_left()>MIB)seen=1,wi_scan();
    if(wi_codec[i].ok)return i;
  }
  return -1;
}
static int h_winalpha(const char *ext) { int k=wi_find(ext);return k>=0&&wi_codec[k].alpha; }
static int h_wincodec(const char *ext,Buf *out,const Img *m,int quality) {
  int k=wi_find(ext);
  if(k<0)return 0;
  if(!out || !m)return 1;
  if(!m->p || !z_dim(m->w,m->h) || out->cap<0 || !io_ok())return 0;
  HRESULT hr=CoInitializeEx(0,COINIT_APARTMENTTHREADED);
  if(FAILED(hr) && hr!=RPC_E_CHANGED_MODE)return 0;
  int ok=wi_encode(&wi_codec[k].id,k,out,m,quality,!wi_codec[k].alpha && !i2_opaque(m)) && wi_matches(k,out);
  if(SUCCEEDED(hr))CoUninitialize();
  return ok;
}
#undef WI_DROP
#undef WI
