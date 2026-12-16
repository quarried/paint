typedef struct { const u8 *p; int n,size,last; } TIndex;
typedef struct { Rd data; TIndex chars,global,local,fd; int set,enc,sel,vs,v2; } TCff;
enum { T_FACES = 7 };
typedef struct {
  u32 id,legacy; int listed; void *host; char name[96],family[96],style[64],ps[96]; int em, ng, nh, longloc, fmt, nc, nk;
  Rd glyf, loca, cmap, hmtx, kern; TCff cff;
} TFont;
static int font_preview;
static TFont t_fonts[LEN(font_names)];
static u32 font_id(int i) { return (unsigned)i >= (u32)font_count ? 0 : i < T_FACES ? (u32)i : t_fonts[i].id; }
static u32 font_index(u32 id) {
  if (id < T_FACES) return id;
  if(id==FONT_TEMP)return font_preview?LEN(t_fonts)-1:0;
  for (int i = T_FACES; i < font_count; i++) if (id == t_fonts[i].id || id == t_fonts[i].legacy) return i;
  return 0;
}
static int t_short(Rd r, int i) { r.i = i; return rd16b(&r); }
static u32 t_long(Rd r, int i) { r.i = i; return rd32b(&r); }
static Rd t_span(Rd d, u32 off, u32 n) { return off <= (u32)d.n && n <= (u32)d.n-off ? (Rd){d.p+off,(int)n} : (Rd){0}; }
static Rd t_tab(Rd d, int at, const char *tag) {
  if(at<0 || at>d.n-12)return (Rd){0};
  d.i = at+4; int n = rd16b(&d); if (n > 1024) return (Rd){0};
  d.i += 6;
  FR(i,n) {
    const u8 *p = rdn(&d,16); if (!p) break;
    if (!memcmp(p,tag,4)) return t_span(d,t_long(d,d.i-8),t_long(d,d.i-4));
  }
  return (Rd){0};
}
static u32 t_pos(TIndex a,int i) {
  const u8 *p=a.p+a.size*i; u32 n=0; FR(k,a.size) n=n*256+p[k]; return n;
}
static TIndex t_index(Rd *r,int v2) {
  u32 n=v2 ? rd32b(r) : (u32)rd16b(r); TIndex a={0};
  if (!n) return a;
  int k=rd8(r); if (n>65536 || k<1 || k>4) return r->err=1,a;
  a=(TIndex){rdn(r,k*(n+1)),n,k};
  if (!a.p || t_pos(a,0)!=1 || (u32)(a.last=t_pos(a,n))>(u32)(r->n-r->i+1) || a.last<1) return r->err=1,(TIndex){0};
  return r->i+=a.last-1,a;
}
static Rd t_item(TIndex a,int i) {
  if ((u32)i>=(u32)a.n) return (Rd){0};
  u32 l=t_pos(a,i),h=t_pos(a,i+1); if (!l || l>h || h>(u32)a.last) return (Rd){0};
  return (Rd){a.p+a.size*(a.n+1)+l-1,h-l};
}
static int t_num(Rd *r,int b) {
  if (b==28) return (int16_t)rd16b(r);
  if (b==29) return (int32_t)rd32b(r);
  if (b<247) return b-139;
  return b<251 ? 108+((b-247)<<8)+rd8(r) : -108-((b-251)<<8)-rd8(r);
}
typedef struct { int chars,fd,sel,set,enc,lsub,priv,len,vs,vi; } TDict;
static TDict t_dict(Rd r) {
  TDict d={0}; int a=0,v=0;
  while (r.i<r.n && !r.err) {
    int b=rd8(&r);
    if (b==30) { while (!r.err && (rd8(&r)&15)!=15) {} a=v,v=0; continue; }
    if (b==28 || b==29 || b>=32) { a=v,v=t_num(&r,b); continue; }
    if (b==12) b=256+rd8(&r);
    if (b==17) d.chars=v; else if (b==18) d.priv=v,d.len=a;
    else if (b==19) d.lsub=v; else if (b==15) d.set=v; else if (b==16) d.enc=v;
    else if (b==292) d.fd=v; else if (b==293) d.sel=v; else if (b==24) d.vs=v; else if (b==22) d.vi=v;
    a=v=0;
  }
  return d;
}
static TIndex t_locals(TCff *c,TDict d,int *vi) {
  Rd r=c->data; TDict p=t_dict(t_span(r,d.priv,d.len));
  if (vi) *vi=p.vi;
  if (d.priv<0 || p.lsub<=0 || d.priv>r.n-p.lsub) return (TIndex){0};
  return r.i=d.priv+p.lsub,t_index(&r,c->v2);
}
static int t_cff(TCff *c,Rd r) {
  if (r.n<5 || (*r.p!=1 && *r.p!=2) || r.p[2]<4 || r.p[2]>=r.n) return 0;
  c->data=r,c->v2=*r.p==2,r.i=r.p[2];
  Rd top;
  if (c->v2) {
    int n=t_short(r,3); top=t_span(r,r.i,n); if (!top.n) return 0; r.i+=n;
  } else {
    t_index(&r,0),top=t_item(t_index(&r,0),0),t_index(&r,0);
  }
  c->global=t_index(&r,c->v2);
  TDict d=t_dict(top);
  if (r.err || d.chars<=0 || d.chars>=r.n || d.fd<0 || d.fd>=r.n || d.sel<0 || d.sel>=r.n || d.vs<0 || d.vs>=r.n) return 0;
  c->set=d.set,c->sel=d.sel,c->enc=d.enc,c->vs=d.vs;
  r.i=d.chars,c->chars=t_index(&r,c->v2);
  if (d.fd) r.i=d.fd,c->fd=t_index(&r,c->v2);
  else c->local=t_locals(c,d,0);
  return !r.err && c->chars.n && (!d.fd || c->fd.n);
}
static int t_fd(TCff *c,int g) {
  Rd r=c->data; if (!c->sel) return 0;
  r.i=c->sel; int fmt=rd8(&r); if (!fmt) { r.i+=g; return rd8(&r); }
  if (fmt!=3 && fmt!=4) return -1;
  int k=fmt==3?3:6,n=fmt==3?rd16b(&r):(int)rd32b(&r),lo=0,hi=n;
  if (n<=0 || n>(r.n-r.i)/k) return -1;
  while (lo<hi) {
    int mid=(lo+hi)>>1,at=r.i+k*mid;
    if ((fmt==3?(u32)t_short(r,at):t_long(r,at))<=(u32)g) lo=mid+1; else hi=mid;
  }
  if (!lo) return -1;
  return fmt==3?r.p[r.i+3*lo-1]:t_short(r,r.i+6*lo-2);
}
typedef struct { TCff *c; TIndex local; Shape *s; float x,y,k,v[513],tmp[32]; int n,first,stems,fuel,vs; } TPen;
static void t_seg(TPen *t,int move,float x,float y,float a,float b,float c,float d) {
  Shape *s=t->s;
  if (s->nn>=262144 || (!move && s->nn<=t->first) || fabsf(t->x)+fabsf(t->y)>1e6f) { t->fuel=-1; return; }
  if (move) t->first=s->nn;
  else s->n[s->nn-1].ox=a*t->k,s->n[s->nn-1].oy=-b*t->k;
  t->x+=(x+a+c)*t->k,t->y-=(y+b+d)*t->k;
  if(!R_PUSH(s->n,s->nn,(Node){.x=t->x,.y=t->y,.ix=-c*t->k,.iy=d*t->k,.brk=move,.w=1}))t->fuel=-1;
}
static void t_curve(TPen *t,float *v) { t_seg(t,0,v[2],v[3],v[0],v[1],v[4],v[5]); }
static int t_ops(TPen *t,int op) {
  int n=t->n; float *v=t->v+n;
  if (op==23) { if (n==LEN(t->v)) return 0; *v=.5f,t->n++; }
  else if (n<1) return 0;
  else if (op==5) v[-1]=!v[-1];
  else if (op==9) v[-1]=fabsf(v[-1]);
  else if (op==14) v[-1]=-v[-1];
  else if (op==18) t->n--;
  else if (op==21) v[-1]=t->tmp[(int)v[-1]&31];
  else if (op==26) v[-1]=sqrtf(fabsf(v[-1]));
  else if (op==27 && n<LEN(t->v)) *v=v[-1],t->n++;
  else if (n<2) return 0;
  else if (op==28) { float a=v[-2]; v[-2]=v[-1],v[-1]=a; }
  else if (op==29) { int i=v[-1]; v[-1]=v[-2-CL(i,0,n-2)]; }
  else if (op==20) t->tmp[(int)v[-1]&31]=v[-2],t->n-=2;
  else if (op==22 && n>=4) v[-4]=v[-2]<=v[-1]?v[-4]:v[-3],t->n-=3;
  else if (op==30) {
    int count=v[-2],p=v[-1]; if (count<1 || count>n-2) return 0;
    float z[513]; p=((p%count)+count)%count,v-=count+2;
    FR(i,count) z[(i+p)%count]=v[i];
    memcpy(v,z,count*sizeof(float)),t->n-=2;
  } else {
    float a=v[-2],b=v[-1];
    if (op==3) a=a && b; else if (op==4) a=a || b; else if (op==10) a+=b; else if (op==11) a-=b;
    else if (op==12 && b) a/=b; else if (op==15) a=a==b; else if (op==24) a*=b; else return 0;
    if (!(fabsf(a)<1e7f)) return 0;
    v[-2]=a,t->n--;
  }
  return 1;
}
static int t_char(TPen *t,Rd r,int depth) {
  if (depth>12) return 0;
  while (r.i<r.n && !r.err && --t->fuel>0) {
    int b=rd8(&r),n=t->n; float *v=t->v;
    if (b==28 || b>=32) {
      if (n>=LEN(t->v)) return 0;
      v[t->n++]=b==255?(int32_t)rd32b(&r)/65536.f:t_num(&r,b); continue;
    }
    if (b==10 || b==29) {
      TIndex a=b==10?t->local:t->c->global; if (!n) return 0;
      Rd sub=t_item(a,(int)v[--t->n]+(a.n<1240?107:a.n<33900?1131:32768));
      if (!sub.p) return 0;
      int rc=t_char(t,sub,depth+1); if (rc!=1) return rc;
      continue;
    }
    if (b==11 || b==14) return b==11?1:2;
    if (b==15 && n) { t->vs=v[--t->n]; continue; }
    if (b==16 && n) {
      Rd f=t->c->data; int at=t->c->vs+2,j=t->vs,m=v[n-1];
      if (j<0 || j>=t_short(f,at+6) || m<1 || m>=n) return 0;
      u32 off=t_long(f,at+8+4*j); if (off>(u32)f.n) return 0;
      int k=t_short(f,at+off+4); if (m*k>n-1-m) return 0;
      t->n-=1+m*k; continue;
    }
    if (b==12) {
      int op=rd8(&r);
      if (op<34) { if (!t_ops(t,op)) return 0; continue; }
      if (op==34 && n==7) {
        t_seg(t,0,v[1],v[2],v[0],0,v[3],0),t_seg(t,0,v[5],-v[2],v[4],0,v[6],0);
      } else if (op==36 && n==9) {
        t_seg(t,0,v[2],v[3],v[0],v[1],v[4],0),t_seg(t,0,v[6],v[7],v[5],0,v[8],-v[1]-v[3]-v[7]);
      } else if ((op==35 && n==13) || (op==37 && n==11)) {
        if (op==37) {
          float x=0,y=0; FR(i,5) x+=v[2*i],y+=v[2*i+1];
          if (fabsf(x)>fabsf(y)) v[11]=-y; else v[11]=v[10],v[10]=-x;
        }
        t_curve(t,v),t_curve(t,v+6);
      } else return 0;
    } else if (b==1 || b==3 || b==18 || b==23 || b==19 || b==20) {
      t->stems+=n/2; if (b==19 || b==20) rdn(&r,(t->stems+7)>>3);
    } else if ((b==4 || b==22 || b==21) && n>=(b==21?2:1)) {
      t_seg(t,1,b==4?0:v[n-1-(b==21)],b==22?0:v[n-1],0,0,0,0);
    } else if (b==5 || b==25) {
      int m=n-(b==25?6:0); if (m<0 || m&1) return 0;
      for (int i=0;i<m;i+=2) t_seg(t,0,v[i],v[i+1],0,0,0,0);
      if (b==25) t_curve(t,v+m);
    } else if (b==6 || b==7) {
      FR(i,n) { int y=(b+i)&1; t_seg(t,0,y?0:v[i],y?v[i]:0,0,0,0,0); }
    } else if (b==8 || b==24) {
      int m=n-(b==24?2:0); if (m<0 || m%6) return 0;
      for (int i=0;i<m;i+=6) t_curve(t,v+i);
      if (b==24) t_seg(t,0,v[m],v[m+1],0,0,0,0);
    } else if (b==26 || b==27 || b==30 || b==31) {
      int horizontal=b&1,alt=b>=30;
      float a=!alt && (n&1) ? (n--,*v++) : 0;
      while (n>=4) {
        float z=alt && n==5?v[4]:0;
        int last=horizontal^alt;
        t_seg(t,0,v[1],v[2],horizontal?v[0]:a,horizontal?a:v[0],last?v[3]:z,last?z:v[3]);
        horizontal=last,a=0,v+=4,n-=4;
      }
    } else return 0;
    t->n=0;
  }
  return !r.err && t->fuel>0;
}
static void t_type2(Shape *s,TFont *f,int glyph,float x,float y) {
  TCff *c=&f->cff;
  TPen p={.s=s,.c=c,.x=x,.y=y,.k=1.f/f->em,.first=s->nn,.fuel=65536,.local=c->local};
  if (c->fd.n) p.local=t_locals(c,t_dict(t_item(c->fd,t_fd(c,glyph))),&p.vs);
  int n=s->nn; if (!t_char(&p,t_item(c->chars,glyph),0)) s->nn=n;
}
static int t_find(TFont *f, u32 c) {
  Rd a = f->cmap; int i = 0, b = f->nc, t = f->fmt, k = 0;
  if (t == 0) return c<256 && a.p && a.p[6+c]<f->ng ? a.p[6+c] : 0;
  if (t == 6) { c-=t_short(a,6); if (c>=(u32)b) return 0; int g=t_short(a,10+2*c); return g<f->ng ? g : 0; }
  if (t == 12 || t == 13) {
    while (i < b) { int j = (i+b)>>1; if (c > t_long(a,20+j*12)) i = j+1; else b = j; }
    if (i == f->nc || c < t_long(a,16+i*12)) return 0;
    u32 g = t_long(a,24+i*12) + (t == 13 ? 0 : c-t_long(a,16+i*12)); return g < (u32)f->ng ? (int)g : 0;
  }
  if (c >= 65535) return 0;
  while (i < b) { int j = (i+b)>>1; if (c > (u32)t_short(a,14+j*2)) i = j+1; else b = j; }
  if (i == f->nc) return 0;
  i = 16+2*(f->nc+i);
  int q = t_short(a,i), d = t_short(a,i+2*f->nc), j = i+4*f->nc, r = t_short(a,j);
  if ((int)c < q) return 0;
  k = r ? t_short(a,j+r+2*((int)c-q)) : (int)c;
  if (k || !r) k = (k+d)&65535;
  return k < f->ng ? k : 0;
}
static int t_kern(TFont *f, int a, int b) {
  if (!a || !b) return 0;
  u32 p = (u32)a<<16 | b; int l = 0, r = f->nk;
  while (l < r) { int i = (l+r)>>1; u32 k = t_long(f->kern,18+6*i); if (k == p) return (int16_t)t_short(f->kern,22+6*i); if (p > k) l = i+1; else r = i; }
  return 0;
}
static void t_names(TFont *f,Rd n,const char *name) {
  int nn=MIN(t_short(n,2),MIN((n.n-6)/12,4096)),base=t_short(n,4),best[4]={0};
  char *out[]={f->name,f->family,f->style,f->ps};
  int cap[]={sizeof f->name,sizeof f->family,sizeof f->style,sizeof f->ps};
  FR(i,nn) {
    int p=6+i*12,platform=t_short(n,p),kind=t_short(n,p+6);
    int k=kind==4?0:kind==1||kind==16?1:kind==2||kind==17?2:kind==6?3:-1;
    if(k<0 || (platform!=0 && platform!=3 && platform!=1))continue;
    int score=(kind>6)*8+(platform!=1)*2+(t_short(n,p+4)==1033)*4+1;
    if(score<=best[k])continue;
    Rd a=t_span(n,base+t_short(n,p+10),t_short(n,p+8));int j=0;
    while(a.i<a.n && j<=cap[k]-5) {
      int c=platform==1?rd8(&a):rd16b(&a);
      if(c>=0xd800 && c<=0xdbff) {
        int t=rd16b(&a);if(t<0xdc00 || t>0xdfff)continue;
        c=65536+((c-0xd800)<<10)+(t-0xdc00);
      }
      if(c>=32 && (c<0xd800 || c>0xdfff))j+=utf_write(out[k]+j,c);
    }
    if(j)out[k][j]=0,best[k]=score;
  }
  if(!*f->name)snprintf(f->name,sizeof f->name,"%.*s",(int)strcspn(name,"."),*f->family?f->family:name);
}
static int t_face(TFont *f, Rd d, int at, const char *name) {
  if (at < 0 || at > d.n-12 || (t_long(d,at) != 65536 && memcmp(d.p+at,"true",4) && memcmp(d.p+at,"OTTO",4))) return 0;
  Rd h = t_tab(d,at,"head"), n = t_tab(d,at,"name"), m = t_tab(d,at,"cmap");
  f->glyf = t_tab(d,at,"glyf"), f->loca = t_tab(d,at,"loca"), f->hmtx = t_tab(d,at,"hmtx"), f->kern = t_tab(d,at,"kern");
  f->em = t_short(h,18), f->longloc = t_short(h,50), f->ng = t_short(t_tab(d,at,"maxp"),4), f->nh = t_short(t_tab(d,at,"hhea"),34);
  if (h.n < 54 || f->em < 16 || f->em > 16384 || !f->nh || f->nh > f->ng || f->hmtx.n < 4*f->nh) return 0;
  if (!f->glyf.n) {
    Rd c=t_tab(d,at,"CFF "); if (!c.n) c=t_tab(d,at,"CFF2");
    if (!t_cff(&f->cff,c) || f->cff.chars.n!=f->ng) return 0;
  } else if (f->longloc>1 || f->loca.n<(f->ng+1)*(f->longloc?4:2)) return 0;
  if (f->kern.n >= 18 && !t_short(f->kern,0) && t_short(f->kern,8) == 1) f->nk = MIN(t_short(f->kern,10),(f->kern.n-18)/6);
  int best = 0, nm = t_short(m,2);
  FR(i,nm) {
    int p = 4+8*i, plat = t_short(m,p), enc = t_short(m,p+2); u32 off = t_long(m,p+4);
    if (off >= (u32)m.n || (plat && plat!=1 && (plat != 3 || (enc && enc != 1 && enc != 10)))) continue;
    int t = t_short(m,off), score=t==12 ? 4 : t==4 ? 3 : t==13 ? 2 : t==6 || !t;
    if (score <= best) continue;
    Rd a = t_span(m,off,t < 12 ? t_short(m,off+2) : t_long(m,off+4));
    if (!t || t==6) {
      int n=t==6?t_short(a,8):256;
      if (n && a.n>=(t==6?10+2*n:262)) f->fmt=t,f->cmap=a,f->nc=n,best=score;
      continue;
    }
    u32 nc = t == 4 ? t_short(a,6)/2 : t_long(a,12);
    if (a.n < 16 || !nc || nc > (u32)(a.n-16)/(t == 4 ? 8 : 12)) continue;
    f->fmt = t, f->cmap = a, f->nc = nc, best = score;
  }
  if (!best) return 0;
  t_names(f,n,name);
  return 1;
}
static Buf t_woff(Rd d) {
  int n = t_short(d,12); Buf b = {0};
  if (!n || n > 1024 || 44+20*n > d.n) return b;
  put32b(&b,t_long(d,4)), put16b(&b,n), put(&b,0,6+16*n);
  FR(i,n) {
    int p = 44+20*i; Rd a = t_span(d,t_long(d,p+4),t_long(d,p+8)); u32 len = t_long(d,p+12);
    if (!a.p || (u32)a.n > len || len > (1u<<26)-b.n || !z_room(&b,len)) goto fail;
    u8 *q = b.p+12+16*i; memcpy(q,d.p+p,4), memcpy(q+4,d.p+p+16,4), memcpy(q+12,d.p+p+12,4);
    FR(k,4) q[8+k] = (u32)b.n>>(24-8*k);
    if (len == (u32)a.n) put(&b,a.p,a.n);
    else {
      int k = 0; u8 *r = z_inflate(a.p,a.n,0,&k,(int)len);
      if (!r || (u32)k != len) { free(r); goto fail; }
      put(&b,r,k), free(r);
    }
  }
  return b;
  fail: free(b.p); return (Buf){0};
}
typedef struct { int pos,id;float x,sc,base;u8 flags; } TChar;
typedef struct { Shape *s;int fail,first; } TPath;
static void t_pathpoint(TPath *t,V v,V h,int move) {
  Shape *s=t->s;
  if(t->fail||s->nn>=262144||!isfinite(v.x+v.y+h.x+h.y)||fabsf(v.x)+fabsf(v.y)>1e6f||
     !R_PUSH(s->n,s->nn,(Node){v.x,v.y,h.x,h.y,0,0,1,move}))t->fail=1;
}
static void t_move(TPath *t,V p) { t->first=t->s->nn,t_pathpoint(t,p,(V){0},1); }
static void t_lineto(TPath *t,V p) { t_pathpoint(t,p,(V){0},0); }
static void t_cubicto(TPath *t,V a,V b,V p) {
  if(t->fail||t->s->nn<=t->first)return;
  Node *z=t->s->n+t->s->nn-1;
  z->ox=a.x-z->x,z->oy=a.y-z->y,t_pathpoint(t,p,(V){b.x-p.x,b.y-p.y},0);
}
static void t_quadto(TPath *t,V a,V p) {
  if(t->fail||t->s->nn<=t->first)return;
  Node *z=t->s->n+t->s->nn-1;
  t_cubicto(t,f_lv((V){z->x,z->y},a,2.f/3),f_lv(p,a,2.f/3),p);
}
static void t_closepath(TPath *t) {
  Shape *s=t->s;
  if(t->fail||s->nn<=t->first)return;
  Node *a=s->n+t->first,*b=s->n+s->nn-1;
  if(a==b)s->nn--;
  else if(a->x==b->x&&a->y==b->y)a->ix=b->ix,a->iy=b->iy,s->nn--;
}
static struct {
  void *(*open)(const Face *);
  void (*close)(void *);
  int (*line)(void *,const char *,int,float,int,float,TChar *,Shape *,float *);
} shaper;
static void u_restyle(int);
#include "fonts.h"
static const Fmt type_fmts[] = {{"ttf ttc otf otc woff","TrueType & OpenType",FM_FONT|FM_OPEN,t_load,0},{0}};
typedef struct { V v; u8 flag, end; } TPt;
typedef struct { TPt *p; int n, fuel; } TBody;
static u32 t_off(TFont *f, int g) { return f->longloc ? t_long(f->loca,g*4) : t_short(f->loca,g*2)*2; }
static int t_points(TFont *f, int g, TBody *o, int depth) {
  if (g >= f->ng || depth > 14 || --o->fuel < 0) return 0;
  u32 i = t_off(f,g), j = t_off(f,g+1); if (i == j) return 1;
  Rd r = t_span(f->glyf,i,j-i); if (r.n < 10) return 0;
  int contours = (int16_t)rd16b(&r), base = o->n; r.i = 10;
  if (contours >= 0) {
    if (!contours) return 1;
    int n = 1+t_short(r,8+contours*2);
    if (n < contours || n+base > 65536 || 12+contours*2 > r.n) return 0;
    TPt *p = realloc(o->p, (size_t)(base+n)*sizeof *p); if (!p) return 0;
    o->p = p, p += base, o->n += n, memset(p,0,n*sizeof *p);
    int prev = -1; FR(k,contours) {
      int a = rd16b(&r); if (a <= prev || a >= n) return 0;
      p[a].end = 1, prev = a;
    }
    int inst = rd16b(&r); rdn(&r,inst);
    for (int k = 0; k < n;) {
      int b = rd8(&r), count = (b&8 ? rd8(&r) : 0)+1;
      if (r.err || k+count > n) return 0;
      FR(a,count) p[k++].flag = b;
    }
    FR(c,2) {
      int x = 0;
      FR(k,n) {
        int a = p[k].flag>>c;
        x += a&2 ? (a&16 ? 1 : -1)*rd8(&r) : a&16 ? 0 : (int16_t)rd16b(&r);
        if (r.err || x < -131072 || x > 131072) return 0;
        if (c) p[k].v.y = x; else p[k].v.x = x;
      }
    }
    return 1;
  }
  int flags;
  do {
    flags = rd16b(&r);
    int id = rd16b(&r), x = flags&1 ? rd16b(&r) : rd8(&r), y = flags&1 ? rd16b(&r) : rd8(&r), from = o->n;
    M m = ID;
    if (flags&8) m.a = m.d = (int16_t)rd16b(&r)/16384.f;
    else if (flags&64) m.a = (int16_t)rd16b(&r)/16384.f, m.d = (int16_t)rd16b(&r)/16384.f;
    else if (flags&128) m.a = (int16_t)rd16b(&r)/16384.f, m.b = (int16_t)rd16b(&r)/16384.f, m.c = (int16_t)rd16b(&r)/16384.f, m.d = (int16_t)rd16b(&r)/16384.f;
    if (r.err || !t_points(f,id,o,depth+1)) return 0;
    V offset;
    if (flags&2) {
      offset = (V){flags&1 ? (int16_t)x : (int8_t)x,flags&1 ? (int16_t)y : (int8_t)y};
      if (flags&2048) offset = app(m,offset);
    } else {
      if (base+x >= from || from+y >= o->n) return 0;
      offset = f_add(o->p[base+x].v,app(m,o->p[from+y].v),-1);
    }
    m.e = offset.x, m.f = offset.y;
    for (int k = from; k < o->n; k++) {
      V v = o->p[k].v = app(m,o->p[k].v); if (fabsf(v.x)+fabsf(v.y)>1e6f) return 0;
    }
  } while (flags&32);
  return 1;
}
static void t_outline(Shape *s, TFont *f, int g, float x, float y) {
  if (f->cff.chars.n) { t_type2(s,f,g,x,y); return; }
  TBody o = {.fuel=256};
  if (!t_points(f,g,&o,0) || s->nn+o.n > 262144) { free(o.p); return; }
  FR(i,o.n) o.p[i].v = (V){x+o.p[i].v.x/f->em,y-o.p[i].v.y/f->em};
  for (int i = 0, j; i < o.n; i = j+1) {
    j = i; while (j+1 < o.n && !o.p[j].end) j++;
    if (i == j) continue;
    TPt *p = o.p; int at = s->nn, k = i, end = j;
    V a = p[i].flag&1 ? p[k++].v : p[j].flag&1 ? p[end--].v : f_lv(p[j].v,p[i].v,.5f);
    if(!R_PUSH(s->n,s->nn,(Node){.x=a.x,.y=a.y,.brk=1,.w=1}))break;
    while (k <= end) {
      TPt v = p[k++]; V z = v.v, h = {0};
      if (!(v.flag&1)) {
        z = k > end ? a : p[k].flag&1 ? p[k++].v : f_lv(v.v,p[k].v,.5f);
        Node *last = s->n+s->nn-1; last->ox = (v.v.x-last->x)*(2.f/3), last->oy = (v.v.y-last->y)*(2.f/3);
        h = (V){(v.v.x-z.x)*(2.f/3),(v.v.y-z.y)*(2.f/3)};
      }
      if (k > end && z.x == a.x && z.y == a.y) s->n[at].ix = h.x, s->n[at].iy = h.y;
      else if(!R_PUSH(s->n,s->nn,(Node){z.x,z.y,h.x,h.y,0,0,1,0}))return free(o.p);
    }
  }
  free(o.p);
}
static float t_width(const Shape *s) { return s->font == 1 ? .147f : s->font == 3 ? .073f : TEXT_W; }
static float t_scale(const Shape *s) { return s->font == 4 ? .72f : s->font == 5 ? 1.36f : 1; }
static int u_letter(int);
static float t_adv(u32 ch) {
  if(ch>255)ch=u_letter(ch);
  static float widths[257]; int i = ch<256 ? ch : 256;
  if (!widths[i]) { V o[256]; u8 b[256]; glyph(ch,o,b,LEN(o),widths+i); }
  return widths[i];
}
static void f_flat(const Shape *, M, float);
#include "textcurve.h"
#include "textstyle.h"
static int t_line(const Shape *s,int j,float *w) { return t_shape(s,j,w,0,0); }
static void t_letter(const Shape *s,M m,int i,float y) {
  TChar a=t_ch[i],next=t_ch[i+1];
  V o[256];u8 b[256];float adv,x=a.x;
  float sx=t_sx(s)*a.sc,sy=t_sy(s)*a.sc;
  float sc=t_scale(s),sl=(s->font==2?-.24f:s->font==3?-.37f:0)-(a.flags&TF_ITALIC?.23f:0);
  int count=glyph(a.id,o,b,LEN(o),&adv);
  if(s->font==6)x+=(.69f-adv)*.5f*sx;
  float pen=(a.flags&TF_BOLD?1.5f:1)*a.sc;
  float slope=s->type.bend && fabsf(next.x-a.x)>.001f && a.flags==next.flags?(next.base-a.base)/(next.x-a.x):0;
  FR(k,count) {
    float dx=(o[k].x*sc+sl*o[k].y)*sx;
    if(!f_pt(app(m,t_curvept(s,(x+dx)*s->size,(y+a.base+sy*o[k].y+dx*slope)*s->size)),pen,!k||b[k]))break;
  }
  FR(k,2)if(a.flags&(TF_UNDER<<k)) {
    float h=y+a.base+(k?-.31f:.13f)*sy;
    f_pt(app(m,t_curvept(s,a.x*s->size,h*s->size)),pen*.6f,1);
    f_pt(app(m,t_curvept(s,next.x*s->size,(h+slope*(next.x-a.x))*s->size)),pen*.6f,0);
  }
}
static float t_caretscale;
static V t_layout(const Shape *s,M m,int upto,float *wide,Shape *out) {
  t_caretscale=1;
  int filled=font_index(s->font)>=T_FACES;
  const char *t=t_str(s);
  float y=0;
  for(int j=0;;) {
    int n=t_shape(s,j,wide,y,out);
    if (n<0) return (V){0};
    FR(i,n) {
      TChar a=t_ch[i];
      if(a.pos>=upto) return t_caretscale=a.sc,(V){a.x*s->size,(y+a.base)*s->size};
      if(wide)continue;
      if(!filled)t_letter(s,m,i,y);
    }
    j=t_ch[n].pos;
    if(!t[j] || j>=upto) return t_caretscale=t_ch[n].sc,(V){t_ch[n].x*s->size,(y+t_ch[n].base)*s->size};
    y+=t_step(s),j++;
  }
}
static int t_nearest(const Shape *s,int n,float x) {
  int k=0;
  for(int i=1;i<=n;i++)if(fabsf(t_ch[i].x*s->size-x)<fabsf(t_ch[k].x*s->size-x))k=i;
  return k;
}
static int t_vertical(const Shape *s,int c,int down) {
  const char *t=t_str(s);
  float w=0;
  V p=t_layout(s,ID,c,&w,0);
  if(down) {
    while(t[c] && t[c]!='\n')c++;
    if(!t[c])return c;
    c++;
  } else {
    while(c && t[c-1]!='\n')c--;
    if(!c)return 0;
    c--;
    while(c && t[c-1]!='\n')c--;
  }
  int n=t_line(s,c,0);
  return n<0?c:t_ch[t_nearest(s,n,p.x)].pos;
}
static int t_pick(const Shape *s,V p) {
  const char *t=t_str(s);
  float z=s->size,lead=MAX(.01f,t_lead(s)),score=1e30f;
  float y=-s->type.shift*z-.3f*t_sy(s)*z;
  float extra=z*(fabsf(s->type.bend)+(*s->runs || s->type.flags&(TF_SUP|TF_SUB)?.6f*t_sy(s):0));
  int best=0;
  if(s->curve) {
    y=0;
    for(int j=0;;y+=lead) {
      int n=t_line(s,j,0);
      if(n<0)break;
      FR(i,n+1) {
        TChar a=t_ch[i];
        float d=f_dist(p,t_curvept(s,a.x*z,y+z*(a.base-.3f*t_sy(s)*a.sc)));
        if(d<score)score=d,best=a.pos;
      }
      j=t_ch[n].pos;
      if(!t[j])break;
      j++;
    }
    return best;
  }
  for(int j=0;;y+=lead) {
    const char *q=strchr(t+j,'\n');
    if(!q || y+lead*.5f+extra>=p.y) {
      int n=t_line(s,j,0);
      if(n<0)break;
      TChar a=t_ch[t_nearest(s,n,p.x)];
      float d=fabsf(y+z*(a.base+s->type.shift+.3f*t_sy(s)*(1-a.sc))-p.y);
      if(d<score)score=d,best=a.pos;
    }
    if(!q || y+lead*.5f-extra>=p.y)break;
    j=(int)(q-t)+1;
  }
  return best;
}
static void t_mark(const Shape *s,M m,int lo,int hi) {
  const char *t=t_str(s);
  float y=0,z=s->size;
  for(int j=0;j<hi;) {
    int n=t_line(s,j,0);
    if(n<0)return;
    if(t_ch[n].pos>=lo) {
      int a=0,b=n;
      while(a<n && t_ch[a].pos<lo)a++;
      while(b>0 && t_ch[b].pos>hi)b--;
      do {
        int k=a;
        while(k<b && t_ch[k].flags==t_ch[a].flags && t_ch[k].sc==t_ch[a].sc) {
          k++;if(s->type.bend || s->curve)break;
        }
        float x=t_ch[a].x*z,w=(t_ch[k].x+(k==n && hi>t_ch[n].pos?.32f:0))*z;
        float h=t_sy(s)*t_ch[a].sc*z,base=y+t_ch[a].base*z;
        float cx=(x+w)*.5f;
        ov_mark(mul(m,t_frame(s,cx)),(V){MIN(w,x)-cx,base-.86f*h},(V){MAX(w,x)-cx,base+.25f*h});
        a=k;
      }while(a<b);
    }
    j=t_ch[n].pos;
    if(!t[j])return;
    j++,y+=t_lead(s);
  }
}
static void t_bake(Shape *s) {
  if (s->kind != S_TEXT || (s->font >= T_FACES && !font_index(s->font))) return;
  free(s->n), s->n = 0, s->nn = 0;
  if (s->font >= T_FACES) t_layout(s,ID,T_MAX,0,s);
}
static Shape t_path(const Shape *s) {
  Shape p = *s; p.m = (M){s->size,0,0,s->size,0,0}, p.kind = S_PATH, p.closed = 1, p.text=0;
  return p;
}
static int t_filled(const Shape *s) { return s->nn || font_index(s->font) >= T_FACES; }
static V f_text(const Shape *s, M m, int upto, float *wide) {
  if (wide || !t_filled(s)) return t_layout(s,m,upto,wide,0);
  Shape p = t_path(s);
  if (!p.nn) p.n = 0, t_layout(s,ID,upto,0,&p);
  f_flat(&p,m,0);
  if (p.n != s->n) free(p.n);
  return (V){0};
}
static Box t_box(const Shape *s) {
  float z = s->size;
  if (s->nn) {
    Box b = f_nil;
    FR(i,s->nn) {
      Node *p = s->n+i; b = f_ext(b,(V){p->x*z,p->y*z});
      b = f_ext(b,(V){(p->x+p->ix)*z,(p->y+p->iy)*z});
      b = f_ext(b,(V){(p->x+p->ox)*z,(p->y+p->oy)*z});
    }
    return b;
  }
  if(s->curve && font_index(s->font)<T_FACES) {
    f_fl.n=0,t_layout(s,ID,T_MAX,0,0);
    Box b=f_nil;
    FR(i,f_fl.n)b=f_ext(b,(V){f_fl.p[i].x,f_fl.p[i].y});
    if(f_fl.n) {
      float d=z*t_width(s);
      return (Box){{b.a.x-d,b.a.y-d},{b.b.x+d,b.b.y+d}};
    }
    V p=t_curvept(s,0,0);
    return (Box){{p.x-z,p.y-z},{p.x+z,p.y+z}};
  }
  float w = z*.3f; V e = f_text(s,ID,T_MAX,&w); float x = -w*(s->align*.5f), pad = z*(s->font == 2 || s->font == 3 ? .4f : .09f);
  float h=t_sy(s)*z,base=-s->type.shift*z;
  pad=MAX(pad,pad*t_sx(s));
  int emphasis=s->type.flags;
  FR(i,LEN(s->runs))emphasis|=(u8)s->runs[i];
  if(emphasis&TF_BOLD)pad+=.06f*z;
  if(emphasis&TF_ITALIC)pad+=.33f*z*t_sx(s);
  return (Box){{x-pad+MIN(0,s->type.indent)*z,base-(1.18f+!!(emphasis&TF_SUP)*.4f)*h-MAX(0,s->type.bend)*z},
                {x+w+pad+MAX(0,s->type.indent)*z,e.y+(.36f+!!(emphasis&TF_SUB)*.2f)*h+MAX(0,-s->type.bend)*z}};
}
