const version='2761146739'
const base=self.registration.scope,prefix='Paint '+base+' ',key=prefix+version
const files=['index.html','paint.webmanifest','paint-48.png','paint-192.png','paint-512.png'].map(t=>new URL(t,base).href)
self.oninstall=e=>e.waitUntil((async()=>{
  const c=await caches.open(key)
  await c.addAll(files.map(url=>new Request(url,{cache:'reload'})))
  await self.skipWaiting()
})())
self.onactivate=e=>e.waitUntil((async()=>{
  for(const k of await caches.keys())if(k.startsWith(prefix)&&k!=key)await caches.delete(k)
  await self.clients.claim()
})())
self.onfetch=e=>{
  if(e.request.method!='GET')return
  const u=new URL(e.request.url);u.search='';u.hash=''
  const k=u.href==base?files[0]:u.href
  if(files.includes(k))e.respondWith(caches.open(key).then(c=>c.match(k)).then(r=>r||fetch(e.request)))
}
