#if 0
set -e
cd "$(dirname "$0")"
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
flags="-O3 -fno-math-errno -ffp-contract=off -fno-strict-aliasing -Wall -Wno-unused-function"
native() {
  pkg-config --exists sdl3 || { echo 'Desktop builds need SDL3 development files and pkg-config' >&2; exit 1; }
  extra=; exe=paint
  case $(uname -s) in
    Darwin) lang="-x objective-c -fblocks"; extra="-framework AppKit -DPTM_APPLE -framework ImageIO -framework CoreFoundation -framework CoreGraphics" ;;
    MSYS*|MINGW*|CYGWIN*) exe=paint.exe; extra="-Wl,--subsystem,windows" ;;
    *) if pkg-config --exists sdl3-image; then extra="-DPTM_IMG $(pkg-config --cflags --libs sdl3-image)"; fi ;;
  esac
  $cc $flags $CFLAGS $lang paint.c -o "$t/$exe" $(pkg-config --cflags --libs sdl3) $extra -lm $LDFLAGS
  mv "$t/$exe" "$exe"
  echo "built ./$exe ($(( $(wc -c < "$exe") / 1024 )) KiB)"
}
hostcc=${HOSTCC:-cc}
cc=$CC
test -n "$cc" || cc=cc
case "$1" in
  native) native; exit ;;
  run) native; shift; "./$exe" "$@"; exit ;;
  test) "$hostcc" $flags -O1 $CFLAGS test.c -o "$t/check" -lm $LDFLAGS; "$t/check"; exit ;;
  web|pwa) ;;
  ''|all) if pkg-config --exists sdl3; then native; elif test "$1" = all; then native; else echo 'skipping desktop build (needs SDL3 and pkg-config)'; fi ;;
  *) echo 'sh paint.c [native | web | pwa | all | test | run [file...]]'; exit ;;
