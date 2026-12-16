#pragma push_macro("ID")
#undef ID
#include <initguid.h>
#include <d2d1.h>
#include <dwrite_1.h>
#pragma pop_macro("ID")
#define DW(f,fn,...) ((f)->lpVtbl->fn((f),##__VA_ARGS__))
#define DW_DROP(f) do { if(f)DW(f,Release); } while(0)
static IDWriteFactory *dw_factory;
static WCHAR dw_locale[LOCALE_NAME_MAX_LENGTH];
static BOOL CALLBACK dw_load(PINIT_ONCE o,void *arg,void **ctx) {
  HMODULE lib=LoadLibraryExW(L"dwrite.dll",0,LOAD_LIBRARY_SEARCH_SYSTEM32);
  HRESULT (WINAPI *create)(DWRITE_FACTORY_TYPE,REFIID,IUnknown **)=(void *)(lib?GetProcAddress(lib,"DWriteCreateFactory"):0);
  if(!GetUserDefaultLocaleName(dw_locale,LEN(dw_locale)))wcscpy(dw_locale,L"en-us");
  if(!create||FAILED(create(DWRITE_FACTORY_TYPE_SHARED,&IID_IDWriteFactory,(IUnknown **)&dw_factory))) {
    if(lib)FreeLibrary(lib);
    dw_factory=0;
  }
  return TRUE;
}
static IDWriteFontCollection *dw_fonts(int refresh) {
  static INIT_ONCE once=INIT_ONCE_STATIC_INIT;
  IDWriteFontCollection *c=0;
  if(InitOnceExecuteOnce(&once,dw_load,0,0) && dw_factory)
    DW(dw_factory,GetSystemFontCollection,&c,refresh);
  return c;
}
static void dw_name(IDWriteLocalizedStrings *s,char *out) {
  *out=0;
  if(!s)return;
  UINT32 index=0,len;BOOL found=0;
  WCHAR w[513];
  DW(s,FindLocaleName,dw_locale,&index,&found);
  if(!found)DW(s,FindLocaleName,L"en-us",&index,&found);
  if(!found)index=0;
  if(SUCCEEDED(DW(s,GetStringLength,index,&len)) && len<LEN(w) &&
     SUCCEEDED(DW(s,GetString,index,w,len+1)) && !WideCharToMultiByte(CP_UTF8,0,w,-1,out,513,0,0))*out=0;
  DW(s,Release);
}
static void dw_info(IDWriteFont *f,int item,char *out) {
  IDWriteLocalizedStrings *s=0;BOOL found;
  if(item)DW(f,GetInformationalStrings,item,&s,&found);else DW(f,GetFaceNames,&s);
  dw_name(s,out);
}
static int dw_path(IDWriteFont *f,char *out) {
  IDWriteFontFace *face=0;
  IDWriteFontFile *file=0;
  IDWriteFontFileLoader *loader=0;
  IDWriteLocalFontFileLoader *local=0;
  UINT32 count=1,n,len;int index=-1;
  const void *key;
  WCHAR path[8193];
  if(SUCCEEDED(DW(f,CreateFontFace,&face)) && SUCCEEDED(DW(face,GetFiles,&count,&file)) && count==1 &&
     SUCCEEDED(DW(file,GetReferenceKey,&key,&n)) && SUCCEEDED(DW(file,GetLoader,&loader)) &&
     SUCCEEDED(DW(loader,QueryInterface,&IID_IDWriteLocalFontFileLoader,(void **)&local)) &&
     SUCCEEDED(DW(local,GetFilePathLengthFromKey,key,n,&len)) && len<LEN(path) &&
     SUCCEEDED(DW(local,GetFilePathFromKey,key,n,path,len+1)) && WideCharToMultiByte(CP_UTF8,0,path,-1,out,8193,0,0))
    index=DW(face,GetIndex);
  DW_DROP(local);DW_DROP(loader);DW_DROP(file);DW_DROP(face);
  return index;
}
static int h_dwrite(void) {
  IDWriteFontCollection *c=dw_fonts(1);
  if(!c)return 0;
  UINT32 count=DW(c,GetFontFamilyCount);
  int more=1,start=font_scan.n;
  for(UINT32 i=0;i<count&&more;i++) {
    IDWriteFontFamily *family;
    if(FAILED(DW(c,GetFontFamily,i,&family)))continue;
    IDWriteLocalizedStrings *names=0;
    char name[513],group[513],style[513],ps[513],path[8193];
    DW(family,GetFamilyNames,&names);dw_name(names,group);
    UINT32 n=DW(family,GetFontCount);
    for(UINT32 j=0;j<n&&more;j++) {
      IDWriteFont *f;
      if(FAILED(DW(family,GetFont,j,&f)))continue;
      int index=DW(f,GetSimulations)?-1:dw_path(f,path);
      if(index>=0) {
        dw_info(f,0,style),dw_info(f,DWRITE_INFORMATIONAL_STRING_FULL_NAME,name);
        dw_info(f,DWRITE_INFORMATIONAL_STRING_POSTSCRIPT_NAME,ps);
        more=h_face(name,group,style,ps,path,index);
      }
      DW(f,Release);
    }
    DW(family,Release);
  }
  DW(c,Release);
  return font_scan.n>start;
}
enum { DW_EM=128 };
static void *h_faceopen(const Face *v) {
  WCHAR name[513]; UINT32 index;BOOL found;
  if(!v||!*v->family||!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,v->family,-1,name,LEN(name)))return 0;
  IDWriteFontCollection *c=dw_fonts(0);
  if(!c)return 0;
  IDWriteTextFormat *fmt=0;
  IDWriteFontFamily *family;
  if(SUCCEEDED(DW(c,FindFamilyName,name,&index,&found)) && found && SUCCEEDED(DW(c,GetFontFamily,index,&family))) {
    UINT32 n=DW(family,GetFontCount);
    for(UINT32 j=0;j<n&&!fmt;j++) {
      IDWriteFont *f;char label[513];
      if(FAILED(DW(family,GetFont,j,&f)))continue;
      dw_info(f,*v->ps?DWRITE_INFORMATIONAL_STRING_POSTSCRIPT_NAME:0,label);
      if(!DW(f,GetSimulations)&&!font_cmp(label,*v->ps?v->ps:v->style))
        DW(dw_factory,CreateTextFormat,name,c,f->lpVtbl->GetWeight(f),f->lpVtbl->GetStyle(f),f->lpVtbl->GetStretch(f),DW_EM,dw_locale,&fmt);
      DW(f,Release);
    }
    DW(family,Release);
  }
  DW(c,Release);
  if(fmt)DW(fmt,SetWordWrapping,DWRITE_WORD_WRAPPING_NO_WRAP);
  return fmt;
}
static void h_faceclose(void *face) {
  IDWriteTextFormat *f=face;DW_DROP(f);
}
typedef IDWriteTextRenderer DWRenderer;
typedef IDWriteGeometrySink DWSink;
typedef struct { DWSink sink; TPath t; float x,y; TChar *caret; UINT32 units; } DWPath;
static HRESULT dw_object(void *p,REFIID id,void **out,int accepts) {
  if(!out)return E_POINTER;
  *out=accepts||IsEqualIID(id,&IID_IUnknown)?p:0;
  return *out?S_OK:E_NOINTERFACE;
}
static HRESULT STDMETHODCALLTYPE dw_query(IUnknown *p,REFIID id,void **out) {
  return dw_object(p,id,out,IsEqualIID(id,&IID_ID2D1SimplifiedGeometrySink));
}
static ULONG STDMETHODCALLTYPE dw_ref(IUnknown *p) { return 1; }
static void STDMETHODCALLTYPE dw_fill(DWSink *s,D2D1_FILL_MODE m) {}
static void STDMETHODCALLTYPE dw_flags(DWSink *s,D2D1_PATH_SEGMENT f) {}
static V dw_point(DWPath *d,D2D1_POINT_2F p) { return (V){d->x+p.x/DW_EM,d->y+p.y/DW_EM}; }
static void STDMETHODCALLTYPE dw_begin(DWSink *s,D2D1_POINT_2F p,D2D1_FIGURE_BEGIN b) {
  DWPath *d=(DWPath *)s;t_move(&d->t,dw_point(d,p));
}
static void STDMETHODCALLTYPE dw_lines(DWSink *s,const D2D1_POINT_2F *p,UINT n) {
  DWPath *d=(DWPath *)s;
  for(UINT i=0;i<n&&!d->t.fail;i++)t_lineto(&d->t,dw_point(d,p[i]));
}
static void STDMETHODCALLTYPE dw_curves(DWSink *s,const D2D1_BEZIER_SEGMENT *p,UINT n) {
  DWPath *d=(DWPath *)s;
  for(UINT i=0;i<n&&!d->t.fail;i++,p++)
    t_cubicto(&d->t,dw_point(d,p->point1),dw_point(d,p->point2),dw_point(d,p->point3));
}
static void STDMETHODCALLTYPE dw_end(DWSink *s,D2D1_FIGURE_END b) {
  if(b==D2D1_FIGURE_END_CLOSED)t_closepath(&((DWPath *)s)->t);
}
static HRESULT STDMETHODCALLTYPE dw_close(DWSink *s) { return ((DWPath *)s)->t.fail?E_OUTOFMEMORY:S_OK; }
static const ID2D1SimplifiedGeometrySinkVtbl dw_sink={{dw_query,dw_ref,dw_ref},dw_fill,dw_flags,dw_begin,dw_lines,dw_curves,dw_end,dw_close};
static HRESULT STDMETHODCALLTYPE dw_renderer(DWRenderer *p,REFIID id,void **out) {
  return dw_object(p,id,out,IsEqualIID(id,&IID_IDWritePixelSnapping)||IsEqualIID(id,&IID_IDWriteTextRenderer));
}
static ULONG STDMETHODCALLTYPE dw_keep(DWRenderer *p) { return 1; }
static HRESULT STDMETHODCALLTYPE dw_snap(DWRenderer *p,void *ctx,BOOL *off) { return *off=TRUE,S_OK; }
static HRESULT STDMETHODCALLTYPE dw_xform(DWRenderer *p,void *ctx,DWRITE_MATRIX *m) { return *m=(DWRITE_MATRIX){1,0,0,1,0,0},S_OK; }
static HRESULT STDMETHODCALLTYPE dw_dpi(DWRenderer *p,void *ctx,float *z) { return *z=1,S_OK; }
static HRESULT STDMETHODCALLTYPE dw_glyphs(DWRenderer *p,void *ctx,float x,float y,DWRITE_MEASURING_MODE m,const DWRITE_GLYPH_RUN *g,
    const DWRITE_GLYPH_RUN_DESCRIPTION *desc,IUnknown *fx) {
  DWPath *d=ctx;d->x=x/DW_EM;
  if(!g->glyphCount)return S_OK;
  if(d->caret && desc && desc->clusterMap && desc->textPosition<=d->units && desc->stringLength<=d->units-desc->textPosition) {
    UINT32 i=0,at=desc->textPosition;
    float sign=g->bidiLevel&1?-1:1;
    for(UINT32 j=0;j<desc->stringLength;j++) {
      while(i<desc->clusterMap[j] && i<g->glyphCount)x+=sign*g->glyphAdvances[i++];
      d->caret[at++].x=x/DW_EM;
    }
    if(at==d->units) {
      while(i<g->glyphCount)x+=sign*g->glyphAdvances[i++];
      d->caret[at].x=x/DW_EM;
    }
  }
  if(!d->t.s)return S_OK;
  HRESULT hr=DW(g->fontFace,GetGlyphRunOutline,g->fontEmSize,g->glyphIndices,g->glyphAdvances,g->glyphOffsets,g->glyphCount,g->isSideways,g->bidiLevel&1,&d->sink);
  return FAILED(hr)?hr:dw_close(&d->sink);
}
#define DW_DECOR DWRenderer *r,void *ctx,float x,float y
static HRESULT STDMETHODCALLTYPE dw_underline(DW_DECOR,const DWRITE_UNDERLINE *u,IUnknown *f) { return S_OK; }
static HRESULT STDMETHODCALLTYPE dw_strike(DW_DECOR,const DWRITE_STRIKETHROUGH *u,IUnknown *f) { return S_OK; }
static HRESULT STDMETHODCALLTYPE dw_inline(DW_DECOR,IDWriteInlineObject *o,BOOL s,BOOL rtl,IUnknown *f) { return E_NOTIMPL; }
#undef DW_DECOR
static IDWriteTextRendererVtbl dw_render={dw_renderer,dw_keep,dw_keep,dw_snap,dw_xform,dw_dpi,dw_glyphs,dw_underline,dw_strike,dw_inline};
static int h_faceline(void *face,const char *p,int len,float track,int align,float y,TChar *ch,Shape *out,float *width) {
  if(!face || (unsigned)len>T_MAX || !isfinite(track+y))return -1;
  ch[0]=(TChar){0},*width=0;
  if(!len)return 0;
  DWRITE_CLUSTER_METRICS stack[160],*cm=len<=128?stack:malloc(len*(sizeof *cm+sizeof(WCHAR)));
  if(!cm)return -1;
  WCHAR *w=(WCHAR *)(cm+len);WORD *types=(WORD *)cm;
  int units=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,p,len,w,len);
  IDWriteTextLayout *line=0;
  int last=0,pos=0,result=-1,rtl=0;
  if(units<=0 || FAILED(DW(dw_factory,CreateTextLayout,w,units,face,1<<22,DW_EM*8,&line)))goto done;
  for(int i=0;i<units;i++) {
    int c=w[i];last=i;ch[i]=(TChar){pos};
    if(IS_HIGH_SURROGATE(c))pos+=4,ch[++i]=(TChar){-1};else pos+=1+(c>=128)+(c>=2048);
  }
  if(GetStringTypeW(CT_CTYPE2,w,units,types))FR(i,units)
    if(types[i]==C2_LEFTTORIGHT || types[i]==C2_RIGHTTOLEFT) { rtl=types[i]==C2_RIGHTTOLEFT;break; }
  if(rtl)DW(line,SetReadingDirection,DWRITE_READING_DIRECTION_RIGHT_TO_LEFT);
  IDWriteTextLayout1 *extra;
  if(SUCCEEDED(DW(line,QueryInterface,&IID_IDWriteTextLayout1,(void **)&extra))) {
    DWRITE_TEXT_RANGE r={0,units};
    DW(extra,SetPairKerning,TRUE,r);
    if(track&&last)r.length=last,DW(extra,SetCharacterSpacing,0,track*DW_EM,0,r);
    DW(extra,Release);
  }
  DWRITE_TEXT_METRICS metrics;UINT32 count;
  if(FAILED(DW(line,GetMetrics,&metrics)) || !isfinite(metrics.widthIncludingTrailingWhitespace))goto done;
  float size=metrics.widthIncludingTrailingWhitespace;
  *width=size/DW_EM;
  if(rtl && FAILED(DW(line,SetMaxWidth,MAX(size,1))))goto done;
  float dx=-size*align*.5f;
  if(FAILED(DW(line,GetClusterMetrics,cm,units,&count)))goto done;
  int mixed=rtl,i=0;
  float x=0;
  for(UINT32 j=0;j<count;j++) {
    int end=i+cm[j].length; if(end>units)goto done;
    mixed|=cm[j].isRightToLeft;
    while(i<end)ch[i++].x=(dx+(rtl?size-x:x))/DW_EM;
    x+=cm[j].width;
  }
  if(i!=units)goto done;
  ch[i]=(TChar){len,0,(dx+(rtl?0:size))/DW_EM};
  if(out||mixed) {
    int old=out?out->nn:0;
    DWRenderer renderer={&dw_render};
    DWPath d={{&dw_sink},{.s=out},0,y,mixed?ch:0,units};
    if(FAILED(DW(line,Draw,&d,&renderer,dx,0)) || d.t.fail){if(out)out->nn=old;goto done;}
  }
  for(i=0;i<units;) {
    int j=i+1;
    while(j<units && ch[j].x==ch[i].x)j++;
    if(j>i+1 && j-i<=4 && ch[j].x>ch[i].x) {
      int k=i;
      while(k<j && (unsigned)((w[k]|32)-'a')<26)k++;
      if(k==j)for(k=i+1;k<j;k++)ch[k].x=ch[i].x+(ch[j].x-ch[i].x)*(k-i)/(j-i);
    }
    i=j;
  }
  result=0;
  FR(j,units)if(ch[j].pos>=0)ch[result++]=ch[j];
  ch[result]=ch[units];
done:
  DW_DROP(line);if(cm!=stack)free(cm);
  return result;
}
#undef DW_DROP
#undef DW
