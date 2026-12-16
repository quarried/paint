static int fi_hot(void) { return fi.focus && !ui.dlg && fi_bound() && !LY.lock; }
static void fi_compare(int on) {
  if(!fi_bound())return;
  fi.dv[0]=!on,fx_compare=on?&LY:0;
  if(LY.depth)r_contentgen++;
  r_damage(CANVAS);
}
static void fi_leave(void) {
  if(fx_compare)fi_compare(0);
  fi.focus=0;
}
static int fi_write(void) {
  if(!fi.dirty || !fi_bound())return 1;
  if(u_missing())return 0;
  int src=hist_cmd;
  hist_cmd=1+(fi.dlg!=DLG_FILT?UC_EFFECTS:fx_stage.n==LY.nfx+1?u_fcmd(fi.fk):UC_ADJUST);
  int ok=su_publish();
  hist_cmd=src;
  if(!ok)su_close(0);
  return ok;
}
static void fi_hide(void) {
  fi_leave(),su_close(0);
  if(dk_on(DK_FX))dk_toggle(DK_FX);
}
static void fi_cancel(void) {
  if(!fi.dirty || !fi_bound())return;
  float scroll=u_sc[SC_FX].off;
  ls_stage.style=LY.style?*LY.style:ls_default();
  fx_release(fx_stage.fx,fx_stage.n);
  fx_stage.n=LY.nfx,fx_copy(fx_stage.fx,LY.fx,LY.nfx);
  if(fi.dlg==DLG_FILT)u_adjsel(CL(fx_stage.at,0,MAX(0,LY.nfx-1)));
  fx_stage.layer=ls_stage.layer=0,fi.dirty=fi.done=0;
  u_sc[SC_FX].off=scroll,fi_compare(0);
}
static void fi_settle(void) {
  if(!fx_stage.on)return;
  if(!fi_same())return (void)su_close(0);
  if(D.rev!=fx_stage.rev || D.f!=fi.frame) {
    if(fi.dirty || LY.nfx!=fx_stage.n || (LY.nfx && memcmp(LY.fx,fx_stage.fx,LY.nfx*sizeof(Adjust))) ||
      (LY.style?memcmp(LY.style,&ls_stage.style,sizeof fi.style):!su_empty(&ls_stage.style)))return (void)su_close(0);
    fx_stage.rev=D.rev,fi.frame=D.f,fi.dv[7]=0;
    if(uf.browse)fg_clear();
  }
  if(ui.grab || ui.edit/U_ID==Z_PANEL+DK_FX)return;
  if(fi_write() && fi.done)fi_hide();
}
static void fi_open(int page,int arg) {
  u_before(),ras_commit(),fi_write();
  if(LY.lock)return;
  fi.dlg=page,fi.focus=1,ui.sheet=ui.pop=ui.edit=fi.find=fi.jump=0;
  su_open(page==DLG_STYLE?arg:0);
  dk_focus(DK_FX);
  if(page!=DLG_FILT)return;
  if(arg==-2 || (arg<0 && !fx_stage.n))fg_open(arg==-2?0:2);
  else if(arg<0){u_adjsel(fx_stage.n-1);if(arg==-3)fg_open(1);}
  else if(u_adjadd(arg,1))su_preview();
  else if(fx_stage.n)u_adjsel(fx_stage.n-1);
  else fg_open(2);
}
static void fi_bind(void) {
  if(fi_bound() && D.f==fi.frame)return;
  int edit=ui.edit,pop=ui.pop,active=fx_stage.at;
  int same=fi.target==&LY && fi.tab==tab_index();
  su_open(0);
  if(!fi.dlg)fi.dlg=fx_stage.n?DLG_FILT:DLG_STYLE;
  if(same && fx_stage.n)fx_stage.at=MIN(active,fx_stage.n-1);
  if(fi.dlg==DLG_FILT)u_fxpage(1);
  if(edit/U_ID!=Z_PANEL+DK_FX)ui.edit=edit;
  ui.pop=pop;
}
static void fi_confirm(void) {
  if(uf.browse) { if(fg.count)fg_pick(fg.id[fg.pick],0); }
  else if(!u_missing())fi.done=1;
  else toast(u_missing());
}
static void fi_panel(R r) {
  if((unsigned)D.lay>=CS.nl)return;
  if(LY.lock) {
    R a=u_mid(r,MIN(210,(r.x1-r.x0)/ui.k),ui.big?41:26);
    if(u_tip(u_btn(a,I_LOCK,"Unlock layer",0),"Unlock to edit layer style")&W_CLICK)ui.cmd=UC_LLOCK+1;
    return;
  }
  if(!fi_bound() || fi.frame!=D.f) {
    if(ui.mode==M_DRAW || ui.mode==M_ACT)return;
    fi_bind();
  }
  fi.room=(int)((r.y1-r.y0)/ui.k)+46;
  int shorty=u_fshort(),brief=shorty || fi.room<315;
  ui.row=ui.big?(fi.dlg==DLG_FILT && !uf.browse && u_tightcurve(fi.fk)?32:shorty?36:40):ui.row;
  R foot=u_cut(&r,'b',ui.big?(shorty?34:40):23);
  u_cut(&r,'b',brief?4:8);
  int page=fi.dlg;
  su_pages(&r);
  int narrow=foot.x1-foot.x0<DP(ui.big?263:232);
  if(uf.browse) {
    R b=u_cut(&foot,'r',ui.big?96:80);
    if(u_btn(b,-1,fg.returning==1?"Replace":"Add",fg.count?ON:OFF)&W_CLICK)fi_confirm();
    u_text(foot,u_f("%d filters",fg.count),0,DIM);
  } else {
    if(u_tip(u_btn(u_cut(&foot,'r',ui.big?74:60),-1,"Done",u_missing()?OFF:0),"Keep changes and close the panel    Enter")&W_CLICK)fi_confirm();
    u_cut(&foot,'r',4);
    if(u_tip(u_btn(u_cut(&foot,'r',narrow?(ui.big?38:25):74),narrow?I_UNDO:-1,narrow?0:"Revert",0),"Restore the style from the start of this edit")&W_CLICK) {
      fi_compare(0);
      if(su_apply(fx_prior.style,fi.saved,fx_prior.nfx))su_close(0);
      fi.room=0;return;
    }
    if(u_tip(u_check(foot,"Preview",fi.dv[0]),"Compare with the original   P"))fi_compare(fi.dv[0]);
  }
  if(page==fi.dlg && !empty(r)) {
    if(page==DLG_STYLE)su_panel(r);
    else u_fopts(r);
  }
  fi.room=0;
}
