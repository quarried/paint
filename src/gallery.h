static int u_match(const char *,const char *);
static const char *fg_tip(int);
static void u_close(int);
enum { FG_W=TS,FG_H=38 };
static struct {
  int id[F_N],count,pick,group,returning,empty,recent[12],nr,menu;
  u32 *p[F_N],key;
  Tile *src;
} fg;
enum { FG_PIN=1<<15 };
static u32 fg_fav[8];
static int fg_star(int k) { return fg_fav[k/32]>>(k&31)&1; }
static void fg_toggle(int k) {
  fg_fav[k/32]^=1u<<(k&31),ui.prefms=ui.ms+600,ui.wake=1;
}
static void fg_clear(void) {
  free(fg.src),fg.src=0;
  FR(i,F_N)free(fg.p[i]),fg.p[i]=0;
  fg.key++;
}
static void fg_free(void) { fg_clear(),uf.browse=0; }
static void fg_remember(int k) {
  int n=0;
  while(n<fg.nr && fg.recent[n]!=k)n++;
  if(n==fg.nr && fg.nr<LEN(fg.recent))fg.nr++;
  n=MIN(n,fg.nr-1);
  memmove(fg.recent+1,fg.recent,n*sizeof(int)),fg.recent[0]=k;
}
static void fg_source(void) {
  if(fg.src || !(fg.src=calloc(1,sizeof(Tile))))return;
  fg.src->rc=1;
  Cel *src=uf_source(fg.returning==1?fx_stage.at:fx_stage.n);
  R b=src?isect(r_bounds(src),CANVAS):(R){0};
  fg.empty=empty(b);
  if(fg.empty)return cel_free(src);
  float step=MAX((b.x1-b.x0)/(float)(FG_W-4),(b.y1-b.y0)/(float)(FG_H-4));
  float left=(b.x1+b.x0-step*FG_W)*.5f,top=(b.y1+b.y0-step*FG_H)*.5f;
  int n=CL((int)ceilf(step),1,4);
  FR(y,FG_H)FR(x,FG_W) {
    F4 p={0};
    FR(j,n)FR(i,n) {
      int a=floorf(left+step*(x+(i+.5f)/n)),v=floorf(top+step*(y+(j+.5f)/n));
      if(a<b.x0 || a>=b.x1 || v<b.y0 || v>=b.y1)continue;
      Tile *t=src->t[v/TS*TW+a/TS];
      if(t)p+=r_in(t->px[v%TS*TS+a%TS]);
    }
    fg.src->px[y*TS+x]=r_out(p*(1.f/(n*n)));
  }
  cel_free(src);
}
static void fg_render(int k) {
  fg_source();
  if(!fg.src || !(fg.p[k]=malloc(FG_W*FG_H*4)))return;
  Tile dst=*fg.src,*a[]={(Tile *)(uintptr_t)65537,fg.src},*b[]={a[0],&dst};
  Cel src={1,a+1},out={1,b+1};
  float v[3]={0};
  FR(i,3) {
    const UFParam *p=u_fadj[k]+i;
    float z=u_fhist[k].set?u_fhist[k].v[i]:p->at;
    if(p->fmt=='r' || p->fmt=='p')z=CL(z*.25f,p->lo,p->hi);
    v[i]=z/MAX(1,p->hi);
  }
  Adjust q=fx_adjust(k,v[0],v[1],v[2]);
  if(k>=F_CURVES && k<=F_MIXER)q.data=*uf_data(k);
  if(k==F_CUSTOM)memcpy(q.data.weights,uf.weights,sizeof uf.weights);
  if(k==F_SHEAR)q.data.curve[0]=uf.shear;
  q.point=u_fhist[k].set?u_fhist[k].point:(V){.5f,.5f};
  if(k!=F_GRADMAP)memcpy(q.ink.c,A.col,sizeof q.ink.c);
  if(k==F_TEXTURIZER)q.pattern=u_fhist[k].set?uf.pattern:A.bucket.pattern?A.bucket.pattern:13;
  int w=D.w,h=D.h;
  D.w=FG_W,D.h=FG_H;
  R touched;
  int ok=fx_render(&q,&src,&out,CANVAS,CANVAS,0,0,&touched);
  D.w=w,D.h=h;
  if(ok)memcpy(fg.p[k],dst.px,FG_W*FG_H*4);
  else free(fg.p[k]),fg.p[k]=0;
}
static void fg_art(R r,int k,int *budget) {
  if(ui.mode==M_HASH && !fg.src)fg_source();
  if(uf_note(k) || (fg.empty && !fx_generate(k)) || (!u_fhist[k].set && (k==F_CUSTOM || k==F_MIXER || k==F_SHEAR))) {
    u_icon(r,u_cmds[u_fcmd(k)].icon,0);return;
  }
  if(!fg.p[k] && ui.mode==M_HASH) {
    if(*budget>0)fg_render(k),(*budget)--;
    else ui.wake=1;
  }
  if(!fg.p[k]) {u_icon(r,u_cmds[u_fcmd(k)].icon,0);return;}
  if(!u_show(r,UH(fg.key,k,0xb12f7e31)))return;
  R b=isect(ui.s.clip,r);
  int n=DP(5);
  for(int y=b.y0;y<b.y1;y++) {
    int i=(y-r.y0)*FG_H/(r.y1-r.y0);
    for(int x=b.x0;x<b.x1;x++) {
      int j=(x-r.x0)*FG_W/(r.x1-r.x0);
      u32 bg=((x-r.x0)/n+(y-r.y0)/n)&1?~0u:HX(0xdde7f1);
      ui.s.p[(size_t)y*ui.w+x]=over(bg,fg.p[k][i*FG_W+j]);
    }
  }
}
static void fg_open(int returning) {
  uf.browse=1,fg.returning=returning,fg.menu=ui.edit=fi.find=fi.jump=0,u_sc[SC_GALLERY].off=0;
  fg.count=0,fg.pick=0,fg.key++,fg.group=0;
  *fi.search=0;
}
static void fg_pick(int k,int how) {
  ui.edit=ui.pop=fi.find=0,ui.wake=1;
  if(how==2) { fg_toggle(k);return; }
  int replace=fg.returning==1 && fx_stage.n;
  fg_free();
  if(replace)u_fload(k,how!=3),u_adjwrite();
  else if(!u_adjadd(k,how!=3))return;
  su_preview();
  if(how==1)fi.done=1;
}
static const char *fg_alias(int k) {
  switch(k) {
    case F_RADIAL:return "radial zoom";
    case F_SPINBLUR:return "radial spin";
    case F_SWIRL:return "twirl twist";
    case F_PINCH:return "bulge";
    case F_WALPHA:return "remove white background";
    case F_BALPHA:return "remove black background";
    case F_GRAYALPHA:return "grayscale opacity";
    case F_KEYCOLOUR:return "chroma key green screen color";
    case F_BOXBLUR:return "square blur";
    case F_GAUSSNOISE:return "add noise";
    case F_SEAMS:return "tile seamless";
    case F_FACET:return "crystalize";
    case F_DUO:return "two tone";
    case F_FLOYD:return "error diffusion dither";
    case F_CUSTOM:return "matrix convolution";
    case F_STROKE:return "object stroke";
    case F_STICKER:return "outline object";
    case F_MATCHCOLOUR:return "match color";
    case F_REPLACE:return "replace color";
    case F_SELCOLOR:return "selective color cmyk";
    case F_ALPHAGRAY:return "alpha to grayscale";
    default:return "";
  }
}
static void fg_list(R c) {
  static const char *const base[]={"All filters","Favourites","Recent","On this layer"};
  static const char *groups[40];
  static char names[40][36];
  static int count,group[F_N],icons[40]={I_GALLERY,I_FILEPIN,I_REDO,I_SLIDERS};
  if(!count) {
    FR(i,LEN(base))groups[count++]=base[i];
    FR(i,F_N) {
      const char *g=u_fgroups[i];int n=strcspn(g,"/"),j=LEN(base);
      while(j<count && (strncmp(g,groups[j],n) || groups[j][n]))j++;
      if(j==count && j<LEN(groups) && n<LEN(names[j])) {
        memcpy(names[j],g,n),groups[j]=names[j],icons[j]=u_cmds[u_fcmd(i)].icon,count++;
      }
      group[i]=j;
    }
  }
  R q=u_row(&c);
  if(fg.returning) {
    if(u_tip(u_btn(u_cut(&q,'l',ui.big?40:26),I_PREV,0,0),"Back to settings")&W_CLICK) {
      fg_free(),ui.edit=fi.find=0;return;
    }
    u_cut(&q,'l',4);
  }
  if(*fi.search && (u_tip(u_btn(u_cut(&q,'r',ui.big?36:24),I_CLOSE,0,FLAT),"Clear search")&W_CLICK))
    *fi.search=0,ui.edit=0,fg.pick=0,u_sc[SC_GALLERY].off=0;
  else if(!*fi.search)ui.id++;
  if(u_field(q,fi.search,sizeof fi.search,"Find a filter"))fg.pick=fg.group=0,u_sc[SC_GALLERY].off=0;
  fi.find=ui.id;
  q=u_row(&c);
  int j=u_combo(q,0,groups,count,fg.group);
  if(ui.pop==2 && ui.pl==groups)u_pic.n=count,memcpy(u_pic.id,icons,count*sizeof(int));
  if(j>=0)fg.group=j,fg.pick=0,u_sc[SC_GALLERY].off=0;
  u_cut(&c,'t',4);
  int n=0;
  FR(i,fg.group==2?fg.nr:F_N) {
    int k=fg.group==2?fg.recent[i]:i;
    if(fg.group>=4 && group[k]!=fg.group)continue;
    if(fg.group==1 && !fg_star(k))continue;
    if(fg.group==3) {
      int j=0;while(j<fx_stage.n && fx_stage.fx[j].kind!=k)j++;
      if(j==fx_stage.n)continue;
    }
    if(!u_match(u_fnames[k],fi.search) && !u_match(u_fgroups[k],fi.search) && !u_match(fg_alias(k),fi.search))continue;
    fg.id[n++]=k;
  }
  fg.count=n;
  if(!n) {
    u_text(c,fg.group==1?"Star a filter to keep it here":fg.group==2?"No recent filters":"No matching filters",1,DIM);return;
  }
  int step=ui.big?94:81,cols=2,rh=DP(step),rows=(n+cols-1)/cols;
  if(fi.jump && ui.mode==M_ACT) {
    int k=fi.jump;fi.jump=0;
    int d=k==K_UP?-cols:k==K_DOWN?cols:k==K_LEFT?-1:k==K_RIGHT?1:k==K_HOME?-n:k==K_END?n:(k==K_PGUP?-1:1)*MAX(1,(c.y1-c.y0)/rh)*cols;
    fg.pick=CL(fg.pick+d,0,n-1);
    int y=fg.pick/cols*rh;u_sc[SC_GALLERY].off=CL(u_sc[SC_GALLERY].off,y+rh-c.y1+c.y0,y);
  }
  fg.pick=MIN(n-1,fg.pick);
  R old=ui.clip;
  u_sc[SC_GALLERY].max=MAX(0,rh*rows-c.y1+c.y0);
  R rest=u_scroll(SC_GALLERY,c);
  int budget=3,top=rest.y0;
  FR(i,n) {
    int k=fg.id[i],y=top+i/cols*rh;
    if(y+rh<c.y0 || y>=c.y1){ui.id+=2;continue;}
    R cell=u_col((R){rest.x0,y,rest.x1,y+rh-DP(3)},i%cols,cols,4);
    int f=u_cell(cell,fg.pick==i);
    if((f&W_HOT) && ui.mode==M_HASH)u_tip(f,u_f("%s    %s",u_fnames[k],fg_tip(k)));
    R inset=u_in(cell,DP(3)),caption=u_cut(&inset,'b',ui.big?26:19);
    const char *name=u_fnames[k];
    float em=ui.em;
    while(em>9*ui.k && u_tw(name,em)>caption.x1-caption.x0)em-=.5f*ui.k;
    u_textx(caption,name,1,HX(TXT),em);
    R pin=u_cut(&inset,'r',ui.big?32:21);
    int width=MIN((inset.x1-inset.x0)/ui.k-2,ui.big?98:90);
    R art=u_mid(inset,width,MIN(width*.6f,(inset.y1-inset.y0)/ui.k-2));
    u_sunk(art,1),fg_art(u_in(art,ui.lw),k,&budget);
    pin.y1=pin.y0+DP(ui.big?34:22);
    int fav=fg_star(k);
    int g=u_tip(u_wid(pin),fav?"Remove from favourites":"Add to favourites");
    if(fav)u_iconx(pin,I_FILEPIN,HX(0x735124),HX(0xffc43b));
    else u_icon(pin,I_FILEPIN,!(g&W_HOT));
    if(g&W_CLICK){fg_toggle(k);break;}
    if(f&W_CLICK || f&W_DBL) {u_scissor(old);fg_pick(k,0);return;}
    if((f|g)&W_RIGHT) {
      static const char *const add[]={"Open settings","Apply now","Add to favourites","Reset settings"};
      static const char *const del[]={"Open settings","Apply now","Remove from favourites","Reset settings"};
      fg.menu=k;
      u_popup(-7,(R){ui.x,ui.y,ui.x,ui.y},fav?del:add,4,-1);PICS(I_SLIDERS,I_CHECK,I_FILEPIN,I_RESET);
    }
  }
  rest.y0=top+rh*rows;
  u_scrolled(SC_GALLERY,c,rest,old);
  int action=u_picked(-7);
  if(action>=0)fg_pick(fg.menu,action);
}
static int fg_kind(int i) {
  if(i>=UC_F_HUE && i<=UC_F_VIGNETTE)return i-UC_F_HUE;
  return i>=UC_F_ALPHACUT && i<u_fcmd(F_N)?F_ALPHACUT+i-UC_F_ALPHACUT:-1;
}
static const char *fg_tip(int k) {
  if(fx_focus(k))return "Drag on the image to position the centre. Right-click to recenter";
  if(fx_generate(k))return "Create pixels on this layer or in the selection";
  switch(k) {
    case F_CUSTOM:return "Edit a 5 by 5 convolution matrix. A scale of zero uses the sum of the weights";
    case F_CURVES:return "Adjust the tone curve or edit red, green and blue separately";
    case F_SHEAR:return "Bend along a curve. Add points to control displacement";
    case F_MIXER:return "Mix the red, green and blue channels into each output channel";
    case F_SELCOLOR:return "Adjust cyan, magenta, yellow and black in nine colour ranges";
    case F_PASTEALPHA:return "Replace transparency using copied pixels or their brightness";
    case F_MATCHCOLOUR:return "Match tones to copied pixels or the layer below";
    case F_DISPLACE:return "Copy a map in Paint first. Red shifts horizontally and green shifts vertically";
    case F_REPLACE:return "Choose the source and replacement colours, then adjust tolerance";
    case F_TEXTURIZER:return "Light a pattern or custom texture over the layer";
    case F_FLOYD:return "Diffuse colour errors across pixels. Choose levels or the current palette";
    case F_OFFSET:return "Shift pixels and wrap, extend or clear the edges";
    case F_STICKER:return "Outline the opaque part of a layer with an optional gap";
    case F_GRADMAP:return "Map brightness through a gradient";
    case F_LENS:return "Correct barrel or pincushion distortion";
    case F_WALPHA:case F_BALPHA:return "Recover transparent edges and original ink colours";
    default:break;
  }
  if(uf_colours(k)==2)return "Choose ink and paper colours in the filter settings";
  if(uf_colours(k))return "Uses an adjustable ink colour";
  const UFParam *p=u_fadj[k];
  return p[2].name?u_f("%s, %s, %s",p[0].name,p[1].name,p[2].name):
    p[1].name?u_f("%s and %s",p[0].name,p[1].name):p[0].name?u_f("Adjust %s",p[0].name):u_fnames[k];
}
