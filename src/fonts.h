enum { FO_LOCAL=1,FO_FOLDER=2,FO_NATIVE=4,FO_READ=3,FO_FILES=4 };
static int (*font_host)(int,int,int);
static struct { u32 fav[128],recent[24]; } fo_pref;
static struct {
  int busy,serial,active,tick,waiting,total,ready;
  u32 key,select;
  Buf buf;
} fo;
#define FTMP t_fonts[LEN(t_fonts)-1]
static int fo_restore(const u8 *p,int n) { return n==sizeof fo_pref?(memcpy(&fo_pref,p,n),1):0; }
static int fo_rank(u32 *list,int n,u32 k) {
  FR(i,n)if(list[i]==k)return i;
  return -1;
}
static void fo_push(u32 *list,int n,u32 k,int toggle) {
  int i=fo_rank(list,n,k);
  if(toggle&&i>=0)memmove(list+i,list+i+1,(n-i-1)*4),list[n-1]=0;
  else memmove(list+1,list,(i<0?n-1:i)*4),*list=k;
  host_store("faces",&fo_pref,sizeof fo_pref);
}
static void fo_update(int fresh) {
  if(fresh)font_clear(&font_book),font_book=font_scan,font_scan=(Faces){0};
  if(!font_book.n||fresh)FR(i,T_FACES)
    font_append(&font_book,font_names[i],font_names[i],"Regular","","",0,-2,i);
  for(int i=T_FACES;i<font_count;i++) {
    TFont *f=t_fonts+i;
    if(!fresh && f->listed)continue;
    f->listed=font_append(&font_book,f->name,f->family,f->style,f->ps,"",0,f->id>=0x10000 && f->id<0x10100?-2:-1,f->id);
  }
  font_order(&font_book),fo.serial++,ui_dirty();
}
static u32 fo_id(const char *ps) { return 0x40000000u|(font_hash(ps)&0x3fffffff); }
static int fo_lookup(u32 id) {
  FR(i,font_book.n) {
    Face *f=font_book.v+i;
    if((f->ref<0 && (f->id==id || (id>>31 && font_id(font_index(id))==f->id))) || (*f->ps && fo_id(f->ps)==id))return i;
  }
  return -1;
}
static int fo_row(u32 key) {
  FR(i,font_book.n)if(font_book.v[i].key==key)return i;
  return -1;
}
static void fo_drop(void) {
  if(fo.tick>=2147483600)fo.tick=0;
  if(FTMP.host)shaper.close(FTMP.host);
  fo.tick++,fo.ready=fo.waiting=0,free(fo.buf.p),fo.buf=(Buf){0},FTMP=(TFont){0};
}
static int fo_count(Rd d) {
  if(!d.p || d.n<12 || d.n>FONT_BYTES)return 0;
  if(memcmp(d.p,"ttcf",4))return t_long(d,0)==65536||!memcmp(d.p,"true",4)||!memcmp(d.p,"OTTO",4);
  u32 n=t_long(d,8);return n<=1024&&n<=(d.n-12u)/4?n:0;
}
static int fo_at(Rd d,int i) { return memcmp(d.p,"ttcf",4)?0:(int)t_long(d,12+4*i); }
static Rd fo_read(const u8 *p,int n,Buf *tmp) {
  if(!p||n<12||n>FONT_BYTES)return (Rd){0};
  if(memcmp(p,"wOFF",4))return (Rd){p,n};
  *tmp=t_woff((Rd){p,n});return (Rd){tmp->p,tmp->n};
}
static u32 fo_adopt(Rd d,Buf *tmp,int sel,const char *name,u32 hash) {
  int n=fo_count(d),start=font_count;u32 id=0;
  if(!n||sel>=n)return 0;
  FR(j,n) {
    int i=sel<0?j:(sel+j)%n;
    u32 legacy=(hash^i*2654435761u)|0x80000000u;
    int t=font_index(legacy);
    if(!t) {
      TFont f={.legacy=legacy};
      if(!t_face(&f,d,fo_at(d,i),name)) { if(!j&&sel>=0)return 0;continue; }
      f.id=*f.ps?fo_id(f.ps):legacy;
      t=font_index(f.id);
      if(!t) {
        if(font_count>=LEN(t_fonts)-1 || d.n>2*FONT_BYTES-fo.total)break;
        if(font_count==start&&!tmp->p) {
          tmp->p=r_dup(d.p,d.n),tmp->n=d.n;
          if(!tmp->p)return 0;
          d.p=tmp->p;
          if(!t_face(&f,d,fo_at(d,i),name))return 0;
        }
        t=font_count++,t_fonts[t]=f,font_names[t]=t_fonts[t].name;
      }
    }
    if(!id)id=font_id(t);
  }
  if(font_count!=start)fo.total+=d.n,*tmp=(Buf){0},fo_update(0);
  return id;
}
static int t_load(const char *name,const u8 *p,int n) {
  Buf tmp={0};Rd d=fo_read(p,n,&tmp);
  u32 id=fo_count(d)?fo_adopt(d,&tmp,-1,name,crc(p,n)):0;
  free(tmp.p);
  if(!id)return 0;
  if(fo.active)fo.select=id,fo.serial++;
  else { A.font=id;if(A.tool==T_TEXT)u_restyle(FS_FONT); }
  return 1;
}
API(app_font_name) int app_font_name(const char *p,int n,int ref) {
  if(!fo.busy||!p||n<4||n>2048||ref<0)return 0;
  const char *s[4];
  FR(i,4) {
    s[i]=p;
    const char *q=memchr(p,0,n);if(!q)return 0;
    n-=q-p+1,p=q+1;
  }
  return font_append(&font_scan,s[0],s[1],s[2],s[3],"",-1,ref,0);
}
API(app_font_list) int app_font_list(const u8 *p,int n,int ref) {
  int ok=0;Buf tmp={0};
  if(fo.busy&&ref>=0&&io_begin(n)) {
    Rd d=fo_read(p,n,&tmp);int a=fo_count(d);
    FR(i,a) {
      TFont f={0};t_names(&f,t_tab(d,fo_at(d,i),"name"),"");
      if(*f.name&&font_append(&font_scan,f.name,f.family,f.style,f.ps,"",i,ref,0))ok++;
    }
  }
  free(tmp.p);if(fo.busy&&ref>=0)io_end();
  return ok;
}
API(app_font_end) void app_font_end(int ok) {
  if(!fo.busy)return;
  int cmd=fo.busy;fo.busy=0;
  if(ok>0&&font_scan.n) {
#ifdef __wasm__
    FR(i,font_book.n) {
      Face *f=font_book.v+i;
      if(f->ref>=0)font_append(&font_scan,f->name,f->family,f->style,f->ps,"",f->face,f->ref,0);
    }
#endif
    fo_update(1);
  } else {
    font_clear(&font_scan);
    if(ok>=0 && fo.active)toast(!ok&&cmd==FO_LOCAL?"Could not access local fonts. Choose files instead":"No supported fonts found");
    ui_dirty();
  }
}
static void fo_scan(int cmd) {
  if(!font_host||fo.busy)return;
  fo.busy=cmd;
  if(!font_host(cmd,0,0))app_font_end(0);
  ui_dirty();
}
static int fo_find(Rd d,const Face *v) {
  int n=fo_count(d);
  if(!n)return -1;
  if(v->face>=0)return (v->face&65535)<n?(v->face&65535):-1;
  if(n==1)return 0;
  FR(i,n) {
    TFont f={0};t_names(&f,t_tab(d,fo_at(d,i),"name"),"");
    if((*v->ps&&!font_cmp(v->ps,f.ps))||!font_cmp(v->name,f.name))return i;
  }
  return -1;
}
static int fo_index;
static u32 fo_accept(void) {
  if(!fo.ready)return 0;
  int row=fo_row(fo.key);
  if(row<0)return 0;
  Face *v=font_book.v+row;
  if(v->ref<0)return v->id;
  if(FTMP.host) {
    if(font_count>=LEN(t_fonts)-1)return 0;
    int t=font_count++;
    t_fonts[t]=FTMP,font_names[t]=t_fonts[t].name,FTMP.host=0;
    v->ref=-1,v->id=t_fonts[t].id;
    return v->id;
  }
  if(!fo.buf.p)return 0;
  Rd d={fo.buf.p,fo.buf.n};
  u32 id=fo_adopt(d,&fo.buf,fo_index,v->name,crc(d.p,d.n));
  if(!id)fo.ready=0;
  return id;
}
API(app_font_data) void app_font_data(int ticket,const u8 *p,int n) {
  if(!fo.waiting || ticket!=fo.tick)return;
  fo.waiting=0;
  int row=fo_row(fo.key);
  if(row<0)return;
  Face *v=font_book.v+row;
  if(io_begin(n)) {
    Rd d=fo_read(p,n,&fo.buf);
    fo_index=fo_find(d,v);
    if(fo_index>=0) {
      if(!fo.buf.p)fo.buf.p=r_dup(d.p,d.n),fo.buf.n=d.n;
      d.p=fo.buf.p;
      fo.ready=d.p&&t_face(&FTMP,d,fo_at(d,fo_index),v->name);
    }
  }
  if(!io_end())fo.ready=0;
  if(!fo.ready)fo_drop();
  if(!fo.active) { if(fo.ready)fo_accept();fo_drop(); }
  ui_dirty();
}
static void fo_select(int i) {
  fo_drop();
  if((unsigned)i>=(unsigned)font_book.n)return;
  Face *v=font_book.v+i;
  fo.key=v->key;
  if(v->ref<0)fo.ready=1;
  else if(shaper.open&&(FTMP.host=shaper.open(v))) {
    FTMP.id=fo_id(*v->ps?v->ps:v->name),fo.ready=1;
    snprintf(FTMP.name,sizeof FTMP.name,"%s",v->name);
    snprintf(FTMP.family,sizeof FTMP.family,"%s",v->family);
    snprintf(FTMP.style,sizeof FTMP.style,"%s",v->style);
    snprintf(FTMP.ps,sizeof FTMP.ps,"%s",v->ps);
  } else if(font_host) {
    fo.waiting=1;
    if(!font_host(FO_READ,i,fo.tick))fo.waiting=0;
  }
  ui_dirty();
}

static void fo_request(u32 id) {
  if(fo.active||fo.waiting||id<T_FACES||font_index(id))return;
  int i=fo_lookup(id);if(i<0||font_book.v[i].ref<0)return;
  fo_select(i);
  if(fo.ready)fo_accept(),fo_drop();
}
API(app_font_auto) void app_font_auto(void) { if(!fo.busy)fo_scan(FO_LOCAL); }