esac
command -v zig >/dev/null || { echo "Web builds need the Zig C compiler" >&2; exit 1; }
zig cc -target wasm32-wasi -mexec-model=reactor $flags -msimd128 -s -Wl,--export=malloc,--export=free -Wl,-z,stack-size=1048576 -o "$t/w" paint.c
gzip -9nc "$t/w" > "$t/g"
{ cat <<'HTML'
<!doctype html><html lang=en><meta charset=utf-8><title>PaintTM</title>
<meta name=viewport content="width=device-width,initial-scale=1,maximum-scale=1,interactive-widget=resizes-content">
<meta name=theme-color content="#c8def2"><meta name=mobile-web-app-capable content=yes>
<link rel=icon href="data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'><defs><linearGradient id='a' x2='0' y2='1'><stop stop-color='%237cdaff'/><stop offset='1' stop-color='%230e59b0'/></linearGradient></defs><rect width='32' height='32' rx='7' fill='url(%23a)'/><path d='M3 14a13 9 0 0 1 26 0z' fill='%23fff' opacity='.35'/><path fill='%23fff' d='M10 19 24 5q4-2 2 2L15 22zm4 5q-3 5-10 2 3-1 3-4t7 2'/></svg>">
<style>html,body{margin:0;height:100%;overflow:hidden;background:#c8def2;overscroll-behavior:none;font:14px system-ui}canvas{position:fixed;inset:0;width:100%;height:100%;touch-action:none;outline:0;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none}#k{position:fixed;top:0;left:0;width:1px;height:1px;opacity:0;border:0;font-size:16px;pointer-events:none}</style>
<canvas id=c aria-label="PaintTM drawing canvas. F1 for shortcuts."></canvas><input id=k aria-label="Text input" autocapitalize=off autocomplete=off autocorrect=off spellcheck=false tabindex=-1><input id=f type=file multiple hidden>
<script type=module id=boot>
const $ = id => document.getElementById(id), c = $('c'), kb = $('k'), file = $('f'), g = c.getContext('2d',{alpha:false,willReadFrequently:true})
const enc = new TextEncoder, dec = new TextDecoder, pts = new Map, cur = ['default','grab','crosshair','none','text','move','ew-resize','ns-resize']
let E, dpr, scale, focus, id, gest, fingers, tapped, penAt = -1e9, pix, base, last, buffer, raf, ready, titleAt=0
const mem = () => E.memory.buffer
const str = p => { const m = new Uint8Array(mem()); return dec.decode(m.subarray(p,m.indexOf(0,p))) }
const put = b => { const p = E.malloc(b.length + 1); if (!p) throw Error('Out of memory'); const m = new Uint8Array(mem()); m.set(b,p); m[p+b.length] = 0; return p }
const blob = (p,n,type) => new Blob([new Uint8Array(mem(),p,n)],{type})
const db = new Promise(resolve => {
  const q = indexedDB.open('PaintTM',1)
  q.onupgradeneeded = () => q.result.createObjectStore('f')
  q.onsuccess = () => resolve(q.result)
  q.onerror = q.onblocked = () => resolve()
}).catch(()=>{})
const pending=new Map, failed=new Set
let saving=0
const done=(k,b,ok)=>{
  if(b&&(k=='autosave'||k.startsWith('canvas-')))E.app_stored(k=='autosave'?0:+k.slice(7),ok)
  if(ok)failed.delete(k)
  else if(!failed.has(k))failed.add(k),E.app_notice(1)
}
const commit=async entries=>{
  saving++
  try {
    const d=await db
    await new Promise((resolve,reject)=>{
      const t=d.transaction('f','readwrite'), s=t.objectStore('f')
      t.oncomplete=resolve
      t.onabort=()=>reject(t.error)
      try{for(const [k,b] of entries)b?s.put(b,k):s.delete(k)}catch(e){t.abort();reject(e)}
    })
    for(const [k,b] of entries)done(k,b,1)
  }catch{
    for(const [k,b] of entries)done(k,b,0)
  }finally{saving--}
}
const store=(k,p,l)=>{
  let b
  try{b=l?mem().slice(p,p+l):null}catch{return done(k,1,0)}
  if(k=='library'||k=='ui')return void commit([[k,b]])
  if(!pending.size)queueMicrotask(()=>{const a=[...pending];pending.clear();commit(a)})
  pending.set(k,b)
}
const read = async k => {
  const d = await db
  if (!d) return
  return new Promise((resolve,reject) => {
    const t = d.transaction('f'), q = t.objectStore('f').get(k)
    t.oncomplete = () => resolve(q.result)
    t.onabort = () => reject(t.error)
  }).catch(()=>E.app_notice(1))
}
const give = (name,b,mode) => {
  let p=0,s=0
  try { s=put(enc.encode(name));p=put(b); E.app_mode(mode);return E.app_file(s,p,b.length) }
  finally { E.free(s); E.free(p) }
}
const load = async (f,m) => {
  try {
    if (f.size>1<<30) throw Error()
    if (give(f.name,new Uint8Array(await f.arrayBuffer()),m)) return true
    if (m==6||/\.ptm$/i.test(f.name)||(!f.type.startsWith('image/')&&!/\.(avif|heic|heif|jxl)$/i.test(f.name))||!self.createImageBitmap) return false
    const i=await createImageBitmap(f)
    try {
      if (i.width>16384 || i.height>16384 || i.width*i.height>1<<27) throw Error()
      const o=document.createElement('canvas'); o.width=i.width; o.height=i.height
      o.getContext('2d').drawImage(i,0,0)
      let p=0,s=0
      try {
        p=put(o.getContext('2d').getImageData(0,0,o.width,o.height).data);s=put(enc.encode(f.name))
        E.app_mode(m); E.app_rgba(s,p,o.width,o.height); return true
      } finally { E.free(s); E.free(p); o.width=o.height=1 }
    } finally { i.close() }
  } catch { E.app_notice(2) }
}
const files = async (a,m) => { for(const f of a) await load(f,m) }
const paste = async f => {
  if (!f) return E.app_paste(0,0)
  let p=0
  try { if(f.size>1<<30)throw Error();p=put(new Uint8Array(await f.arrayBuffer()));E.app_paste(p,f.size) }
  catch { E.app_notice(2) } finally { E.free(p) }
}
const download=(name,data)=>{
  const a=document.createElement('a')
  a.download=name; a.href=URL.createObjectURL(data)
  try { a.click() } finally { setTimeout(()=>URL.revokeObjectURL(a.href),30000) }
}
const shell = new Blob(['<!doctype html><html lang=en><head>',...Array.from(document.head.querySelectorAll('meta,title,style,link[rel=icon][href^="data:"]'),e=>e.outerHTML),
  '</head><body>',...['c','k','f','boot','w'].map(id=>$(id).outerHTML),'</body></html>'],{type:'text/html'})
const env = {
  host_set_text: p=>{try{navigator.clipboard.writeText(str(p)).catch(()=>E.app_notice(3))}catch{E.app_notice(3)}},
  host_get_text: async()=>{try{const v=await navigator.clipboard.readText();if(E.app_typing())type(v)}catch{E.app_notice(3)}},
  host_open: () => { file.mode=E.app_mode(0); file.accept=file.mode==6?'.ttf,.ttc,.otf,.otc,.woff':''; file.click() },
  host_offline: () => download('PaintTM.html',shell),
  host_save: (n,p,l) => {
    const name=str(n)
    download(name,blob(p,l,({png:'image/png',jpg:'image/jpeg',gif:'image/gif',svg:'image/svg+xml',pdf:'application/pdf',html:'text/html'})[name.split('.').pop()]||'application/octet-stream'))
    E.app_saved()
  },
  host_store: (k,p,l) => store(str(k),p,l),
  host_copy: (p,n) => { try { navigator.clipboard.write([new ClipboardItem({'image/png':blob(p,n,'image/png')})]).catch(()=>{}) } catch {} },
  host_paste: async () => {
    try { for(const item of await navigator.clipboard.read()) if(item.types.includes('image/png')) return paste(await item.getType('image/png')) } catch {}
    paste()
  }
}
try {
  const src=$('w').textContent
  $('w').remove()
  let b
  if(Uint8Array.fromBase64)b=Uint8Array.fromBase64(src)
  else { const t=atob(src); b=new Uint8Array(t.length);for(let i=0;i<t.length;i++)b[i]=t.charCodeAt(i) }
  const res = new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream('gzip')),{headers:{'Content-Type':'application/wasm'}})
  const imports={env,wasi_snapshot_preview1:new Proxy({}, {get:()=>()=>0})}
  E = (await (WebAssembly.instantiateStreaming ? WebAssembly.instantiateStreaming(res,imports) : WebAssembly.instantiate(await res.arrayBuffer(),imports))).instance.exports
  E._initialize?.()
} catch(e) { document.body.textContent='PaintTM requires WebAssembly SIMD and gzip support. Try a recent browser.'; throw e }
const size = () => {
  dpr=devicePixelRatio||1
  const w=Math.max(c.clientWidth,1), h=Math.max(c.clientHeight,1)
  scale=Math.min(dpr,Math.sqrt(16777216/(w*h)),16384/w,16384/h)
  const W=Math.max(1,Math.round(w*scale)), H=Math.max(1,Math.round(h*scale))
  if (W==c.width && H==c.height && c.ratio==scale) return
  c.width=W; c.height=H; c.ratio=scale
  if(ready) E.app_resize(W,H,scale)
}
size()
E.app_boot(c.width,c.height,scale,matchMedia('(pointer:coarse)').matches)
E.app_apple(+/Mac|iPhone|iPad|iPod/.test(navigator.platform))
const recover=async(k,name=k)=>{
  const b=await read(k)
  if(b?.byteLength)try{give('\x01'+name,new Uint8Array(b),0)}catch{E.app_notice(2)}
}
for (const k of ['ui','library','tabs'])await recover(k)
for (let i=0,p;p=E.app_recover(i);i++)await recover(str(p),'autosave')
ready=1
new ResizeObserver(size).observe(c)
onresize=size
const mods=e=>e.shiftKey|(e.ctrlKey||e.metaKey)<<1|e.altKey<<2
let force=0, forceClick=0, pressure=1, lastPoint
const forceValue=v=>{
  const lo=MouseEvent.WEBKIT_FORCE_AT_MOUSE_DOWN||1,hi=MouseEvent.WEBKIT_FORCE_AT_FORCE_MOUSE_DOWN||2
  return Math.max(.005,Math.min(1,(v-lo)/Math.max(.1,hi-lo)))
}
c.addEventListener('webkitmouseforcewillbegin',e=>{e.preventDefault();forceClick=1;force=0})
c.addEventListener('webkitmouseforcechanged',e=>{
  if(!forceClick||!e.webkitForce)return
  force=forceValue(e.webkitForce)
  if(id!=null&&lastPoint?.pointerType=='mouse')ptr(1,lastPoint)
})
const ptr=(k,e)=>{
  const pen=e.pointerType=='pen', touch=e.pointerType=='touch'
  if (pen) {
    penAt=e.timeStamp
    if(!k)E.app_device(e.persistentDeviceId||0)
  }
  if(k==0||pen) E.app_pen(pen&&e.tiltX||0,pen&&e.tiltY||0,pen&&e.twist||0)
  if(k<2){
    pressure=pen?e.pressure:!touch&&forceClick?force||(e.webkitForce?forceValue(e.webkitForce):.08):e.pressure>0&&e.pressure!=.5?e.pressure:1
    lastPoint=e
  }
  E.app_sample(k,e.clientX*scale,e.clientY*scale,pressure,e.button==5||e.buttons&32?5:Math.max(e.button,0),mods(e),pen?1:touch?2:forceClick?32:0,e.timeStamp)
  if(k>=2)forceClick=force=0,lastPoint=null
}
const pair=()=>{
  const [a,b]=pts.values()
  return {x:(a.clientX+b.clientX)*.5*scale,y:(a.clientY+b.clientY)*.5*scale,d:Math.hypot(a.clientX-b.clientX,a.clientY-b.clientY)||1,r:Math.atan2(b.clientY-a.clientY,b.clientX-a.clientX)}
}
const typing = yes => {
  if (yes) kb.inputMode=E.app_decimal()?"decimal":"text"
  if (yes && document.activeElement!=kb) kb.focus({preventScroll:true})
  if (!yes && document.activeElement==kb) kb.blur()
  focus=yes
}
const cancel=()=>{ if(id!=null) E.app_sample(3,0,0,1,0,0,0,0);id=gest=lastPoint=null;forceClick=force=0;pts.clear() }
c.onpointerdown=e=>{
  if(e.pointerType!='mouse'||!MouseEvent.WEBKIT_FORCE_AT_MOUSE_DOWN)e.preventDefault()
  if(e.pointerType=='touch'){
    if(id!=null&&!pts.has(id)||E.app_finger()!=1&&e.timeStamp-penAt<400)return
    pts.set(e.pointerId,e)
    if(pts.size==1)tapped=e.timeStamp,fingers=0
    fingers=Math.max(fingers,pts.size)
    if(pts.size==2) { E.app_turn();E.app_sample(3,0,0,1,0,0,0,0); id=null; gest={...pair(),moved:0} }
    c.setPointerCapture(e.pointerId)
    if(pts.size>1||gest)return
  } else {
    if(pts.size)cancel()
    c.setPointerCapture(e.pointerId)
  }
  id=e.pointerId;ptr(0,e);typing(E.app_typing())
}
c.onpointermove=e=>{
  if(pts.has(e.pointerId))pts.set(e.pointerId,e)
  else if(e.pointerType=='touch')return
  if(gest){
    if(pts.size<2)return
    const n=pair(), t=Math.atan2(Math.sin(n.r-gest.r),Math.cos(n.r-gest.r))
    n.moved=gest.moved+Math.hypot(n.x-gest.x,n.y-gest.y)/scale+Math.abs(n.d-gest.d)+Math.abs(t)*n.d*.5
    if(n.moved>8)E.app_nav(0,n.x,n.y,n.x-gest.x,n.y-gest.y,n.d/gest.d,t)
    gest=n
  } else if(e.pointerId==id) {
    if(!e.buttons&&e.pointerType=='mouse'){ptr(2,lastPoint||e);id=null;return}
    const l=e.getCoalescedEvents?.()
    if(l?.length)for(const v of l)ptr(1,v)
    if(!l?.length||lastPoint.clientX!=e.clientX||lastPoint.clientY!=e.clientY||lastPoint.pressure!=e.pressure)ptr(1,e)
  } else if(id==null)ptr(1,e)
}
c.onpointerup=c.onpointercancel=c.onlostpointercapture=e=>{
  const mine=pts.delete(e.pointerId), up=e.type=='pointerup'
  if(gest&&mine){
    if(!up)gest.moved=9
    if(pts.size){ if(pts.size==2)gest={...pair(),moved:gest.moved};return }
    if(up&&gest.moved<=8&&e.timeStamp-tapped<350)E.app_key(fingers>2?121:122,2,1)
    gest=null
  } else if(e.pointerId==id) {
    if(e.type=='lostpointercapture'&&lastPoint)ptr(2,lastPoint)
    else ptr(up?2:3,e)
    id=null;if(up)typing(E.app_typing())
  }
}
for(const t of ['touchstart','touchmove'])c.addEventListener(t,e=>e.preventDefault(),{passive:false})
c.oncontextmenu=e=>e.preventDefault()
let pad
for(const name of ['gesturestart','gesturechange','gestureend'])c.addEventListener(name,e=>{
  e.preventDefault()
  if(pts.size||name=='gestureend'){pad=null;return}
  const z=e.scale||1,r=e.rotation||0
  if(!pad||name=='gesturestart')E.app_turn()
  if(pad&&name=='gesturechange')E.app_nav(1,e.clientX*scale,e.clientY*scale,0,0,z/pad.z,(r-pad.r)*Math.PI/180)
  pad={z,r}
},{passive:false})
c.addEventListener('wheel',e=>{
  e.preventDefault()
  if(pad||gest)return
  const k=(e.deltaMode==2?c.clientHeight:e.deltaMode?24:1)*scale
  const precise=!e.deltaMode&&(e.deltaX||Math.abs(e.deltaY)<40||e.deltaY%1)
  E.app_wheel(e.clientX*scale,e.clientY*scale,e.deltaX*k,e.deltaY*k,mods(e)|(precise?8:0))
},{passive:false})
const keys={Backspace:8,Tab:9,Enter:13,Escape:27,Delete:127,ArrowLeft:256,ArrowRight:257,ArrowUp:258,ArrowDown:259,Home:260,End:261,PageUp:262,PageDown:263}
const type=s=>{
  if(!s)return
  if(s.length==1)return E.app_text(s.charCodeAt(0))
  const p=put(enc.encode(s.slice(0,8193)))
  try{E.app_string(p)}finally{E.free(p)}
}
const key=d=>e=>{
  if(e.isComposing||e.key=='Unidentified')return
  const m=mods(e), alt=e.getModifierState('AltGraph'), text=E.app_typing()&&!(m&2)
  const physical=!alt&&!text&&(m&7)&&({Comma:44,Period:46,BracketLeft:91,BracketRight:93}[e.code]||(/^(Key|Digit)/.test(e.code)&&e.code.slice(-1).toLowerCase().charCodeAt()))
  if(!physical&&(alt||e.key.codePointAt(0)>=128)&&[...e.key].length==1){if(d&&(!(m&2)||alt))type(e.key);e.preventDefault();return}
  const k=keys[e.key]||physical||(/^F\d+$/.test(e.key)?263 + +e.key.slice(1):e.key.length==1?e.key.toLowerCase().charCodeAt():0)
  if(!k||k==275||m==2&&(k==114||k==118))return
  E.app_key(k,m,d)
  if(d&&e.key.length==1&&!(m&2))type(e.key)
  e.preventDefault()
}
onkeydown=key(1);onkeyup=key(0)
onblur=()=>{E.app_key(0,0,0);id=gest=pad=lastPoint=null;forceClick=force=0;pts.clear()}
kb.onbeforeinput=e=>{
  if(e.isComposing||!e.cancelable)return
  const k=({deleteContentBackward:8,deleteContentForward:127,insertLineBreak:13,insertParagraph:13})[e.inputType]
  if(k)e.preventDefault(),E.app_key(k,0,1)
}
kb.oninput=e=>{
  if(e.isComposing)return
  if(e.inputType=='deleteContentBackward')E.app_key(8,0,1)
  else type(kb.value||e.data)
  kb.value=''
}
kb.oncompositionend=()=>queueMicrotask(()=>{if(kb.value)type(kb.value),kb.value=''})
document.onpaste=e=>{
  e.preventDefault()
  if(E.app_typing()){type(e.clipboardData.getData('text/plain'));return}
  const f=e.clipboardData.files[0]
  if(f&&E.app_pixels())paste(f)
  else E.app_key(118,2,1)
}
file.onchange=e=>{const l=[...file.files];file.value='';files(l,file.mode)}
ondragover=e=>e.preventDefault();ondrop=e=>{e.preventDefault();files([...e.dataTransfer.files],0)}
const tick=t=>{
  if(devicePixelRatio!=dpr)size()
  const f=E.app_frame(t),m=mem(),[p,w,h,x,y,X,Y,k,txt,n,rect]=new Int32Array(m,f,11)
  if(x<X&&y<Y&&w==c.width&&h==c.height){
    if(!pix||base!=p||buffer!=m||pix.width!=w||pix.height!=h) { pix=new ImageData(new Uint8ClampedArray(m,p,w*h*4),w,h);base=p;buffer=m }
    if(n>1&&(X-x)*(Y-y)>16384){
      const a=new Int32Array(m,rect,n*4)
      for(let i=0;i<a.length;i+=4)g.putImageData(pix,0,0,a[i],a[i+1],a[i+2]-a[i],a[i+3]-a[i+1])
    }else g.putImageData(pix,0,0,x,y,X-x,Y-y)
  }
  if(last!=k)c.style.cursor=cur[last=k]
  if(focus!=txt)typing(txt)
  if(t>=titleAt){titleAt=t+250;const p=E.app_title();if(p)document.title=str(p)}
  raf=requestAnimationFrame(tick)
}
document.onvisibilitychange=()=>{cancelAnimationFrame(raf);if(document.hidden){E.app_key(0,0,0);E.app_flush()}else raf=requestAnimationFrame(tick)}
onpagehide=()=>{cancel();E.app_suspend()}
onbeforeunload=e=>{
  if(E.app_unsaved()&&(pending.size||saving||failed.size||E.app_pending())){
    E.app_flush()
    e.preventDefault();e.returnValue=true
  }
}
tick(performance.now())
if(isSecureContext && location.protocol!='file:' && !document.querySelector('link[rel=manifest]')){
  (self.requestIdleCallback||setTimeout)(()=>{
    const link=(rel,href)=>{const e=document.createElement('link'); e.rel=rel;e.href=href;document.head.appendChild(e)}
    const icons=[192,512].map(n=>{
      const i=document.createElement('canvas'), p=E.app_icon(n)
      i.width=i.height=n
      if(p)i.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(mem(),p,n*n*4),n,n),0,0)
      E.free(p)
      return {src:i.toDataURL(),sizes:n+'x'+n,type:'image/png',purpose:'any maskable'}
    })
    const start_url=location.origin+location.pathname
    link('apple-touch-icon',icons[0].src)
    link('manifest','data:application/manifest+json,'+encodeURIComponent(JSON.stringify({id:start_url,start_url,scope:new URL('.',location).href,name:'PaintTM',short_name:'PaintTM',icons,display:'standalone',background_color:'#c8def2',theme_color:'#c8def2'})))
  })
}
</script>
HTML
printf '<script type=wasm id=w>'; base64 < "$t/g" | tr -d '\n'; echo '</script>'; } > "$t/index.html"
mv "$t/index.html" index.html
echo "built index.html ($(( $(wc -c < index.html) / 1024 )) KiB)"
if [ "$1" = pwa ] || [ "$1" = all ]; then
  LC_ALL=C "$hostcc" -DPTM_ICONS -Os -fno-strict-aliasing paint.c -o "$t/icons" -lm
  (cd "$t" && ./icons)
  cat > "$t/paint.webmanifest" <<'MANIFEST'
{"id":"./","name":"PaintTM","short_name":"PaintTM","start_url":"./index.html","scope":"./","display":"standalone","background_color":"#c8def2","theme_color":"#c8def2","lang":"en","categories":["graphics","productivity"],"icons":[{"src":"paint-192.png","type":"image/png","sizes":"192x192","purpose":"any maskable"},{"src":"paint-512.png","type":"image/png","sizes":"512x512","purpose":"any maskable"}]}
MANIFEST
  sed '/^<link rel=icon /c\
<link rel=icon href=paint-48.png><link rel=apple-touch-icon href=paint-192.png><link rel=manifest href=paint.webmanifest>' index.html > "$t/index.html"
  cat >> "$t/index.html" <<'OFFLINE'
