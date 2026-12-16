static const Fmt *const i_sets[] = {project_fmts, psd_fmts, studio_fmts, layers_fmts, vector_fmts, pdf_fmts, odg_fmts, movie_fmts, image_fmts, abr_fmts, kpp_fmts, color_fmts, library_fmts, type_fmts};
static const Fmt *fmt_at(int i) { FR(s, LEN(i_sets)) for (const Fmt *f = i_sets[s]; f->ext; f++) if ((!(f->flags & FM_HOST) || (host_codec && host_codec(f->ext,0,0,0))) && !i--) return f; return 0; }
static int i_ext(const char *list, const char *name) {
  const char *dot = strrchr(name, '.'); int n = dot ? (int)strlen(++dot) : 0;
  for (const char *p = list; n && *p; p += strcspn(p, " "), p += *p == ' ') { int i = 0; while (i < n && p[i] == (dot[i] | 32)) i++; if (i == n && (p[i] == ' ' || !p[i])) return 1; }
  return 0;
}
static u32 i_saving;
static const char *i_title;
static int i_failed;
static const char *i_placing;
static int as_image(void) { return i_mode >= 2 && i_mode <= 5; }
static void file_pick(int as_layer) { i_mode = as_layer >= 3 ? as_layer : as_layer + 1, host_open(); }
static void i_stem(char *s, int n, const char *b) {
  const char *dot = strrchr(b, '.'); int w = dot && dot != b ? (int)(dot - b) : (int)strlen(b);
  if (w >= n) { w = n - 1; while (w && (b[w] & 192) == 128) w--; }
  memcpy(s, b, w), s[w] = 0;
}
#include "tabs.h"
#include "embed.h"
static int i_load(const char *name, const u8 *d, int n) {
  i_opened=0;
  if (!name || n <= 0 || n > MEM_MAX || !d) return toast("Cannot open this file"), 0;
  if (*name == 1) return !strcmp(name+1,"faces") ? fo_restore(d,n) : !strcmp(name+1,"tabs") ? tb_read(d,n) : !strcmp(name + 1, "autosave") ? tb_load(d, n) : !strcmp(name + 1, "library") && lib_load(d, n);
  const char *b = name + strlen(name); while (b > name && b[-1] != '/' && b[-1] != '\\') b--;
  i_failed = j_lost = 0;
  int project = i_ext("paint ptm", b) || (n >= 41 && !memcmp(d, "\211PNG\r\n\032\n", 8) && !memcmp(d + 37, "ptMD", 4));
  i_placing=i_mode==7?b:0;
  int embedded=!project && i_embedded(d,n);
  i_placing=0;
  const Fmt *f;
  for (int pass=0; !embedded && !i_failed && io_ok() && pass<2; pass++) for (int i=0; io_ok() && (f=fmt_at(i)); i++) {
    if (!f->load || i_ext(f->ext, b) == pass) continue;
    if ((project && i) || (i_mode == 6 ? !(f->flags & FM_FONT) : i_mode >= 3 && !(f->flags & (FM_IMAGE | FM_ANIM | FM_PROJECT | FM_VECTOR)))) continue;
    i_placing = i_mode==7 || (as_image() && (f->flags & (FM_PROJECT | FM_VECTOR | FM_ANIM))) ? b : 0;
    int ok = f->load(b, d, n); i_placing = 0;
    if (!ok) continue;
    embedded=1; break;
  }
  if (i_failed) return i_mode=0,1;
  if (embedded) {
    if (i_opened) { i_stem(A.file, sizeof A.file, b); r_saved = j_lost ? 0 : D.rev; }
    if (i_mode==1)tb_list();
    i_mode = 0;
    if (!j_lost) toast(b);
    return j_lost = 0, ui_dirty(), 1;
  }
  return i_mode = 0, toast("This file type is not supported, or the file is damaged"), 0;
}
static int file_open(const char *name,const u8 *d,int n) {
  int r=io_begin(n)?i_load(name,d,n):0;
  if(io_end())return r;
  i_opened=i_mode=0;
  return toast("File too large for available memory"),-1;
}
static void i_save(int i) {
  const Fmt *f = fmt_at(i); Buf b = {0}; char name[128]; if (!f || !f->save) return;
  int gz=A.embed && f->save==vg_zip;
  if ((gz?vg_save(&b):f->save(&b)) && b.n > 0 && b.cap >= 0 && io_ok()) {
    snprintf(name, sizeof name, "%s.%.*s", !i && i_title?i_title:tab_name(tab_index()), (int)strcspn(f->ext, " "), f->ext);
    for (char *p = name; *p; p++) if ((u8)*p < 32 || strchr("<>:\"/\\|?*", *p)) *p = '_';
    int ok=i_attach(&b,f,name);
    if (ok && gz) {
      Buf v=b;b=(Buf){0};
      put(&b,"\x1f\x8b\x08\0\0\0\0\0\0\xff",10),zlib(&b,v.p,v.n,1),put32(&b,crc(v.p,v.n)),put32(&b,v.n),free(v.p);
      ok=b.cap>=0;
    }
    if(!ok || !io_ok()) {
      free(b.p),tb_saved(i_saving,0,0);
      return toast("Could not attach project. Try saving a Paint project");
    }
    if(!i && j_saved!=D.rev)j_store();
    if(io_ok())host_save(name,b.p,b.n);
  } else {
    tb_saved(i_saving,0,0);
    toast("Could not export this document in that format");
  }
  free(b.p);
}
static void file_save(int i) {
  ras_commit(),f_finish();
  if(!i && !(i_saving=tb_begin_save()))return;
  if(io_begin(0))i_save(i);
  if(!io_end()) {
    tb_saved(i_saving,0,0);
    toast("Not enough memory to export. Try a smaller size");
  }
  i_saving=0;
}
static void file_saveas(const char *name) { i_title=name,file_save(0),i_title=0; }
static Doc i_old;
static void doc_begin(int w, int h) {
  ras_commit(), vec_cancel(), f_finish(), i_old = D;
  D=(Doc){.w=w,.h=h,.fps=24,.bg=~0u};
  if(!z_dim(w,h) || !(D.s=calloc(1,sizeof(Sym)))) {io_limit();return;}
  D.ns=1,strcpy(CS.name,"Scene 1"),CS.nf=1;
}
static void i_fit(Cel *c,M m,int shift) {
  if (c->ns) {
    FR(i,c->ns) {
      Shape *s=c->s+i;
      s->m=mul(m,s->m);
      if (s->kind==S_SYM) s->sym+=shift,s->m=mul(s->m,inv(m));
    }
  }
  if (m.a==1 && !m.e && !m.f && GRID(c)==(u32)(TW | TH<<16)) return;
  Cel *b=cel_new();if(!b)return;
  int gw=GRID(c)&65535;
  if (!c->ns && r_int(m)) {
    FR(i,gw*(int)(GRID(c)>>16)) if (c->t[i]) {
      int x=i%gw*TS+(int)m.e,y=i/gw*TS+(int)m.f;
      if (!(x%TS || y%TS)) b->t[y/TS*TW+x/TS]=r_ref(c->t[i]);
      else r_stamp(b,&(Surf){c->t[i]->px,TS,TS},x,y,255,0,0);
    }
  } else if (!c->ns) {
    R r=isect(CANVAS,RR(r_bbox(m,r_bounds(c)),2));
    if (!empty(r)) {
      Surf s=r_surf(r.x1-r.x0,r.y1-r.y0);
      m.e-=r.x0,m.f-=r.y0;
      cel_draw(c,m,1,&s),r_stamp(b,&s,r.x0,r.y0,255,0,0),free(s.p);
    }
  }
  Tile **t=c->t;c->t=b->t,b->t=t,cel_free(b);
}
static int i_group(Doc *d,const char *name) {
  int shift=D.ns-1,w=d->w,h=d->h,masks=0,layers=1,ok=1,n=0;
  Sym *s=d->s;
  struct JMap map={0};
  Cel **a=0;
  FR(i,d->ns) {
    layers+=s[i].nl;
    FR(j,s[i].nl) {
      Layer *l=s[i].l+j;
      if (!i && l->depth>=32) ok=0;
      masks+=!!l->mask;
      FR(k,l->nk) {
        Cel *c=l->k[k].c;
        if (!c) continue;
        int *id=j_at(&map,(uintptr_t)c);
        if(!id || (!*id && !R_PUSH(a,n,c)))return free(a),free(map.s),0;
        *id=1;
      }
    }
  }
  free(map.s);
  FR(i,D.ns) layers+=D.s[i].nl;
  if (!ok || shift+d->ns>16384 || layers>=65536 || (int64_t)masks*D.w*D.h>MEM_MAX/2 ||
      (int64_t)n*(TW*TH+4)*sizeof(Tile *)>=MEM_MAX/4) return free(a),0;
  float scale=MIN(1.f,MIN((float)D.w/w,(float)D.h/h));
  M m={scale,0,0,scale,floorf((D.w-scale*w)*.5f+.001f),floorf((D.h-scale*h)*.5f+.001f)};
  M mi=inv(m);
  int fit=D.w!=w || D.h!=h;
  if (fit || shift) {
    for(int i=0;i<n && io_ok();i++)i_fit(a[i],m,shift);
    if (fit) FR(i,d->ns) FR(j,s[i].nl) {
      Layer *l=s[i].l+j;
      r_xfmask(&l->mask,w,h,m);
      FR(k,l->nk) l->k[k].m=mul(mul(m,l->k[k].m),mi);
    }
  }
  if (d->ns>1) {
    if(!resize_array(&D.s,shift+d->ns,sizeof(Sym)))return free(a),0;
    memcpy(D.s+D.ns,s+1,sizeof(Sym)*(d->ns-1)),D.ns=shift+d->ns,d->ns=1;
  }
  if (d->bg>>24) {
    Layer *l=lay_new(L_VECTOR,"Paper");
    if(!l)return free(a),0;
    l->lock=l->depth=1;
    Cel *c=l->k->c;
    if(!(c->s=malloc(sizeof(Shape))))return free(a),0;
    c->ns=1;
    Node nodes[]={{0,0},{w,0},{w,h},{0,h}};
    *c->s=(Shape){.kind=S_PATH,.closed=1,.m=m,.alpha=1,.fill={.kind=P_SOLID,.c={d->bg}},.n=r_dup(nodes,sizeof nodes),.nn=4};
    if(!c->s->n)return free(a),0;
    vec_cache(c);
  }
  D.lay=CS.nl+(d->cur?s->nl-1:d->lay);
  FR(j,s->nl) s->l[j].depth++;
  if(!resize_array(&CS.l,CS.nl+s->nl+1,sizeof(Layer)))return free(a),0;
  memcpy(CS.l+CS.nl,s->l,s->nl*sizeof(Layer)),CS.nl+=s->nl,s->nl=0;
  Layer *g=CS.l+CS.nl++;
  *g=(Layer){.kind=L_FOLDER,.op=255,.vis=1,.open=1};
  i_stem(g->name,sizeof g->name,name?name:"Placed");
  if (s->nf>CS.nf) {
    int old=CS.nf;
    CS.nf=s->nf;
    if (!D.cur && old==1) D.fps=d->fps,v_assign(d->timing),d->timing=0;
    else timeline_splice(old,s->nf-old);
  }
  if (fit) FR(i,n) if (a[i]->ns) vec_cache(a[i]);
  free(a);if(!io_ok())return 0;
  A.play=r_has=0,F.co=0,F.node=-1,f_gen++,dirty_all();
  return 1;
}
static int i_commit(Doc old,int ok) {
  if(!ok || !io_ok())return doc_free(&D),D=old,0;
  memcpy(old.name,A.file,sizeof old.name);
  r_record(old),D.rev=++r_seq,dirty_all();
  return 1;
}
static void doc_end(int ok) {
  Doc d=D;D=i_old,i_old=(Doc){0};
  ok=ok && io_ok() && d.s && d.ns && d.s->nl;
  if(ok && io.depth && (uint64_t)d.w*d.h*4>io_left())ok=io_limit();
  if(!ok)return doc_free(&d);
  if(i_mode==7) {
    Doc old=D;
    D=doc_copy(&old);
    if(!i_commit(old,D.s && i_group(&d,i_placing)))i_failed=1,toast("Group too large. Try opening as a document");
    return doc_free(&d);
  }
  if(i_placing) {
    Doc old=D;D=d;
    Img m=i2_flat();doc_free(&D),D=old;
    if(!img_place(i_placing,&m))toast("Could not place this image"),j_lost=1;
    return;
  }
  if(i_mode==1 || tb_loading) {
    if(!(i_opened=tb_open(d)))doc_free(&d),i_failed=1;
    return;
  }
  Doc old=D;D=d;
  if(!i_commit(old,1))return;
  if(tabs)tb_detach(tabs+tb_i);
  r_has=0,A.sym_c=(V){D.w*.5f,D.h*.5f},A.play=A.sym=0;
  *A.file=0,A.source_set=0,F.co=0,F.node=-1,f_gen++,i_opened=1;
}
static Layer *lay_new(int kind,const char *name) {
  if(!D.s || !io_ok())return 0;
  Sym *s=&CS;
  if(s->nl>=65536 || !GROW(s->l,s->nl))return io_limit(),(Layer *)0;
  Layer *l=s->l+s->nl;
  *l=(Layer){.kind=kind,.op=255,.vis=1,.open=1,.nk=kind!=L_FOLDER};
  if(l->nk) {
    if(!(l->k=malloc(sizeof(Key))))return 0;
    *l->k=(Key){.c=cel_new(),.m=ID,.alpha=1};
    if(!l->k->c)return free(l->k),(Layer *)0;
  }
  snprintf(l->name,sizeof l->name,"%s",name);
  return s->nl++,l;
}
static int img_place(const char *name,Img *m) {
  i_opened=0;
  if(!m->p || !z_dim(m->w,m->h) || !io_ok())return free(m->p),m->p=0,0;
  if(i_mode>=3 && i_mode<=5)return lib_image(i_mode,name,m);
  int fresh=i_mode==1 || i_mode==7;
  if(!i_mode && D.ns==1 && CS.nl==1 && CS.nf==1 && LY.kind==L_RASTER && LY.nk<=1) {
    Cel *c=LY.nk?LY.k->c:0;fresh=!c || (!c->ns && empty(r_bounds(c)));
  }
  char s[24];i_stem(s,sizeof s,name);
  Doc old={0};
  if(fresh)doc_begin(m->w,m->h),D.bg=0;
  else ras_commit(),f_finish(),old=doc_copy(&D);
  Layer *l=(fresh||old.s)?lay_new(L_RASTER,*s?s:"Layer"):0;
  if(l) {
    D.lay=CS.nl-1;
    cel_blit(l->k->c,m,(D.w-m->w)/2,(D.h-m->h)/2);
  }
  free(m->p),m->p=0;
  if(!fresh)return old.s && i_commit(old,!!l);
  if(i_mode==7)i_placing=name;
  doc_end(!!l),i_placing=0;
  return l && io_ok();
}
static int doc_slice(int w,int h,int gap,int margin,int count,int by_col) {
  if (!z_dim(w,h) || (unsigned)gap > IMG_MAX || (unsigned)margin > IMG_MAX) return 0;
  int nx = (D.w-2*margin+gap)/(w+gap), ny = (D.h-2*margin+gap)/(h+gap);
  if (nx < 1 || ny < 1 || count < 0 || count > nx*ny) return 0;
  if (!count) count = nx*ny;
  if (count > 65535) return toast("Too many frames in this sheet"),0;
  ras_commit(), f_finish();
  u32 bg = D.bg; D.bg = 0; Img m = i2_flat(); D.bg = bg;
  if (!m.p) return 0;
  Img cell = i2_img(w,h); if (!cell.p) return free(m.p),0;
  float fps = D.fps;
  doc_begin(w,h); if(!D.s)return doc_end(0),free(cell.p),free(m.p),0;
  CS.nf = count, D.fps = fps;
  Layer *l = lay_new(L_RASTER,"Sprites"); Key *keys = calloc(count,sizeof *keys);
  if (!l||!keys) return doc_end(0),free(keys),free(cell.p),free(m.p),0;
  cel_free(l->k->c),free(l->k),l->k = keys,l->nk = 0;
  int ok = 1;
  FR(i,count) {
    int x = margin+(by_col ? i/ny : i%nx)*(w+gap), y = margin+(by_col ? i%ny : i/nx)*(h+gap);
    FR(j,h) memcpy(cell.p+j*w,m.p+(y+j)*m.w+x,w*4);
    keys[i] = (Key){.f=i,.c=cel_new(),.m=ID,.alpha=1}, l->nk++;
    if(!keys[i].c){ok=0;break;}
    cel_blit(keys[i].c,&cell,0,0);
    if (j_full()) { ok = 0; break; }
  }
  return free(cell.p),free(m.p),doc_end(ok),ok && (D.bg=bg,1);
}

