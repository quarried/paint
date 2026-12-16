enum { IMG_MAX=1<<14, PIX_MAX=1<<27, MEM_MAX=1<<30, MIB=1<<20 };
#include "catalog.h"
typedef struct { _Alignas(16) size_t n; } Mem;
static struct {
  int depth,failed;
  size_t live,limit,ceiling;
  uint64_t expanded;
} io={.limit=MEM_MAX};
static int io_ok(void) { return !io.failed; }
static int io_limit(void) { if(io.depth)io.failed=1;return 0; }
static size_t io_left(void) { return !io.depth?MEM_MAX:io.ceiling>io.live?MIN((size_t)MEM_MAX,io.ceiling-io.live):0; }
static int io_charge(size_t n) {
  if(!io.depth)return 1;
  if(n>io.expanded)return io_limit();
  io.expanded-=n;return 1;
}
static size_t io_input(void) { return MIN(io.limit/2,(size_t)MEM_MAX); }
static int io_begin(size_t n) {
  if(!io.depth++) {
    io.failed=0,io.expanded=(uint64_t)io.limit*2;
    io.ceiling=n>io.limit?0:io.limit-n;
  }
  if(n>io_input() || !io_left())return io_limit();
  return io_ok();
}
static int io_end(void) {
  int ok=io_ok();
  if(!--io.depth)io.failed=0;
  return ok;
}
static void *m_size(void *p,size_t n,int zero) {
  Mem *b=p?(Mem *)p-1:0;
  size_t old=b?b->n:0,len=n+sizeof *b;
  if(n>MEM_MAX || (len>old && io.depth && len-old>io_left()))return io_limit(),(void *)0;
  b=zero?calloc(1,len):realloc(b,len);
  if(!b)return io_limit(),(void *)0;
  io.live=io.live-old+len,b->n=len;
  return b+1;
}
static void m_free(void *p) {
  if(p) { Mem *b=(Mem *)p-1;io.live-=b->n;free(b); }
}
static void *m_alloc(size_t n) { return m_size(0,n,0); }
static void *m_zero(size_t n,size_t size) {
  if(size && n>MEM_MAX/size)return io_limit(),(void *)0;
  return m_size(0,n*size,1);
}
static void *m_resize(void *p,size_t n) { return n?m_size(p,n,0):(m_free(p),(void *)0); }
static int resize_array(void *slot,size_t n,size_t size) {
  if(!n || n>MEM_MAX/size)return io_limit();
  void *p; memcpy(&p,slot,sizeof p);
  p=m_resize(p,n*size);
  if(!p)return 0;
  return memcpy(slot,&p,sizeof p),1;
}
#define GROW(p,n) resize_array(&(p),(size_t)(n)+1,sizeof *(p))
#define malloc(n) m_alloc(n)
#define calloc(n,z) m_zero(n,z)
#define realloc(p,n) m_resize(p,n)
#define free(p) m_free(p)