<script>if(isSecureContext&&location.protocol!='file:'&&'serviceWorker' in navigator)navigator.serviceWorker.register('paint-sw.js',{updateViaCache:'none'}).catch(e=>console.warn(e))</script>
OFFLINE
  ver=$(cat "$t/index.html" "$t/paint.webmanifest" "$t"/paint-*.png | cksum | cut -d' ' -f1)
  {
    echo "const version='$ver'"
    cat <<'WORKER'
const base=self.registration.scope,prefix='PaintTM '+base+' ',key=prefix+version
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
WORKER
  } > "$t/paint-sw.js"
  mkdir -p pwa
  mv "$t/index.html" "$t/paint.webmanifest" "$t"/paint-*.png "$t/paint-sw.js" pwa/
  echo "built pwa/ for static hosting"
fi
exit
#endif

#include "core.h"
#include "codec.h"
#include "raster.h"
#include "flash.h"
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
  m.e -= r.x0, m.f -= r.y0, r_draw(c,m,1,&s,r_cb.fx,r_cb.nfx);
  FR(i, s.w * s.h) s.p[i] = unpremul(s.p[i]);
  Buf b = {0}; png_write(&b, &(Img){s.p, s.w, s.h}), free(s.p);
  if (b.n && b.cap >= 0) clip_crc = crc(b.p, b.n), host_copy(b.p, b.n);
  free(b.p);
}
API(app_paste) void app_paste(const u8 *p, int n) {
  if (!p || n <= 0 || n > MEM_MAX || (r_cb.c && crc(p, n) == clip_crc)) return r_paste();
  i_mode = 2, app_file("Clipboard.png", p, n), i_mode = 0;
}
API(app_rgba) void app_rgba(const char *name, const u32 *p, int w, int h) {
  if (!z_dim(w, h) || !p) return;
  Img m = {r_dup(p, (size_t)w * h * 4), w, h};
  if (img_place(name, &m)) {
    if (i_opened) i_stem(A.file, sizeof A.file, name), r_saved = D.rev, u_zoom(0);
    toast(name);
  }
  i_mode = 0;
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
    A.raw=CL(p,0.f,1.f);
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
#ifdef __wasm__
HOST(host_offline) void host_offline(void);
API(app_icon) u32 *app_icon(int n) {
  if (n!=192 && n!=512) return 0;
  Surf a=sg_icon(n,0);
  if (a.p) FR(i,n*n) a.p[i]=unpremul(a.p[i]);
  return a.p;
}
#endif
API(app_boot) void app_boot(int w, int h, float k, int touch) {
#ifdef __wasm__
  offline_copy = host_offline;
#endif
  copy_text = host_set_text, paste_text = host_get_text, r_request = host_paste, r_clipboard = send_clip, ui.touch = touch, app_init(w, h, k); if (touch) A.devices|=DEV_TOUCH; }
API(app_mode) int app_mode(int m) { int v = i_mode; return i_mode = m, v; }
API(app_unsaved) int app_unsaved(void) { FR(i,tb_n)if(tab_dirty(i))return 1;return 0; }
API(app_pending) int app_pending(void) {
  FR(i,tb_n)if(tab_dirty(i)&&(i==tb_i?D.rev!=j_saved:tabs[i].stored!=tabs[i].d.rev))return 1;
  return 0;
}
API(app_saved) void app_saved(void) { tb_saved(i_saving,1); toast("Download requested"); }
API(app_title) const char *app_title(void) {
  static char title[128], last[96]; static int mod = -1; int diff = doc_modified();
  const char *s=tab_name(tab_index());
  if (mod == diff && !strcmp(last,s)) return 0;
  mod = diff, snprintf(last,sizeof last,"%s",s);
  snprintf(title, sizeof title, "%s%s - PaintTM", last, diff ? " *" : ""); return title;
}
API(app_pixels) int app_pixels(void) { return LY.kind != L_VECTOR; }
API(app_typing) int app_typing(void) { return ui.bind || ui.edit || u_typing(); }
API(app_notice) void app_notice(int error) { toast(error == 1 ? "Local storage unavailable. Save a project to keep your work" : error == 3 ? "Clipboard unavailable. Try the keyboard shortcut" : "Could not read this file"); }
API(app_flush) void app_flush(void) {
  u_flush(); if (l_due) lib_save();
  if (r_op.k || F.down) return;
  tb_autosave(),tb_list();
}

API(app_suspend) void app_suspend(void) { if(ui.dlg==DLG_FILT)u_close(0); app_key(0,0,0), ras_commit(), f_finish(), app_flush(); }

#if defined(PTM_ICONS) || defined(PTM_TEST)
static void host_open(void) {}
static void host_store(const char *k,const void *p,int n) {}
static void host_copy(const void *p,int n) {}
static void host_paste(void) {}
static void host_set_text(const char *s) {}
static void host_get_text(void) {}
#ifdef PTM_ICONS
static void host_save(const char *k,const void *p,int n) {}
int main(void) {
  int size[]={48,192,512};
  FR(i,LEN(size)) {
    int n=size[i]; Surf a=sg_icon(n,i==0); if (!a.p) return 1;
    FR(j,n*n) a.p[j]=unpremul(a.p[j]);
    Buf b={0}; png_write(&b,&(Img){a.p,n,n}); free(a.p);
    char path[32]; snprintf(path,sizeof path,"paint-%d.png",n); FILE *f=fopen(path,"wb");
    if (!f || b.cap<0 || !b.n || fwrite(b.p,1,b.n,f)!=(size_t)b.n || fclose(f)) return 1;
    free(b.p);
  }
}
#endif
#elif !defined(__wasm__)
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
        e.type = h_evt+1, e.wheel.which = !!(n.associatedEventsMask & NSEventMaskPressure), e.wheel.x = e.wheel.which ? .08f : 1;
        SDL_PushEvent(&e); return n;
      case NSEventTypePressure:
        if (n.stage <= 0) return n;
        e.type = h_evt+1, e.wheel.which = 2, e.wheel.x = n.stage>1 ? 1 : MAX(.02f,n.pressure); break;
      case NSEventTypeScrollWheel:
        if (!n.hasPreciseScrollingDeltas) return n;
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

typedef struct { u32 rev; int n; char name[160], ext[16]; SDL_DialogFileFilter filter; u8 data[]; } Save;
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
  h_post(!f ? 3 : !*f ? 2 : h_store(*f, s->data, s->n) ? 1 : 3, 0, s->rev), free(s);
}
static void host_open(void) { SDL_ShowOpenFileDialog(on_open, (void *)(uintptr_t)app_mode(0), win, 0, 0, 0, true); }
static void host_save(const char *name, const void *p, int n) {
  Save *s = malloc(sizeof *s + n); if (!s) return tb_saved(i_saving,0),toast("Not enough memory to save");
  s->n = n, s->rev = i_saving, memcpy(s->data, p, n), snprintf(s->name, sizeof s->name, "%s", name);
  const char *dot = strrchr(name, '.'); snprintf(s->ext, sizeof s->ext, "%s", dot ? dot + 1 : "*"), s->filter = (SDL_DialogFileFilter){s->ext, s->ext};
  h_pending++, SDL_ShowSaveFileDialog(on_save, s, win, &s->filter, 1, s->name);
}
static char *pref(const char *k) {
  static char *dir, *path;
  if (!dir) dir = SDL_GetPrefPath(0, "PaintTM");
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
static Img h_decode(const u8 *data, int n) {
  Img a = {0};
  CFDataRef d = CFDataCreateWithBytesNoCopy(0, data, n, kCFAllocatorNull);
  CGImageSourceRef src = d ? CGImageSourceCreateWithData(d, 0) : 0;
  CGImageRef img = src ? CGImageSourceCreateImageAtIndex(src, 0, 0) : 0;
  if (img) {
    int w = CGImageGetWidth(img), h = CGImageGetHeight(img); a = i2_img(w,h);
    CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef g = a.p && cs ? CGBitmapContextCreate(a.p,w,h,8,4*w,cs,kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big) : 0;
    if (g) { CGContextDrawImage(g, CGRectMake(0,0,w,h), img), CGContextRelease(g); FR(i, w*h) a.p[i] = unpremul(a.p[i]); }
    else free(a.p), a.p = 0;
    if (cs) CGColorSpaceRelease(cs);
    CGImageRelease(img);
  }
  if (src) CFRelease(src);
  if (d) CFRelease(d);
  return a;
}
#elif defined(PTM_IMG)
#include <SDL3_image/SDL_image.h>
static Img h_decode(const u8 *data, int n) {
  Img a = {0}; SDL_Surface *s = IMG_Load_IO(SDL_IOFromConstMem(data, n), true);
  if (s) {
    a = i2_img(s->w,s->h);
    if (a.p && !SDL_ConvertPixels(s->w,s->h,s->format,s->pixels,s->pitch,SDL_PIXELFORMAT_RGBA32,a.p,4*s->w)) free(a.p), a.p = 0;
    SDL_DestroySurface(s);
  }
  return a;
}
#endif
static void load(const char *f, const char *as, int m) {
  SDL_PathInfo st; size_t n = 0; u8 *d = f && SDL_GetPathInfo(f, &st) && st.type == SDL_PATHTYPE_FILE && st.size <= MEM_MAX ? SDL_LoadFile(f, &n) : 0;
  if (d && n && n <= MEM_MAX) {
    i_mode = m; int ok = app_file(as, d, (int)n);
#if defined(PTM_APPLE) || defined(PTM_IMG)
    if (!ok && m != 6 && *as != 1 && i_ext("png jpg jpeg tif tiff heic heif avif jxl jp2 jpf icns webp gif",as)) {
      Img a = h_decode(d,n); if (a.p) {
        const char *b = as + strlen(as); while (b > as && b[-1] != '/' && b[-1] != '\\') b--;
        i_mode = m;
        if (img_place(b, &a)) { if (i_opened) i_stem(A.file,sizeof A.file,b), r_saved = D.rev, u_zoom(0); toast(b); }
      }
    }
#endif
    (void)ok; i_mode = 0;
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
static struct { SDL_FingerID id[3]; V v[3]; int n, peak, pen; float moved; Uint64 start, last; } h;
static void h_finger(SDL_TouchFingerEvent e) {
  int i = 0; while (i < h.n && h.id[i] != e.fingerID) i++;
  V v = {e.x * ui.w, e.y * ui.h};
  if (e.type == SDL_EVENT_FINGER_DOWN) {
    if (i != h.n || i >= 3 || h.pen || (A.finger!=1 && h.last && SDL_GetTicks() - h.last < 400)) return;
    h.id[i] = e.fingerID, h.v[i] = v;
    if (!h.n++) h.start = SDL_GetTicks(), h.peak = 0, h.moved = 0, app_pen(0, 0, 0), app_sample(0, v.x, v.y, 1, 0,0,DEV_TOUCH,e.timestamp*1e-6);
    else if (i == 1) app_turn(), app_sample(3,0,0,0,0,0,0,0);
    h.peak = MAX(h.peak, h.n);
  } else if (i < h.n) {
    if (e.type != SDL_EVENT_FINGER_MOTION) {
      int up = e.type == SDL_EVENT_FINGER_UP;
      h.id[i] = h.id[--h.n], h.v[i] = h.v[h.n]; if (!up) h.moved = 1e4f;
      if (h.peak == 1) app_sample(up?2:3,v.x,v.y,1,0,0,DEV_TOUCH,e.timestamp*1e-6);
      else if (!h.n && h.moved < 8 * ui.k && SDL_GetTicks() - h.start < 350) app_key(h.peak == 3 ? 'y' : 'z', 2, 1);
    } else {
      V a = h.v[i]; h.v[i] = v;
      if (h.peak == 1) app_sample(1,v.x,v.y,1,0,0,DEV_TOUCH,e.timestamp*1e-6);
      else if (h.n == 2) {
        V q = h.v[!i]; h.moved += f_dist(a, v);
        if (h.moved >= 8 * ui.k) app_nav(0,(v.x + q.x) / 2, (v.y + q.y) / 2, (v.x - a.x) / 2, (v.y - a.y) / 2, MAX(1, f_dist(v, q)) / MAX(1, f_dist(a, q)), remainderf(atan2f(v.y - q.y, v.x - q.x) - atan2f(a.y - q.y, a.x - q.x), 6.2831853f));
      }
    }
  }
}
static bool upload(SDL_Texture *t, const Frame *f, R r) {
  return SDL_UpdateTexture(t, &(SDL_Rect){r.x0, r.y0, r.x1 - r.x0, r.y1 - r.y0}, f->p + (size_t)r.y0 * f->w + r.x0, f->w * 4);
}
static void h_title(void) { const char *s = app_title(); if (s) SDL_SetWindowTitle(win, s); }
static int h_quit(void) {
  app_suspend();
  if(!app_unsaved()||(!h_manifest&&!app_pending()))return 1;
  const SDL_MessageBoxButtonData buttons[]={{0,1,"Quit anyway"},{SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT|SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT,0,"Keep open"}};
  SDL_MessageBoxData m={SDL_MESSAGEBOX_WARNING,win,"PaintTM","Recovery failed. Save your work before quitting.",2,buttons,0};
  int id=0;
  if(SDL_ShowMessageBox(&m,&id)&&id==1)return 1;
  FR(i,tb_n)if(i!=tb_i&&tab_dirty(i)&&tabs[i].stored!=tabs[i].d.rev){tab_select(i);break;}
  return toast("Save the project to keep your work"),0;
}
int main(int argc, char **argv) {
  SDL_SetAppMetadata("PaintTM", "1.0", "org.painttm.PaintTM");
  SDL_SetHint(SDL_HINT_PEN_MOUSE_EVENTS, "0"), SDL_SetHint(SDL_HINT_PEN_TOUCH_EVENTS, "0"), SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0"), SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
  SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1"), SDL_SetHint(SDL_HINT_MAC_SCROLL_MOMENTUM, "1");
  if (!SDL_Init(SDL_INIT_VIDEO)) return SDL_Log("%s", SDL_GetError()), 1;
  h_evt = SDL_RegisterEvents(4);
  SDL_Renderer *ren = 0;
  if (!SDL_CreateWindowAndRenderer("PaintTM", 1280, 800, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY, &win, &ren)) return SDL_Log("%s", SDL_GetError()), SDL_Quit(), 1;
  Surf icon = sg_icon(128,1);
  if (icon.p) {
    FR(i,128*128) icon.p[i]=unpremul(icon.p[i]);
    SDL_Surface *s = SDL_CreateSurfaceFrom(128,128,SDL_PIXELFORMAT_RGBA32,icon.p,128*4);
    if (s) SDL_SetWindowIcon(win,s),SDL_DestroySurface(s);
    free(icon.p);
  }
  SDL_Texture *tex = 0; SDL_Cursor *cur[8]; SDL_Event e; int w, ht, run = 1, shown = 0, typing = 0, repaint = 1;
  int force=0, mouse=0;
  float ax[SDL_PEN_AXIS_COUNT] = {0}, pressure = 1;
#if defined(PTM_APPLE) && defined(__OBJC__)
  host_codec = h_codec;
  @autoreleasepool { h_trackpad(); }
#endif
  static const SDL_SystemCursor sc[] = {SDL_SYSTEM_CURSOR_DEFAULT, SDL_SYSTEM_CURSOR_POINTER, SDL_SYSTEM_CURSOR_CROSSHAIR, SDL_SYSTEM_CURSOR_DEFAULT, SDL_SYSTEM_CURSOR_TEXT, SDL_SYSTEM_CURSOR_MOVE, SDL_SYSTEM_CURSOR_EW_RESIZE, SDL_SYSTEM_CURSOR_NS_RESIZE};
  FR(i, LEN(cur)) cur[i] = SDL_CreateSystemCursor(sc[i]);
  SDL_SetRenderVSync(ren, 1), SDL_GetWindowSizeInPixels(win, &w, &ht), app_boot(w, ht, SDL_GetWindowDisplayScale(win), 0);
  load(pref("ui"), "\1ui", 0), load(pref("library"), "\1library", 0), load(pref("tabs"), "\1tabs", 0);
  for(int i=0;;i++){const char *key=app_recover(i);if(!key)break;load(pref(key),"\1autosave",0);}
  for (int i = 1; i < argc; i++) load(argv[i],argv[i],1);
  while (run || h_pending) {
    while (SDL_PollEvent(&e)) {
      if (e.type == h_evt) {
        int code = e.user.code; u32 arg = (u32)(uintptr_t)e.user.data2;
        if (!code) load(e.user.data1, e.user.data1, (int)arg), SDL_free(e.user.data1);
        else if (code < 0) toast("Could not open the file picker");
        else {
          h_pending--;
          tb_saved(arg,code==1);
          if (code == 1) toast("Saved");
          else if (code == 3) run = 1, toast("Save failed. Choose another file or location");
        }
        continue;
      }
      float k = SDL_GetWindowPixelDensity(win); int m = mods();
      double ms=e.common.timestamp*1e-6;
      if (e.type == h_evt+1) {
        pressure=e.wheel.x,force=e.wheel.which?DEV_FORCE:0;
        if (mouse && e.wheel.which==2) app_sample(1,ui.x,ui.y,pressure,0,m,force,ms);
        continue;
      }
      if (e.type == h_evt+2) { app_wheel(e.wheel.mouse_x*k,e.wheel.mouse_y*k,e.wheel.x*k,e.wheel.y*k,m|MOD_PRECISE); continue; }
      if (e.type == h_evt+3) { if (e.wheel.which) app_turn(); app_nav(1,e.wheel.mouse_x*k,e.wheel.mouse_y*k,0,0,e.wheel.x,e.wheel.y); continue; }
      switch (e.type) {
      case SDL_EVENT_QUIT: case SDL_EVENT_WINDOW_CLOSE_REQUESTED: run = 0; break;
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
        SDL_GetWindowSizeInPixels(win, &w, &ht); if (w && ht) app_resize(w, ht, SDL_GetWindowDisplayScale(win)); break;
      case SDL_EVENT_RENDER_DEVICE_RESET: case SDL_EVENT_RENDER_TARGETS_RESET: SDL_DestroyTexture(tex), tex = 0, repaint = 1; break;
      case SDL_EVENT_WINDOW_EXPOSED: case SDL_EVENT_WINDOW_RESTORED: repaint = 1; break;
      case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_MOUSE_BUTTON_UP:
        if (e.button.which != SDL_TOUCH_MOUSEID && e.button.which != SDL_PEN_MOUSEID && !h.n && !h.pen)
          mouse=e.button.down,SDL_CaptureMouse(mouse),app_pen(0,0,0),app_sample(!mouse*2,e.button.x*k,e.button.y*k,pressure,e.button.button-1,m,force,ms);
        if (!e.button.down) pressure = 1,force=0;
        break;
      case SDL_EVENT_MOUSE_MOTION: if (e.motion.which != SDL_TOUCH_MOUSEID && e.motion.which != SDL_PEN_MOUSEID && !h.n && !h.pen) app_sample(1,e.motion.x*k,e.motion.y*k,pressure,0,m,force,ms); break;
      case SDL_EVENT_MOUSE_WHEEL: {
        float x = e.wheel.x, y = e.wheel.y;
        app_wheel(e.wheel.mouse_x*k,e.wheel.mouse_y*k,x*40*k,-y*40*k,m | (truncf(x)!=x || truncf(y)!=y ? MOD_PRECISE : 0)); break;
      }
#if SDL_VERSION_ATLEAST(3,4,0)
      case SDL_EVENT_PINCH_UPDATE:
        if (!h.n) { float x,y; SDL_GetMouseState(&x,&y); app_pad(x*k,y*k,e.pinch.scale,0); } break;
#endif
      case SDL_EVENT_PEN_PROXIMITY_IN:
        app_device(e.pproximity.which),memset(ax,0,sizeof ax);
        break;
      case SDL_EVENT_PEN_PROXIMITY_OUT:
        if(h.pen)app_sample(2,ui.x,ui.y,0,0,m,DEV_PEN,ms);
        h.pen=0,memset(ax,0,sizeof ax),app_pen(0,0,0);
        break;
      case SDL_EVENT_PEN_AXIS:
        if ((unsigned)e.paxis.axis<SDL_PEN_AXIS_COUNT) {
          ax[e.paxis.axis]=e.paxis.value;
          app_pen(ax[SDL_PEN_AXIS_XTILT],ax[SDL_PEN_AXIS_YTILT],ax[SDL_PEN_AXIS_ROTATION]);
          if (h.pen && e.paxis.axis==SDL_PEN_AXIS_PRESSURE && e.paxis.value>0) app_sample(1,e.paxis.x*k,e.paxis.y*k,e.paxis.value,0,m,DEV_PEN,ms);
        }
        break;
      case SDL_EVENT_PEN_DOWN: case SDL_EVENT_PEN_UP:
        if (h.n) app_sample(3,0,0,0,0,0,0,0), h.n = 0;
        h.pen = e.ptouch.down, h.last = SDL_GetTicks(), app_sample(!h.pen * 2, e.ptouch.x * k, e.ptouch.y * k, ax[SDL_PEN_AXIS_PRESSURE], e.ptouch.eraser ? 5 : e.ptouch.pen_state & SDL_PEN_INPUT_BUTTON_1 ? 2 : 0,m,DEV_PEN,ms); break;
      case SDL_EVENT_PEN_MOTION: if (!h.n) h.last = SDL_GetTicks(), app_sample(1,e.pmotion.x*k,e.pmotion.y*k,ax[SDL_PEN_AXIS_PRESSURE],0,m,DEV_PEN,ms); break;
      case SDL_EVENT_FINGER_DOWN: case SDL_EVENT_FINGER_MOTION: case SDL_EVENT_FINGER_UP: case SDL_EVENT_FINGER_CANCELED: if (!h.pen) h_finger(e.tfinger); break;
      case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP: {
        int a = key(e.key.key);
        if (a == 'v' && (m & MOD_CTRL) && e.key.down && app_typing()) {
          host_get_text();
        } else if (a) app_key(a, m, e.key.down);
      } break;
      case SDL_EVENT_TEXT_INPUT: if(!(m&MOD_CTRL)) app_string(e.text.text); break;
      case SDL_EVENT_WINDOW_FOCUS_LOST: h.n = h.pen = mouse = force = 0, pressure = 1, SDL_CaptureMouse(false), app_key(0, 0, 0); break;
      case SDL_EVENT_WILL_ENTER_BACKGROUND: app_flush(); break;
      case SDL_EVENT_DROP_FILE: if (e.drop.data) load(e.drop.data, e.drop.data, 0); break;
      }
    }
    if(!run&&!h_pending) {
      if(h_quit())break;
      run=1;
    }
    Frame *r = app_frame((double)SDL_GetTicksNS() / 1e6);
    h_title();
    if (r->text != typing) { if ((typing = r->text)) SDL_StartTextInput(win); else SDL_StopTextInput(win); }
    if (r->cursor != shown) SDL_SetCursor(cur[shown = r->cursor]), r->cursor == CUR_NONE ? SDL_HideCursor() : SDL_ShowCursor();
    if (!tex || tex->w != r->w || tex->h != r->h) {
      SDL_DestroyTexture(tex), tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, r->w, r->h);
      if (!tex) { SDL_Log("%s", SDL_GetError()); break; }
      SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_NONE), SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST), r->d = (R){0, 0, r->w, r->h}, r->nd = 0;
    }
    if (!empty(r->d) || repaint) {
      if (r->nd > 1) { FR(i, r->nd) upload(tex, r, r->rects[i]); } else if (!empty(r->d)) upload(tex, r, r->d);
      SDL_RenderTexture(ren, tex, 0, 0), SDL_RenderPresent(ren), repaint = 0;
    } else SDL_WaitEventTimeout(0, ui.grab || A.play || j_new.b.p || ui.wake ? 5 : 80);
  }
  if(run)app_suspend();
#if defined(PTM_APPLE) && defined(__OBJC__)
  if (h_monitor) [NSEvent removeMonitor:h_monitor];
#endif
  SDL_DestroyTexture(tex), SDL_DestroyRenderer(ren), SDL_DestroyWindow(win);
  FR(i, LEN(cur)) SDL_DestroyCursor(cur[i]);
  return SDL_Quit(), 0;
}
#endif
