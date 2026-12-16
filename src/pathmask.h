enum { PM_NEW, PM_SET, PM_BELOW, PM_EDIT, PM_TOGGLE, PM_SELECT, PM_INVERT, PM_DROP, PM_APPLY, PM_RASTER };

static int path_clip(const Layer *l,M m,Surf *dst,u8 *out) {
  Cel *c=l->path.c;
  int w=dst?dst->w:D.w,h=dst?dst->h:D.h,any=0;
  float r=MIN(250,l->pfeather*f_scale(m));
  int p=r_pad(r);
  Surf s=r_push(w+2*p,h+2*p);
  if(!s.p)return r_open--,0;
  m.e+=p,m.f+=p;
  FR(i,c->ns) {
    Shape q=c->s[i];
    if(q.kind!=S_PATH || q.nn<2)continue;
    q.closed=1,q.fill=f_solid(~0u),q.line.kind=P_NONE,q.width=q.blur=q.glow=q.shadow=q.tint=0,q.alpha=1;
    if(!q.pathop)shapes_draw(&q,1,m,1,0,&s);
    else {
      Surf t=r_push(s.w,s.h);
      if(!t.p)return r_open-=2,0;
      shapes_draw(&q,1,m,1,0,&t);
      FR(j,t.w*t.h) {
        int a=!any && q.pathop>=2?255:s.p[j]>>24,b=t.p[j]>>24;
        int v=q.pathop==1?a*(255-b)+b*(255-a):q.pathop==2?a*b:MAX(a-b,0)*255;
        s.p[j]=((v+127)/255)*0x01010101u;
      }
      r_open--;
    }
    any=1;
  }
  u8 *a=(u8 *)s.p;
  if(r>0 && any) {
    FR(i,s.w*s.h)a[i]=s.p[i]>>24;
    if(!r_soft(a,s.w,s.w,s.h,r))return r_open--,0;
  }
  FR(y,h)FR(x,w) {
    int i=y*w+x,v=!any?255:p?a[(y+p)*s.w+x+p]:s.p[i]>>24;
    v=255-((l->pinvert?v:255-v)*l->pdensity+50)/100;
    if(out)out[i]=v;
    else dst->p[i]=scale8(dst->p[i],v);
  }
  return r_open--,io_ok();
}
static int path_can(int op) {
  if(D.lay<0 || D.lay>=CS.nl || LY.kind==L_FOLDER)return 0;
  if(op==PM_SELECT || (op==PM_EDIT && LY.pedit))return !!LY.path.c;
  if(!r_editable())return 0;
  if(op==PM_NEW)return !LY.path.c;
  if(op!=PM_SET && op!=PM_BELOW)return !!LY.path.c;
  if(op==PM_BELOW) {
    if(!D.lay)return 0;
    Layer *b=&LY-1;
    if(b->kind==L_FOLDER || b->depth!=LY.depth || !b->vis || b->lock || b->path.c)return 0;
  } else if(LY.path.c)return 0;
  Cel *c=f_cel();
  if(c)FR(i,c->ns)if(c->s[i].sel && c->s[i].kind==S_PATH && c->s[i].nn>=2)return 1;
  return 0;
}
static void path_setting(int feather,float v) {
  if(!path_can(PM_EDIT) || !r_editable())return;
  v=feather?CL(v,0,250):roundf(CL(v,0,100));
  f_finish(),undo_push();
  if(feather)LY.pfeather=v;else LY.pdensity=v;
  dirty_all(),ui_dirty();
}
static void path_mask(int op) {
  ras_commit(),f_finish();
  if(!path_can(op))return;
  F.node=-1,F.co=0;
  if(op==PM_APPLY)return r_applymask(1);
  if(op==PM_NEW || op==PM_SET || op==PM_BELOW) {
    Cel *c=cel_new();
    if(!c)return;
    if(op!=PM_NEW) {
      Cel *src=f_view();
      if(src)FR(i,src->ns) {
        Shape *s=src->s+i;
        if(!s->sel || s->kind!=S_PATH || s->nn<2)continue;
        Shape q=f_dup(s);
        if(!q.n)return shape_free(&q),cel_free(c);
        q.m=mul(F.km,q.m),q.closed=1,q.fill=f_solid(~0u),q.line.kind=P_NONE;
        if(!f_put(c,c->ns,q))return cel_free(c);
      }
      if(!c->ns)return cel_free(c);
      f_bake(c);
    }
    undo_push();
    if(op==PM_BELOW)LY.pedit=0,D.lay--;
    LY.path=(Key){.c=c,.m=ID,.alpha=1},LY.phide=LY.pinvert=LY.pfeather=LY.medit=0,LY.pdensity=100,LY.pedit=1;
    A.tool=op==PM_NEW?T_PEN:T_SUBSEL;
    toast(op==PM_NEW?"Draw a vector mask with the Pen or shape tools":"Editing vector mask");
  } else if(op==PM_EDIT) {
    if(!LY.pedit && LY.phide)undo_push(),LY.phide=0;
    LY.pedit^=1;
    if(LY.pedit) {
      LY.medit=0,A.tool=T_SUBSEL;
    }
    toast(LY.pedit?"Editing vector mask":"Editing layer");
  } else if(op==PM_SELECT || op==PM_RASTER) {
    if(op==PM_RASTER && LY.mask && LY.phide!=LY.mhide)return toast("Enable both masks or disable both before merging");
    u8 *m=r_mask(0);
    if(!m || !path_clip(&LY,ID,0,m))return r_unmask(m),toast("Not enough memory for the vector mask");
    if(op==PM_SELECT)return r_select(m,A.mods);
    undo_push();
    if(LY.mask)FR(i,D.w*D.h)m[i]=(m[i]*LY.mask[i]+127)/255;
    r_unmask(LY.mask),LY.mask=m,LY.mhide=LY.phide,LY.medit=!LY.mhide,op=PM_DROP;
  } else undo_push();
  if(op==PM_INVERT)LY.pinvert^=1;
  if(op==PM_TOGGLE)LY.phide^=1,LY.pedit=0;
  if(op==PM_DROP)cel_free(LY.path.c),LY.path=(Key){0},LY.pedit=LY.phide=LY.pinvert=LY.pdensity=LY.pfeather=0;
  dirty_all(),ui_dirty();
}
