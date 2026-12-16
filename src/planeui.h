#include "plane.h"
static V vp_local(float x,float y) { return app(r_op.mi,u_doc(x,y)); }
static V vp_screen(V p) { return u_scr(app(r_op.m,p)); }
static void vp_line(V a,V b,u32 col) {
  V u=vp_screen(a),v=vp_screen(b);
  u_line(u,v,ui.lw*2.5f,0x66091d30,0,0,0),u_line(u,v,ui.lw,col,0,0,0);
}
static int vp_hit(const VPPlane *p,V pt) {
  int hit=-1;
  float dist=DP(ui.big?18:9);
  FR(i,8) {
    float d=f_dist(vp_screen(r_handle(p->q,i)),vp_screen(pt));
    if(d<=dist)dist=d,hit=i;
  }
  return hit;
}
static void vp_cross(V point) {
  V q=vp_screen(point);
  float d=DP(8);
  u_ring(q,d,ui.lw*2,HX(0x064971),0);
  FR(i,2) {
    V a={i?d:0,i?0:d};
    u_line(f_add(q,a,-1),f_add(q,a,1),ui.lw*3,HX(0x112139),0,0,0);
    u_line(f_add(q,a,-1),f_add(q,a,1),ui.lw,~0u,0,0,0);
  }
}
static void vp_overlay(void) {
  if(ui.mode<M_HASH)return;
  R old=u_scissor(ui.cv);
  VPScene *s=vp_scene();
  VPPlane *p=vp_current();
  int hover=ui.grab==IN_PLANE || (ui.hot==Z_DLG*U_ID+1 && u_has(ui.cv,ui.x,ui.y));
  V mouse=vp_local(ui.x,ui.y),uv=vp_map(p->back,mouse);
  if(vp.guides && ui.dv[0])FR(j,s->n) {
    VPPlane *e=s->p+j;
    int active=j==s->active;
    if(active) {
      for(int i=1;i<vp.grid;i++) {
        float f=i/(float)vp.grid;
        u32 col=i*2==vp.grid?0xeaffffff:0xabffd55b;
        vp_line(vp_map(e->map,(V){f,0}),vp_map(e->map,(V){f,1}),col);
        vp_line(vp_map(e->map,(V){0,f}),vp_map(e->map,(V){1,f}),col);
      }
    }
    FR(i,4)vp_line(e->q[i],e->q[(i+1)%4],active?HX(0x00bdff):HX(0xc7daec));
    if(vp.mode==VP_EDIT && active && !vp.adding)
      FR(i,8)ov_handle(app(r_op.m,r_handle(e->q,i)),i<4?0:2);
  }
  if(vp.adding) {
    int n=vp.adding-1;
    FR(i,n) {
      ov_handle(app(r_op.m,vp.corners[i]),0);
      if(i)vp_line(vp.corners[i-1],vp.corners[i],HX(0xfac738));
    }
    if(n && hover) {
      vp_line(vp.corners[n-1],mouse,HX(0xfac738));
      if(n==3)vp_line(mouse,vp.corners[0],HX(0xfac738));
    }
  }
  if(vp.mode==VP_CLONE && vp.source>=0 && ui.dv[0]) {
    V at=vp.stroke?f_add(uv,vp.offset,1):vp.anchor;
    if(vp_inside(at))vp_cross(vp_map(s->p[vp.source].map,at));
  }
  if(vp.mode==VP_PASTE && p->paste && ui.dv[0] && vp.guides)vp_cross(vp_map(p->map,p->at));
  if(hover) {
    ui.cur=vp.mode==VP_EDIT && !vp.adding && (vp_hit(p,mouse)>=0 || vp_inside(uv))?CUR_MOVE:CUR_CROSS;
    if(vp.mode>=VP_PAINT && vp.mode<=VP_ERASE && vp_inside(uv) && ui.dv[0]) {
      V o=vp_tex(p,uv),first={0},last={0};
      FR(i,33) {
        float a=i*.19634954f;
        V pt={o.x+vp.radius*cosf(a),o.y+vp.radius*sinf(a)};
        pt.x=CL(pt.x,0,p->w),pt.y=CL(pt.y,0,p->h);
        V q=vp_project(p,pt.x,pt.y);
        if(!i)first=q;
        else vp_line(last,i==32?first:q,~0u);
        last=q;
      }
    }
  }
  u_scissor(old);
}
static V vp_snap(V v,int skip) {
  if(ui.mods&MOD_ALT)return v;
  VPScene *s=vp_scene();
  float best=DP(ui.big?13:7);
  V out=v;
  FR(i,s->n)if(i!=skip)FR(j,4) {
    V a=s->p[i].q[j];
    float d=f_dist(vp_screen(a),vp_screen(v));
    if(d<best)out=a,best=d;
  }
  return out;
}
static void vp_move(float x,float y) {
  if(!vp.stroke || vp.failed)return;
  VPPlane *p=vp_current();
  V v=vp_local(x,y),uv=vp_map(p->back,v);
  if(vp.mode==VP_EDIT) {
    VPPlane *old=vp.scene[vp.pos-1].p+vp_scene()->active;
    V q[4],delta=f_add(v,vp.start,-1);
    int k=vp.handle;
    FR(i,4) {
      int move=k<0 || k==i || (k>=4 && (k-4==i || (k-3)%4==i));
      q[i]=move?f_add(old->q[i],delta,1):old->q[i];
    }
    if(k>=0 && k<4)q[k]=vp_snap(q[k],vp_scene()->active);
    vp_dirty(p);
    if(vp_quad(p,q))vp_dirty(p);
  } else if(vp.mode==VP_PASTE) {
    p->at=(V){CL(uv.x+vp.offset.x,0,1),CL(uv.y+vp.offset.y,0,1)};
    vp_dirty(p);
  } else {
    if(!vp_inside(uv)) { vp.last=(V){-1,-1};return; }
    V loc=vp_tex(p,uv);
    vp_brush(vp.last.x<0?loc:vp.last,loc),vp.last=loc;
  }
}
static void vp_up(int cancel) {
  if(cancel && vp.stroke) {
    vp_history(-1),vp_drop(vp.scene+vp.top--);
  }
  vp.stroke=0,cel_free(vp.wet),vp.wet=0,ui_dirty();
}
static int vp_down(int btn) {
  if(ui.space || btn==3 || !ui.dv[0] || vp.failed)return 0;
  V v=vp_local(ui.x,ui.y);
  VPScene *s=vp_scene();
  VPPlane *p=vp_current();
  if(vp.adding) {
    if(btn==2)vp.adding--;
    else {
      vp.corners[vp.adding-1]=vp_snap(v,-1);
      if(vp.adding<4)vp.adding++;
      else if(!vp_add(vp.corners))toast("Place the corners clockwise without crossing edges");
    }
    return ui_dirty(),1;
  }
  int pick=btn==2 || ui.mods&MOD_ALT || vp.sample;
  if(vp.mode==VP_PAINT && pick) {
    if(v.x>=0 && v.y>=0 && v.x<D.w && v.y<D.h)vp.color=unpremul(vp_pixel(r_op.src,v.x,v.y))|0xff000000u;
    return vp.sample=0,ui_dirty(),1;
  }
  int handle=vp.mode==VP_EDIT?vp_hit(p,v):-1;
  V uv=vp_map(p->back,v);
  if(handle<0 && !vp_inside(uv)) {
    int i=s->n-1;
    for(;i>=0;i--)if(vp_inside(uv=vp_map(s->p[i].back,v)))break;
    if(i<0 || vp.mode==VP_PASTE)return 0;
    if(vp.mode==VP_CLONE && (pick || vp.source<0))return vp.source=i,vp.anchor=uv,vp.sample=0,ui_dirty(),1;
    s->active=i,p=s->p+i;
  }
  if(vp.mode==VP_CLONE && (pick || vp.source<0))return vp.source=s->active,vp.anchor=uv,vp.sample=0,ui_dirty(),1;
  if(vp.mode==VP_EDIT) {
    vp_step(),vp.handle=handle,vp.start=v;
  } else if(vp.mode==VP_PASTE) {
    if(!p->paste)return 0;
    vp.offset=f_add(p->at,uv,-1),vp_step();
  } else {
    if(!vp_brushstart())return 1;
    vp.last=vp_tex(vp_current(),uv),vp.offset=f_add(vp.anchor,uv,-1);
    vp_brush(vp.last,vp.last);
  }
  return vp.stroke=1,ui.grab=IN_PLANE,ui.btn=btn,ui.wake=1,1;
}
static void vp_key(int k,int mods) {
  if(mods&MOD_CTRL) {
    if(k=='v')vp_tool(VP_PASTE);
    if(k=='z' || k=='y')vp_history(k=='y' || mods&MOD_SHIFT?1:-1);
  } else if(k=='p')ui.dv[0]^=1,vp_preview();
  else if(k=='g')vp.guides^=1;
  else if(k=='b')vp_tool(VP_PAINT);
  else if(k=='s')vp_tool(VP_CLONE);
  else if(k=='e')vp_tool(VP_ERASE);
  else if(k=='v')vp_tool(VP_EDIT);
  else if(k=='[' || k==']')vp.radius=CL(vp.radius*(k=='['?.8f:1.25f),.5f,256.f);
  else if(k==K_BACK && vp.adding)vp.adding--;
  else if(k==K_DEL && vp.mode==VP_EDIT)vp_remove();
  ui_dirty();
}
static void vp_panel(R c) {
  static const char *const names[]={"Plane","Paint","Clone","Erase","Paste"};
  static const char *const help[]={"Edit corners, edges or the entire plane   V","Paint on this plane   B","Clone in perspective   S","Erase the strokes on this plane   E","Place the internal clipboard on this plane   Ctrl+V"};
  static const char *const planes[]={"Plane 1","Plane 2","Plane 3","Plane 4","Plane 5","Plane 6"};
  int row=ui.row;
  if(ui.big)ui.row=CL((int)((c.y1-c.y0)/ui.k)/7-2,32,row);
  R old=ui.clip,r=u_scroll(8,c),q=u_row(&r);
  VPScene *s=vp_scene();
  int w=ui.big?38:29;
  R redo=u_cut(&q,'r',w),undo=u_cut(&q,'r',w);
  R del=u_cut(&q,'r',w),add=u_cut(&q,'r',w);
  u_cut(&q,'r',3);
  int sel=u_combo(q,0,planes,s->n,s->active);
  if(sel>=0)s->active=sel,vp_tool(VP_EDIT);
  if(u_tip(u_btn(add,I_PLUS,0,vp.adding?ON:s->n==VP_COUNT?OFF:0),vp.adding?"Cancel new plane":"Add a plane using four corners")&W_CLICK) {
    int newplane=!vp.adding;
    vp_tool(VP_EDIT),vp.adding=newplane;
  }
  if(u_tip(u_btn(del,I_TRASH,0,s->n<2?OFF:0),"Remove this plane and its edits")&W_CLICK)vp_remove();
  if(u_tip(u_btn(undo,I_UNDO,0,vp.pos?0:OFF),"Undo perspective edit   Ctrl+Z")&W_CLICK)vp_history(-1);
  if(u_tip(u_btn(redo,I_REDO,0,vp.pos<vp.top?0:OFF),"Redo perspective edit   Ctrl+Y")&W_CLICK)vp_history(1);
  q=u_row(&r);
  FR(i,5) {
    R cell=u_col(q,i,5,1);
    int state=i==VP_PASTE && !r_cb.c?OFF:vp.mode==i?ON:0;
    int icon[]={I_PLANE,T_BRUSH,T_CLONE,T_ERASER,I_PASTE};
    int narrow=cell.x1-cell.x0<DP(ui.big?59:41);
    if(u_tip(u_btn(cell,narrow?icon[i]:-1,narrow?0:names[i],state),help[i])&W_CLICK)vp_tool(i);
  }
  VPPlane *p=vp_current();
  const char *hint=0;
  if(vp.mode==VP_EDIT) {
    u_slidei(u_row(&r),"Grid",&vp.grid,2,32,"%.0f divisions");
    q=u_row(&r);
    if(u_tip(u_btn(u_col(q,0,2,4),-1,"Fit canvas",vp.adding?OFF:0),"Stretch the plane to the canvas")&W_CLICK) {
      V z[4]={{0,0},{D.w,0},{D.w,D.h},{0,D.h}};
      p=vp_step(),vp_dirty(p),vp_quad(p,z),vp_dirty(p);
    }
    if(u_tip(u_btn(u_col(q,1,2,4),-1,"Clear edits",!p->paste && !p->ink?OFF:0),"Clear strokes and pasted image on this plane")&W_CLICK) {
      p=vp_step(),vp_dirty(p),cel_free(p->ink),p->ink=0,p->paste=0;
    }
    hint=vp.adding?u_f("Tap corner %d of 4 clockwise",vp.adding):"Drag a corner, an edge or the grid";
    q=u_row(&r);
    if(vp.adding)u_text(q,"Start at top left. + cancels.",0,DIM);
    else {
      static const char *const side[]={"Left","Above","Right","Below"};
      u_text(u_cut(&q,'l',ui.big?59:53),"Extend",0,DIM);
      FR(i,4)if(u_tip(u_btn(u_col(q,i,4,1),-1,side[i],vp_scene()->n==VP_COUNT?OFF:0),"Create an adjoining plane along this edge")&W_CLICK)vp_extend(i);
    }
  } else if(vp.mode==VP_PASTE) {
    float size=p->size,angle=p->angle,alpha=p->opacity;
    int f=u_slide(u_row(&r),"Scale",&size,1,400,"%.0f%%",2);
    f|=u_slide(u_row(&r),"Rotation",&angle,-180,180,"%.0f°",1);
    f|=u_slide(u_row(&r),"Opacity",&alpha,0,100,"%.0f%%",1);
    if(f) {
      if(f&W_DOWN)p=vp_step();
      p->size=size,p->angle=angle,p->opacity=alpha,vp_dirty(p);
    }
    hint="Drag the pasted picture on the grid";
  } else {
    float size=2*vp.radius;
    if(u_slide(u_row(&r),"Diameter",&size,1,512,"%.1f px",2))vp.radius=.5f*size;
    u_slide(u_row(&r),"Softness",&vp.soft,0,100,"%.0f%%",1);
    u_slide(u_row(&r),"Opacity",&vp.opacity,1,100,"%.0f%%",1);
    if(vp.mode==VP_PAINT) {
      u_inkfield(&r,"Colour",&vp.color,1,&vp.colour);
      hint=vp.sample?"Tap a colour to sample":ui.big?"Tap Sample colour to pick a colour":"Alt-click to sample a colour";
    } else if(vp.mode==VP_CLONE) {
      if(u_btn(u_row(&r),T_PICK,"Choose source",vp.sample || vp.source<0?ON:0)&W_CLICK)vp.sample^=1;
      hint=vp.source<0 || vp.sample?"Tap a source on any plane":ui.big?"Drag to clone. Tap Choose source to reset.":"Paint to clone. Alt-click resets source";
    } else hint="Erase paint and clone strokes";
  }
  q=u_row(&r);
  if(u_check(u_cut(&q,'l',ui.big?104:85),"Guides",vp.guides))vp.guides^=1;
  if(vp.mode==VP_PASTE) {
    if(u_btn(u_col(q,0,2,3),-1,"Centre",0)&W_CLICK)p=vp_step(),p->at=(V){.5f,.5f},vp_dirty(p);
    if(u_btn(u_col(q,1,2,3),-1,"Remove",0)&W_CLICK)p=vp_step(),vp_dirty(p),p->paste=0,vp.mode=VP_EDIT;
  } else if(vp.mode==VP_PAINT) {
    if(u_btn(q,T_PICK,"Sample colour",vp.sample?ON:0)&W_CLICK)vp.sample^=1;
  } else if(vp.mode==VP_EDIT && u_btn(q,I_FIT,"Fit view",0)&W_CLICK)u_zoom(0);
  u_text(u_row(&r),!ui.dv[0]?"Turn on Preview to edit":hint,0,DIM);
  ui.row=row,u_scrolled(8,c,r,old);
}
