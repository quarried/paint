static R u_slice(R,int,int,int);
static int dk_icon(int),dk_sep(int);
static void u_themepic(R r,int i) {
  if(!i)return u_icon(r,I_PANELS,0);
  static const u32 c[][2]={{0xc4ebff,0x529ce1},{0xffffff,0xe5e7ea},{0x545960,0x222428}};
  int w=ui.big?21:16;
  R b=u_mid(r,w,w-2);
  u_rawbox(b,2,HX(c[i-1][0]),HX(c[i-1][1]),HX(u_theme==2?0xadb8c4:0x52687c));
  b=u_in(b,u_edge()),b.y1=b.y0+DP(ui.big?4:3);
  u_rawbox(b,1,0x97979797,0x40404040,0);
}
static int u_menuart(void) {
  return ui.pop!=2||ui.groups||ui.pid<0||u_pic.n||u_pic.draw||ui.pl==u_spaces||
    ui.pl==u_syms||ui.pl==u_marquees||ui.pl==u_lassos||ui.pl==u_directions;
}
static int u_familyicon(int i) {
  if(ui.pop==2) {
    if(ui.pl==u_fnames)return u_cmds[u_fcmd(i)].icon;
    if(ui.pl==u_blends) {
      static const u8 modes[B_N]={I_DOC,T_BURN,T_DODGE,I_F_BRIGHT,I_F_HUE,T_BURN,I_F_BRIGHT,T_BURN,T_DODGE,I_F_INVERT,I_F_BRIGHT,I_F_BRIGHT,I_F_HUE,I_F_HUE,I_F_HUE,T_DODGE,T_BURN,I_F_INVERT,I_F_INVERT,I_F_INVERT,T_DODGE,I_F_BRIGHT,I_F_BRIGHT,I_F_BRIGHT,T_BURN,T_DODGE,I_LAYERS};
      return modes[i];
    }
    return I_FOLDER;
  }
  if(fg_kind(i)>=0)return u_cmds[i].icon;
  switch(i) {
    case UC_AUTO:return I_PALETTE;
    case UC_GROW:case UC_MARQUEE:return T_RECTSEL;
    case UC_DUPDOC:return I_DOCS;
    case UC_LSHOW:return I_LAYERS;
    case UC_FRONT:return I_GROUP;
    case UC_PATHJOIN:case UC_UNION:return I_UNION;
    case UC_SMOOTH:return T_SUBSEL;
    case UC_PPREV:return I_SWATCHES;
    case UC_FCUT:return I_FRAMESET;
    case UC_FIRST:return I_NEXT;
    case UC_VLEFT:return T_ROTATE;
    case UC_PLEFT:return I_PANELS;
    case UC_LBRUSH:return I_LIB;
    default:return u_cmds[i].icon;
  }
}
static void u_itemart(R r,int i) {
  static const u8 workspace[]={I_TOOLSET,I_BRUSHES,T_PENCIL,I_FILM,I_CANVAS,I_SPRITE};
  static const u8 shapes[]={T_RECT,T_OVAL,I_CANVAS,I_MINUS,I_FRAME};
  static const u8 play[]={I_PLAY,I_PREV,I_LOOP,I_FREV};
  int k=-1;
  if(ui.pid==-6)k=dk_icon(i);
  else if(ui.pid==-5)k=tab_dirty(i)?I_SAVEAS:I_DOC;
  else if(ui.pid==-4) {
    TimelineTag t;
    if(i&&timeline_tag(i-1,&t))return u_chip(u_mid(r,14,13),t.color,0);
    k=I_FRAMESET;
  }
  else if(ui.pid==-3)k=i<13?ui.o.slots[!!u_vectorgrid()][i]:I_RESET;
  else if(ui.pl==u_spaces)k=workspace[i];
  else if(ui.pl==u_directions)k=play[i];
  else if(ui.pl==u_marquees)k=shapes[i];
  else if(ui.pl==u_lassos)k=i?I_POLYGON:T_LASSO;
  else if(ui.pl==u_fnames)k=u_cmds[u_fcmd(i)].icon;
  else if(ui.pl==u_blends) {
    int size=ui.big?21:16;R a=u_mid(r,size,size);
    u_sunk(a,1),a=u_in(a,ui.lw);
    FR(j,4) {
      R q=u_col(u_slice(a,1,j/2,2),j%2,2,0);
      u32 d=j%2?HX(0x9ddafd):HX(0x275b8a),s=j<2?HX(0xefb962):HX(0x983e7d);
      r_blend(&d,&s,1,255,i,0),u_rawbox(q,0,d,d,0);
    }
    return;
  } else if(ui.pl==u_syms&&i>=2) {
    float m=(r.x0+r.x1)*.5f,n=(r.y0+r.y1)*.5f;
    FR(j,i) {
      float a=j*(6.28318530718f/i),x=sinf(a)*ui.k,y=-cosf(a)*ui.k;
      u_line((V){m+2*x,n+2*y},(V){m+8*x,n+8*y},1.5f*ui.k,HX(0x28679b),0,0,0);
    }
    return;
  } else if(ui.pl==u_syms)k=i?I_SYM:I_CLOSE;
  else if(u_pic.draw)return u_pic.draw(r,i);
  else if(i<u_pic.n)k=u_pic.id[i];
  if(k>=0)u_icon(r,k,0);
}
