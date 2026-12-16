typedef struct { char *name,*family,*style,*ps,*path; int face,ref; u32 key,id; } Face;
typedef struct { Face *v;int n,cap,bytes; } Faces;
enum { FONT_MAX=32768,FONT_BYTES=128<<20,FONT_TEMP=0x7fffffff };
static Faces font_book,font_scan;
static u32 font_hash(const char *s) {
  u32 k=2166136261u;
  while(*s)k=(k^(u8)*s++)*16777619u;
  return k?k:1;
}
static int font_append(Faces *a,const char *name,const char *family,const char *style,const char *ps,const char *path,int face,int ref,u32 id) {
  if(!*name)return 1;
  if(!*family)family=name;
  if(!*style)style="Regular";
  const char *s[]={name,family,style,ps,path};
  int n=0,l[5];char *p[5];
  FR(i,5){size_t k=strlen(s[i]);if(k>(i==4?8192:512))return 1;n+=l[i]=(int)k+1;}
  if(a->n>=FONT_MAX || n>16*MIB-a->bytes)return 0;
  if(a->n==a->cap) {
    int k=a->cap?a->cap*2:64;
    Face *p=realloc(a->v,k*sizeof *p);if(!p)return 0;
    a->v=p,a->cap=k;
  }
  char *t=malloc(n);if(!t)return 0;
  FR(i,5)p[i]=memcpy(t,s[i],l[i]),t+=l[i];
  a->v[a->n++]=(Face){p[0],p[1],p[2],p[3],p[4],face,ref,font_hash(*ps?ps:name),id};
  return a->bytes+=n,1;
}
static int font_add(const char *name,const char *family,const char *style,const char *ps,const char *path,int face) {
  return font_append(&font_scan,name,family,style,ps,path,face,font_scan.n,0);
}
static void font_clear(Faces *a) {
  FR(i,a->n)free(a->v[i].name);
  free(a->v),*a=(Faces){0};
}
static int font_cmp(const char *a,const char *b) {
  while(*a&&*b) {
    int u=(u8)*a++,v=(u8)*b++;
    if(u>='A'&&u<='Z')u+=32;
    if(v>='A'&&v<='Z')v+=32;
    if(u!=v)return u-v;
  }
  return (u8)*a-(u8)*b;
}
static int font_rank(const char *s) {
  static const char *const order[]={"Regular","Roman","Normal","Book","Italic","Oblique","Bold","Bold Italic","Bold Oblique","Medium","Medium Italic","Semibold","Semibold Italic"};
  FR(i,LEN(order))if(!font_cmp(s,order[i]))return i;
  return LEN(order);
}
static int font_sort(const void *a,const void *b) {
  const Face *x=a,*y=b;
  if(x->ref==-2 || y->ref==-2)return x->ref!=y->ref?x->ref-y->ref:(int)x->id-(int)y->id;
  int k=font_cmp(x->family,y->family);
  if(!k)k=font_rank(x->style)-font_rank(y->style);
  if(!k)k=font_cmp(x->style,y->style);
  return k?k:font_cmp(x->name,y->name);
}
static int font_unique(const void *a,const void *b) {
  const Face *x=a,*y=b;
  if(x->key!=y->key)return x->key>y->key?1:-1;
  return x->ref-y->ref;
}
static void font_order(Faces *a) {
  if(a->n<2)return;
  qsort(a->v,a->n,sizeof *a->v,font_unique);
  int j=0;
  FR(i,a->n) {
    Face *v=a->v+i;
    if(j && a->v[j-1].key==v->key)free(v->name);
    else a->v[j++]=*v;
  }
  a->n=j,qsort(a->v,j,sizeof *a->v,font_sort);
}
