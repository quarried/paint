#include "core.h"
#include "codec.h"
#include "raster.h"
#include "scene.h"
#include "typepack.h"
#include "ui.h"
#ifdef __wasm__
#pragma clang attribute push(__attribute__((minsize)),apply_to=function)
#endif
#include "colors.h"
#include "brushes.h"
#include "library.h"
#include "image.h"
#include "movie.h"
#include "project.h"
#include "psd.h"
#include "abr.h"
#include "kpp.h"
#include "studio.h"
#include "layers.h"
#include "vector.h"
#include "pdf.h"
#include "odg.h"
#include "stamp.h"
#include "io.h"
#include "dimensions.h"
#ifdef __wasm__
#pragma clang attribute pop
#endif
HOST(host_set_text) void host_set_text(const char *);
HOST(host_get_text) void host_get_text(void);
HOST(host_copy) void host_copy(const void *, int);
HOST(host_paste) void host_paste(void);
static u32 clip_crc;
static void send_clip(Cel *c, M m) {
  R r = isect(CANVAS, r_bbox(m, r_bounds(c)));
  if (empty(r)) return toast("There is nothing to copy");
  Surf s = r_surf(r.x1 - r.x0, r.y1 - r.y0);
  if(!s.p)return toast("Not enough memory to copy");
  m.e -= r.x0, m.f -= r.y0, cel_draw(c,m,1,&s);
  FR(i, s.w * s.h) s.p[i] = unpremul(s.p[i]);
  Buf b = {0}; png_write(&b, &(Img){s.p, s.w, s.h}), free(s.p);
  if (b.n && b.cap >= 0) clip_crc = crc(b.p, b.n), host_copy(b.p, b.n);
  free(b.p);
}
API(app_paste) void app_paste(const u8 *p, int n) {
  if (!p || n <= 0 || n > MEM_MAX || (r_cb.c && crc(p, n) == clip_crc)) return r_paste();
  i_mode = 2, app_file("Clipboard.png", p, n), i_mode = 0;
}
static int h_place(const char *name,Img m,int mode) {
  i_mode=mode;
  const char *b=name+strlen(name);while(b>name&&b[-1]!='/'&&b[-1]!='\\')b--;
  int ok=img_place(b,&m);
  if(ok) {
    if(i_opened)i_stem(A.file,sizeof A.file,b),r_saved=D.rev,u_zoom(0);
    if(i_mode==1)tb_list();
    toast(b),ui_dirty();
  }
  return i_mode=0,ok;
}
static int h_size(const u8 *p,int n,int cost) {
  int w,h,ok=image_dimensions(p,n,&w,&h);
  if(ok<=0)return ok;
  if(io.live>=io.limit || n>io.limit-io.live || (uint64_t)w*h*cost>io.limit-io.live-n)return -1;
  return w|h<<16;
}
API(app_limit) int app_limit(int mb) {
#ifdef __wasm__
  if(mb>0)io.limit=(size_t)CL(mb,256,1024)*MIB;
#endif
  size_t left=io.live<io.limit?io.limit-io.live:0;
  return (int)MIN(io_input(),left);
}
API(app_probe) int app_probe(const u8 *p,int n) { return h_size(p,n,24); }
API(app_rgba) int app_rgba(const char *name,const u32 *p,int w,int h) {
  int ok=0,m=i_mode;i_mode=0;
  if(!z_dim(w,h) || !p || !name)return 0;
  size_t bytes=(size_t)w*h*4;
  if(io_begin(bytes))ok=h_place(name,(Img){r_dup(p,bytes),w,h},m);
  if(!io_end())return toast("Not enough memory to open image"),-1;
  return ok;
}
API(app_finger) int app_finger(void) { return A.finger; }
API(app_device) void app_device(u32 id) {
  static u32 last;
  if(!id || id==last)return;
  last=id,A.devices&=~(DEV_PRESSURE|DEV_TILT|DEV_TWIST|DEV_ERASER);
  app_pen(0,0,0);
}
API(app_sample) void app_sample(int ev, float x, float y, float p, int btn, int mods,int device,double ms) {
  static float px,py,vel,pressure,last;
  static int kind;
  static double at;
  if (!isfinite(x+y+p+ms)) return;
  int tip=device==DEV_PEN || device==DEV_FORCE;
  if (!ev) pen_active=1,kind=device,px=x,py=y,at=ms,vel=.3f,last=CL(p,0.f,1.f);
  if (pen_active && device!=kind && ev!=3) {
    if ((device|kind)!=DEV_FORCE) return;
    if (!kind && r_op.k==O_STROKE && !sk.dist) {
      float q=pen_curve(A.force,MAX(p,0),1);
      sk.start[PEN_P]=sk.pos[PEN_P]=sk.mid[PEN_P]=sk.last[PEN_P]=sk.sm[PEN_P]=sk.raw[PEN_P]=q;
      if(sk.nlog)sk.log[0]=sk.start;
      if(sk.n==1)r_replay(&sk.start,1,0);
    }
    if (!device) p=last;
    device=kind=DEV_FORCE,tip=1;
  }
  int was=A.devices;
  A.sensor=device;
  if (tip) A.lastpen=device;
  if (device) A.devices|=device;
  if (device==DEV_PEN) {
    if (btn==5) A.devices|=DEV_ERASER;
    if (A.tilt>.001f) A.devices|=DEV_TILT;
    if (A.twist) A.devices|=DEV_TWIST;
    if (pen_active && ev==1 && last>0 && p>0 && fabsf(last-p)>.0002f) A.devices|=DEV_PRESSURE;
  }
  if (device==DEV_TOUCH && !ev) btn=A.finger==2 || (!A.finger && A.devices&DEV_PEN) ? 6:7;
  if (A.devices!=was) ui.wake=1;
  if (ev<2) {
    A.raw=device==DEV_FORCE && p<0?-1:CL(p,0.f,1.f);
    if(A.raw<0)p=A.force.plo+.1f*(A.force.phi-A.force.plo);
    int simulated=device==DEV_PEN && !(A.devices&DEV_PRESSURE) && (p==.5f || p==1 || (!p && !last && ev==1 && (x!=px || y!=py)));
    if (ev==1 && !pen_active) pressure=1;
    else if (!ui.dlg && (A.taper==2 || (A.taper && (simulated || device==DEV_TOUCH || !device)))) {
      float dx=x-px,dy=y-py,dt=CL(ms-at,1.,60.);
      if (dx||dy) vel+=(hypotf(dx,dy)/(dt*MAX(.5f,ui.ds))-vel)*(1-expf(-dt*.09f));
      pressure=.08f+.92f/(1+1.15f*vel*vel);
      A.sensor=0;
    } else pressure=simulated?1:device==DEV_PEN?MAX(.005f,p):p;
    px=x,py=y,at=ms,last=p;
  }
  app_ptr(ev,x,y,CL(pressure,0.f,1.f),btn,mods);
  if (ev>=2) pen_active=0;
}
API(app_turn) void app_turn(void) { u_padspin = (Turn){0}; }
API(app_nav) void app_nav(int pad,float x,float y,float dx,float dy,float zoom,float rad) {
  rad = u_detent(&u_padspin,rad,1);
  if (pad) app_pad(x,y,zoom,rad); else app_gest(x,y,dx,dy,zoom,rad);
}
#if defined(PTM_ICONS) || defined(__wasm__)
#include "site.h"
#endif
#ifdef __wasm__
HOST(host_offline) int host_offline(int);
HOST(host_fonts) int host_fonts(int,int,int);
static int web_fonts(int cmd,int row,int ticket) { return host_fonts(cmd,cmd==FO_READ?font_book.v[row].ref:0,ticket); }
API(app_previous) const char *app_previous(void) { return PREVIOUS_NAME; }
API(app_release) void app_release(void *p) { m_free(p); }
API(app_icon) u32 *app_icon(int n) {
  if (n!=192 && n!=512) return 0;
  Surf a=sg_icon(n,0);
  if (a.p) FR(i,n*n) a.p[i]=unpremul(a.p[i]);
  return a.p;
}
#endif
API(app_boot) int app_boot(int w, int h, float k, int touch) {
#ifdef __wasm__
  offline_copy=host_offline,font_host=web_fonts;
#endif
  bundled_faces();
  copy_text = host_set_text, paste_text = host_get_text, r_request = host_paste, r_clipboard = send_clip, ui.touch=touch,app_init(w,h,k);
  if(touch)A.devices|=DEV_TOUCH;
  return ui.s.p && D.s;
}
API(app_mode) int app_mode(int m) { int v = i_mode; return i_mode = m, v; }
API(app_unsaved) int app_unsaved(void) { FR(i,tb_n)if(tab_dirty(i))return 1;return 0; }
API(app_pending) int app_pending(void) {
  FR(i,tb_n)if(tab_dirty(i)&&(i==tb_i?D.rev!=j_saved:tabs[i].stored!=tabs[i].d.rev))return 1;
  return 0;
}
API(app_saving) u32 app_saving(void) { return i_saving; }
API(app_location) u32 app_location(void) { return i_saving && !i_title?tabs[tb_i].location:0; }
API(app_saved) int app_saved(u32 id,int status,const char *name) {
  int tab=tb_saved(id,status>0,name);
  if(status)toast(status==1?"Saved":status==2?"Download requested":"Save failed. Choose another location");
  return tab;
}
API(app_title) const char *app_title(void) {
  static char title[128], last[96]; static int mod = -1; int diff = doc_modified();
  const char *s=tab_name(tab_index());
  if (mod == diff && !strcmp(last,s)) return 0;
  mod = diff, snprintf(last,sizeof last,"%s",s);
  snprintf(title, sizeof title, "%s%s - Paint", last, diff ? " *" : ""); return title;
}
API(app_pixels) int app_pixels(void) { return !VEC; }
API(app_typing) int app_typing(void) { return ui.bind || ui.edit || u_typing(); }
API(app_notice) void app_notice(int error) { toast(error == 1 ? "Local storage unavailable. Save a project to keep your work" : error == 3 ? "Clipboard unavailable. Try the keyboard shortcut" : error == 4 ? "Try installing from the browser menu" : error == 5 ? "File too large for available memory" : "Could not read this file"); }
API(app_flush) void app_flush(void) {
  u_flush(); if (l_due) lib_save();
  if (r_op.k || F.down) return;
  tb_autosave(),tb_list();
}

