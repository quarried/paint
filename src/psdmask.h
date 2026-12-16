static void pm_box(Buf *b) { put(b,0,8),put32b(b,D.h),put32b(b,D.w); }
static void pm_header(Buf *b,const Layer *l) {
  if(!l->mask && !l->path.c)return put32b(b,0);
  int pos=p_mark(b,0),param=l->path.c?4+8*(l->pfeather>0)+!!l->mask:0;
  pm_box(b),put8(b,l->mask?0:255),put8(b,(l->mask?2*l->mhide:8+2*l->phide)+(param?16:0));
  if(param) {
    put8(b,param);if(l->mask)put8(b,255);
    put8(b,(l->pdensity*255+50)/100);
    if(param&8) {
      double d=l->pfeather;u64 u;
      memcpy(&u,&d,8),put32b(b,u>>32),put32b(b,u);
    }
  }
  put(b,0,(pos-b->n)&3),p_len(b,pos);
}
static void pm_point(Buf *b,M m,float x,float y) {
  V p=app(m,(V){x,y});
  put32b(b,(int)round(CL((double)p.y*16777216/D.h,-2147483648.,2147483647.)));
  put32b(b,(int)round(CL((double)p.x*16777216/D.w,-2147483648.,2147483647.)));
}
static void pm_write(Buf *b,const Layer *l) {
  Cel *c=l->path.c;
  if(!c)return;
  put(b,"8BIMvmsk",8);
  int pos=p_mark(b,0);
  put32b(b,3),put32b(b,l->pinvert|l->phide<<2);
  put16b(b,6),put(b,0,24),put16b(b,8),put16b(b,!c->ns),put(b,0,22);
  FR(i,c->ns) {
    Shape *s=c->s+i;
    for(int j=0,e;j<s->nn;j=e) {
      e=f_end(s,j);
      if(e-j>65535){b->cap=-1;return;}
      put16b(b,0),put16b(b,e-j),put16b(b,j?-1:s->pathop^1),put16b(b,1),put(b,0,18);
      for(int k=j;k<e;k++) {
        Node n=s->n[k];
        put16b(b,2),pm_point(b,s->m,n.x+n.ix,n.y+n.iy),pm_point(b,s->m,n.x,n.y),pm_point(b,s->m,n.x+n.ox,n.y+n.oy);
      }
    }
  }
  put(b,0,(pos-b->n)&3),p_len(b,pos);
}
static V pm_readpoint(Rd *r) {
  float y=(int32_t)rd32b(r)*(D.h/16777216.f),x=(int32_t)rd32b(r)*(D.w/16777216.f);
  return (V){x,y};
}
static int pm_read(Layer *l,Rd r,int density,float feather) {
  if(l->kind==L_FOLDER || rd32b(&r)!=3)return 0;
  int flags=rd32b(&r),initial=1;
  Cel *c=cel_new();if(!c)return 0;
  while(r.n-r.i>=26 && !r.err) {
    int kind=rd16b(&r),n=rd16b(&r),op=(int16_t)rd16b(&r);
    rdn(&r,20);
    if(kind==8)initial=n;
    if((kind!=0 && kind!=3) || !n)continue;
    if(n>(r.n-r.i)/26)goto fail;
    if(op!=-1 || !c->ns) {
      Shape s={.kind=S_PATH,.closed=kind==0,.m=ID,.alpha=1,.fill=f_solid(~0u),.pathop=op>=0 && op<=3?op^1:0};
      if(!f_put(c,c->ns,s))goto fail;
    }
    Shape *s=c->s+c->ns-1;
    if(!resize_array(&s->n,s->nn+n,sizeof(Node)))goto fail;
    FR(j,n) {
      int k=rd16b(&r);
      if(k!=kind+1 && k!=kind+2)goto fail;
      V a=pm_readpoint(&r),v=pm_readpoint(&r),d=pm_readpoint(&r);
      s->n[s->nn++]=(Node){v.x,v.y,a.x-v.x,a.y-v.y,d.x-v.x,d.y-v.y,1,!j};
    }
  }
  if(r.err || r.n-r.i>3)goto fail;
  l->path=(Key){.m=ID,.alpha=1,.c=c},l->phide=!!(flags&4),l->pinvert=(flags&1)^(!c->ns && !initial);
  l->pdensity=(density*100+127)/255,l->pfeather=feather;
  return 1;
fail:
  return cel_free(c),0;
}
