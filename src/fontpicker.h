static struct {
  u16 list[FONT_MAX];
  int start[FONT_MAX+1],row,col,n,m,serial,tab,cap,focus,reveal;
  char sample[96];
} fp;
static int fp_selected(void) { return fp.n?fp.list[fp.start[fp.row]+fp.col]:-1; }
static void fp_use(int row,int col) {
  fp.row=CL(row,0,MAX(0,fp.n-1)),fp.col=CL(col,0,MAX(0,fp.start[fp.row+1]-fp.start[fp.row]-1));
  int i=fp_selected();
  if(i<0){fo_drop();fo.key=0;return;}
  if(fo.key!=font_book.v[i].key||(!fo.ready&&!fo.waiting))fo_select(i);
}
static int fp_match(Face *f) {
  const char *s=ui.search;
  while(*s) {
    if(*s==' '){s++;continue;}
    int n=strcspn(s," ");char q[sizeof ui.search];
    memcpy(q,s,n),q[n]=0,s+=n;
    if(!u_match(f->family,q)&&!u_match(f->name,q)&&!u_match(f->style,q)&&!u_match(f->ps,q))return 0;
  }
  return 1;
}
static void fp_filter(void) {
  int sel=fo.select!=~0u?fo_lookup(fo.select):fo_row(fo.key),row=0,col=0;
  fo.select=~0u;
  const char *last=0;
  fp.n=fp.m=0;
  FR(j,fp.tab==2?LEN(fo_pref.recent):font_book.n) {
    int i=fp.tab==2?fo_row(fo_pref.recent[j]):j;
    if(i<0)continue;
    Face *v=font_book.v+i;
    if((fp.tab==1&&fo_rank(fo_pref.fav,LEN(fo_pref.fav),v->key)<0)||!fp_match(v))continue;
    if(!last||fp.tab==2||font_cmp(last,v->family))fp.start[fp.n++]=fp.m,last=v->family;
    if(sel==i)row=fp.n-1,col=fp.m-fp.start[row];
    fp.list[fp.m++]=i;
  }
  fp.start[fp.n]=fp.m,fp.serial=fo.serial,fp.reveal=3;
  fp_use(row,col);
}
static void fp_open(void) {
  if(!font_book.n)fo_update(0);
  fo_drop(),fo.active=1,fo.key=0,fo.select=A.font;
  fp.tab=fp.focus=0,*ui.search=0,fp.cap=font_host?font_host(0,0,0):0;
  Shape *s=f_live();if(!s||s->kind!=S_TEXT)s=u_selected();
  if(s&&s->kind==S_TEXT&&*t_str(s)) {
    u_copy(fp.sample,sizeof fp.sample,t_str(s));
    fp.sample[strcspn(fp.sample,"\r\n")]=0;
  }
  if(!*fp.sample)strcpy(fp.sample,"Aa Bb Cc 123");
  fp_filter();
}
static int fp_close(int ok) {
  if(ok) {
    if(!fp.n||!fo.ready)return toast(fo.waiting?"Loading font":"Choose an available font"),0;
    u32 id=fo_accept();
    if(!id&&fo.key!=font_hash(font_names[0]))return toast("Font unavailable. Try another face"),0;
    if(A.font!=id)A.font=id,F.co=0,u_restyle(FS_FONT);
    fo_push(fo_pref.recent,LEN(fo_pref.recent),fo.key,0);
  }
  return fo.active=0,fo_drop(),1;
}
static void fp_favorite(void) {
  if(fp.n)fo_push(fo_pref.fav,LEN(fo_pref.fav),fo.key,1);
  if(fp.tab==1)fp.serial=-1;
}
static int fp_list(R r,int style) {
  int id=7+style,base=style?fp.start[fp.row]:0,n=style?(fp.n?fp.start[fp.row+1]-base:0):fp.n;
  int active=style?fp.col:fp.row,h=DP(ui.big?38:23),done=0;
  u_sunk(r,1),r=u_in(r,ui.lw);
  int rows=r.y1-r.y0;
  if(fp.reveal&(1<<style)) {
    float v=u_sc[id].off;
    int end=MAX(0,n*h-rows);
    u_sc[id].max=end,u_sc[id].off=CL(v,MAX(0,(active+1)*h-rows),MIN(active*h,end));
    fp.reveal&=~(1<<style);
  }
  R old=ui.clip,s=u_scroll(id,r);
  int y=s.y0,first=MAX(0,(r.y0-y)/h),end=MIN(n,(r.y1-y+h-1)/h),uid=ui.id;
  for(int j=first;j<end;j++) {
    int k=style?base+j:fp.start[j],i=fp.list[k],on=j==active;
    Face *v=font_book.v+i;
    R q={s.x0,y+j*h,s.x1,y+(j+1)*h};
    ui.id=uid+j;
    int a=u_tip(u_cell(q,on),v->name);
    int hit=(a&W_CLICK)||(!ui.big&&(a&W_DOWN))||(a&(W_RIGHT|W_DBL));
    if(hit) {
      fp.focus=style;
      if(style)fp_use(fp.row,j);
      else if(!on)fp_use(j,0),fp.reveal|=2;
      if(a&W_RIGHT)fp_favorite();
      if((a&W_DBL)&&on&&fo.ready)done=1;
    }
    q.x0+=DP(6),q.x1-=DP(4);
    if((style||fp.tab==2)&&fo_rank(fo_pref.fav,LEN(fo_pref.fav),v->key)>=0)
      u_iconx(u_cut(&q,'r',18),T_STAR,HX(0xb47b10),HX(0xffcd47));
    if(!style&&fp.tab!=2&&fp.start[j+1]-k>1&&q.x1-q.x0>DP(162))
      u_text(u_cut(&q,'r',28),u_f("%d",fp.start[j+1]-k),2,on?0x26578a:PALE);
    u_text(q,style?v->style:fp.tab==2?v->name:v->family,0,on?0x11395a:TXT);
  }
  ui.id=uid+FONT_MAX,s.y0=y+n*h;
  u_scrolled(id,r,s,old);
  return done;
}
static int fp_panel(R c) {
  static const char *const tabs[]={"All fonts","Favourites","Recent"};
  int width=c.x1-c.x0,height=c.y1-c.y0,small=width<DP(380),low=height<DP(ui.big?295:232);
  int tiny=height<DP(ui.big?188:126),shortest=height<DP(ui.big?122:92);
  int swap=tiny&&ui.edit&&ui.edit==ui.form[1],hit=ui.big?low?34:40:24;
  if(shortest)hit=ui.big?30:20;
  R q=u_cut(&c,'t',hit);
  if(u_tip(u_btn(u_cut(&q,'r',hit+3),I_PLUS,0,0),"Open font files")&W_CLICK)file_pick(6);
  u_cut(&q,'r',3);
  if(fp.cap&FO_FOLDER) {
    if(u_tip(u_btn(u_cut(&q,'r',hit+3),I_FOLDER,0,fo.busy?OFF:0),"Choose a folder of fonts")&W_CLICK)fo_scan(FO_FOLDER);
    u_cut(&q,'r',3);
  }
  if(fp.cap&(FO_LOCAL|FO_NATIVE)) {
    int local=fp.cap&FO_LOCAL;
    if(u_tip(u_btn(u_cut(&q,'r',local?(small?62:104):hit+3),local?-1:I_LOOP,local?(small?"Local":"Local fonts..."):0,fo.busy?OFF:0),local?"Use installed fonts on this device":"Refresh installed fonts")&W_CLICK)fo_scan(FO_LOCAL);
    u_cut(&q,'r',5);
  }
  R edit=q;
  if(swap)ui.id++;
  else if(u_field(q,ui.search,sizeof ui.search,small?"Search":"Find a family or style"))fp.serial=-1;
  ui.find=ui.id;
  u_cut(&c,'t',low?3:7);
  int tab=fp.tab;
  if(shortest)ui.id+=3;
  else tab=u_tabs(u_cut(&c,'t',ui.big?low?32:37:24),tabs,3,fp.tab);
  if(tab!=fp.tab)fp.tab=tab,fp.serial=-1;
  if(fp.serial!=fo.serial)fp_filter();
  u_cut(&c,'t',low?2:5);
  R info={0};
  if(!tiny)info=u_cut(&c,'b',hit);
  if(tiny)ui.id++;
  else {
  R fav=u_cut(&info,'r',hit+4);
  int star=fo_rank(fo_pref.fav,LEN(fo_pref.fav),fo.key)>=0;
  if(u_tip(u_btn(fav,-1,0,fp.n?star?ON:0:OFF),star?"Remove favourite":"Add favourite")&W_CLICK)fp_favorite();
  u_iconx(fav,T_STAR,HX(star?0x9c620b:0x6284a2),HX(star?0xffcd47:0xe4eff9));
  u_cut(&info,'r',4);
  }
  int field=swap||(!tiny&&((!low&&height>DP(ui.big?332:252))||(ui.edit&&ui.edit==ui.form[1])));
  if(field)u_field(swap?edit:info,fp.sample,sizeof fp.sample,"Preview text"),ui.form[1]=ui.id;
  else ui.form[1]=0,ui.id++;
  if(!tiny)u_cut(&c,'b',low?2:5);
  int preview=tiny&&!swap?0:MIN(DP(ui.big?100:96),MAX(0,(c.y1-c.y0)/(low?3:2)));
  R paper=c;paper.y0=paper.y1-preview,c.y1=paper.y0-DP(low?2:7);
  int sep=width*61/100;
  if(!low) {
    R head=u_cut(&c,'t',ui.big?26:20);
    R a=head;a.x1=head.x0+sep,head.x0=a.x1+DP(6);
    int n=fp.n?fp.start[fp.row+1]-fp.start[fp.row]:0;
    u_text(a,u_f("%d %s",fp.n,fp.tab==2?fp.n==1?"face":"faces":fp.n==1?"family":"families"),0,fp.focus?DIM:0x225b90);
    u_text(head,u_f("%d %s",n,n==1?"style":"styles"),0,fp.focus?0x225b90:DIM);
  }
  int done=0;
  if(swap){paper=c;preview=c.y1-c.y0;ui.id+=2*(FONT_MAX+2);}
  else if(!fp.n) {
    u_sunk(c,1),u_text(c,*ui.search?"No matches":fp.tab==1?"No favourites yet":"No recent fonts",1,DIM);
    ui.id+=2*(FONT_MAX+2);
  } else {
    R a=c;a.x1=c.x0+sep,c.x0=a.x1+DP(6);
    done=fp_list(a,0);done|=fp_list(c,1);
  }
  int i=fp_selected();
  Face *v=i>=0?font_book.v+i:0;
  const char *name=fo.busy?"Scanning fonts...":v?v->name:"";
  if(!tiny&&!field)u_text(info,name,0,TXT);
  if(preview>0) {
    u_sunk(paper,2),paper=u_in(paper,ui.lw);
    if(v&&fo.ready)u_typesample(paper,v->ref<0?v->id:FONT_TEMP,2,*fp.sample?fp.sample:"Aa");
    else if(v)u_text(paper,fo.waiting?"Loading...":"No outline available",1,DIM);
  }
  if(field&&!tiny) {
    R label={ui.modal.x0+DP(ui.big?16:19),info.y1+DP(7),ui.modal.x1-DP(208),ui.modal.y1-DP(ui.big?15:18)};
    if(label.x1>label.x0+DP(50)) {
      if(u_tw(name,ui.em)>label.x1-label.x0&&v)name=v->style;
      u_text(label,name,0,DIM);
    }
  }
  return done;
}
static int fp_key(int k,int mods) {
  if(mods==MOD_CTRL&&k=='f')return u_editstart(ui.find,ui.search),1;
  if(k==K_TAB&&ui.form[1]) {
    int search=ui.edit!=ui.find;
    return u_editstart(search?ui.find:ui.form[1],search?ui.search:fp.sample),1;
  }
  if(mods||k<K_LEFT||k>K_PGDN||(ui.edit&&(ui.edit!=ui.find||k<K_UP||k==K_HOME||k==K_END)))return 0;
  if(k<=K_RIGHT)return fp.focus=k==K_RIGHT,1;
  int delta=k==K_UP?-1:k==K_DOWN?1:k==K_PGUP?-8:k==K_PGDN?8:k==K_HOME?-FONT_MAX:FONT_MAX;
  return fp_use(fp.row+(!fp.focus)*delta,fp.focus?fp.col+delta:0),fp.reveal=3,1;
}
