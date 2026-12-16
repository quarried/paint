#include "liquify.h"
static int lq_height(void) {
  if(lq.compact)return ui.big?(u_fshort()?142:170):116;
  return ui.big?MIN(338,MAX(202,u_froom())):248;
}
static void lq_tick(void) { if(ui.dv[0])lq_render(); }
static void lq_preview(void) {
  if(!ui.dv[0])fx_restore(),lq.pending=lq.changed;
  else lq_render();
  ui_dirty();
}
static M lq_matrix(void) { return mul(u_vm(),r_op.m); }
static int lq_locked(int x,int y) { return lq.clamp && (!x || !y || x==lq.mesh.nx || y==lq.mesh.ny); }
static V lq_pin(int x,int y) { return lq_add(lq_origin(x,y),lq.mesh.pin[y*LQ_SIDE+x]); }
static int lq_near(float x,float y) {
  M m=lq_matrix();int hit=-1;
  float dist=DP(ui.big?23:12);
  FR(j,lq.mesh.ny+1)FR(i,lq.mesh.nx+1)if(!lq_locked(i,j)) {
    V p=app(m,lq_pin(i,j));
    float d=hypotf(p.x-x,p.y-y);
    if(d<dist)hit=j*LQ_SIDE+i,dist=d;
  }
  return hit;
}
static void lq_brush(V p,int start) {
  int mode=lq.tool;
  if(ui.mods&MOD_ALT || ui.btn==2 || ui.btn==5)mode=mode==LQ_FREEZE?LQ_THAW:LQ_RESTORE;
  V v=lq_sub(p,lq.prev);
  float d=hypotf(v.x,v.y);
  float spacing=MAX(1,lq.size*.11f);
  if(!start && mode!=LQ_PUSH && d<spacing*.12f)return;
  int n=CL((int)ceilf(d/spacing),1,256);
  float power=lq.pressure*.01f;
  if((A.sensor==DEV_PEN || A.sensor==DEV_FORCE) && ui.p>0)power*=CL(ui.p,.05f,1);
  if(mode!=LQ_PUSH && !start)power*=MIN(1,d/(n*spacing));
  if(mode!=LQ_PUSH || d>0)FR(i,n)lq_dab(lq_mix(lq.prev,p,(i+1.f)/n),lq_scale(v,1.f/n),mode,power);
  lq.prev=p;
}
static int lq_down(int btn) {
  if(!lq.map || ui.space || btn==1 || btn==6 || (!lq.grid && lq.tool==LQ_HAND) || !ui.dv[0])return 0;
  lq.start=lq.prev=app(r_op.mi,u_doc(ui.x,ui.y));
  if(lq.grid) {
    lq.active=lq_near(ui.x,ui.y);
    if(lq.active<0)return 0;
  } else if(!u_has(lq.limit,lq.start.x,lq.start.y))return 0;
  lq_save(),ui.btn=btn,ui.grab=IN_WARP,ui.wake=1;
  if(!lq.grid)lq_brush(lq.start,1);
  else if(btn==2 || ui.dbl)lq.mesh.pin[lq.active]=(V){0},lq_dirty(lq.limit);
  return 1;
}
static void lq_move(float x,float y) {
  if(!lq.map)return;
  V p=app(r_op.mi,u_doc(x,y));
  if(!lq.grid)return lq_brush(p,0);
  if(lq.active<0 || ui.btn==2 || ui.dbl)return;
  V step=lq_spacing(),d=lq_sub(p,lq.start);
  if(ui.mods&MOD_SHIFT) { if(fabsf(d.x)>fabsf(d.y))d.y=0;else d.x=0; }
  d=lq_add(lq.saved.pin[lq.active],d);
  lq.mesh.pin[lq.active]=(V){CL(d.x,-.85f*step.x,.85f*step.x),CL(d.y,-.85f*step.y,.85f*step.y)};
  int i=lq.active%LQ_SIDE,j=lq.active/LQ_SIDE;
  V q=lq_origin(i-3,j-3),e=lq_origin(i+3,j+3);
  lq_dirty((R){floorf(q.x),floorf(q.y),ceilf(e.x),ceilf(e.y)});
}
static void lq_up(int cancel) {
  if(!lq.map)return;
  lq_finish(cancel);
  lq.active=-1,ui_dirty();
}
static void lq_key(int k,int mods) {
  if(mods&MOD_CTRL) {
    int redo=k=='y'||(k=='z' && (mods&MOD_SHIFT));
    if(redo || k=='z')lq_undo(redo);
  }
  if(mods)return;
  if(k=='p')ui.dv[0]^=1,lq_preview();
  if(k=='r')lq_reset();
  if(k=='[' || k==']')lq.size=CL(lq.size*(k=='['?.8f:1.25f),lq.step*4,1200);
  if(!lq.grid && k>='1' && k<='9')lq.tool=k-'1';
}
static void lq_protection(M m) {
  R r=r_bbox(m,isect(lq.protected,lq.limit));
  if(!lq.show || empty(r) || !u_show(r,UH(lq.version,u_hash(&m,sizeof m))))return;
  r=isect(r,ui.s.clip);
  M k=inv(m);
  for(int y=r.y0;y<r.y1;y++)for(int x=r.x0;x<r.x1;x++) {
    V p=app(k,(V){x+.5f,y+.5f});
    if(!u_has(lq.limit,p.x,p.y))continue;
    int i=(int)((p.x-lq.limit.x0)/lq.step),j=(int)((p.y-lq.limit.y0)/lq.step);
    float f=lq.map[j*lq.w+i].freeze;
    u32 *d=ui.s.p+y*ui.w+x;
    if(f>0)*d=mix(*d,HX(0xef2847),(int)(f*140));
  }
}
static void lq_overlay(void) {
  if(ui.mode<M_HASH || !lq.map)return;
  R old=u_scissor(ui.cv);
  M m=lq_matrix();
  if(D.sel)ras_overlay();
  int hot=ui.grab==IN_WARP || (ui.hot==Z_DLG*U_ID+1 && !ui.space && !ui.pop);
  if(hot || ui.grab==IN_PAN)ui.cur=CUR_HAND;
  if(ui.dv[0] && lq.grid) {
    int pin=lq.active<0?lq_near(ui.x,ui.y):lq.active;
    V s=lq_spacing();
    if(lq.lines)FR(axis,2) {
      int n=axis?lq.mesh.nx:lq.mesh.ny,w=axis?lq.mesh.ny:lq.mesh.nx;
      FR(i,n+1) {
        V a={0};
        FR(t,w*6+1) {
          float x=axis?i:t/6.f,y=axis?t/6.f:i;
          V b=app(m,lq_add((V){lq.limit.x0+s.x*x,lq.limit.y0+s.y*y},lq_surface(&lq.mesh,x,y)));
          if(t)u_line(a,b,ui.lw*2.4f,0x8c2d190e,0,0,0),u_line(a,b,ui.lw,0xcafefefe,0,0,0);
          a=b;
        }
      }
    }
    FR(y,lq.mesh.ny+1)FR(x,lq.mesh.nx+1) {
      V p=app(m,lq_pin(x,y));
      int on=pin==y*LQ_SIDE+x && hot,lock=lq_locked(x,y);
      float size=DP(lock?2:ui.big?5:4);
      u_ring(p,size+ui.lw,ui.lw,HX(0x192f44),~0u);
      if(!lock)u_ring(p,size-ui.lw,ui.lw,HX(0x14547b),HX(on?0xffbb30:0x37abfa));
    }
    if(hot && pin>=0)ui.cur=CUR_MOVE;
  } else if(ui.dv[0] && !lq.grid) {
    lq_protection(m);
    if(hot && lq.tool!=LQ_HAND) {
      V p={ui.x,ui.y};
      float r=lq.size*.5f*hypotf(m.a,m.b);
      u_ring(p,r+ui.lw,ui.lw,0xceffffff,0),u_ring(p,r,ui.lw,0xc5181d28,0);
      ui.cur=CUR_CROSS;
    }
  }
  u_scissor(old);
}
static void lq_panel(R c) {
  static const char *const tools[]={"Forward warp","Twirl","Pinch","Bloat","Smooth","Reconstruct","Freeze mask","Thaw mask","Pan"};
  static const char *const hints[]={"Drag to push pixels. Alt restores the original.","Drag in circles to build up the twist.","Brush to draw pixels inward.","Brush to expand from the centre.","Relax uneven areas of the warp.","Brush to restore the original.","Paint red to keep pixels in place.","Remove protection from red areas.","Drag the canvas to move the view."};
  R q=u_row(&c);
  float w=ui.big?36:26;
  if(u_tip(u_btn(u_cut(&q,'r',w),lq.compact?I_PLUS:I_MINUS,0,FLAT),lq.compact?"Show settings":"Collapse settings")&W_CLICK)
    lq.compact^=1,ui.dv[3]=0;
  if(u_tip(u_btn(u_cut(&q,'r',w),I_RESET,0,FLAT),"Reset all changes    R")&W_CLICK)lq_reset();
  if(u_tip(u_btn(u_cut(&q,'r',w),I_REDO,0,lq.history<lq.top?FLAT:OFF),"Redo")&W_CLICK)lq_undo(1);
  if(u_tip(u_btn(u_cut(&q,'r',w),I_UNDO,0,lq.history?FLAT:OFF),"Undo")&W_CLICK)lq_undo(0);
  if(lq.grid) {
    if(u_check(q,"Grid lines",lq.lines))lq.lines^=1;
  } else {
    int n=u_combo(q,0,tools,LEN(tools),lq.tool);
    PICKS(tools,T_MOVE,I_F_SWIRL,I_SHRINK,I_GROW,I_SMOOTH,I_UNDO,I_MASK,I_MDROP,T_HAND);
    if(n>=0)lq.tool=n,u_sc[8].off=0;
  }
  if(lq.compact)return;
  float row=ui.row;
  if(ui.big && lq.tool==LQ_TWIRL)ui.row=CL(floorf((c.y1-c.y0)/(5*ui.k))-2,32,row);
  R old=ui.clip,r=u_scroll(8,c);
  if(lq.grid) {
    int x=lq.mesh.nx,y=lq.mesh.ny;
    u_slidei(u_row(&r),"Columns",&x,2,LQ_SIDE-1,"%.0f");
    u_slidei(u_row(&r),"Rows",&y,2,LQ_SIDE-1,"%.0f");
    lq_resize(x,y);
    if(u_check(u_row(&r),"Lock boundary pins",lq.clamp))lq.clamp^=1;
    if(u_tip(u_btn(u_row(&r),-1,"Relax pins",empty(lq.changed)?OFF:0),"Smooth abrupt bends in the mesh")&W_CLICK) {
      lq_save();
      FR(j,y+1)FR(i,x+1)if(!lq_locked(i,j)) {
        V *p=lq.saved.pin+j*LQ_SIDE+i;
        V avg=lq_add(lq_add(p[i?-1:0],p[i<x?1:0]),lq_add(p[j?-LQ_SIDE:0],p[j<y?LQ_SIDE:0]));
        lq.mesh.pin[j*LQ_SIDE+i]=lq_mix(*p,lq_scale(avg,.25f),.5f);
      }
      lq_dirty(lq.limit),lq_finish(0);
    }
  } else {
    u_slide(u_row(&r),"Size",&lq.size,4*lq.step,1200,"%.0f px",2);
    u_slide(u_row(&r),"Strength",&lq.pressure,1,100,"%.0f%%",1);
    u_slide(u_row(&r),"Density",&lq.density,0,100,"%.0f%%",1);
    if(lq.tool==LQ_TWIRL && u_check(u_row(&r),"Reverse twist",lq.reverse))lq.reverse^=1;
    q=u_row(&r);
    if(u_check(u_col(q,0,2,5),"Show mask",lq.show))lq.show^=1;
    if(u_btn(u_col(q,1,2,5),-1,"Clear mask",empty(lq.protected)?OFF:0)&W_CLICK) {
      lq_save();
      FR(i,lq.w*lq.h)lq.map[i].freeze=0;
      lq.version++,lq_finish(0);
    }
  }
  ui.row=row;
  if(r.y0+(int)u_sc[8].off+DP(ui.big?20:16)>c.y1) {u_scrolled(8,c,r,old);return;}
  const char *hint=lq.grid?(ui.big?"Drag pins. Double-tap a pin to reset it.":"Drag pins. Right-click a pin to reset it."):
    ui.big && lq.tool==LQ_PUSH?"Drag to push. Reconstruct restores pixels.":hints[lq.tool];
  q=u_cut(&r,'t',ui.big?20:16);
  u_textx(q,hint,0,HX(DIM),MIN(ui.em*.94f,ui.em*(q.x1-q.x0)/u_tw(hint,ui.em)));
  u_scrolled(8,c,r,old);
}