static void app_licence(void) {
  static const char text[] =
    "MIT License\n"
    "\n"
    "Paint\n"
    "Copyright (c) 2026 computatorium\n"
    "\n"
    "SAI 1 file format constants documented by Wunkolo\n"
    "https://github.com/Wunkolo/libsai\n"
    "Copyright (c) 2017-2023 Wunkolo\n"
    "\n"
    "Clip Studio file schema derived from the clipparse blank document\n"
    "https://github.com/wamsoft/clipparse\n"
    "Copyright (c) 2026 wamsoft\n"
    "\n"
    "Permission is hereby granted, free of charge, to any person obtaining a copy\n"
    "of this software and associated documentation files (the \"Software\"), to deal\n"
    "in the Software without restriction, including without limitation the rights\n"
    "to use, copy, modify, merge, publish, distribute, sublicense, and/or sell\n"
    "copies of the Software, and to permit persons to whom the Software is\n"
    "furnished to do so, subject to the following conditions:\n"
    "\n"
    "The above copyright notice and this permission notice shall be included in all\n"
    "copies or substantial portions of the Software.\n"
    "\n"
    "THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR\n"
    "IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,\n"
    "FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE\n"
    "AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER\n"
    "LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,\n"
    "OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE\n"
    "SOFTWARE.\n"
    "\n"
    "The WebP reader uses the standardized VP8 bitstream constants in RFC 6386\n"
    "https://www.rfc-editor.org/rfc/rfc6386\n"
    "\n"
    "SVG colors follow CSS Color Module Level 4\n"
    "https://www.w3.org/TR/css-color-4/\n" BUNDLED_LICENCE;
  host_save("Paint-Licences.txt",text,sizeof text-1);
}