API(app_suspend) void app_suspend(void) { if(u_previewing())u_close(0); app_key(0,0,0), ras_commit(), f_finish(), app_flush(); }

#ifdef PTM_ICONS
static void host_open(void) {}
static void host_store(const char *k,const void *p,int n) {}
static void host_copy(const void *p,int n) {}
static void host_paste(void) {}
static void host_set_text(const char *s) {}
static void host_get_text(void) {}
static void host_save(const char *k,const void *p,int n) {}
#elif !defined(__wasm__)
#undef malloc
#undef calloc
#undef realloc
#undef free
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
static SDL_Window *win;
static Uint32 h_evt;
static int h_pending;
#if defined(PTM_APPLE) && defined(__OBJC__)
#define Style MacStyle
#import <AppKit/AppKit.h>
#undef Style
static id h_monitor;
static void h_trackpad(void) {
  NSWindow *w = SDL_GetPointerProperty(SDL_GetWindowProperties(win),SDL_PROP_WINDOW_COCOA_WINDOW_POINTER,0);
  if (!w) return;
  w.contentView.pressureConfiguration = [[[NSPressureConfiguration alloc] initWithPressureBehavior:NSPressureBehaviorPrimaryGeneric] autorelease];
  NSEventMask mask = NSEventMaskLeftMouseDown|NSEventMaskPressure|NSEventMaskScrollWheel|NSEventMaskMagnify|NSEventMaskRotate;
  h_monitor = [NSEvent addLocalMonitorForEventsMatchingMask:mask handler:^NSEvent *(NSEvent *n) {
    if (n.window != w) return n;
    NSView *v = w.contentView; NSPoint p = [v convertPoint:n.locationInWindow fromView:nil];
    if (!v.isFlipped) p.y = v.bounds.size.height - p.y;
    SDL_Event e = {0}; e.wheel.mouse_x = p.x, e.wheel.mouse_y = p.y;
    switch (n.type) {
      case NSEventTypeLeftMouseDown:
        if(n.subtype==NSEventSubtypeTabletPoint)return n;
        e.type = h_evt+1, e.wheel.which = !!(n.associatedEventsMask & NSEventMaskPressure), e.wheel.x = e.wheel.which ? -1 : 1;
        SDL_PushEvent(&e); return n;
      case NSEventTypePressure:
        if (n.stage <= 0) return n;
        e.type = h_evt+1, e.wheel.which = 2, e.wheel.x = n.stage>1 ? 1 : CL(n.pressure,0,1); break;
      case NSEventTypeScrollWheel:
        if (!n.hasPreciseScrollingDeltas) return n;
        if (!n.scrollingDeltaX && !n.scrollingDeltaY) return nil;
        e.type = h_evt+2, e.wheel.x = -n.scrollingDeltaX, e.wheel.y = -n.scrollingDeltaY; break;
      case NSEventTypeMagnify: e.type = h_evt+3, e.wheel.x = MAX(.05f,1+n.magnification); break;
      case NSEventTypeRotate: e.type = h_evt+3, e.wheel.x = 1, e.wheel.y = -.01745329252f*n.rotation; break;
      default: return n;
    }
    if (n.type == NSEventTypeRotate && n.phase == NSEventPhaseBegan) e.wheel.which = 1;
    return SDL_PushEvent(&e) ? nil : n;
  }];
}
#endif

