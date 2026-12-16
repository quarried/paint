static int site_file(Zip *z,const char *name,const void *p,int n) {
#ifdef PTM_ICONS
  FILE *f=fopen(name,"wb");
  if(!f)return 0;
  int ok=fwrite(p,1,n,f)==(size_t)n;
  return !fclose(f) && ok;
#else
  zip_add(z,name,p,n,!strstr(name,"html"));
  return z->b.cap>=0 && z->dir.cap>=0;
#endif
}
static int site_build(Zip *z,const char *page,int n) {
  static const char manifest[]="{\"id\":\"./\",\"name\":\"PaintTM\",\"short_name\":\"PaintTM\",\"start_url\":\"./index.html\",\"scope\":\"./\",\"display\":\"standalone\",\"background_color\":\"#c8def2\",\"theme_color\":\"#c8def2\",\"lang\":\"en\",\"categories\":[\"graphics\",\"productivity\"],\"icons\":[{\"src\":\"paint-192.png\",\"type\":\"image/png\",\"sizes\":\"192x192\",\"purpose\":\"any maskable\"},{\"src\":\"paint-512.png\",\"type\":\"image/png\",\"sizes\":\"512x512\",\"purpose\":\"any maskable\"}]}\n";
  static const char worker[]=
    "const base=self.registration.scope,prefix='PaintTM '+base+' ',key=prefix+version\n"
    "const files=['index.html','paint.webmanifest','paint-48.png','paint-192.png','paint-512.png'].map(t=>new URL(t,base).href)\n"
    "self.oninstall=e=>e.waitUntil((async()=>{\n"
    "  const c=await caches.open(key)\n"
    "  await c.addAll(files.map(url=>new Request(url,{cache:'reload'})))\n"
    "  await self.skipWaiting()\n"
    "})())\n"
    "self.onactivate=e=>e.waitUntil((async()=>{\n"
    "  for(const k of await caches.keys())if(k.startsWith(prefix)&&k!=key)await caches.delete(k)\n"
    "  await self.clients.claim()\n"
    "})())\n"
    "self.onfetch=e=>{\n"
    "  if(e.request.method!='GET')return\n"
    "  const u=new URL(e.request.url);u.search='';u.hash=''\n"
    "  const k=u.href==base?files[0]:u.href\n"
    "  if(files.includes(k))e.respondWith(caches.open(key).then(c=>c.match(k)).then(r=>r||fetch(e.request)))\n"
    "}\n";
  const char *p=n>0?strstr(page,"</title>"):0;
  if(!p)return 0;
  int cut=p+8-page;
  Buf b={0};
  put(&b,page,cut);
  putfmt(&b,"<link rel=icon href=paint-48.png><link rel=apple-touch-icon href=paint-192.png><link rel=manifest href=paint.webmanifest>"
    "<script>if(isSecureContext&&location.protocol!='file:'&&'serviceWorker' in navigator)navigator.serviceWorker.register('paint-sw.js',{updateViaCache:'none'}).catch(e=>console.warn(e))</script>");
  put(&b,page+cut,n-cut);
  u32 ver=b.cap>=0?crc(b.p,b.n):0;
  int ok=b.cap>=0 && site_file(z,"index.html",b.p,b.n) && site_file(z,"paint.webmanifest",manifest,sizeof manifest-1);
  b.n=0,putfmt(&b,"const version='%u'\n",ver),put(&b,worker,sizeof worker-1);
  ok=ok && b.cap>=0 && site_file(z,"paint-sw.js",b.p,b.n);
  int size[]={48,192,512};
  for(int i=0;ok&&i<3;i++) {
    int n=size[i];Surf a=sg_icon(n,!i);
    if(!a.p){ok=0;break;}
    FR(j,n*n)a.p[j]=unpremul(a.p[j]);
    b.n=0,png_write(&b,&(Img){a.p,n,n}),free(a.p);
    char path[32];snprintf(path,sizeof path,"paint-%d.png",n);
    ok=b.cap>=0 && b.n && site_file(z,path,b.p,b.n);
  }
  return free(b.p),ok;
}
#ifdef PTM_ICONS
int main(int argc,char **argv) {
  if(argc==2) {
    int mac=i_ext("icns",argv[1]),win=i_ext("ico",argv[1]);
    int n=mac?1024:win?256:512;
    Surf a=sg_icon(n,1); if(!a.p)return 1;
    FR(i,n*n)a.p[i]=unpremul(a.p[i]);
    Img m={a.p,n,n};Buf b={0};
    if(mac||win)i2_icon(&b,&m,mac?2:0);else png_write(&b,&m);
    int ok=b.cap>=0 && b.n && site_file(0,argv[1],b.p,b.n);
    return free(b.p),free(a.p),!ok;
  }
  Buf page={0};char block[16384];int n;
  while((n=fread(block,1,sizeof block,stdin)))put(&page,block,n);
  put8(&page,0);
  int ok=!ferror(stdin) && page.cap>=0 && site_build(0,(char *)page.p,page.n-1);
  return free(page.p),!ok;
}
#else
HOST(host_package) void host_package(const void *,int);
API(app_site) int app_site(const char *page,int n) {
  Zip z={0};
  int ok=site_build(&z,page,n);
  zip_end(&z);
  if(ok && z.b.cap>=0)host_package(z.b.p,z.b.n);
  return free(z.b.p),ok && z.b.cap>=0;
}
#endif
