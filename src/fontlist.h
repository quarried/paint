static int h_face(const char *name,const char *family,const char *style,const char *ps,const char *path,int index) {
#if defined(PTM_FT) && defined(PTM_FC)
  if (!path || !*path) return 1;
#else
  if (!path || !i_ext("ttf otf ttc otc",path)) return 1;
#endif
  if (!style) style="";
  if (!ps) ps="";
  if (!family || !*family) family=name&&*name?name:ps;
  if (!*family || *family=='.' || *family=='@' || *ps=='.') return 1;
  char full[512];
  if (!name || !*name) snprintf(full,sizeof full,"%s%s%s",family,*style?" ":"",style),name=full;
  return *name=='.' || *name=='@' || font_add(name,family,style,ps,path,index);
}
#if defined(PTM_APPLE) && defined(__OBJC__)
#import <CoreText/CoreText.h>
static void h_fontlist(void) {
  @autoreleasepool {
    CTFontCollectionRef fonts=CTFontCollectionCreateFromAvailableFonts(NULL);
    if (!fonts) return;
    id file=(id)kCTFontURLAttribute,name=(id)kCTFontDisplayNameAttribute,family=(id)kCTFontFamilyNameAttribute;
    id style=(id)kCTFontStyleNameAttribute,ps=(id)kCTFontNameAttribute;
    NSSet *keys=[NSSet setWithObjects:file,name,family,style,ps,nil];
    NSArray *all=(NSArray *)CTFontCollectionCopyFontAttributes(fonts,(CFSetRef)keys,0);
    for (NSDictionary *d in all) {
      NSURL *url=d[file];
      if (![url isKindOfClass:[NSURL class]] || !url.isFileURL) continue;
      const char *path=url.path.UTF8String;
      if (path && !h_face([d[name] UTF8String],[d[family] UTF8String],[d[style] UTF8String],[d[ps] UTF8String],path,i_ext("ttc otc",path)?-1:0)) break;
    }
    [all release]; CFRelease(fonts);
  }
}
#elif defined(PTM_FC)
#include <fontconfig/fontconfig.h>
static const char *h_fc(FcPattern *p,const char *key) {
  FcChar8 *s=0;
  return FcPatternGetString(p,key,0,&s)==FcResultMatch?(const char *)s:"";
}
static void h_fontlist(void) {
  FcConfig *cfg=FcConfigGetCurrent();
  FcFontSet *fonts=cfg?FcConfigGetFonts(cfg,FcSetSystem):0;
  if (!fonts) return;
#ifdef PTM_FT
  FR(legacy,2)
#endif
  FR(i,fonts->nfont) {
    FcPattern *f=fonts->fonts[i]; int index=0; FcBool outline=FcTrue;
    FcPatternGetInteger(f,FC_INDEX,0,&index);
    FcPatternGetBool(f,FC_OUTLINE,0,&outline);
    if (!outline || index<0) continue;
    const char *path=h_fc(f,FC_FILE);
#ifdef PTM_FT
    if (legacy==!!i_ext("ttf otf otc ttc",path)) continue;
#else
    if (index>65535) continue;
#endif
#ifdef FC_VARIABLE
    FcBool variable=0;
    if (FcPatternGetBool(f,FC_VARIABLE,0,&variable)==FcResultMatch && variable && !index) continue;
#endif
    if (!h_face(h_fc(f,FC_FULLNAME),h_fc(f,FC_FAMILY),h_fc(f,FC_STYLE),h_fc(f,FC_POSTSCRIPT_NAME),path,index)) return;
  }
}
#else
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/stat.h>
#endif
static int h_names(Rd n,const char *path,int index) {
  int score[7]={0}; char names[7][192]={{0}};
  n.i=2;
  int count=rd16b(&n),strings=rd16b(&n);
  if (count>4096 || strings>n.n || 6+12*count>n.n) return 1;
  FR(i,count) {
    int plat=rd16b(&n),enc=rd16b(&n),lang=rd16b(&n),id=rd16b(&n),len=rd16b(&n),at=rd16b(&n);
    int rank=(lang==0x409?8:0)+(plat==3?4:plat==0?3:1)+(id>=16);
    if (id==16 || id==17) id-=15;
    if ((id!=1 && id!=2 && id!=4 && id!=6) || score[id]>=rank || (plat!=3 && plat!=0 && (plat!=1 || enc))) continue;
    Rd r=t_span(n,strings+at,len); char text[192]; int j=0;
    while (r.i<r.n && j<(int)sizeof text-4) {
      int c=plat==1?rd8(&r):rd16b(&r);
      if (c>=0xd800 && c<0xdc00 && r.i+2<=r.n) {
        int d=rd16b(&r);
        if (d>=0xdc00 && d<0xe000) c=0x10000+1024*(c-0xd800)+d-0xdc00;
        else r.i-=2;
      }
      if (c>=32 && c!=127) j+=utf_write(text+j,c);
    }
    if (j && !r.err) text[j]=0,memcpy(names[id],text,j+1),score[id]=rank;
  }
  return h_face(names[4],names[1],names[2],names[6],path,index);
}
static int h_read(SDL_IOStream *f,Sint64 at,void *p,int n) {
  return SDL_SeekIO(f,at,SDL_IO_SEEK_SET)==at && SDL_ReadIO(f,p,n)==(size_t)n;
}
static int h_fontfile(const char *path) {
  if (!i_ext("ttf otf ttc otc",path)) return 1;
  SDL_IOStream *f=SDL_IOFromFile(path,"rb"); if (!f) return 1;
  Sint64 size=SDL_GetIOSize(f); int more=1;
  u8 hdr[12],tabs[16384];
  if (size>=12 && size<=1<<26 && h_read(f,0,hdr,12)) {
    int ttc=!memcmp(hdr,"ttcf",4);
    u32 count=ttc?t_long((Rd){hdr,12},8):1;
    for (int i=0;more && count<=1024 && (u32)i<count;i++) {
      u32 at=0;
      if (ttc && (!h_read(f,12+i*4,hdr,4) || (at=t_long((Rd){hdr,4},0))>size-12 || !h_read(f,at,hdr,12))) break;
      if (memcmp(hdr,"\0\1\0\0",4) && memcmp(hdr,"true",4) && memcmp(hdr,"OTTO",4)) continue;
      int n=t_short((Rd){hdr,12},4)*16;
      if (n>(int)sizeof tabs || !h_read(f,at+12,tabs,n)) continue;
      for (int k=0;k<n;k+=16) if (!memcmp(tabs+k,"name",4)) {
        Rd r={tabs,n,k+8}; u32 off=rd32b(&r),len=rd32b(&r);
        if (len<6 || len>1<<18 || off>size-len) break;
        u8 *p=SDL_malloc(len);
        if (!p) more=0;
        else if (h_read(f,off,p,len)) more=h_names((Rd){p,(int)len},path,i);
        SDL_free(p); break;
      }
    }
  }
  return SDL_CloseIO(f),more;
}
typedef struct { int depth,left; } HFonts;
static SDL_EnumerationResult SDLCALL h_eachfont(void *u,const char *dir,const char *file) {
  HFonts *a=u; char path[4096];
  if (a->left<=0) return SDL_ENUM_SUCCESS;
  if (*file=='.' || SDL_snprintf(path,sizeof path,"%s%s",dir,file)>=(int)sizeof path) return SDL_ENUM_CONTINUE;
  a->left--;
#ifndef _WIN32
  struct stat st;
  if (lstat(path,&st)) return SDL_ENUM_CONTINUE;
  if (S_ISDIR(st.st_mode) && a->depth<6) {
    a->depth++,SDL_EnumerateDirectory(path,h_eachfont,a),a->depth--;
  } else if (S_ISREG(st.st_mode))
#endif
  if (!h_fontfile(path)) a->left=0;
  return a->left?SDL_ENUM_CONTINUE:SDL_ENUM_SUCCESS;
}
static void h_fontdir(HFonts *a,const char *base,const char *folder) {
  char path[4096];
  if (a->left && base && *base && SDL_snprintf(path,sizeof path,"%s%s",base,folder)<(int)sizeof path) SDL_EnumerateDirectory(path,h_eachfont,a);
}
#ifdef _WIN32
static void h_fontreg(HFonts *a,HKEY root,const char *dir) {
  HKEY k;
  if (RegOpenKeyExW(root,L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Fonts",0,KEY_QUERY_VALUE,&k)) return;
  for (DWORD i=0;a->left && i<65536;i++) {
    WCHAR name[512],raw[4096]; DWORD type,n=LEN(name),size=sizeof raw-2;
    LONG status=RegEnumValueW(k,i,name,&n,NULL,&type,(BYTE *)raw,&size);
    if (status==ERROR_MORE_DATA) continue;
    if (status) break;
    raw[size/2]=0;
    if (type==REG_EXPAND_SZ) {
      WCHAR tmp[4096]; DWORD n=ExpandEnvironmentStringsW(raw,tmp,LEN(tmp));
      if (!n || n>LEN(tmp)) continue;
      memcpy(raw,tmp,n*sizeof *tmp);
    } else if (type!=REG_SZ) continue;
    if (wcslen(raw)<3 || raw[1]!=':' || (raw[2]!='\\' && raw[2]!='/')) continue;
    char path[4096];
    if (!WideCharToMultiByte(CP_UTF8,0,raw,-1,path,sizeof path,NULL,NULL)) continue;
    char *last=strrchr(path,'\\');
    if (last && dir && (size_t)(last-path)==strlen(dir) && !SDL_strncasecmp(path,dir,last-path)) continue;
    if (!h_fontfile(path)) a->left=0;
  }
  RegCloseKey(k);
}
#endif
static void h_fontlist(void) {
  HFonts a={0,65536};
#ifdef _WIN32
  const char *base[]={SDL_getenv("SystemRoot"),SDL_getenv("LOCALAPPDATA")};
  if (!base[0]) base[0]=SDL_getenv("windir");
  FR(i,2) {
    char dir[4096]={0};
    if (base[i] && *base[i]) SDL_snprintf(dir,sizeof dir,"%s%s",base[i],i?"\\Microsoft\\Windows\\Fonts":"\\Fonts");
    h_fontdir(&a,dir,"");
    h_fontreg(&a,i?HKEY_CURRENT_USER:HKEY_LOCAL_MACHINE,dir);
  }
#elif defined(__APPLE__)
  h_fontdir(&a,"/System/Library/Fonts",""); h_fontdir(&a,"/Library/Fonts","");
  h_fontdir(&a,SDL_getenv("HOME"),"/Library/Fonts");
#elif defined(__ANDROID__)
  h_fontdir(&a,"/system/fonts",""); h_fontdir(&a,"/product/fonts","");
#else
  h_fontdir(&a,"/usr/share/fonts",""); h_fontdir(&a,"/usr/local/share/fonts","");
  const char *home=SDL_getenv("HOME"),*data=SDL_getenv("XDG_DATA_HOME");
  if (data && *data) h_fontdir(&a,data,"/fonts"); else h_fontdir(&a,home,"/.local/share/fonts");
  h_fontdir(&a,home,"/.fonts");
#endif
}
#endif
