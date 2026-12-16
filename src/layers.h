static int j_styles(const u8 *data,int n,const char *root,Buf ids) {
  char file[256]; snprintf(file,sizeof file,"%s/annotations/layerstyles.asl",root);
  int size=0; u8 *p=zip_get(data,n,file,&size);
  if (!p || size<16 || memcmp(p,"\0\2" "8BSL\0\3",8)) return free(p),io_ok();
  Rd r={p,size,8},patterns=p_read(&r,0); int count=rd32b(&r);
  JLook *ref=(JLook *)ids.p; struct JMap index={0}; int ok=1;
  FR(i,ids.n/(int)sizeof *ref) {
    int *at=j_at(&index,crc(ref[i].id,36)|1u); if (!at) { ok=0;break; }
    ref[i].next=*at,*at=i+1;
  }
  for (int i=0;ok && i<count && i<10000 && !r.err && io_ok();i++) {
    Rd q=p_read(&r,0); if (q.n<32 || rd32b(&q)!=16) continue;
    int cap=MIN(2048,q.n/5+2); PDesc *d=calloc(cap,sizeof *d); if (!d) { ok=0;break; }
    if (pe_desc(&q,d,d+cap,"Objc",0) && d->end<d+cap && rd32b(&q)==16 && pe_desc(&q,d->end,d+cap,"Objc",0)) {
      const char *id=pe_str(d,"Idnt"); const PDesc *fx=pe_get(d->end,"Lefx");
      if (fx && strlen(id)==36) {
        LayerStyle s=ls_default(); int found=0;
        s.mute=!pe_val(fx,"masterFXSwitch",1);
        for (const PDesc *v=fx+1;v<fx->end;v=v->end) found|=pe_import(&s,v,patterns);
        if (found) for (int j=j_get(&index,crc(id,36)|1u);j;j=ref[j-1].next)
          if (!memcmp(id,ref[j-1].id,36)) ls_set(CS.l+ref[j-1].layer,&s);
      }
    }
    free(d);
  }
  return free(p),free(index.s),ok && io_ok();
}
static void ase_name(Rd *r, char *s, int n) {
  const u8 *p = rdn(r, n);
  if (s) { int k = p ? MIN(n, 23) : 0; if (k) memcpy(s, p, k); s[k] = 0; }
}
static int ase_code(const u8 *map, int n, int mode) { FR(i, n) if (map[i] == mode) return i; return 0; }
static const u8 ase_modes[] = {B_NORMAL,B_MULTIPLY,B_SCREEN,B_OVERLAY,B_DARKEN,B_LIGHTEN,B_DODGE,B_BURN,B_HARD,B_SOFT,B_DIFF,B_EXCLUDE,B_HUE,B_SAT,B_COLOR,B_LIGHT,B_LUMI,B_SUB,B_DIVIDE};
typedef struct { u8 *p; int w, h, n, flags; } ASet;
typedef struct { int bg, tile, seen, order, x, y, link, source; } AInfo;
typedef struct { int ch, trans, flags, nf, ns; u32 pal[256]; AInfo *info; ASet *sets; const u8 *p; u64 mem; Buf tags,aux; int tag,tagend,slice,ncol,mutable; } ARead;
static int ase_tags(ARead *a, Rd r) {
  int n=rd16(&r); rdn(&r,8);
  if (n>(r.n-r.i)/19 || n>65535-(int)(a->tags.n/sizeof(TimelineTag))) return 0;
  a->tag=a->tags.n/sizeof(TimelineTag),a->tagend=a->tag+n;
  FR(i,n) {
    TimelineTag t={0}; t.first=rd16(&r),t.last=rd16(&r),t.dir=rd8(&r),t.repeat=rd16(&r); rdn(&r,6);
    t.color=rd32(&r)|0xff000000; int len=rd16(&r); const u8 *s=rdn(&r,len); if (!s) return 0;
    int k=MIN(len,63); while (k>0 && k<len && (s[k]&192)==128) k--;
    memcpy(t.name,s,k);
    t.first=MIN(t.first,a->nf-1),t.last=CL(t.last,t.first,a->nf-1),t.dir&=3;
    put(&a->tags,&t,sizeof t);
  }
  return !r.err && a->tags.cap>=0;
}
static void ase_meta(ARead *a, Rd r, int type) {
  if (type==0x2020 && a->tag<a->tagend) {
    TimelineTag *t=(TimelineTag *)a->tags.p+a->tag++;
    int f=rd32(&r); if (f&1) rdn(&r,rd16(&r));
    if (f&2) { u32 c=rd32(&r); if (!r.err) t->color=c; }
    return;
  }
  if (type!=0x2018) a->tagend=0;
  int keep=type==0x2022 || (type==0x2020 && a->slice);
  a->slice=type==0x2022;
  if (keep && r.n<V_MAX-a->aux.n-6 && v_aux((Rd){r.p-6,r.n+6},a->nf,0,0,0)) {
    put(&a->aux,r.p-6,r.n+6);
  }
}
static int ase_send(Buf *b,VClock *c,int *count,int nl,struct JMap *links) {
  if (!c) return 1;
  if (c->nt) {
    int start=b->n; put32(b,0),put16(b,0x2018),put16(b,c->nt),put(b,0,8);
    FR(i,c->nt) {
      TimelineTag *t=v_tags(c)+i;
      put16(b,t->first),put16(b,t->last),put8(b,t->dir),put16(b,t->repeat),put(b,0,6);
      put32(b,t->color&0xffffff),put16(b,strlen(t->name)),put(b,t->name,strlen(t->name));
    }
    i2_put32(b,start,b->n-start),(*count)++;
    FR(i,c->nt) put32(b,14),put16(b,0x2020),put32(b,2),put32(b,v_tags(c)[i].color),(*count)++;
  }
  Rd r={v_extra(c),c->extra};
  while (r.i<r.n) {
    int len=rd32(&r),type=rd16(&r); const u8 *p=rdn(&r,len-6); if (!p) return 0;
    if (type==2) {
      int layer=i2_word(p+4,2,0),f=i2_word(p+6,4,0);
      if (layer<nl) { int *slot=j_at(links,f*nl+layer+1);if (!slot) return 0;*slot=-1; }
    } else if (type==1) continue;
    else if (type) put(b,p-6,len),(*count)++;
    else if (b->cap>=0 && b->n>=44 && len>=18) memcpy(b->p+32,p,12); else return 0;
  }
  return b->cap>=0;
}
static int ase_palette(ARead *a, Rd r, int type) {
  if (type == 0x2019) {
    u32 n=rd32(&r); a->ncol=MIN(n,256u); int i = rd32(&r), hi = rd32(&r); rdn(&r, 8);
    if (i < 0 || hi < i || hi > 65535) return 0;
    for (; i <= hi && !r.err; i++) {
      int f = rd16(&r); u32 c = rd32(&r); if (i < 256) a->pal[i] = c;
      if (f & 1) ase_name(&r, 0, rd16(&r));
    }
  } else {
    int n = rd16(&r), i = 0;
    FR(j, n) {
      i += rd8(&r); int m = rd8(&r); if (!m) m = 256;
      if (m > 256 - i) return 0;
      FR(k, m) {
        u32 v = 0xff000000;
        FR(t, 3) { int b = rd8(&r); v |= (type == 17 ? b * 255 / 63 : b) << (8 * t); }
        a->pal[i++] = v;
      }
    }
  }
  return !r.err;
}
static int ase_colors(ARead *a,Rd chunks,int count,int frame) {
  int modern=0,legacy=0;
  Rd r=chunks;
  FR(i,count) {
    int len=rd32(&r),type=rd16(&r); if (len<6) return 0;
    Rd q={rdn(&r,len-6),len-6}; if (!q.p) return 0;
    if (type==0x2019) {
      if (!ase_palette(a,q,type)) return 0;
      modern=1;
      if (len<=V_MAX-a->aux.n-4 && v_aux((Rd){q.p-6,len},a->nf,0,0,0)) {
        if (frame) put32(&a->aux,len+4),put16(&a->aux,1),put32(&a->aux,frame),put(&a->aux,q.p,q.n);
        else put(&a->aux,q.p-6,len);
      }
    } else if (type==4 || type==17) legacy=1;
  }
  if (legacy && !modern) {
    r=chunks;
    FR(i,count) {
      int len=rd32(&r),type=rd16(&r); Rd q={rdn(&r,len-6),len-6};
      if ((type==4 || type==17) && !ase_palette(a,q,type)) return 0;
    }
    int nc=i2_word(a->p+32,2,0); if (nc<1 || nc>256) nc=256;
    if (a->aux.n<=V_MAX-30-6*nc) {
      put32(&a->aux,26+6*nc+4*!!frame),put16(&a->aux,frame?1:0x2019);
      if (frame) put32(&a->aux,frame);
      put32(&a->aux,nc),put32(&a->aux,0),put32(&a->aux,nc-1),put(&a->aux,0,8);
      FR(i,nc) put16(&a->aux,0),put32(&a->aux,a->pal[i]);
    }
  }
  if (frame && (legacy || modern)) a->mutable=1;
  return a->aux.cap>=0;
}
typedef struct { ARead a; Rd events; u16 table[512]; int epoch,nl; struct JMap link; } AWrite;
static int ase_events(AWrite *w,Buf *b,int frame,AInfo *list,int *count) {
  Rd *r=&w->events; ARead *a=&w->a; int build=0;
  while (r->i<r->n) {
    int len=rd32(r),type=rd16(r); Rd q={rdn(r,len-6),len-6};
    if (!q.p) return 0;
    if (type==1 || type==2) {
      int f=rd32(&q);
      if (f>frame) { r->i-=len;break; }
      if (type==2) {
        int i=rd16(&q),source=rd32(&q);
        if (i<w->nl) list[i].source=source+1;
        continue;
      }
      put32(b,len-4),put16(b,0x2019),put(b,q.p+4,q.n-4),(*count)++;
    } else if (type!=0x2019) continue;
    if (a->ch==1) {
      if (!ase_palette(a,q,0x2019)) return 0;
      build=1,w->epoch=frame;
    }
  }
  if (build) {
    memset(w->table,0,sizeof w->table);
    FR(i,a->ncol) if (i!=a->trans) {
      u32 k=premul(a->pal[i])*2654435761u>>23;
      while (w->table[k]) k=(k+1)&511;
      w->table[k]=i+1;
    }
  }
  return b->cap>=0;
}
static int ase_pack(AWrite *w,Img m,int bg) {
  ARead *a=&w->a; u8 *d=(u8 *)m.p;
  if (a->ch==4) return 1;
  FR(i,m.w*m.h) {
    u32 c=m.p[i];
    if (a->ch==2) {
      if (CH(c,0)!=CH(c,1) || CH(c,0)!=CH(c,2)) return 0;
      *d++=c,*d++=c>>24;
    } else {
      c=premul(c);
      if (!c && !bg) { *d++=a->trans;continue; }
      if (bg && a->trans<a->ncol && premul(a->pal[a->trans])==c) { *d++=a->trans;continue; }
      u32 k=c*2654435761u>>23;
      while (w->table[k] && premul(a->pal[w->table[k]-1])!=c) k=(k+1)&511;
      if (!w->table[k]) return 0;
      *d++=w->table[k]-1;
    }
  }
  return 1;
}
static int ase_tiles(ARead *a, Rd r) {
  rd32(&r); int flags = rd32(&r), num = rd32(&r), w = rd16(&r), h = rd16(&r);
  if (!z_dim(w, h) || num < 1 || (u64)num * w * h > PIX_MAX || a->ns >= 4096) return 0;
  rdn(&r, 16), ase_name(&r, 0, rd16(&r)); if (flags & 1) rdn(&r, 8);
  ASet *p = realloc(a->sets, (a->ns + 1) * sizeof(ASet)); if (!p) return 0;
  a->sets = p, p += a->ns++, *p = (ASet){0, w, h, num, flags};
  if (flags & 2) {
    int n = rd32(&r), len = 0, need = w * h * num * a->ch; const u8 *data = rdn(&r, n);
    if (!data || (a->mem += need) > MEM_MAX || !(p->p = z_inflate(data, n, 0, &len, need)) || len != need) return 0;
  }
  return !r.err;
}
static int ase_layer(ARead *a, Rd r) {
  int flags = rd16(&r), kind = rd16(&r), depth = rd16(&r), group = kind == 1; rdn(&r, 4);
  int blend = rd16(&r), op = rd8(&r); rdn(&r, 3);
  char name[24]; ase_name(&r, name, rd16(&r));
  if (kind > 2 || depth > 99 || CS.nl >= 10000 || (CS.nl + 1) * a->nf > (1 << 25) || (depth && (!CS.nl || depth > CS.l[CS.nl-1].depth + (CS.l[CS.nl-1].kind == L_FOLDER)))) return 0;
  if (!group && (a->mem += TW * TH * sizeof(Tile *)) > MEM_MAX / 2) return 0;
  AInfo *t = &a->info[CS.nl]; t->bg = flags & 8, t->tile = kind == 2 ? (int)rd32(&r) : -1, t->order = CS.nl, t->link = CS.nl;
  if (r.err) return 0;
  int mode = blend < LEN(ase_modes) ? ase_modes[blend] : B_NORMAL;
  if (!(a->flags & 1)) op = 255;
  if (group && !(a->flags & 2)) mode = B_PASS, op = 255;
  Layer *l = j_lay(group ? L_FOLDER : L_RASTER, name, depth, mode, op, flags & 1);
  if (!l) return 0;
  return l->open = !(flags & 32), l->lock = !(flags & 2), l->alock = !!t->bg, 1;
}
static int ase_image(ARead *a, Cel *c, Rd r, AInfo t, int type, int X, int Y) {
  int w = rd16(&r), h = rd16(&r), ch = a->ch, map = type == 3;
  if (!z_dim(w, h)) return 0;
  u32 id = 0, fx = 0, fy = 0, fd = 0;
  ASet set = {.w=1, .h=1};
  if (map) {
    if (t.tile < 0 || t.tile >= a->ns || !(set = a->sets[t.tile]).p || rd16(&r) != 32) return 0;
    id = rd32(&r), fx = rd32(&r), fy = rd32(&r), fd = rd32(&r), rdn(&r, 10);
  }
  int need = w * h * (map ? 4 : ch), len = 0; u8 *own = 0;
  const u8 *p = type ? (own = z_inflate(r.p + r.i, r.n - r.i, 0, &len, need)) : rdn(&r, need);
  if (!p || r.err || (type && len != need)) return free(own), 0;
  int right = MIN(D.w, X + w * set.w), bottom = MIN(D.h, Y + h * set.h);
  for (int y = MAX(0, Y); y < bottom; y++) {
    u32 *d = 0; int j = y - Y;
    for (int x = MAX(0, X); x < right; x++) {
      int i = x - X; const u8 *q;
      if (!(x % TS)) d = 0;
      if (map) {
        u32 z = i2_word(p + ((j / set.h) * w + i / set.w) * 4, 4, 0), k = z & id;
        if ((set.flags & 4 ? !k : z == ~0u) || k >= (u32)set.n) continue;
        int u = i % set.w, v = j % set.h;
        if (z & fx) u = set.w - u - 1;
        if (z & fy) v = set.h - v - 1;
        if (z & fd) { int b = u; u = v, v = b; if (u >= set.w || v >= set.h) continue; }
        q = set.p + ((k * set.h + v) * set.w + u) * ch;
      } else q = p + (j * w + i) * ch;
      u32 color = ch == 4 ? i2_word(q, 4, 0) : ch == 2 ? RGBA(*q, *q, *q, q[1]) : !t.bg && *q == a->trans ? 0 : a->pal[*q];
      if (!(color >> 24)) continue;
      if (!d) { if (j_full() || !(d=tile_own(c,x/TS,y/TS))) return free(own),0; d+=y%TS*TS; }
      d[x % TS] = premul(color);
    }
  }
  return free(own), 1;
}
static int ase_cel(ARead *a, Rd r, int f) {
  int off = (int)(r.p - a->p) - 6, i = rd16(&r), x = (int16_t)rd16(&r), y = (int16_t)rd16(&r), op = rd8(&r), type = rd16(&r), z = (int16_t)rd16(&r);
  if (!rdn(&r, 5) || type > 3 || i >= CS.nl || CS.l[i].kind == L_FOLDER) return 0;
  AInfo *t = &a->info[i]; if (t->seen == f + 1) return 0;
  t->seen = f + 1; if (!f) t->order = i + z;
  Layer *l = CS.l + i; Key *last = l->k + l->nk - 1; Cel *copy = 0;
  if (type == 1) {
    int link = rd16(&r); if (r.err || link >= f) return 0;
    Key *old = key_at(l, link); if (!old || !old->arg) return 0;
    off = old->arg; const u8 *q = a->p + off;
    r = (Rd){q + 6, (int)i2_word(q, 4, 0) - 6, 16}; type = i2_word(q + 13, 2, 0);
    if (a->ch!=1 || !a->mutable) copy=old->c;
    else if (a->aux.n<=V_MAX-16)
      put32(&a->aux,16),put16(&a->aux,2),put32(&a->aux,f),put16(&a->aux,i),put32(&a->aux,link);
  }
  int local=type!=3 && r.i<=r.n-4 && i2_word(r.p+r.i,2,0)<=(u32)D.w && i2_word(r.p+r.i+2,2,0)<=(u32)D.h;
  if (!local) copy=0;
  if (copy && copy==last->c && last->alpha==op/255.f && last->m.e==x && last->m.f==y) return 1;
  if (f && (a->mem += TW * TH * sizeof(Tile *)) > MEM_MAX / 2) return 0;
  Key *k = j_key(l, f); if (!k) return 0;
  k->alpha = op / 255.f, k->arg = off; if (local) k->m.e=x,k->m.f=y,x=y=0;
  if (copy) return cel_free(k->c), k->c = cel_ref(copy), 1;
  return ase_image(a, k->c, r, *t, type, x, y);
}
static int ase_open(const char *name, const u8 *p, int n) {
  if (n < 144 || p[4] != 224 || p[5] != 165 || i2_word(p, 4, 0) > (u32)n) return 0;
  Rd r = {p, n, 6}; int nf = rd16(&r), w = rd16(&r), h = rd16(&r), depth = rd16(&r), flags = rd32(&r), ms = rd16(&r);
  if (!z_dim(w, h) || !nf || nf > (n - 128) / 16 || (depth != 8 && depth != 16 && depth != 32)) return 0;
  ARead a = {depth / 8, p[28], flags, nf, .p=p, .info=calloc(MIN(10000, n / 24 + 1), sizeof(AInfo))};
  int *times = malloc(nf * sizeof(int)), ok = 0; if (!a.info || !times || !st_begin(w,h)) return free(a.info),free(times),0;
  r.i=128; put32(&a.aux,20),put16(&a.aux,0),put(&a.aux,p+32,12),put8(&a.aux,a.ch),put8(&a.aux,a.trans);
  FR(f, nf) {
    int size = rd32(&r); if (size < 16) goto done;
    Rd fr = {rdn(&r, size - 4), size - 4}; if (!fr.p || rd16(&fr) != 0xf1fa) goto done;
    int old = rd16(&fr), d = rd16(&fr); rd16(&fr); int count = rd32(&fr);
    if (!count) count = old;
    if (count < 0 || count > (fr.n - fr.i) / 6) goto done;
    times[f] = (d ? d : ms ? ms : 100) * 1000;
    if (!ase_colors(&a,fr,count,f)) goto done;
    FR(i, count) {
      int len = rd32(&fr), type = rd16(&fr); if (len < 6) goto done;
      Rd q = {rdn(&fr, len - 6), len - 6}; if (!q.p) goto done;
      ase_meta(&a,q,type);
      if (a.aux.cap<0 || !io_ok()) goto done;
      if (type==0x2018) { if (!ase_tags(&a,q)) goto done; }
      else if (type == 0x2004) { if (f || !ase_layer(&a, q)) goto done; }
      else if (type == 0x2005) { if (!ase_cel(&a, q, f)) goto done; }
      else if (type == 0x2023) { if (!ase_tiles(&a, q)) goto done; }
    }
    FR(i, CS.nl) {
      Layer *l = CS.l + i;
      if (a.info[i].seen != f + 1 && l->nk && l->k[l->nk - 1].arg)
        if ((a.mem += TW * TH * sizeof(Tile *)) > MEM_MAX / 2 || !j_key(l, f)) goto done;
    }
  }
  if (a.aux.cap<0 || !v_sync(0,times,nf,(Buf){0},a.tags,a.aux,0)) goto done;
  FR(i, CS.nl) FR(j, CS.l[i].nk) { Key *k = CS.l[i].k + j; k->arg = 0; }
  FR(i, CS.nl) if (CS.l[i].kind != L_FOLDER) {
    Layer l = CS.l[i]; AInfo t = a.info[i]; int j = i;
    while (j && CS.l[j-1].kind != L_FOLDER && CS.l[j-1].depth == l.depth) {
      AInfo p = a.info[j-1]; if (p.order < t.order || (p.order == t.order && p.link > t.link)) break;
      CS.l[j] = CS.l[j-1], a.info[j] = p, j--;
    }
    CS.l[j] = l, a.info[j] = t;
  }
  for (int i = CS.nl; i--;) if (CS.l[i].kind == L_FOLDER) {
    Layer t = CS.l[i]; int j = i;
    while (j + 1 < CS.nl && CS.l[j + 1].depth > t.depth) CS.l[j] = CS.l[j + 1], j++;
    CS.l[j] = t;
  }
  ok = 1;
done:
  FR(i, a.ns) free(a.sets[i].p);
  return free(a.tags.p),free(a.aux.p),free(a.sets),free(a.info),free(times),j_done(ok);
}
static int ase_write(Buf *b,VClock *c,int ch,int trans) {
  if (!v_export(65535)) return 0;
  int lo = J_LO, nl = CS.nl - lo, nf = CS.nf, ms = MIN(65535,(int)roundf(1000 / D.fps)), flags = 1;
  if (nl < 1 || nl > 10000 || nf * nl > (1 << 25)) return 0;
  AWrite state={.a={.ch=ch,.trans=trans},.nl=nl};
  if (c) state.events=(Rd){v_extra(c),c->extra};
  AInfo *list = calloc(nl, sizeof *list); if (!list) return 0;
  FR(j, nl) {
    int i = j + lo, k = j; const Layer *l = J_LAY(i);
    if (l->kind == L_FOLDER) {
      if (l->blend != B_PASS) flags |= 2;
      while (k && list[k - 1].order >= 0 && CS.l[list[k - 1].order].depth > l->depth) k--;
      memmove(list + k + 1, list + k, (j - k) * sizeof *list);
    }
    list[k] = (AInfo){.order = i, .link = -1};
  }
  put32(b, 0), put16(b, 0xa5e0), put16(b, nf), put16(b, D.w), put16(b, D.h), put16(b, ch*8), put32(b, flags), put16(b, ms);
  put(b, 0, 8), put8(b,trans), put(b,0,3), put16(b, 256), put16(b, 257), put32(b, 0), put16(b, 16), put16(b, 16), put(b, 0, 84);
  int result=0; double err=0; struct JMap seen={0};
  FR(f, nf) {
    int at=b->n,count=0,duration=v_ticks(f,&err,1000,65535);
    put32(b, 0), put16(b, 0xf1fa), put16(b, 0), put16(b, duration), put(b, 0, 6);
    if (b->cap<0 || (!f && !ase_send(b,c,&count,nl,&state.link)) ||
        !ase_events(&state,b,f,list,&count)) goto fail;
    if (!f) FR(j, nl) {
      int i = list[j].order, n = b->n; const Layer *l = J_LAY(i);
      put32(b, 0), put16(b, 0x2004), put16(b, (l->vis != 0) | (!l->lock << 1) | (!l->open << 5) | ((i==0 && !l->depth && l->alock)<<3)), put16(b, l->kind == L_FOLDER), put16(b, l->depth), put32(b, 0);
      put16(b, ase_code(ase_modes, LEN(ase_modes), l->blend)), put8(b, l->op), put(b, 0, 3), put16(b, strlen(l->name)), put(b, l->name, strlen(l->name));
      i2_put32(b, n, b->n - n), count++;
    }
    FR(j, nl) {
      if (b->cap<0 || !io_ok()) goto fail;
      AInfo *t = list + j; int i = t->order, n = b->n; const Layer *l = J_LAY(i);
      int parent=t->source-1;t->source=0;
      if (l->kind == L_FOLDER) continue;
      Key *k = i < 0 ? 0 : key_at(CS.l + i, f);
      int link = f && (i < 0 || (k && k->f>=state.epoch && k->f < f && !k->tween && l->kind == L_RASTER));
      Img m = {0}; int alpha = k && !fx_active(l) && !k->tween && l->kind == L_RASTER && (!l->style || l->style->mute); float a = alpha ? k->alpha : 1;
      if (!link && alpha && !l->mask && !l->path.c && k->c && k->c->t && !k->c->ns && r_int(k->m)) {
        R box=r_bounds(k->c);
        if (empty(box)) { t->link=-1; continue; }
        int x=box.x0+(int)roundf(CL(k->m.e,-1e6f,1e6f)), y=box.y0+(int)roundf(CL(k->m.f,-1e6f,1e6f));
        if ((int16_t)x==x && (int16_t)y==y) {
          t->x=x,t->y=y;
          if (k->c->rc>1) {
            int *slot=j_at(&seen,(uintptr_t)k->c);
            if (!slot) goto fail;
            Key *source=*slot ? key_at(CS.l+i,*slot-1) : 0;
            if (source && source->f>=state.epoch && source->c==k->c && !source->tween && r_int(source->m)) link=1,t->link=*slot-1;
            else *slot=f+1;
          }
          if (!link) {
            m=(Img){r_flat(k->c,box),box.x1-box.x0,box.y1-box.y0};
            if (!m.p) goto fail;
            FR(p,m.w*m.h) if (m.p[p]>>24<255) m.p[p]=unpremul(m.p[p]);
          }
        }
      }
      if (!link) {
        if (!m.p) {
          if (alpha) k->alpha=1;
          m=j_img(i,f,&t->x,&t->y);
          if (alpha) k->alpha=a;
        }
        if (!m.p || !io_ok()) { free(m.p); goto fail; }
        if (m.w == 1 && m.h == 1 && !(*m.p >> 24)) { t->link = -1, free(m.p); continue; }
        t->link = f;
      } else if (t->link < 0) continue;
      put32(b, 0), put16(b, 0x2005), put16(b, j), put16(b, t->x), put16(b, t->y), put8(b, (int)(CL(a,0.f,1.f)*255+.5f)), put16(b, link ? 1 : 2), put(b, 0, 7);
      if (link) put16(b, t->link);
      else {
        if (!ase_pack(&state,m,i==0 && !l->depth && l->alock)) { free(m.p);result=-1;goto fail; }
        put16(b,m.w),put16(b,m.h),zlib(b,(const u8 *)m.p,m.w*m.h*ch,0),free(m.p);
      }
      if (b->cap < 0) goto fail;
      if (state.link.n) {
        int key=f*nl+j+1,old=parent<0?0:j_get(&state.link,parent*nl+j+1);
        if (!link && old>0 && i2_word(b->p+old,4,0)==(u32)(b->n-n) &&
            !memcmp(b->p+old+22,b->p+n+22,b->n-n-22)) {
          b->p[n+13]=1,b->n=n+22,put16(b,parent),link=1,t->link=parent;
        }
        if (j_get(&state.link,key)) state.link.s[j_slot(&state.link,key)].v=link?old:n;
      }
      i2_put32(b, n, b->n - n), count++;
    }
    if (b->cap<0 || !io_ok() || b->n-at<16) goto fail;
    int legacy=MIN(count,65535); b->p[at+6]=legacy,b->p[at+7]=legacy>>8, i2_put32(b, at + 12, count), i2_put32(b, at, b->n - at);
  }
  i2_put32(b,0,b->n),result=1;
fail:
  free(state.link.s),free(seen.s),free(list);
  return b->cap<0 || !io_ok()?0:result;
}
static int ase_save(Buf *b) {
  if(j_groups())return j_effects(b,ase_save,1);
  VClock *c=v_clock(); int ch=4,t=0;
  if (c && c->extra>=20) {
    const u8 *p=v_extra(c);
    if (i2_word(p,4,0)==20 && !i2_word(p+4,2,0)) ch=p[18],t=p[19];
  }
  int ok=ase_write(b,c,ch,t);
  if (ok<0) b->n=0,ok=ase_write(b,c,4,t);
  return ok>0;
}
static const u8 xf_modes[] = {B_NORMAL,B_NORMAL,B_NORMAL,B_MULTIPLY,B_SCREEN,B_SOFT,B_DIFF,B_LUMI,B_SUB,B_DARKEN,B_LIGHTEN,B_HUE,B_SAT,B_COLOR,B_LIGHT,B_DIVIDE,B_DODGE,B_BURN,B_HARD,B_SOFT,B_SHADE,B_LUMISHADE,B_NORMAL,
  B_OVERLAY,B_HUE,B_SAT,B_COLOR,B_LIGHT,B_NORMAL,B_NORMAL,B_MULTIPLY,B_SCREEN,B_DIFF,B_LUMI,B_SUB,B_DARKEN,B_LIGHTEN,B_HUE,B_SAT,B_COLOR,B_LIGHT,B_DIVIDE,B_DODGE,B_BURN,B_HARD,B_SOFT,B_SHADE,B_LUMISHADE,B_VIVID,B_PIN,B_LUMISHADE,B_HMIX,B_EXCLUDE,B_SHADE,B_DARKER,B_LIGHTER,B_LIGHT,B_NORMAL,B_NORMAL,B_NORMAL,B_NORMAL,B_PASS};
