static int u_inkfield(R *r,const char *name,u32 *c,int id,int *active) {
  R q=u_row(r);u32 was=*c;
  float w=(q.x1-q.x0)/ui.k,chip=ui.big?33:22;
  float hex=ui.big?77:67;
  u_text(u_cut(&q,'l',CL(w-2*chip-hex-(ui.big?38:27),38,ui.big?96:70)),name,0,TXT);
  FR(i,2) {
    R b=u_in(u_cut(&q,'r',chip),DP(2));
    if(u_tip(u_wid(b),i?"Use foreground colour":"Use fill colour")&W_CLICK)*c=A.col[!i]|0xff000000;
    u_chip(b,A.col[!i],0);
  }
  R t=u_cut(&q,'r',hex);
  if(u_tip(u_wid(t),"Type a hex colour")&W_DOWN && ui.edit!=ui.id)u_editstart(ui.id,u_hex(*c));
  char b[12];int a=u_edit(t,ui.id,b,sizeof b);
  if(!a)u_sunk(t,1),u_text(t,u_hex(*c),1,TXT);
  if(a==2) {
    char *s=b+(*b=='#');int n=strspn(s,"0123456789abcdefABCDEF");
    u32 x=strtoul(s,0,16);
    if(!s[n] && (n==3||n==6))*c=n==3?RGBA((x>>8)*17,(x>>4&15)*17,(x&15)*17,255):HX(x);
    else toast("Use #RGB or #RRGGBB");
  }
  if(u_tip(u_wid(q),"Adjust red, green and blue")&W_CLICK)*active=*active==id?0:id;
  u_chip(u_in(q,DP(1)),*c,*active==id);
  if(*active==id) {
    static const char *const rgb[]={"Red","Green","Blue"};
    FR(i,3) {
      int v=CH(*c,i);
      u_slidei(u_row(r),rgb[i],&v,0,255,"%.0f");
      *c=(*c&~(255u<<(8*i)))|((u32)v<<(8*i));
    }
  }
  return was!=*c;
}
