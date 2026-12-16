typedef struct { TabView v; int id,clean; } TabMark;
typedef struct {
  TabMark m;
  Doc d,*h;
  int pos,top,sym,live,valid;
  u32 saved,stored,closing,writing,version,location;
#ifndef __wasm__
  char *path;
  int64_t mtime;
  uint64_t bytes;
#endif
  V pivot;
} Tab;
static Tab *tabs,tb_closed;
static int tb_n=1,tb_i,tb_cap,tb_loading,tb_pending,tb_want,tb_at;
static TabMark *tb_marks;
static int tab_count(void){return tb_n;}
static int tab_index(void){return tb_i;}
static int tab_dirty(int i){
  if((unsigned)i>=(u32)tb_n)return 0;
  return i==tb_i?doc_modified():tabs[i].d.rev!=tabs[i].saved;
}
static const char *tab_name(int i) {
  if ((unsigned)i>=(u32)tb_n)return "";
  const char *s=i==tb_i?A.file:tabs[i].d.name;
  int id=tabs?tabs[i].m.id:0;
  return *s?s:id?u_f("Untitled %d",id+1):"Untitled";
}
static const char *tb_key(int id) {
  static char key[24];
  if (!id)return "autosave";
  snprintf(key,sizeof key,"canvas-%u",(u32)id);
  return key;
}
static void tb_list(void) {
  if(!tabs || tb_pending || tb_loading)return;
  u_view(&tabs[tb_i].m.v,0);
  int active=0,n=0;
  FR(i,tb_n)if(tabs[i].live) {
    if(i<=tb_i)active=n;
    n++;
  }
  if(!n)return host_store("tabs",0,0);
  Buf b={0};put(&b,"PTMTAB01",8),put32(&b,active);
  FR(i,tb_n)if(tabs[i].live) {
    tabs[i].m.clean=(i==tb_i?j_saved==r_saved:tabs[i].stored==tabs[i].saved);
    put(&b,&tabs[i].m,sizeof(TabMark));
  }
  put32(&b,crc(b.p,b.n));
  if(b.cap>=0)host_store("tabs",b.p,b.n);
  free(b.p);
}
static int tb_room(void) {
  if (tb_n+1<=tb_cap)return 1;
  int cap=MAX(4,2*tb_cap);
  Tab *p=realloc(tabs,sizeof(Tab)*cap);
  if(!p)return toast("Not enough memory for another document"),0;
  memset(p+tb_cap,0,sizeof(Tab)*(cap-tb_cap));
  return tabs=p,tb_cap=cap,1;
}
API(app_stored) void app_stored(int id,int ok) {
  if(tabs)FR(i,tb_n)if(tabs[i].m.id==id) {
    if(ok)tabs[i].valid=1;
    else {
      tabs[i].live=tabs[i].valid;
      if(i==tb_i)j_saved=~0u;
      else tabs[i].stored=~0u;
    }
    return;
  }
}
static void tb_store(const void *p,int n) {
  if (!tabs && !tb_room())return;
  tabs[tb_i].live=1;
  host_store(tb_key(tabs[tb_i].m.id),p,n);
  if(j_saved!=~0u)tb_list();
}
static void tb_finish(void) {
  if (F.down)vec_up();
  ras_commit(),f_finish(),A.play=0,A.t=0;
}
static void tb_autosave(void) {
  if (tb_loading) return;
  if (j_saved==D.rev) { if(j_new.b.p)j_drop(&j_new);return; }
  if ((!j_new.b.p || j_new.d.rev!=D.rev) && !j_begin(1))return toast("Recovery copy failed. Save your project");
  while(j_step(1<<20)) {}
  j_store();
}
static void tb_detach(Tab *t) {
  t->location=t->writing=t->closing=0;
#ifndef __wasm__
  free(t->path),t->path=0;
#endif
}
static void tb_forget(Tab *t) {
  tb_detach(t);
  doc_free(&t->d);
  FR(i,t->top)doc_free(t->h+i);
  free(t->h);*t=(Tab){0};
}
static int tb_park(int save) {
  tb_finish();
  Tab *t=tabs+tb_i;
  if (r_top && !(t->h=malloc(r_top*sizeof(Doc))))return toast("Not enough memory to switch documents"),0;
  if (save)tb_autosave();else if(j_new.b.p)j_drop(&j_new);
  u_view(&t->m.v,0);
  memcpy(D.name,A.file,sizeof D.name);
  t->d=D,t->top=r_top,t->pos=r_pos,t->saved=r_saved,t->stored=j_saved,t->sym=A.sym,t->pivot=A.sym_c;
  if(r_top)memcpy(t->h,r_h,r_top*sizeof(Doc));
  return D=(Doc){0},r_top=r_pos=0,1;
}
static void tb_wake(int i) {
  Tab *t=tabs+i;
  tb_i=i,D=t->d,t->d=(Doc){0},r_pos=t->pos,r_top=t->top,r_saved=t->saved,j_saved=t->stored;
  if(r_top)memcpy(r_h,t->h,r_top*sizeof(Doc));
  free(t->h),t->h=0,t->top=0;
  memcpy(A.file,D.name,sizeof D.name);
  A.sym_c=t->pivot,A.sym=t->sym,A.play=A.source_set=r_has=0,F.co=0,F.node=-1,f_gen++;
  u_view(&t->m.v,1),dirty_all();
}
static int tb_slot(void) {
  for(int id=0;;id++) {
    int i=0;while(i<tb_n && tabs[i].m.id!=id)i++;
    if(i==tb_n)return id;
  }
}
static int tb_unused(void) {
  return tb_n==1 && (!tabs || (!tabs->writing && !tabs->location)) && !D.rev && !r_top && !*A.file && !D.sel && D.ns==1 && CS.nl==1 &&
    CS.nf==1 && LY.kind==L_RASTER && LY.nk==1 && LY.k->c && empty(r_bounds(LY.k->c));
}
static int tb_enter(Tab t) {
  if (!tb_room()) return 0;
  if(tb_unused()) {
    doc_free(&D),t.m.id=tb_loading?t.m.id:tabs[0].m.id;
    tabs[0]=t,tb_wake(0);return 1;
  }
  if (!tb_park(1))return 0;
  if(!tb_loading)t.m.id=tb_slot();
  tabs[tb_n]=t,tb_n++,tb_wake(tb_n-1);
  return 1;
}
static int tb_open(Doc d) {
  d.rev=++r_seq;
  Tab t={.d=d,.saved=d.rev,.pivot={.5f*d.w,.5f*d.h}};
  if(tb_loading){
    t.m=tb_marks[tb_at],t.stored=d.rev,t.live=t.valid=1;
    if(!t.m.clean)t.saved=0;
  }
  return tb_enter(t);
}
static int tab_select(int i) {
  if ((unsigned)i>=(u32)tb_n)return 0;
  if(i==tb_i)return 1;
  if(!tb_park(1))return 0;
  return tb_wake(i),tb_list(),1;
}
static void tab_new(int w,int h,float fps,u32 bg) {
  if(!z_dim(w,h))return;
  int mode=i_mode;i_mode=1;
  tb_finish(),doc_begin(w,h),D.fps=fps,D.bg=bg,lay_new(L_RASTER,"Layer 1"),doc_end(1);
  i_mode=mode,tb_list();
}
static void tab_branch(Doc *src) {
  Tab t={.d=doc_copy(src),.pivot=A.sym_c,.sym=MIN(A.sym,src->ns-1)};
  if(!t.d.s)return toast("Not enough memory to duplicate the document");
  memset(&t.d.step,0,sizeof t.d.step);
  u_view(&t.m.v,0);t.d.rev=++r_seq;
  char base[sizeof t.d.name];
  snprintf(base,sizeof base,"%s",tab_name(tb_i));
  int n=(int)strlen(base),j=n;
  while(j && base[j-1]>='0' && base[j-1]<='9')j--;
  if (j<n && j && base[j-1]==' ')j--;else j=n;
  if(j>5 && !memcmp(base+j-5," copy",5))base[j-5]=0;
  for(int k=1;;k++) {
    const char *tail=k==1?" copy":u_f(" copy %d",k);
    i_stem(t.d.name,sizeof t.d.name-strlen(tail),u_f("%s.paint",base));strcat(t.d.name,tail);
    int i=0;while(i<tb_n && strcmp(t.d.name,tab_name(i)))i++;
    if(i==tb_n)break;
  }
  if(!tb_enter(t))doc_free(&t.d);else tb_list();
}
static void tab_duplicate(void) { tb_finish(),tab_branch(&D); }
static void tab_move(int a,int b) {
  if ((unsigned)a>=(u32)tb_n || (unsigned)b>=(u32)tb_n || a==b)return;
  Tab t=tabs[a];int d=a<b?1:-1;
  for(int i=a;i!=b;i+=d)tabs[i]=tabs[i+d];
  tabs[b]=t;
  if(tb_i==a)tb_i=b;else if(tb_i>=MIN(a,b)&&tb_i<=MAX(a,b))tb_i-=d;
  tb_list(),ui_dirty();
}
static int tab_close(int i,int discard) {
  if((unsigned)i>=(u32)tb_n)return 0;
  if(i==tb_i)tb_finish();
  if(tab_dirty(i) && discard!=1) {
    if(discard!=2 || !tb_room() || !tab_select(i))return 0;
    tabs[i].closing=D.rev,file_save(0);
    return 1;
  }
  if(!tb_room() || (i==tb_i && !tb_park(0)))return 0;
  fx_prune(),tb_forget(&tb_closed),tb_closed=tabs[i];
  int id=tb_closed.m.id;
  memmove(tabs+i,tabs+i+1,sizeof(Tab)*(tb_n-i-1));tabs[--tb_n]=(Tab){0};
  if(!tb_n) {
    tb_n=1,tb_i=0;
    if(!doc_new(ui.big?900:1280,ui.big?1200:960)) {
      tabs[0]=tb_closed,tb_closed=(Tab){0},tb_wake(0);
      return 0;
    }
    *A.file=0,r_saved=j_saved=A.sym=A.play=r_has=0,F.co=0,F.node=-1,f_gen++;
    u_view(0,1);
  } else if(i==tb_i)tb_wake(MIN(i,tb_n-1));
  else if(i<tb_i)tb_i--;
  tb_list(),host_store(tb_key(id),0,0),ui_dirty();
  return 1;
}
static int tab_reopen(int run) {
  if(!tb_closed.d.s)return 0;
  if(!run)return 1;
  tb_closed.writing=tb_closed.stored=tb_closed.live=tb_closed.valid=tb_closed.closing=0;
  if(!tb_enter(tb_closed))return 0;
  tb_closed=(Tab){0},tb_list();
  return 1;
}
static u32 tb_begin_save(void) {
  static u32 seq;
  if(!tb_room())return 0;
  Tab *t=tabs+tb_i;
  if(t->writing) {
    if(t->version!=t->closing)t->closing=0;
    return toast("A save is already in progress"),0;
  }
  if(!++seq)seq++;
  return t->version=D.rev,t->writing=seq;
}
static int tb_saved(u32 id,int ok,const char *path) {
  if(!id)return 0;
  FR(i,tb_n)if(tabs[i].writing==id) {
    Tab *t=tabs+i;
    Doc *d=i==tb_i?&D:&t->d;
    u32 rev=t->version;
    int close=t->closing && t->closing==rev && d->rev==rev;
    t->writing=t->closing=0;
    if(!ok)return 0;
    t->location=id;
    if(i==tb_i)r_saved=rev;else t->saved=rev;
    if(path && *path) {
      const char *s=path+strlen(path);
      while(s>path && s[-1]!='/' && s[-1]!='\\')s--;
      char name[sizeof A.file]={0};
      i_stem(name,sizeof name,s);
      if(strcmp(i==tb_i?A.file:d->name,name)) {
        memcpy(d->name,name,sizeof name);
        if(i==tb_i)memcpy(A.file,name,sizeof name),j_saved=~0u;
        else t->stored=~0u;
        FR(j,i==tb_i?r_top:t->top)memcpy((i==tb_i?r_h:t->h)[j].name,name,sizeof name);
      }
    }
    if(close)return tab_close(i,1),0;
    tb_list(),ui_dirty();
    return i+1;
  }
  return 0;
}
static int tb_read(const u8 *p,int n) {
  if(n<16+(int)sizeof(TabMark)||n>1048576||memcmp(p,"PTMTAB01",8)||
      (n-16)%sizeof(TabMark)||crc(p,n-4)!=i2_word(p+n-4,4,0))return 0;
  int count=(n-16)/sizeof(TabMark),want=i2_word(p+8,4,0);
  if((unsigned)want>=(u32)count)return 0;
  TabMark *t=malloc(count*sizeof *t);
  if(!t)return 0;
  memcpy(t,p+12,count*sizeof *t);
  u8 used[8192]={0};
  FR(i,count){
    TabView v=t[i].v;
    u32 id=t[i].id;
    if (id>65535 || used[id/8]&(1<<(id%8)))return free(t),0;
    used[id/8]|=1<<(id%8);
    if(!(isfinite(v.z+v.rot+v.c.x+v.c.y) && v.z>=.00001f && v.z<=65536 &&
         fabsf(v.c.x)<1e7f && fabsf(v.c.y)<1e7f && fabsf(v.rot)<1e4f &&
         (unsigned)v.ng[0]<=16 && (unsigned)v.ng[1]<=16 && (unsigned)v.tf0<=1e6)) t[i].v=(TabView){0};
  }
  free(tb_marks),tb_marks=t,tb_want=t[want].id,tb_pending=count;
  return 1;
}
API(app_recover) const char *app_recover(int i) {
  if(!tb_pending)return !i?"autosave":0;
  if((unsigned)i<(u32)tb_pending)return tb_at=i,tb_key(tb_marks[i].id);
  tb_loading=1;
  if(tabs)FR(k,tb_n)if(tabs[k].m.id==tb_want){tab_select(k);break;}
  free(tb_marks),tb_marks=0,tb_loading=tb_pending=0;
  return 0;
}
static int tb_load(const u8 *p,int n) {
  tb_loading=!!tb_pending;
  int ok=autosave_load(p,n);
  tb_loading=0;
  if(ok && tb_pending)toast("Restored your workspace");
  return ok;
}