typedef struct { int w, h, x, y, type, group, level, vis, mode, op, lock, alock, open, hidden, active, selection, clip; } XFItem;
typedef struct { Rd file; int version, prec, comp, bytes, linear, current; u32 pal[256]; u8 *tmp; u64 mem; } XF;
static int xf_ptr(Rd *r, const XF *x) {
  if (x->version >= 11 && rd32b(r)) r->err = 1;
  u32 off = rd32b(r); if (off && (off < 26 || off >= (u32)x->file.n)) r->err = 1;
  return r->err ? 0 : (int)off;
}
static int xf_props(Rd *r, XF *x, XFItem *t) {
  while (!r->err) {
    int id = rd32b(r), n = rd32b(r);
    if (r->err || n < 0) return 0;
    if (!id) return !n;
    if (!t && id == 1) {
      int count = rd32b(r);
      if (count < 0 || count > 256 || (n != count + 4 && n != count * 3 + 4)) return 0;
      FR(i, count) {
        int red = rd8(r), green = rd8(r), blue = rd8(r); x->pal[i] = RGBA(red, green, blue, 255);
      }
      continue;
    }
    const u8 *p = rdn(r, n); if (!p) return 0;
    if (!t) { if (id == 17 && n == 1) x->comp = *p; continue; }
    int v = n >= 4 ? (int)i2_word(p, 4, 1) : 0;
    switch (id) {
    case 2: t->active = 1; break;
    case 4: t->selection = 1; break;
    case 6: t->op = CL(v, 0, 255); break;
    case 7: if (v >= 0 && v < LEN(xf_modes)) t->mode = xf_modes[v]; break;
    case 8: t->vis = !!v; break;
    case 10: t->alock = !!v; break;
    case 11: t->hidden = !v; break;
    case 15: if (n == 8) t->x = v, t->y = i2_word(p + 4, 4, 1); break;
    case 28: t->lock = !!v; break;
    case 29: t->group = 1; break;
    case 30: if (n < 4 || n > 400 || (n & 3)) return 0; t->level = n / 4 - 1; break;
    case 31: t->open = v & 1; break;
    case 33: { float a; memcpy(&a, &v, 4); if (a >= 0 && a <= 1) t->op = c_byte(a); break; }
    case 35: t->clip = v == 2; break;
    }
  }
  return 0;
}
static int xf_rle(Rd r, u8 *out, int n, int bpp) {
  FR(k, bpp) {
    for (int i = 0; i < n;) {
      int code = rd8(&r), count = code == 127 || code == 128 ? rd16b(&r) : code < 128 ? code + 1 : 256 - code;
      if (count <= 0 || count > n - i) return 0;
      const u8 *q = rdn(&r, code < 128 ? 1 : count); if (!q) return 0;
      u8 *d = out + k + i * bpp; i += count;
      if (code < 128) FR(j, count) d[j * bpp] = *q; else FR(j, count) d[j * bpp] = q[j];
    }
  }
  return 1;
}
static int xf_value(const XF *x, const u8 *p, int color) {
  int b = x->bytes;
  if (b == 1 && !(color && x->linear)) return *p;
  float f;
  if (b == 8) f = (float)rdf64b(&(Rd){p, 8});
  else {
    u32 u = i2_word(p, b, x->version >= 12);
    if (x->prec < 4) f = u * (b == 1 ? 1.f / 255 : b == 2 ? 1.f / 65535 : 1.f / 4294967295.f);
    else if (b == 2) f = i2_half(u);
    else memcpy(&f, &u, 4);
  }
  if (!(f > 0)) return 0;
  if (f >= 1) return 255;
  return c_byte(color && x->linear ? c_srgb(f) : f);
}
static int xf_pixels(XF *x, int pos, XFItem t, Cel *c, u8 *mask) {
  Rd r = x->file; r.i = pos;
  int w = rd32b(&r), h = rd32b(&r), bpp = rd32b(&r), level = xf_ptr(&r, x), b = x->bytes;
  int ch = mask ? 1 : (t.type < 2 ? 3 : 1) + (t.type & 1);
  if (!level || !z_dim(w, h) || w != t.w || h != t.h || bpp != b * ch) return 0;
  r.i = level;
  if (rd32b(&r) != (u32)w || rd32b(&r) != (u32)h) return 0;
  int start = xf_ptr(&r, x); if (!start) return !r.err;
  if (t.x >= D.w || t.y >= D.h || t.x <= -w || t.y <= -h) return 1;
  for (int j = 0; j < h; j += 64) for (int i = 0; i < w; i += 64) {
    int end = xf_ptr(&r, x), tw = MIN(64, w-i), th = MIN(64, h-j), count = tw * th, need = bpp * count;
    int X = t.x + i, Y = t.y + j;
    if (!start || r.err || j_full()) return 0;
    Rd tile = {r.p + start, (end > start ? end : r.n) - start}; start = end;
    if (X >= D.w || Y >= D.h || X <= -tw || Y <= -th) continue;
    int n = 0; u8 *own = 0; const u8 *data;
    if (x->comp == 1) { if (!xf_rle(tile, x->tmp, count, bpp)) return 0; data = x->tmp; }
    else if (!x->comp) { data = rdn(&tile, need); if (!data) return 0; }
    else { own = z_inflate(tile.p, tile.n, 0, &n, need); if (!own || n != need) return free(own), 0; data = own; }
    if (mask) {
      for (int y = MAX(-Y, 0); y < MIN(th, D.h - Y); y++) for (int u = MAX(-X, 0); u < MIN(tw, D.w-X); u++)
        mask[(Y+y)*D.w + X+u] = xf_value(x, data + (y*tw+u)*b, 0);
    } else {
      u32 pix[4096];
      if (t.type == 1 && b == 1 && !x->linear) FR(k, count) pix[k] = premul(i2_word(data + 4*k, 4, 0));
      else FR(k, count) {
        const u8 *p = data + k*bpp; int a = t.type & 1 ? xf_value(x, p + bpp - b, 0) : 255;
        if (t.type < 2) pix[k] = premul(RGBA(xf_value(x, p, 1), xf_value(x, p+b, 1), xf_value(x, p+2*b, 1), a));
        else { u32 rgb = t.type >= 4 ? x->pal[*p] & 0xffffff : xf_value(x, p, 1) * 65793; pix[k] = premul(rgb | (u32)a << 24); }
      }
      r_stamp(c, &(Surf){pix, tw, th, {0, 0, tw, th}}, X, Y, 255, 0, 0);
    }
    free(own); if (!io_ok()) return 0;
  }
  return 1;
}
static int xf_channel(XF *x, int at, Layer *l, XFItem t) {
  Rd r = x->file; r.i = at;
  int w = rd32b(&r), h = rd32b(&r); ase_name(&r, 0, rd32b(&r));
  XFItem ch = {0}; if (!xf_props(&r, x, &ch)) return 0;
  if (!l && (!ch.selection || D.sel)) return 1;
  int pos = xf_ptr(&r, x);
  if (!pos || !z_dim(w, h) || (x->mem += (u64)D.w * D.h) > MEM_MAX / 2) return 0;
  u8 *p = r_mask(0); if (!p) return 0; if (l) l->mask = p; else D.sel = p;
  t.w = w, t.h = h;
  return xf_pixels(x, pos, t, 0, p);
}
static int xf_layer(XF *x, int at) {
  Rd r = x->file; r.i = at;
  XFItem t = {.w=rd32b(&r)}; t.h = rd32b(&r), t.type = rd32b(&r), t.op = 255, t.vis = t.open = 1;
  char name[24]; ase_name(&r, name, rd32b(&r));
  if (t.type < 0 || t.type > 5 || !z_dim(t.w, t.h) || j_full() || !xf_props(&r, x, &t)) return 0;
  if (t.level && (!CS.nl || t.level > CS.l[CS.nl-1].depth + (CS.l[CS.nl-1].kind == L_FOLDER))) return 0;
  int pos = xf_ptr(&r, x), mp = xf_ptr(&r, x);
  if (r.err || (!t.group && (!pos || (x->mem += TW * TH * sizeof(Tile *)) > MEM_MAX / 2))) return 0;
  if (t.active) x->current = CS.nl;
  Layer *l = j_lay(t.group ? L_FOLDER : L_RASTER, name, t.level, t.mode, t.op, t.vis);
  if (!l) return 0;
  l->lock = t.lock, l->alock = t.alock, l->open = t.open, l->mhide = mp && t.hidden, l->clip = t.clip;
  return (t.group || xf_pixels(x, pos, t, l->k->c, 0)) && (!mp || xf_channel(x, mp, l, t));
}
static int xf_open(const char *name, const u8 *p, int n) {
  if (n < 34 || memcmp(p, "gimp xcf ", 9) || p[13]) return 0;
  XF x = {.file = {p, n}, .current = -1};
  if (memcmp(p + 9, "file", 4)) {
    if (p[9] != 'v') return 0;
    for (int i = 10; i < 13; i++) { if (p[i] < '0' || p[i] > '9') return 0; x.version = x.version * 10 + p[i] - '0'; }
  }
  Rd r = {p, n, 14}; int w = rd32b(&r), h = rd32b(&r), type = rd32b(&r), prec = x.version >= 4 ? rd32b(&r) : 150;
  if (!z_dim(w, h) || type < 0 || type > 2 || prec < 0) return 0;
  if (x.version == 4 && prec < 5) prec = (int[]){150,250,300,500,600}[prec];
  else if (x.version < 7 && prec >= 400) prec += 100;
  x.linear = prec % 100 == 0 && type != 2, x.prec = prec / 100;
  if (x.prec > 7 || !(x.bytes = (u8[]){0,1,2,4,0,2,4,8}[x.prec]) || !xf_props(&r, &x, 0) || x.comp > 2) return 0;
  if (type == 2) x.bytes = x.prec = 1;
  x.tmp = malloc(4096 * 4 * x.bytes); if (!x.tmp) return 0;
  if (!st_begin(w,h)) return free(x.tmp),0;
  int ok = 1;
  for (int i; (i = xf_ptr(&r, &x));) if (!xf_layer(&x, i)) { ok = 0; break; }
  if (ok) for (int i; (i = xf_ptr(&r, &x));) if (!xf_channel(&x, i, 0, (XFItem){0})) { ok = 0; break; }
  free(x.tmp); if (ok) j_reverse();
  return j_finish(ok && !r.err,0,x.current<0?0:CS.nl-x.current);
}
static void xf_link(Buf *b, int at) { i2_put32(b, at, __builtin_bswap32(b->n)); }
static void xf_prop(Buf *b, int id, int v) { put32b(b, id), put32b(b, v < 0 ? 0 : 4); if (v >= 0) put32b(b, v); }
static void xf_name(Buf *b, const char *s) { int n = strlen(s) + 1; put32b(b, n), put(b, s, n); }
static void xf_write(Buf *b, int at, const u8 *p, int w, int h, int stride, int ch) {
  xf_link(b, at), put32b(b, w), put32b(b, h), put32b(b, ch), put32b(b, b->n + 8), put32b(b, 0), put32b(b, w), put32b(b, h);
  int pos = b->n; put(b, 0, (((w+63)/64)*((h+63)/64) + 1)*4);
  if (b->cap<0 || !io_ok()) return;
  u8 data[16384];
  for (int y = 0; y < h; y += 64) for (int x = 0; x < w; x += 64) {
    int tw = MIN(w-x, 64), th = MIN(h-y, 64);
    FR(i, th) memcpy(data + i*tw*ch, p + ((y+i)*stride + x)*ch, tw*ch);
    xf_link(b, pos), pos += 4, zlib(b, data, tw*th*ch, 0);
    if (b->cap < 0) return;
  }
}
static void xf_mask(Buf *b, int at, int sel, const u8 *p, int w, int h) {
  xf_link(b, at), put32b(b, w), put32b(b, h), xf_name(b, sel ? "Selection" : "Mask");
  if (sel) xf_prop(b, 4, -1);
  xf_prop(b, 6, 255), xf_prop(b, 8, !sel), xf_prop(b, 0, -1), put32b(b, 0), xf_write(b, b->n - 4, p, w, h, D.w, 1);
}
static int xf_save(Buf *b) {
  if(j_groups())return j_effects(b,xf_save,0);
  int lo = J_LO, n = CS.nl - lo, path[100] = {0}, depth = -1;
  if (n <= 0 || n > 10000) return 0;
  put(b, "gimp xcf v010", 14), put32b(b, D.w), put32b(b, D.h), put32b(b, 0), put32b(b, 150);
  put32b(b, 17), put32b(b, 1), put8(b, 2), xf_prop(b, 0, -1);
  int pos = b->n; put(b, 0, 4 * (n + 2 + !!D.sel));
  for (int i = CS.nl; i-- > lo;) {
    const Layer *l = J_LAY(i); int x = 0, y = 0, group = l->kind == L_FOLDER, d = l->depth, mode = 28;
    if (d > depth + 1 || d >= LEN(path)) return 0;
    if (d > depth) path[d] = 0; else path[d]++;
    depth = d;
    if (l->blend != B_NORMAL) for (int j = 23; j < LEN(xf_modes); j++) if (xf_modes[j] == l->blend) mode = j;
    Img m;
    if (l->mask) {
      m = i2_img(D.w, D.h); if (!m.p) return 0;
      int from = i; if (group) while (from && CS.l[from-1].depth > d) from--;
      Surf s = {m.p, D.w, D.h, CANVAS}; r_base(CS.l, from, i, D.f, ID, 255, 0, 0, &s);
      FR(k, D.w * D.h) m.p[k] = unpremul(m.p[k]);
    } else m = j_img(i, D.f, &x, &y);
    if (!m.p || !io_ok()) return free(m.p),0;
    xf_link(b, pos), pos += 4, put32b(b, m.w), put32b(b, m.h), put32b(b, 1), xf_name(b, l->name);
    if (group) xf_prop(b, 29, -1), xf_prop(b, 31, l->open);
    if (d) { put32b(b, 30), put32b(b, (d + 1) * 4); FR(k, d + 1) put32b(b, path[k]); }
    if (i == D.lay) xf_prop(b, 2, -1);
    xf_prop(b, 6, l->op), xf_prop(b, 8, l->vis), xf_prop(b, 28, l->lock), xf_prop(b, 10, l->alock);
    if (l->mask) xf_prop(b, 11, !l->mhide), xf_prop(b, 12, l->medit);
    put32b(b, 15), put32b(b, 8), put32b(b, x), put32b(b, y);
    xf_prop(b, 7, mode), xf_prop(b, 37, 2), xf_prop(b, 36, 2), xf_prop(b, 35, l->clip ? 2 : 1), xf_prop(b, 0, -1);
    int off = b->n; put(b, 0, 8), xf_write(b, off, (u8 *)m.p, m.w, m.h, m.w, 4), free(m.p);
    if (l->mask) xf_mask(b, off + 4, 0, l->mask, m.w, m.h);
    if (b->cap < 0) return 0;
  }
  if (D.sel) xf_mask(b, pos + 4, 1, D.sel, D.w, D.h);
  return b->cap>=0 && io_ok();
}
static const char ps_magic[32] = "Paint Shop Pro Image File\n\032";
static const u8 ps_modes[] = {B_NORMAL,B_DARKEN,B_LIGHTEN,B_HUE,B_SAT,B_COLOR,B_LIGHT,B_MULTIPLY,B_SCREEN,B_NORMAL,B_OVERLAY,B_HARD,B_SOFT,B_DIFF,B_DODGE,B_BURN,B_EXCLUDE,B_HUE,B_SAT,B_COLOR,B_LIGHT};
static int ps_start(Buf *b, int type) { return put(b,"~BK",4), put16(b,type), put32(b,0), b->n; }
static void ps_end(Buf *b, int at) { i2_put32(b,at-4,b->n-at); }
static int ps_write(Buf *b, Img m, const u8 *mask, int composite) {
  if (b->cap<0 || !io_ok()) return 0;
  int n = m.w*m.h, alpha = m.p && !i2_opaque(&m);
  u8 *p = n ? malloc(n) : 0; if (n && !p) return 0;
  put32(b,8), put16(b,!!m.p+alpha+!!mask), put16(b,3*!!m.p+alpha+!!mask);
  FR(j,5) {
    if ((!m.p && j<4) || (j==3 && !alpha) || (j==4 && !mask)) continue;
    int at = ps_start(b,5);
    put32(b,16), put32(b,0), put32(b,j==4 ? D.w*D.h : j<3 ? n*3 : n);
    put16(b,j==4 ? 2 : 8*composite+(j==3)), put16(b,j<3 ? j+1 : 0);
    if (j<4) FR(i,n) p[i] = CH(m.p[i],j);
    zlib(b,j==4 ? mask : p,j==4 ? D.w*D.h : n,0);
    if (b->cap<0) return free(p),0;
    i2_put32(b,at+4,b->n-at-16), ps_end(b,at);
  }
  return free(p),b->cap>=0 && io_ok();
}
static int ps_save(Buf *b) {
  if(j_groups())return j_effects(b,ps_save,0);
  int lo = J_LO, count = CS.nl-lo, flags = 1;
  if (count < 1 || count>10000) return 0;
  FR(i,CS.nl) if (CS.l[i].kind == L_FOLDER) flags |= 8;
  if (count>1) flags |= 0x4000000;
  put(b,ps_magic,32), put32(b,6);
  int pos = ps_start(b,0);
  put32(b,46), put32(b,D.w), put32(b,D.h), put(b,&(double){96},8), put8(b,1), put16(b,2);
  put16(b,24), put16(b,1), put32(b,1<<24), put8(b,0), put32(b,0), put32(b,D.lay-lo), put16(b,count), put32(b,flags);
  ps_end(b,pos);
  if (count>1) {
    Img flat = i2_flat(); if (!flat.p) return 0;
    if (!i2_opaque(&flat)) i2_put32(b,pos+42,flags|0x8000000);
    int bank = ps_start(b,16); put32(b,8), put32(b,1);
    int info = ps_start(b,17); put32(b,24), put32(b,D.w), put32(b,D.h), put16(b,24), put16(b,2);
    put16(b,1), put32(b,1<<24), put16(b,0), ps_end(b,info);
    int data = ps_start(b,9), ok = ps_write(b,flat,0,1); free(flat.p); if (!ok) return 0;
    ps_end(b,data), ps_end(b,bank);
  }
  int bank = ps_start(b,3); u64 total = 0;
  for (int i=lo;i<CS.nl;i++) {
    const Layer *l = J_LAY(i); int group = l->kind == L_FOLDER, x = 0, y = 0, len = strlen(l->name);
    Img m = {0}; if (!group) { m = j_paint(i,D.f,&x,&y,1); if (!m.p) return 0; }
    R area = {x,y,x+m.w,y+m.h}, mask = l->mask ? CANVAS : (R){0};
    int at = ps_start(b,4); put32(b,126+len), put16(b,len), put(b,l->name,len), put8(b,group ? 5 : 1);
    put(b,&area,16), put(b,&(R){0,0,m.w,m.h},16), put8(b,l->op), put8(b,ase_code(ps_modes,LEN(ps_modes),l->blend));
    put8(b,l->vis+2*!!l->mask), put8(b,l->alock), put8(b,0), put(b,&mask,16), put(b,&mask,16);
    put8(b,!!l->mask), put8(b,l->mhide), put8(b,0), put16(b,5);
    FR(j,10) put32(b,0xffff0000);
    put8(b,0), put32(b,0x40ffff);
    if (group) {
      int children = 0;
      for (int j=i-1;j>=0 && CS.l[j].depth>l->depth;j--) children += CS.l[j].depth==l->depth+1;
      int ext = ps_start(b,25); put32(b,9), put32(b,children), put8(b,0), ps_end(b,ext);
    }
    total += (u64)m.w*m.h*3;
    int ok = ps_write(b,m,l->mask,0); free(m.p); if (!ok) return 0;
    ps_end(b,at);
  }
  return i2_put32(b,pos+32,MIN(total,0xffffffffu)), ps_end(b,bank), b->cap>=0;
}
typedef struct { int v, bits, comp, gray, w, h, fx; u32 pal[256]; u64 mem; } PS;
static int ps_next(Rd *r, int ver, Rd *q) {
  const u8 *s = rdn(r,4); int type = rd16(r);
  if (ver==3) rd32(r);
  int n = rd32(r); *q = (Rd){rdn(r,n),n};
  if (!s || memcmp(s,"~BK",4) || !q->p) return r->err = 1,-1;
  return type;
}
static Rd ps_info(Rd *r, int len) {
  if (!len) {
    len = rd32(r); if (len<4) return r->err = 1,(Rd){0};
    len -= 4;
  }
  return (Rd){rdn(r,len),len};
}
static int ps_box(Rd *r, R *a) {
  R t[2]; const u8 *p = rdn(r,32); if (!p) return 0;
  memcpy(t,p,32);
  FR(i,2) if (t[i].x0 < -2*IMG_MAX || t[i].y0 < -2*IMG_MAX || t[i].x0 > 2*IMG_MAX || t[i].y0 > 2*IMG_MAX || t[i].x1 < -2*IMG_MAX || t[i].y1 < -2*IMG_MAX || t[i].x1 > 2*IMG_MAX || t[i].y1 > 2*IMG_MAX) return 0;
  return *a = (R){t->x0+t[1].x0,t->y0+t[1].y0,t->x0+t[1].x1,t->y0+t[1].y1},1;
}
static u8 *ps_run(const u8 *p, int n, int *got, int limit) {
  Rd r = {p,n}; int i = 0; u8 *s = malloc(limit); if (!s) return 0;
  while (r.i<n) {
    int t = rd8(&r), l = t>128 ? t-128 : t;
    const u8 *q = rdn(&r,t>128 ? 1 : l); if (!q || l>limit-i) return free(s),(u8 *)0;
    if (t>128) memset(s+i,*q,l); else memcpy(s+i,q,l);
    i += l;
  }
  return *got = i,s;
}
static int ps_channels(PS *ps, Rd r, int count, Img *m, Layer *l, R mask, int invert) {
  int seen = 0;
  if (count<0 || count>32) return 0;
  FR(i,count) {
    Rd q; if (ps_next(&r,ps->v,&q)!=5) return 0;
    Rd c = ps_info(&q,ps->v==3 ? 12 : 0); int n = rd32(&c); rd32(&c);
    int type = rd16(&c), k = rd16(&c), alpha = type==1 || type==9, user = type==2;
    const u8 *p = rdn(&q,n); if (!p || c.err || k>3) return 0;
    if (!n || (type!=0 && type!=8 && !alpha && !user)) continue;
    int w = user ? mask.x1-mask.x0 : m->w, h = user ? mask.y1-mask.y0 : m->h;
    if (!z_dim(w,h) || (user && (!l || l->mask))) return 0;
    int bits = user || alpha ? 8 : ps->bits>=24 ? ps->bits/3 : ps->bits;
    if (bits!=1 && bits!=4 && bits!=8 && bits!=16) return 0;
    int stride = (w*bits+7)/8, limit = ((stride+3)&~3)*h, size = n;
    u8 *own = ps->comp == 1 ? ps_run(p,n,&size,limit) : ps->comp == 2 ? z_inflate(p,n,0,&size,limit) : 0;
    if (ps->comp) p = own;
    if (!p || size%h || size/h<stride || size>limit) return free(own),0;
    stride = size/h;
    if (user) {
      if ((ps->mem += (u64)D.w*D.h)>MEM_MAX/2) return free(own),io_limit();
      if (!(l->mask=r_mask(0))) return free(own),0;
      if (invert) memset(l->mask,255,D.w*D.h);
    } else if (!m->p && !(*m = i2_img(w,h)).p) return free(own),0;
    FR(y,h) {
      const u8 *s = p+y*stride;
      FR(x,w) {
        int v = bits<8 ? (s[x*bits/8]>>(8-bits-x*bits%8))&((1<<bits)-1) : bits==8 ? s[x] : s[2*x+1];
        if (user) {
          int X = x+mask.x0, Y = y+mask.y0;
          if ((unsigned)X<(unsigned)D.w && (unsigned)Y<(unsigned)D.h) l->mask[Y*D.w+X] = invert ? 255-v : v;
        } else if (alpha || k) m->p[y*w+x] |= (u32)v<<(alpha ? 24 : (k-1)*8);
        else m->p[y*w+x] |= ps->gray ? v*65793 : ps->pal[v];
      }
    }
    if (!user) seen |= alpha ? 8 : k ? 1<<(k-1) : 7;
    free(own);
  }
  if (m->p && !(seen&8)) FR(i,m->w*m->h) m->p[i] |= 0xff000000;
  return !r.err && (!m->p || (seen&7)==7);
}
static int ly_preview(Img *m) {
  int keep = io_ok() && m->p && m->w==D.w && m->h==D.h && !p_match(m);
  FR(i,CS.nl) if (CS.l[i].depth >= 99) keep = 0;
  if (keep) {
    FR(i,CS.nl) CS.l[i].depth++;
    Layer *l=j_lay(L_FOLDER,"Source layers",0,0,255,0); if (!l) return free(m->p),0;
    l->open=0,l=lay_new(L_RASTER,"Visible composite"); if (!l) return free(m->p),0;
    cel_blit(l->k->c,m,0,0);
  }
  free(m->p); if (!io_ok()) return 0;
  if (!as_image()) toast(keep ? "Effects kept in the composite. Original layers in Source layers" : "Some layer effects cannot be edited"), j_lost = 1;
  return 1;
}
static int ps_flat(PS *ps, Rd r, Img *dst) {
  Rd h = ps_info(&r,0); int count = rd32(&h), target = -1;
  if (count<1 || count>8) return 0;
  FR(i,count) {
    Rd q; if (ps_next(&r,ps->v,&q)!=17) return 0;
    Rd a = ps_info(&q,0);
    int w = rd32(&a), height = rd32(&a), bits = rd16(&a), comp = rd16(&a);
    rdn(&a,6); int kind = rd16(&a);
    if (!a.err && !kind && w==ps->w && height==ps->h) target = i, ps->bits = bits, ps->comp = comp;
  }
  if (target<0) return 0;
  Rd q; int t = -1; FR(i,target+1) t = ps_next(&r,ps->v,&q);
  if (t<0) return 0;
  Rd a = ps_info(&q,0); Img m = {0,ps->w,ps->h};
  if (t==18) {
    if (!jpg_read(q.p+q.i,q.n-q.i,&m)) return 0;
  } else {
    rd16(&a); int ch = rd16(&a);
    if (t!=9 || a.err || !ps_channels(ps,q,ch,&m,0,(R){0},0)) return free(m.p),0;
  }
  return *dst = m,!!m.p;
}
static int ps_layer(PS *ps, Rd r) {
  int old = ps->v==3, children = 0; char name[24];
  Rd h = old ? r : ps_info(&r,0);
  ase_name(&h,name,old ? 256 : rd16(&h)); int type = rd8(&h);
  R box, mask;
  if (!ps_box(&h,&box)) return 0;
  int op = rd8(&h), mode = rd8(&h), flags = rd8(&h), protect = rd8(&h); rd8(&h);
  if (!ps_box(&h,&mask)) return 0;
  rd8(&h); int hide = rd8(&h), invert = rd8(&h);
  if (h.err || j_full()) return 0;
  if ((ps->mem += TW*TH*sizeof(Tile *))>MEM_MAX/2) return io_limit();
  if (old) { r = h; rdn(&r,42); type = 1; }
  if ((type!=1 && type!=2 && type!=5) || mode>=LEN(ps_modes) || mode==9) ps->fx = 1;
  while (!old && r.i<=r.n-10 && !memcmp(r.p+r.i,"~BK",4)) {
    Rd e; int id = ps_next(&r,ps->v,&e); if (id<0) return 0;
    if (id==25) { Rd hdr = ps_info(&e,0); children = rd32(&hdr); if (hdr.err) return 0; }
  }
  Rd z = ps_info(&r,old ? 4 : 0); rd16(&z); int count = rd16(&z);
  if (z.err || children<0 || children>CS.nl) return 0;
  Layer *l = j_lay(type==5 ? L_FOLDER : L_RASTER,*name ? name : "Layer",0,mode<LEN(ps_modes) ? ps_modes[mode] : B_NORMAL,op,flags&1);
  if (!l) return 0;
  l->alock = !!protect, l->mhide = !!hide, l->open = 1;
  if (type==5) {
    for (int j=CS.nl-2; j>=0 && (children>0 || CS.l[j].depth); j--) {
      if (!CS.l[j].depth) children--;
      if (CS.l[j].depth>=99) return 0;
      CS.l[j].depth++;
    }
    if (children) return 0;
  }
  Img m = {0,box.x1-box.x0,box.y1-box.y0};
  int ok = ps_channels(ps,r,count,&m,l,mask,invert);
  if (ok && m.p && type!=5) cel_blit(l->k->c,&m,box.x0,box.y0);
  return free(m.p),ok && io_ok();
}
static int ps_open(const char *name, const u8 *p, int n) {
  if (n<84 || memcmp(p,ps_magic,27)) return 0;
  Rd r = {p,n,32}, layers = {0}, flat = {0}, q; PS ps = {.v = rd16(&r)}; rd16(&r);
  if (ps.v<3 || ps_next(&r,ps.v,&q)!=0) return 0;
  Rd a = ps_info(&q,ps.v==3 ? 38 : 0);
  ps.w = rd32(&a), ps.h = rd32(&a), rdn(&a,9), ps.comp = rd16(&a), ps.bits = rd16(&a), rdn(&a,6), ps.gray = rd8(&a), rd32(&a);
  int active = rd32(&a), num = rd16(&a);
  if (a.err || !z_dim(ps.w,ps.h) || ps.comp>2 || num>10000) return 0;
  while (r.i<=n-10) {
    int type = ps_next(&r,ps.v,&q); if (type<0) return 0;
    if (type==3) layers = q;
    else if (type==16) flat = q;
    else if (type==2) {
      Rd h = ps_info(&q,ps.v==3 ? 4 : 0); int k = rd32(&h); if (k<0 || k>256) return 0;
      FR(i,k) ps.pal[i] = i2_swap(rd32(&q))&0xffffff;
      if (q.err) return 0;
    }
  }
  if (layers.p) {
    if (!st_begin(ps.w,ps.h)) return 0;
    int ok=1;
    while (layers.i<layers.n) if (ps_next(&layers,ps.v,&q)!=4 || !ps_layer(&ps,q)) { ok = 0; break; }
    if (ok && ps.fx) {
      Img m = {0}; if (flat.p) ps_flat(&ps,flat,&m);
      ok=ly_preview(&m),active=-1;
    }
    if (j_finish(ok,0,(u32)active<(u32)CS.nl?active+1:0)) return 1;
  }
  Img m = {0}; return io_ok() && flat.p && ps_flat(&ps,flat,&m) && j_flat(&m);
}
static const char tl_prefix[] = "Adobe Photoshop Document Data Block";
static int tl_save(Buf *b) {
  if(j_groups())return j_effects(b,tl_save,0);
  put(b,"MM\0*\0\0\0",8), put(b,tl_prefix,sizeof tl_prefix), put(b,"8BIMLayr",8);
  int at = p_mark(b,0);
  if (b->cap<0 || !p_layer_data(b,0,D.bg>>24!=255)) return 0;
  p_len(b,at), put(b,"8BIMLMsk",8), put32b(b,14), put16b(b,65535), put(b,0,10), put8(b,128), put(b,0,3);
  Img m = i2_flat(); if (!m.p) return 0;
  int ok = i2_twrite(b,&m,0,1);
  return free(m.p),ok && b->cap>=0;
}
static int tl_rev(Rd *r, int size) {
  u8 *p = (u8 *)rdn(r,size); if (!p) return 0;
  FR(i,size/2) { u8 a = p[i]; p[i] = p[size-1-i], p[size-1-i] = a; }
  if (size==8 && i2_word(p,4,1)) r->err = 1;
  return i2_word(p+(size==8 ? 4 : 0),MIN(size,4),1);
}
static int tl_swap(Rd r, PFile *p) {
  int n = abs((int16_t)tl_rev(&r,2)); Rd records = r;
  if (!n || n>16384) return 0;
  FR(i,n) {
    FR(j,4) tl_rev(&r,4);
    int nc = tl_rev(&r,2); if (nc>64) return 0;
    FR(j,nc) tl_rev(&r,2), tl_rev(&r,p->big ? 8 : 4);
    tl_rev(&r,4), tl_rev(&r,4), rdn(&r,4);
    int len = tl_rev(&r,4); Rd e = {rdn(&r,len),len}; if (r.err) return 0;
    int mask = tl_rev(&e,4); Rd a = {rdn(&e,mask),mask};
    if (mask>=18 && a.p) FR(j,4) tl_rev(&a,4);
    int ranges = tl_rev(&e,4); rdn(&e,ranges);
    int l = rd8(&e); if (!rdn(&e,l+((3-l)&3))) return 0;
    while (e.i<=e.n-12) {
      tl_rev(&e,4), tl_rev(&e,4); const u8 *id = e.p+e.i-4;
      int k = tl_rev(&e,4); Rd v = {rdn(&e,k),k};
      if (!v.p) return 0;
      if (!memcmp(id,"luni",4)) { tl_rev(&v,4); while (v.i<=k-2) tl_rev(&v,2); }
      if (!memcmp(id,"lsct",4) || !memcmp(id,"lsdk",4) || !memcmp(id,"lspf",4)) while (v.i<=k-4) tl_rev(&v,4);
      if (k&1) rd8(&e);
    }
  }
  FR(i,n) {
    PLayer l = {0}; if (!p_info(&records,&l,p)) return 0;
    FR(k,l.nc) {
      Rd z = {rdn(&r,l.size[k]),l.size[k]}; if (!z.p) return 0;
      if (!z.n) continue;
      R a = l.id[k]==-2 ? l.mr : l.box;
      if (tl_rev(&z,2)==1) {
        int step = p->big ? 4 : 2;
        if (a.y1-a.y0>(z.n-2)/step) return 0;
        FR(j,a.y1-a.y0) tl_rev(&z,step);
      }
      if (z.err) return 0;
    }
  }
  return !r.err;
}
static int tl_open(const char *name, const u8 *p, int n) {
  I2page t;
  if (as_image() || !i2_tread(p,n,0,0,&t) || t.layers.n<48 || memcmp(t.layers.p,tl_prefix,sizeof tl_prefix)) return 0;
  Rd r = t.layers; r.i = sizeof tl_prefix;
  while (r.i<=r.n-12) {
    const u8 *s = rdn(&r,8); int le = !memcmp(s,"MIB8",4) || !memcmp(s,"46B8",4), big = *s=='4' || s[2]=='6';
    u32 id = i2_word(s+4,4,!le), len = le ? rd32(&r) : rd32b(&r);
    if (big) { u32 x = le ? rd32(&r) : rd32b(&r); if (le ? x : len) return 0; if (!le) len = x; }
    const u8 *q = rdn(&r,len); if (!q) break;
    int depth = id==0x4c617972 ? 8 : id==0x4c723136 ? 16 : id==0x4c723332 ? 32 : 0;
    if (depth && len>2) {
      PFile file = {.w=t.w,.h=t.h,.big=big,.depth=depth,.mode=t.photo==5 ? 4 : t.photo==2 ? 3 : 1,.nc=t.nc};
      u8 *own = le ? malloc(len) : 0;
      if (le && !own) return 0;
      Rd data = {le ? memcpy(own,q,len) : q,len};
      if (le && !tl_swap(data,&file)) return free(own),0;
      if (!st_begin(t.w,t.h)) return free(own),0;
      int ok = p_layers(data,&file); free(own);
      if (ok && file.fx && (u64)t.w*t.h*4<=MEM_MAX/4) {
        Img m = {0}; if (i2_tif(p,n,&m)) ok=ly_preview(&m); else free(m.p);
      }
      return j_done(ok);
    }
    rdn(&r,(-len)&3);
  }
  return 0;
}
typedef struct { I2EX *e; u32 *row; } XL;
static int xl_line(void *ctx, const u8 *s, int w, int x, int y) {
  XL *z=ctx; int lo=MAX(-x,0), hi=MIN(w,D.w-x);
  Surf t={z->row,hi-lo,1};
  FR(j,z->e->groups+1) {
    I2XG *g=z->e->g+j; if (!g->layer) continue;
    Layer *l=CS.l+g->layer-1;
    if (l->kind!=L_FOLDER) {
      i2_exrow(t.p,g->c,s,w,lo,hi); FR(i,t.w) t.p[i]=premul(t.p[i]);
      r_stamp(l->k->c,&t,x+lo,y,255,0,0);
      if (!io_ok()) return 0;
    }
    I2XC c=g->c[5];
    if (c.type) for (int i=lo; i<hi; i++) {
      float a=i2_exval(s+w*c.off,i,c.type-1);
      l->mask[y*D.w+x+i]=(u8)(MIN(a,1.f)*255+.5f);
    }
  }
  return !j_full();
}
static int xl_layers(I2EX *e) {
  Rd r=e->info; int ours=r.n>=4 && rd16(&r)==1, n=ours ? rd16(&r) : e->groups, beauty=!ours && i2_excolor(e->g->c);
  if ((!n && !beauty) || n+CS.nl>9997 || (u64)TW*TH*sizeof(Tile *)*(n+1+CS.nl)>MEM_MAX/4) return 0;
  int next=1, masks=0; FR(i,CS.nl) masks+=!!CS.l[i].mask;
  FR(i,n+beauty) {
    int key=i==n ? 0 : next, flags=66, op=255, blend=0, depth=beauty && i<n;
    const char *label=*e->name ? e->name : "Beauty"; char name[24];
    if (ours) {
      flags=rd8(&r), op=rd8(&r), blend=rd8(&r), depth=rd8(&r), label=i2_zstr(&r);
      if (r.err || depth>99 || blend>=B_N) return 0;
      if (next<=e->groups) {
        const char *s=e->g[next].key;
        if (e->g[next].len<5 || s[4]!=' ' || (s[0]-48)*1000+(s[1]-48)*100+(s[2]-48)*10+s[3]-48!=i) key=-1;
      } else key=-1;
      if (key<0 && !(flags&1)) return 0;
    } else if (i<n) {
      I2XG *g=e->g+key; int len=MIN(g->len,23);
      memcpy(name,g->key,len),name[len]=0,label=name;
      if (!i2_excolor(g->c)) {
        I2XC gray=g->c[3].type ? g->c[3] : g->c[5];
        FR(j,3) g->c[j]=gray;
        g->c[3].type=g->c[5].type=0;
      }
    } else if (n) {
      Layer *folder=j_lay(L_FOLDER,"Channels",0,0,255,0); if (!folder) return 0;
      folder->open=0;
    }
    if (e->part>1 && (i==n || !beauty)) flags&=~2;
    Layer *l=j_lay(flags&1 ? L_FOLDER : L_RASTER,label,depth,blend,op,flags&2);
    if (!l) return 0;
    l->lock=flags>>2&1,l->alock=flags>>3&1,l->clip=flags>>4&1,l->src=flags>>5&1,l->open=flags>>6&1,l->mhide=flags>>7;
    if (key>=0) {
      I2XG *g=e->g+key; g->layer=CS.nl, next++;
      if (g->c[5].type) {
        if ((u64)++masks*D.w*D.h>MEM_MAX/2) return io_limit();
        if (!(l->mask=r_mask(0))) return 0;
      }
    }
  }
  if (ours && next!=e->groups+1) return 0;
  XL a={e,malloc(D.w*4)}; int ok=a.row && i2_exread(e,xl_line,&a);
  return free(a.row),ok;
}
static int xl_open(const char *name, const u8 *p, int n) {
  I2EX e={0}; if (as_image() || !i2_exhead(p,n,&e)) return 0;
  if (!e.groups && !e.info.n && !e.part) return i2_exfree(&e),0;
  if (!st_begin(e.w,e.h)) return i2_exfree(&e),0;
  int ok=1;
  for (I2EX *a=&e; ok && a; a=a->next) ok=xl_layers(a);
  return i2_exfree(&e),j_done(ok);
}
static int xl_write(u16 *p, int stride, int y, int h, const float *t) {
  int w=D.w; Surf s=r_surf(w,h); if (!s.p) return 0;
  for (int i=J_LO; i<CS.nl; i++) {
    const Layer *l=J_LAY(i);
    if (l->kind!=L_FOLDER) {
      if (i<0) { FR(k,w*h) s.p[k]=D.bg; }
      else {
        memset(s.p,0,w*h*4),r_base(CS.l,i,i,D.f,(M){1,0,0,1,0,-y},255,0,0,&s);
        if (!io_ok()) return free(s.p),0;
        FR(k,w*h) if (s.p[k] && s.p[k]>>24<255) s.p[k]=unpremul(s.p[k]);
      }
      i2_xplanes(p,stride,w,h,s.p,t),p+=4*w;
    }
    if (l->mask) {
      FR(j,h) FR(x,w) p[j*stride+x]=i2_f16(l->mask[(y+j)*w+x]*(1.f/255));
      p+=w;
    }
  }
  return free(s.p),1;
}
static int xl_save(Buf *b) {
  if(j_groups())return j_effects(b,xl_save,0);
  int n=CS.nl-J_LO, nc=0;
  if (n<1 || n>9997) return 0;
  put32(b,0x1312f76),put32(b,1026),i2_exattr(b,"paintLayers","paintLayers",0,0);
  int at=b->n; put16(b,1),put16(b,n);
  for (int i=J_LO; i<CS.nl; i++) {
    const Layer *l=J_LAY(i);
    put8(b,(l->kind==L_FOLDER)|l->vis<<1|l->lock<<2|l->alock<<3|l->clip<<4|l->src<<5|l->open<<6|l->mhide<<7);
    put8(b,l->op),put8(b,l->blend),put8(b,l->depth),put(b,l->name,strlen(l->name)+1);
  }
  i2_put32(b,at-4,b->n-at),i2_exattr(b,"channels","chlist",0,0),at=b->n;
  for (int i=J_LO; i<CS.nl; i++) {
    const Layer *l=J_LAY(i); char name[29]="0000 "; strcpy(name+5,l->name);
    for (int k=4,v=i-J_LO; k--; v/=10) name[k]+=v%10;
    if (l->kind!=L_FOLDER) { FR(k,4) i2_xch(b,name,(const char *[]){"A","B","G","R"}[k]); nc+=4; }
    if (l->mask) i2_xch(b,name,"mask"),nc++;
  }
  if (b->cap<0 || nc>16380 || (u64)(nc+4)*D.w*D.h>8ull*MEM_MAX) return 0;
  Img m=i2_flat(); if (!m.p) return 0;
  i2_exsave(b,&m,nc,at,xl_write);
  return free(m.p),b->cap>=0 && io_ok();
}
static const Fmt layers_fmts[] = {
  {"aseprite ase", "Aseprite sprite", FM_PROJECT | FM_OPEN | FM_SAVE, ase_open, ase_save},
  {"xcf", "GIMP image", FM_PROJECT | FM_OPEN | FM_SAVE, xf_open, xf_save},
  {"pspimage psp", "Paint Shop Pro", FM_PROJECT | FM_OPEN | FM_SAVE, ps_open, ps_save},
  {"tif tiff", "Layered TIFF", FM_PROJECT | FM_OPEN | FM_SAVE, tl_open, tl_save},
  {"exr", "Layered OpenEXR", FM_PROJECT | FM_OPEN | FM_SAVE, xl_open, xl_save},
  {0}};
