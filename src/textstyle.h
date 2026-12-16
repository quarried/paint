static int t_flags(const Shape *s,int pos) {
  int f=s->type.flags;
  FR(i,LEN(s->runs)) {
    u32 r=s->runs[i];
    if(!r || (int)(r>>8)>pos)break;
    f=(u8)r;
  }
  return f;
}
static void t_expand(const Shape *s,u8 *v,int n) {
  int j=0,f=s->type.flags;
  FR(i,n) {
    while(j<LEN(s->runs) && s->runs[j] && (int)(s->runs[j]>>8)<=i)f=(u8)s->runs[j++];
    v[i]=f;
  }
}
static int t_compress(Shape *s,const u8 *v,int n) {
  u32 a[LEN(s->runs)]={0};
  int j=0;
  for(int i=1;i<n;i++)if(v[i]!=v[i-1]) {
    if(j==LEN(a))return toast("Too many styles. Split this text into two objects"),0;
    a[j++]=(i<<8)|v[i];
  }
  if(n)s->type.flags=v[0];
  memcpy(s->runs,a,sizeof a);
  return 1;
}
static void t_splice(Shape *s,int a,int b,int len) {
  if(!*s->runs)return;
  int n=strlen(t_str(s));
  if(!n || n>T_MAX || n-b+a+len>T_MAX)return;
  u8 v[T_MAX];
  t_expand(s,v,n);
  int f=v[a && a==b?a-1:a];
  memmove(v+a+len,v+b,n-b),memset(v+a,f,len);
  t_compress(s,v,n-b+a+len);
}
static int t_format(Shape *s,int a,int b,int mask,int flags) {
  int n=strlen(t_str(s));
  if(n>T_MAX)return 0;
  a=CL(a,0,n),b=CL(b,a,n);
  if(a==b)a=0,b=n;
  if(!n)s->type.flags=(s->type.flags&~mask)|(flags&mask);
  u8 v[T_MAX];
  t_expand(s,v,n);
  for(int i=a;i<b;i++)v[i]=(v[i]&~mask)|(flags&mask);
  return t_compress(s,v,n);
}
static u32 t_upper(u32 c) {
  if((c>='a' && c<='z') || (c>=224 && c<=254 && c!=247) || (c>=945 && c<=971 && c!=962) || (c>=1072 && c<=1103))return c-32;
  return c==255?376:c==962?931:c==1105?1025:c;
}
static float t_sx(const Shape *s) { return s->type.sx>0?s->type.sx:1; }
static float t_sy(const Shape *s) { return s->type.sy>0?s->type.sy:1; }
static float t_step(const Shape *s) { return (s->leading>0?s->leading:1.25f)+MAX(0,s->type.gap); }
static float t_lead(const Shape *s) { return s->size*t_step(s); }
static float t_arc(const Shape *s,float x,float w) {
  if(!s->type.bend || w<.01f)return 0;
  float a=CL(x/w,0.f,1.f);
  return -4*s->type.bend*a*(1-a);
}
static void t_runpath(Shape *out,int start,float x,float y,float sx,float sy,float w,int flags,int curved) {
  int end=out->nn;
  float slant=flags&TF_ITALIC?.23f:0;
  for(int i=start;i<end;i++) {
    Node p=out->n[i];
    p.x=x+sx*(p.x-slant*p.y),p.y=y+p.y*sy;
    p.ix=sx*(p.ix-slant*p.iy),p.iy*=sy;
    p.ox=sx*(p.ox-slant*p.oy),p.oy*=sy;
    out->n[i]=p;
    if(flags&TF_BOLD) {
      p.x+=.035f*sx;
      if(out->nn>=262144 || !R_PUSH(out->n,out->nn,p))return;
    }
  }
  if(!w || !(flags&(TF_UNDER|TF_STRIKE)))return;
  float area=0,biggest=0;
  for(int i=start,j=start;i<end;i++) {
    if(out->n[i].brk)j=i,area=0;
    int last=i+1==end || out->n[i+1].brk;
    Node a=out->n[i],b=out->n[last?j:i+1];
    area+=(a.x-b.x)*(a.y+b.y);
    if(last && fabsf(area)>fabsf(biggest))biggest=area;
  }
  FR(k,2)if(flags&(TF_UNDER<<k)) {
    float z=y+(k?-.31f:.09f)*sy;
    int n=curved?CL((int)(fabsf(w)*6),4,256):1;
    FR(i,2*n+2) {
      float t=(i<=n?i:2*n+1-i)/(float)n;
      Node p={.x=x+w*t,.y=z+((i>n)^(biggest<0)?.052f*sy:0),.brk=!i,.w=1};
      if(out->nn>=262144 || !R_PUSH(out->n,out->nn,p))return;
    }
  }
}
static TChar *t_ch;
static int t_shape(const Shape *s,int start,float *width,float y,Shape *out) {
  static int cap;
  const char *t=t_str(s),*p=t+start;
  int len=strcspn(p,"\n"),n=0,id=font_index(s->font),first=out?out->nn:0;
  if(len>T_MAX)return -1;
  if(cap<=len) {
    if(!resize_array(&t_ch,len+64,sizeof *t_ch))return -1;
    cap=len+64;
  }
  TFont *f=id>=T_FACES?t_fonts+id:0;
  float x=0;
  const char *end=p+len;
  while(p<end) {
    int pos=p-t,flags=t_flags(s,pos),small=0;
    const char *q=p;
    int caps=flags&(TF_CAPS|TF_SMALL);
    static char upper[T_MAX+1];
    if(!caps && !*s->runs && !s->type.word)q=end;
    else do {
      const char *r=q;
      u32 c=utf_read(&r),up=caps?t_upper(c):c;
      int sm=(flags&TF_SMALL) && c!=up;
      if(q!=p && (sm!=small || t_flags(s,q-t)!=flags))break;
      small=sm;
      if(caps) {
        char u[4];int count=utf_write(u,up);
        if(count==r-q)memcpy(upper+(q-p),u,count);
        else memcpy(upper+(q-p),q,r-q);
      }
      q=r;
    }while(q<end && !(s->type.word && q[-1]==' '));
    int size=q-p,begin=out?out->nn:0;
    if(caps)upper[size]=0;
    const char *src=caps?upper:p;
    float sc=(small?.76f:1)*(flags&(TF_SUP|TF_SUB)?.64f:1);
    float sx=t_sx(s)*sc,sy=t_sy(s)*sc;
    float base=-s->type.shift+t_sy(s)*(flags&TF_SUP?-.4f:flags&TF_SUB?.19f:0);
    float w=0;
    int count=0;
    TChar *ch=t_ch+n;
    if(f && f->host) {
      count=shaper.line(f->host,src,size,s->track,0,0,ch,out,&w);
      if(count<0 || count>size)return -1;
    } else {
      int g=0;
      for(const char *a=src;a<src+size;) {
        int off=a-src,last=g;u32 c=utf_read(&a);
        g=f?t_find(f,c):(int)c;
        if(f && !g && c>255 && u_letter(c)!='?')g=t_find(f,u_letter(c));
        if(count)w+=s->track;
        if(f)w+=t_kern(f,last,g)/(float)f->em;
        ch[count++]=(TChar){off,g,w};
        if(f && out)t_outline(out,f,g,w,0);
        w+=f?t_short(f->hmtx,MIN(g,f->nh-1)*4)/(float)f->em:s->font==6?.69f:t_adv(c)*t_scale(s)+(s->font==1?.055f:0);
      }
      ch[count]=(TChar){size,0,w};
    }
    FR(i,count+1) {
      TChar *a=ch+i;
      a->pos+=pos,a->x=x+a->x*sx,a->flags=flags,a->sc=sc,a->base=base;
    }
    float advance=(w+(q<end?s->track:0)+(q[-1]==' '?s->type.word:0))*sx;
    if(out && (flags || x || y+base || sx!=1 || sy!=1))t_runpath(out,begin,x,y+base,sx,sy,advance,flags,s->curve || s->type.bend);
    x+=advance,n+=count,p=q;
  }
  if(!n)t_ch[0]=(TChar){.pos=start+len,.sc=1,.base=-s->type.shift};
  else if(s->type.word && p[-1]==' ')t_ch[n].x=x;
  float offset=x*s->align*.5f-(start?0:s->type.indent);
  FR(i,n+1) {
    TChar *a=t_ch+i;
    a->base+=t_arc(s,a->x,x),a->x-=offset;
  }
  if(out && (offset || s->type.bend || s->curve))for(int i=first;i<out->nn;i++) {
    Node *a=out->n+i;
    float bend=t_arc(s,a->x,x);
    a->iy+=t_arc(s,a->x+a->ix,x)-bend,a->oy+=t_arc(s,a->x+a->ox,x)-bend;
    a->y+=bend,a->x-=offset;
    if(s->curve)t_wrapnode(s,a);
  }
  if(width)*width=MAX(*width,x*s->size);
  return n;
}
