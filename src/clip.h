#include "clipschema.h"
enum { CL_META,CL_EXTERNAL,CL_REMOVED,CL_CHUNK,CL_PROJECT,CL_SEQ,CL_BANK,CL_ITEM,CL_CANVAS,CL_PREVIEW,CL_MIP,CL_LAYER,CL_INFO,CL_PLANE,CL_THUMB,CL_CUT,CL_MANAGER,CL_COMP,CL_ELEM,CL_PARAM,CL_N };
enum { CL_PAGE=4096 };
_Static_assert(CL_N==LEN(cl_tables),"CLIP tables");
typedef struct { int page,key; } ClLink;
typedef struct { u8 p[CL_PAGE]; int n,cols; Buf links; } ClTree;
typedef struct { ClTree tree[CL_N]; Buf db,row; const ClTable *schema; int count,fail; } ClDB;
typedef struct { double v; const void *p; int n; } ClValue;
#define CL_I(x) (ClValue){(x)}
#define CL_D(x) (ClValue){(x),0,-1}
#define CL_T(s) (ClValue){0,(s),-2}
#define CL_B(s,z) (ClValue){0,(s),(z)}
#define CL_NULL (ClValue){0,0,-3}
#define CL_ROW(d,t,...) cl_row(d,t,(ClValue[64]){__VA_ARGS__})
static void cl_word(u8 *p,u32 v) { v=__builtin_bswap32(v);memcpy(p,&v,4); }
static void cl_half(u8 *p,int v) { p[0]=v>>8,p[1]=v; }
static int cl_var(u8 *p,u32 v) {
  int i=0,b=0;
  while(b<28 && v>>(b+7))b+=7;
  for(;b;b-=7)p[i++]=128|(v>>b);
  p[i++]=v&127;
  return i;
}
static int cl_cell(u8 *p,int start,const void *cell,int size) {
  u8 *h=p+start;
  int n=h[3]*256+h[4];
  int end=(n?h[5]*256+h[6]:CL_PAGE)-size;
  int at=start+(h[0]==5?12:8)+2*n;
  if(end<at+2)return 0;
  memcpy(p+end,cell,size),cl_half(h+3,n+1),cl_half(h+5,end),cl_half(p+at,end);
  return 1;
}
static void cl_flush(ClDB *d,ClTree *t) {
  put(&t->links,&(ClLink){d->db.n/CL_PAGE+1,t->n},sizeof(ClLink));
  put(&d->db,t->p,CL_PAGE);
  if(d->db.cap<0 || t->links.cap<0)d->fail=1;
  memset(t->p,0,CL_PAGE),t->p[0]=13,cl_half(t->p+5,CL_PAGE);
}
static void cl_row(ClDB *d,int tab,const ClValue *a) {
  ClTree *t=d->tree+tab;
  if(d->fail)return;
  if(!io_ok() || d->db.cap<0){d->fail=1;return;}
  Buf *b=&d->row;
  b->n=0;
  u8 hdr[962];int h=2;
  FR(i,t->cols) {
    ClValue v=a[i];
    int code=0;
    if((!i && d->schema[tab].fields[0]=='p') || v.n==-3)code=0;
    else if(v.n==-1) {
      u64 bits;memcpy(&bits,&v.v,8);
      put32b(b,bits>>32),put32b(b,bits),code=7;
    } else if(v.p) {
      int len=v.n<0?(int)strlen(v.p):v.n;
      if(len>=MEM_MAX-16){d->fail=1;return;}
      code=12+2*len+(v.n<0),put(b,v.p,len);
    } else {
      int64_t x=v.v;
      if(x==0 || x==1)code=8+x;
      else {
        u64 y=x<0?~(u64)x:x;
        code=y<128?1:y<32768?2:y<(1u<<23)?3:y<(1u<<31)?4:y<(1ull<<47)?5:6;
        for(int k=code<=4?code:code==5?6:8;k--;)put8(b,(u64)x>>(8*k));
      }
    }
    if(b->cap<0){d->fail=1;return;}
    h+=cl_var(hdr+h,code);
  }
  int start=h<=128;
  cl_var(hdr+start,h-start);
  h-=start;
  if(b->cap<0 || b->n>MEM_MAX-h){d->fail=1;return;}
  int n=h+b->n,k=n,over=CL_PAGE-4;
  if(n>CL_PAGE-35) {
    int low=(CL_PAGE-12)*32/255-23;
    k=low+(n-low)%over;
    if(k>CL_PAGE-35)k=low;
  }
  if(h>k)return (void)(d->fail=1);
  u8 cell[CL_PAGE];
  int j=cl_var(cell,n);
  j+=cl_var(cell+j,t->n+1);
  memcpy(cell+j,hdr+start,h);
  if(k>h)memcpy(cell+j+h,b->p,k-h);
  j+=k;
  if(k<n) {
    int page=d->db.n/CL_PAGE+1;
    cl_word(cell+j,page),j+=4;
    if(!z_room(&d->db,((n-k+over-1)/over)*CL_PAGE)){d->fail=1;return;}
    while(k<n) {
      int take=MIN(n-k,over);
      put32b(&d->db,k+take<n?++page:0),put(&d->db,b->p+k-h,take),put(&d->db,0,over-take);
      k+=take;
    }
  }
  if(!cl_cell(t->p,0,cell,j)) {
    cl_flush(d,t);
    if(d->fail || !cl_cell(t->p,0,cell,j)){d->fail=1;return;}
  }
  t->n++;
}
static void cl_root(ClDB *d,int tab) {
  ClTree *t=d->tree+tab;
  if(tab && !t->links.n) { memcpy(d->db.p+tab*CL_PAGE,t->p,CL_PAGE);return; }
  cl_flush(d,t);
  ClLink *p=(ClLink *)t->links.p;
  int n=t->links.n/sizeof *p;
  while(!d->fail) {
    int count=0;
    for(int i=0;i<n;) {
      int top=n<=395,len=top?n:MIN(395,n-i-(n-i==396)),end=i+len;
      u8 *h=t->p+(top && !tab?100:0);
      memset(t->p,0,CL_PAGE),h[0]=5,cl_half(h+5,CL_PAGE),cl_word(h+8,p[end-1].page);
      for(;i<end-1;i++) {
        u8 cell[9];cl_word(cell,p[i].page);
        if(!cl_cell(t->p,h-t->p,cell,4+cl_var(cell+4,p[i].key))){d->fail=1;return;}
      }
      if(top){memcpy(d->db.p+tab*CL_PAGE,t->p,CL_PAGE);return;}
      p[count++]=(ClLink){d->db.n/CL_PAGE+1,p[i++].key},put(&d->db,t->p,CL_PAGE);
      if(d->db.cap<0){d->fail=1;return;}
    }
    n=count;
  }
}
static void cl_create(ClDB *d,const ClTable *schema,int count) {
  if(count<1 || count>CL_N || !io_ok()){d->fail=1;return;}
  d->count=count,d->schema=schema;
  put(&d->db,0,count*CL_PAGE);
  if(d->db.cap<0){d->fail=1;return;}
  FR(i,count) {
    ClTree *t=d->tree+i;
    t->p[0]=13,cl_half(t->p+5,CL_PAGE);
    if(!i){t->cols=5;continue;}
    Buf b={0};
    const char *name=schema[i].name;
    putfmt(&b,"CREATE TABLE %s(",name);
    for(const char *s=schema[i].fields;*s;) {
      char tag=*s++;
      int n=strcspn(s," ");
      const char *type=tag=='p'?" INTEGER PRIMARY KEY AUTOINCREMENT":tag=='i'?" INTEGER":tag=='b'?" BLOB":tag=='r'?" REAL":tag=='t'?" TEXT":"";
      putfmt(&b,"%s%.*s%s",t->cols?",":"",n,s,type);
      s+=n+!!s[n],t->cols++;
    }
    put8(&b,')'),put8(&b,0);
    if(b.cap<0 || t->cols>192 || (t->cols>64 && schema==cl_tables))d->fail=1;
    CL_ROW(d,CL_META,CL_T("table"),CL_T(name),CL_T(name),CL_I(i+1),CL_T(b.p));
    free(b.p);
    if(d->fail)return;
  }
}
static void cl_schema(ClDB *d,const int *ids) {
  for(int i=0;i<LEN(cl_specs) && !d->fail;i++) {
    const char *name=cl_specs[i].table;
    int high=0;
    FR(j,CL_N)if(!strcmp(name,cl_tables[j].name))high=ids[j];
    CL_ROW(d,CL_ELEM,CL_NULL,CL_T(name),CL_I(cl_specs[i].type),CL_I(high));
    for(const char *q=cl_specs[i].columns;*q;) {
      const int *a=cl_attr[*q>='a'?*q-'a'+26:*q-'A'];
      char field[128],link[64]={0};
      q++;
      int n=strcspn(q," :");
      memcpy(field,q,n),field[n]=0,q+=n;
      if(*q==':') {
        q++,n=strcspn(q," ");
        memcpy(link,q,n),link[n]=0,q+=n;
      }
      q+=!!*q;
      CL_ROW(d,CL_PARAM,CL_NULL,CL_T(name),CL_T(field),CL_I(a[0]),CL_I(a[1]),CL_I(a[2]),CL_I(a[3]),CL_I(a[4]),
        a[5]?CL_I(1):CL_NULL,a[5]?CL_I(0):CL_NULL,CL_T(link));
    }
  }
  FR(i,CL_N)if(d->tree[i].n && *cl_tables[i].fields=='p')
    CL_ROW(d,CL_SEQ,CL_T(cl_tables[i].name),CL_I(d->tree[i].n));
}
static int cl_finish(ClDB *d) {
  if(!io_ok() || d->db.cap<0 || !d->count || d->db.n<d->count*CL_PAGE)d->fail=1;
  FR(i,d->count)if(!d->fail)cl_root(d,i);
  FR(i,d->count)free(d->tree[i].links.p);
  free(d->row.p);
  if(d->fail || !io_ok() || d->db.cap<0)return 0;
  u8 *p=d->db.p;
  memcpy(p,"SQLite format 3",16),cl_half(p+16,CL_PAGE),p[18]=p[19]=1,p[21]=64,p[22]=p[23]=32;
  cl_word(p+24,1),cl_word(p+28,d->db.n/CL_PAGE),cl_word(p+40,d->count-1),cl_word(p+44,4),cl_word(p+56,1),cl_word(p+92,1);
  return 1;
}
typedef struct {
  ClDB db; Buf *b,attr,comp;
  u8 *raw; u32 serial; Img canvas;
  int high[CL_N],loss;
} ClWriter;
static void cl_uuid(u32 serial,u32 dims,u32 rev,u8 *id,char *str,int ext) {
  const char *h=ext?"0123456789ABCDEF":"0123456789abcdef";
  u32 x=serial*2654435761u;
  FR(i,16) {
    if(i==4)x^=dims;
    if(i==8)x^=rev;
    x^=x<<13,x^=x>>17,x^=x<<5;
    u8 z=x;
    if(i==6)z=64|(z&15);
    if(i==8)z=128|(z&63);
    id[i]=z;
    if(str) {
      if(!ext && i>=5 && i<=11 && (i&1))*str++='-';
      *str++=h[z>>4],*str++=h[z&15];
    }
  }
  if(str)*str=0;
}
static void cl_id(ClWriter *s,u8 *id,char *str,int ext) {
  cl_uuid(++s->serial,(u32)s->canvas.w<<16|s->canvas.h,s->canvas.p?0:D.rev,id,str,ext);
}
static void cl_long(Buf *b,int n) { put32b(b,0),put32b(b,n); }
static void cl_key(Buf *b,const char *name) {
  put32b(b,strlen(name));
  while(*name)put16b(b,*name++);
}
#define CL_WORDS(b,...) do { const u32 ww[]={__VA_ARGS__};FR(wi,LEN(ww))put32b(b,ww[wi]); } while(0)
static int cl_block(ClWriter *s,Img m,int X,int Y,const u8 *mask,int fill,int x,int y,int i) {
  u8 *raw=s->raw;
  int n=mask?65536:327680,nonempty=0;
  R r=isect((R){x,y,x+256,y+256},(R){X,Y,X+m.w,Y+m.h});
  if(!empty(r)) {
    memset(raw,fill,n);
    for(int j=r.y0;j<r.y1;j++) {
      int off=(j-y)*256+r.x0-x,k=(j-Y)*m.w+r.x0-X;
      if(mask) {
        int w=r.x1-r.x0;
        const u8 *a=mask+k;
        if(!nonempty && (a[0]!=fill || memcmp(a,a+1,w-1)))nonempty=1;
        memcpy(raw+off,a,w);
      } else {
        for(int t=r.x0;t<r.x1;t++,off++) {
          u32 c=m.p[k++];
          if(!(c>>24))continue;
          nonempty=1,raw[off]=c>>24;
          u8 *p=raw+65536+off*4;
          p[0]=c>>16,p[1]=c>>8,p[2]=c;
        }
      }
    }
  }
  Buf *b=s->b;
  int pos=b->n;
  put32b(b,0),cl_key(b,"BlockDataBeginChunk");
  CL_WORDS(b,i,n,256,256,nonempty);
  if(nonempty) {
    cl_long(b,0);
    int z=b->n;
    zlib(b,raw,n,0);
    if(b->cap<0 || b->n<=z || !io_ok())return 0;
    int len=b->n-z;
    cl_word(b->p+z-8,len+4),memcpy(b->p+z-4,&len,4);
  }
  cl_key(b,"BlockDataEndChunk");
  if(b->cap<0)return 0;
  cl_word(b->p+pos,b->n-pos);
  return b->n-pos;
}
static int cl_plane(ClWriter *s,int layer,int w,int h,Img m,int X,int Y,const u8 *mask,int data) {
  if(s->db.fail || !io_ok() || !z_dim(w,h) || (data && ((!m.p && !mask) || !z_dim(m.w,m.h) ||
     (u32)X>w || (u32)Y>h || m.w>w-X || m.h>h-Y)))return s->db.fail=1,0;
  int id=++s->high[CL_PLANE],cols=(w+255)/256,rows=(h+255)/256,n=cols*rows;
  int fill=mask && mask[0]==255?255:0;
  Buf *a=&s->attr,*b=s->b;
  a->n=0;
  if(!z_room(a,4*n+208) || (data && !z_room(b,112*n+192)))return s->db.fail=1,0;
  CL_WORDS(a,16,102,42,34+4*n);
  cl_key(a,"Parameter");
  CL_WORDS(a,w,h,cols,rows);
  if(mask)CL_WORDS(a,1,1,0,1,0,0,0,1,256,0,256,256);
  else CL_WORDS(a,33,1,4,5,65536,4,1024,1,256,65536,256,256);
  CL_WORDS(a,8,8,0,0);
  cl_key(a,"InitColor");
  CL_WORDS(a,20,!!fill,fill?~0u:0,0,4);
  cl_key(a,"BlockSize");
  CL_WORDS(a,12,n,4);
  u8 uuid[16]; char key[41]="extrnlid";
  cl_id(s,uuid,key+8,1);
  int start=b->n;
  if(data && !s->canvas.p) {
    CL_ROW(&s->db,CL_CHUNK,CL_T(key),CL_I(start));
    put(b,"CHNKExta",8),cl_long(b,0),cl_long(b,40),put(b,key,40),cl_long(b,0);
  }
  FR(i,n) {
    int len=data?cl_block(s,m,X,Y,mask,fill,i%cols*256,i/cols*256,i):104;
    if(!len || !io_ok())return s->db.fail=1,0;
    put32b(a,len);
  }
  if(data) {
    FR(i,2) {
      cl_key(b,i?"BlockCheckSum":"BlockStatus");
      CL_WORDS(b,12,n,4);
      FR(j,n)put32b(b,!i);
    }
    if(b->cap<0)return s->db.fail=1,0;
    if(!s->canvas.p)cl_word(b->p+start+12,b->n-start-16),cl_word(b->p+start+68,b->n-start-72);
  }
  if(a->cap<0)return s->db.fail=1,0;
  ClValue block=s->canvas.p?(data?CL_B(b->p+start,b->n-start):CL_NULL):CL_B(key,40);
  CL_ROW(&s->db,CL_PLANE,CL_NULL,CL_I(id),CL_I(1),CL_I(layer),CL_B(a->p,a->n),block);
  return id;
}
static int cl_mipmap(ClWriter *s,int layer,Img m,int X,int Y,const u8 *mask) {
  ClDB *d=&s->db;
  int id=++s->high[CL_MIP],base=s->high[CL_INFO]+1,levels=2;
  for(int k=MAX(s->canvas.w,s->canvas.h);k>256;k/=2)levels++;
  CL_ROW(d,CL_MIP,CL_NULL,CL_I(id),CL_I(1),CL_I(layer),CL_I(levels),CL_I(base));
  FR(i,levels) {
    int plane=cl_plane(s,layer,MAX(s->canvas.w>>i,1),MAX(s->canvas.h>>i,1),m,X,Y,mask,!i && (m.p || mask));
    if(d->fail)return 0;
    int info=++s->high[CL_INFO];
    CL_ROW(d,CL_INFO,CL_NULL,CL_I(info),CL_I(1),CL_I(layer),CL_D(100./(1<<i)),CL_I(plane),CL_I(i+1<levels?info+1:0));
  }
  s->high[CL_THUMB]=id;
  int plane=cl_plane(s,layer,512,512,(Img){0},0,0,0,0);
  ClValue row[64]={CL_NULL,CL_I(id),CL_I(1),CL_I(layer),[19]=CL_I(-1),CL_I(s->canvas.w),CL_I(s->canvas.h),[29]=CL_I(plane)};
  for(int i=4;i<18;i++)row[i]=CL_I(50);
  for(int i=31;i<=42;i++)if(i!=33 && i!=39)row[i]=CL_I(i>=37 && i<=40?0x80000000u:1);
  cl_row(d,CL_THUMB,row);
  return id;
}
static void cl_layers(ClWriter *s) {
  static const Layer art={.name="Material",.op=255,.vis=1};
  int one=!!s->canvas.p,lo=one?0:J_LO,base=3-lo,n=one?4:CS.nl+base,parent[61]={2},cur=one?3:D.lay+base;
  int *tree=calloc(n,2*sizeof(int)),*child=tree,*next=tree?tree+n:0;
  if(!tree){s->db.fail=1;return;}
  for(int i=n-base-1,limit=0;i>=lo;i--) {
    const Layer *l=one?&art:J_LAY(i);
    int z=l->depth,id=i+base;
    if(z>60 || z>limit){free(tree),s->db.fail=1;return;}
    int p=parent[z];
    next[id]=child[p],child[p]=id,limit=z;
    if(l->kind==L_FOLDER && z<60)parent[++limit]=id;
  }
  s->high[CL_LAYER]=n-1;
  Buf *b=&s->comp;
  CL_WORDS(b,8,n-3);
  for(int id=2;id<n && !s->db.fail;id++) {
    int i=id-base,root=id==2;
    const Layer *l=root?&j_paper:one?&art:J_LAY(i);
    int folder=root || l->kind==L_FOLDER,mode=0,X=0,Y=0;
    FR(k,LEN(cl_modes))if(cl_modes[k]==l->blend){mode=k;break;}
    if(l->nfx || l->kind==L_VECTOR || cl_modes[mode]!=l->blend)s->loss=1;
    Img m=folder?(Img){0}:one?s->canvas:j_paint(i,D.f,&X,&Y,1);
    if((!folder && !m.p) || !io_ok()){if(!one)free(m.p);s->db.fail=1;break;}
    int image=cl_mipmap(s,id,m,X,Y,0);
    if(!one)free(m.p);
    if(s->db.fail)break;
    int mask=l->mask?cl_mipmap(s,id,(Img){0,s->canvas.w,s->canvas.h},0,0,l->mask):0;
    u8 uuid[16];char name[37];
    cl_id(s,uuid,name,0);
    if(!root) {
      CL_WORDS(b,32,16);
      put(b,uuid,16),put32b(b,l->vis?0x661:0x660),put32b(b,0);
    }
    int kind=root?256:(folder?0:1)+(mask?2:0);
    ClValue row[64]={CL_NULL,CL_I(id),CL_I(1),CL_T(root?"":l->name),CL_I(kind),CL_I(root?0:l->lock|l->alock<<4),
      CL_I(l->clip),CL_I(32*folder+!!mask),[16]=CL_I((l->op*256+127)/255),CL_I(mode),[23]=CL_I(folder?(root || l->open?1:17):0),
      CL_I(l->vis|(mask && !l->mhide?2:0)),CL_I(id==cur),CL_I(next[id]),CL_I(child[id]),CL_T(name),
      CL_I(image),CL_I(mask),CL_I(image),CL_I(mask),[54]=CL_I(1),CL_I(1)};
    for(int j=33;j<=(folder?55:52);j++)row[j]=CL_NULL;
    cl_row(&s->db,CL_LAYER,row);
  }
  free(tree);
  if(b->cap<0)s->db.fail=1;
  u8 uuid[16];
  cl_id(s,uuid,0,0);
  CL_ROW(&s->db,CL_COMP,CL_NULL,CL_I(1),CL_I(3),CL_I(0),CL_T(""),CL_B(uuid,16),CL_B(b->p,b->n));
}
static void cl_project(ClWriter *s) {
  static const char *const external[][2]={
    {"Offscreen","BlockData"},{"VectorObjectList","VectorData"},{"Canvas3DModelBank","BankData"},{"Canvas3DModelLoader","ModelData"},
    {"Track","TrackActionMixer"},{"Track","TrackActionMixer2"},{"CanvasItemBinary","ItemBinaryData"},{"Manager3DOd","SceneData"},
    {"ModelData3D","Layer3DModelData"},{"TimeLapseBlob","BlobData"}
  };
  ClDB *d=&s->db;
  if(!s->canvas.p)FR(i,LEN(external))CL_ROW(d,CL_EXTERNAL,CL_T(external[i][0]),CL_T(external[i][1]));
  CL_ROW(d,CL_PROJECT,CL_NULL,CL_T("1.1.0"),CL_T("Paint"),CL_I(1),CL_I(1),CL_I(2),CL_I(3),
    [9]=CL_D(s->canvas.w),CL_D(s->canvas.h),CL_D(72),CL_I(1),CL_I(33),CL_I(0),CL_I(1),CL_I(1),CL_D(60),CL_I(s->canvas.p?0:-J_LO),
    CL_I(~0u),CL_I(~0u),CL_I(~0u),[23]=CL_T(""),CL_T(""),CL_T(""),[28]=CL_T(""),[30]=CL_NULL,CL_NULL,
    [33]=CL_T(""),CL_T(""),CL_T(""),CL_T(""),[39]=CL_T(""),[41]=CL_T("Illust"));
  CL_ROW(d,CL_BANK,CL_NULL,CL_I(1));
  CL_ROW(d,CL_CUT,CL_NULL,CL_I(2),[6]=CL_NULL);
  CL_ROW(d,CL_MANAGER,CL_NULL,CL_I(3),CL_I(0),CL_I(1),CL_I(-1));
  CL_ROW(d,CL_CANVAS,CL_NULL,CL_I(1),CL_I(0),CL_D(s->canvas.w),CL_D(s->canvas.h),CL_D(72),CL_I(1),CL_I(33),CL_I(2),CL_I(s->canvas.p?3:D.lay+3-J_LO),
    CL_I(0),CL_NULL,CL_NULL,CL_NULL,CL_NULL,CL_NULL,CL_NULL,CL_I(1),CL_I(2),CL_NULL,CL_NULL,CL_NULL,CL_NULL,
    CL_I(0),CL_NULL,CL_NULL,CL_I(0),CL_I(1),CL_I(1),CL_D(60));
  s->high[CL_PROJECT]=s->high[CL_COMP]=s->high[CL_CANVAS]=1;
  s->high[CL_MIP]=s->high[CL_INFO]=1,s->high[CL_PLANE]=2;
}
static void cl_preview(ClWriter *s) {
  int w=s->canvas.w,h=s->canvas.h;
  while(w*h>12000000)w=(w+1)/2,h=(h+1)/2;
  Img m;
  if(s->canvas.p)m=s->canvas;
  else if(w==D.w)m=i2_flat();
  else {
    Surf r=r_surf(w,h);
    if(!r.p){s->db.fail=1;return;}
    u32 bg=premul(D.bg);
    if(bg)FR(i,w*h)r.p[i]=bg;
    render_sym(D.cur,D.f,(M){(float)w/D.w,0,0,(float)h/D.h,0,0},1,&r);
    FR(i,w*h)r.p[i]=unpremul(r.p[i]);
    m=(Img){r.p,w,h};
  }
  Buf p={0};
  if(m.p && io_ok())png_write(&p,&m);
  if(!s->canvas.p)free(m.p);
  if(p.cap<0 || !p.n)s->db.fail=1;
  CL_ROW(&s->db,CL_PREVIEW,CL_NULL,CL_I(1),CL_I(1),CL_I(1),CL_I(w),CL_I(h),CL_B(p.p,p.n));
  free(p.p);
}
static int cl_build(ClWriter *s) {
  if(!s->raw || !z_dim(s->canvas.w,s->canvas.h) || s->b->cap<0)s->db.fail=1;
  else cl_create(&s->db,cl_tables,CL_N);
  if(!s->db.fail)cl_project(s);
  if(!s->db.fail)cl_layers(s);
  free(s->raw),free(s->comp.p),free(s->attr.p);
  if(!s->db.fail)cl_preview(s),cl_schema(&s->db,s->high);
  return cl_finish(&s->db);
}
static int cl_save(Buf *b) {
  if(j_groups())return j_effects(b,cl_save,0);
  if(!D.s || !z_dim(D.w,D.h) || !CS.nl || CS.nl-J_LO>9999 || !io_ok() || b->n || !z_room(b,80))return 0;
  ClWriter *s=calloc(1,sizeof *s);
  if(!s || !(s->raw=malloc(327680)))return free(s),0;
  s->b=b,s->canvas=(Img){0,D.w,D.h},s->serial=crc((const u8 *)D.name,strlen(D.name));
  u8 id[16];
  cl_id(s,id,0,0);
  put(b,"CSFCHUNK",8),cl_long(b,0),cl_long(b,24);
  put(b,"CHNKHead",8),cl_long(b,40),cl_long(b,256),cl_long(b,0),cl_long(b,16),put(b,id,16);
  int ok=cl_build(s) && b->cap>0 && io_ok() && z_room(b,s->db.db.n+32);
  if(ok) {
    cl_word(b->p+52,b->n);
    put(b,"CHNKSQLi",8),cl_long(b,s->db.db.n),put(b,s->db.db.p,s->db.db.n),put(b,"CHNKFoot",8),cl_long(b,0);
    cl_word(b->p+12,b->n);
    if(s->loss || CS.nf>1)toast("CLIP saves the current frame as raster layers and masks");
  }
  if(!ok)b->n=0;
  return free(s->db.db.p),free(s),ok && b->cap>=0 && io_ok();
}
#include "sut.h"
#undef CL_WORDS
#undef CL_ROW
#undef CL_I
#undef CL_D
#undef CL_T
#undef CL_B
#undef CL_NULL
