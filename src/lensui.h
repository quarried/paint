#include "lens.h"
static struct {
  int tab,mode,sel,grid,dirty,on,drag,newline,point;
  LnGuide live;
} lu;
static int ln_open(int arg) {
  if(!r_begin(O_FILT,0))return 0;
  if(!r_op.back.s || !r_op.src || !r_op.c || !(r_op.img=r_flat(r_op.src,RR(CANVAS,1))))return ras_cancel(),toast("Not enough memory for lens correction"),0;
  FR(i,D.h+2)r_op.img[i*(D.w+2)+D.w+1]=0;
  memset(r_op.img+(D.h+1)*(D.w+2),0,(D.w+2)*4);
  lu=(__typeof__(lu)){.sel=-1,.tab=!!arg},ln=(Lens){.scale=100},ln_solve();
  return 1;
}
static void ln_preview(void) { lu.dirty=1,ui.wake=1; }
static void ln_tick(void) {
  if(!lu.dirty || r_op.k!=O_FILT || !r_op.img)return;
  lu.dirty=0,lu.on=0,r_restore(CANVAS),ln_solve();
  if(ui.dv[0] && (lm.n || ln.scale!=100 || ln.roll || ln.bend || ln.shift || ln.tilt || ln.light || ln.red || ln.blue)) {
    if(ln_render())lu.on=1;
    else r_restore(CANVAS),toast("Not enough memory for lens correction");
  }
  dirty_all();
}
static void ln_close(int ok) {
  if(ui.grab==IN_LENS)ui.grab=IN_NONE;
  if(r_op.k!=O_FILT || !r_op.img)return;
  if(ok) {
    if(!ui.dv[0])ui.dv[0]=1,ln_preview();
    ln_tick();
    if(lu.on)return r_end();
  }
  ras_cancel();
}
static LnGuide ln_show(int i) {
  if(!lu.on)return ln.g[i];
  LnGuide g=ln_target(ln.g[i]);
  FR(j,3)g.p[j]=ln_pixel(ln_mul(g.p[j],ln.scale*.01f));
  return g;
}
static V ln_pointer(float x,float y) { return app(r_op.mi,u_doc(x,y)); }
static V ln_screen(V p) { return u_scr(app(r_op.m,p)); }
static void ln_overlay(void) {
  R old=u_scissor(isect(ui.clip,ui.cv));
  if(lu.grid)FR(i,9) {
    float x=(i+1)*D.w*.1f,y=(i+1)*D.h*.1f;
    u_line(ln_screen((V){0,y}),ln_screen((V){D.w,y}),ui.lw,0x80ffffff,0x70452d1a,DP(4),0);
    u_line(ln_screen((V){x,0}),ln_screen((V){x,D.h}),ui.lw,0x80ffffff,0x70452d1a,DP(4),0);
  }
  if(!lu.tab)FR(i,ln.n+(lu.drag && lu.newline)) {
    int on=i==lu.sel;
    LnGuide g=lu.drag && on?lu.live:ln_show(i);
    V p=g.p[0];
    FR(j,24) {
      V q=ln_curve(g,(j+1)/24.f);
      ov_line(app(r_op.m,p),app(r_op.m,q),on?3:2),p=q;
    }
    FR(j,3)ov_handle(app(r_op.m,g.p[j]),j==1?(on?2:1):on?3:0);
  }
  u_scissor(old);
}
static void ln_remove(int i) {
  if(i<0 || i>=ln.n)return;
  memmove(ln.g+i,ln.g+i+1,(ln.n-1-i)*sizeof *ln.g);
  ln.n--,lu.sel=MIN(i,ln.n-1);
  if(lu.sel>=0)lu.mode=ln.g[lu.sel].mode;
  ln_preview();
}
static int ln_down(int btn) {
  if(lu.tab || ui.space || btn==1 || btn==6 || (ui.mods&MOD_ALT))return 0;
  ln_tick();
  float best=DP(ui.big?18:10);int id=-1,point=0;
  FR(i,ln.n) {
    LnGuide g=ln_show(i);
    FR(j,3) {
      V p=ln_screen(g.p[j]);float d=hypotf(p.x-ui.x,p.y-ui.y);
      if(d<best)best=d,id=i,point=j;
    }
  }
  if(btn==2)return ln_remove(id),1;
  lu.newline=id<0;
  if(id<0) {
    if(ln.n==LN_GUIDES)return toast("Remove a guide before drawing another"),1;
    V p=ln_pointer(ui.x,ui.y);
    if(!u_has(CANVAS,p.x,p.y))return 0;
    id=ln.n,point=2,lu.live=(LnGuide){{p,p,p},lu.mode};
  } else lu.live=ln_show(id),lu.mode=lu.live.mode;
  lu.sel=id,lu.point=point,lu.drag=1,ui.grab=IN_LENS,ui.btn=btn,ui.wake=1;
  return 1;
}
static void ln_move(float x,float y) {
  LnGuide *g=&lu.live;
  V p=ln_pointer(x,y),v=g->p[lu.point];
  g->p[lu.point]=p;
  if(lu.newline)g->p[1]=ln_mix(g->p[0],p,.5f);
  else if(lu.point!=1)g->p[1]=ln_add(g->p[1],ln_mul(ln_sub(p,v),.5f));
  if(ui.mods&MOD_SHIFT)g->mode=fabsf(g->p[2].x-g->p[0].x)>=fabsf(g->p[2].y-g->p[0].y)?1:2;
}
static void ln_up(int cancel) {
  LnGuide g=lu.live;
  lu.drag=0;
  if(cancel || (!lu.newline && hypotf(ui.x-ui.px,ui.y-ui.py)<1) || f_dist(ln_screen(g.p[0]),ln_screen(g.p[2]))<DP(8)) {
    if(lu.newline)lu.sel=ln.n-1;
    return;
  }
  if(lu.on)FR(i,3)g.p[i]=ln_source(g.p[i]);
  if(lu.newline)ln.n++;
  ln.g[lu.sel]=g,lu.mode=g.mode,ln_preview();
}
static void ln_key(int k,int mods) {
  if(mods || lu.drag)return;
  if(k=='p')ui.dv[0]^=1,ln_preview();
  if(k=='g')lu.grid^=1;
  if(k=='r')ln=(Lens){.scale=100},lu.sel=-1,lu.mode=0,ln_preview();
  if(k=='f')ln_fit(),ln_preview();
  if(k==K_BACK || k==K_DEL)ln_remove(lu.sel);
}
static void ln_panel(R c) {
  static const char *const tabs[]={"Guides","Lens","Colour"};
  static const char *const labels[]={"Straight","Horizontal","Vertical"};
  Lens before=ln;
  int tab=u_tabs(u_row(&c),tabs,3,lu.tab);
  if(tab!=lu.tab)lu.tab=tab,u_sc[8].off=0;
  int brief=c.y1-c.y0<DP(7*(ui.row+(ui.big?2:1)));
  R old=ui.clip,s=u_scroll(8,c),q;
  if(!tab) {
    q=u_row(&s);
    FR(i,3)if(u_btn(u_col(q,i,3,2),-1,labels[i],lu.mode==i?ON:0)&W_CLICK) {
      lu.mode=i;
      if(lu.sel>=0)ln.g[lu.sel].mode=i;
    }
    u_text(u_row(&s),"Draw a line. Drag its centre onto the curve.",0,DIM);
    q=u_row(&s);
    u_text(u_col(q,0,3,2),ln.n?u_f("Guide %d / %d",lu.sel+1,ln.n):"No guides",0,TXT);
    if(u_tip(u_btn(u_col(q,1,3,2),-1,"Remove",ln.n?0:OFF),"Delete selected guide   Del")&W_CLICK)ln_remove(lu.sel);
    if(u_btn(u_col(q,2,3,2),-1,"Clear",ln.n?0:OFF)&W_CLICK)ln.n=0,lu.sel=-1;
    if(!brief)u_text(u_row(&s),ui.big?"Drag a handle to adjust the guide.":"Shift aligns a line. Alt-drag pans.",0,DIM);
  } else if(tab==1) {
    u_slide(u_row(&s),"Distortion",&ln.bend,-100,100,"%.1f",1);
    u_slide(u_row(&s),"Vertical",&ln.tilt,-100,100,"%.1f",1);
    u_slide(u_row(&s),"Horizontal",&ln.shift,-100,100,"%.1f",1);
    u_slide(u_row(&s),"Rotation",&ln.roll,-45,45,"%.2f°",1);
  } else {
    u_slide(u_row(&s),"Red fringe",&ln.red,-10,10,"%.2f px",1);
    u_slide(u_row(&s),"Blue fringe",&ln.blue,-10,10,"%.2f px",1);
    u_slide(u_row(&s),"Vignette",&ln.light,-100,100,"%.0f%%",1);
    if(!brief)u_text(u_row(&s),"Positive values brighten the corners.",0,DIM);
  }
  u_slide(u_row(&s),"Scale",&ln.scale,25,400,"%.1f%%",1);
  q=u_row(&s);
  if(u_check(u_col(q,0,2,2),"Grid",lu.grid))lu.grid^=1;
  if(u_check(u_col(q,1,2,2),"Extend edges",ln.extend))ln.extend^=1;
  if(ui.hot==ui.id)u_tip(W_HOT,"Fill empty edges with the nearest border pixels");
  q=u_row(&s);
  if(u_tip(u_btn(u_col(q,0,2,3),-1,"Auto fit",0),"Scale to fill the canvas   F")&W_CLICK)ln_fit();
  if(u_tip(u_btn(u_col(q,1,2,3),I_RESET,"Reset",0),"Remove all corrections   R")&W_CLICK)ln_key('r',0);
  u_scrolled(8,c,s,old);
  if(memcmp(&ln,&before,sizeof ln))ln_preview();
}