#include "fontlist.h"
#if defined(PTM_APPLE) && defined(__OBJC__)
#include "fontmac.h"
#elif defined(PTM_FT)
#include "fontlinux.h"
#elif defined(PTM_DWRITE)
#include "fontwin.h"
#endif
#if defined(PTM_WIC)
#include "winimage.h"
#endif
static u8 *h_readfile(const char *path,int limit,int *n) {
  *n=0;
  SDL_PathInfo st;
  if(!path || !SDL_GetPathInfo(path,&st) || st.type!=SDL_PATHTYPE_FILE || !st.size || st.size>limit)return 0;
  SDL_IOStream *f=SDL_IOFromFile(path,"rb");
  if(!f)return 0;
  Sint64 size=SDL_GetIOSize(f);
  u8 *p=size>0 && size<=limit?SDL_malloc(size):0;
  if(p&&SDL_ReadIO(f,p,size)==(size_t)size)*n=(int)size;
  else SDL_free(p),p=0;
  return SDL_CloseIO(f),p;
}
static struct {
  SDL_Thread *scan,*read;
  char *path;
  u8 *data;
  int n,ticket;
} hf;
static int SDLCALL h_discover(void *p) {
#ifdef PTM_DWRITE
  if(h_dwrite())return 0;
#endif
  h_fontlist();return 0;
}
static int SDLCALL h_fetch(void *p) { hf.data=h_readfile(hf.path,FONT_BYTES,&hf.n);return 0; }
static int h_fonts(int cmd,int row,int tick) {
  if(!cmd)return FO_NATIVE;
  if(cmd==FO_READ) {
    if(hf.read)return 1;
    hf.path=SDL_strdup(font_book.v[row].path),hf.ticket=tick;
    if(hf.path&&(hf.read=SDL_CreateThread(h_fetch,"Typeface",0)))return 1;
    return SDL_free(hf.path),hf.path=0,0;
  }
  return (hf.scan=SDL_CreateThread(h_discover,"Font catalog",0))!=0;
}
static void h_fontpoll(int stop) {
  if(hf.scan&&(stop||SDL_GetThreadState(hf.scan)==SDL_THREAD_COMPLETE)) {
    SDL_WaitThread(hf.scan,0),hf.scan=0;
    if(!stop)app_font_end(1);
  }
  if(hf.read&&(stop||SDL_GetThreadState(hf.read)==SDL_THREAD_COMPLETE)) {
    SDL_WaitThread(hf.read,0),hf.read=0;
    if(!stop)app_font_data(hf.ticket,hf.data,hf.n);
    SDL_free(hf.path),SDL_free(hf.data),hf.path=0,hf.data=0;
    if(fo.waiting&&!stop)fo_select(fo_row(fo.key));
  }
  if(stop)font_clear(&font_scan),font_clear(&font_book);
}
typedef struct { u32 id; int n; char name[160],ext[16],*path; SDL_DialogFileFilter filter; u8 data[]; } Save;
static bool h_post(int code, char *p, u32 arg) {
  SDL_Event e = {.user = {.type = h_evt, .code = code, .data1 = p, .data2 = (void *)(uintptr_t)arg}};
  return SDL_PushEvent(&e);
}
static int h_store(const char *file, const void *p, int n) {
  char *tmp;
  if (SDL_asprintf(&tmp, "%s.%llx.tmp", file, (unsigned long long)SDL_GetTicksNS()) < 0) return 0;
  int ok = SDL_SaveFile(tmp, p, n) && SDL_RenamePath(tmp, file);
  if (!ok) SDL_RemovePath(tmp);
  return SDL_free(tmp), ok;
}
static void SDLCALL on_open(void *u, const char *const *f, int i) {
  (void)i; int m = (int)(uintptr_t)u;
  if (!f) h_post(-1, 0, 0);
  for (; f && *f; f++) { char *p = SDL_strdup(*f); if (p && !h_post(0, p, m)) SDL_free(p);  }
}
static void SDLCALL on_save(void *u, const char *const *f, int i) {
  (void)i; Save *s = u;
  int result=!f?3:!*f?2:h_store(*f,s->data,s->n)?1:3;
  char *path=result==1 && s->id?SDL_strdup(*f):0;
  if(!h_post(result,path,s->id))SDL_free(path);
  SDL_free(s->path),free(s);
}
static int SDLCALL h_write(void *data) {
  Save *s=data;
  const char *target=s->path;
  on_save(s,&target,0);
  return 0;
}
static void h_saved(u32 id,int code,char *path) {
  int i=tb_saved(id,code==1,path);
  if(i) {
    Tab *t=tabs+i-1;
    SDL_PathInfo info;
    m_free(t->path),t->path=0;
    if(path && SDL_GetPathInfo(path,&info) && info.type==SDL_PATHTYPE_FILE)
      t->path=r_dup(path,strlen(path)+1),t->mtime=info.modify_time,t->bytes=info.size;
  }
  SDL_free(path);
}
static void host_open(void) { SDL_ShowOpenFileDialog(on_open, (void *)(uintptr_t)app_mode(0), win, 0, 0, 0, true); }
static void host_save(const char *name, const void *p, int n) {
  Save *s = malloc(sizeof *s + n); if (!s) return tb_saved(i_saving,0,0),toast("Not enough memory to save");
  s->n=n,s->id=i_saving,s->path=0,memcpy(s->data,p,n), snprintf(s->name, sizeof s->name, "%s", name);
  const char *dot = strrchr(name, '.'); snprintf(s->ext, sizeof s->ext, "%s", dot ? dot + 1 : "*"), s->filter = (SDL_DialogFileFilter){s->ext, s->ext};
  h_pending++;
  if(app_location()) {
    Tab *t=tabs+tb_i;
    SDL_PathInfo info;
    if(t->path && t->mtime && SDL_GetPathInfo(t->path,&info) && info.type==SDL_PATHTYPE_FILE &&
       t->mtime==info.modify_time && t->bytes==info.size && (s->path=SDL_strdup(t->path))) {
      SDL_Thread *worker=SDL_CreateThread(h_write,"Save",s);
      if(worker)SDL_DetachThread(worker);else h_write(s);
      return;
    }
  }
  SDL_ShowSaveFileDialog(on_save,s,win,&s->filter,1,s->name);
}
static int h_haswork(const char *dir) {
  static const char *const keys[]={"ui","library","tabs","autosave","faces"};
  FR(i,LEN(keys)) {
    char *p;
    if(SDL_asprintf(&p,"%s%s",dir,keys[i])<0)continue;
    int ok=SDL_GetPathInfo(p,0);SDL_free(p);
    if(ok)return 1;
  }
  return 0;
}
static char *h_profile(void) {
  static const char id[]="click.thunk.paint";
  char *dir=SDL_GetPrefPath(0,id),*old;
  if(!dir || h_haswork(dir))return dir;
  size_t n=strlen(dir);
  if(n>=sizeof id && !memcmp(dir+n-sizeof id,id,sizeof id-1) &&
     SDL_asprintf(&old,"%.*s%s%c",(int)(n-sizeof id),dir,PREVIOUS_NAME,dir[n-1])>=0) {
    if(h_haswork(old))return SDL_free(dir),old;
    SDL_free(old);
  }
  return dir;
}
static char *pref(const char *k) {
  static char *dir,*path;
  if(!dir)dir=h_profile();
  SDL_free(path), path = 0;
  if (dir && SDL_asprintf(&path, "%s%s", dir, k) < 0) path = 0;
  return path;
}
static int h_manifest;
static void host_store(const char *k, const void *p, int n) {
  const char *f=pref(k);
  int ok=f&&(n?h_store(f,p,n):SDL_RemovePath(f)||!SDL_GetPathInfo(f,0));
  if(n&&(!strcmp(k,"autosave")||!strncmp(k,"canvas-",7)))app_stored(tabs[tb_i].m.id,ok);
  if(!strcmp(k,"tabs"))h_manifest=!ok;
  if(!ok)app_notice(1);
}
#ifdef PTM_APPLE
#define Style MacStyle
#include <ImageIO/ImageIO.h>
#undef Style
static int h_codec(const char *ext, Buf *out, const Img *m, int quality) {
  CFStringRef fmt=!strcmp(ext,"heic")?CFSTR("public.heic"):!strcmp(ext,"avif")?CFSTR("public.avif"):!strcmp(ext,"jp2")?CFSTR("public.jpeg-2000"):!strcmp(ext,"jxl")?CFSTR("public.jpeg-xl"):0;
  static CFArrayRef types;
  if (!types) types=CGImageDestinationCopyTypeIdentifiers();
  if (!fmt || !types || !CFArrayContainsValue(types,CFRangeMake(0,CFArrayGetCount(types)),fmt)) return 0;
  if (!out || !m) return 1;
  CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  CGDataProviderRef src=CGDataProviderCreateWithData(0,m->p,(size_t)m->w*m->h*4,0);
  CGImageRef img=space&&src?CGImageCreate(m->w,m->h,8,32,m->w*4,space,kCGImageAlphaLast|kCGBitmapByteOrder32Big,src,0,0,kCGRenderingIntentDefault):0;
  CFMutableDataRef data=CFDataCreateMutable(0,0);
  CGImageDestinationRef dst=data?CGImageDestinationCreateWithData(data,fmt,1,0):0;
  int ok=0;
  if (dst && img) {
    float val=CL(quality,1,!strcmp(ext,"avif")?99:100)*.01f;
    CFNumberRef q=CFNumberCreate(0,kCFNumberFloatType,&val);
    const void *k=kCGImageDestinationLossyCompressionQuality, *v=q;
    CFDictionaryRef opt=q?CFDictionaryCreate(0,&k,&v,1,0,0):0;
    CGImageDestinationAddImage(dst,img,opt);
    if (CGImageDestinationFinalize(dst) && CFDataGetLength(data)<=MEM_MAX)
      put(out,CFDataGetBytePtr(data),CFDataGetLength(data)),ok=out->cap>=0 && out->n;
    if (opt) CFRelease(opt);
    if (q) CFRelease(q);
  }
  if (dst) CFRelease(dst);
  if (data) CFRelease(data);
  if (img) CGImageRelease(img);
  if (src) CGDataProviderRelease(src);
  if (space) CGColorSpaceRelease(space);
  return ok;
}
static int h_prop(CFDictionaryRef d,CFStringRef key) {
  CFTypeRef v=d?CFDictionaryGetValue(d,key):0;int n=0;
  if(v&&CFGetTypeID(v)==CFNumberGetTypeID())CFNumberGetValue(v,kCFNumberIntType,&n);
  return n;
}
static Img h_decode(const u8 *data,int n,int mw,int mh) {
  Img a={0};
  CFDataRef d=CFDataCreateWithBytesNoCopy(0,data,n,kCFAllocatorNull);
  const void *key=kCGImageSourceShouldCache,*val=kCFBooleanFalse;
  CFDictionaryRef opts=CFDictionaryCreate(0,&key,&val,1,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
  CGImageSourceRef src=d?CGImageSourceCreateWithData(d,opts):0;
  int icon=n>=8 && (!memcmp(data,"icns",4) || z_word(data)==65536 || z_word(data)==131072);
  int count=src?(int)MIN(CGImageSourceGetCount(src),icon?1024:1):0,idx=-1,top=0,o=0;
  FR(i,count) {
    CFDictionaryRef info=CGImageSourceCopyPropertiesAtIndex(src,i,opts);
    int w=h_prop(info,kCGImagePropertyPixelWidth),h=h_prop(info,kCGImagePropertyPixelHeight);
    if(z_dim(w,h) && (uint64_t)w*h*12<=io_left() && (!mw || w*h<=mw*mh) && w*h>top)
      top=w*h,idx=i,o=h_prop(info,kCGImagePropertyOrientation);
    if(info)CFRelease(info);
  }
  CGImageRef img=idx>=0?CGImageSourceCreateImageAtIndex(src,idx,opts):0;
  if(img) {
    size_t x=CGImageGetWidth(img),y=CGImageGetHeight(img);
    if(x<=IMG_MAX && y<=IMG_MAX && x*y<=top)a=i2_img(x,y);
    int w=a.w,h=a.h;
    CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef g = a.p && cs ? CGBitmapContextCreate(a.p,w,h,8,4*w,cs,kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big) : 0;
    if (g) { CGContextDrawImage(g, CGRectMake(0,0,w,h), img), CGContextRelease(g); FR(i, w*h) a.p[i] = unpremul(a.p[i]); }
    else m_free(a.p), a.p = 0;
    if (cs) CGColorSpaceRelease(cs);
    CGImageRelease(img);
    if(a.p && o>1 && o<=8) {
      Img b=i2_turn(&a,o);m_free(a.p),a=b;
    }
  }
  if(opts)CFRelease(opts);
  if (src) CFRelease(src);
  if (d) CFRelease(d);
  return a;
}
#elif defined(PTM_WIC)
#define h_decode h_windecode
#else
#include "unixcodec.h"
#if defined(PTM_IMG)
#include <SDL3_image/SDL_image.h>
#endif
static Img h_decode(const u8 *data,int n,int w,int h) {
  Img a=h_unixdecode(data,n,w,h);
#ifdef PTM_IMG
  if(a.p || !io_ok() || !z_dim(w,h))return a;
  SDL_IOStream *f=SDL_IOFromConstMem(data,n);
  SDL_Surface *s=f?IMG_Load_IO(f,true):0;
  if (s) {
    if(z_dim(s->w,s->h) && s->w*s->h<=w*h)a=i2_img(s->w,s->h);
    if (a.p && !SDL_ConvertPixels(s->w,s->h,s->format,s->pixels,s->pitch,SDL_PIXELFORMAT_RGBA32,a.p,4*s->w)) m_free(a.p), a.p = 0;
    SDL_DestroySurface(s);
  }
#endif
  return a;
}
#endif
static void load(const char *f, const char *as, int m) {
  int n;u8 *d=h_readfile(f,m==6?FONT_BYTES:(int)io_input(),&n);
  if (d && n && n <= MEM_MAX) {
    i_mode = m; int ok = app_file(as, d, (int)n);
    if(!ok && m!=6 && *as!=1 && i_ext("png jpg jpeg tif tiff heic heif hif avif avifs jxl jp2 jpf j2k j2c jpc icns ico cur bmp webp gif dng cr2 cr3 raf arw nef rw2 orf",as)) {
      int dim=h_size(d,n,12);
      if(dim<0)toast("Image too large for available memory");
      else {
        if(io_begin(n)) {
          Img a=h_decode(d,n,dim&65535,dim>>16);
          if(a.p)h_place(as,a,m);
        }
        if(!io_end())toast("Not enough memory to open image");
      }
    }
    i_mode=0;
  }
  else if (*as != 1) app_notice(2);
  SDL_free(d);
}
static const void *SDLCALL h_data(void *p, const char *type, size_t *n) { return *n = type ? *(size_t *)p : 0, (size_t *)p + 1; }
static void SDLCALL h_drop(void *p) { free(p); }
static void host_copy(const void *p, int n) {
  static const char *types[] = {"image/png"}; size_t *data = malloc(sizeof *data + n);
  if (data) { *data = n, memcpy(data + 1, p, n); if (!SDL_SetClipboardData(h_data, h_drop, data, types, 1)) free(data); }
}
static void host_paste(void) {
  size_t n = 0; void *d = SDL_GetClipboardData("image/png", &n); app_paste(d, n <= MEM_MAX ? (int)n : 0), SDL_free(d);
}
static void host_set_text(const char *s) { if (!SDL_SetClipboardText(s)) app_notice(3); }
static void host_get_text(void) {
  char *s = SDL_GetClipboardText(); if (!s) return app_notice(3);
  app_string(s);
  SDL_free(s);
}
static int mods(void) { SDL_Keymod m = SDL_GetModState(); return (!!(m & SDL_KMOD_SHIFT)) | !!(m & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) << 1 | !!(m & SDL_KMOD_ALT) << 2; }
static int key(SDL_Keycode k) {
  static const SDL_Keycode t[] = {SDLK_LEFT, SDLK_RIGHT, SDLK_UP, SDLK_DOWN, SDLK_HOME, SDLK_END, SDLK_PAGEUP, SDLK_PAGEDOWN};
  FR(i, LEN(t)) if (t[i] == k) return K_LEFT + i;
  return k >= SDLK_F1 && k <= SDLK_F12 ? K_F1 + (int)(k - SDLK_F1) : k == SDLK_KP_ENTER ? K_ENTER : k < 128 ? (int)k : 0;
}
static struct {
  SDL_FingerID id[3];
  SDL_TouchID touch;
  V v[3],anchor[3];
  int n,peak,drag,mouse,force;
  float pressure;
  Uint64 start,last,precise;
  SDL_MouseID wheel;
} h;
static struct {
  SDL_PenID id;
  Uint64 stamp;
  unsigned seen;
  int down,contact,eraser,mods,btn,measured;
  SDL_PenInputFlags state;
  float x,y,a[SDL_PEN_AXIS_COUNT];
} hp;
static void h_flushpen(void) {
  if(!hp.seen)return;
  hp.seen=0;
  int down=hp.contact;
  hp.contact=0;
  if(h.mouse || (!down && h.n))return;
  if(h.n)app_sample(3,0,0,0,0,0,0,0),h.n=0;
  if(down) {
    int erase=hp.eraser || (hp.state&SDL_PEN_INPUT_ERASER_TIP);
#ifdef _WIN32
    erase|=!!(hp.state&SDL_PEN_INPUT_BUTTON_2);
#endif
    hp.btn=erase?5:hp.state&SDL_PEN_INPUT_BUTTON_1?2:0,hp.down=1;
  }
  h.last=hp.stamp;
  app_device(hp.id);
  float r=hp.a[SDL_PEN_AXIS_ROTATION];
  app_pen(hp.a[SDL_PEN_AXIS_XTILT],hp.a[SDL_PEN_AXIS_YTILT],r<0?r+360:r);
  app_sample(!down,hp.x,hp.y,hp.measured?hp.a[SDL_PEN_AXIS_PRESSURE]:ui.dlg==DLG_PEN?0:1,hp.btn,hp.mods,DEV_PEN,hp.stamp*1e-6);
}
static void h_stylus(const SDL_Event *e,float k,int m) {
  SDL_PenID id=e->pproximity.which;
  Uint64 stamp=e->common.timestamp;
  int type=e->type;
  if(type==SDL_EVENT_PEN_PROXIMITY_IN || type==SDL_EVENT_PEN_PROXIMITY_OUT || type==SDL_EVENT_PEN_UP || id!=hp.id) {
    h_flushpen();
    if(hp.down && id!=hp.id)return;
    if(type==SDL_EVENT_PEN_PROXIMITY_OUT || type==SDL_EVENT_PEN_UP) {
      if(id!=hp.id)return;
      if(hp.down) {
        int up=type==SDL_EVENT_PEN_UP && isfinite(e->ptouch.x+e->ptouch.y);
        h.last=stamp;
        app_sample(2,up?e->ptouch.x*k:hp.x,up?e->ptouch.y*k:hp.y,0,hp.btn,m,DEV_PEN,stamp*1e-6);
        hp.down=hp.btn=hp.eraser=0,hp.a[SDL_PEN_AXIS_PRESSURE]=0;
      }
      if(type==SDL_EVENT_PEN_PROXIMITY_OUT)hp=(__typeof__(hp)){0},app_pen(0,0,0);
      return;
    }
    if(id!=hp.id)hp=(__typeof__(hp)){.id=id};
    if(type==SDL_EVENT_PEN_PROXIMITY_IN)return;
  }
  int motion=type==SDL_EVENT_PEN_MOTION,contact=type==SDL_EVENT_PEN_DOWN;
  int axis=type==SDL_EVENT_PEN_AXIS?(int)e->paxis.axis:-1;
  if(type==SDL_EVENT_PEN_AXIS && ((unsigned)axis>SDL_PEN_AXIS_ROTATION || axis==SDL_PEN_AXIS_DISTANCE || !isfinite(e->paxis.value)))return;
  unsigned bit=motion?1:contact?2:axis>=0?4u<<axis:0;
  float x=e->pmotion.x*k,y=e->pmotion.y*k;
  if(!isfinite(x+y))return;
  if(hp.seen && (stamp-hp.stamp>100000 || (hp.seen&bit) || (!hp.contact && (x!=hp.x||y!=hp.y))))h_flushpen();
  if(!hp.seen || motion)hp.x=x,hp.y=y;
  hp.state=e->pmotion.pen_state;
  if(axis>=0) {
    hp.a[axis]=e->paxis.value;
    if(axis==SDL_PEN_AXIS_PRESSURE && e->paxis.value>0)hp.measured=1;
  }
  if(contact)hp.contact=!hp.down,hp.eraser=e->ptouch.eraser;
  if(!hp.seen)hp.stamp=stamp,hp.mods=m;
  hp.seen|=bit;
}
static void h_finger(SDL_TouchFingerEvent e,int mods) {
  if(hp.down || h.mouse || e.touchID==SDL_MOUSE_TOUCHID || e.touchID==SDL_PEN_TOUCHID || (h.n && h.touch!=e.touchID))return;
  int i=0;while(i<h.n && h.id[i]!=e.fingerID)i++;
  V v={e.x*ui.w,e.y*ui.h};
  Uint64 t=e.timestamp;
  float p=e.pressure>0?e.pressure:1;
  if(e.type==SDL_EVENT_FINGER_DOWN) {
    if(i!=h.n || i>=3 || (A.finger!=1 && h.last && t<h.last+400000000))return;
    if(!i && SDL_GetTouchDeviceType(e.touchID)>SDL_TOUCH_DEVICE_DIRECT)return;
    h.id[i]=e.fingerID,h.v[i]=h.anchor[i]=v,h.n++;
    if(!i) {
      h.touch=e.touchID,h.start=t,h.peak=h.drag=0;
      app_pen(0,0,0),app_sample(0,v.x,v.y,p,0,mods,DEV_TOUCH,t*1e-6);
    } else if(i==1) {
      h.anchor[0]=h.v[0],app_turn();
      if(h.peak==1)app_sample(3,0,0,0,0,0,0,0);
    }
    h.peak=MAX(h.peak,h.n);
  } else if(i<h.n) {
    h.v[i]=v;
    if(!h.drag && f_dist(h.anchor[i],v)>=8*ui.ds)h.drag=1;
    if(e.type!=SDL_EVENT_FINGER_MOTION) {
      int up=e.type==SDL_EVENT_FINGER_UP;
      h.id[i]=h.id[--h.n],h.v[i]=h.v[h.n],h.anchor[i]=h.anchor[h.n];
      if(h.n==2)h.anchor[0]=h.v[0],h.anchor[1]=h.v[1];
      if(!up)h.drag=1;
      if(h.peak==1)app_sample(up?2:3,v.x,v.y,p,0,mods,DEV_TOUCH,t*1e-6);
      else if(!h.n && !h.drag && t-h.start<350000000)app_key(h.peak==3?'y':'z',MOD_CTRL,1);
    } else if(h.peak==1)app_sample(1,v.x,v.y,p,0,mods,DEV_TOUCH,t*1e-6);
    else if(h.n==2 && h.drag) {
      V a=f_add(h.anchor[1],h.anchor[0],-1),b=f_add(h.v[1],h.v[0],-1);
      V c=f_lv(h.anchor[0],h.anchor[1],.5f),d=f_lv(h.v[0],h.v[1],.5f);
      float len=hypotf(a.x,a.y),now=hypotf(b.x,b.y);
      int apart=MIN(len,now)>=4*ui.ds;
      app_nav(0,d.x,d.y,d.x-c.x,d.y-c.y,apart?now/len:1,apart?atan2f(a.x*b.y-a.y*b.x,a.x*b.x+a.y*b.y):0);
      h.anchor[0]=h.v[0],h.anchor[1]=h.v[1];
    }
  }
}
static void h_mouseup(float x,float y,int m,double ms) {
  app_sample(2,x,y,1,h.mouse-1,m,h.force,ms);
  h.mouse=h.force=0,SDL_CaptureMouse(false);
}
static int h_input(const SDL_Event *e,float k,int m) {
  if(e->type>=SDL_EVENT_PEN_PROXIMITY_IN && e->type<=SDL_EVENT_PEN_AXIS)return h_stylus(e,k,m),1;
  if(hp.seen)h_flushpen();
  Uint64 t=e->common.timestamp;
  double ms=t*1e-6;
  if(e->type==h_evt+1) {
    int change=e->wheel.which==2;
    if(change?h.mouse==SDL_BUTTON_LEFT:!h.mouse) {
      h.pressure=e->wheel.x,h.force=e->wheel.which?DEV_FORCE:0;
      if(change)app_sample(1,ui.x,ui.y,h.pressure,0,m,h.force,ms);
    }
    return 1;
  }
  if(e->type==h_evt+2)return app_wheel(e->wheel.mouse_x*k,e->wheel.mouse_y*k,e->wheel.x*k,e->wheel.y*k,m|MOD_PRECISE),1;
  if(e->type==h_evt+3) {
    if(e->wheel.which)app_turn();
    return app_nav(1,e->wheel.mouse_x*k,e->wheel.mouse_y*k,0,0,e->wheel.x,e->wheel.y),1;
  }
  switch(e->type) {
  case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP: {
    int b=e->button.button;
    if(h.n || hp.down || e->button.which==SDL_TOUCH_MOUSEID || e->button.which==SDL_PEN_MOUSEID || b<1 || b>3)break;
    float x=e->button.x*k,y=e->button.y*k;
    if(e->button.down && !h.mouse) {
      if(b!=SDL_BUTTON_LEFT)h.force=0;
      h.mouse=b,SDL_CaptureMouse(true),app_pen(0,0,0);
      app_sample(0,x,y,h.force?h.pressure:1,b-1,m,h.force,ms);
    } else if(!e->button.down && h.mouse==b)h_mouseup(x,y,m,ms);
    break;
  }
  case SDL_EVENT_MOUSE_MOTION:
    if(!h.n && !hp.down && e->motion.which!=SDL_TOUCH_MOUSEID && e->motion.which!=SDL_PEN_MOUSEID) {
      if(h.mouse && !(e->motion.state&SDL_BUTTON_MASK(h.mouse)))h_mouseup(ui.x,ui.y,m,ms);
      int force=h.mouse?h.force:0;
      app_sample(1,e->motion.x*k,e->motion.y*k,force?h.pressure:1,0,m,force,ms);
    }
    break;
  case SDL_EVENT_MOUSE_WHEEL: {
    float x=e->wheel.x,y=e->wheel.y;
    if(!x && !y)break;
    if(x || truncf(y)!=y || (h.precise && h.wheel==e->wheel.which && t-h.precise<180000000)) {
      h.precise=t,h.wheel=e->wheel.which,m|=MOD_PRECISE;
    }
    app_wheel(e->wheel.mouse_x*k,e->wheel.mouse_y*k,x*40*ui.ds,-y*40*ui.ds,m);
    break;
  }
#if SDL_VERSION_ATLEAST(3,4,0)
  case SDL_EVENT_PINCH_UPDATE:
    if(!h.n && e->pinch.scale>0 && isfinite(e->pinch.scale)) {
      float x,y;SDL_GetMouseState(&x,&y);app_pad(x*k,y*k,e->pinch.scale,0);
    }
    break;
#endif
  case SDL_EVENT_FINGER_DOWN: case SDL_EVENT_FINGER_MOTION: case SDL_EVENT_FINGER_UP: case SDL_EVENT_FINGER_CANCELED:
    h_finger(e->tfinger,m);break;
  case SDL_EVENT_WINDOW_FOCUS_LOST:
    h=(__typeof__(h)){0},hp=(__typeof__(hp)){0},SDL_CaptureMouse(false),app_key(0,0,0),app_pen(0,0,0);break;
  default:return 0;
  }
  return 1;
}

static bool upload(SDL_Texture *t, const Frame *f, R r) {
  return SDL_UpdateTexture(t, &(SDL_Rect){r.x0, r.y0, r.x1 - r.x0, r.y1 - r.y0}, f->p + (size_t)r.y0 * f->w + r.x0, f->w * 4);
}
static void h_title(void) { const char *s = app_title(); if (s) SDL_SetWindowTitle(win, s); }
static int h_quit(void) {
  app_suspend();
  if(!app_unsaved()||(!h_manifest&&!app_pending()))return 1;
  const SDL_MessageBoxButtonData buttons[]={{0,1,"Quit anyway"},{SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT|SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT,0,"Keep open"}};
  SDL_MessageBoxData m={SDL_MESSAGEBOX_WARNING,win,"Paint","Recovery failed. Save your work before quitting.",2,buttons,0};
  int id=0;
  if(SDL_ShowMessageBox(&m,&id)&&id==1)return 1;
  FR(i,tb_n)if(i!=tb_i&&tab_dirty(i)&&tabs[i].stored!=tabs[i].d.rev){tab_select(i);break;}
  return toast("Save the project to keep your work"),0;
}
int main(int argc, char **argv) {
  SDL_SetAppMetadata("Paint", PAINT_VERSION, "click.thunk.paint");
  SDL_SetHint(SDL_HINT_PEN_MOUSE_EVENTS, "0"), SDL_SetHint(SDL_HINT_PEN_TOUCH_EVENTS, "0"), SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0"), SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
  SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1"), SDL_SetHint(SDL_HINT_MAC_SCROLL_MOMENTUM, "1");
  if (!SDL_Init(SDL_INIT_VIDEO)) return SDL_Log("%s", SDL_GetError()), 1;
  h_evt = SDL_RegisterEvents(4);
  SDL_Renderer *ren = 0;
  if (!SDL_CreateWindowAndRenderer("Paint", 1280, 800, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY, &win, &ren)) return SDL_Log("%s", SDL_GetError()), SDL_Quit(), 1;
  Surf icon = sg_icon(128,1);
  if (icon.p) {
    FR(i,128*128) icon.p[i]=unpremul(icon.p[i]);
    SDL_Surface *s = SDL_CreateSurfaceFrom(128,128,SDL_PIXELFORMAT_RGBA32,icon.p,128*4);
    if (s) SDL_SetWindowIcon(win,s),SDL_DestroySurface(s);
    m_free(icon.p);
  }
  SDL_Texture *tex=0,*pane=0;u32 token=0;R lastbox={0};
  SDL_Cursor *cur[8]; SDL_Event e; int w, ht, run = 1, shown = 0, typing = 0, repaint = 1;
  float density=SDL_GetWindowPixelDensity(win);
#if defined(PTM_APPLE) && defined(__OBJC__)
  host_codec = h_codec;
  @autoreleasepool { h_trackpad(); }
#elif defined(PTM_WIC)
  host_codec=h_wincodec,host_alpha=h_winalpha;
#else
  host_codec=h_unixcodec;
#endif
  static const SDL_SystemCursor sc[] = {SDL_SYSTEM_CURSOR_DEFAULT, SDL_SYSTEM_CURSOR_POINTER, SDL_SYSTEM_CURSOR_CROSSHAIR, SDL_SYSTEM_CURSOR_DEFAULT, SDL_SYSTEM_CURSOR_TEXT, SDL_SYSTEM_CURSOR_MOVE, SDL_SYSTEM_CURSOR_EW_RESIZE, SDL_SYSTEM_CURSOR_NS_RESIZE};
  FR(i, LEN(cur)) cur[i] = SDL_CreateSystemCursor(sc[i]);
  io.limit=(size_t)CL(SDL_GetSystemRAM()/3,512,3072)*MIB,font_host=h_fonts;
  SDL_SetRenderVSync(ren,1),SDL_GetWindowSizeInPixels(win,&w,&ht);
  app_theme(SDL_GetSystemTheme()==SDL_SYSTEM_THEME_DARK);
  if(!app_boot(w,ht,SDL_GetWindowDisplayScale(win),0))return SDL_Log("Not enough memory to start Paint"),SDL_Quit(),1;
#if defined(PTM_APPLE) && defined(__OBJC__) || defined(PTM_FT) || defined(PTM_DWRITE)
  shaper=(__typeof__(shaper)){h_faceopen,h_faceclose,h_faceline};
#endif
  fo_scan(FO_LOCAL),load(pref("faces"), "\1faces",0),load(pref("ui"), "\1ui", 0), load(pref("library"), "\1library", 0), load(pref("tabs"), "\1tabs", 0);
  for(int i=0;;i++){const char *key=app_recover(i);if(!key)break;load(pref(key),"\1autosave",0);}
  for (int i = 1; i < argc; i++) load(argv[i],argv[i],1);
  while (run || h_pending) {
    while (SDL_PollEvent(&e)) {
      int m=mods();
      if(h_input(&e,density,m))continue;
      if (e.type == h_evt) {
        int code = e.user.code; u32 arg = (u32)(uintptr_t)e.user.data2;
        if (!code) load(e.user.data1, e.user.data1, (int)arg), SDL_free(e.user.data1);
        else if (code < 0) toast("Could not open the file picker");
        else {
          h_pending--;
          h_saved(arg,code,e.user.data1);
          if (code == 1) toast("Saved");
          else if (code == 3) run = 1, toast("Save failed. Choose another file or location");
        }
        continue;
      }
      switch (e.type) {
      case SDL_EVENT_QUIT: case SDL_EVENT_WINDOW_CLOSE_REQUESTED: run = 0; break;
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
        density=SDL_GetWindowPixelDensity(win);
        SDL_GetWindowSizeInPixels(win, &w, &ht); if (w && ht) app_resize(w, ht, SDL_GetWindowDisplayScale(win)); break;
      case SDL_EVENT_SYSTEM_THEME_CHANGED: app_theme(SDL_GetSystemTheme()==SDL_SYSTEM_THEME_DARK);break;
      case SDL_EVENT_RENDER_DEVICE_RESET: case SDL_EVENT_RENDER_TARGETS_RESET: SDL_DestroyTexture(tex),SDL_DestroyTexture(pane),tex=pane=0,repaint=u_accel=1; break;
      case SDL_EVENT_WINDOW_EXPOSED: case SDL_EVENT_WINDOW_RESTORED: repaint = 1; break;
      case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP: {
        int a = key(e.key.key);
        if (a == 'v' && (m & MOD_CTRL) && e.key.down && app_typing()) {
          host_get_text();
        } else if (a) app_key(a, m, e.key.down);
      } break;
      case SDL_EVENT_TEXT_INPUT: if(!(m&MOD_CTRL)) app_string(e.text.text); break;
      case SDL_EVENT_WILL_ENTER_BACKGROUND: app_flush(); break;
      case SDL_EVENT_DROP_FILE: if (e.drop.data) load(e.drop.data, e.drop.data, 0); break;
      }
    }
    h_flushpen();
    if(!run&&!h_pending) {
      if(h_quit())break;
      run=1;
    }
    if(hf.scan||hf.read)h_fontpoll(0);
    Frame *r = app_frame((double)SDL_GetTicksNS() / 1e6);
    h_title();
    if (r->text != typing) { if ((typing = r->text)) SDL_StartTextInput(win); else SDL_StopTextInput(win); }
    if (r->cursor != shown) SDL_SetCursor(cur[shown = r->cursor]), r->cursor == CUR_NONE ? SDL_HideCursor() : SDL_ShowCursor();
    if (!tex || tex->w != r->w || tex->h != r->h) {
      SDL_DestroyTexture(tex), tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, r->w, r->h);
      if (!tex) { SDL_Log("%s", SDL_GetError()); break; }
      SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_NONE), SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST), r->d = (R){0, 0, r->w, r->h}, r->nd = 0;
    }
    if(r->plane && (!pane || token!=r->token)) {
      int width=r->win.x1-r->win.x0,height=r->win.y1-r->win.y0;
      SDL_DestroyTexture(pane),pane=SDL_CreateTexture(ren,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,width,height);
      if(!pane || !SDL_SetTextureBlendMode(pane,SDL_BLENDMODE_BLEND) || !SDL_UpdateTexture(pane,0,r->plane,width*4)) {
        SDL_DestroyTexture(pane),pane=0,u_accel=0,u_dropwindow();
      } else token=r->token;
      repaint=1;
    } else if(!r->plane && pane)SDL_DestroyTexture(pane),pane=0,repaint=1;
    if(pane && memcmp(&r->win,&lastbox,sizeof lastbox))lastbox=r->win,repaint=1;
    if (!empty(r->d) || repaint) {
      if (r->nd > 1) { FR(i, r->nd) upload(tex, r, r->rects[i]); } else if (!empty(r->d)) upload(tex, r, r->d);
      SDL_RenderTexture(ren,tex,0,0);
      if(pane)SDL_RenderTexture(ren,pane,0,&(SDL_FRect){r->win.x0,r->win.y0,r->win.x1-r->win.x0,r->win.y1-r->win.y0});
      SDL_RenderPresent(ren),repaint=0;
    } else SDL_WaitEventTimeout(0, hf.read || ui.grab || A.play || j_new.b.p || ui.wake ? 5 : 80);
  }
  if(run)app_suspend();
  h_fontpoll(1),fo_drop();
  for(int i=T_FACES;i<font_count;i++)if(t_fonts[i].host)shaper.close(t_fonts[i].host);
#if defined(PTM_APPLE) && defined(__OBJC__)
  if (h_monitor) [NSEvent removeMonitor:h_monitor];
#endif
  SDL_DestroyTexture(pane),SDL_DestroyTexture(tex),SDL_DestroyRenderer(ren),SDL_DestroyWindow(win);
  FR(i, LEN(cur)) SDL_DestroyCursor(cur[i]);
  return SDL_Quit(), 0;
}
#endif
