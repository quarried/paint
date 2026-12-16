#include <stdarg.h>
#include <stddef.h>
static int v_sizes(int *, int *, int *, int *);
static void lib_ink(int),lib_unstyle(void),lib_tip_preview(R,const Brush *,u32,float),lib_quick(R), lib_default_brush(int), lib_tick(void), lib_sample(R, const Brush *, u32), lib_preview(R, const Brush *, u32);
static const char *const *lib_tips(int *), *const *lib_tip_groups(int *);
#define u_clamp(x) CL(x, 0.f, 1.f)

static const char *const u_font[] = {
  "88AtAj AfAf", "77AtAq DtDq", "55DtBf ItGf AoKo AjKj", "65Is^GtE't)Aq^AnE'm^JlJi(Ef^BfAg E'uE'e", "44Dt)Aq(Dm)Gq(Dt Mm)Jj(Mf)Pj(Mm MtDf", "42NfDo^CpCr(Ft)Ir^InEm^AlAi(Ef^LfMn", "77AtAq",
  "63Du^AqAk^AfDb", "36Au^DqDk^DfAb", "44DtDm AsGn GsAn", "77FoFg AkKk", "36C'fAd", "66AkFk", "88AfAf", "22HuAd",
  "44E't)Am(E'f)Jm(E't", "00AqDt DtDf", "44As^BtE't)Ip^ImAf AfJf", "44As^CtEt)Iq(EmCm Em)Jj(Ef^BfAg", "33HfHt HtAi AiKi", "44ItBt BtBm Bn^DoEo)Jj(Ef^BfAg", "44Is^HtGt)Ak(E'f)Jj(E'n)Aj", "44AtJt JtDf",
  "44E't)Bq(E'm)Iq(E't E'm)Aj(E'f)Jj(E'm", "44Bg^CfDf)Jo(E't)Ap(E'l)Jp", "88ApAp AfAf", "66C'pC'p C'fAd", "66KpAk AkKf", "77AmKm AiKi", "66ApKk KkAf", "44As^BtDt)Hq^HoEm^DlDj DfDf",
  "55LnLj^LhNh^QhQl^QtIt)Ak(Ib^LbNc Ln)Ek(Hh)Lm",
  "11AfG't G'tNf CjLj", "86AtAfEf)Jj(EmAm AtEt)Iq(Em", "53Ls^JtHt)Am(Hf^JfLg", "85AfAtEt)Mm(EfAf", "85ItAtAfIf AmHm", "84ItAtAf AmHm", "57Ls^JtHt)Am(Hf^KfLhLmHm", "88AtAf LtLf AmLm", "88AtAf", "27FtFj(BfAf",
  "81AtAf JtAk DnKf", "82AtAfHf", "88AfAt AtHf HfOt OtOf", "88AfAt AtLf LfLt", "55G't)Am(G'f)Nm(G't", "84AfAtEt)Jp(EkAk", "55G't)Am(G'f)Nm(G't IiNd", "81AfAtEt)Jp(EkAk EkKf", "54Is^GtE't)Aq^AnE'm^JlJi(Ef^BfAg", "22AtKt FtFf",
  "77AtAk(F'f)LkLt", "11AtGf GfMt", "22AtEf EfJt JtNf NfSt", "11AtLf LtAf", "11AtF'm LtF'm F'mF'f", "43AtKt KtAf AfKf", "85DuAuAbDb", "22AuHd", "58AuDuDbAb", "33AmE't E'tJm", "00AdKd", "55AuCr",
  "54Bo^CpEp)Im If IlEl)Ai(Df)Ij", "84AuAf Am(Fp)Jk(Ff)Ai", "54Io^GpFp)Ak(Ff^GfIg", "48JuJf Jm(Ep)Ak(Ef)Ji", "44AkJk(Fp)Ak(Ff^HfIg", "21Gu)CqCf ApGp", "48JpJe(Eb^CbBc Jm(Ep)Ak(Ef)Ji", "87AfAu Am(Ep)IlIf", "88ApAf AtAt", "08CpCe(Ab CtCt",
  "82AuAf HpAj CmIf", "88AuAf", "87AfAp Am(Ep)HlHf Hm(Lp)PlPf", "87AfAp Am(Ep)IlIf", "44Fp)Ak(Ff)Kk(Fp", "84ApAb Am(Fp)Jk(Ff)Ai", "48JpJb Jm(Ep)Ak(Ef)Ji", "80AfAp Al(Fp", "54Go^FpDp)An^AlDk^HjHh(Df^BfAg", "33CsCi(Gf ApGp",
  "78ApAj(Ef)Ii IpIf", "13ApE'f E'fJp", "13ApEf EfHp HpKf KfOp", "13ApJf JpAf", "13ApE'f JpDd^CbAb", "33ApIp IpAf AfIf", "54Fu)CrCn^ClAk^CjCeCd(Fb", "88AuAb", "45Au)DrDn^DlFk^DjDeDd(Ab", "66Ai^BmFk^JiKm",
  "88AfAf GfGf MfMf", "66Dt)Aq(Dn)Gq(Dt"};
enum { U_LIFT = 1, U_KX = 2, U_KY = 4, U_FILL = 8 };
static int u_path(const char *s, V *p, u8 *f, int max) {
  int n = 0, fl = U_LIFT;
  while (*s) {
    int op = strchr(" )(^*", *s) ? *s++ : 0; V q[2], a, b, c;
    if (op == ' ') { fl |= U_LIFT; continue; }
    if (op == '*') { fl |= U_FILL; continue; }
    FR(i, 1 + (op == '^')) { q[i].x = *s++ - 'A'; if (*s == '\'') q[i].x += .5f, s++; q[i].y = *s++ - 'a'; }
    if (n + 10 >= max) break;
    if (!op) {
      p[n] = *q, f[n] = fl;
      if (!(fl & U_LIFT)) { int k = (p[n].x == p[n - 1].x) * U_KX | (p[n].y == p[n - 1].y) * U_KY; f[n] |= k, f[n - 1] |= k; }
      n++;
    } else {
      a = p[n - 1], c = q[op == '^']; float k = .58f;
      if (op == '^') b = *q, q[0] = (V){a.x + (b.x - a.x) * .667f, a.y + (b.y - a.y) * .667f}, q[1] = (V){c.x + (b.x - c.x) * .667f, c.y + (b.y - c.y) * .667f};
      else if (op == ')') q[0] = (V){a.x + (c.x - a.x) * k, a.y}, q[1] = (V){c.x, c.y + (a.y - c.y) * k}, f[n - 1] |= U_KY;
      else q[0] = (V){a.x, a.y + (c.y - a.y) * k}, q[1] = (V){c.x + (a.x - c.x) * k, c.y}, f[n - 1] |= U_KX;
      for (int i = 1; i <= 10; i++, n++) {
        float t = i / 10.f, u = 1 - t, w0 = u * u * u, w1 = 3 * u * u * t, w2 = 3 * u * t * t, w3 = t * t * t;
        p[n] = (V){w0 * a.x + w1 * q[0].x + w2 * q[1].x + w3 * c.x, w0 * a.y + w1 * q[0].y + w2 * q[1].y + w3 * c.y}, f[n] = 0;
      }
      f[n - 1] = op == ')' ? U_KX : op == '(' ? U_KY : 0;
    }
    fl = 0;
  }
  return n;
}

static void u_fit(V *p, const u8 *f, int n, int ax, float s, float w, int lower, int snap) {
  float k[16], t[16], lo = 1e9f, hi = -1e9f; int m = 0;
  #define AX(i) ((&p[i].x)[ax])
  FR(i, n) lo = MIN(lo, AX(i)), hi = MAX(hi, AX(i));
  FR(i, n) if (f[i] & (ax ? U_KY : U_KX) || AX(i) == lo || AX(i) == hi) {
    float v = AX(i); int j = m, d = 0; FR(l, m) d |= k[l] == v;
    if (d || m > 15) continue;
    for (; j && k[j - 1] > v; j--) k[j] = k[j - 1];
    k[j] = v, m++;
  }
  FR(i, m) {
    float v = k[i], o = v * s; int c = ax ? (v == 0 || v == -4) ? 1 : v > 13 || (v == 10 && lower) ? 2 : 0 : v == lo ? 1 : v == hi ? 2 : 0;
    t[i] = c == 1 ? (snap ? roundf(o) : o) + w / 2 : c == 2 ? (snap ? roundf(o) : o) - w / 2 : snap ? roundf(o - w / 2) + w / 2 : o;
  }
  FR(i, n) {
    int j = 0; float v = AX(i); while (j < m - 2 && v > k[j + 1]) j++;
    AX(i) = m < 2 ? t[0] : t[j] + (v - k[j]) * (t[j + 1] - t[j]) / (k[j + 1] - k[j]);
  }
}

static void u_stroke(const V *p, int n, float w) {
  V o[2][128]; int cl = n > 3 && hypotf(p[0].x - p[n - 1].x, p[0].y - p[n - 1].y) < .01f; w /= 2; n = MIN(n, 128);
  FR(i, n) {
    V a = p[i ? i - 1 : cl ? n - 2 : 0], b = p[i], c = p[i < n - 1 ? i + 1 : cl ? 1 : n - 1], d = {b.x - a.x, b.y - a.y}, e = {c.x - b.x, c.y - b.y};
    float l = hypotf(d.x, d.y), r = hypotf(e.x, e.y), k;
    if (l < 1e-4f && r < 1e-4f) d = e = (V){0, 1}, l = r = 1;
    if (l < 1e-4f) d = e, l = r;
    if (r < 1e-4f) e = d, r = l;
    d.x /= l, d.y /= l, e.x /= r, e.y /= r; V m = {-(d.y + e.y), d.x + e.x}; k = 2 * w / MAX(.35f, m.x * m.x + m.y * m.y);
    int end = !cl && (i == 0 || i == n - 1);
    FR(z, 2) {
      V q = {b.x + (z ? -k : k) * m.x, b.y + (z ? -k : k) * m.y};
      if (end) { float g = i ? 1 : -1, h = fabsf(d.y) > .5f ? (b.y + (g * d.y > 0 ? w : -w) - q.y) / d.y : (b.x + (g * d.x > 0 ? w : -w) - q.x) / d.x; q.x += d.x * h, q.y += d.y * h; }
      o[z][i] = q;
    }
  }
  if (cl) FR(z, 2) for (int i = 1; i < n; i++) z ? cov_line(o[1][i], o[1][i - 1]) : cov_line(o[0][i - 1], o[0][i]);
  else {
    for (int i = 1; i < n; i++) cov_line(o[0][i - 1], o[0][i]), cov_line(o[1][i], o[1][i - 1]);
    cov_line(o[0][n - 1], o[1][n - 1]), cov_line(o[1][0], o[0][0]);
  }
}
typedef struct { u32 key; int w,h,x,y,adv; u8 *a; } Glyph;
static int u_letter(int c) {
  if (c < 128) return c == '\n' ? ' ' : c;
  if(c>=0xff01 && c<=0xff5e)return c-0xfee0;
  if(c==0x3000 || c==0x2007 || c==0x202f)return 32;
  if (c == 176) return 128;
  if (c >= 192 && c < 256) return c;
  return c == 160 ? ' ' : c == 0x2026 ? 127 : c == 0x2018 || c == 0x2019 ? 39 : c == 0x201c || c == 0x201d ? 34 : c == 0x2013 || c == 0x2014 ? '-' : '?';
}
static int u_load(int ch, V *p, u8 *f, int max, float *l, float *r) {
  static const char base[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
  static const char *const marks[] = {0, "AdCc", "AcCd", "AcCdEc", "Ac^BdDc^FcGd", "AdAd EdEd", "Cb)Ad(Cf)Ed(Cb", "CcBb^EaAc", "AaGc"};
  static const u8 map[32] = {1,2,3,4,5,6,0,7,1,2,3,5,1,2,3,5,0,4,1,2,3,4,5,0,8,1,2,3,5,2,0,0};
  int accent = 0;
  if (ch >= 192 && ch < 256) accent = ch == 255 ? 5 : map[ch & 31], ch = base[ch - 192];
  const char *s = u_font[ch > 32 && ch < 33 + LEN(u_font) ? ch - 33 : '?' - 33]; int n = u_path(s + 2, p, f, max);
  FR(i, n) p[i].y -= 5;
  if (accent && n && n + 64 < max) {
    if (ch == 'i') n = 2;
    float w = 0, h = 0; FR(i, n) w = MAX(w, p[i].x), h = MAX(h, p[i].y);
    int z = u_path(marks[accent], p + n, f + n, max - n); float x = 0;
    FR(i, z) x = MAX(x, p[n+i].x);
    FR(i, z) p[n+i].x += (w - x) / 2, p[n+i].y += accent == 7 ? -5 : accent == 8 ? h * .3f : h + (accent == 6);
    n += z;
  }
  *l = (s[0] - '0') * .2f, *r = (s[1] - '0') * .2f; return n;
}
static int glyph(int ch, V *out, u8 *brk, int max, float *adv) {
  float l, r, x = 0; if (ch <= 32) return *adv = .28f, 0;
  ch = u_letter(ch); if(ch==32)return *adv=.28f,0; int n = u_load(ch, out, brk, max, &l, &r);
  FR(i, n) x = MAX(x, out[i].x);
  u_fit(out, brk, n, 0, 1, 1.7f, 0, 0), u_fit(out, brk, n, 1, 1, 1.7f, ch >= 'a', 0);
  FR(i, n) out[i] = (V){(out[i].x + l) / 20, -out[i].y / 20}, brk[i] &= U_LIFT;
  return *adv = ch >= '0' && ch <= '9' ? .54f : (MAX(x, 1.7f) + l + r) / 20, n;
}
static float ui_y(float y,float em,float top) {
  float cap=roundf(.689f*em),xh=roundf(.527f*em);
  if(y<=0)return y*em;
  if(y<=.527f)return y*xh/.527f;
  if(y>=top)return cap+(y-top)*em;
  return xh+(y-.527f)*(cap-xh)/(top-.527f);
}
static void ui_contour(const TPt *p,int n) {
  int i=0,j=n;
  V a=p[0].flag&1?p[i++].v:p[n-1].flag&1?p[--j].v:f_lv(p[n-1].v,p[0].v,.5f),start=a;
  while(i<j) {
    TPt b=p[i++];
    if(b.flag&1)cov_line(a,b.v),a=b.v;
    else {
      V c=i==j?start:p[i].flag&1?p[i++].v:f_lv(b.v,p[i].v,.5f),u=a;
      int m=1+(int)sqrtf(4*(fabsf(a.x-2*b.v.x+c.x)+fabsf(a.y-2*b.v.y+c.y)));
      for(int k=1;k<=m;k++) {
        float t=(float)k/m;
        V z=f_lv(f_lv(a,b.v,t),f_lv(b.v,c,t),t);
        cov_line(u,z),u=z;
      }
      a=c;
    }
  }
  cov_line(a,start);
}
static void ui_raster(Glyph *o,int ch,float em) {
  if(!ui_face)bundled_faces();
  TFont *f=ui_face;
  if(!f)return;
  int g=t_find(f,ch);
  if(!g)g=t_find(f,'?');
  float ex=em*.97f,metric=t_short(f->hmtx,4*MIN(g,f->nh-1))*ex/f->em;
  o->adv=MAX(1,(int)roundf(metric));
  if(ch==' ')return;
  TBody z={.fuel=256};
  if(!t_points(f,g,&z,0) || z.n<2)return free(z.p);
  float L=1e6f,X=-1e6f,lo=1e6f,hi=-1e6f,sx=(o->adv-metric)*.5f;
  float top=ch>='0' && ch<='9'?.667f:.689f;
  FR(i,z.n) {
    V *v=&z.p[i].v;
    v->x=sx+v->x*ex/f->em;
    v->y=-ui_y(v->y/f->em,em,top);
    L=MIN(L,v->x),X=MAX(X,v->x),lo=MIN(lo,v->y),hi=MAX(hi,v->y);
  }
  if(em<19 && X>L) {
    float l=roundf(L),r=roundf(X);
    if(L>.38f && l==0)l=.55f;
    if(o->adv-X>.38f && r==o->adv)r-=.55f;
    if(r-l<.85f)l=floorf(L),r=l+1;
    float mix=.45f*MIN(1.f,(19-em)/4.f);
    FR(i,z.n) {
      V *v=&z.p[i].v;
      v->x+=mix*(l+(v->x-L)*(r-l)/(X-L)-v->x);
    }
    L=MIN(L,l),X=MAX(X,r);
  }
  o->x=floorf(L),o->y=floorf(lo),o->w=ceilf(X)-o->x,o->h=ceilf(hi)-o->y;
  cov_begin((R){o->x,o->y,o->x+o->w,o->y+o->h});
  if(!cov.w || !cov.h)return free(z.p);
  int j=0;
  FR(i,z.n)if(z.p[i].end)ui_contour(z.p+j,i-j+1),j=i+1;
  free(z.p);
  o->a=malloc(o->w*o->h);
  if(!o->a)return;
  FR(y,o->h) {
    float t=0;
    FR(x,o->w) {
      t+=cov.a[y*(o->w+2)+x];
      o->a[y*o->w+x]=(int)(powf(MIN(1,fabsf(t)),em<17?.82f:.94f)*255+.5f);
    }
  }
}
static Glyph *u_glyph(int ch,float em) {
  static Glyph g[2048];static int used;
  if(ch==127)ch=0x2026;
  if(ch<32 || ch==160 || ch==0x3000)ch=32;
  if(ch>=0xff01 && ch<=0xff5e)ch-=0xfee0;
  u32 key=ch|((u32)roundf(em*4)<<21);
  int h=key*2654435761u>>21;
  if(used>1540) {
    FR(i,LEN(g))free(g[i].a);
    memset(g,0,sizeof g),used=0;
  }
  while(g[h].key && g[h].key!=key)h=(h+1)&2047;
  Glyph *o=g+h;
  if(!o->key)o->key=key,used++,ui_raster(o,ch,roundf(em*4)*.25f);
  return o;
}

#include "cmdicons.h"
#define X(k,c,p) I_##k,
enum { I_UNDO = T_N, I_REDO, I_DESEL, I_FLIP, I_ONION, I_PLAY, I_PAUSE, I_FIRST, I_PREV, I_NEXT, I_LAST, I_LOOP, I_EYE, I_LOCK, I_RASTER, I_VECTOR, I_FOLDER, I_DUP, I_MERGE, I_TRANSFER, I_CLEAR, I_TRASH,
  I_PLUS, I_MINUS, I_SWAP, I_DOWN, I_RIGHT, I_CHECK, I_CLOSE, I_MENU, I_LAYERS, I_PALETTE, I_SLIDERS, I_FILM, I_LIB, I_PROPS, I_FIT, I_KEY, I_BLANK, I_FRAME, I_TWEEN, I_SYM, I_SNAP, I_SAVE, I_EXPORT, I_CROP, I_GRID, I_MASK, I_CUT, I_PASTE, I_IMPORT, I_KBD, U_ART(X) I_N };
#undef X
static const char *const u_icons[] = {
  "*BbCfLoOlFcBb +JmLoOlMjJm CfFc #BbCdDcBb :EgIk", "*GbGiIkMkOiObGb +GhOhOcGcGh #InLnLlIlIn :IgId !FnGn !CoCo !CmCm !BjBj !EkEk", "*GiMo^OpOmJfGi +Bb^DcDf^DiGiJf^IbBb IkLh :JkMn :EfFg", "*Ho^MiMf(Hb)Cf^CiHo :Ef^EiGj !IdKe", "*BbCfFhJoKoOkJfFeBb +FhJoKoOkJfFh #BbCeEdBb :HiKm",
  "*In^DiDf(Ib)Nf^NjIn :Ff^FhHi !BlCl !BiEi !BfDf !DoDo !KmNm !MjOj", "*BgJoOjGbFbBg +FkJoOjKfFk :DgFi IbOb", "*CdEjKmNjJfCd #CdFhGgCd +JmMpPmMjJm IkLh :FiIk #BcBc BlBoDo FoGo FbHb KbLb ObOe OhOg", "BlBoEo HoIo LoOoOl BiBh BeBbEb *GfLkPgKbJbGf +IhLkPgMdIh !DkHk !DjHj", "*BhHnNhHbGbBgBh +CgMgHbGbCg EkEn^FpHnIj #IjIi !NhPd^PaNb^LcNfNh :EfGd",
  "*BmOmOdBdBm :ClCe", "*BbCeJlMiFcBb +IkMo^OpOmLjIk GlMf #BbCdDcBb :EfHi", "*AcJlLjCaAc #AcHjJhCaAc !EoFmHlFkEiDkBlDmEo !MiNfPeNdMbLdJeLfMi !NoNm !MnOn", "Hn)Oj(If)Bj(Hn Ef^AfDi^GjFf^EdIb !GdHc", "BkBnEn HnJn MnOnOk OhOg IcGc DcBcBe BhBi #JjJcLeNbOcMfOfJj",
  "HoHc BiNi FmHoJm FeHcJe DkBiDg LkNiLg", "#CoCcFfHbJcHgMgCo", "*CoCcFfHbJcHgMgCo :DlDf", "*Bh^DiFk^ImOh^JcFf^EeBh EhLh GhGo GeGb !ElIl !EfIf", "*BbEjKmNjKdBb +JnLpPlNjJn BbHh #HhIi :FiIk",
  "CcNn *BdDdDbBbBd *MoOoOmMmMo", "*BmOmOdBdBm :ClNl", "*Hn)Oi(Hc)Bi(Hn :Dj^ElHl", "*HoJkOjKgLbHdDbEgAjFkHo :FiHj", "*CfDiJoMlGfCf +HmJoMlKjHm Bb^EeHc^KaOd",
  "*GkLo^NpNmIiGk +Bf^DlGkIi^HfBf Bb^EeHc^KaOd", "#CnNnNkMmImIcKcFcHcHmDmCkCn", "*ChFkFmKmKkNhNbCbCh +CgNgNbCbCg EoLo :EeEd", "*Cg^BjDiFgFm^GoHmHiHn^IpJnJiJm^KoLmLhLk^MmNkNfLbGbCg", "*Go)Lj(Ge)Bj(Go #KgOcNbJfKg :Dj^DmGm",
  "#Ld^KbHb)Bh(Hn)NhMh(Hm)Ch(Hc^JcKeLd #KjPjNfKj", "*CdCf^CgGgGi^CoHo^NoJiJg^NgNfNdCd +CdNdNbCbCd :GlHm", "*CfDgFgFi^BoHo^MoJiJgMgMdCdCf +CdMdMbCbCd !KlPl !NoNi :FmGn", "*Cc^AeCgJn^LpNn^PlNjGc^EaCc +FhIkLhIeFh :EgGi DeDe LlLl", "*Ko)Ok(Kg)Gk(Ko #BcGiIgCbBc !DnEn !ClDl !MdNd :IlKm",
  "*Dd^BhGk^HnHo^MkMg^NdJb^LeIh^IeGdGbDd !EeFh", "*BiGnGkKk^PkOe^OcIcId^MeLg^LhGhGeBi :EjFk", "*OiJnJkFk^AkBe^BcHcHd^DeEg^EhJhJeOi :LjKk", "BkBnEn LnOnOk OfOcLc EcBcBf !FkKf !FfKk", "*FcFmAcFc JcJmOcJc HaHo",
  "*Fl)Ag(Fb)Kg(Fl Jn)Ei(Jd)Oi(Jn", "*DnNhDbDn :ElEf", "#DcDmGmGcDc #JcJmMmMcJc", "#NcNmFhNc CcCm", "#LcLmDhLc",
  "#DcDmLhDc", "#BcBmJhBc McMm", "CiCk^CmFmMm KoMmKk NhNf^NdKdDd FfDdFb", "*Bi^HpOi^HbBi #Hk)Ji(Hg)Fi(Hk :GjGj", "*CiNiNbCbCi EiEl^EoHo^LoLlLi #HgHd :EhKh",
  "*CoJoNkNbCbCo +JoJkNkJo :DnDd !JhJd !HfLf", "*CoJoNkNbCbCo +JoJkNkJo :DnDd !EdGiKeLi", "*BlBnGnIlOlOcBcBl +BjOjOcBcBj :CiNi", "*BoJoJmDmDfBfBo *FkNkNbFbFk :GjMj", "*CeNeNbCbCe +EkGkGoIoIkLkHgEk",
  "BeOe BbOb +EkGkGoIoIkLkHgEk", "*BmOmOdBdBm !FkKf !FfKk", "*CkNkMbDbCk *BmFmFoKoKmOmBm FiFd IiId KiKd", "HbHn BhNh", "BhNh",
  "ClLlLc FoClFi IfLcOf", "DjHfLj", "FlJhFd", "CgGcNm", "CcMm CmMc",
  "AmOm AhOh AcOc", "*BkHoOkHgBk BgHdOg BdHaOd", "*Ho)Oi^OfKg^HgJd^KbHb)Bh(Ho !EkFkFjEjEk !HmImIlHlHm !LkMkMjLjLk #DgEgEfDfDg", "BmOm BiOi BeOe *DoFoFkDkDo *KkMkMgKgKk *FgHgHcFcFg", "*BnOnOcBcBn EnEc LnLc BjEj LjOj BgEg LgOg :FmKm",
  "*AdAkHoOkOdHaAd AkHgOk HgHa", "*CoNoNbCbCo ElLl EiLi EfIf :DnMn", "BkBnFn KnOnOk OfOcKc FcBcBf !GjJjJgGgGj", "CaCo KaKo #Hj)Fh(Hf)Jh(Hj", "CaCo KaKo Hj)Fh(Hf)Jh(Hj",
  "*CaCoKoKaCa", "AhOh KlOhKd", "HaHb HdHe HgHi HkHl HnHo *FcFmAhFc *JcJmOhJc", "*BnFnFh(Hf)KhKnOnOh(Hb)BhBn +BnFnFkBkBn +KnOnOkKkKn :CjCh", "*BbBoLoNnNbBb !DoDiLiLoDo :CbChMhMbCb DoDiLiLo JiJn CbChMhMb EfKf EdKd",
  "*CoJoNkNjLjLiIiIeLeLbCbCo JoJkNk !FhLhLjPgLdLfFfFh", "EoEeOe BlLlLb !GgJj", "BbBnNnNbBb FnFb JnJb BjNj BfNf", "*AcAnOnOcAc !Hl)Dh(Hd)Lh(Hl",
  "*CoDkKfLgCo *NoMlFfEgNo +Bd^BbDb^GbGd^GgEg^BgBd +Jd^JbLb^ObOd^OgMg^JgJd :DdEd :LdMd",
  "+BcBlDlEmImJlLlLjGjGcBc *EkEmGmGnInImJmJkEk *GbGjLjOhObGb LjLhOh IfMf IdLd",
  "*EjEoKoOkObEbEf KoKkOk !AhHhHkLeHbHdAdAh",
  "*AcAmPmPcAc :CkDk :FkGk :IkJk :LkMk :ChDh :FhGh :IhJh :LhMh :EeKe",
#define X(k,c,p) p,
  U_ART(X)
#undef X
};
_Static_assert(LEN(u_icons) == I_N, "icon count");
typedef struct { int key, n; u8 *a; } IconBm;
static IconBm *u_iconbm(int i, float sc) {
  static IconBm g[512]; static int used; static V p[256]; static u8 f[256]; int key = (i + 1) << 12 | (int)(sc * 64), h = (key * 2654435761u >> 23);
  if (used > 400) { FR(j, LEN(g)) free(g[j].a); memset(g, 0, sizeof g), used = 0; }
  while (g[h].key && g[h].key != key) h = (h + 1) & 511;
  IconBm *o = g + h; if (o->key) return o;
  float w = sc < 1.35f ? 1 : sc < 2 ? roundf(sc * 2) / 2 : roundf(sc); int N = o->n = (int)ceilf(16 * sc), solid = 0; const char *q = u_icons[i];
  o->a=calloc(4,N*N);if(!o->a)return 0;
  o->key=key,used++;
  while (*q) {
    char s[128]; int l = 0; solid = *q == '#' ? 1 : *q == '!' ? 2 : *q == ':' ? 3 : *q == '+' ? 4 : 0; if (solid) q++; while (*q && (!l || *q != ' ')) s[l++] = *q++; s[l] = 0; while (*q == ' ') q++;
    int n = u_path(s, p, f, 256), fill = f[0] & U_FILL || solid;
    FR(j, n) FR(z, 2) { float *v = &p[j].x + z, r = roundf(*v); *v = (fabsf(*v - r) < .01f ? roundf(r * sc) : *v * sc) + w / 2; if (z) *v = N - *v; }
    for (int pass = !fill; pass < 2; pass++) {
      cov_begin((R){0, 0, N, N});
      if (pass) { V d[2] = {p[0], p[0]}; u_stroke(n == 1 ? d : p, MAX(n, 2), w); } else FR(j, n) cov_line(p[j], p[(j + 1) % n]);
      FR(y, N) { float t = 0; FR(x, N) { t += cov.a[y * (N + 2) + x]; u8 *b = o->a + ((solid == 4 ? 2-pass : solid ? solid : pass) * N + y) * N + x; *b = MAX(*b, (int)(MIN(1, fabsf(t)) * 255 + .5f)); } }
    }
  }
  return o;
}

enum { M_HIT, M_ACT, M_HASH, M_DRAW }; enum { E_NONE, E_DOWN, E_MOVE, E_UP, E_RIGHT, E_WHEEL };
enum { W_HOT = 1, W_HELD = 2, W_DOWN = 4, W_DRAG = 8, W_CLICK = 16, W_DBL = 32, W_RIGHT = 64, W_UP = 128 };
enum { U_CANVAS = 1, ON = 1, FLAT = 2, OFF = 4 };
enum { DK_TOOLS, DK_COLOR, DK_OPTIONS, DK_SWATCH, DK_GRAD, DK_BRUSH, DK_TEXTURE, DK_STYLE, DK_LAYERS, DK_NAV, DK_PROPS, DK_SYMBOLS, DK_PALETTE, DK_TIME, DK_N };
enum { Z_CANVAS, Z_BAR, Z_LEFT, Z_MID, Z_DOCK, Z_TIME, Z_STATUS, Z_SHEET, Z_DLG, Z_POP, Z_TIP, Z_DOCS, Z_PANEL, Z_DRAG=Z_PANEL+DK_N, Z_N };
enum { IN_NONE, IN_UI, IN_RAS, IN_VEC, IN_PAN, IN_ZOOM, IN_ROT, IN_SIZE, IN_SYM, IN_WARP, IN_PLANE, IN_LENS, IN_FOCUS };
typedef struct { R r; u32 h; } Prim;
enum { U_ID = 1 << 22 };
static struct {
  Surf s; R clip, dr, dirty[16], cv; int nd, mode, ev, wake, expose, w, h; Frame out;
  float k, ds, em, row, p, x, y, px, py, lx, ly, wdx, wdy; int lw, big, wide, pad, quick, fresh, touch, show;
  int reflow, again, hot, act, last, tap, id, sec, np, own, dbl, cur, grab, btn, moved, mods, space, cmd, held;
  double ms, down, tipms, toastms, sizems, antms, revms, prefms, typems, menums; char tip[128], msg[96], prefix[32];
  int edit, decimal, done, caret, anchor, start, first, cap, form[3], selmode, aspect, constrain, vmod; char buf[128], restore[128]; float old;
  int pop, pm, pid, pn, pc, pres, pmove, pinit, pw, bind, depth, hoverid; R pr; const char *const *pl, *const *groups;
  int dlg, fk, dv[8], dopt, cat, find, jump, folded, dim[2]; float fv[3]; V dpos; R modal; char file[96], search[56]; int ratio;
  float z, rot; V c; int flip, fit, rev, saved;
  int guides[2][16], ng[2], gi, ga, go;
  int tgt, sp, si, sheet, fly, drag, dragto, tf0, cue; u32 seen[4];
  struct { int ver, tile, tw, th, tx, ty, tc, ta, tsnap, bounds, zoomwheel, touch, lefty, tab[3], side, dock, shelf, hide, grid, mode, scale, mat, ruler, notips, input, density, basic; u8 slots[2][13]; u32 fold, pins, preset[20]; float wl, wm, wd, ht, fw, fh, fx, fy, ph; } o;
} ui;
#ifdef __APPLE__
static int u_apple=1;
#else
static int u_apple;
#endif
API(app_apple) void app_apple(int on) { u_apple=on,ui.wake=1; }
API(app_decimal) int app_decimal(void) { return ui.edit && ui.decimal; }
static struct { R start, at; V origin; int sec, id, paint; u32 *img; } u_win;
static struct { Prim *p; int n, cap; } u_z[Z_N]; static unsigned u_sections;
static struct { float off,max; int parent,reveal; } u_sc[36+DK_N];
static int u_scrollid=-1,u_focus;
enum { U_PIXEL=4, U_SIMPLE };
#define BASIC (ui.o.mode==U_SIMPLE && !ui.big)
#define PIXMODE (ui.o.mode == U_PIXEL)
#define DP(v) ((int)roundf((v) * ui.k))
#define HX(c) RGBA((c) >> 16 & 255, (c) >> 8 & 255, (c) & 255, 255)
#define UH(...) u_hash((u32[]){__VA_ARGS__}, sizeof((u32[]){__VA_ARGS__}))
enum { TXT = 0x102941, DIM = 0x3d5c76, PALE = 0x748ca3, LINE = 0x7e9ebd, SOFT = 0xb2cbdf, ACC = 0x056abe, PANEL = 0xf7fbff, BACK = 0xd9eaf9 };
static u32 u_hash(const void *p, int n) { const u8 *b = p; u32 h = 2166136261u; while (n--) h = (h ^ *b++) * 16777619u; return h; }
static inline R u_in(R r, int d) { return (R){r.x0 + d, r.y0 + d, r.x1 - d, r.y1 - d}; }
static inline int u_has(R r, float x, float y) { return x >= r.x0 && x < r.x1 && y >= r.y0 && y < r.y1; }
static inline int u_area(R r) { return empty(r) ? 0 : (r.x1 - r.x0) * (r.y1 - r.y0); }
static const char *u_f(const char *f, ...) { static char b[16][96]; static int i; va_list a; va_start(a, f), vsnprintf(b[i = (i + 1) & 15], 96, f, a), va_end(a); return b[i]; }
static void u_add(R r) {
  r = isect(r, (R){0, 0, ui.w, ui.h}); if (empty(r)) return;
  for (int i = 0; i < ui.nd; i++) { R j = join(r, ui.dirty[i]); if (ui.nd > 15 || u_area(j) <= u_area(r) + u_area(ui.dirty[i]) + 2000 * ui.k) r = j, ui.dirty[i] = ui.dirty[--ui.nd], i = -1; }
  ui.dirty[ui.nd++] = r;
}
static void ui_dirty(void) { ui.wake = ui.expose = 1; }
static int u_show(R r, u32 h) {
  r = isect(r, ui.clip); if (ui.mode < M_HASH || empty(r)) return 0;
  if (ui.mode == M_DRAW) return (!u_win.paint || u_win.paint < 0 || ui.sec == u_win.paint) && !empty(isect(r, ui.s.clip));
  if (u_z[ui.sec].n == ui.np) { if (ui.np == u_z[ui.sec].cap) u_z[ui.sec].p = realloc(u_z[ui.sec].p, sizeof(Prim) * (u_z[ui.sec].cap = ui.np * 2 + 64)); u_z[ui.sec].p[u_z[ui.sec].n++] = (Prim){0}; }
  Prim *p = u_z[ui.sec].p + ui.np++;
  if (p->h != h || memcmp(&p->r, &r, sizeof r)) u_add(p->r), u_add(r), *p = (Prim){r, h};
  return 0;
}
static R u_scissor(R r) { R o = ui.clip; ui.clip = r; if (ui.mode == M_DRAW) ui.s.clip = isect(ui.dr, r); return o; }
static void u_sec(int z) {
  if (ui.mode==M_HASH) u_scrollid=-1;
  if (ui.mode == M_HASH && ui.sec >= 0) { for (int i = ui.np; i < u_z[ui.sec].n; i++) u_add(u_z[ui.sec].p[i].r); u_z[ui.sec].n = ui.np; }
  if (ui.mode == M_HASH && z == Z_N && !ui.quick) FR(i, Z_N) if (!(u_sections >> i & 1)) { FR(j, u_z[i].n) u_add(u_z[i].p[j].r); u_z[i].n = 0; }
  u_sections |= 1u << z, ui.sec = z, ui.id = z * U_ID, ui.np = 0, u_scissor((R){0, 0, ui.w, ui.h});
}
static R u_cut(R *r, int side, float v) {
  R o = *r; int d = DP(v);
  if (side == 'l') o.x1 = r->x0 = MIN(r->x0 + d, r->x1); else if (side == 'r') o.x0 = r->x1 = MAX(r->x1 - d, r->x0);
  else if (side == 't') o.y1 = r->y0 = r->y0 + d; else o.y0 = r->y1 = MAX(r->y1 - d, r->y0);
  return o;
}
static R u_col(R r, int i, int n, float gap) { int g = DP(gap), w = r.x1 - r.x0 + g; return (R){r.x0 + w * i / n, r.y0, r.x0 + w * (i + 1) / n - g, r.y1}; }
static R u_mid(R r, float w, float h) { int a = DP(w), b = DP(h); r.x0 += (r.x1 - r.x0 - a) / 2, r.y0 += (r.y1 - r.y0 - b) / 2; return (R){r.x0, r.y0, r.x0 + a, r.y0 + b}; }

static void u_fill(R r, float rad, u32 c0, u32 c1) {
  R c = isect(r, ui.s.clip); float h = r.y1 - r.y0, w = r.x1 - r.x0; rad = MIN(rad, MIN(w, h) / 2);
  for (int y = c.y0; y < c.y1; y++) {
    u32 col = premul(mix(c0, c1, (int)((y - r.y0 + .5f) / h * 255))), *d = ui.s.p + (size_t)y * ui.w; float e = MIN(y + .5f - r.y0, r.y1 - y - .5f), in = 0;
    if (e < rad) in = rad - sqrtf(rad * rad - (rad - e) * (rad - e));
    int a = (int)ceilf(in), x0 = MAX(c.x0, r.x0 + a), x1 = MIN(c.x1, r.x1 - a);
    if (a) FR(i, 2) { int x = i ? r.x1 - a : r.x0 + a - 1; if (x >= c.x0 && x < c.x1) d[x] = over(d[x], scale8(col, (int)((a - in) * 255))); }
    if (col >> 24 == 255) for (int x = x0; x < x1; x++) d[x] = col; else for (int x = x0; x < x1; x++) d[x] = over(d[x], col);
  }
}
static void u_box(R r, float rad, u32 c0, u32 c1, u32 line) {
  if (ui.mode < M_HASH) return;
  rad *= ui.k; if (!u_show(r, UH(c0, c1, line, (u32)rad))) return;
  if (line && c0 >> 24 < 255) FR(i, 4) { R e = r; if (i & 1) *(i > 1 ? &e.y0 : &e.x0) = (i > 1 ? r.y1 : r.x1) - ui.lw; else *(i > 1 ? &e.y1 : &e.x1) = (i > 1 ? r.y0 : r.x0) + ui.lw; u_fill(e, 0, line, line); }
  else if (line) u_fill(r, rad, line, line);
  if (line) r = u_in(r, ui.lw), rad = MAX(0, rad - ui.lw);
  u_fill(r, rad, c0, c1);
}
static Glyph *u_next(const char **s, float em) { int c = (u8)**s < 128 ? *(*s)++ : (int)utf_read(s); return u_glyph(c, em); }
static int u_tw(const char *s, float em) { int w = 0; while (*s) w += u_next(&s, em)->adv; return w; }
static void u_textx(R r, const char *s, int al, u32 c, float em) {
  if (ui.mode < M_HASH || !u_show(r, u_hash(s, (int)strlen(s)) ^ UH(al, c, (u32)(em * 4)))) return;
  int w = u_tw(s, em), x, room = r.x1 - r.x0, y = (r.y0 + r.y1 + (int)roundf(em * .7f)) / 2, cut = w > room;
  x = cut || !al ? r.x0 : al == 1 ? r.x0 + (room - w) / 2 : r.x1 - w; c = premul(c); R k = isect(r, ui.s.clip); int dots = u_glyph(127, em)->adv;
  for (int last = 0; *s && !last;) {
    Glyph *g = u_next(&s, em); if (cut && x + g->adv > r.x1 - dots) g = u_glyph(127, em), last = 1;
    FR(j, g->a ? g->h : 0) { int v = y + g->y + j; if (v >= k.y0 && v < k.y1) FR(i, g->w) { int t = g->a[j * g->w + i], u = x + g->x + i; if (t && u >= k.x0 && u < k.x1) ui.s.p[v * ui.w + u] = over(ui.s.p[v * ui.w + u], scale8(c, t)); } }
    x += g->adv;
  }
}
static void u_text(R r, const char *s, int al, u32 c) { u_textx(r, s, al, HX(c), ui.em); }
static void u_mark(R r, int i, u32 line, u32 fill, u32 accent) {
  int deck=(ui.sec==Z_MID || ui.sec==Z_PANEL+DK_TOOLS) && i<T_N && r.y1-r.y0>=DP(24) && r.x1-r.x0>=DP(22);
  float sc = roundf((i == I_CHECK && r.x1 - r.x0 <= DP(14) ? 12 : ui.big ? 22 : deck ? 20 : 16) * ui.k) / 16; int n = (int)(16 * sc), x = r.x0 + (r.x1 - r.x0 - n) / 2, y = r.y0 + (r.y1 - r.y0 - n) / 2; R b = {x, y, x + n, y + n};
  if (!u_show(b, UH(i, line, fill, accent))) return;
  IconBm *g=u_iconbm(i,sc);if(!g)return; b = isect(b, ui.s.clip);
  int a = n * n;
  for (int v = b.y0; v < b.y1; v++) {
    int level = (v-y)*256/n, light = level<115 ? 166-level/2 : 82-level/3;
    u32 body = accent ? mix(fill, ~0u, MAX(0,light)) : fill, spot = accent ? mix(accent,~0u,MAX(0,light/3)) : fill;
    for (int u = b.x0; u < b.x1; u++) {
      const u8 *m = g->a + (v - y) * n + u - x; u32 *d = ui.s.p + v * ui.w + u;
      if (*m) {
        u32 c = i==T_GRAD ? mix(~0u,accent,(u-x)*255/n) : body;
        *d = over(*d, scale8(c, *m));
      }
      if (m[2*a]) *d = over(*d, scale8(spot, m[2*a]));
      if (m[3*a]) *d = over(*d, scale8(~0u, m[3*a]));
      if (m[a]) *d = over(*d, scale8(line, m[a]));
    }
  }
}
static void u_iconx(R r, int i, u32 line, u32 fill) { u_mark(r, i, line, fill, 0); }
static void u_icon(R r, int i, int off) {
  static const struct { u32 body, line, accent; } c[I_N] = {
    [T_PENCIL] = {0xffc12b, 0x79522c, 0xf2726f}, [T_AIR] = {0x3989dc, 0x30567d, 0x1c8ae3}, [T_BRUSH] = {0xd79139, 0x683e26, 0x1b74c1},
    [T_WATER] = {0x049bea, 0x146aaf}, [T_MARKER] = {0xff9d28, 0x784524, 0xe55838}, [T_BLUR] = {0x897cdc, 0x6856aa}, [T_ERASER] = {0xef7b96, 0x744460, 0x59a7ea},
    [T_BUCKET] = {0x96b1c4, 0x495a6d, 0x138ede}, [T_PICK] = {0x77caea, 0x234569, 0x2a70b3}, [T_GRAD] = {0x6eb8ef, 0x285688, 0x1981d8},
    [T_WAND] = {0xffffff, 0x11192a, 0xffab00}, [T_SELPEN] = {0x1896ea,0x073365,0x99b9d5}, [T_SELERASE] = {0xfca5ae,0x75384d,0xe83443},
    [T_STAMP] = {0xe59148, 0x774422, 0x495e72}, [T_CLONE] = {0x7ac4f8,0x1d5174,0xcc5529}, [T_HEAL] = {0xf6cc86,0x805430,0xfaf0cf},
    [T_DODGE] = {0xffc640,0x82521a,0xed9b23}, [T_BURN] = {0xf36b22,0x95260c,0xffcf42}, [T_ROTATE] = {0x79c8ef,0x0762b8,0x3b8cbd},
    [T_LASSO] = {0xe3c89c,0x603a23,0x8c552c}, [T_RECTSEL] = {0xdcf5ff,0x164879}, [T_WIDTH] = {0x349ae2,0x25455d,0xffffff},
    [T_MOVE] = {0x7cb8ea,0x154f84}, [T_ZOOM] = {0x5ec9fa,0x164376}, [T_TEXT] = {0x155eac,0x1b4279},
    [I_DESEL] = {0x80c0ef,0x254763,0xc43816}, [T_STAR] = {0xf9b43c, 0x8c6329}, [T_HAND] = {0xffffff, 0x384658}, [T_ARROW] = {0, 0x152337}, [T_SUBSEL] = {0xfdfdfd, 0x263950},
    [T_PEN] = {0xb7cedc, 0x314c68, 0x2682ce}, [T_VPENCIL] = {0xfcbf2b, 0x855823}, [T_VBRUSH] = {0xc67931, 0x724427},
    [T_INK] = {0x377cbf, 0x234a75}, [I_FOLDER] = {0xffbb31, 0x9c6c19, 0xfcde72}, [I_SAVE] = {0x447fc8, 0x204572, 0xc3d8e8},
    [I_EXPORT] = {0xe2f1fd, 0x24527a, 0x4c9a10}, [I_PLAY] = {0x4bcf13,0x297a1f}, [I_ONION] = {0x82cecb, 0x2f7e8a}, [I_LOCK] = {0xfaae22, 0x826026},
    [I_RASTER] = {0xe8f6ff,0x335a7a,0x277e19}, [I_VECTOR] = {0xe8f6ff,0x335a7a,0x1367b2}, [I_DUP] = {0x8acaf6,0x25547e},
    [I_MERGE] = {0xb8def9,0x25547e,0x73b8ed}, [I_TRANSFER] = {0xb8def9,0x25547e,0x73b8ed}, [I_SNAP] = {0xfa6f56,0x903120,0xc3d2da},
    [I_TRASH] = {0xd8e1ed, 0x405674}, [I_CLEAR] = {0xf5f9fe, 0x506378,0xc02510}, [I_PALETTE] = {0xffcd67, 0x764720, 0x138ede},
    [I_CUT]={0xa8bece,0x30475d,0x117dcc}, [I_PASTE]={0xe6f3fe,0x465360,0xedac35}, [I_IMPORT]={0xe2f1fd,0x24527a,0x4c9a10}, [I_KBD]={0x4177a1,0x21445d},
    [I_MASK] = {0x334e6b, 0x182d42, 0xffffff}, [I_UNDO] = {0x78bfee, 0x17578c}, [I_REDO] = {0x78bfee, 0x17578c}, [I_LIB] = {0x56c2d1, 0x33676d},
#define X(k,c,p) [I_##k]={c},
    U_ART(X)
#undef X
  };
  if(off)u_mark(r,i,HX(0x91a5ba),HX(0xd8e3ed),HX(0x9bacc1));
  else u_mark(r, i, HX(c[i].line ? c[i].line : 0x264764), HX(c[i].body ? c[i].body : 0x80beee), HX(c[i].accent ? c[i].accent : 0x296ea9));
}
static void u_coat(R r, u32 a, u32 b, u32 c, u32 d) {
  int y = r.y0+(r.y1-r.y0)*9/20;
  u_fill((R){r.x0,r.y0,r.x1,y},0,HX(a),HX(b)), u_fill((R){r.x0,y,r.x1,r.y1},0,HX(c),HX(d));
}
static void u_lustre(R r,u32 light,u32 shade,u32 rim) {
  int h=r.y1-r.y0;
  if(h<1)return;
  int a=r.y0+MAX(1,h*3/8),b=r.y0+h*3/4;
  u_fill((R){r.x0,r.y0,r.x1,a},0,HX(light),HX(shade));
  u_fill((R){r.x0,a,r.x1,b},0,HX(shade),HX(rim));
  u_fill((R){r.x0,b,r.x1,r.y1},0,HX(rim),mix(HX(rim),~0u,80));
}
static void u_skin(R r, int i) {
  static const u32 t[][6] = {
    {0x97afc5,0x6384a1,0xffffff,0xf2f8fd,0xdce8f3,0xeaf3fa},
    {0x34a8e1,0x2071ac,0xf5feff,0xd6f3ff,0x9edcff,0xc8f5ff},
    {0x1e5c89,0x568eb7,0xa5cfe8,0xcde9f8,0x78bee9,0xb8e8fa},
    {0x3a93cc,0x2269a1,0xe8f8ff,0xbfe6ff,0x85c7f6,0xb5ecff},
    {0xb2c6d8,0x9bb3ca,0xf0f6fb,0xecf3f8,0xe0ebf6,0xe6eef6},
    {0x739cbf,0x5184b2,0xffffff,0xf9fdff,0xebf7ff,0xf8fcff},
    {0x97b5ce,0x7293af,0xf1f9ff,0xe5f1fc,0xd1e3f5,0xd9ebfa},
    {0x96483c,0x83200e,0xfed7ce,0xf39b8c,0xcc472e,0xe87947},
    {0x9b2816,0x791308,0xffcbbd,0xff8770,0xdb3309,0xffac45}
  };
  if (!u_show(r,0x76f30500u+i)) return;
  const u32 *c=t[i]; float q=3*ui.k; int d=ui.lw;
  u_fill(r,q,HX(c[0]),HX(c[1])), r=u_in(r,d);
  u_fill(r,q-d,HX(i==2 ? 0x5894ba : i>=7 ? 0xffeee3 : 0xffffff),HX(i==2 ? 0x97e3fe : i>=7 ? 0xffbad0 : 0xf2faff));
  r=u_in(r,d);
  if(!empty(r)) {
    if(i==5 || i==6)u_lustre(r,c[2],c[3],c[4]);
    else u_coat(r,c[2],c[3],c[4],c[5]);
  }
}
static void u_line(V a, V b, float w, u32 c0, u32 c1, int dash, float phase) {
  if (ui.mode < M_HASH) return;
  R r = {(int)floorf(MIN(a.x, b.x) - w), (int)floorf(MIN(a.y, b.y) - w), (int)ceilf(MAX(a.x, b.x) + w) + 1, (int)ceilf(MAX(a.y, b.y) + w) + 1}; if (empty(isect(r, ui.clip))) return;
  V d = {b.x - a.x, b.y - a.y}; float l = hypotf(d.x, d.y); int hx = fabsf(d.x) > fabsf(d.y);
  if (MIN(r.x1 - r.x0, r.y1 - r.y0) > DP(80)) { V m = {(a.x + b.x) / 2, (a.y + b.y) / 2}; u_line(a, m, w, c0, c1, dash, phase), u_line(m, b, w, c0, c1, dash, phase+(dash?l*.5f:0)); return; }
  if (!u_show(r, u_hash((float[]){a.x, a.y, b.x, b.y, w, phase}, 24) ^ UH(c0, c1, dash)) || l < .01f) return;
  R k = isect(r, ui.s.clip); float g = fabsf(hx ? d.x : d.y) / l, e = .5f + w / 2; d.x /= l, d.y /= l; c0 = premul(c0), c1 = premul(c1);
  for (int i = hx ? k.x0 : k.y0; i < (hx ? k.x1 : k.y1); i++) {
    float t = hx ? (i + .5f - a.x) / d.x : (i + .5f - a.y) / d.y; if (t < -.5f || t > l + .5f) continue;
    float m = hx ? a.y + t * d.y : a.x + t * d.x; int lo = (int)floorf(m - e / g), hi = (int)ceilf(m + e / g);
    for (int j = MAX(lo, hx ? k.y0 : k.x0); j < MIN(hi, hx ? k.y1 : k.x1); j++) {
      float v = e - fabsf(j + .5f - m) * g; int x = hx ? i : j, y = hx ? j : i; if (v <= 0) continue;
      u32 *o = ui.s.p + (size_t)y * ui.w + x; *o = over(*o, scale8(dash && (int)(t + phase) / dash & 1 ? c1 : c0, (int)(MIN(1, v) * 255)));
    }
  }
}
static void u_oval(V c, float rx, float ry, float turn, float w, u32 col, u32 in) {
  if (ui.mode < M_HASH) return;
  float m = MAX(rx, ry) + w, cs = cosf(turn * 6.2831853f), sn = sinf(turn * 6.2831853f);
  if (rx == ry) cs = 1, sn = 0;
  R b = {(int)(c.x - m) - 1, (int)(c.y - m) - 1, (int)(c.x + m) + 2, (int)(c.y + m) + 2}; rx = MAX(rx, .5f), ry = MAX(ry, .5f);
  u32 key = u_hash((float[]){c.x, c.y, rx, ry, rx == ry ? 0 : turn, w}, 24) ^ UH(col, in);
  float e = (w / 2 + 1) / MIN(rx, ry), lo = e < 1 ? (1 - e) * (1 - e) : 0, hi = (1 + e) * (1 + e);
  int arc = !in && m > 86;
  if (arc && ui.mode == M_HASH) {
    float a = 1, k = 0, x = c.x + rx * cs, y = c.y + rx * sn, d = 1 + m * (e + .0343f);
    FR(i, 12) {
      float t = a * .8660254f - k * .5f; k = a * .5f + k * .8660254f, a = t;
      float u = c.x + rx * cs * a - ry * sn * k, v = c.y + rx * sn * a + ry * cs * k;
      u_show((R){(int)floorf(MIN(x,u) - d), (int)floorf(MIN(y,v) - d), (int)ceilf(MAX(x,u) + d), (int)ceilf(MAX(y,v) + d)}, key);
      x = u, y = v;
    }
    return;
  }
  if (!u_show(b,key)) return;
  b = isect(b, ui.s.clip), col = premul(col), in = premul(in);
  float rr = cs * cs * ry * ry + sn * sn * rx * rx, tilt = cs * sn * (rx * rx - ry * ry) / rr, span = rx * ry / rr;
  for (int y = b.y0; y < b.y1; y++) {
    u32 *o = ui.s.p + (size_t)y * ui.w; float dy = y + .5f - c.y;
    int i = b.x0, end = b.x1, hole = end, skip = end;
    if (arc) {
      float mid = c.x + tilt * dy, out = rr * hi - dy * dy; if (out < 0) continue;
      float a = span * sqrtf(out) + 2, z = span * sqrtf(MAX(0,rr * lo - dy * dy)) - 2;
      i = MAX(i,(int)(mid - a)), end = MIN(end,(int)(mid + a));
      if (z > 3) hole = (int)(mid - z), skip = (int)(mid + z);
    }
    for (int x = i; x < end; x++) {
      if (x >= hole && x < skip) { x = skip; if (x >= end) break; }
      float dx = x + .5f - c.x, p = (dx * cs + dy * sn) / rx, q = (dy * cs - dx * sn) / ry;
      float s = p * p + q * q; if (s > hi) continue;
      if (s < lo) { if (in) o[x] = over(o[x], in); continue; }
      float t = sqrtf(s), d = s > 1e-6f ? (t - 1) * t / sqrtf(p * p / (rx * rx) + q * q / (ry * ry)) : -MIN(rx, ry), z = u_clamp(w / 2 + .5f - fabsf(d));
      if (in) o[x] = over(o[x], scale8(in, (int)(u_clamp(.5f - d) * 255)));
      if (z > 0 && w > 0) o[x] = over(o[x], scale8(col, (int)(z * 255)));
    }
  }
}
static void u_ring(V c, float r, float w, u32 col, u32 in) { u_oval(c, r, r, 0, w, col, in); }
static void u_ramp(R r, const u32 *c, int n) {
  if (!u_show(r, u_hash(c, n * 4))) return;
  R k = isect(r, ui.s.clip);
  for (int x = k.x0; x < k.x1; x++) {
    float t = (x + .5f - r.x0) / (r.x1 - r.x0) * (n - 1); int i = MIN((int)t, n - 2), q = MAX(1, DP(4)); u32 v = premul(mix(c[i], c[i + 1], (int)((t - i) * 255)));
    for (int y = k.y0; y < k.y1; y++) ui.s.p[y * ui.w + x] = v >> 24 == 255 ? v : over(((x - r.x0) / q + (y - r.y0) / q) & 1 ? HX(0xffffff) : HX(0xcfd6de), v);
  }
}
static void u_chip(R r, u32 c, int on) { u_box(r, 1, HX(on ? ACC : 0x7f93aa), HX(on ? ACC : 0x7f93aa), 0), r = u_in(r, ui.lw * (on ? 2 : 1)), u_box(r, 0, ~0u, ~0u, 0), u_ramp(u_in(r, ui.lw), (u32[]){c, c}, 2); }
static void u_sunk(R r, float rad) {
  if (!u_show(r,0xfa117650u+(int)(rad*16))) return;
  u_fill(r,rad*ui.k,HX(0x7794ad),HX(0x9eb9d1)), r=u_in(r,ui.lw);
  u_fill(r,0,~0u,~0u), r.y1=MIN(r.y1,r.y0+DP(3)), u_fill(r,0,HX(0xdde9f3),~0u);
}
static void u_shadow(R r) {
  if (!u_show(u_in(r,-DP(6)),0x3adf153fu)) return;
  R safe=u_in(r,DP(5)), old=ui.s.clip;
  FR(k,4) {
    R c=old;
    if (k<2) { if (k) c.y0=MAX(c.y0,safe.y1); else c.y1=MIN(c.y1,safe.y0); }
    else {
      c.y0=MAX(c.y0,safe.y0), c.y1=MIN(c.y1,safe.y1);
      if (k&1) c.x0=MAX(c.x0,safe.x1); else c.x1=MIN(c.x1,safe.x0);
    }
    if (empty(c)) continue;
    ui.s.clip=c;
    for (int i=6;i>0;i--) {
      R b=u_in(r,-DP(i)); b.y0+=DP(4);
      u32 a=RGBA(12,41,74,4+(7-i)*(7-i));
      u_fill(b,(4+i)*ui.k,a,a);
    }
  }
  ui.s.clip=old;
}
static void u_frame(R r) {
  if (u_win.paint != ui.sec) u_shadow(r);
  if (!u_show(r,0xac1ff517u)) return;
  u_fill(r,6*ui.k,HX(0x47769b),HX(0x2b4b66)), r=u_in(r,ui.lw);
  u_fill(r,5*ui.k,HX(0xf8ffff),HX(0xbae6fb)), r=u_in(r,ui.lw);
  u_fill(r,4*ui.k,HX(0xc2e8ff),HX(0x70b8e8));
  R h=r; h.x0+=ui.lw, h.x1-=ui.lw, h.y1=MIN(h.y1,h.y0+DP(ui.big ? 42:30));
  u_lustre(h,0xf1fbff,0xcfeaff,0xa4d4f8);
}
static int u_wid(R r) {
  int id = ++ui.id, f = 0; r = isect(r, ui.clip);
  if (ui.mode == M_HIT) { if (u_has(r, ui.x, ui.y)) ui.hot = id; return 0; }
  if (ui.hot == id && (ui.sec == Z_POP || !ui.act || ui.act == id)) f |= W_HOT;
  if (ui.act == id && ui.grab == IN_UI) f |= W_HELD;
  if (ui.mode != M_ACT) return f;
  if (ui.hot == id) {
    if (ui.ev == E_DOWN) ui.act = id, ui.own = 0, f |= W_DOWN | W_HELD | (ui.dbl ? W_DBL : 0);
    if (ui.ev == E_RIGHT) f |= W_RIGHT;
    if (ui.ev == E_UP) f |= W_UP | (ui.act == id ? W_CLICK : 0);
  }
  if (ui.act == id && ui.ev == E_MOVE) f |= W_DRAG;
  return f;
}
static int u_tip(int f, const char *t) { if (f & W_HOT && ui.mode == M_HASH) snprintf(ui.tip, sizeof ui.tip, "%s", t); return f; }
static int u_btn(R r, int icon, const char *t, int st) {
  int f = st & OFF ? 0 : u_wid(r), s = st & OFF ? 4 : f & W_HELD && f & W_HOT ? 2 : f & W_HOT ? 1 : st & ON ? 3 : 0; if (st & OFF) ui.id++;
  if (!(st & FLAT) || (s && s != 4)) u_skin(r, s);
  if (icon >= 0) { R i = t ? u_cut(&r, 'l', ui.big ? 36 : 24) : r; u_icon(i, icon, st & OFF); }
  if (t) u_tip(f,t),u_text(icon >= 0 ? r : u_in(r, ui.lw), t, icon < 0, st & OFF ? PALE : TXT);
  return f;
}
static int u_check(R r, const char *t, int on) {
  R b = u_mid(u_cut(&r, 'l', 14), 13, 13); int f = u_wid((R){b.x0, r.y0, r.x1, r.y1}); u_cut(&r, 'l', 4);
  u_box(b,1,HX(f & W_HOT ? 0xc3ebff : 0xe0eaf2),~0u,HX(f & W_HOT || on ? 0x246da0 : 0x647e98));
  u_box(u_in(b,2*ui.lw),0,HX(f & W_HOT ? 0xb9e8ff : on ? 0xdff1ff : 0xf3f8fc),~0u,0);
  if (on) u_iconx(b,I_CHECK,HX(0x063e6d),0);
  u_tip(f,t);
  return u_text(r, t, 0, TXT), f & W_CLICK;
}
static void u_copy(char *out, int cap, const char *s) {
  int n = (int)strlen(s);
  if (n >= cap) { n = cap - 1; while (n && (s[n] & 192) == 128) n--; }
  memmove(out, s, n), out[n] = 0;
}
static void u_editstart(int id, const char *s) { u_focus=id, ui.cap = sizeof ui.buf, u_copy(ui.buf, ui.cap, s), strcpy(ui.restore, ui.buf), ui.edit = id, ui.caret = (int)strlen(ui.buf), ui.first=1,ui.decimal=ui.anchor=ui.start=ui.done=0; }
static int u_insertion(int x) {
  const char *t=ui.buf;
  while (*t) {
    const char *at=t;
    int advance=u_next(&t,ui.em)->adv;
    if (x<advance/2) return (int)(at-ui.buf);
    x-=advance;
  }
  return (int)(t-ui.buf);
}
static int u_edit(R r, int id, char *out, int cap) {
  if (ui.edit != id) return 0;
  if (ui.mode==M_HASH && id==u_focus) {
    if (u_scrollid>=0) u_sc[u_scrollid].reveal=r.y1>ui.clip.y1?r.y1-ui.clip.y1:MIN(0,r.y0-ui.clip.y0);
    u_focus=0;
  }
  ui.cap = MIN(cap, (int)sizeof ui.buf);
  if (ui.mode == M_ACT && ui.done) return ui.edit = ui.done = 0, u_copy(out, cap, ui.buf), 2;
  u_box(r, 1, ~0u, ~0u, HX(ACC)), r = u_in(r, ui.lw), r.x0 += DP(3), r.x1 -= DP(3);
  R old = u_scissor(isect(ui.clip, r)); char b[128]; snprintf(b, ui.caret + 1, "%s", ui.buf);
  int x = u_tw(b, ui.em), w = u_tw(ui.buf, ui.em); r.x0 = MIN(r.x0, r.x1 - x - ui.lw), x += r.x0, r.x1 = MAX(r.x1, r.x0 + w);
  if (ui.mode==M_ACT && ui.act==id) {
    if (ui.ev==E_DOWN) {
      ui.start=u_insertion((int)ui.x-r.x0);
      if (ui.dbl) ui.anchor=0,ui.caret=(int)strlen(ui.buf);
      else if (ui.tap==id) { if (!(ui.mods&MOD_SHIFT)) ui.anchor=ui.start; ui.caret=ui.start; }
    }
    if (ui.ev==E_MOVE && (ui.own || fabsf(ui.px-ui.x)>DP(3))) {
      if (!ui.own && !(ui.mods&MOD_SHIFT)) ui.anchor=ui.start;
      ui.own=1,ui.caret=u_insertion((int)ui.x-r.x0);
    }
  }
  if (ui.anchor!=ui.caret) {
    snprintf(b,ui.anchor+1,"%s",ui.buf);
    int a=r.x0+u_tw(b,ui.em);
    u_box((R){MIN(x,a),r.y0+ui.lw,MAX(x,a),r.y1-ui.lw},0,HX(0xb5d9f7),HX(0xb5d9f7),0);
  }
  return u_text(r, ui.buf, 0, TXT), u_box((R){x, r.y0 + DP(2), x + ui.lw, r.y1 - DP(2)}, 0, HX(TXT), HX(TXT), 0), u_scissor(old), 1;
}
static int u_number(R r, const char *label, int *v, int hi, const char *unit) {
  char b[32]; int w = ui.big ? 38 : 22, f, n = *v;
  u_text(u_cut(&r, 'l', 62), label, 0, TXT);
  if (u_btn(u_cut(&r, 'r', w), I_PLUS, 0, *v >= hi ? OFF : 0) & W_CLICK) n += ui.mods & MOD_SHIFT ? 10 : 1;
  if (u_btn(u_cut(&r, 'r', w), I_MINUS, 0, *v <= 1 ? OFF : 0) & W_CLICK) n -= ui.mods & MOD_SHIFT ? 10 : 1;
  u_cut(&r, 'r', 3), f = u_wid(r), u_sunk(r, 1);
  if (f & W_DOWN && ui.edit != ui.id) u_editstart(ui.id, u_f("%d", *v)),ui.decimal=1;
  int e = u_edit(r, ui.id, b, sizeof b);
  if (e == 2) {
    long x = *b && !b[strspn(b, "0123456789")] ? strtol(b, 0, 10) : 0;
    if (x <= 0 || x > hi) toast(u_f("%s must be 1 to %d %s", label, hi, unit));
    if (x) n = (int)MIN(x, hi);
  }
  else if (!e) r.x1 -= DP(6), u_text(r, u_f("%d %s", *v, unit), 2, TXT);
  return n = CL(n, 1, hi), n != *v ? (*v = n, 1) : 0;
}

static int u_slide(R r, const char *t, float *v, float lo, float hi, const char *fmt, float pw) {
  if (t) u_text(u_cut(&r, 'l', ui.big ? 96 : 70), t, 0, TXT);
  R hit=r;
  int inset=ui.big?CL((r.y1-r.y0-DP(26))/2,0,DP(6)):DP(1);
  r.y0+=inset,r.y1-=inset;
  int f = hi > lo ? u_wid(ui.big?hit:r) : (ui.id++, 0), id = ui.id, e, ch = 0; char b[32]; float n = *v;
  if (f & W_HOT) u_tip(f, "Drag to adjust, double-click or right-click to type");
  if ((e = u_edit(r, id, b, 32))) { if (e == 1) return 0; char *end; float x = strtof(b,&end);
    if (b==end || *end || !isfinite(x)) toast("Enter a valid number"); else n=x,ch=W_DOWN; }
  if (f & (W_DBL | W_RIGHT)) { if (f & W_DBL) n = ui.old, ch = W_DRAG; u_editstart(id, u_f("%g", n)),ui.decimal=lo>=0; }
  else if (f & (W_DOWN | W_DRAG)) { if (f & W_DOWN) ui.old = n; ui.own = 1, ch = f & (W_DOWN | W_DRAG), n = lo + (hi - lo) * powf(u_clamp((ui.x - r.x0) / MAX(1, r.x1 - r.x0 - 1)), pw); }
  if (ch) { n = CL(n, lo, hi); if (strstr(fmt, ".0f")) n = roundf(n); if (n == *v) ch &= W_DOWN; *v = n; }
  const char *value=u_f(fmt,*v);
  u_sunk(r, 1); R in = u_in(r, ui.lw), q = in; q.x1 = q.x0 + (int)roundf((in.x1 - in.x0) * powf(u_clamp((*v - lo) / MAX(.0001f, hi - lo)), 1 / pw));
  if (!empty(q) && u_show(q,UH(0x9520b334,f))) {
    int on=f&(W_HOT|W_HELD);
    u_coat(q,on?0xf4fdff:0xe8f6ff,on?0xb6eaff:0xc5e4fa,on?0x76ccfa:0x93c7f0,on?0xb4efff:0xc4e6ff);
    R a=q;a.x0=a.x1-ui.lw;
    if(a.x1>in.x1-DP(7)-u_tw(value,ui.em))
      a.x0=MAX(q.x0,a.x0-DP(1)),a.y0=MAX(q.y0,a.y1-DP(3));
    if(q.x1<in.x1)u_fill(a,0,HX(on?0x2685c6:0x568ebc),HX(0x396f9f));
  }
  return in.x1 -= DP(4), u_text(in,value,2,TXT), ch;
}
static int u_slidei(R r, const char *t, int *v, int lo, int hi, const char *fmt) { float x = *v; int f = u_slide(r, t, &x, lo, hi, fmt, 1); if (f) *v = (int)x; return f; }
static struct { int id[64],n; void (*draw)(R,int); } u_pic;
#define PICS(...) do { int p_[]={__VA_ARGS__}; memcpy(u_pic.id,p_,sizeof p_),u_pic.n=LEN(p_); } while(0)
#define PICKS(l,...) do { if(ui.pop==2&&ui.pl==(l))PICS(__VA_ARGS__); } while(0)
static void u_tipart(R,int);
static void u_popup(int id, R at, const char *const *l, int n, int cur) { u_pic.n=0,u_pic.draw=0,ui.pop = 2, ui.pinit = 1, ui.pid = id, ui.groups = 0, ui.pl = l, ui.pn = n, ui.pc = cur, ui.pr = at; }
static int u_picked(int id) { return ui.pop == 2 && ui.pid == id && ui.mode == M_ACT && ui.pres >= 0 ? ui.pop = 0, ui.pres : -1; }
static int u_combo(R r, const char *t, const char *const *l, int n, int cur) {
  if (t) u_text(u_cut(&r, 'l', ui.big ? 96 : 70), t, 0, TXT);
  int f = u_wid(r), open = ui.pop == 2 && ui.pid == ui.id;
  if (ui.big) r.y0 += DP(3), r.y1 -= DP(3);
  u_skin(r, open ? 2 : f & W_HOT ? 1 : 0);
  if (f & W_DOWN && !open) u_popup(ui.id, r, l, n, cur);
  u_iconx(u_cut(&r, 'r', 18), I_DOWN, HX(TXT), 0), r.x0 += DP(5), u_text(r, l[CL(cur, 0, n - 1)], 0, TXT);
  return u_picked(ui.id);
}
static int u_groupcombo(R r, const char *const *names, const char *const *groups, int n, int cur) {
  int result = u_combo(r,0,names,n,cur);
  if (ui.pop == 2 && ui.pid == ui.id) ui.groups = groups;
  return result;
}
static int u_field(R r, char *s, int cap, const char *hint) {
  int f = u_wid(r), id = ui.id; u_sunk(r, 2); if (f & (W_DOWN|W_RIGHT) && ui.edit != id) u_editstart(id, s);
  if (ui.edit == id) { char b[128]; int e = u_edit(r, id, b, MIN(cap, (int)sizeof b)); if (ui.mode != M_ACT || !strcmp(e == 2 ? b : ui.buf, s)) return 0; return u_copy(s, cap, e == 2 ? b : ui.buf), 1; }
  return r.x0 += DP(5), u_text(r, *s ? s : hint, 0, *s ? TXT : PALE), 0;
}
static int u_tabs(R r, const char *const *t, int n, int cur) {
  int selected=cur;
  u_box((R){r.x0,r.y1-ui.lw,r.x1,r.y1},0,HX(LINE),HX(LINE),0);
  FR(i,n) {
    R q=u_col(r,i,n,0); int on=i==cur, f=u_tip(u_wid(q),t[i]);
    if (f&W_CLICK) selected=i;
    R old=u_scissor(isect(ui.clip,r));
    if (!on) q.y0+=DP(2), q.y1-=ui.lw; else q.y1+=DP(4);
    u_skin(q,on?5:f&W_HOT?1:6);
    if (on) u_box((R){q.x0+DP(2),q.y0,q.x1-DP(2),q.y0+DP(2)},1,HX(0x4598d8),HX(0x92d4fb),0);
    u_scissor(old), q.y1=r.y1;
    u_text(u_in(q,ui.lw),t[i],1,on?0x123957:0x294964);
  }
  return selected;
}
static int u_cell(R r, int on) {
  int f = u_wid(r); if (on) u_box(r, 2, HX(0xe0effb), HX(0xc3dff5), HX(0x84b4da)); else if (f & W_HOT) u_box(r, 2, HX(0xf4fafe), HX(0xe6f3fc), HX(0xc3dff3)); return f;
}
static void u_image(R r, const Surf *s, u32 key) {
  if (!u_show(r, key)) return;
  R c = isect(isect(r, (R){r.x0, r.y0, r.x0 + s->w, r.y0 + s->h}), ui.s.clip); int q = DP(4); for (int y = c.y0; y < c.y1; y++) for (int x = c.x0; x < c.x1; x++) ui.s.p[(size_t)y * ui.w + x] = over(((x - r.x0) / q + (y - r.y0) / q) & 1 ? HX(0xffffff) : HX(0xe3e8ee), s->p[(size_t)(y - r.y0) * s->w + x - r.x0]);
}
static int u_seg(R r, const int *ic, const char *const *tips, int n, int cur) {
  int hit = -1; FR(i, n) if (u_tip(u_btn(u_col(r, i, n, 0), ic[i], 0, cur == i), tips[i]) & W_CLICK) hit = i; return hit;
}
static int u_head(R *r, const char *t, int bit) {
  R h = u_cut(r, 't', ui.big ? 34 : 20); int f = u_wid(h), open = !(ui.o.fold >> bit & 1); if (f & W_CLICK) ui.o.fold ^= 1u << bit;
  if (f & W_HOT) u_box(h, 2, HX(0xeaf5fd), HX(0xd6ebfa), 0);
  u_iconx(u_cut(&h, 'l', 14), open ? I_DOWN : I_RIGHT, HX(0x47617d), 0), h.x0 += DP(2), u_text(h, t, 0, 0x1f4d7a); int x = h.x0 + u_tw(t, ui.em) + DP(6), y = (h.y0 + h.y1) / 2;
  return u_box((R){x, y, h.x1, y + ui.lw}, 0, HX(SOFT), HX(SOFT), 0), open;
}
static R u_row(R *r) { R o = u_cut(r, 't', ui.row); u_cut(r, 't', ui.big ? 2 : 1); return o; }
static float u_bar(R r, int vert, float pos, float size) {
  int f, l = vert ? r.y1 - r.y0 : r.x1 - r.x0, n = MIN(l, MAX(DP(20), (int)(l * size))), a = (int)((l - n) * u_clamp(pos)); R b = vert ? (R){r.x0, r.y0 + a, r.x1, r.y0 + a + n} : (R){r.x0 + a, r.y0, r.x0 + a + n, r.y1};
  f = u_wid(r); if (f & W_DOWN) { ui.own = 1; float m = vert ? ui.y - b.y0 : ui.x - b.x0; ui.old = m >= 0 && m < n ? m : n / 2.f; }
  if (f & (W_DOWN | W_DRAG)) pos = u_clamp(((vert ? ui.y - r.y0 : ui.x - r.x0) - ui.old) / MAX(1, l - n));
  u_box(r,0,HX(0xe2edf7),HX(0xedf5fb),0);
  R t=u_in(b,ui.lw);
  if (u_show(t,UH(0x45b6ba90,f))) {
    float rad=2.4f*ui.k;
    u_fill(t,rad,HX(f ? 0x4299cb : 0x8ca9c3),HX(f ? 0x1f74ac : 0x7093b4));
    t=u_in(t,ui.lw), u_fill(t,rad-ui.lw,~0u,HX(f ? 0xace9ff : 0xd2e5f6));
    R gloss=t;
    if (vert) gloss.x0=(t.x0+t.x1)/2; else gloss.y0=(t.y0+t.y1)/2;
    u_fill(gloss,0,HX(f ? 0x69bff6 : 0xb9d2eb),HX(f ? 0x9ce5ff : 0xccdff2));
    if (n>=DP(32)) for (int i=-1;i<=1;i++) {
      R g=u_mid(t,vert?4:1,vert?1:4);
      if (vert) g.y0+=DP(3*i),g.y1+=DP(3*i); else g.x0+=DP(3*i),g.x1+=DP(3*i);
      u_fill(isect(t,g),0,HX(0x718fac),HX(0x597d9f));
    }
  }
  return pos;
}
static R u_scroll(int i, R v) {
  if (ui.mode==M_HASH) u_sc[i].parent=u_scrollid,u_sc[i].reveal=0,u_scrollid=i;
  int f = u_wid(v); float *o = &u_sc[i].off;
  if (ui.mode == M_ACT && ui.ev == E_WHEEL && ui.hot / U_ID == ui.sec && u_has(v, ui.x, ui.y)) *o += ui.wdy;
  if (ui.big && ui.mode == M_ACT && ui.act && ui.act / U_ID == ui.sec && !ui.own && u_sc[i].max > 0 && ui.ev == E_MOVE && u_has(v, ui.px, ui.py) && fabsf(ui.y - ui.py) > DP(8)) ui.act = ui.id, ui.own = 1, f |= W_DRAG;
  if (f & W_DRAG) *o -= ui.y - ui.ly;
  *o = CL(*o, 0, u_sc[i].max); u_scissor(isect(ui.clip, v)), v.y0 -= (int)*o, v.y1 = 1 << 20; if (u_sc[i].max > 0) v.x1 -= DP(ui.big ? 6 : 10); return v;
}
static void u_scrolled(int i, R v, R rest, R old) {
  float end = MAX(0, rest.y0 + (int)u_sc[i].off - v.y1);
  if (ui.mode == M_HASH && ((end > 0) != (u_sc[i].max > 0) || end < u_sc[i].off)) ui.again = 1;
  if (ui.mode==M_HASH) {
    u_scrollid=u_sc[i].parent;
    if (u_sc[i].reveal) u_sc[i].off=CL(u_sc[i].off+u_sc[i].reveal,0,end),ui.again=1;
  }
  u_sc[i].max = end, u_scissor(old); ui.id++;
  if (u_sc[i].max > 0) ui.id--, v.x0 = v.x1 - DP(ui.big ? 4 : 8), u_sc[i].off = u_sc[i].max * u_bar(v, 1, u_sc[i].off / u_sc[i].max, (v.y1 - v.y0) / (v.y1 - v.y0 + u_sc[i].max));
}

static R u_port(void);
static M u_matrix(int align) {
  float c = cosf(ui.rot) * ui.z, s = sinf(ui.rot) * ui.z, g = ui.flip ? -1 : 1; M m = {g * c, g * s, -s, c, 0, 0}; V o = app(m, ui.c);
  R r=u_port();
  m.e = (r.x0 + r.x1) / 2.f - o.x, m.f = (r.y0 + r.y1) / 2.f - o.y;
  if (align && !ui.rot && (PIXMODE || ui.z == 1)) m.e = roundf(m.e), m.f = roundf(m.f);
  return m;
}
static M u_vm(void) { return u_matrix(1); }
static float pen_angle(float a) {
  if (A.sensor!=DEV_PEN) return a;
  a-=ui.rot*.15915494f;
  return ui.flip?.5f-a:a;
}
static V u_doc(float x, float y) { return app(inv(u_vm()), (V){x, y}); }
static float u_fitz(void) { R r=u_port(); int pad=DP(ui.wide?48:16); float z=CL(MIN((r.x1-r.x0-pad)/(float)D.w,(r.y1-r.y0-pad)/(float)D.h),.02f,128.f); return PIXMODE && z >= 1 ? floorf(z) : z; }
static void u_look(float x, float y, float dx, float dy, float zoom, float rot) {
  if (!(zoom > 0) || !isfinite(zoom + rot + x + y + dx + dy) || (zoom == 1 && !dx && !dy && !rot)) return;
  V p = app(inv(u_matrix(0)), (V){x,y});
  ui.z = CL(ui.z * zoom, .02f, 128.f), ui.rot = remainderf(ui.rot + rot, 6.2831853f), ui.fit = 0;
  if (fabsf(ui.rot) < .00001f) ui.rot = 0;
  V q = app(inv(u_matrix(0)), (V){x + dx, y + dy});
  ui.c.x = CL(ui.c.x + (p.x - q.x), 0, D.w), ui.c.y = CL(ui.c.y + (p.y - q.y), 0, D.h), ui.wake = 1;
}
typedef struct { float raw, from; int live; } Turn;
static Turn u_spin, u_padspin, u_wspin;
static double u_wtime;
static float u_detent(Turn *t,float dr,int gate) {
  if (!dr || !isfinite(dr)) return 0;
  const float d = .01745329252f, step = 90*d;
  float a = ui.rot;
  if (!t->live) t->from = t->raw = a, t->live=1;
  t->raw += dr;
  float x = a+remainderf(t->raw-a,4*step), q = roundf(x/step)*step, dist = fabsf(x-q);
  int home = q==0, held = fabsf(a-q)<.0001f;
  float enter = (home ? 5.f : 2.f)*d, leave = (home ? 8.f : 3.5f)*d;
  if (gate && t->live==1) {
    if (fabsf(t->raw-t->from)<9*d && !(home && !held && dist<=enter && dist<fabsf(a))) return 0;
    t->live=2;
  }
  if (dist<=(held ? leave : enter)) return q-a;
  if (!held && (x-q)*(a-q)<0 && dist<25*d) return q-a;
  return x-a;
}
static void u_zoom(float z) { if (z <= 0) ui.z = u_fitz(), ui.c = (V){D.w / 2.f, D.h / 2.f}, ui.rot = 0, ui.fit = 1; else u_look((ui.cv.x0 + ui.cv.x1) / 2.f, (ui.cv.y0 + ui.cv.y1) / 2.f, 0, 0, z / ui.z, 0); ui.wake = 1; }
static void u_step(int d) {
  float s = log2f(ui.z) * 2, z = exp2f((d > 0 ? floorf(s + .01f) + 1 : ceilf(s - .01f) - 1) / 2);
  if (PIXMODE && z >= 1) z = d > 0 ? MAX(roundf(z),floorf(ui.z) + 1) : MIN(roundf(z),ceilf(ui.z) - 1);
  u_zoom(z);
}
static struct { u32 *p; int w, h; R d; } u_mip[8];
static void u_changed(R r) { r = isect(r, (R){0, 0, D.w, D.h}); for (int i = 1; i < 8 && !empty(r); i++) u_mip[i].d = join(u_mip[i].d, r); }
static int u_level(float z) {
  int l = (int)CL(roundf(-log2f(MIN(z, 1)) - .1f), 0.f, 7.f);
  if (u_mip[0].w != D.w || u_mip[0].h != D.h) for (int i = 1; i < LEN(u_mip); i++) free(u_mip[i].p), memset(u_mip + i, 0, sizeof *u_mip);
  u_mip[0].p = r_cv, u_mip[0].w = D.w, u_mip[0].h = D.h;
  for (int i = 1; i <= l; i++) {
    int w = (u_mip[i - 1].w + 1) / 2, h = (u_mip[i - 1].h + 1) / 2, pw = u_mip[i - 1].w, ph = u_mip[i - 1].h; R d = u_mip[i].d;
    if (u_mip[i].w != w || u_mip[i].h != h) u_mip[i].p = realloc(u_mip[i].p, (size_t)w * h * 4), u_mip[i].w = w, u_mip[i].h = h, d = (R){0, 0, D.w, D.h};
    if (empty(d)) continue;
    for (int y = d.y0 >> i; y < MIN(h, ((d.y1 - 1) >> i) + 1); y++) {
      const u32 *a = u_mip[i - 1].p + (size_t)2 * y * pw, *b = 2 * y + 1 < ph ? a + pw : a; u32 *o = u_mip[i].p + (size_t)y * w;
      for (int x = d.x0 >> i; x < MIN(w, ((d.x1 - 1) >> i) + 1); x++) {
        int p = 2 * x, q = MIN(p + 1, pw - 1); u32 e = a[p], f = a[q], g = b[p], k = b[q], m = 0x3f3f3f3f, n = 0x03030303;
        o[x] = (e >> 2 & m) + (f >> 2 & m) + (g >> 2 & m) + (k >> 2 & m) + (((e & n) + (f & n) + (g & n) + (k & n) + 0x02020202) >> 2 & n);
      }
    }
    u_mip[i].d = (R){0};
  }
  return l;
}

static inline u32 u_lerp(u32 a, u32 b, int t) {
  uint64_t m = 0xff00ff00ff00ffULL, x = (a | (uint64_t)a << 24) & m, y = (b | (uint64_t)b << 24) & m;
  x = ((x * (256 - t) + y * t + 0x80008000800080ULL) >> 8) & m; return (u32)(x | (x >> 24));
}
static const u32 u_mats[][2] = {{0xbdcee0, 0xa1b5cc}, {0xe2e5e8, 0xc3c8cc}, {0x99a1a9, 0x76818a}, {0x495565, 0x303b49}, {0xe3ddd4, 0xc7bbac}};
typedef struct { int i, f; } USample;
static inline USample u_spanpos(int64_t t, int n, int sharp) {
  int i = (int)((t-(1<<23))>>24);
  if (i < 0 || i >= n-1) return (USample){i < 0 ? 0 : n-1,0};
  int f = (((int)(t&0xffffff)>>16)^128)-128;
  f = CL((f*sharp>>8)+128,0,256);
  return (USample){i+(f==256), f&255};
}
static int u_same(const u32 *s,int n) {
  u32 z = *s, acc = 0;if(s[n/2]!=z || s[n-1]!=z)return 0; FR(i,n) acc |= z^s[i]; return !acc;
}
typedef u16 UV8 __attribute__((vector_size(16)));
typedef u32 UV4 __attribute__((vector_size(16)));
static inline UV4 u_read4(const u32 *p) { UV4 v;memcpy(&v,p,16);return v; }
static inline UV4 u_fade(UV4 a,UV4 b,UV8 k) {
  UV8 u=(UV8)a,v=(UV8)b,x=u&255,y=u>>8;
  x=(x<<8)+((v&255)-x)*k+128,y=(y<<8)+((v>>8)-y)*k+128;
  return (UV4)((x>>8)|(y&65280));
}
static inline UV4 u_under(UV4 c,UV4 d) {
  UV4 t=255-(c>>24);UV8 a=(UV8)(t|(t<<16)),v=(UV8)d;
  UV8 x=(v&255)*a+128,y=(v>>8)*a+128;
  return c+(UV4)((x+(x>>8))>>8|((y+(y>>8))&65280));
}
static inline UV4 u_samp4(const u32 *p,I4 i,UV8 t) {
  UV4 l,r;
  memcpy(&l,p+i[0],8);memcpy((u8*)&l+8,p+i[1],8);
  memcpy(&r,p+i[2],8);memcpy((u8*)&r+8,p+i[3],8);
  return u_fade(__builtin_shufflevector(l,r,0,2,4,6),__builtin_shufflevector(l,r,1,3,5,7),t);
}
typedef struct { u32 *p;int y; } URow;
static void u_fast(u32 *o,int a,int b,int y,int q,int cq,int opaque,const u32 *s,int w,const USample *map,USample v,URow *cache,u32 *checker) {
  int f=v.f;
  if(opaque) {
    const u32 *t=s+v.i*w,*u=t+(f?w:0);
    int x=map[a].i,z=map[b-1].i,i=MIN(x,z),n=MIN(w-1,MAX(x,z)+1)-i;
    if(t[i]==u[i] && u_same(t+i,n+1) && (!f||u_same(u+i,n+1))){
      for(int j=a;j<b;j++)o[j]=t[i];
      return;
    }
  }
  FR(row,1+!!f) {
    int i=v.i+row;URow *c=cache+(i&1);if(c->y==i)continue;
    const u32 *p=s+(size_t)i*w;u32 *out=c->p;
    int x=a;
    if(w>=2)for(;x<=b-4;x+=4) {
      I4 l,m;
      memcpy(&l,map+x,16);memcpy(&m,map+x+2,16);
      I4 ix=__builtin_shufflevector(l,m,0,2,4,6),last=ix==w-1;
      UV4 f=(UV4)(__builtin_shufflevector(l,m,1,3,5,7)-(last&-256));
      UV4 z=u_samp4(p,ix+last,(UV8)(f|f<<16));
      memcpy(out+x,&z,16);
    }
    for(;x<b;x++) {
      int j=map[x].i,g=map[x].f;
      out[x]=g?u_lerp(p[j],p[j+1],g):p[j];
    }
    c->y=i;
  }
  const u32 *p=cache[v.i&1].p,*t=cache[!(v.i&1)].p;
  if(!f&&opaque){memcpy(o+a,p+a,4*(b-a));return;}
  int flip=(cq<0?y/q:v.i>>cq)&1;
  u32 inv=flip?(~0u^HX(0xdde3ea)):0;
  int j=a;
  for(;j<=b-4;j+=4) {
    UV4 z=u_read4(p+j);
    if(f)z=u_fade(z,u_read4(t+j),(UV8){0}+(u16)f);
    if(!opaque)z=u_under(z,u_read4(checker+j)^inv);
    memcpy(o+j,&z,16);
  }
  for(;j<b;j++){
    u32 c=f?u_lerp(p[j],t[j],f):p[j];
    o[j]=opaque?c:over(checker[j]^inv,c);
  }
}
typedef int64_t USpan2 __attribute__((vector_size(16)));
static inline I4 u_uv(USpan2 x,USpan2 dx) {
  return __builtin_shufflevector((I4)(x>>16),(I4)((x+dx)>>16),0,2,4,6);
}
static inline I4 u_lim4(I4 x,int n) {
  x&=x>0;
  I4 m=x>n;
  return (x&~m)|(m&n);
}
static inline UV8 u_coeff(I4 f,int sharp) {
  UV4 u=(UV4)u_lim4((((f-128)*sharp)>>8)+128,256);
  return (UV8)(u|u<<16);
}
static void u_skew(u32 *o,int n,const u32 *s,int w,int h,int64_t u,int64_t v,int64_t du,int64_t dv,int sharp,const u32 *checker) {
  u-=1<<23,v-=1<<23;
  USpan2 x={u,u+du},y={v,v+dv},dx=(USpan2){2*du,2*du},dy=(USpan2){2*dv,2*dv};
  for(int i=0;i<n;i+=4,x+=dx+dx,y+=dy+dy) {
    I4 a=u_lim4(u_uv(x,dx),(w-1)*256),b=u_lim4(u_uv(y,dy),(h-1)*256);
    I4 j=(a>>8)+((a>>8)==w-1),k=(b>>8)+((b>>8)==h-1),at=j+k*w;
    UV8 f=u_coeff(a-(j<<8),sharp),g=u_coeff(b-(k<<8),sharp);
    UV4 z=u_fade(u_samp4(s,at,f),u_samp4(s+w,at,f),g);
    if(checker)z=u_under(z,u_read4(checker+i));
    memcpy(o+i,&z,16);
  }
}
static inline u32 u_gridpixel(u32 c) {return u_lerp(c,CH(c,0)+2*CH(c,1)+CH(c,2)>508?HX(0x11263a):~0u,56);}
static void u_blit(R r, M m, int nav) {
  float z = hypotf(m.a, m.b), sh = 9 * ui.k; int l = u_level(z), w = u_mip[l].w, h = u_mip[l].h; const u32 *s = u_mip[l].p;
  enum { ONE = 1 << 24 }; int k = ONE >> l, sharp = (int)(MAX(1, z * (1 << l)) * 256), q = DP(8), grid = ui.o.grid && !nav && z >= 6 ? (int)(ONE * MIN(ui.lw / z, .16f)) : 0;
  int wrap = nav ? 0 : A.wrap, wx = wrap & 1, wy = wrap & 2, nearest = z >= 4 || (PIXMODE && z >= 1 && !nav);
  float cz=z/ui.k+.00001f;
  int cq=PIXMODE && nearest && !nav ? cz>=8 ? 0 : cz>=4 ? 1 : cz>=2 ? 2:3 : -1;
  int64_t us = (int64_t)D.w * k, vs = (int64_t)D.h * k;
  M v = inv(m); int64_t du = (int64_t)roundf(v.a * k), dv = (int64_t)roundf(v.b * k); r = isect(r, ui.s.clip);
  static USample *map; static int space;
  if(empty(r))return;
  int axis = !wrap && !v.b && !v.c && r.y1-r.y0 > 3, mapped=0,ng=0;
  int skew=!axis&&!nearest&&!wrap&&w>=2&&h>=2&&r.x1-r.x0>=64;
  if ((axis||skew) && r.x1 > space) { void *p=realloc(map,(sizeof *map+16)*r.x1);if(p)map=p,space=r.x1;else axis=skew=0; }
  u32 *checker=axis||skew?(u32*)(map+space):0;
  int *lines=axis?(int*)(checker+3*space):0;
  if(skew&&D.bg>>24!=255)for(int x=r.x0;x<r.x1;x++){
    checker[x]=(x/q)&1?~0u:HX(0xdde3ea);
    checker[x+space]=checker[x]^(~0u^HX(0xdde3ea));
  }
  URow rows[]={{axis?checker+space:0,-1},{axis?checker+2*space:0,-1}};
  for (int y = r.y0; y < r.y1; y++) {
    u32 *o = ui.s.p + (size_t)y * ui.w; V a = app(v, (V){.5f, y + .5f}); float lo = r.x0, hi = r.x1;
    FR(i, 2) { float c = i ? a.y : a.x, d = i ? v.b : v.a, n = i ? D.h : D.w;
      if (i ? wy : wx) c += n, n *= 3;
      if (fabsf(d) < 1e-8f) { if (c < 0 || c >= n) hi = lo; }
      else { float b = -c / d, e = (n - c) / d; lo = MAX(lo, MIN(b, e)), hi = MIN(hi, MAX(b, e)); }
    }
    int xa = (int)ceilf(CL(lo, r.x0, r.x1)), xb = (int)ceilf(CL(hi, xa, r.x1));
    if (!nav && (xa != r.x0 || xb != r.x1)) {
      u32 base = u_lerp(HX(u_mats[ui.o.mat][0]), HX(u_mats[ui.o.mat][1]), 256 * y / ui.h);
      FR(side, 2) {
        int x0 = side ? xb : r.x0, x1 = side ? r.x1 : xa;
        for (int x = x0; x < x1; x++) o[x] = base;
        if (wrap) continue;
        if (!v.b && !v.c) {
          if (a.y * z < -sh || (a.y - D.h) * z > sh) continue;
          x0 = MAX(x0, (int)floorf(MIN(m.e, m.e + m.a * D.w) - sh)), x1 = MIN(x1, (int)ceilf(MAX(m.e, m.e + m.a * D.w) + sh));
        }
        else FR(i,2) {
          float t=i?a.y:a.x, k=i?v.b:v.a,n=i?D.h:D.w;
          if(fabsf(k)<1e-8f)continue;
          float b=(-sh/z-t)/k,e=(n+sh/z-t)/k;
          int lo=(int)floorf(CL(MIN(b,e),-1,ui.w))-1,hi=(int)ceilf(CL(MAX(b,e),-1,ui.w))+1;
          x0=MAX(x0,lo),x1=MIN(x1,hi);
        }
        for (int x = x0; x < x1; x++) {
          float u = a.x + v.a * x, t = a.y + v.b * x, dx = MAX(MAX(-u, u - D.w), 0) * z, dy = MAX(MAX(-t, t - D.h), 0) * z;
          if (dx < sh && dy < sh) { float e = MAX(0, 1 - sqrtf(dx * dx + dy * dy) / sh); o[x] = u_lerp(base, HX(0x22344d), (int)(e * e * (t > D.h ? 96 : 58))); }
        }
      }
    }
    if (xa == xb) continue;
    int64_t U = (int64_t)(a.x * k) + du * xa, Q = (int64_t)(a.y * k) + dv * xa;
    if (axis) {
      if (!mapped) {
        int64_t t = U;
        for (int x = xa; x < xb; x++, t += du) map[x] = nearest ? (USample){CL((int)(t>>24),0,w-1),0} : u_spanpos(t,w,sharp);
        if(grid) {
          t=U;
          for(int x=xa;x<xb;x++,t+=du)if((t&(ONE-1))<grid)lines[ng++]=x;
        }
        if(D.bg>>24!=255)for(int x=xa;x<xb;x++)checker[x]=((cq<0?x/q:map[x].i>>cq)&1)?~0u:HX(0xdde3ea);
        mapped = 1;
      }
      USample row = nearest ? (USample){CL((int)(Q>>24),0,h-1),0} : u_spanpos(Q,h,sharp);
      if (m.a == 1 && !l && !row.f && D.bg>>24 == 255 && !map[xa].f && map[xa].i+xb-xa <= w) memcpy(o+xa,s+(size_t)row.i*w+map[xa].i,(xb-xa)*4);
      else u_fast(o,xa,xb,y,q,cq,D.bg>>24==255,s,w,map,row,rows,checker);
      if(grid) {
        if((Q&(ONE-1))<grid)for(int x=xa;x<xb;x++)o[x]=u_gridpixel(o[x]);
        else FR(i,ng)o[lines[i]]=u_gridpixel(o[lines[i]]);
      }
      continue;
    }
    if(skew) {
      int n=(xb-xa)&-4;
      u_skew(o+xa,n,s,w,h,U,Q,du,dv,sharp,D.bg>>24==255?0:checker+xa+((y/q)&1)*space);
      xa+=n,U+=du*n,Q+=dv*n;
    }
    for (int x = xa; x < xb; x++, U += du, Q += dv) {
      u32 c;
      if (wrap) {
        if (wx) U += U < 0 ? us : U >= us ? -us : 0;
        if (wy) Q += Q < 0 ? vs : Q >= vs ? -vs : 0;
      }
      if (nearest) {
        int i = CL((int)(U >> 24), 0, w - 1), j = CL((int)(Q >> 24), 0, h - 1);
        c = s[(size_t)j * w + i];
      } else {
        int i = (int)((U - ONE / 2) >> 24), j = (int)((Q - ONE / 2) >> 24);
        int p = CL(i, 0, w - 1), b = CL(j, 0, h - 1), ix = p == i && p < w - 1, iy = b == j && b < h - 1 ? w : 0;
        if (wx && !ix) p = w - 1, ix = 1 - w;
        if (wy && !iy) b = h - 1, iy = (1 - h) * w;
        const u32 *t = s + (size_t)b * w + p; c = t[0];
        if (c != t[ix] || c != t[iy] || c != t[ix + iy]) {
          int f = (((int)(U & (ONE - 1)) >> 16) ^ 128) - 128, g = (((int)(Q & (ONE - 1)) >> 16) ^ 128) - 128;
          f = CL((f * sharp >> 8) + 128, 0, 256), g = CL((g * sharp >> 8) + 128, 0, 256);
          c = u_lerp(u_lerp(c, t[ix], f), u_lerp(t[iy], t[iy + ix], f), g);
        }
      }
      if (c >> 24 < 255) c = over((cq < 0 ? x/q+y/q : (U^Q)>>(24+cq)) & 1 ? ~0u : HX(0xdde3ea), c);
      if (grid && ((U & (ONE - 1)) < grid || (Q & (ONE - 1)) < grid)) c = u_gridpixel(c);
      o[x] = c;
    }
  }
}
static const u32 u_tilecol[] = {0x1486dd, 0xd02952, 0x00b88e, 0xffffff, 0x112238};
static void u_tilegrid(M m) {
  int x = !!(A.wrap & 1), y = !!(A.wrap & 2);
  R old = u_scissor(ui.cv);
  if (ui.o.tile) FR(side, 2) {
    int step = side ? ui.o.th : ui.o.tw, off = side ? ui.o.ty : ui.o.tx;
    if (step * ui.z < 4) continue;
    int sz = side ? D.h : D.w, span = side ? D.w : D.h, extra = side ? y : x, back = side ? x : y;
    u32 c = (HX(u_tilecol[ui.o.tc]) & 0xffffff) | (u32)(ui.o.ta * 255 / 100) << 24;
    float lo = 1e9f, hi = -1e9f; M v = inv(m);
    FR(i, 4) { V p = app(v,(V){i & 1 ? ui.s.clip.x1 : ui.s.clip.x0, i & 2 ? ui.s.clip.y1 : ui.s.clip.y0}); float t = side ? p.y : p.x; lo = MIN(lo,t), hi = MAX(hi,t); }
    int a = -back * span, b = (1 + back) * span;
    for (int k = -extra; k <= extra; k++) {
      int base = k * sz, p = base + off % step, end = MIN(base + sz, (int)ceilf(hi) + 2);
      if (p < lo - 2) p += MAX(0, (int)((lo - 2 - p) / step)) * step;
      for (; p <= end; p += step) {
        V u = app(m,side ? (V){a,p} : (V){p,a}), v = app(m,side ? (V){b,p} : (V){p,b});
        if (!ui.rot) u.x += .5f, u.y += .5f, v.x += .5f, v.y += .5f;
        u_line(u,v,ui.lw,c,0,0,0);
      }
    }
  }
  if (A.wrap && ui.o.bounds) {
    V p[] = {{0,0},{D.w,0},{D.w,D.h},{0,D.h}};
    FR(i,4) u_line(app(m,p[i]),app(m,p[(i+1)%4]),ui.lw,0xe0332200,0xe0ffffff,DP(5),0);
  }
  u_scissor(old);
}
static V u_scr(V v) { return app(u_vm(), v); }
static V ov_px(void) { return (V){1 / ui.z, ui.k}; }
static void ov_line(V a, V b, int style) {
  a = u_scr(a), b = u_scr(b); float w = ui.lw; if (!ui.rot) FR(i, 2) { V *p = i ? &b : &a; p->x = floorf(p->x) + w / 2, p->y = floorf(p->y) + w / 2; }
  if (style==3) { u_line(a,b,w*3,0xbcffffff,0,0,0),u_line(a,b,w,HX(0x102538),0,0,0);return; }
  if (style == 1) u_line(a, b, w, HX(0x101820), HX(0xffffff), DP(4), (int)fmod(floor(ui.ms / 120), 8) * DP(1)); else u_line(a, b, w, style ? HX(ACC) : HX(0x2b3e54), 0, 0, 0);
}
static void ov_ants(const V *v,int n,int step,int snap) {
  M m=u_vm();
  float w=ui.lw,phase=(int)fmod(floor(ui.ms/120),8)*DP(1);
  int dash=DP(4);
  for(int i=0;i<n-(n==2);i+=step) {
    V a=app(m,v[i]),b=app(m,v[i+1==n?0:i+1]);
    if(snap && !ui.rot) {
      a.x=floorf(a.x)+w/2,a.y=floorf(a.y)+w/2;
      b.x=floorf(b.x)+w/2,b.y=floorf(b.y)+w/2;
    }
    if(a.x==b.x && a.y==b.y)continue;
    u_line(a,b,w,HX(0x101820),~0u,dash,phase);
    phase=fmodf(phase+hypotf(b.x-a.x,b.y-a.y),2*dash);
  }
}
static void ov_selection(int level) {
  M m=u_vm(),k=inv(m);
  int lw=ui.lw,phase=(int)fmod(floor(ui.ms/120),8)*DP(1),period=DP(4);
  R box=r_bbox(m,r_olb),r=RR(box,lw);
  if(!u_show(r,UH(phase,SELH(D.sel)[1],u_hash(&m,sizeof m))))return;
  r=isect(r,ui.s.clip);
  int pitch=r.x1-r.x0+lw;
  u8 *rows=malloc((lw+1)*pitch);
  if(!rows)return;
  for(int y=r.y0-lw,j=0;y<r.y1;y++,j=(j+1)%(lw+1)) {
    u8 *row=rows+j*pitch,*old=rows+(j+1)%(lw+1)*pitch;
    for(int i=0,x=r.x0-lw;i<pitch;i++,x++) {
      V p=app(k,(V){x+.5f,y+.5f});
      row[i]=p.x>=0 && p.y>=0 && p.x<D.w && p.y<D.h && D.sel[(int)p.y*D.w+(int)p.x]>=level;
      if(i>=lw && y>=r.y0 && (row[i]!=row[i-lw] || row[i]!=old[i]))
        ui.s.p[y*ui.w+x]=(x+y+phase)/period&1?HX(0x101820):~0u;
    }
  }
  free(rows);
}
static void ov_mark(M m,V a,V b) {
  m=mul(u_vm(),m);
  V v[]={app(m,a),app(m,(V){b.x,a.y}),app(m,b),app(m,(V){a.x,b.y})};
  Box box=f_nil;
  FR(i,4) box=f_ext(box,v[i]);
  R r=f_rect(box);
  if(!u_show(r,u_hash(v,sizeof v)))return;
  cov_begin(isect(r,ui.s.clip));
  FR(i,4) cov_line(v[i],v[(i+1)&3]);
  cov_end(&ui.s,&(Paint){P_SOLID,{HX(0x298cef)},ID},ID,.35f,0);
}
static void ov_handle(V p, int kind) {
  p = u_scr(p); float r = (ui.big ? 6 : 3.5f) * ui.k; R b = {(int)(p.x - r), (int)(p.y - r), (int)(p.x - r) + (int)(2 * r), (int)(p.y - r) + (int)(2 * r)};
  if (kind == 1 || kind == 2) u_ring(p, r, ui.lw * 1.2f, HX(ACC), kind == 1 ? HX(0xffffff) : HX(0xbfe3f9)); else u_box(b, 0, kind ? HX(ACC) : HX(0xffffff), kind ? HX(ACC) : HX(0xffffff), kind ? HX(0xffffff) : HX(ACC));
}

#define VEC (LY.kind==L_VECTOR || LY.pedit)
enum { MN_FILE, MN_EDIT, MN_CANVAS, MN_LAYER, MN_FILTER, MN_MODIFY, MN_PIXEL, MN_TIME, MN_VIEW, MN_HELP, MN_N };
static const char *const u_menus[] = {"File", "Edit", "Canvas", "Layer", "Filter", "Modify", "Pixel", "Timeline", "View", "Help"};
enum { DLG_NEW = 1, DLG_SIZE, DLG_FILT, DLG_EXPORT, DLG_IMPORT, DLG_PEN, DLG_KEYS, DLG_ABOUT, DLG_SAVE, DLG_LAYOUT, DLG_TILE, DLG_MAP, DLG_SLICE, DLG_SHEET, DLG_RENAME, DLG_DURATION, DLG_TAG, DLG_SKIN, DLG_CLOSE, DLG_LINE, DLG_REFINE, DLG_FILL, DLG_OFFLINE, DLG_FONTS, DLG_STYLE, DLG_SEAMS, DLG_WARP, DLG_PLANE, DLG_LENS };
static int u_surface(int d) { return d>=DLG_WARP && d<=DLG_LENS; }
static int u_previewing(void) { return u_surface(ui.dlg) || ui.dlg==DLG_FILT || ui.dlg==DLG_REFINE || ui.dlg==DLG_FILL || ui.dlg==DLG_STYLE; }
enum { HIDE_ALL = 1, HIDE_LEFT = 2, HIDE_MID = 4, HIDE_TIME = 8, HIDE_DOCK = 16, HIDE_NAV = 32, HIDE_COLOR = 64 };
enum { SH_TOOLS = 1, SH_COLOR, SH_BRUSH, SH_LAYERS, SH_PROPS, SH_TIME };
static const u8 u_slots[2][13]={
  {T_PENCIL,T_BRUSH,T_WATER,T_AIR,T_ERASER,T_BUCKET,T_PICK,T_RECTSEL,T_MOVE,T_LINE,T_RECT,T_TEXT,T_STAMP},
  {T_VPENCIL,T_VBRUSH,T_ARROW,T_SUBSEL,T_ERASER,T_BUCKET,T_PICK,T_PEN,T_LINE,T_RECT,T_OVAL,T_TEXT,T_STAMP}};
static const char *const u_spaces[]={"Essentials","Painting","Sketching","Animation","Canvas only","Pixel art"};
static void u_pixelmode(int), u_pxpen(int), u_nextink(int), u_pixelpanel(void), u_sheetexport(void);
static void dk_clear(void), dk_toggle(int id), dk_focus(int id), dk_restore(void), dk_pick(int n), dk_handle(R r,int id);
static int dk_find(int id), dk_link(int id), dk_on(int id);
static void u_space(int i) {
  if (PIXMODE != (i == U_PIXEL)) u_pixelmode(i == U_PIXEL);
  ui.o.mode = i, ui.o.hide = i == 1 || i == U_SIMPLE ? HIDE_TIME | HIDE_LEFT | HIDE_DOCK : i == 2 ? HIDE_DOCK | HIDE_NAV : i == 3 ? HIDE_LEFT | HIDE_MID | HIDE_DOCK | HIDE_TIME : HIDE_TIME;
  ui.o.side = ui.o.dock = ui.o.shelf = ui.sheet = ui.fly = 0, ui.o.tab[0] = ui.o.tab[1] = ui.o.tab[2] = 0;
}
static void u_workspace(R q,const char *label) {
  int n=u_combo(q,label,u_spaces,LEN(u_spaces),ui.o.mode==U_SIMPLE ? 0:ui.o.mode+1);
  if (n>=0) u_space(n?n-1:U_SIMPLE);
  if (ui.pop==2 && ui.pid==ui.id) return;
  if (ui.hot==ui.id) u_tip(W_HOT,"Choose a workspace");
}
static void u_reset(void) {
  dk_clear();
  ui.o.zoomwheel = ui.o.tile = ui.o.tsnap = ui.o.tc = ui.o.tx = ui.o.ty = 0, ui.o.ta = 62, ui.o.bounds = 1, ui.o.tw = ui.o.th = 16;
  ui.o.input = ui.o.density = ui.o.basic = ui.o.scale = ui.o.mat = ui.o.ruler = ui.o.notips = ui.o.lefty = 0, ui.reflow = 1;
  ui.o.wl = 232, ui.o.wm = 224, ui.o.ht = 146, ui.o.fw = 460, ui.o.fh = 440, ui.o.fx = ui.o.fy = -1, ui.o.ph = ui.o.wd = 0;
  ui.o.fold = 2 | 8 | 31 << 8 | 7 << 22 | (ui.h < 720 * ui.k ? 4 : 0);
  memcpy(ui.o.slots,u_slots,sizeof u_slots),memset(u_sc,0,sizeof u_sc),u_space(U_SIMPLE);
}
static void u_timeline(void) { dk_toggle(DK_TIME); }
static struct { int sel,step,loops,depth,back; float zoom; TimelineMeta *meta; } u_anim={.depth=2,.zoom=1};
static int u_range(TimelineTag *t) {
  if (!u_anim.sel) return 0;
  if (u_anim.meta!=D.timing || !timeline_tag(u_anim.sel-1,t) || D.f<t->first || D.f>t->last || ui.cue>=CS.nf) return u_anim.sel=0;
  return u_anim.sel;
}
static void u_view(TabView *v,int restore) {
  if (!restore) {
    TimelineTag t;
    v->z=ui.z,v->rot=ui.rot,v->c=ui.c,v->flip=ui.flip,v->fit=ui.fit,v->tf0=ui.tf0,v->tag=u_range(&t);
    memcpy(v->guides,ui.guides,sizeof ui.guides),memcpy(v->ng,ui.ng,sizeof ui.ng);
    return;
  }
  ui.gi=-1,ui.cue=ui.pop=ui.edit=0,ui.rev++,ui.expose=ui.wake=1;
  if (v && v->z>0) {
    ui.z=v->z,ui.rot=v->rot,ui.c=v->c,ui.flip=v->flip,ui.fit=v->fit,ui.tf0=v->tf0,u_anim.sel=CL(v->tag,0,timeline_tags()),u_anim.meta=D.timing;
    memcpy(ui.guides,v->guides,sizeof ui.guides),memcpy(ui.ng,v->ng,sizeof ui.ng);
    if (ui.fit) u_zoom(0);
  } else ui.ng[0]=ui.ng[1]=ui.flip=ui.tf0=u_anim.sel=0,u_zoom(0);
}
static void u_play(int on) {
  TimelineTag t;
  if (!on) { tl_play(0); return; }
  if (CS.nf<2) { toast("Insert a frame or keyframe to play"); return; }
  if (!u_range(&t)) { tl_play(1); return; }
  int step=t.dir&1 ? -1:1;
  f_finish(),u_anim.step=step,u_anim.loops=0,A.t=0,A.play=1;
  if (t.dir<2 && D.f==(step>0?t.last:t.first)) tl_goto(step>0?t.first:t.last);
  ui_dirty();
}
static void u_tick(double dt) {
  if (!A.play) return;
  TimelineTag t;
  if (!u_range(&t)) { tl_tick(dt); return; }
  int f=D.f,dir=t.dir&1?-1:1,limit=A.loop?t.repeat:1;
  A.t+=dt;
  for (int i=0;i<120 && A.play;i++) {
    double d=timeline_seconds(f);
    if (A.t+1e-10<d) break;
    A.t-=d;
    if (u_anim.step>0 ? f==t.last : f==t.first) {
      if (t.dir>=2 && t.first<t.last) {
        if (u_anim.step!=dir && limit && ++u_anim.loops>=limit) { A.play=0; break; }
        u_anim.step=-u_anim.step,f+=u_anim.step;
      } else {
        if (limit && ++u_anim.loops>=limit) { A.play=0; break; }
        f=dir>0?t.first:t.last;
      }
    } else f+=u_anim.step;
    Key *k=f_act(&CS,f);
    if (k && k->act==ACT_STOP) A.play=0;
    else if (k) f=CL(k->arg,t.first,t.last);
  }
  tl_goto(f);
  if (!A.play) ui_dirty();
}
static void u_selecttag(int i,int play) {
  TimelineTag t;
  ui.pop=ui.cue=0,u_anim.sel=0;
  if (A.play) tl_play(0);
  if (timeline_tag(i,&t)) u_anim.meta=D.timing,u_anim.sel=i+1,tl_goto(t.dir&1?t.last:t.first);
  if (play) u_play(1);
  ui_dirty();
}
static void u_picktag(R r) {
  TimelineTag t;
  u_popup(-4,r,0,timeline_tags()+1,u_range(&t));
}
static int u_istime(void) { return dk_on(DK_TIME); }
static void u_before(void) { if (A.play) tl_play(0); if (F.live) f_finish(); F.co = 0; }
static void u_undo(int forward) {
  int w = D.w, h = D.h; u_before();
  if(r_polygon() && !forward)return r_polyback();
  if (forward) redo(); else undo();
  if (w != D.w || h != D.h) u_zoom(0);
}

static void u_resetstyle(void), u_dialog(int d, int arg), u_tool(int t), u_lay(int i), u_save(void), u_swap(void), u_resize(int d), u_layout(void);
static const char *const u_marquees[]={"Rectangle","Ellipse","Rounded","Single row","Single column"};
static const char *const u_lassos[]={"Freehand","Polygon"};
static void u_selshape(int t,int i) {
  if(r_polygon())ras_cancel();
  u_tool(t);
  if(t==T_RECTSEL)A.marquee=i;else A.polygon=i;
}
static void u_tabpick(R r) { u_popup(-5,r,0,tab_count(),tab_index()); }
static void u_selectdoc(int i) {
  ui.pop=ui.sheet=0;
  if (i!=tab_index()) u_before(),tab_select(i);
}
static void u_closedoc(int i) {
  u_before(),ras_commit();
  if (!tab_close(i,0) && tab_dirty(i)) u_dialog(DLG_CLOSE,i);
}
static const char *const u_syms[] = {"Off", "Mirror", "2 copies", "3 copies", "4 copies", "5 copies", "6 copies", "7 copies", "8 copies", "9 copies", "10 copies", "11 copies", "12 copies"};
static int u_symbtn(R r) {
  int n = A.sym_n > 1 ? A.sym_n : A.mirror, f = u_tip(u_btn(r, I_SYM, 0, FLAT | (n ? ON : 0)), "Symmetry: drag its centre on the canvas"), c; if (f & W_DOWN) u_popup(ui.id, r, u_syms, LEN(u_syms), n);
  if ((c = u_picked(ui.id)) >= 0) { A.mirror = c == 1, A.sym_n = c > 1 ? c : 0; if (!A.sym_c.x && !A.sym_c.y) A.sym_c = (V){D.w / 2.f, D.h / 2.f}; }
  return f;
}
static void u_fly(int kind) {
  if (!ui.big) ui.fly = ui.fly == kind + 1 ? 0 : kind + 1;
  else if (kind == LB_STYLE) ui.sheet = SH_PROPS, ui.o.tab[2] = 2;
  else if (kind == LB_BRUSH || kind == LB_GRAIN) ui.sheet = SH_BRUSH, ui.o.tab[1] = 1 + (kind == LB_GRAIN);
  else ui.sheet = SH_COLOR, ui.o.tab[0] = 1 + (kind == LB_GRAD);
  ui.wake = 1;
}
static int u_can_curve(void);
static void u_oncurve(void);
static int su_copied;
static void su_copy(void),su_paste(void),su_clear(void);
#define U_FILTERS(Y) BASE_FILTERS(Y) EXTRA_FILTERS(Y)
#define BASE_FILTERS(Y) \
  Y(F_HUE,"Hue and saturation","Colour",'u',{"Hue",-180,180,0,'d'},{"Saturation",-100,100},{"Lightness",-100,100}) \
  Y(F_BRIGHT,"Brightness and contrast","Light and tone",0,{"Brightness",-100,100},{"Contrast",-100,100},{"Gamma",-100,100}) \
  Y(F_CURVE,"Tone curve","Light and tone",'m',{"Shadows",-100,100},{"Midtones",-100,100},{"Highlights",-100,100}) \
  Y(F_BLUR,"Gaussian blur","Blur",0,{"Radius",0,60,4,'r'}) \
  Y(F_SHARP,"Sharpen","Detail",0,{"Amount",0,100,40},{"Radius",1,9,1,'r'}) \
  Y(F_INVERT,"Invert","Colour",0,{0}) \
  Y(F_GRAY,"Greyscale","Colour",0,{0}) \
  Y(F_LINEART,"Extract line art","Detail",0,{"Level",-100,100},{"Contrast",0,100,30}) \
  Y(F_POSTER,"Posterise","Stylise",0,{"Levels",2,64,6,'n'}) \
  Y(F_LEVELS,"Levels","Light and tone",0,{"Black",0,255,0,'n'},{"Gamma",-100,100},{"White",0,255,255,'n'}) \
  Y(F_AUTO,"Auto levels","Light and tone",0,{"Clipping",0,5,.5f,'a'},{"Colour",0,100}) \
  Y(F_EXPOSE,"Exposure","Light and tone",0,{"Stops",-5,5,0,'e'},{"Offset",-100,100},{"Gamma",-100,100}) \
  Y(F_BALANCE,"Colour balance","Colour",0,{"Red",-100,100},{"Green",-100,100},{"Blue",-100,100}) \
  Y(F_VIBRANCE,"Vibrance","Colour",0,{"Vibrance",-100,100},{"Saturation",-100,100}) \
  Y(F_THRESHOLD,"Threshold","Light and tone",0,{"Level",0,255,128,'n'},{"Softness",0,100}) \
  Y(F_GRADMAP,"Gradient map","Colour/Map",0,{"Amount",0,100,100},{"Contrast",-100,100},{"Offset",-100,100}) \
  Y(F_TINT,"Colourise","Colour",0,{"Hue",-180,180,20,'d'},{"Saturation",0,100,55},{"Lightness",-100,100}) \
  Y(F_SEPIA,"Sepia","Colour",0,{"Amount",0,100,100}) \
  Y(F_GRAIN,"Film grain","Detail/Noise",0,{"Amount",0,100,20},{"Colour",0,100},{"Seed",0,100,31,'n'}) \
  Y(F_MOSAIC,"Mosaic","Pixelate",0,{"Width",1,96,12,'p'},{"Height",1,96,12,'p'}) \
  Y(F_HALFTONE,"Halftone","Stylise",0,{"Size",1,64,8,'p'},{"Angle",-180,180,30,'d'},{"Contrast",0,100,40}) \
  Y(F_DITHER,"Dither","Stylise",0,{"Levels",2,16,2,'n'},{"Strength",0,100,100},{"Colour",0,100,100}) \
  Y(F_MOTION,"Motion blur","Blur/Movement",0,{"Length",0,160,16,'p'},{"Angle",-180,180,0,'d'}) \
  Y(F_RADIAL,"Zoom blur","Blur/Movement",0,{"Zoom",0,100,20},{"Centre X",-100,100},{"Centre Y",-100,100}) \
  Y(F_BLOOM,"Bloom","Light and tone",0,{"Radius",0,60,12,'r'},{"Strength",0,100,50},{"Threshold",0,255,170,'n'}) \
  Y(F_UNSHARP,"Unsharp mask","Detail",0,{"Amount",0,100,40},{"Radius",0,20,2,'r'},{"Threshold",0,255,3,'n'}) \
  Y(F_MEDIAN,"Median","Detail",0,{"Radius",1,6,2,'p'},{"Strength",0,100,100}) \
  Y(F_EDGES,"Find edges","Detail",0,{"Strength",0,100,80},{"Invert",0,100},{"Colour",0,100}) \
  Y(F_EMBOSS,"Emboss","Stylise",0,{"Height",0,100,60},{"Angle",-180,180,45,'d'},{"Colour",0,100}) \
  Y(F_STROKE,"Object outline","Object",0,{"Size",1,64,4,'p'},{"Opacity",0,100,100},{"Inside",0,1,0,'b'}) \
  Y(F_SHADOW,"Drop shadow","Object",0,{"Offset X",-120,120,5,'p'},{"Offset Y",-120,120,5,'p'},{"Radius",0,60,4,'r'}) \
  Y(F_SWIRL,"Swirl","Distort",0,{"Angle",-720,720,130,'d'},{"Radius",0,100,80},{"Falloff",0,100,50}) \
  Y(F_RIPPLE,"Ripple","Distort",0,{"Amplitude",0,80,8,'r'},{"Wavelength",1,300,48,'p'},{"Phase",-180,180,0,'d'}) \
  Y(F_CA,"Chromatic aberration","Distort",0,{"Distance",0,80,5,'r'},{"Angle",-180,180,0,'d'}) \
  Y(F_VIGNETTE,"Vignette","Light and tone",0,{"Strength",-100,100,45},{"Radius",0,100,60},{"Softness",0,100,50})
#define U_FCMD(k,n,g,h,...) X(FILTER,k,I_##k,n "...",h,h?2:0,!VEC&&r_editable(),u_dialog(DLG_FILT,k))
static int u_flast=-1;
static void u_frepeat(void);
#define U_CMDS(X) \
  X(FILE, NEW, I_RASTER, "New...", 'n', 2, 1, u_dialog(DLG_NEW, 0)) \
  X(FILE, OPEN, I_FOLDER, "Open...", 'o', 2, 1, file_pick(0)) \
  X(FILE, IMPORT, I_IMPORT, "Import layers and assets...", 'o', 3, 1, u_dialog(DLG_IMPORT, 0)) \
  X(FILE, PLACE, I_LAYERS, "Place as editable group...", 'i', 3, 1, file_pick(7)) \
  X(FILE, SAVE, I_SAVE, "-Save project", 's', 2, 1, u_save()) \
  X(FILE, SAVEAS, I_SAVEAS, "Save project as...", 's', 3, 1, u_dialog(DLG_SAVE, 0)) \
  X(FILE, EXPORT, I_EXPORT, "Export...", 'e', 2, 1, u_dialog(DLG_EXPORT, 0)) \
  X(EDIT, UNDO, I_UNDO, "Undo", 'z', 2, r_pos || r_op.k, u_undo(0)) \
  X(EDIT, REDO, I_REDO, "Redo", 'y', 2, r_pos < r_top, u_undo(1)) \
  X(EDIT, CUT, I_CUT, "-Cut", 'x', 2, 1, VEC ? vec_copy(1) : pix_copy(1)) \
  X(EDIT, COPY, I_DUP, "Copy", 'c', 2, 1, VEC ? vec_copy(0) : pix_copy(0)) \
  X(EDIT, MERGED, I_MERGED, "Copy merged", 'c', 3, 1, pix_visible(1)) \
  X(EDIT, PASTE, I_PASTE, "Paste", 'v', 2, 1, VEC ? vec_paste() : pix_paste()) \
  X(EDIT, DELETE, I_CLEAR, "Delete", K_DEL, 0, 1, VEC ? (void)vec_key(K_DEL, 0) : lay_clear()) \
  X(EDIT, ALL, T_RECTSEL, "-Select all", 'a', 2, 1, VEC ? vec_selall(1) : sel_all()) \
  X(EDIT, NONE, I_DESEL, "Deselect", 'd', 2, 1, (vec_selall(0), sel_none())) \
  X(EDIT, INVERT, I_INVERT, "Invert selection", 'i', 2, 1, sel_invert()) \
  X(EDIT, GROW, I_GROW, "Expand selection", 0, 0, !!D.sel, sel_grow(1)) \
  X(EDIT, SHRINK, I_SHRINK, "Contract selection", 0, 0, !!D.sel, sel_grow(-1)) \
  X(EDIT, SELLAY, I_SELLAY, "Select layer opacity", 0, 0, 1, sel_from_layer()) \
  X(EDIT, XFORM, I_XFORM, "-Free transform", 't', 2, 1, u_tool(VEC ? T_ARROW : T_MOVE)) \
  X(CANVAS, RESIZE, I_CANVAS, "Canvas size...", 0, 0, 1, u_dialog(DLG_SIZE, 0)) \
  X(CANVAS, CROP, I_CROP, "Crop to selection", 0, 0, !!D.sel, (doc_crop(), u_zoom(0))) \
  X(CANVAS, CFLIPH, I_CFLIPH, "-Flip horizontally", 0, 0, 1, doc_flip(0)) \
  X(CANVAS, CFLIPV, I_CFLIPV, "Flip vertically", 0, 0, 1, doc_flip(1)) \
  X(CANVAS, CROTR, I_CROTR, "Rotate 90\302\260 right", 0, 0, 1, (doc_rot90(1), u_zoom(0))) \
  X(CANVAS, CROTL, I_CROTL, "Rotate 90\302\260 left", 0, 0, 1, (doc_rot90(-1), u_zoom(0))) \
  X(LAYER, LNEW, I_RASTER, "New layer", 'n', 3, 1, lay_add(L_RASTER)) \
  X(LAYER, LVEC, I_VECTOR, "New linework layer", 'l', 3, 1, lay_add(L_VECTOR)) \
  X(LAYER, LFOLD, I_NEWFOLD, "New folder", 0, 0, 1, lay_add(L_FOLDER)) \
  X(LAYER, LDUP, I_DUP, "Duplicate", 'j', 2, 1, lay_dup()) \
  X(LAYER, RENAME, T_TEXT, "Rename layer...", K_F1+1, 1, 1, u_dialog(DLG_RENAME,0)) \
  X(LAYER, LSHOW, I_EYE, "Visible", 0, 0, 1+LY.vis, (undo_push(), LY.vis^=1, dirty_all())) \
  X(LAYER, LLOCK, I_LOCK, "Locked", 0, 0, 1+LY.lock, (undo_push(), LY.lock^=1)) \
  X(LAYER, LCLIP, I_LCLIP, "Clip to layer below", 0, 0, 1+LY.clip, (undo_push(), LY.clip^=1, dirty_all())) \
  X(LAYER, LTRANS, I_TRANSFER, "-Transfer down", 0, 0, D.lay > 0, lay_transfer()) \
  X(LAYER, LMERGE, I_MERGE, "Merge down", 'e', 3, D.lay > 0, lay_merge()) \
  X(LAYER, LFLAT, I_LFLAT, "Flatten image", 0, 0, CS.nl > 1, lay_flatten()) \
  X(LAYER, LRAST, I_LRAST, "Rasterise", 0, 0, VEC, lay_rasterize()) \
  X(LAYER, LFLIPH, I_CFLIPH, "-Flip horizontally", 0, 0, 1, lay_flip(0)) \
  X(LAYER, LFLIPV, I_CFLIPV, "Flip vertically", 0, 0, 1, lay_flip(1)) \
  X(LAYER, MSET, I_MASK, "-Add or replace mask", 0, 0, !LY.lock, lay_mask(MASK_SET)) \
  X(LAYER, MEDIT, I_MEDIT, "Edit mask", 0, 0, LY.mask ? 1 + !!LY.medit : 0, lay_mask(MASK_EDIT)) \
  X(LAYER, MSEL, I_MSEL, "Select from mask", 0, 0, !!LY.mask, lay_mask(MASK_SELECT)) \
  X(LAYER, MINVERT, I_MINVERT, "Invert mask", 0, 0, LY.mask && !LY.lock, lay_mask(MASK_INVERT)) \
  X(LAYER, MTOGGLE, I_MTOGGLE, "Disable mask", 0, 0, LY.mask && !LY.lock ? 1 + !!LY.mhide : 0, lay_mask(MASK_TOGGLE)) \
  X(LAYER, MAPPLY, I_MAPPLY, "Apply mask to pixels", 0, 0, LY.mask && !LY.lock, lay_mask(MASK_APPLY)) \
  X(LAYER, MDROP, I_MDROP, "Remove mask", 0, 0, LY.mask && !LY.lock, lay_mask(MASK_DROP)) \
  X(LAYER, LCLEAR, I_CLEAR, "-Clear", 0, 0, 1, lay_clear()) \
  X(LAYER, LDEL, I_TRASH, "Delete layer", 0, 0, CS.nl > 1, lay_del()) \
  BASE_FILTERS(U_FCMD) \
  X(FILTER,FREPEAT,I_REDO,"-Repeat last filter",'f',2,u_flast>=0&&!VEC&&r_editable(),u_frepeat()) \
  X(FILTER,FEDIT,I_SLIDERS,"Edit last filter...",'f',3,u_flast>=0&&!VEC&&r_editable(),u_dialog(DLG_FILT,u_flast)) \
  X(MODIFY, SYM, I_LIB, "Convert to symbol", K_F1 + 7, 0, 1, sym_convert()) \
  X(MODIFY, GROUP, I_GROUP, "Group", 'g', 2, VEC, vec_group()) \
  X(MODIFY, BREAK, I_BREAK, "Break apart", 'b', 2, VEC, vec_break()) \
  X(MODIFY, FRONT, I_FRONT, "-Bring to front", K_UP, 3, VEC, vec_order(2)) \
  X(MODIFY, FORW, I_FORW, "Bring forward", K_UP, 2, VEC, vec_order(1)) \
  X(MODIFY, BACKW, I_BACKW, "Send backward", K_DOWN, 2, VEC, vec_order(-1)) \
  X(MODIFY, BACK, I_BACK, "Send to back", K_DOWN, 3, VEC, vec_order(-2)) \
  X(MODIFY, SMOOTH, I_SMOOTH, "-Smooth", 0, 0, VEC, vec_smooth()) \
  X(MODIFY, STRAIGHT, I_STRAIGHT, "Straighten", 0, 0, VEC, vec_straighten()) \
  X(MODIFY, UNION, I_UNION, "-Union", 0, 0, VEC && f_pathstate(F_UNION), vec_path(F_UNION)) \
  X(MODIFY, PUNCH, I_PUNCH, "Punch", 0, 0, VEC && f_pathstate(F_PUNCH), vec_path(F_PUNCH)) \
  X(MODIFY, SECT, I_SECT, "Intersect", 0, 0, VEC && f_pathstate(F_INTERSECT), vec_path(F_INTERSECT)) \
  X(MODIFY, ALEFT, I_ALEFT, "-Align left", 0, 0, VEC, vec_align(0)) \
  X(MODIFY, ACENT, I_ACENT, "Align centre", 0, 0, VEC, vec_align(1)) \
  X(MODIFY, ARIGHT, I_ARIGHT, "Align right", 0, 0, VEC, vec_align(2)) \
  X(MODIFY, ATOP, I_ATOP, "Align top", 0, 0, VEC, vec_align(3)) \
  X(MODIFY, AMID, I_AMID, "Align middle", 0, 0, VEC, vec_align(4)) \
  X(MODIFY, ABOT, I_ABOT, "Align bottom", 0, 0, VEC, vec_align(5)) \
  X(MODIFY, DISTH, I_DISTH, "Distribute horizontally", 0, 0, VEC, vec_align(6)) \
  X(MODIFY, DISTV, I_DISTV, "Distribute vertically", 0, 0, VEC, vec_align(7)) \
  X(MODIFY, CLEARSTYLE, I_UNDO, "-Reset style", 0, 0, 1, u_resetstyle()) \
  X(PIXEL, PSTUDIO, I_GRID, "Pixel art workspace", K_F1 + 8, 0, 1 + PIXMODE, u_space(PIXMODE ? 0 : U_PIXEL)) \
  X(PIXEL, PNEW, I_SPRITE, "New sprite...", 'n', 6, 1, u_dialog(DLG_NEW, 1)) \
  X(PIXEL, PPIX, T_PENCIL, "-1 px pencil", '1', 0, 1, u_pxpen(T_PENCIL)) \
  X(PIXEL, PERASE, T_ERASER, "1 px eraser", '2', 0, 1, u_pxpen(T_ERASER)) \
  X(PIXEL, PPERF, I_PPERF, "Pixel-perfect strokes", 0, 0, 1 + A.pixelperfect, A.pixelperfect ^= 1) \
  X(PIXEL, PINK, I_PALETTE, "-Indexed palette", 0, 0, 1, u_pixelpanel()) \
  X(PIXEL, PPREV, I_PPREV, "Previous colour", '[', 2, 1, u_nextink(-1)) \
  X(PIXEL, PNEXT, I_PNEXT, "Next colour", ']', 2, 1, u_nextink(1)) \
  X(PIXEL, PMAP, I_PMAP, "Map layer to palette...", 0, 0, LY.kind == L_RASTER && !LY.lock, u_dialog(DLG_MAP,0)) \
  X(PIXEL, PTILE, I_GUIDES, "-Tile grid", 'g', 4, 1 + !!ui.o.tile, ui.o.tile ^= 1) \
  X(PIXEL, PWRAP, I_PWRAP, "Wrap and repeat", 'w', 4, 1 + !!A.wrap, A.wrap = A.wrap ? 0 : 3) \
  X(PIXEL, PGRID, I_GUIDES, "Grid and tiling...", 0, 0, 1, u_dialog(DLG_TILE,0)) \
  X(PIXEL, PSLICE, I_CROP, "-Slice into frames...", 0, 0, !D.cur, u_dialog(DLG_SLICE,0)) \
  X(PIXEL, PSHEET, I_SHEET, "Export sprite sheet...", 0, 0, !D.cur, u_sheetexport()) \
  X(TIME, FRAME, I_NEWFRAME, "Insert frame", K_F1 + 4, 0, 1, tl_insert()) \
  X(TIME, REMOVE, I_REMOVE, "Remove frame", K_F1 + 4, 1, 1, tl_remove()) \
  X(TIME, KEY, I_KEY, "-Insert keyframe", K_F1 + 5, 0, 1, tl_key()) \
  X(TIME, BLANK, I_BLANK, "Insert blank keyframe", K_F1 + 6, 0, 1, tl_blank()) \
  X(TIME, UNKEY, I_UNKEY, "Clear keyframe", K_F1 + 5, 1, 1, tl_clear()) \
  X(TIME, MOTION, I_TWEENPLAY, "-Create motion tween", 0, 0, 1, tl_tween(TW_MOTION)) \
  X(TIME, SHAPE, I_SHAPE, "Create shape tween", 0, 0, VEC, tl_tween(TW_SHAPE)) \
  X(TIME, UNTWEEN, I_UNTWEEN, "Remove tween", 0, 0, 1, tl_tween(TW_NONE)) \
  X(TIME, FCUT, I_FCUT, "-Cut frames", 'x', 6, 1, tl_copy(1)) \
  X(TIME, FCOPY, I_FCOPY, "Copy frames", 'c', 6, 1, tl_copy(0)) \
  X(TIME, FPASTE, I_FPASTE, "Paste frames", 'v', 6, 1, tl_paste()) \
  X(TIME, FREV, I_FREV, "Reverse frames", 0, 0, 1, tl_reverse()) \
  X(TIME, DURATION, I_CLOCK, "-Frame duration...", 0, 0, !D.cur, u_dialog(DLG_DURATION,D.f)) \
  X(TIME, TAG, I_TAG, "Frame tags...", 0, 0, !D.cur, u_dialog(DLG_TAG,-2)) \
  X(TIME, PLAY, I_PLAY, "-Play", K_ENTER, 0, 1 + !!A.play, u_play(!A.play)) \
  X(TIME, FIRST, I_FIRST, "First frame", K_HOME, 0, 1, tl_goto(0)) \
  X(TIME, PREV, I_PREV, "Previous frame", ',', 0, 1, tl_goto(MAX(0, D.f - 1))) \
  X(TIME, NEXT, I_NEXT, "Next frame", '.', 0, 1, tl_goto(MIN(CS.nf - 1, D.f + 1))) \
  X(TIME, LAST, I_LAST, "Last frame", K_END, 0, 1, tl_goto(CS.nf - 1)) \
  X(TIME, LOOP, I_LOOP, "Loop playback", 0, 0, 1 + !!A.loop, A.loop = !A.loop) \
  X(TIME, ONION, I_ONION, "Onion skin", 'o', 4, 1 + !!A.onion, A.onion = !A.onion * u_anim.depth) \
  X(TIME, SKIN, I_SLIDERS, "Onion skin settings...", 0, 0, 1, u_dialog(DLG_SKIN,0)) \
  X(TIME, PLAYTAG, I_TAGPLAY, "Play tag...", 0, 0, timeline_tags()>0, u_picktag(((R){ui.w/2-DP(88),ui.h/3,ui.w/2+DP(88),ui.h/3}))) \
  X(VIEW, ZIN, I_ZOOMIN, "Zoom in", '=', 0, 1, u_step(1)) \
  X(VIEW, ZOUT, I_ZOOMOUT, "Zoom out", '-', 0, 1, u_step(-1)) \
  X(VIEW, Z100, I_Z100, "Actual pixels", '1', 2, 1, u_zoom(1)) \
  X(VIEW, ZFIT, I_FIT, "Fit to window", '0', 0, 1, u_zoom(0)) \
  X(VIEW, VFLIP, I_FLIP, "-Flip view", 'h', 0, 1 + ui.flip, (ui.flip = !ui.flip, ui.rot = -ui.rot)) \
  X(VIEW, VLEFT, I_CROTL, "Rotate view left", K_PGUP, 0, 1, u_look((ui.cv.x0 + ui.cv.x1) / 2.f, (ui.cv.y0 + ui.cv.y1) / 2.f, 0, 0, 1, -.2617994f)) \
  X(VIEW, VRIGHT, I_CROTR, "Rotate view right", K_PGDN, 0, 1, u_look((ui.cv.x0 + ui.cv.x1) / 2.f, (ui.cv.y0 + ui.cv.y1) / 2.f, 0, 0, 1, .2617994f)) \
  X(VIEW, VZERO, I_VZERO, "Reset rotation", '3', 0, ui.rot != 0, ui.rot = 0) \
  X(VIEW, GRID, I_GRID, "-Pixel grid", 'g', 3, 1 + ui.o.grid, if ((ui.o.grid ^= 1) && ui.z < 6) toast("Pixel grid appears at 600% and up")) \
  X(VIEW, RULER, I_RULER, "Rulers and guides", K_F1 + 3, 0, 1 + ui.o.ruler, ui.o.ruler ^= 1) \
  X(VIEW, CLEAR, I_GUIDECLEAR, "Clear guides", 0, 0, ui.ng[0] || ui.ng[1], ui.ng[0] = ui.ng[1] = 0) \
  X(VIEW, SNAP, I_SNAP, "Hold to snap shapes", 0, 0, 1 + !!A.snap, A.snap = !A.snap) \
  X(VIEW, LAYOUT, I_SLIDERS, "-Workspace settings...", ',', 2, 1, u_dialog(DLG_LAYOUT, 0)) \
  X(VIEW, PEN, I_INPUT, "Input settings...", ',', 3, 1, u_dialog(DLG_PEN, 0)) \
  X(VIEW, TOUCH, I_TOUCH, "Touch layout", 0, 0, 1 + ui.big, (ui.o.touch = ui.big ? 2 : 1, u_layout())) \
  X(VIEW, LEFTY, I_LEFTY, "Left-handed layout", 0, 0, 1 + !!ui.o.lefty, ui.o.lefty = !ui.o.lefty) \
  X(VIEW, PALL, I_PALL, "-Show interface", K_TAB, 0, 1 + !(ui.o.hide & HIDE_ALL), (ui.o.hide ^= HIDE_ALL, ui.fly = ui.sheet = 0)) \
  X(VIEW, PLEFT, I_LAYERS, "Layers", 0, 0, 1+dk_on(DK_LAYERS), dk_toggle(DK_LAYERS)) \
  X(VIEW, PMID, T_BRUSH, "Tools", 0, 0, 1+dk_on(DK_TOOLS), dk_toggle(DK_TOOLS)) \
  X(VIEW, PTIME, I_FILM, "Timeline", K_F1 + 1, 0, 1+u_istime(), u_timeline()) \
  X(VIEW, PNAV, T_ZOOM, "Navigator", 0, 0, 1+dk_on(DK_NAV), dk_toggle(DK_NAV)) \
  X(VIEW, PDOCK, I_BRUSHES, "Brushes", K_F1 + 2, 2, 1+dk_on(DK_BRUSH), dk_toggle(DK_BRUSH)) \
  X(VIEW, LBRUSH, I_LBRUSH, "-Brush library", K_F1 + 4, 2, 1 + (ui.fly == LB_BRUSH + 1), u_fly(LB_BRUSH)) \
  X(VIEW, LCOLOR, I_LCOLOR, "Swatch library", K_F1 + 5, 2, 1 + (ui.fly == LB_COLOR + 1), u_fly(LB_COLOR)) \
  X(VIEW, LGRAD, I_LGRAD, "Gradient library", 0, 0, 1 + (ui.fly == LB_GRAD + 1), u_fly(LB_GRAD)) \
  X(VIEW, LGRAIN, I_LGRAIN, "Texture library", 0, 0, 1 + (ui.fly == LB_GRAIN + 1), u_fly(LB_GRAIN)) \
  X(VIEW, LSTYLE, I_LSTYLE, "Style library", 0, 0, 1 + (ui.fly == LB_STYLE + 1), u_fly(LB_STYLE)) \
  X(VIEW, RESET, I_RESET, "-Reset workspace", 0, 0, 1, u_reset()) \
  X(HELP, KEYS, I_KBD, "Keyboard shortcuts", K_F1, 0, 1, u_dialog(DLG_KEYS, 0)) \
  X(HELP, OFFLINE, I_DOWNLOAD, "Install or download...", 0, 0, !!offline_copy, u_dialog(DLG_OFFLINE,0)) \
  X(HELP, LICENCE, I_LICENCE, "Open source licences", 0, 0, 1, app_licence()) \
  X(HELP, ABOUT, I_ABOUT, "About Paint", 0, 0, 1, u_dialog(DLG_ABOUT, 0)) \
  X(N, SWAP, I_SWAP, "Swap colours", 'x', 0, 1, u_swap()) \
  X(N, SMALLER, I_SMALLER, "Smaller brush", '[', 0, 1, u_resize(-1)) \
  X(N, LARGER, I_LARGER, "Larger brush", ']', 0, 1, u_resize(1)) \
  X(FILE, CLOSE, I_CLOSE, "-Close document", 'w', 2, tab_count()>1 || doc_modified() || *A.file, u_closedoc(tab_index())) \
  X(FILE, REOPEN, I_RESET, "Reopen closed", 't', 3, tab_reopen(0), tab_reopen(1)) \
  X(FILE, DUPDOC, I_DUP, "-Duplicate document", 'd', 3, 1, tab_duplicate()) \
  X(FILE, SWDOC, I_DOCS, "Switch document...", 0, 0, tab_count()>1, u_tabpick(((R){ui.cv.x0,ui.cv.y0,ui.cv.x0+DP(185),ui.cv.y0}))) \
  X(FILE, PREVDOC, I_PREV, "Previous document", K_TAB, 3, tab_count()>1, u_selectdoc((tab_index()+tab_count()-1)%tab_count())) \
  X(FILE, NEXTDOC, I_NEXT, "Next document", K_TAB, 2, tab_count()>1, u_selectdoc((tab_index()+1)%tab_count())) \
  X(MODIFY, OUTLINE, I_OUTLINE, "-Outline stroke", 0, 0, VEC && f_haspens(0), vec_inkpath(0)) \
  X(MODIFY, UNIFORM, T_LINE, "Uniform width", 0, 0, VEC && f_haspens(1), vec_inkpath(1)) \
  X(MODIFY, PATHXOR, I_PATHXOR, "Exclude overlap", 0, 0, VEC ? f_pathstate(F_XOR) : 0, vec_path(F_XOR)) \
  X(MODIFY, PATHJOIN, I_PATHJOIN, "Join ends", 0, 0, VEC ? f_pathstate(F_JOIN) : 0, vec_path(F_JOIN)) \
  X(MODIFY, PATHCOMPOUND, I_PATHCOMPOUND, "Make compound path", 0, 0, VEC ? f_pathstate(F_COMPOUND) : 0, vec_path(F_COMPOUND)) \
  X(MODIFY, PATHSEPARATE, I_PATHSEPARATE, "Separate subpaths", 0, 0, VEC ? f_pathstate(F_SEPARATE) : 0, vec_path(F_SEPARATE)) \
  X(MODIFY, PATHREVERSE, I_PATHREVERSE, "Reverse direction", 0, 0, VEC ? f_pathstate(F_REVERSE) : 0, vec_path(F_REVERSE)) \
  X(MODIFY, PATHCLOSE, I_PATHCLOSE, "Close path", 0, 0, VEC ? f_pathstate(F_CLOSE) : 0, vec_path(F_CLOSE)) \
  X(MODIFY, PATHOPEN, I_PATHOPEN, "Open path", 0, 0, VEC ? f_pathstate(F_OPEN) : 0, vec_path(F_OPEN)) \
  X(MODIFY, PATHWIND, I_PATHWIND, "Nonzero fill", 0, 0, VEC ? f_pathstate(F_WIND) : 0, vec_path(F_WIND)) \
  X(FILTER, ADJUST, I_SLIDERS, "-Layer adjustments...", 0, 0, !VEC&&r_editable(), u_dialog(DLG_FILT,-1)) \
  X(FILTER, BAKE, I_MERGE, "Apply adjustments to pixels", 0, 0, LY.nfx&&r_editable(), fx_apply_layer()) \
  X(EDIT, MARQUEE, T_RECTSEL, "Next marquee shape", 'm', 1, 1, (u_selshape(T_RECTSEL,(A.marquee+1)%SEL_N),toast(u_marquees[A.marquee]))) \
  X(EDIT, POLYGON, I_POLYGON, "Polygon lasso", 'p', 1, 1+(A.tool==T_LASSO && A.polygon), u_selshape(T_LASSO,A.tool!=T_LASSO || !A.polygon)) \
  X(EDIT, RESELECT, I_RESELECT, "Reselect", 'a', 1, !!r_previous(), sel_restore()) \
  X(EDIT, REFINE, I_REFINE, "Refine selection...", 'e', 1, !!D.sel, u_dialog(DLG_REFINE,0)) \
  X(EDIT, FILL, T_BUCKET, "Fill...", K_DEL, 1, r_canfill(), u_dialog(DLG_FILL,0)) \
  X(EDIT, FILLFG, I_FILLFG, "Fill with foreground", K_DEL, 4, r_canfill(), r_solid(0)) \
  X(EDIT, FILLBG, I_FILLBG, "Fill with background", K_DEL, 2, r_canfill(), r_solid(1)) \
  X(EDIT, DEFINE, I_PIXELSET, "Define pattern", 0, 0, 1, l_capture(6)) \
  X(VIEW, PCOLOR, I_PALETTE, "Colour", 0, 0, 1+dk_on(DK_COLOR), dk_toggle(DK_COLOR)) \
  X(VIEW, POPTIONS, I_SLIDERS, "Tool settings", 0, 0, 1+dk_on(DK_OPTIONS), dk_toggle(DK_OPTIONS)) \
  X(VIEW, PSWATCH, I_SWATCHES, "Swatches", 0, 0, 1+dk_on(DK_SWATCH), dk_toggle(DK_SWATCH)) \
  X(VIEW, PGRAD, T_GRAD, "Gradients", 0, 0, 1+dk_on(DK_GRAD), dk_toggle(DK_GRAD)) \
  X(VIEW, PTEXTURE, I_LGRAIN, "Textures", 0, 0, 1+dk_on(DK_TEXTURE), dk_toggle(DK_TEXTURE)) \
  X(VIEW, PSTYLE, I_LSTYLE, "Styles", 0, 0, 1+dk_on(DK_STYLE), dk_toggle(DK_STYLE)) \
  X(VIEW, PPROPS, I_PROPS, "Properties", 0, 0, 1+dk_on(DK_PROPS), dk_toggle(DK_PROPS)) \
  X(VIEW, PSYMBOLS, I_SYMBOL, "Symbols", 0, 0, 1+dk_on(DK_SYMBOLS), dk_toggle(DK_SYMBOLS)) \
  X(VIEW, PPALETTE, I_PIXELSET, "Pixel palette", 0, 0, 1+dk_on(DK_PALETTE), dk_toggle(DK_PALETTE)) \
  X(VIEW, PRESET, I_RESET, "-Reset panel layout", 0, 0, 1, dk_restore()) \
  X(LAYER,EFFECTS,I_SLIDERS,"Layer style...",0,0,!LY.lock,u_dialog(DLG_STYLE,0)) \
  X(LAYER,FXBEVEL,I_F_EMBOSS,"-Bevel and emboss...",0,0,LY.lock?0:1+!!(LY.style && LY.style->e[LS_BEVEL].on),u_dialog(DLG_STYLE,1+LS_BEVEL)) \
  X(LAYER,FXSTROKE,I_F_STROKE,"Stroke...",0,0,LY.lock?0:1+!!(LY.style && LY.style->e[LS_STROKE].on),u_dialog(DLG_STYLE,1+LS_STROKE)) \
  X(LAYER,FXSHADOW,I_F_VIGNETTE,"Inner shadow...",0,0,LY.lock?0:1+!!(LY.style && LY.style->e[LS_SHADOW].on),u_dialog(DLG_STYLE,1+LS_SHADOW)) \
  X(LAYER,FXINNER,I_F_RADIAL,"Inner glow...",0,0,LY.lock?0:1+!!(LY.style && LY.style->e[LS_INNER].on),u_dialog(DLG_STYLE,1+LS_INNER)) \
  X(LAYER,FXSATIN,I_SHADES,"Satin...",0,0,LY.lock?0:1+!!(LY.style && LY.style->e[LS_SATIN].on),u_dialog(DLG_STYLE,1+LS_SATIN)) \
  X(LAYER,FXCOLOR,I_LCOLOR,"Colour overlay...",0,0,LY.lock?0:1+!!(LY.style && LY.style->e[LS_COLOR].on),u_dialog(DLG_STYLE,1+LS_COLOR)) \
  X(LAYER,FXGRADIENT,I_LGRAD,"Gradient overlay...",0,0,LY.lock?0:1+!!(LY.style && LY.style->e[LS_GRADIENT].on),u_dialog(DLG_STYLE,1+LS_GRADIENT)) \
  X(LAYER,FXPATTERN,I_LGRAIN,"Pattern overlay...",0,0,LY.lock?0:1+!!(LY.style && LY.style->e[LS_PATTERN].on),u_dialog(DLG_STYLE,1+LS_PATTERN)) \
  X(LAYER,FXOUTER,I_F_BLOOM,"Outer glow...",0,0,LY.lock?0:1+!!(LY.style && LY.style->e[LS_OUTER].on),u_dialog(DLG_STYLE,1+LS_OUTER)) \
  X(LAYER,FXDROP,I_F_SHADOW,"Drop shadow...",0,0,LY.lock?0:1+!!(LY.style && LY.style->e[LS_DROP].on),u_dialog(DLG_STYLE,1+LS_DROP)) \
  X(LAYER,SCOPY,I_DUP,"-Copy layer style",0,0,!!LY.style,su_copy()) \
  X(LAYER,SPASTE,I_PASTE,"Paste layer style",0,0,su_copied&&!LY.lock,su_paste()) \
  X(LAYER,SCLEAR,I_TRASH,"Clear layer style",0,0,LY.style&&!LY.lock,su_clear()) \
  X(LAYER,PMNEW,I_VECTOR,"Draw path mask",0,0,path_can(PM_NEW),path_mask(PM_NEW)) \
  X(LAYER,PMSET,I_MASK,"Mask with selected paths",0,0,path_can(PM_SET),path_mask(PM_SET)) \
  X(LAYER,PMBELOW,I_LCLIP,"Mask layer below",0,0,path_can(PM_BELOW),path_mask(PM_BELOW)) \
  X(LAYER,PMEDIT,I_MEDIT,"-Edit path mask",0,0,path_can(PM_EDIT)?1+!!LY.pedit:0,path_mask(PM_EDIT)) \
  X(LAYER,PMTOGGLE,I_MTOGGLE,"Disable path mask",0,0,path_can(PM_TOGGLE)?1+!!LY.phide:0,path_mask(PM_TOGGLE)) \
  X(LAYER,PMINVERT,I_MINVERT,"Invert path mask",0,0,path_can(PM_INVERT)?1+!!LY.pinvert:0,path_mask(PM_INVERT)) \
  X(LAYER,PMSELECT,I_MSEL,"Select masked area",0,0,path_can(PM_SELECT),path_mask(PM_SELECT)) \
  X(LAYER,PMRASTER,I_LRAST,"-Convert to pixel mask",0,0,path_can(PM_RASTER),path_mask(PM_RASTER)) \
  X(LAYER,PMAPPLY,I_MAPPLY,"Apply path mask",0,0,path_can(PM_APPLY),path_mask(PM_APPLY)) \
  X(LAYER,PMDROP,I_MDROP,"Remove path mask",0,0,path_can(PM_DROP),path_mask(PM_DROP)) \
  X(MODIFY,ONCURVE,T_TEXT,"Type on curve",0,0,u_can_curve(),u_oncurve()) \
  X(MODIFY,LINEDLG,T_LINE,"Line settings...",0,0,1,u_dialog(DLG_LINE,0)) \
  X(FILTER,GALLERY,I_GALLERY,"Filter gallery...",'f',5,!VEC&&r_editable(),u_dialog(DLG_FILT,-2)) \
  EXTRA_FILTERS(U_FCMD) \
  X(CANVAS,SEAMS,I_SEAMS,"Content-aware scale...",0,0,seam_ready(),u_dialog(DLG_SEAMS,0)) \
  X(FILTER,LIQUIFY,I_LIQUIFY,"Liquify...",'x',3,!VEC&&r_editable(),u_dialog(DLG_WARP,0)) \
  X(FILTER,GRIDWARP,I_GRIDWARP,"Grid warp...",0,0,!VEC&&r_editable(),u_dialog(DLG_WARP,1)) \
  X(FILTER,PLANE,I_PLANE,"Vanishing point...",0,0,!VEC&&r_editable(),u_dialog(DLG_PLANE,0)) \
  X(FILTER,LENS,I_LENS,"Adaptive wide angle...",0,0,!VEC&&r_editable(),u_dialog(DLG_LENS,0)) \
  X(LAYER,VISIBLE,I_MERGED,"New layer from visible",'e',7,1,pix_visible(0))
#define X(m, id, ...) UC_##id,
enum { U_CMDS(X) UC_N };
#undef X
#define X(m, id, icon, label, key, mods, ...) {MN_##m, mods, icon, key, label},
static const struct { u8 menu, mods; short icon, key; const char *label; } u_cmds[] = { U_CMDS(X) };
#undef X
#define X(m, id, icon, label, key, mods, state, ...) case UC_##id: return state;
static int u_state(int c) { switch (c) { U_CMDS(X) } return 0; }
#undef X
#define X(m, id, icon, label, key, mods, state, ...) case UC_##id: __VA_ARGS__; break;
static void u_do(int c) {
  if (!u_state(c)) return;
  int m = u_cmds[c].menu;
  if (F.live==T_TEXT && f_live() && c>=UC_CUT && c<=UC_ALL && c!=UC_MERGED) {
    vec_key(u_cmds[c].key,u_cmds[c].mods);return;
  }
  if ((m <= MN_MODIFY || m == MN_PIXEL || (m == MN_TIME && (c < UC_PLAY || (c>=UC_FIRST && c<=UC_LAST) || c==UC_SKIN))) && (c!=UC_CLEARSTYLE || !F.live)) u_before();
  if (m == MN_TIME && c <= UC_FREV && !u_istime()) u_timeline();
  if ((c == UC_KEY || c == UC_BLANK || c == UC_FRAME) && ui.cue >= CS.nf) {
    int from=CS.nf, to=MIN(ui.cue,999999); ui.cue=0;
    if (f_tl()) { if (c != UC_FRAME) f_insert(&LY, to, c == UC_BLANK); CS.nf = to + 1, timeline_splice(from,CS.nf-from), tl_goto(to); }
    return;
  }
  ui.cue = 0;
  switch (c) { U_CMDS(X) }
  if (ui.reflow) u_layout();
  ui.wake = 1, ui.prefms = ui.ms + 1300;
}
#undef X
static const char *u_label(int c) { return u_cmds[c].label + (*u_cmds[c].label == '-'); }
static u16 u_keys[UC_N + T_N];
static const char *u_keyname(int k, int m) {
  static const char *const n[] = {"Left", "Right", "Up", "Down", "Home", "End", "PgUp", "PgDn"};
  return !k ? "" : u_f("%s%s%s%s", m & 2 ? u_apple?"Cmd+":"Ctrl+" : "", m & 1 ? "Shift+" : "", m & 4 ? u_apple?"Option+":"Alt+" : "", k >= K_F1 ? u_f("F%d", k - K_F1 + 1) : k >= K_LEFT ? n[k - K_LEFT] : k == K_DEL ? "Del" : k == K_TAB ? "Tab" : k == K_ENTER ? "Enter" : k == ' ' ? "Space" : u_f("%c", k >= 'a' && k <= 'z' ? k - 32 : k));
}
static const char *u_chord(int i) { return u_keyname(u_keys[i] & 511, u_keys[i] >> 9); }
static void u_actionmenu(int i);
static int u_cbtn(R r, int c, int st) {
  int s = u_state(c), f = u_tip(u_btn(r, u_cmds[c].icon, 0, st | (s ? 0 : OFF) | (s == 2 ? ON : 0)), u_f(u_keys[c] ? "%s  (%s)" : "%s", u_label(c), u_chord(c)));
  if (f & W_CLICK) ui.cmd = c + 1;
  if (f & W_RIGHT) u_actionmenu(c);
  return f;
}

static const struct { const char *name, *hint; int key; } u_tools[T_N] = {
  {"Pencil", "Draw crisp lines. Shift joins to the last stroke", 'n'}, {"Airbrush", "Spray soft colour. Hold to build up", 'j'}, {"Brush", "Paint and blend with the colours beneath", 'b'}, {"Blender", "Mix neighbouring colours with water", 'w'},
  {"Marker", "Lay even, translucent strokes", 'k'}, {"Blur", "Smooth the colours beneath", 'u'}, {"Eraser", "Erase pixels or vector shapes", 'e'}, {"Selection pen", "Paint a selection", 'q'}, {"Selection eraser", "Erase parts of a selection", 'q' | 256},
  {"Bucket", "Fill an enclosed area", 'g'}, {"Gradient", "Drag to fill with a gradient", 'd'}, {"Eyedropper", "Pick a colour from the canvas", 'i'}, {"Magic wand", "Select similar colours. Shift adds, Alt subtracts", 'w' | 256}, {"Lasso", "Draw around an area to select it", 'l'},
  {"Marquee", "Drag to select an area. Shift adds, Alt subtracts", 'm'}, {"Move", "Move, scale and rotate. Enter applies", 'v' | 256}, {"Arrow", "Move or bend shapes. Double-click to edit symbols", 'v'}, {"Subselection", "Edit anchors and handles", 'a'},
  {"Width", "Drag across a vector stroke to change its width here", 'f' | 256}, {"Pen", "Click for corners, drag for curves", 'p'}, {"Line", "Drag a straight line. Shift snaps the angle", 'l' | 256}, {"Rectangle", "Drag a rectangle. Shift for a square", 'r' | 256}, {"Oval", "Drag an oval. Shift for a circle", 'o'},
  {"Star", "Drag a polygon or star", 's' | 256}, {"Vector pencil", "Draw a smoothed vector line", 'y'}, {"Vector brush", "Draw a filled, pressure-sensitive stroke", 'b' | 256}, {"Text", "Click to type text", 't'}, {"Ink bottle", "Apply the line style to a shape", 's'},
  {"Hand", "Drag or scroll to pan. Hold Space with any tool", 'h' | 256}, {"Zoom", "Drag or Ctrl-scroll to zoom. Alt-click zooms out", 'z'}, {"Rotate view", "Drag or Alt-scroll to rotate about the pointer", 'r'}, {"Stamp", "Place a stamp. Drag to set its size", 'k' | 256},
  {"Clone", "Click to sample, then paint. Alt-click to sample again", 'c'}, {"Heal", "Sample and blend texture. Alt-click to sample again", 'c' | 256},
  {"Dodge", "Brush over tones to lighten them", 'o' | 256}, {"Burn", "Brush over tones to darken them", 'd' | 256}};
static const u8 u_handy[] = {T_PENCIL, T_BRUSH, T_WATER, T_AIR, T_BLUR, T_ERASER, T_BUCKET, T_PICK, T_MOVE, T_LASSO, T_STAMP, T_PEN, T_RECT, T_OVAL, T_TEXT, T_MARKER, T_GRAD, T_WAND, T_RECTSEL, T_LINE, T_HAND, T_ZOOM, T_ROTATE, T_STAR, T_SELPEN, T_SELERASE,T_CLONE,T_HEAL,T_DODGE,T_BURN};
static const u8 u_order[] = {
  T_PENCIL, T_BRUSH, T_AIR, T_WATER, T_MARKER, T_BLUR, T_ERASER, T_BUCKET,
  T_MOVE, T_RECTSEL, T_LASSO, T_WAND, T_SELPEN, T_SELERASE, T_GRAD, T_PICK,
  T_PEN, T_LINE, T_RECT, T_OVAL, T_STAR, T_TEXT, T_STAMP,
  T_CLONE, T_HEAL, T_DODGE, T_BURN, T_HAND, T_ZOOM, T_ROTATE};
static const u8 u_linework[] = {
  T_ARROW, T_SUBSEL, T_WIDTH, T_VPENCIL, T_VBRUSH, T_PEN, T_ERASER, T_BUCKET, T_PICK,
  T_LINE, T_RECT, T_OVAL, T_STAR, T_TEXT, T_STAMP, T_GRAD, T_INK,
  T_RECTSEL, T_LASSO, T_WAND, T_SELPEN, T_SELERASE, T_HAND, T_ZOOM, T_ROTATE};
static int u_stroketool(int t) { return t <= T_SELERASE || t >= T_CLONE; }
static int u_sampling(int t) { return t == T_CLONE || t == T_HEAL; }
static const char *u_hint(int t) {
  if(t==T_GRAD&&VEC)return "Drag on a shape to fill it or move its gradient handles";
  if(t==T_LASSO && A.polygon)return ui.big?"Tap corners, then the first point to close":"Click corners. Enter closes, Backspace removes a point";
  if(t==T_RECTSEL)return u_f("%s selection. %s",u_marquees[A.marquee],ui.big?"Drag on the canvas":u_apple?"Shift adds, Option subtracts":"Shift adds, Alt subtracts");
  if (ui.big) {
    if (t==T_ZOOM) return "Drag to zoom or pinch with two fingers";
    if (t==T_ROTATE) return "Drag to rotate or turn with two fingers";
    if (t==T_WAND) return "Tap to select similar colours";
    if (t==T_CLONE || t==T_HEAL) return "Tap a source, then stroke to copy it";
  }
  if (u_apple) {
    if (t==T_ZOOM) return "Drag or Cmd-scroll to zoom. Option-click zooms out";
    if (t==T_ROTATE) return "Drag or Option-scroll to rotate about the pointer";
    if (t==T_WAND) return "Select similar colours. Shift adds, Option subtracts";
    if (t==T_CLONE || t==T_HEAL) return "Sample, then paint. Option-click to sample again";
  }
  return u_tools[t].hint;
}
static const char *u_toolkey(int t) { return u_chord(UC_N + t); }
static const char *u_action(int i) { return i < UC_N ? u_label(i) : u_tools[i - UC_N].name; }
static int u_defaultkey(int i) {
  if (i>=UC_N) {
    int key=u_tools[i-UC_N].key;
    return (key&255)|(key>>8<<9);
  }
  int key=u_cmds[i].key,mods=u_cmds[i].mods;
  if (offline_copy) switch (i) {
    case UC_NEW: case UC_XFORM: case UC_Z100: case UC_F_CURVE: case UC_LAYOUT: mods=4;break;
    case UC_CLOSE: case UC_REOPEN: case UC_DUPDOC: case UC_LNEW: case UC_LVEC: case UC_PLACE:
    case UC_MERGED: case UC_IMPORT: case UC_PPREV: case UC_PNEXT: case UC_PEN: mods=5;break;
    case UC_NEXTDOC: case UC_PREVDOC: key=i==UC_NEXTDOC?']':'[',mods=4;break;
  }
  return key | mods<<9;
}
static void u_defaults(void) { FR(i,LEN(u_keys)) u_keys[i]=u_defaultkey(i); }
static void u_bind(int k, int mods) {
  if (!k || k >= K_F1 + 12) return;
  if (k == K_ESC) { ui.bind = 0; return; }
  if (k == ' ' || k == K_ENTER) { toast("Space and Enter are reserved"); return; }
  int c = ui.bind - 1, code = !(mods&7) && (k==K_DEL || k==K_BACK) ? 0 : (k==K_BACK?K_DEL:k) | ((mods&7)<<9);
  if (code) FR(i, LEN(u_keys)) if (i != c && u_keys[i] == code) {
    u_keys[i] = u_keys[c], toast(u_f(u_keys[c] ? "Swapped with %s" : "Moved from %s", u_action(i))); break;
  }
  u_keys[c] = code, ui.bind = 0, ui.prefms = ui.ms + 1000, ui.wake = 1;
}
static void u_tool(int t) {
  if(LY.pedit && !((t>=T_ARROW&&t<=T_VBRUSH) || t==T_HAND || t==T_ZOOM || t==T_ROTATE))f_finish(),LY.pedit=0;
  if (t != A.tool) u_before(), ras_commit(), vec_cancel(), A.tool = t, ui.vmod = 0, u_sc[33].off=u_sc[4].off=0, ui.tgt = 0,ui.sizems=0,lib_ink(t);
  if (u_stroketool(t) && ui.big && !ui.pad) ui.sheet = 0;
  ui.wake = 1;
}
enum { CX_OPTIONS=UC_N+T_N, CX_BIND, CX_DEFAULT, CX_PICK, CX_TEXTCOPY, CX_TEXTCUT, CX_TEXTPASTE, CX_TEXTALL, CX_CLEAR, CX_SOURCE, CX_DISMISS, CX_BRUSH, CX_PIN };
static struct { int focus,n,id[24]; } u_cx;
static void u_context(int menu, int mask) {
  ui.pop=1, ui.pm=menu, ui.pid=-mask, ui.pinit=1, ui.pr=(R){(int)ui.x,(int)ui.y,(int)ui.x,(int)ui.y};
}
static void u_custom(int focus, const int *v, int n) {
  u_context(0,0), ui.pop=4, u_cx.focus=focus, u_cx.n=0, ui.wake=1;
  FR(i,n) if (v[i]>=0 && u_cx.n<LEN(u_cx.id)) u_cx.id[u_cx.n++]=v[i];
}
#define U_MENU(focus,...) u_custom(focus,(int[]){__VA_ARGS__},sizeof((int[]){__VA_ARGS__})/sizeof(int))
static int u_vectorgrid(void);
static void u_pin(int t,int slot) {
  static const char *items[14];
  int vec=!!u_vectorgrid(),from=-1;
  u8 *tools=ui.o.slots[vec];
  FR(i,13) {
    if (tools[i]==t) from=i;
    items[i]=u_tools[tools[i]].name;
  }
  if (slot<0) {
    items[13]="Restore default tools";
    u_popup(-3,ui.pr,items,14,from);
    return;
  }
  if (slot==13) memcpy(tools,u_slots[vec],13);
  else {
    if (from>=0) tools[from]=tools[slot];
    tools[slot]=t;
  }
  ui.pop=0,ui.o.basic&=~1,ui.o.side=0,ui.wake=1,dk_focus(DK_TOOLS);
}
static void u_actionmenu(int i) {
  int t=i-UC_N;
  if (t>=0) {
    U_MENU(i,i,CX_OPTIONS,BASIC?CX_PIN:-1,t<=T_ERASER?UC_LBRUSH:-1,t<=T_ERASER?CX_BRUSH:-1,u_sampling(t)?CX_SOURCE:-1,
      t>=T_PEN && t<=T_INK && !VEC ? UC_LVEC:-1, u_stroketool(t)?UC_PEN:-1,
      t==T_RECTSEL?UC_MARQUEE:t==T_LASSO?UC_POLYGON:-1,t==T_WAND || t==T_LASSO || t==T_RECTSEL ? UC_INVERT:-1,
      t==T_HAND || t==T_ROTATE || t==T_ZOOM ? UC_ZFIT:-1, t==T_ROTATE?UC_VZERO:-1,CX_BIND,CX_DEFAULT);
  } else if (ui.dlg==DLG_KEYS) {
    U_MENU(i,CX_BIND,CX_DEFAULT);
  } else {
    int m=u_cmds[i].menu;
    if (m==MN_LAYER || m==MN_TIME || m==MN_EDIT || m==MN_FILE) u_context(m,0);
    else if (i>=UC_ZIN && i<=UC_VZERO) U_MENU(i,UC_ZIN,UC_ZOUT,UC_Z100,UC_ZFIT,UC_VZERO,UC_VFLIP,CX_BIND);
    else if (i==UC_GRID || i==UC_SNAP) U_MENU(i,UC_GRID,UC_RULER,UC_CLEAR,UC_SNAP,UC_PTILE,UC_PGRID,CX_BIND);
    else U_MENU(i,i,CX_BIND,CX_DEFAULT,UC_KEYS);
  }
}
static void u_canvasmenu(void) {
  int focus=UC_N+A.tool;
  if (u_vectorgrid()) U_MENU(focus,CX_PICK,UC_XFORM,UC_CUT,UC_COPY,UC_PASTE,UC_DELETE,UC_GROUP,UC_BREAK,f_pathstate(F_JOIN)?UC_PATHJOIN:-1,f_pathstate(F_SEPARATE)?UC_PATHSEPARATE:-1,f_pathstate(F_INTERSECT)?UC_UNION:-1,f_haspens(0)?UC_OUTLINE:-1,UC_SYM,UC_FRONT,UC_BACK,UC_NONE,CX_OPTIONS,UC_ZFIT,UC_VZERO);
  else if (D.sel || (A.tool>=T_WAND && A.tool<=T_MOVE) || A.tool==T_SELPEN || A.tool==T_SELERASE)
    U_MENU(focus,CX_PICK,CX_OPTIONS,A.tool==T_RECTSEL?UC_MARQUEE:A.tool==T_LASSO?UC_POLYGON:-1,UC_XFORM,UC_CUT,UC_COPY,UC_MERGED,UC_PASTE,UC_DELETE,UC_ALL,UC_NONE,UC_RESELECT,UC_INVERT,UC_REFINE,UC_FILL,UC_DEFINE,UC_GROW,UC_SHRINK,UC_CROP,UC_MSET,UC_GALLERY,UC_ZFIT);
  else U_MENU(focus,CX_PICK,CX_OPTIONS,u_sampling(A.tool)?CX_SOURCE:-1,UC_FILL,A.tool==T_BUCKET?UC_DEFINE:-1,UC_LBRUSH,UC_LNEW,UC_LVEC,UC_PASTE,UC_GALLERY,u_flast>=0?UC_FREPEAT:-1,UC_ZFIT,UC_Z100,UC_VZERO,UC_VFLIP,UC_GRID,UC_RULER,UC_LAYOUT);
}
static const char *u_cxname(int i) {
  static const char *const labels[]={"Tool settings","Change shortcut...","Restore shortcut","Sample colour","Copy","Cut","Paste","Select all","Clear text","Set new source","Dismiss","Reset brush","Choose a tool slot..."};
  return i<CX_OPTIONS ? u_action(i) : labels[i-CX_OPTIONS];
}
static const char *u_cxkey(int i) {
  return i<CX_OPTIONS ? u_chord(i) : i>=CX_TEXTCOPY && i<=CX_TEXTALL ? u_keyname("cxva"[i-CX_TEXTCOPY],MOD_CTRL) : "";
}
static int u_cxicon(int i) {
  static const int icons[]={I_SLIDERS,I_KBD,I_RESET,T_PICK,I_DUP,I_CUT,I_PASTE,T_RECTSEL,I_CLEAR,I_SOURCE,I_CLOSE,I_RESET,I_FILEPIN};
  return i<UC_N ? u_cmds[i].icon : i<CX_OPTIONS ? i-UC_N : icons[i-CX_OPTIONS];
}
static void u_cxrun(int i) {
  int target=u_cx.focus, t=target-UC_N;
  ui.pop=0;
  if (i<UC_N) ui.cmd=i+1;
  else if (i<CX_OPTIONS) u_tool(i-UC_N),ui.sheet=0;
  else if (i==CX_PIN) u_pin(t,-1);
  else if (i==CX_BRUSH && t>=0 && t<=T_ERASER) lib_default_brush(t), u_tool(t);
  else if (i==CX_PICK) { V p=u_doc(ui.pr.x0,ui.pr.y0); r_pickup(p.x,p.y); }
  else if (i==CX_BIND) u_dialog(DLG_KEYS,0), u_copy(ui.search,sizeof ui.search,u_action(target)),ui.bind=target+1;
  else if (i==CX_DEFAULT) {
    int def=u_defaultkey(target),key=def&511,mods=def>>9;
    ui.bind=target+1, u_bind(key ? key : K_BACK,mods);
  } else if (i==CX_OPTIONS) {
    if (BASIC && dk_link(DK_OPTIONS)) ui.o.basic|=4;
    u_tool(t), ui.o.hide&=~(HIDE_ALL|HIDE_MID), ui.o.side=ui.o.tab[1]=0, u_sc[4].off=0;
    dk_focus(DK_OPTIONS);
  } else if (i==CX_SOURCE) u_tool(t), A.source_set=0,ui.sheet=0;
  else if (i>=CX_TEXTCOPY && i<=CX_TEXTALL) {
    int k="cxva"[i-CX_TEXTCOPY];
    if (ui.edit)app_key(k,MOD_CTRL,1);else vec_key(k,MOD_CTRL);
  }
  else if (i==CX_CLEAR) *ui.buf=0,ui.anchor=ui.caret=0;
}
static void u_pxpen(int t) {
  u_tool(t);
  A.b[t] = (Brush){.tool = t, .size = 1, .minsize = 1, .dens = 1, .mindens = 1, .hard = 1, .space = .1f, .pixel = 1};
  strcpy(A.b[t].name, t == T_ERASER ? "Pixel eraser" : "Pixel pencil");
  A.shade = 0;
  if (VEC && !(LY.mask && LY.medit)) toast("Choose a raster layer for pixels");
}
static void u_pixelmode(int on) {
  static Brush old[2]; static int tool, stab, snap, grid, wrap, tol, gap, hard; static float feather;
  if (on) {
    old[0] = A.b[T_PENCIL], old[1] = A.b[T_ERASER], tool = A.tool, stab = A.stab, snap = A.snap, grid = ui.o.grid, wrap = A.wrap, tol = A.tol, gap = A.gap, feather = A.feather,hard=A.hardedge,A.hardedge=1;
    u_pxpen(T_ERASER), u_pxpen(T_PENCIL);
    ui.o.grid = 1, A.stab = A.snap = A.tol = A.gap = A.feather = 0, A.pixelperfect = 1;
  } else {
    A.b[T_PENCIL] = old[0], A.b[T_ERASER] = old[1], A.stab = stab, A.snap = snap, ui.o.grid = grid, A.wrap = wrap, A.tol = tol, A.gap = gap, A.feather = feather, A.shade = 0,A.hardedge=hard;
    u_tool(tool);
  }
}
static void u_pixelpanel(void) {
  if (!PIXMODE) u_space(U_PIXEL);
  ui.o.hide &= ~HIDE_ALL;
  if (ui.big) ui.sheet = SH_COLOR, ui.o.tab[0] = 1;
  else ui.o.hide &= ~HIDE_DOCK, ui.o.shelf = 0, ui.o.side = 1,dk_focus(DK_PALETTE);
}
static void u_lay(int i) { if (i != D.lay) u_before(), ras_commit(), vec_selall(0), D.lay = i, ui.wake = 1; }

static const char *const u_mixgroups[B_N] = {
  0, "Darken", "Lighten", "Contrast", "Colour", "Darken", "Contrast", "Darken", "Lighten", "Difference", "Contrast", "Contrast", "Colour",
  "Colour", "Colour", "Lighten", "Darken", "Difference", "Difference", "Difference", "Lighten", "Contrast", "Contrast", "Contrast", "Darken", "Lighten", 0
};
static const char *const u_blends[] = {"Normal", "Multiply", "Screen", "Overlay", "Luminosity", "Shade", "Lumi and shade", "Darken", "Lighten", "Difference", "Hard light", "Soft light", "Hue", "Saturation", "Colour", "Colour dodge", "Colour burn", "Exclusion", "Subtract", "Divide", "Luminance", "Vivid light", "Pin light", "Hard mix", "Darker colour", "Lighter colour", "Pass through"};
#define TB(t) (UINT64_C(1) << (t))
#define BM ((TB(T_SELERASE+1)-1) | TB(T_CLONE) | TB(T_HEAL) | TB(T_DODGE) | TB(T_BURN))
#define BO(f) (int)offsetof(Brush, f)
#define AO(f) (int)(256 + offsetof(App, f))
enum { BP = TB(T_PENCIL) | TB(T_AIR) | TB(T_BRUSH) | TB(T_WATER) | TB(T_MARKER), BW = TB(T_BRUSH) | TB(T_WATER) | TB(T_BLUR) | TB(T_MARKER), BF = TB(T_BUCKET) | TB(T_WAND),
  BL = TB(T_LINE) | TB(T_RECT) | TB(T_OVAL) | TB(T_STAR) | TB(T_PEN) | TB(T_VPENCIL) | TB(T_VBRUSH) | TB(T_INK) | TB(T_ARROW) | TB(T_SUBSEL) };
static const char *const u_groups[] = {"", "Shape", "Dynamics", "Colour variation", "Texture", "Stroke"};
static const struct { const char *name; uint64_t tools; u8 group, type; short off; float lo, hi; const char *fmt; float pw; } u_opts[] = {
  {"Size", BM, 0, 'f', BO(size), .5f, 1000, "%.1f", 3}, {"Min size", BM, 0, '%', BO(minsize), 0, 1}, {"Density", BM, 0, '%', BO(dens), 0, 1}, {"Edge", BM, 0, 'e', BO(hard)}, {"Pixel", BM, 0, 'b', BO(pixel)}, {"Pressure", BM, 0, 'p'},
  {"Blending", BW, 0, '%', BO(blend), 0, 1}, {"Dilution", BW, 0, '%', BO(dilute), 0, 1}, {"Persistence", BW, 0, '%', BO(persist), 0, 1},
  {"Tip", BM, 1, 't'}, {"Angle", BM, 1, 'a', BO(angle), 0, 360, "%.0f\302\260", 1}, {"Roundness", BM, 1, '%', BO(round), .05f, 1}, {"Turn with", BM, 1, 'o', BO(follow)}, {"Mirror at random", BM, 1, 'b', BO(flip)},
  {"Min density", BM, 2, '%', BO(mindens), 0, 1}, {"Tilt size", BM, 2, '%', BO(tsize), 0, 1}, {"Tilt density", BM, 2, '%', BO(tdens), 0, 1}, {"Spacing", BM, 2, '%', BO(space), .02f, 4, 0, 2}, {"Scatter", BM, 2, '%', BO(scatter), 0, 8, 0, 2}, {"Count", BM, 2, 'c', BO(count), 1, 16, "%.0f", 1},
  {"Size jitter", BM, 2, '%', BO(jsize), 0, 1}, {"Angle jitter", BM, 2, '%', BO(jangle), 0, 1}, {"Round jitter", BM, 2, '%', BO(jround), 0, 1}, {"Dens. jitter", BM, 2, '%', BO(jdens), 0, 1},
  {"Hue", BP, 3, '%', BO(jhue), 0, 1}, {"Saturation", BP, 3, '%', BO(jsat), 0, 1}, {"Value", BP, 3, '%', BO(jval), 0, 1},
  {"Texture", BP, 4, 'g', BO(grain)}, {"Strength", BP, 4, '%', BO(tex), 0, 1}, {"Scale", BP, 4, '%', BO(gscale), .1f, 4, 0, 2},
  {"Mode", BP, 5, 'm', BO(mode)}, {"Wet edge", BP, 5, 'u', BO(wet), 0, 255}, {"Taper in", BM, 5, '%', BO(taperi), 0, 1}, {"Taper out", BM, 5, '%', BO(tapero), 0, 1},
  {"Width", BL, 0, 'f', AO(width), 0, 256, "%.1f px", 2}, {"Corners", TB(T_RECT), 0, 'f', AO(radius), 0, 200, "%.0f px", 2}, {"Sides", TB(T_STAR), 0, 'i', AO(sides), 3, 24, "%.0f", 1}, {"Inner radius", TB(T_STAR), 0, '%', AO(inner), .1f, 1},
  {"Tolerance", BF, 0, 'i', AO(tol), 0, 255, "%.0f", 1}, {"Close gaps", BF, 0, 'i', AO(gap), 0, 20, "%.0f px", 1}, {"Feather", BF | TB(T_LASSO) | TB(T_RECTSEL), 0, 'f', AO(feather), 0, 100, "%.0f px", 2}, {"Contiguous", BF, 0, 'b', AO(contig)}, {"Use all layers", BF, 0, 'b', AO(alllay)}};
static const float u_sizes[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 14, 16, 20, 25, 30, 35, 40, 50, 60, 70, 80, 100, 120, 160, 200, 250, 300, 400, 500, 640, 800, 1000, 1280, 1600, 2048};
static int u_masking(int t) { return (t<=T_ERASER || t==T_BUCKET || t==T_GRAD) && LY.medit && LY.mask; }
static int u_choice(int t) { return !VEC || u_masking(t) ? t : t == T_PENCIL ? T_VPENCIL : t <= T_MARKER ? T_VBRUSH : t == T_MOVE ? T_ARROW : t; }
static int u_vectorgrid(void) { return VEC && !(LY.mask && LY.medit); }
static int u_iconchoice(void) {
  int t=u_choice(A.tool);
  return !VEC && t==T_VPENCIL ? T_PENCIL : !VEC && t==T_VBRUSH ? T_BRUSH : t;
}
static int u_istext(int tool);
static void u_restyle(int);
static float *u_size(void) {
  int t=u_choice(A.tool);
  return t==T_STAMP ? stamp_size() : u_stroketool(t) ? &tool_brush(t)->size : u_istext(t) ? &A.tsize : &A.width;
}
static float u_limitedsize(float *v,float n) {
  if (v==&A.tsize) return CL(n,2,640);
  if (v==&A.width) return CL(n,0,256);
  if (A.tool==T_STAMP) return CL(roundf(n),1,2048);
  return tool_brush(A.tool)->pixel ? CL(roundf(n),1,1000):CL(n,.5f,1000);
}
static void u_resize(int d) {
  if (!((BL|BM|TB(T_TEXT)|TB(T_STAMP)) & TB(u_choice(A.tool)))) return;
  float *v=u_size(),old=*v; int i=0;
  while (i<LEN(u_sizes) && u_sizes[i]<old+(d>0)*.001f) i++;
  float n=d>0 ? i<LEN(u_sizes) ? u_sizes[i] : old : i ? u_sizes[i-1] : .5f;
  n=u_limitedsize(v,n),*v=d<0?MIN(n,old):MAX(n,old),ui.sizems=ui.ms+600;
  if (*v!=old && (v==&A.width || v==&A.tsize)) u_restyle(v==&A.tsize?FS_SIZE:FS_WIDTH);
}
static int u_bsize(R r,Brush *b,int compact) {
  int f=u_slide(r,compact?0:"Size",&b->size,b->pixel?1:.5f,1000,
    compact && r.x1-r.x0>=DP(92)?(b->pixel?"Size %.0f":"Size %.1f"):(b->pixel?"%.0f px":"%.1f px"),compact?4:3);
  if (ui.hot==ui.id && ui.mode==M_HASH && u_keys[UC_SMALLER] && u_keys[UC_LARGER])
    u_tip(W_HOT,u_f("Right-click to type. Use %s and %s or drag on the canvas with %s",u_chord(UC_SMALLER),u_chord(UC_LARGER),u_apple?"Cmd+Option":"Ctrl+Alt"));
  return f;
}

static u32 u_hsv(float h, float s, float v) {
  float c[3]; FR(i, 3) { float k = fmodf(5 - 2 * i + h * 6, 6); k = MIN(k, 4 - k), c[i] = v - v * s * CL(k, 0.f, 1.f); }
  return RGBA((int)(c[0] * 255 + .5f), (int)(c[1] * 255 + .5f), (int)(c[2] * 255 + .5f), 255);
}
static struct { u32 c, mix[2]; float h, s, v; } u_hue;
static Shape *u_selected(void) {
  Cel *c = VEC ? f_cel() : 0;
  if (c) FR(i, c->ns) if (c->s[i].sel) return c->s + i;
  return 0;
}
static Shape *u_shape(int f) { if (f & W_DOWN) F.co = 0; return u_selected() && f_again(3) ? u_selected() : 0; }
static void u_shaped(void) { Key *k = key_cur(); if (k && k->c) vec_cache(k->c); dirty_all(); }
enum { TG_FG, TG_BG, TG_STOP, TG_TINT, TG_FX, TG_PAPER };
static Paint *f_gpaint(Shape *s) {
  if(s->line.kind>=P_LINEAR && (s->fill.kind<P_LINEAR || ui.sp==(s->kind==S_TEXT)))return &s->line;
  return s->fill.kind>=P_LINEAR?&s->fill:0;
}
static Paint *u_paint(void) { return ui.sp ? &A.fill : &A.line; }
static u32 *u_stop(Paint *p, int i) { return i == 0 ? p->c : i > p->n ? p->c + 1 : p->cx + i - 1; }
static void u_restyle(int how) {
  if (F.live && f_live() && !F.down) {
    Key *k=F.live==T_TEXT?f_writekey():f_key();if(!k)return;
    cel_own(k);Shape *s=f_live();R a=f_area(s,ID,0);
    f_style(s,how),f_show(k,join(a,f_area(s,ID,0)));
  } else if (u_selected()) vec_style(how);
}
static u32 u_getcol(int t) { Shape *s = t == TG_TINT || t == TG_FX ? u_selected() : 0; return t < 2 ? A.col[t] : t == TG_STOP ? *u_stop(u_paint(), ui.si) : t == TG_PAPER ? D.bg : !s ? A.col[0] : t == TG_TINT ? s->tint : s->fxcol; }
static void u_setcol(int t, u32 c, int f) {
  Shape *s; if (f & W_DOWN) F.co = 0; if (t == TG_STOP && !ui.si) t = ui.sp;
  if (t == TG_PAPER) { if (f & W_DOWN) undo_push(); D.bg = c, dirty_all(); }
  else if (t == TG_TINT || t == TG_FX) { if ((s = u_shape(f))) *(t == TG_TINT ? &s->tint : &s->fxcol) = c, u_shaped(); }
  else { if (t == TG_STOP) *u_stop(u_paint(), ui.si) = c; else ui.seen[t] = ui.seen[t + 2] = A.col[t] = (t ? &A.fill : &A.line)->c[0] = c; u_restyle((t==TG_STOP?ui.sp:t)?FS_FILL:FS_INK); }
}
static void u_sync(void) {
  static int vec,serial;static u32 lastfont;
  if(A.tool==T_TEXT&&(lastfont!=A.font||serial!=fo.serial)&&!fo.active)
    lastfont=A.font,serial=fo.serial,fo_request(A.font);
  if (vec && !VEC && !ui.grab) {
    int t=A.tool;
    if (t==T_ARROW || t==T_SUBSEL) A.tool=T_MOVE;
    else if(t==T_WIDTH)A.tool=T_BRUSH;
    else if (t==T_INK || t==T_VBRUSH) A.tool=T_BRUSH;
    else if (t==T_VPENCIL) A.tool=T_PENCIL;
  }
  if (!ui.grab) vec=VEC;
  static Shape *last; Shape *s = VEC && ui.grab != IN_VEC ? u_selected() : 0;
  if (s && s != last && s->kind != S_SYM) {
    if (s->kind == S_TEXT) A.type=s->type,A.tsize = s->size, A.font = s->font, A.track = s->track, A.leading = s->leading, A.align = s->align,A.outline=!!s->line.kind,A.edge=A.outline?s->width:MAX(.1f,A.edge); else A.width=s->width,A.stroke=s->stroke;
    FR(i, s->kind == S_TEXT && !A.outline ? 1 : 2) {
      Paint *p = i!=(s->kind==S_TEXT) ? &s->fill : &s->line;
      if (p->kind) *(i ? &A.fill : &A.line) = *p, A.col[i] = ui.seen[i] = ui.seen[i + 2] = p->c[0]; else (i ? &A.fill : &A.line)->kind = P_NONE;
    }
  }
  last = s;
  if ((!s && (ui.tgt == TG_TINT || ui.tgt == TG_FX)) || (ui.tgt == TG_STOP && u_paint()->kind < P_LINEAR)) ui.tgt = 0;
  FR(i, 2) {
    u32 *q = (i ? &A.fill : &A.line)->c, c = A.col[i];
    if (c != ui.seen[i]) { if (!i && ui.tgt >= TG_BG && ui.grab < IN_RAS) A.col[0] = ui.seen[0], u_setcol(ui.tgt, c, W_DOWN); else u_setcol(i, c, W_DOWN); }
    else if (*q != ui.seen[i + 2]) A.col[i] = ui.seen[i] = ui.seen[i + 2] = *q;
  }
}
static void u_nextink(int dir) {
  const Color *s; int n = lib_palette(&s);
  if (n) { int i = lib_nearest(A.col[0]); u_setcol(ui.tgt = TG_FG, s[(i + n + dir) % n].c, W_DOWN); }
}
static void u_swap(void) { u32 c = A.col[0]; u_setcol(0, A.col[1], W_DOWN), u_setcol(1, c, 0); }
static u32 u_cur(void) { u32 c = u_getcol(ui.tgt); if (c != u_hue.c) {
    float r = CH(c, 0) / 255.f, g = CH(c, 1) / 255.f, b = CH(c, 2) / 255.f, v = MAX(r, MAX(g, b)), d = v - MIN(r, MIN(g, b));
    if (d > 0) u_hue.h = fmodf((v == r ? (g - b) / d : v == g ? 2 + (b - r) / d : 4 + (r - g) / d) / 6 + 1, 1);
    if (v > 0) u_hue.s = d / v;
    u_hue.v = v, u_hue.c = c; } return c; }
static void u_puthsv(int f) { u32 c = (u_hsv(u_hue.h, u_hue.s, u_hue.v) & 0xffffff) | (u_getcol(ui.tgt) & 0xff000000); u_setcol(ui.tgt, u_hue.c = c, f); }
static void u_wheel(R r) {
  V c = {(r.x0 + r.x1) / 2.f, (r.y0 + r.y1) / 2.f}; float ro = (r.x1 - r.x0) / 2.f, ri = ro - DP(ui.big ? 20 : 13), q = floorf((ri - DP(3)) * .7071f); u_cur();
  int f = u_wid(r), sq = fabsf(ui.px - c.x) <= q + 2 && fabsf(ui.py - c.y) <= q + 2;
  if (f & (W_DOWN | W_DRAG)) { ui.own = 1; if (sq) u_hue.s = u_clamp((ui.x - c.x + q) / (2 * q)), u_hue.v = u_clamp((c.y + q - ui.y) / (2 * q)); else {
      u_hue.h = fmodf(atan2f(ui.x - c.x, c.y - ui.y) / 6.2831853f + 1, 1);
      if (u_hue.v <= .001f || u_hue.s <= .001f) u_hue.v = u_hue.s = 1;
    }
    u_puthsv(f); }
  u_box(u_mid(r, 2 * q / ui.k + 2, 2 * q / ui.k + 2), 1, HX(0x8194ab), HX(0xf9fcff), 0);
  if (u_show(r, (int)(u_hue.h * 65536))) {
    R k = isect(r, ui.s.clip);
    for (int y = k.y0; y < k.y1; y++) for (int x = k.x0; x < k.x1; x++) {
      float dx = x + .5f - c.x, dy = y + .5f - c.y, d = hypotf(dx, dy), v = u_clamp(MIN(ro - d, d - ri) + .5f); u32 *o = ui.s.p + y * ui.w + x;
      if (fabsf(dx) < q && fabsf(dy) < q) *o = u_hsv(u_hue.h, (dx + q) / (2 * q), (q - dy) / (2 * q));
      else if (v > 0) {
        u32 color = u_hsv(fmodf(atan2f(dx, -dy) / 6.2831853f + 1, 1), 1, 1);
        float edge = MIN(ro - d, d - ri) / ui.k;
        if (edge < 2) color = u_lerp(color, edge < 1 ? HX(0x233858) : ~0u, edge < 1 ? 84 : 62);
        *o = over(*o, scale8(color, (int)(v * 255)));
      }
    }
  }
  float a = u_hue.h * 6.2831853f, m = (ro + ri) / 2, e = (ro - ri) / 2 - ui.lw; V p = {c.x + sinf(a) * m, c.y - cosf(a) * m}, w = {c.x - q + u_hue.s * 2 * q, c.y + q - u_hue.v * 2 * q};
  FR(i, 2) u_ring(p, e - i * ui.lw, ui.lw, HX(i ? 0xffffff : 0x22303f), 0), u_ring(w, (5 - i) * ui.k, ui.lw, HX(i ? 0xffffff : 0x22303f), 0);
}
static void u_cslide(R r, const char *t, float *v, float hi, const u32 *ramp, int n, int *f) {
  u_text(u_cut(&r, 'l', 14), t, 0, DIM); R num = u_cut(&r, 'r', ui.big ? 44 : 26); u_cut(&r, 'r', 2); R b = r; int d = ui.big ? DP(7) : DP(3); b.y0 += d, b.y1 -= d;
  int g = u_wid(r); if (g & (W_DOWN | W_DRAG)) ui.own = 1, *v = u_clamp((ui.x - b.x0) / (b.x1 - b.x0 - 1.f)) * hi, *f = g & (W_DOWN | W_DRAG);
  u_box(b, 1, 0, 0, HX(0x8fa4ba)), u_ramp(u_in(b, ui.lw), ramp, n); int x = b.x0 + (int)roundf((b.x1 - b.x0 - 1) * *v / hi), h = DP(3);
  u_box((R){x - h, b.y0 - DP(2), x + h + 1, b.y1 + DP(2)}, 1.5f, HX(0xffffff), HX(g & W_HOT ? 0xbee6fd : 0xdbe6f2), HX(g & W_HOT ? 0x3c7fb1 : 0x5d7288));
  int k = u_wid(num); if (k & W_DOWN && ui.edit != ui.id) u_editstart(ui.id, u_f("%.0f", *v)),ui.decimal=1;
  char s[12]; int e = u_edit(num, ui.id, s, sizeof s);
  if (!e) u_text(num, u_f("%.0f", *v), 2, k ? ACC : TXT);
  if (e == 2 && *s && !s[strspn(s, "0123456789")]) *v = MIN(hi, strtol(s, 0, 10)), *f = W_DOWN;
}
static const char *u_hex(u32 c) { return u_f("#%02X%02X%02X", CH(c, 0), CH(c, 1), CH(c, 2)); }
static float u_wheelsize(R r) { float w = (r.x1 - r.x0) / ui.k; return ui.big ? CL(w - 90, 106, 210) : CL(MIN(ui.o.wm - 92, w - 67), 102, 172); }
static void u_swatch(R r, int i, u32 c) {
  if (i >= L.n[LB_COLOR]) return;
  static const char *const ops[] = {"Use as ink", "Use as fill", "Pin current colour", "Restore original", "Reset quick colours", "Copy hex code"};
  u32 k = ui.o.pins & 1u << i ? ui.o.preset[i] : L.color[i].c; int g = u_wid(r), on = c == k || g & W_HOT;
  if (g & W_HOT) u_tip(g, u_f("%s    %s-click for fill, right click for options", u_hex(k),u_apple?"Option":"Alt"));
  if ((g & W_RIGHT) || (g & W_CLICK && ui.mods & MOD_CTRL)) { u_popup(ui.id,r,ops,LEN(ops),-1);PICS(T_PEN,T_BUCKET,I_FILEPIN,I_UNDO,I_RESET,I_DUP); }
  else if (g & (W_CLICK | W_RIGHT)) u_setcol(g & W_RIGHT || ui.mods & MOD_ALT ? TG_BG : ui.tgt, k, W_DOWN);
  int p = u_picked(ui.id);
  if (p == 0 || p == 1) u_setcol(ui.tgt = p, k, W_DOWN);
  if (p == 2) ui.o.pins |= 1u << i, ui.o.preset[i] = c;
  if (p == 3) ui.o.pins &= ~(1u << i);
  if (p == 4) ui.o.pins = 0;
  if (p == 5 && copy_text) copy_text(u_hex(k));
  if (on) u_chip(r, k, 1);
  else {
    u_box(r, 2, k, k, HX(0x95a6b9)); r = u_in(r, ui.lw);
    if (k >> 24 != 255) u_ramp(r, (u32[]){k, k}, 2);
    r.y1 = r.y0 + ui.lw, u_box(r, 0, 0x55ffffff, 0x55ffffff, 0);
  }
}
static void u_color(R *r, int simple) {
  static const char *const tg[] = {"RGB", "HSV", "Mixer"}, *const targets[] = {"Ink", "Fill", "Stop", "Tint", "Effect", "Paper"};
  u32 c = u_cur(); float q = u_wheelsize(*r), w, row = ui.row; int f = 0; u_cut(r, 't', 3);
  if (ui.big) ui.row = 32;
  int bars = 1 + 3 * !(ui.o.fold & 2) + 3 * !(ui.o.fold & 4);
  float available = (ui.clip.y1 - ui.clip.y0) / ui.k - (ui.big ? 124 : 79) - (ui.row + (ui.big ? 2 : 1)) * bars;
  q = MIN(q, MAX(ui.big ? 138 : 102, available));
  if (simple) q=MIN(q,CL((ui.clip.y1-ui.clip.y0)/ui.k*.29f,102,151));
  R b = u_cut(r, 't', q), p = u_cut(&b, 'r', ui.big ? 86 : 64); u_wheel(u_mid(b, q, q));
  float sz = ui.big ? 46 : 34;
  R l = u_mid(u_cut(&p, 't', sz * 1.6f), sz * 1.6f, sz * 1.6f), fg = l, bg = l;
  fg.x1 = fg.x0 + DP(sz), fg.y1 = fg.y0 + DP(sz), bg.x0 = bg.x1 - DP(sz), bg.y0 = bg.y1 - DP(sz);
  FR(i, 2) {
    R e = i ? fg : bg; if (u_tip(u_wid(e), i ? "Foreground colour" : "Background and fill") & W_CLICK) ui.tgt = !i;
    u_chip(e, A.col[!i], ui.tgt == !i);
  }
  u_cbtn((R){fg.x1, l.y0, l.x1, bg.y0}, UC_SWAP, FLAT);
  l = (R){l.x0, fg.y1, bg.x0, l.y1};
  if (u_tip(u_wid(l), "Reset to black and white") & W_CLICK) u_setcol(0, HX(0), W_DOWN), u_setcol(1, ~0u, 0), ui.tgt = 0;
  u_box(u_mid(l, 13, 13), 0, ~0u, ~0u, HX(DIM)), l = u_mid(l, 10, 10), l.x0 -= DP(3), l.x1 -= DP(3), l.y0 -= DP(3), l.y1 -= DP(3), u_box(l, 0, HX(0), HX(0), ~0u);
  u_cut(&p, 't', 4);
  if (p.y1 - p.y0 >= DP(ui.row + 17)) { R e = u_cut(&p, 't', 17); u_text(e, targets[ui.tgt], 1, DIM); }
  R e = u_cut(&p, 't', ui.row);
  if (u_tip(u_wid(e), "Type a hex colour") & W_DOWN && ui.edit != ui.id) u_editstart(ui.id, u_hex(c));
  char t[16]; int a = u_edit(e, ui.id, t, sizeof t);
  if (!a) u_sunk(e, 1), u_text(e, u_hex(c), 1, TXT);
  if (a == 2) {
    const char *s = t + (*t == '#'); int n = (int)strspn(s,"0123456789abcdefABCDEF");
    if (!s[n] && (n == 3 || n == 6 || n == 8)) {
      u32 x = (u32)strtoul(s, 0, 16), alpha = n == 8 ? x & 255 : c >> 24; if (n == 8) x >>= 8;
      u_setcol(ui.tgt, n == 3 ? RGBA((x >> 8) * 17, (x >> 4 & 15) * 17, (x & 15) * 17, alpha) : RGBA(x >> 16, x >> 8 & 255, x & 255, alpha), W_DOWN);
    } else toast("Use #RGB, #RRGGBB or #RRGGBBAA");
  }
  u_cut(&p, 't', 4);
  if (p.y1 - p.y0 >= DP(20)) {
    e = u_mid(p, ui.big ? 84 : 56, MIN((p.y1 - p.y0) / ui.k, ui.big ? 40 : 24));
    if (simple) {
      float a=(c>>24)/2.55f;
      if (u_slide(e,0,&a,0,100,"%.0f%%",1)) u_setcol(ui.tgt,(c&0xffffff)|((u32)(a*2.55f+.5f)<<24),W_DOWN);
      if (ui.hot==ui.id) u_tip(W_HOT,"Colour opacity");
    } else if (u_tip(u_btn(e, T_PICK, "Pick", A.tool == T_PICK ? ON : 0), u_f("Pick from the canvas  %s", u_toolkey(T_PICK))) & W_CLICK) u_tool(T_PICK);
  }
  u_cut(r, 't', 5);
  int shortdock=ui.big && ui.sec==Z_PANEL+DK_COLOR && ui.clip.y1-ui.clip.y0<DP(235);
  if(!shortdock) FR(j, 2) {
    b = u_cut(r, 't', ui.big ? 28 : 18);
    FR(i, 10) u_swatch(u_col(b, i, 10, 1), 10 * j + i, c);
    u_cut(r, 't', 1);
  }
  if (simple) {
    u_cut(r,'t',4),b=u_cut(r,'t',23);
    if (u_tip(u_btn(u_col(b,0,2,4),I_PALETTE,"Swatches",FLAT),"Open the swatch library")&W_CLICK) u_fly(LB_COLOR);
    if (u_tip(u_btn(u_col(b,1,2,4),ui.o.basic&2 ? I_DOWN:I_RIGHT,"Colour",FLAT|(ui.o.basic&2?ON:0)),"Colour channels and mixer")&W_CLICK) ui.o.basic^=2;
    if (!(ui.o.basic&2)) return;
  }
  u_cut(r, 't', 4), b = u_cut(r, 't', ui.big ? 36 : 19);
  FR(i, 3) if (u_btn(u_col(b, i, 3, 2), -1, tg[i], FLAT | (ui.o.fold >> (i + 1) & 1 ? 0 : ON)) & W_CLICK) ui.o.fold ^= 2 << i;
  u_cut(r, 't', 2);
  if (!(ui.o.fold & 2)) FR(i, 3) { u32 a = c | 0xff000000, b[2] = {a & ~(255u << 8 * i), a | 255u << 8 * i}; f = 0, w = CH(c, i), u_cslide(u_row(r), &"R\0G\0B"[i * 2], &w, 255, b, 2, &f); if (f) u_setcol(ui.tgt, (c & ~(255u << 8 * i)) | (u32)(w + .5f) << 8 * i, f); }
  if (!(ui.o.fold & 4)) {
    u32 h[7], s[2] = {u_hsv(u_hue.h, 0, u_hue.v), u_hsv(u_hue.h, 1, u_hue.v)}, v[2] = {HX(0), u_hsv(u_hue.h, u_hue.s, 1)}; FR(i, 7) h[i] = u_hsv(i / 6.f, 1, 1); u_cut(r, 't', 3);
    FR(i, 3) { float *p = &u_hue.h + i, m = i ? 100 : 360; w = *p * m, f = 0, u_cslide(u_row(r), &"H\0S\0V"[i * 2], &w, m, i == 0 ? h : i == 1 ? s : v, i ? 2 : 7, &f); if (f) *p = w / m, u_puthsv(f); }
  }
  u32 al[2] = {c & 0xffffff, c | 0xff000000}; f = 0, w = roundf((c >> 24) / 2.55f), u_cut(r, 't', 3), u_cslide(u_row(r), "A", &w, 100, al, 2, &f); if (f) u_setcol(ui.tgt, (c & 0xffffff) | (u32)(w * 2.55f + .5f) << 24, f);
  if (!(ui.o.fold & 8)) {
    u_cut(r, 't', 4); R m = u_cut(r, 't', ui.big ? 36 : 18), a = u_cut(&m, 'l', ui.big ? 36 : 18), b = u_cut(&m, 'r', ui.big ? 36 : 18); m = (R){m.x0 + DP(3), m.y0, m.x1 - DP(3), m.y1};
    if (u_tip(u_wid(a), "Set from the current colour") & W_CLICK) u_hue.mix[0] = c;
    if (u_tip(u_wid(b), "Set from the current colour") & W_CLICK) u_hue.mix[1] = c;
    u_chip(a, u_hue.mix[0], 0), u_chip(b, u_hue.mix[1], 0), f = u_tip(u_wid(m), "Pick a mix"), u_box(m, 1, ~0u, ~0u, HX(0x8fa4ba)), u_ramp(u_in(m, ui.lw), u_hue.mix, 2);
    if (f & (W_DOWN | W_DRAG)) ui.own = 1, u_setcol(ui.tgt, mix(u_hue.mix[0], u_hue.mix[1], (int)(u_clamp((ui.x - m.x0) / (m.x1 - m.x0)) * 255)) | 0xff000000, f);
  }
  ui.row = row;
}

static int u_istext(int tool) { return tool == T_TEXT || ((tool == T_ARROW || tool == T_SUBSEL || tool == T_GRAD) && u_selected() && u_selected()->kind == S_TEXT); }
static int u_lineable(int t) { return (BL&TB(t)) && !u_istext(t); }
static int u_lineonly(int t) { return t==T_WIDTH || t==T_LINE || t==T_VPENCIL || t==T_VBRUSH || t==T_INK; }
static int u_needsline(void) { return u_lineonly(u_choice(A.tool)) && !u_selected(); }
static LineStyle u_dash(int i,float width,LineStyle style) {
  static const u8 p[][9]={{0},{2,3,2},{2,0,2},{2,6,2},{4,4,2,0,2},{6,4,2,0,2,0,2}};
  style.n=p[i][0],style.offset=0;
  FR(j,8) style.dash[j]=j>=style.n?0:p[i][j+1]?MAX(1,width)*p[i][j+1]:.1f;
  if (i==2) style.cap=0;
  return style;
}
static void u_lineart(R r,int tool,LineStyle stroke) {
  int small=tool<=-2;
  if (ui.mode<M_HASH || r.x1-r.x0<8 || r.y1-r.y0<4) return;
  Shape *selected=tool==T_ARROW || tool==T_SUBSEL || tool==-1 ? u_selected():0;
  if (selected && (selected->kind!=S_PATH || !selected->nn || selected->nn>2048)) selected=0;
  u32 key=UH(tool,DP(16),(uintptr_t)selected,selected?f_gen:0)^u_hash(&stroke,sizeof stroke);
  if (!small) key^=u_hash(&A.line,sizeof A.line)^u_hash(&A.fill,sizeof A.fill)^
    u_hash((float[]){A.width,A.radius,A.inner,A.style_alpha,A.style_glow,A.style_blur,A.style_shadow},28)^UH(A.sides,A.style_fxcol,A.col[0],A.col[1]);
  if (!u_show(r,key)) return;
  Shape s=small?(Shape){.m=ID,.alpha=1,.width=2.2f,.line=f_solid(HX(TXT))}:f_shape(S_PATH);
  s.stroke=stroke;
  if(tool==-3)s.width=6;
  if(tool==-2 && (stroke.head || stroke.tail))s.width=4;
  int prim=A.tool==tool && tool>=T_LINE && tool<=T_STAR;
  if (!prim || tool==T_LINE) s.fill.kind=P_NONE;
  if (!small && (tool<0 || u_lineonly(tool))) s.line=f_ink();
  if (prim && !s.line.kind && !s.fill.kind) s.fill=f_solid(A.col[1]);
  Surf d=ui.s;d.clip=isect(d.clip,r);
  if (!small) {
    int g=DP(5);
    u32 color=s.line.c[0];
    int bright=s.glow || CH(color,0)*3+CH(color,1)*6+CH(color,2)>2110;
    u32 dark=bright?HX(0x424f66):HX(0xc7d7e6),light=bright?HX(0x59677d):~0u;
    for (int y=d.clip.y0;y<d.clip.y1;y++) for (int x=d.clip.x0;x<d.clip.x1;x++)
      d.p[y*d.w+x]=(((x-r.x0)/g+(y-r.y0)/g)&1)?dark:light;
    if (selected) {
      Box b=f_box(selected,ID,0,0);
      float k=MIN((r.x1-r.x0-2)/MAX(1,b.b.x-b.a.x),(r.y1-r.y0-2)/MAX(1,b.b.y-b.a.y));
      M m={k,0,0,k,(r.x0+r.x1-(b.a.x+b.b.x)*k)*.5f,(r.y0+r.y1-(b.a.y+b.b.y)*k)*.5f};
      shapes_draw(selected,1,m,1,0,&d);return;
    }
    if (tool<0 && ((!A.line.kind && !u_needsline()) || !s.width)) { u_text(r,"Line is off",1,DIM);return; }
  }
  float wide=s.line.kind?s.width:0,fx=MAX(s.shadow,MAX(s.glow,s.blur));
  float w=r.x1-r.x0,h=r.y1-r.y0,z=MIN(ui.k,MIN(w,h)/(6+wide*1.9f+fx*2));
  if (prim && tool!=T_LINE) z=MIN(z,h/(21+4.5f*wide+fx*2));
  float reach=stroke.head||stroke.tail?MAX(stroke.head?f_markerzoom(stroke.headscale):0,stroke.tail?f_markerzoom(stroke.tailscale):0)*2.1f:stroke.placement?1.1f:.6f;
  z=MIN(z,MIN(w,h)/(3+wide*reach*2.5f+fx*2));
  w/=z,h/=z;
  float pad=1+reach*wide+.5f*fx,left=pad,top=pad,right=w-pad-.45f*s.shadow,bot=h-pad-.45f*s.shadow;
  float cx=(left+right)*.5f,cy=(top+bot)*.5f;
  Node n[5]={{left,cy,0,0,0,0,1,1},{right,cy,0,0,0,0,1}};
  if (prim) {
    int mods=A.mods;A.mods=0;
    s.closed=tool!=T_LINE;
    if (tool==T_STAR) f_prim(&s,(V){cx,cy},(V){cx,top});
    else if (tool==T_LINE) f_prim(&s,(V){left,bot},(V){right,top});
    else f_prim(&s,(V){left,top},(V){right,bot});
    A.mods=mods;
  } else {
    s.n=n,s.nn=2;
    if(tool==-1 && stroke.placement && !stroke.head && !stroke.tail) {
      s.closed=1,s.nn=4,n[0].y=n[1].y=top,n[2]=(Node){right,bot,0,0,0,0,1},n[3]=(Node){left,bot,0,0,0,0,1};
    } else if (tool==-1 && !stroke.head && !stroke.tail) {
      float dx=(right-left)*.16f;
      s.nn=5,n[4]=n[1],n[1]=(Node){cx-dx,cy,0,0,0,0,1},n[2]=(Node){cx,top,0,0,0,0,1},n[3]=(Node){cx+dx,bot,0,0,0,0,1};
    } else if (!small) {
      n[0].oy=2*(top-cy),n[0].ox=(right-left)*.37f,n[1].iy=2*(bot-cy),n[1].ix=-n[0].ox;
      if (tool==T_VBRUSH || tool==T_VPENCIL) n[0].w=.22f;
    }
  }
  f_fitpaint(&s,&s.fill),f_fitpaint(&s,&s.line);
  shapes_draw(&s,1,(M){z,0,0,z,r.x0,r.y0},1,0,&d);
  if (prim) free(s.n);
}
static void u_linebutton(R q,int t) {
  if (u_tip(u_btn(q,-1,0,0),u_f("Line settings    %.1f px    Profiles, dashes and arrows",A.width))&(W_CLICK|W_RIGHT)) u_dialog(DLG_LINE,0);
  u_iconx(u_cut(&q,'r',ui.big?23:16),I_DOWN,HX(DIM),0);
  u_lineart(u_in(q,DP(2)),t,A.stroke);
}
static Paint u_variant(const Paint *p,int k,int other) {
  Paint g=*p;
  if(k>=P_LINEAR && p->kind<P_LINEAR && !p->n && p->c[0]==p->c[1]) {
    u32 c=p->c[0],b=A.col[other];
    if(c==b)b=CH(c,0)*3+CH(c,1)*6+CH(c,2)>1275?HX(0x112d4f):~0u;
    g.c[1]=b;
  }
  g.kind=k;
  return g;
}
static void u_miniink(R r,const Paint *p) {
  if(!u_show(r,u_hash(p,sizeof *p)))return;
  R k=isect(r,ui.s.clip);
  int a=MAX(1,DP(3));
  for(int y=k.y0;y<k.y1;y++)for(int x=k.x0;x<k.x1;x++) {
    float u=(x+.5f-r.x0)/(r.x1-r.x0),v=(y+.5f-r.y0)/(r.y1-r.y0);
    if(p->kind==P_RADIAL)u=2*u-1,v=2*v-1;
    u32 c=paint_at(p,ID,u,v);
    ui.s.p[y*ui.w+x]=c>>24==255?c:over(((x-r.x0)/a+(y-r.y0)/a)&1?~0u:HX(0xcfd6de),premul(c));
  }
}
static void u_paints(R *r) {
  int t=u_choice(A.tool),ramp=t==T_GRAD&&!u_vectorgrid(),text=u_istext(t),only=(text && !A.outline) || u_lineonly(t);
  static const char *const tips[] = {"None", "Solid", "Linear gradient", "Radial gradient"}; float h = ui.big ? 36 : 22;
  FR(i, 2) {
    if ((!i && ramp) || (i && only)) continue;
    Paint *p=i?&A.fill:&A.line;
    R q=u_cut(r,'t',h),lab=u_cut(&q,'l',ui.big?96:70);u_cut(r,'t',2);
    if (!i && u_lineable(t)) {
      if (u_tip(u_btn(lab,-1,0,FLAT),"Line settings   Width profiles, alignment, dashes and arrows")&(W_CLICK|W_RIGHT)) u_dialog(DLG_LINE,0);
      u_text(u_cut(&lab,'l',ui.big?42:31),"Line",0,0x1e5992);
      u_iconx(lab,I_DOWN,HX(0x1e5992),0);
    } else u_text(lab,i?(text?"Outline":"Fill"):text?"Ink":"Line",0,TXT);
    FR(k, 4) {
      Paint g=u_variant(p,k,!i);
      R s=u_col(q,k,4,0);
      int f=u_tip(u_btn(s,-1,0,!k && (text || u_needsline())?OFF:p->kind==k?ON:0),tips[k]);
      if(f&W_CLICK) {
        ui.sp=i,ui.tgt=k>P_SOLID?TG_STOP:i,ui.si=p->n+1;
        if(p->kind!=k)*p=g,F.co=0,u_restyle(i?FS_FILL:FS_INK);
      }
      s=u_mid(s,ui.big?24:16,ui.big?20:12),u_box(s,0,~0u,~0u,HX(0x5d7288)),s=u_in(s,ui.lw);
      if(k)u_miniink(s,&g);
      else u_line((V){s.x0,s.y1},(V){s.x1,s.y0},ui.lw*1.5f,HX(0xd9332b),0,0,0);
    }
  }
  Paint *p = ramp ? &A.fill : only ? &A.line:u_paint(); if (p->kind<=P_SOLID && !ramp && !only) p = ui.sp ? &A.line : &A.fill;
  if (p->kind <= P_SOLID) return;
  u_cut(r, 't', 4); R g = u_cut(r, 't', ui.big ? 48 : 26), s = g; s.x0 += DP(5), s.x1 -= DP(5), s.y1 -= DP(ui.big ? 18 : 9); ui.sp = p == &A.fill;
  int f = u_tip(u_wid(g), "Click to add a colour, drag to move it, drag away to remove it"), n = p->n, w = s.x1 - s.x0, at = (int)CL((ui.x - s.x0) * 255 / w, 1, 254), hit = -1;
  #define STOPX(i) (s.x0 + ((i) == 0 ? 0 : (i) > n ? w : p->at[(i) - 1] * w / 255))
  if (f & W_DOWN) {
    FR(i, n + 2) if (abs(STOPX(i) - (int)ui.x) < DP(ui.big ? 14 : 6)) hit = i;
    if (hit < 0 && n < PX) { Paint t = *p; t.kind = P_LINEAR, t.g = ID; u32 c = paint_at(&t, ID, at / 255.f, 0);
      for (hit = n++; hit && p->at[hit - 1] > at; hit--) p->at[hit] = p->at[hit - 1], p->cx[hit] = p->cx[hit - 1];
      p->at[hit] = at, p->cx[hit++] = c, p->n = n; }
    if (hit >= 0) ui.own = 1, ui.tgt = TG_STOP, ui.si = hit;
    u_restyle(ui.sp?FS_FILL:FS_INK);
  } else if (f & W_DRAG && ui.own && ui.si > 0 && ui.si <= n) {
    if (fabsf(ui.y - (g.y0 + g.y1) / 2.f) > DP(40)) { for (int i = ui.si - 1; i < n - 1; i++) p->at[i] = p->at[i + 1], p->cx[i] = p->cx[i + 1]; p->n = --n, ui.si = n + 1; }
    else p->at[ui.si - 1] = CL(at, ui.si > 1 ? p->at[ui.si - 2] : 1, ui.si < n ? p->at[ui.si] : 254);
    u_restyle(ui.sp?FS_FILL:FS_INK);
  }
  Paint bar=*p;bar.kind=P_LINEAR,u_miniink(s,&bar);
  FR(i, n + 2) { int x = STOPX(i), d = DP(ui.big ? 8 : 4); u_chip((R){x - d, s.y1 - DP(2), x + d, g.y1}, *u_stop(p, i), ui.tgt == TG_STOP && ui.si == i); }
}

static int u_overtool;
static int u_toolbutton(R c, int t, int text) {
  int f=u_btn(c,text ? -1 : t,0,FLAT|(u_iconchoice()==t ? ON:0));
  if (f&W_HOT) {
    u_overtool=t;
    if (ui.mode==M_HASH) u_tip(f,u_keys[UC_N+t] ? u_f("%s  (%s)     %s",u_tools[t].name,u_toolkey(t),u_hint(t)) : u_f("%s     %s",u_tools[t].name,u_hint(t)));
  }
  if (f&W_RIGHT) u_actionmenu(UC_N+t);
  return f&W_CLICK;
}
static void u_toolgrid(R *r) {
  int n = ui.big ? MAX(4, (int)((r->x1 - r->x0) / ui.k / 72)) : 8; R b = {0}; u_cut(r, 't', 4);
  int vec=u_vectorgrid(), count=vec ? LEN(u_linework) : LEN(u_order), start=0, m=0;
  float cell=26;
  if(ui.big) {
    int cap=vec?64:58,min=ui.sec==Z_SHEET?41:49,h=ui.clip.y1-ui.clip.y0-DP(4);
    int fit=(r->x1-r->x0)/DP(56);
    n=MAX(n,MIN(fit,5));
    if(((count+n-1)/n)*DP(min)>h)n=MAX(n,fit);
    int rows=CL(h/DP(min),1,(count+n-1)/n);
    cell=CL((h/rows)/ui.k,min,cap);
  }
  if (!ui.big) {
    R deck={r->x0,r->y0-DP(4),r->x1,r->y0+(vec?3:4)*DP(26)+DP(4)};
    u_box(deck,3,~0u,HX(0xeef6fd),HX(LINE));
    deck=u_in(deck,2*ui.lw), u_box(deck,1,HX(0xf7fbff),HX(0xe2effd),0);
  }
  FR(i, count) {
    int t = vec ? u_linework[i] : u_order[i];
    if (i == start+m) {
      b = u_cut(r,'t',cell), start=i, m=ui.big?n:vec?n+!i:i<16?n:7;
      if (!ui.big) {
        b.x0+=DP(2), b.x1-=DP(2);
        if (i) u_box((R){b.x0+DP(3),b.y0,b.x1-DP(3),b.y0+ui.lw},0,HX(0xcfe1f4),HX(0xc7dbec),0);
        b.y0+=ui.lw;
      }
    }
    R c = u_col(b,i-start,m,0); int hit=u_toolbutton(c,t,ui.big);
    if (ui.big) { R q = c; q.y1 -= DP(18), u_icon(q, t, 0), q = c, q.y0 = c.y1 - DP(22), u_textx(q, t == T_RECTSEL ? "Select" : t == T_SELERASE ? "Sel. erase" : t == T_SELPEN ? "Sel. pen" : t == T_SUBSEL ? "Nodes" : t == T_PICK ? "Pick" : t == T_VPENCIL ? "Pencil" : t == T_VBRUSH ? "Brush" : t == T_WAND ? "Wand" : t==T_ROTATE && c.x1-c.x0<DP(64) ? "Rotate" : u_tools[t].name, 1, HX(TXT), 11 * ui.k); }
    if (hit) u_tool(t),ui.sheet=0;
  }
}
static int u_value(R r, const char *label, float *v, float lo) {
  u_text(u_cut(&r, 'l', u_tw(label, ui.em) / ui.k + 7), label, 0, DIM);
  int f = u_wid(r); char s[32]; u_sunk(r, 1);
  if ((f & W_DOWN) && ui.edit != ui.id) u_editstart(ui.id, u_f("%.7g", *v)),ui.decimal=lo>=0;
  int e = u_edit(r, ui.id, s, sizeof s);
  if (!e) r.x1 -= DP(4), u_text(r, u_f(fabsf(roundf(*v) - *v) < .005f ? "%.0f" : "%.2f", *v), 2, f ? ACC : TXT);
  if (e != 2 || !*s) return 0;
  char *end; float n = strtof(s, &end); if (*end || !(n >= lo && n <= 65536)) { toast("Enter a valid number"); return 0; }
  return n != *v ? (*v = n, 1) : 0;
}
static void u_transform(M t) {
  if (VEC) {
    Key *k = f_selkey(); if (!k) return;
    Cel *c = k->c; R r = f_selarea(c); t = mul(inv(k->m), mul(t, k->m));
    FR(i, c->ns) if (c->s[i].sel) f_xf(c->s + i, c->s + i, t);
    f_touch(c, join(r, f_selarea(c)));
  } else if (r_op.k == O_XF || r_float()) {
    t = mul(r_op.mi, mul(t, r_op.m));
    FR(i, 4) r_op.q[i] = app(t, r_op.q[i]);
    r_op.h = -1, r_op.stale = 1;
  }
  ui.wake = 1;
}
static void u_geometry(R *r) {
  Key *k = key_at(&LY, D.f); if (!k || !k->c || !r_editable()) return;
  V p[4]; M m = k->m;
  if (VEC) {
    M g; Box b; if (!f_selbox(k->c, &b, &g)) return;
    m = mul(m, g), p[0] = b.a, p[1] = (V){b.b.x, b.a.y}, p[2] = b.b, p[3] = (V){b.a.x, b.b.y};
  } else if (r_op.k == O_XF) m = r_op.m, memcpy(p, r_op.q, sizeof p);
  else {
    static R box; static u32 was;
    u32 now = UH(r_edits, D.cur, D.lay, D.f, D.sel ? SELH(D.sel)[1] : 0);
    if (now != was) {
      box = r_bounds(k->c), was = now;
      if (D.sel) r_outline(), box = isect(box, r_bbox(inv(m), r_olb));
    }
    if (empty(box)) { u_text(u_row(r), "No pixels to transform", 0, DIM); return; }
    r_corners(p, box);
  }
  FR(i, 4) p[i] = app(m, p[i]);
  M axis = {p[1].x - p[0].x, p[1].y - p[0].y, p[3].x - p[0].x, p[3].y - p[0].y, p[0].x, p[0].y}, a = ID;
  float w = hypotf(axis.a, axis.b), h = hypotf(axis.c, axis.d), x = p[0].x, y = p[0].y, W = w, H = h, rot = 0;
  R b = u_row(r); int f = u_value(u_col(b, 0, 2, 8), "X", &x, -65536);
  f |= u_value(u_col(b, 1, 2, 8), "Y", &y, -65536);
  b = u_row(r); int sx = u_value(u_col(b, 0, 2, 8), "W", &W, .1f), sy = u_value(u_col(b, 1, 2, 8), "H", &H, .1f);
  if (u_check(u_row(r), "Keep proportions", ui.aspect)) ui.aspect ^= 1;
  b = u_row(r);
  if (u_btn(u_cut(&b, 'r', ui.row + 4), I_REDO, 0, 0) & W_CLICK) rot = 90;
  if (u_btn(u_cut(&b, 'r', ui.row + 4), I_UNDO, 0, 0) & W_CLICK) rot = -90;
  u_cut(&b, 'r', 5), u_value(b, "Rotate by", &rot, -65536);
  if (f) a.e = x - axis.e, a.f = y - axis.f;
  else if (rot) {
    float rad = rot * .01745329252f, c = cosf(rad), s = sinf(rad); V mid = r_mid(p[0], p[2]);
    a = (M){c, s, -s, c, mid.x * (1 - c) + mid.y * s, mid.y * (1 - c) - mid.x * s};
  } else if ((sx || sy) && MIN(w, h) > .001f) {
    a.a = W / w, a.d = H / h;
    if (ui.aspect) a.a = a.d = sx ? a.a : a.d;
    a = mul(axis, mul(a, inv(axis)));
  } else return;
  u_transform(a);
}
static int u_xy(R q, V *v, const char *x, const char *y, float lo) {
  int n = u_value(u_col(q, 0, 2, 6), x, &v->x, lo);
  return n | u_value(u_col(q, 1, 2, 6), y, &v->y, lo);
}
static void u_reverse(Paint *d,const Paint *p,int line) {
  Paint g=*p;
  if(g.kind<P_LINEAR)g=u_variant(&g,P_LINEAR,!line);
  *d=g,d->c[0]=g.c[1],d->c[1]=g.c[0];
  FR(i,g.n)d->at[i]=255-g.at[g.n-1-i],d->cx[i]=g.cx[g.n-1-i];
  if(ui.tgt==TG_STOP && ui.sp!=line)ui.si=CL(g.n+1-ui.si,0,g.n+1);
  A.col[!line]=ui.seen[!line]=ui.seen[(!line)+2]=d->c[0],F.co=0,u_restyle(line?FS_INK:FS_FILL);
}
static void u_gradient(R *r) {
  Shape *s = u_selected(); Paint *g = s ? f_gpaint(s) : 0;
  if(!g)return u_text(u_row(r),"Drag to draw a gradient",0,DIM);
  int rad = g->kind == P_RADIAL, f = 0;
  if (!u_head(r, g == &s->line ? "Stroke gradient" : "Fill gradient", 20)) return;
  M m = mul(f_key()->m, f_gm(s, g));
  V origin = {rad ? 0 : .5f, 0}, p = app(m, origin), sz = {hypotf(m.a, m.b), hypotf(m.c, m.d)}, size = sz;
  float a = atan2f(m.b, m.a), rot = a * 57.29578f;
  f |= u_xy(u_row(r), &p, "X", "Y", -65536);
  f |= u_xy(u_row(r), &size, rad ? "Rx" : "W", rad ? "Ry" : "H", .1f);
  f |= u_value(u_row(r), "Angle", &rot, -65536);
  R q = u_row(r);
  int reset = u_btn(u_col(q, 0, 2, 4), -1, "Fit to shape", 0) & W_CLICK;
  if (u_btn(u_col(q, 1, 2, 4), -1, "Reverse", 0) & W_CLICK) {
    int line = (g==&s->line)!=(s->kind==S_TEXT);
    u_reverse(line?&A.line:&A.fill,g,line);
  }
  if (!(f || reset) || !(s = u_shape(W_DOWN)) || !(g = f_gpaint(s))) return;
  if (reset) f_fitpaint(s, g);
  else {
    float d = rot * .01745329252f - a, c = cosf(d), t = sinf(d);
    m = mul((M){c, t, -t, c, 0, 0}, mul(m, (M){size.x / MAX(.001f,sz.x), 0, 0, size.y / MAX(.001f,sz.y), 0, 0}));
    m.e = p.x - m.a * origin.x, m.f = p.y - m.b * origin.x;
    M x = f_key()->m; if (s->kind != S_PATH) x = mul(x,s->m);
    g->g = mul(inv(x), m);
  }
  u_shaped();
}
static R u_nodestep(R q,const Shape *s,int i,int j,int compact) {
  int on=(u32)j<s->nn;
  float w=compact?37:ui.row+5;
  if (u_tip(u_btn(u_cut(&q,'l',w), I_PREV, 0, 0), "Previous node") & W_CLICK) F.i = i, F.node = on ? (j + s->nn - 1) % s->nn : s->nn - 1;
  if (u_tip(u_btn(u_cut(&q,'r',w), I_NEXT, 0, 0), "Next node") & W_CLICK) F.i = i, F.node = on ? (j + 1) % s->nn : 0;
  return q;
}
static int u_pointwidth(R q,int i,int j,int quick) {
  Key *k=f_key();
  if(!k || !k->c || (u32)i>=k->c->ns)return 0;
  Shape *s=k->c->s+i;
  if(!s->sel || s->kind!=S_PATH || !s->line.kind || (u32)j>=s->nn)return 0;
  if(quick && q.x1-q.x0>=DP(205))q=u_nodestep(q,s,i,j,1),q.x0+=DP(3),q.x1-=DP(3);
  int px=A.tool==T_WIDTH;
  float amount=s->n[j].w*(px?s->width:100);
  int f=u_slide(q,quick?0:"Width here",&amount,0,px?256:100,px?"%.2f px":"%.0f%%",px?2:1);
  if(f&W_DOWN)F.co=0;
  if(f && (k=f_again(4)) && i<k->c->ns && j<k->c->s[i].nn) {
    s=k->c->s+i;
    R old=f_area(s,ID,0);
    if(px)f_width_at(s,s,j,amount),A.width=s->width;
    else s->n[j].w=amount*.01f;
    F.i=i,F.node=j,f_touch(k->c,join(old,f_area(s,ID,0)));
  }
  return 1;
}
static void u_nodes(R *r) {
  Key *k = f_key(); if (!k || !k->c) return;
  int i = F.i, j = F.node, action = 0;
  if (i < 0 || i >= k->c->ns || !k->c->s[i].sel) { Shape *s = u_selected(); if (!s) return; i = (int)(s - k->c->s), j = -1; }
  Shape *s = k->c->s + i; if (s->kind != S_PATH || !s->nn) return;
  int on = j >= 0 && j < s->nn; R q = u_row(r);
  q=u_nodestep(q,s,i,j,0);
  u_text(q, on ? u_f("Node %d of %d", j + 1, s->nn) : "Choose a node", 1, DIM);
  if (!on) return;
  Node n = s->n[j]; M m = mul(k->m, s->m);
  V p = app(m,(V){n.x,n.y}), in = app(m,(V){n.x+n.ix,n.y+n.iy}), out = app(m,(V){n.x+n.ox,n.y+n.oy});
  int moved = u_xy(u_row(r), &p, "X", "Y", -65536), handle = 0;
  R width=s->line.kind?u_row(r):(R){0};
  q = u_row(r);
  if (u_tip(u_btn(u_col(q, 0, 3, 3), I_PLUS, 0, f_next(s, j) < 0 ? OFF : 0), "Add a node halfway along the next segment") & W_CLICK) action = 1;
  if (u_tip(u_btn(u_col(q, 1, 3, 3), I_MINUS, 0, s->nn <= 2 ? OFF : 0), "Delete this node") & W_CLICK) action = 2;
  if (u_btn(u_col(q, 2, 3, 3), -1, n.ix || n.iy || n.ox || n.oy ? "Corner" : "Smooth", 0) & W_CLICK) action = 3;
  if (u_head(r, "Control points", 22)) {
    handle |= u_xy(u_row(r), &in, "X1", "Y1", -65536);
    handle |= u_xy(u_row(r), &out, "X2", "Y2", -65536);
  }
  if (!(moved || handle || action)) {
    if(!empty(width))u_pointwidth(width,i,j,0);
    return;
  }
  if (!(k=f_edit()) || i >= k->c->ns || j >= k->c->s[i].nn) return;
  s = k->c->s + i; R old = f_area(s, ID, 0); F.i = i, F.node = j;
  if (action == 1 && f_next(s,j) >= 0) F.node = f_split(s,j,.5f);
  else if (action == 2 && s->nn > 2) f_delnode(s,j), F.node = MIN(j,s->nn-1);
  else if (action == 3) f_corner(s,j);
  else {
    Node *a = s->n + j; M x = inv(k->m);
    if (moved) p = app(x,p), a->x = p.x, a->y = p.y;
    if (handle) in = app(x,in), out = app(x,out), a->ix = in.x - a->x, a->iy = in.y - a->y, a->ox = out.x - a->x, a->oy = out.y - a->y;
  }
  f_touch(k->c, join(old, f_area(s, ID, 0)));
}
static void u_arrange(R *r) {
  if (!u_head(r, "Align and arrange", 21)) return;
  static const char *const list[] = {"Left","Centre","Right","Top","Middle","Bottom","Across","Down","Forward","Back"};
  static const int commands[] = {UC_ALEFT,UC_ACENT,UC_ARIGHT,UC_ATOP,UC_AMID,UC_ABOT,UC_DISTH,UC_DISTV,UC_FORW,UC_BACKW};
  R row = {0};
  FR(i, LEN(list)) {
    int n = i < 6 ? 3 : 2, k = i % n;
    if (!k) row = u_row(r);
    int c = commands[i];
    if (u_tip(u_btn(u_col(row, k, n, 2), -1, list[i], 0), u_label(c)) & W_CLICK) ui.cmd = c + 1;
  }
}
static void u_typesample(R q,u32 id,int small,const char *sample) {
  if(ui.mode<M_HASH)return;
  Shape s=small?(Shape){.kind=S_TEXT,.fill=f_solid(HX(0x223e60)),.size=small==2?46:ui.big?19:15,.align=small==2,.alpha=1,.m=ID}:f_shape(S_TEXT);
  if(!small) {
    Shape *t=u_selected();
    if(t && t->kind==S_TEXT)s.alpha=t->alpha,s.glow=t->glow,s.shadow=t->shadow,s.blur=t->blur,s.tint=t->tint,s.fxcol=t->fxcol;
    u_sunk(q,1),q=u_in(q,ui.lw);
  }
  s.font=id;
  if(!u_show(q,u_hash(&s,sizeof s)^font_hash(sample)^(id==FONT_TEMP?fo.key:0)))return;
  s.text=(char *)sample,font_preview=small==2&&id==FONT_TEMP;
  Surf o=ui.s;o.clip=isect(q,o.clip);
  if(!small) {
    int g=DP(6);
    for(int y=o.clip.y0;y<o.clip.y1;y++)for(int x=o.clip.x0;x<o.clip.x1;x++)
      o.p[y*o.w+x]=((x-q.x0)/g+(y-q.y0)/g)&1?HX(0xd1ddea):~0u;
    f_fitpaint(&s,&s.fill),f_fitpaint(&s,&s.line);
  }
  Box a=f_box(&s,ID,0,0);
  float w=q.x1-q.x0-DP(6),h=q.y1-q.y0;
  float z=MIN(ui.k,MIN(w/MAX(1,a.b.x-a.a.x),h/MAX(1,a.b.y-a.a.y)));
  float x=q.x0+DP(3)+(w-z*(a.b.x-a.a.x))*s.align*.5f-a.a.x*z,y=(q.y0+q.y1-z*(a.a.y+a.b.y))*.5f;
  if(z>0)shapes_draw(&s,1,(M){z,0,0,z,x,y},1,0,&o);
  font_preview=0;
}
#include "textui.h"
static void u_fontbtn(R q) {
  int n=font_index(A.font);
  const char *name=n||!A.font?font_names[n]:"Missing font";
  int pick=u_tip(u_btn(q,-1,0,0),u_f("%s    Choose font",name));
  u_icon(u_cut(&q,'r',ui.big?28:19),I_DOWN,0),q.x0+=DP(6),u_text(q,name,0,TXT);
  if(pick&(W_CLICK|W_RIGHT))u_dialog(DLG_FONTS,0);
}
static void u_typeline(R q) {
  int f=u_slide(q,0,&A.tsize,2,640,"%.1f px",2);
  if(f) { if(f&W_DOWN)F.co=0;u_restyle(FS_SIZE); }
  if(ui.hot==ui.id)u_tip(W_HOT,"Text size    Drag to adjust or right-click to type");
}
static int u_alignbtn(R q) {
  static const char *const align[]={"Align left","Centre text","Align right"};
  int change=0;
  FR(i,3) {
    R a=u_col(q,i,3,2);
    if(u_tip(u_btn(a,-1,0,A.align==i?ON:0),align[i])&W_CLICK)A.align=i,change=1;
    a=u_mid(a,14,10);
    FR(j,4) {
      int x=a.x0+j%2*i*DP(2),y=a.y0+DP(j*3);
      u_box((R){x,y,x+DP(14-4*(j%2)),y+ui.lw},0,HX(TXT),HX(TXT),0);
    }
  }
  return change;
}
static void u_typepick(R *r) {
  R q=u_row(r),add=u_cut(&q,'r',ui.row+3);int f=0,how=0,n;
  if(u_tip(u_btn(add,I_PLUS,0,0),"Import a TrueType, OpenType or WOFF font")&W_CLICK)file_pick(6);
  u_cut(&q,'r',2),u_fontbtn(q);
  if((n=u_slide(u_row(r),"Text size",&A.tsize,2,640,"%.1f px",2)))f|=n,how|=FS_SIZE;
  if(u_alignbtn(u_row(r)))f|=W_DOWN,how|=FS_ALIGN;
  float t = A.track * 100, h = A.leading ? A.leading * 100 : 125;
  if((n=u_slide(u_row(r),"Spacing",&t,-20,100,"%.0f%%",1)))f|=n,how|=FS_SPACE,A.track=t*.01f;
  if((n=u_slide(u_row(r),"Line height",&h,50,300,"%.0f%%",1)))f|=n,how|=FS_LEAD,A.leading=h*.01f;
  if(u_check(u_row(r),"Outline text",A.outline)) {
    f=W_DOWN,how|=FS_FILL|FS_EDGE,A.outline^=1;
    if(A.outline && !A.fill.kind)A.fill.kind=P_SOLID;
    if(!A.outline && ui.sp)ui.sp=ui.tgt=0;
  }
  if(A.outline && (n=u_slide(u_row(r),"Outline",&A.edge,.1f,128,"%.1f px",2)))f|=n,how|=FS_EDGE;
  if(f) {if(f&W_DOWN)F.co=0;u_restyle(how);}
  u_textstyles(r);
  if (A.font >= 7 && !font_index(A.font)) u_text(u_row(r), "Missing font. Use + to import", 0, 0x9b4920);
  else u_typesample(u_cut(r, 't', ui.big ? 54 : 43),A.font,0,"Abc 123");
}
static void u_pickshape(R r,int tool,int label) {
  int rect=tool==T_RECTSEL;
  int n=u_combo(r,label?"Shape":0,rect?u_marquees:u_lassos,rect?SEL_N:2,rect?A.marquee:A.polygon);
  if(n>=0)u_selshape(tool,n);
  if(ui.hot==ui.id)u_tip(W_HOT,u_f("%s   %s",rect?"Next shape":"Polygon lasso",u_chord(rect?UC_MARQUEE:UC_POLYGON)));
}
static struct { Fill value,last; R box; int shown; } u_pour;
static void u_fillpreview(int on) {
  if(r_op.k!=O_FILL || (on==u_pour.shown && (!on || !memcmp(&u_pour.last,&u_pour.value,sizeof(Fill)))))return;
  if(on) {
    u_pour.last=u_pour.value;
    Paint p=r_paint(u_pour.value,u_pour.box,!!r_op.under);
    r_applyfill(0,&p,0,u_pour.box,u_pour.value);
  } else r_restore(CANVAS),dirty(u_pour.box);
  u_pour.shown=on;
}
static void u_fillsample(R r,Fill *f,int mask) {
  u_sunk(r,1),r=u_in(r,ui.lw);
  int t=f->kind==INK_TILE;
  if(t) {
    static int x,y;
    int h=u_tip(u_wid(r),"Drag to shift the pattern. Double-click to reset.");
    if(h&(W_HOT|W_HELD))ui.cur=CUR_MOVE;
    if(h&W_DBL)f->x=f->y=0;
    if(h&W_DOWN)x=f->x,y=f->y,ui.own=1;
    if(h&W_DRAG)f->x=CL(x+(int)(ui.x-ui.px),-IMG_MAX,IMG_MAX),f->y=CL(y+(int)(ui.y-ui.py),-IMG_MAX,IMG_MAX);
  }
  if(!u_show(r,UH(u_hash(f,sizeof *f),mask,A.col[0],A.col[1],u_hash(&A.fill,sizeof(Paint)))))return;
  R b=isect(r,ui.s.clip);
  Ink z; Paint p=r_paint(*f,(R){0,0,r.x1-r.x0,r.y1-r.y0},mask);
  r_ink(&z,&p,*f,ID);
  for(int y=b.y0;y<b.y1;y++)for(int x=b.x0;x<b.x1;x++) {
    F4 c=r_inkat(&z,x-r.x0+.5f,y-r.y0+.5f);
    if(mask)c[0]=c[1]=c[2]=r_lum(c);
    ui.s.p[y*ui.w+x]=over(((x^y)&4)?~0u:HX(0xdbe3ec),r_out(r_pm(c)*z.opacity));
  }
}
static void u_fillopts(R *r,Fill *f,int dialog) {
  static const char *const names[]={"Foreground","Background","Gradient","Pattern"},
    *const modes[]={"Reveal","Hide","Gradient","Pattern"},
    *const colours[]={"Original colours","Ink and paper","Ink stencil"};
  int mask=LY.mask && LY.medit;
  R q=u_row(r);
  if(dialog) {
    if(u_tip(u_btn(u_cut(&q,'r',ui.big?74:60),-1,"Reset",0),"Reset fill   R")&W_CLICK)*f=r_plain;
  } else u_cbtn(u_cut(&q,'r',ui.big?44:26),UC_FILL,0);
  u_cut(&q,'r',4);
  int n=u_combo(q,dialog && !ui.big?"Source":0,mask?modes:names,4,f->kind);
  if(n>=0)f->kind=n;
  if(f->kind>=INK_GRAD)lib_pattern(u_row(r),f);
  if(dialog || f->kind>=INK_GRAD) {
    u_cut(r,'t',3),u_fillsample(u_cut(r,'t',ui.big?46:32),f,mask),u_cut(r,'t',4);
  }
  u_slidei(u_row(r),"Opacity",&f->opacity,1,100,"%.0f%%");
  if(f->kind==INK_GRAD) {
    if(u_check(u_row(r),"Radial",f->radial))f->radial^=1;
    if(!f->radial)u_slidei(u_row(r),"Angle",&f->angle,-180,180,"%+.0f\302\260");
  }
  if(f->kind!=INK_TILE)return;
  if((n=u_combo(u_row(r),0,colours,3,f->colour))>=0)f->colour=n;
  u_slidei(u_row(r),"Scale",&f->scale,1,800,"%.0f%%");
  u_slidei(u_row(r),"Angle",&f->angle,-180,180,"%+.0f\302\260");
  if(dialog) {
    q=u_row(r);
    u_slidei(u_col(q,0,2,4),0,&f->x,-IMG_MAX,IMG_MAX,"X  %+.0f px");
    u_slidei(u_col(q,1,2,4),0,&f->y,-IMG_MAX,IMG_MAX,"Y  %+.0f px");
  }
  q=u_row(r);
  if(u_check(u_col(q,0,2,2),"Interpolate",f->smooth))f->smooth^=1;
  if(ui.hot==ui.id)u_tip(W_HOT,"Interpolate pixels when scaling or rotating");
  if(u_check(u_col(q,1,2,2),"Area origin",f->local))f->local^=1;
  if(ui.hot==ui.id)u_tip(W_HOT,"Align to the filled area instead of the canvas");
}
static void u_settings(R *r) {
  int f, n, tool = u_choice(A.tool), stroke = u_stroketool(tool), group = 0, open = 1; Brush *b = tool_brush(tool);
  int shortdeck=ui.big && ui.clip.y1-ui.clip.y0<DP(210);
  R head = u_cut(r, 't', ui.big ? shortdeck ? 34:40 : 24);
  if (stroke && b->pixel && (tool == T_PENCIL || tool == T_ERASER)) {
    u_icon(u_cut(&head, 'l', 24), tool, 0), u_text(head, tool == T_PENCIL ? "Pixel pencil" : "Pixel eraser", 0, 0x1f4d7a);
    R preview=u_cut(r,'t',ui.big && !shortdeck?52:36);
    u_sunk(preview,1),lib_sample(u_in(preview,ui.lw),b,A.col[0]),u_cut(r,'t',4);
    R q = u_row(r); static const int size[] = {1,2,3,4,6,8,12,16};
    FR(i, LEN(size)) if (u_btn(u_col(q,i,LEN(size),1), -1, u_f("%d",size[i]), b->size == size[i] ? ON : 0) & W_CLICK) b->size = size[i];
    u_bsize(u_row(r),b,0);
    if (u_tip(u_check(u_row(r), "Pixel-perfect strokes", A.pixelperfect), "Remove redundant corners on 1 px lines")) A.pixelperfect ^= 1;
    if (tool == T_PENCIL) {
      static const char *const shade[] = {"Normal","Previous colour","Next colour"};
      n = u_combo(u_row(r),"Shade",shade,3,A.shade < 0 ? 1 : A.shade ? 2 : 0);
      PICKS(shade,I_F_BRIGHT,T_BURN,T_DODGE);
      if (n >= 0) A.shade = n == 1 ? -1 : n == 2;
    }
    q = u_row(r);
    if (u_btn(u_col(q,0,2,4),-1,"Palette",0) & W_CLICK) ui.cmd = UC_PINK + 1;
    if (u_btn(u_col(q,1,2,4),-1,"Map colours",u_state(UC_PMAP) ? 0 : OFF) & W_CLICK) ui.cmd = UC_PMAP + 1;
    q = u_row(r);
    if (u_btn(u_col(q,0,2,4),-1,"Grid...",ui.o.tile ? ON : 0) & W_CLICK) ui.cmd = UC_PGRID + 1;
    if (u_btn(u_col(q,1,2,4),-1,"Wrap",A.wrap ? ON : 0) & W_CLICK) ui.cmd = UC_PWRAP + 1;
    if (!u_head(r, "Brush settings", 24)) return;
  } else if (tool>=T_CLONE) {
    u_icon(u_cut(&head,'l',24),tool,0), u_text(head,u_tools[tool].name,0,0x1f4d7a);
    if (VEC) {
      if (u_btn(u_row(r),I_RASTER,"New paint layer",0)&W_CLICK) ui.cmd=UC_LNEW+1;
      return;
    }
    if (u_sampling(tool)) {
      if (u_tip(u_btn(u_row(r),T_PICK,A.source_set ? "Choose another source" : "Tap canvas for source",A.source_set ? 0 : ON),u_f("Set a new sample point. %s-click on the canvas also works",u_apple?"Option":"Alt"))&W_CLICK) A.source_set=0;
    }
    R view=u_cut(r,'t',ui.big?52:36); u_sunk(view,1),lib_sample(u_in(view,ui.lw),b,A.col[0]),u_cut(r,'t',4);
  } else if (stroke) {
    if (tool<=T_ERASER) {
      R z=u_cut(&head,'r',ui.big ? 43:24);
      if (u_tip(u_btn(z,I_UNDO,0,FLAT),u_f("Reset %s brush",u_tools[tool].name))&W_CLICK) lib_default_brush(tool);
      if (u_tip(u_btn(head, tool, *b->name ? b->name : u_tools[tool].name, 0), "Browse all brushes") & W_CLICK) u_fly(LB_BRUSH);
    } else u_icon(u_cut(&head,'l',24),tool,0),u_text(head,u_tools[tool].name,0,0x1f4d7a);
    u_cut(r, 't', 3);
    if (ui.big || ui.clip.y1 - ui.clip.y0 >= DP(130)) {
      R s=u_cut(r,'t',ui.big && !shortdeck?52:36); u_sunk(s,1);
      (tool<=T_ERASER?lib_preview:lib_sample)(u_in(s,ui.lw),b,A.col[0]),u_cut(r,'t',4);
    }
  } else {
    if (u_lineable(tool) && (VEC || tool>=T_PEN)) u_linebutton(u_cut(&head,'r',ui.big?120:76),tool);
    u_icon(u_cut(&head, 'l', 24), tool, 0), u_text(head, u_tools[tool].name, 0, 0x1f4d7a);
    if (tool == T_STAMP) { stamp_panel(r); return; }
    if(tool==T_BUCKET && !u_vectorgrid())u_fillopts(r,&A.bucket,0);
    if(tool==T_WAND || (tool==T_BUCKET && !u_vectorgrid()))if(u_check(u_row(r),"Smooth edges",!A.hardedge))A.hardedge^=1;
    if(tool==T_RECTSEL || tool==T_LASSO) {
      u_pickshape(u_row(r),tool,1);
      if(tool==T_RECTSEL && A.marquee<SEL_ROW) {
        static const char *const ratios[]={"Free","1 : 1","4 : 3","3 : 2","16 : 9","3 : 4","2 : 3","9 : 16"};
        if((n=u_combo(u_row(r),"Ratio",ratios,LEN(ratios),A.ratio))>=0)A.ratio=n;
        if(A.marquee==SEL_ROUND)u_slide(u_row(r),"Corners",&A.corner,0,512,"%.0f px",2);
        if(u_check(u_row(r),"From centre",A.centred))A.centred^=1;
      }
      if(tool==T_LASSO || A.marquee==SEL_ROUND || A.marquee==SEL_OVAL)
        if(u_check(u_row(r),"Smooth edges",!A.hardedge))A.hardedge^=1;
    }
    if (!VEC && tool >= T_ARROW && tool <= T_INK) {
      R q = u_row(r); int needs = tool <= T_WIDTH || tool == T_INK;
      if (!needs) u_text(u_cut(&q, 'l', ui.big ? 96 : 70), "Raster", 0, DIM);
      if (u_tip(u_btn(q, I_VECTOR, "New vector layer", 0), "Keep shapes and text editable on a vector layer") & W_CLICK) ui.cmd = UC_LVEC + 1;
      if (needs) return;
    }
    if (tool == T_GRAD || (tool >= T_ARROW && tool <= T_INK) || (u_vectorgrid() && tool == T_BUCKET)) u_paints(r);
  }
  FR(i, LEN(u_opts)) if (u_opts[i].tools >> tool & 1) {
    if((tool==T_BUCKET && u_vectorgrid()) || (u_opts[i].off==AO(gap) && !A.contig))continue;
    if (u_opts[i].off == AO(width) && u_istext(tool)) continue;
    int ty = u_opts[i].type, o = u_opts[i].off; if (u_opts[i].group != group) group = u_opts[i].group, open = u_head(r, u_groups[group], 7 + group);
    if (!open || (!ui.o.input && ((o==BO(tsize) || o==BO(tdens)) && !(A.devices&DEV_TILT)))) { ui.id+=4; continue; }
    void *v = o < 256 ? (char *)b + o : (char *)&A + o - 256; float *x = v, t = ty == 'a' || ty == '%' ? *x : ty == 'i' ? *(int *)v : *(u8 *)v, k = ty == '%' ? 100 : ty == 'a' ? 360 : ty == 'u' ? 1 / 2.55f : 1; R q = u_row(r); int id = ui.id;
    if (!t && (ty == 'c' || o == BO(round) || o == BO(gscale))) t = 1;
    if (ty == 'f') f=o==BO(size)?u_bsize(q,b,0):u_slide(q,u_opts[i].name,x,u_opts[i].lo,u_opts[i].hi,u_opts[i].fmt,u_opts[i].pw);
    else if (strchr("%auci", ty)) {
      t *= k; float s = ty == 'a' ? 1 : k; const char *fmt = u_opts[i].fmt ? u_opts[i].fmt : "%.0f%%";
      if ((f = u_slide(q, u_opts[i].name, &t, u_opts[i].lo * s, u_opts[i].hi * s, fmt, u_opts[i].pw ? u_opts[i].pw : 1))) { if (ty == 'i') *(int *)v = (int)t; else if (ty == 'u' || ty == 'c') *(u8 *)v = (u8)(t / k + .5f); else *x = t / k; }
    } else if (ty == 'b') { int on = o < 256 ? *(u8 *)v : *(int *)v; if ((f = u_check(q, u_opts[i].name, on))) { if (o < 256) *(u8 *)v ^= 1; else *(int *)v ^= 1; if (o==BO(pixel) && b->pixel) b->size=MAX(1,roundf(b->size)); } }
    else {
      u_text(u_cut(&q, 'l', ui.big ? 96 : 70), u_opts[i].name, 0, TXT), f = 0;
      if (ty == 'o') { static const char *const fo[] = {"Nothing", "Stroke", "Pen lean", "Pen barrel"}; int z=ui.o.input || A.devices&DEV_TWIST ? 4 : A.devices&DEV_TILT ? 3:2;
        if ((n=u_combo(q,0,fo,MAX(z,b->follow+1),b->follow))>=0) b->follow=n;
        PICKS(fo,I_CLOSE,T_VPENCIL,I_INPUT,T_ROTATE); }
      else if (ty == 't') { int z; const char *const *tips = lib_tips(&z); if ((n = u_groupcombo(q, tips, lib_tip_groups(0), z, b->tip)) >= 0) b->tip = n; if(ui.pop==2&&ui.pl==tips)u_pic.draw=u_tipart; }
      else if (ty == 'm') { if ((n = u_groupcombo(q, u_blends, u_mixgroups, B_PASS, b->mode)) >= 0) b->mode = n; }
      else if (ty == 'p') { R z = u_cut(&q, 'l', (q.x1 - q.x0) / ui.k * .43f); if (u_check(z, "Size", b->psize)) b->psize ^= 1; if (u_check(q, "Density", b->pdens)) b->pdens ^= 1; }
      else if (ty == 'e') FR(j, 4) {
        R e = u_col(q, j, 4, 0); float h = j / 3.f, w = DP(7), g = DP(8); V m = {(e.x0 + e.x1) / 2.f, (e.y0 + e.y1) / 2.f + g / 2};
        if (u_btn(e, -1, 0, b->pixel ? OFF : fabsf(b->hard - h) < .17f ? ON : 0) & W_CLICK) b->hard = h;
        V p[4] = {{m.x - w, m.y}, {m.x - w * h, m.y - g}, {m.x + w * h, m.y - g}, {m.x + w, m.y}}; FR(l, 3) u_line(p[l], p[l + 1], ui.lw, HX(b->pixel ? PALE : 0x2b3e54), 0, 0, 0);
      } else {
        R z = u_cut(&q, 'r', ui.row); if (u_btn(q, -1, b->grain ? "Change..." : "Choose...", 0) & W_CLICK) u_fly(LB_GRAIN);
        if (u_tip(u_btn(z, I_CLOSE, 0, FLAT | (b->grain ? 0 : OFF)), "Remove texture") & W_CLICK) b->grain = 0;
      }
    }
    ui.id = id + 4; if (f && (o == AO(width) || o == AO(tsize))) u_restyle(o==AO(tsize)?FS_SIZE:FS_WIDTH);
  }
  if(tool==T_GRAD&&u_vectorgrid())u_gradient(r);
  if(tool==T_WIDTH && VEC && !u_selected())u_text(u_row(r),"Drag across a stroke",0,DIM);
  if ((tool == T_SUBSEL||tool==T_WIDTH) && VEC) u_nodes(r);
  if (u_istext(tool)) u_typepick(r);
  if (tool == T_MOVE || (VEC && (tool == T_ARROW || tool == T_SUBSEL) && u_selected() && u_head(r, "Transform", tool == T_ARROW ? 19 : 23))) u_geometry(r);
  if (VEC && (tool == T_ARROW || tool == T_SUBSEL) && u_selected()) {
    R q = u_row(r);
    if (u_btn(u_col(q, 0, 2, 3), tool == T_SUBSEL ? T_ARROW : T_SUBSEL, tool == T_SUBSEL ? "Move" : "Nodes", 0) & W_CLICK) u_tool(tool == T_SUBSEL ? T_ARROW : T_SUBSEL);
    if(u_btn(u_col(q,1,2,3),T_GRAD,"Gradient",u_selected()->kind==S_SYM?OFF:0)&W_CLICK)u_tool(T_GRAD);
    u_arrange(r);
  }
  if (tool == T_RECTSEL || tool == T_LASSO || tool == T_WAND) {
    static const char *const names[] = {"Replace", "Add", "Subtract", "Intersect"};
    n = u_combo(u_row(r), "Selection", names, 4, ui.selmode); if (n >= 0) ui.selmode = n;
    PICKS(names,T_RECTSEL,I_PLUS,I_MINUS,I_SECT);
    R q=u_row(r);
    if(!u_vectorgrid())u_cbtn(u_cut(&q,'r',ui.big?38:24),UC_FILL,0);
    int back=!D.sel && r_previous();
    if(u_btn(u_col(q,0,3,2),-1,back?"Reselect":"Deselect",D.sel||back?0:OFF)&W_CLICK)ui.cmd=(back?UC_RESELECT:UC_NONE)+1;
    if(u_tip(u_btn(u_col(q,1,3,2),-1,"Refine...",D.sel?0:OFF),u_f("Refine selection   %s",u_chord(UC_REFINE)))&W_CLICK)ui.cmd=UC_REFINE+1;
    if (u_btn(u_col(q, 2, 3, 2), -1, "Crop", D.sel ? 0 : OFF) & W_CLICK) ui.cmd = UC_CROP + 1;
  }
  if ((tool == T_GRAD || tool == T_MOVE || (tool >= T_LINE && tool <= T_STAR)) && u_check(u_row(r), "Constrain", ui.constrain)) ui.constrain ^= 1;
  if (tool >= T_LINE && tool <= T_STAR && u_check(u_row(r), "Draw from centre", ui.vmod & MOD_ALT)) ui.vmod ^= MOD_ALT;
  if (stroke && (BASIC || ui.big)) u_slidei(u_row(r),"Stabiliser",&A.stab,0,15,"%.0f");
  if (stroke && u_head(r, "Quick sizes", 13)) {
    int m = ui.big ? 6 : MAX(5, (int)((r->x1 - r->x0) / ui.k / 32)); R q = {0}; u_cut(r, 't', 4);
    FR(i, LEN(u_sizes)) {
      if (u_sizes[i]>500) break;
      if (i % m == 0) q = u_cut(r, 't', ui.big ? 52 : 34);
      R c = u_col((R){q.x0, q.y0, q.x1 + ui.lw, q.y1 + ui.lw}, i % m, m, 0); c.x1 += ui.lw; int on = fabsf(b->size - u_sizes[i]) < .05f; f = u_wid(c); if (f & W_CLICK) b->size = u_sizes[i];
      u_box(c, 0, HX(on ? 0xcfe5f8 : f & W_HOT ? 0xe4f3fd : 0xfcfdff), HX(on ? 0xb4d7f3 : f & W_HOT ? 0xcfeafb : 0xf5f9fd), HX(on ? 0x5f97c4 : SOFT)); R t = c; t.y0 = t.y1 - DP(14), c.y1 = t.y0 + DP(2);
      lib_tip_preview(c,b,HX(0x2b3e54),u_sizes[i]), u_textx(t, u_f("%g", u_sizes[i]), 1, HX(DIM), ui.em * .84f);
    }
  }
}

static void u_nav(R *r) {
  R b = u_cut(r, 't', ui.sec==Z_PANEL+DK_NAV?MAX(54,(r->y1-r->y0)/ui.k-2*ui.row-9):ui.big ? 150 : 116), in = u_in(b, ui.lw); float s = MIN((in.x1 - in.x0) / (float)D.w, (in.y1 - in.y0) / (float)D.h), w = D.w * s, h = D.h * s; int f = u_wid(b);
  M m = {s, 0, 0, s, roundf((in.x0 + in.x1 - w) / 2), roundf((in.y0 + in.y1 - h) / 2)}; V p[4];
  if (f & (W_DOWN | W_DRAG)) ui.own = 1, ui.c = app(inv(m), (V){ui.x, ui.y}), ui.c = (V){CL(ui.c.x, 0, D.w), CL(ui.c.y, 0, D.h)}, ui.fit = 0;
  u_box(b, 0, HX(0xcad8e8), HX(0xc1d1e3), HX(LINE)); R d = {(int)m.e, (int)m.f, (int)ceilf(m.e + w), (int)ceilf(m.f + h)};
  if (u_show(d, UH(ui.rev, D.w, D.h))) u_blit(isect(d, in), m, 1);
  FR(i, 4) p[i] = app(m, u_doc(i == 1 || i == 2 ? ui.cv.x1 : ui.cv.x0, i > 1 ? ui.cv.y1 : ui.cv.y0));
  R o = u_scissor(isect(ui.clip, in));
  if (ui.fit) u_box(d, 0, 0, 0, HX(0x98b3d1));
  else FR(i, 4) u_line(p[i], p[(i + 1) & 3], ui.lw * 1.4f, HX(0xd8433a), 0, 0, 0);
  u_scissor(o);
  u_cut(r, 't', 3); R q = u_row(r), e = u_cut(&q, 'r', ui.row); u_cut(&q, 'r', 2); float z = ui.z * 100; if (u_slide(q, "Zoom", &z, 2, 12800, "%.0f%%", 4)) u_zoom(z / 100); u_cbtn(e, UC_ZFIT, FLAT);
  q = u_row(r), e = u_cut(&q, 'r', ui.row), u_cut(&q, 'r', 2), z = ui.rot * 57.29578f; if (u_slide(q, "Angle", &z, -180, 180, "%.0f\302\260", 1)) ui.rot = fabsf(z) < 4 ? 0 : z / 57.29578f; u_cbtn(e, UC_VFLIP, FLAT);
}
static struct { u32 *p, h; int w, t, rev; void *id; } u_th[256];
static int u_full(const Cel *c) { if (!c) return 0; if (c->ns) return 1; FR(i, (int)(GRID(c) & 65535) * (int)(GRID(c) >> 16)) if (c->t[i]) return 1; return 0; }
static void u_thumb(R r, int i) {
  int w = r.x1 - r.x0, h = r.y1 - r.y0; Layer *l=CS.l+i; Key *k = key_at(l, D.f); i &= 255;
  if (ui.mode == M_HASH && w > 0 && h > 0 && (u_th[i].rev != ui.rev || u_th[i].w != w || u_th[i].t != h || (!A.play && u_th[i].id != k)) && !ui.held) {
    if (u_th[i].w != w || u_th[i].t != h) u_th[i].p = realloc(u_th[i].p, 4 * w * h), u_th[i].w = w, u_th[i].t = h;
    memset(u_th[i].p, 0, 4 * w * h); float s = MIN(w / (float)D.w, h / (float)D.h); Surf o = {u_th[i].p, w, h, {0, 0, w, h}}; ui.held = 1, ui.wake = 2;
    if (k && k->c && u_full(k->c)) {
      int count; const Adjust *fx=fx_view(l,&count);
      const Cel *c = k->c; M m = inv(mul((M){s, 0, 0, s, (w - D.w * s) / 2, (h - D.h * s) / 2}, k->m));
      int tw = GRID(c) & 65535, a = MIN(D.w, tw * TS), b = MIN(D.h, (int)(GRID(c) >> 16) * TS), n = w < 64 ? 4 : 2;
      FR(y, h) FR(x, w) {
        F4 col = r_all(0);
        FR(j, n) FR(i, n) {
          V v = app(m, (V){x + (i + .5f) / n, y + (j + .5f) / n});
          if (v.x >= 0 && v.x < a && v.y >= 0 && v.y < b) {
            int px = (int)v.x, py = (int)v.y; Tile *t = c->t[(py / TS) * tw + px / TS];
            if (t) {
              u32 p=t->px[py%TS*TS+px%TS];
              if(count)fx_run(fx,count,&p,1,1,px,py);
              col+=r_in(p);
            }
          }
        }
        o.p[y * w + x] = r_out(col * (k->alpha / (n * n)));
      }
    }
    u_th[i].rev = ui.rev, u_th[i].id = k, u_th[i].h = u_hash(o.p, 4 * w * h);
  }
  if (u_show(r, u_th[i].h) && u_th[i].w == w && u_th[i].t == h) { R c = isect(r, ui.s.clip); for (int y = c.y0; y < c.y1; y++) for (int x = c.x0; x < c.x1; x++) ui.s.p[y * ui.w + x] = over(((x - r.x0) / DP(4) + (y - r.y0) / DP(4)) & 1 ? HX(0xffffff) : HX(0xe3e8ee), u_th[i].p[(y - r.y0) * w + x - r.x0]); }
}
#define U_LAYERS(i) for (int i = CS.nl - 1, depth = 256; i >= 0; i--) if (CS.l[i].depth <= depth && (depth = CS.l[i].kind == L_FOLDER && !CS.l[i].open ? CS.l[i].depth : 256, 1))
static void u_maskthumb(R r,int i,int path) {
  Layer *l=CS.l+i;
  int f=u_tip(u_wid(r),u_f("Edit %smask. Shift to disable, %s to select, right-click for options",path?"path ":"",u_apple?"Cmd":"Ctrl"));
  if(f&(W_CLICK|W_RIGHT)) {
    u_lay(i);
    if(f&W_RIGHT)u_context(MN_LAYER,path?2:1);
    else if(path)ui.cmd=1+(ui.mods&MOD_SHIFT?UC_PMTOGGLE:ui.mods&MOD_CTRL?UC_PMSELECT:UC_PMEDIT);
    else ui.cmd=1+(ui.mods&MOD_SHIFT?UC_MTOGGLE:ui.mods&MOD_CTRL?UC_MSEL:UC_MEDIT);
  }
  int active=i==D.lay && (path?l->pedit:l->medit),hide=path?l->phide:l->mhide;
  r=u_in(r,ui.lw);
  u_box(r,1,~0u,~0u,HX(active||f&W_HOT?ACC:LINE)),r=u_in(r,ui.lw);
  if(active)u_box(r,0,HX(ACC),HX(ACC),0),r=u_in(r,ui.lw*2);
  int w=r.x1-r.x0,h=r.y1-r.y0;
  if(w>0 && h>0 && u_show(r,UH(ui.rev,D.w,D.h,hide,path,i,l->pdensity,(int)(l->pfeather*100)))) {
    R v=isect(r,ui.s.clip);
    float s=MIN(w/(float)D.w,h/(float)D.h),dx=(w-D.w*s)*.5f,dy=(h-D.h*s)*.5f;
    Surf m={0};
    if(path) {
      m=r_push(w,h);
      if(m.p) {
        memset(m.p,255,(size_t)w*h*4);
        path_clip(l,(M){s,0,0,s,dx,dy},&m,0);
      }
    }
    for(int y=v.y0;y<v.y1;y++)for(int x=v.x0;x<v.x1;x++) {
      int a=x-r.x0,b=y-r.y0,px=floorf((a+.5f-dx)/s),py=floorf((b+.5f-dy)/s);
      int t=(u32)px>=D.w||(u32)py>=D.h?192:path?(m.p?m.p[b*w+a]>>24:255):l->mask[py*D.w+px];
      ui.s.p[y*ui.w+x]=RGBA(t,t,t,255);
    }
    if(path)r_open--;
  }
  if(path) {
    R e={r.x0,r.y1-DP(7),r.x0+DP(7),r.y1};
    u_box(e,1,HX(0x98e7ff),HX(0x227cbd),HX(0x145392));
  }
  if(hide)u_line((V){r.x0,r.y1},(V){r.x1,r.y0},2*ui.lw,HX(0xe14736),0,0,0);
}
static void u_layname(R r, int i, int id) { char b[24]; if (u_edit(r, id, b, sizeof b) == 2) { if (*b) undo_push(), memcpy(CS.l[i].name, b, sizeof b); } else if (ui.edit != id) u_text(r, CS.l[i].name, 0, TXT); }
static void u_layers(R *r, float space) {
  static const struct { const char *name; int c; } t[] = {{"Keep opacity", offsetof(Layer, alock)}, {"Clip to below", offsetof(Layer, clip)}, {"Lock", offsetof(Layer, lock)}, {"Fill source", offsetof(Layer, src)}};
  static const int cmds[] = {UC_LNEW, UC_LVEC, UC_LFOLD, UC_LDUP, UC_MSET, UC_EFFECTS, UC_LMERGE, UC_LCLEAR, UC_LDEL}; int n, f; float top = r->y0, op = LY.op / 2.55f; R q;
  int compact = ui.big && space < 328;
  if (compact) q = u_row(r);
  R modes = compact ? u_col(q, 0, 2, 4) : u_row(r);
  if (!compact) u_text(u_cut(&modes,'l',ui.big ? 96 : 70),"Mode",0,TXT);
  if ((n = u_groupcombo(modes, u_blends, u_mixgroups, LY.kind == L_FOLDER ? B_N : B_PASS, LY.blend)) >= 0) undo_push(), LY.blend = n, dirty_all();
  if ((f = u_slide(compact ? u_col(q, 1, 2, 4) : u_row(r), compact ? 0 : "Opacity", &op, 0, 100, compact ? "Opacity %.0f%%" : "%.0f%%", 1))) { if (f & W_DOWN) undo_push(); LY.op = (u8)(op * 2.55f + .5f), dirty_all(); }
  int tiny = ui.big && space < 250;
  if (tiny) q = u_row(r);
  FR(i, 4) { if (!tiny && !(i & 1)) q = u_row(r); u8 *v = (u8 *)&LY + t[i].c; if (tiny ? u_btn(u_col(q, i, 4, 2), -1, ((const char *[]){"Alpha", "Clip", "Lock", "Source"})[i], *v) & W_CLICK : u_check(u_col(q, i & 1, 2, 2), t[i].name, *v)) { ras_commit(), undo_push(), v = (u8 *)&LY + t[i].c, *v ^= 1, dirty_all(); } }
  u_cut(r, 't', 2), q = u_cut(r, 't', ui.big ? 40 : 24); FR(i, LEN(cmds)) {
    R b = u_col(q, i, LEN(cmds), 0);
    if (cmds[i] == UC_MSET && LY.mask) {
      int f = u_tip(u_btn(b, I_MASK, 0, LY.medit ? ON : 0), "Toggle mask editing. Right click for options");
      if (f & W_CLICK) ui.cmd = UC_MEDIT + 1;
      if (f & W_RIGHT) u_context(MN_LAYER, 1);
    } else if(cmds[i]==UC_EFFECTS) {
      int f=u_tip(u_btn(b,-1,"fx",LY.lock?OFF:LY.style?ON:0),"Layer style. Right-click for effects");
      if(f&W_CLICK)ui.cmd=UC_EFFECTS+1;
      if(f&W_RIGHT)u_context(MN_LAYER,3);
    } else u_cbtn(b,cmds[i],0);
  }
  u_cut(r, 't', 4); float h = MAX(ui.big ? 48 : 34, space - (r->y0 - top) / ui.k); R box = u_cut(r, 't', h), v = u_in(box, ui.lw), old = ui.clip; u_sunk(box, 1); R c = u_scroll(1, v); float rh = ui.big ? 48 : 32; static int slot;
  U_LAYERS(i) {
    int dir = CS.l[i].kind == L_FOLDER; Layer *l = CS.l + i; R w = u_cut(&c, 't', rh), a = w, eye; if (w.y1 <= v.y0 || w.y0 >= v.y1) { ui.id += 7; continue; } f = u_wid(w); int id = ui.id, on = i == D.lay;
    if (f & W_DOWN) u_lay(i), ui.drag = -1, ui.own = !ui.big || ui.px > a.x1 - DP(34);
    if (f & W_DBL) u_editstart(id, l->name);
    if (f & W_RIGHT) u_lay(i), u_context(MN_LAYER, 0);
    if (f & W_DRAG && ui.own && fabsf(ui.y - ui.py) > DP(5)) ui.own = 1, ui.drag = i;
    if (ui.drag >= 0 && ui.act && u_has((R){w.x0, w.y0, w.x1, w.y1}, ui.x, ui.y)) slot = ui.y < (w.y0 + w.y1) / 2 ? i + 1 : i;
    if (ui.mode == M_ACT && ui.ev == E_UP && ui.drag == i && ui.act == id) { int to = slot > i ? slot - 1 : slot; if (to != i) ras_commit(), lay_move(i, to); ui.drag = -1; break; }
    if (on) u_box(w, 2, HX(0xe0effb), HX(0xc3dff5), HX(0x84b4da)); else if (f & W_HOT) u_box(w, 2, HX(0xf4fafe), HX(0xe6f3fc), HX(0xc3dff3));
    eye = u_cut(&a, 'l', ui.big ? 40 : 22); if (u_tip(u_wid(eye), "Show or hide") & W_CLICK) ras_commit(), undo_push(), CS.l[i].vis ^= 1, dirty_all(), l = CS.l + i;
    if (l->vis) u_iconx(eye, I_EYE, HX(0x2b3e54), HX(0xffffff)); else u_ring((V){(eye.x0 + eye.x1) / 2.f, (eye.y0 + eye.y1) / 2.f}, 1.5f * ui.k, ui.lw, HX(PALE), 0);
    int masks=!!l->mask+!!l->path.c,styles=!!l->style+!!l->nfx;
    int width=CL(((a.x1-a.x0)/ui.k-(ui.big?78:49)-styles*(ui.big?36:23))/(masks+1),ui.big?28:18,ui.big?54:36);
    int indent=CL((int)((a.x1-a.x0)/ui.k)-(width+2)*(masks+1)-(styles+1)*(ui.big?36:23)-32,0,48);
    u_cut(&a,'l',MIN(l->depth*10,indent)); if (l->clip) u_box((R){a.x0, a.y0 + DP(3), a.x0 + DP(2), a.y1 - DP(3)}, 0, HX(0xe2769a), HX(0xe2769a), 0), u_cut(&a, 'l', 4);
    if (dir) { R e = u_cut(&a, 'l', ui.big ? 40 : 24); if (u_wid(e) & W_CLICK) CS.l[i].open ^= 1; u_iconx(u_cut(&e, 'l', 8), l->open ? I_DOWN : I_RIGHT, HX(0x47617d), 0), u_icon(e, I_FOLDER, 0); }
    else {
      R e=u_cut(&a,'l',width+4);
      if(l->pedit||l->medit) { if(u_tip(u_wid(e),"Edit layer")&W_CLICK)u_lay(i),ui.cmd=1+(l->pedit?UC_PMEDIT:UC_MEDIT); } else ui.id++;
      e = u_mid(e,width,ui.big?40:26), u_box(e, 0, ~0u, ~0u, HX(LINE)), u_thumb(u_in(e, ui.lw), i);
    }
    FR(mask,2) {
      if(mask?!!l->path.c:!!l->mask)u_maskthumb(u_mid(u_cut(&a,'l',width+2),width+2,ui.big?42:28),i,mask);
      else ui.id++;
    }
    u_cut(&a,'l',4);
    if(l->lock || !styles) {
      R e=u_cut(&a,'r',16);
      if(l->lock)u_iconx(e,I_LOCK,HX(DIM),HX(0xdfe8f1));
      else if(l->kind==L_VECTOR)u_iconx(e,I_VECTOR,HX(DIM),HX(0xe3f1fc));
      else if(ui.big)u_iconx(e,I_MENU,HX(PALE),0);
    }
    FR(j,2) {
      if((j?!l->nfx:!l->style) || l->lock) { ui.id++;continue; }
      R e=u_cut(&a,'r',ui.big?36:23);
      int act=u_tip(u_btn(u_mid(e,ui.big?34:22,ui.big?36:23),j?I_SLIDERS:-1,j?0:"fx",FLAT),j?u_f("Edit layer adjustments (%d)",l->nfx):"Edit layer style. Right-click for options");
      if(act&W_CLICK)u_lay(i),ui.cmd=1+(j?UC_ADJUST:UC_EFFECTS);
      if(act&W_RIGHT)u_lay(i),u_context(j?MN_FILTER:MN_LAYER,j?0:3);
    }
    R t1 = u_cut(&a, 't', rh / 2 + 1), t2 = a; t2.y1 -= DP(2), t1.y0 += DP(2); u_layname(t1, i, id), u_textx(t2, u_f(l->src ? "%s %d%%  source" : "%s %d%%", u_blends[l->blend], (int)(l->op / 2.55f + .5f)), 0, HX(DIM), ui.em * .88f);
    if (ui.drag >= 0 && ui.act && slot == i + 1 && ui.drag != i) u_box((R){w.x0, w.y0 - ui.lw, w.x1, w.y0 + ui.lw}, 0, HX(ACC), HX(ACC), 0);
  }
  u_scrolled(1, v, c, old);
}

static void u_slab(R *r, const char *s) { u_text(u_row(r), s, 0, DIM); }
static Key *u_keyed(int f) { if (f & W_DOWN) undo_push(); dirty_all(); return key_at(&LY, D.f); }
static void u_rate(R r) {
  float t = D.fps; int f = u_slide(r, "Frame rate", &t, 1, 120, "%.0f fps", 1);
  if (f) { if (f & W_DOWN) undo_push(); D.fps = t, ui.wake = 1; }
}
static void u_clearfx(Shape *s) { s->alpha=1,s->tint=0,s->blur=s->glow=s->shadow=0,s->fxcol=HX(0); }
static void u_resetstyle(void) {
  lib_unstyle(),A.style_alpha=1,A.style_glow=A.style_shadow=A.style_blur=0,A.style_fxcol=HX(0);
  if (F.live && f_live() && !F.down) {
    Key *k=F.live==T_TEXT?f_writekey():f_key();if(!k)return;cel_own(k);Shape *s=f_live();R a=f_area(s,ID,0);
    u_clearfx(s),f_show(k,join(a,f_area(s,ID,0)));
  } else {
    Key *k=VEC?f_selkey():0;
    if (k) {
      FR(i,k->c->ns) if (k->c->s[i].sel) u_clearfx(k->c->s+i);
      u_shaped();
    }
  }
  ui.wake=1;
}
static void u_stylebtn(R *r) {
  if (u_tip(u_btn(u_row(r),I_UNDO,"Reset style",0),"Clear transparency, blur, glow and shadow")&W_CLICK) ui.cmd=UC_CLEARSTYLE+1;
}
static void u_library(int kind,R r) {
  if (kind==LB_STYLE) u_stylebtn(&r),u_cut(&r,'t',4);
  lib_panel(kind,r);
}
static void u_textedit(Shape *s) {
  if (f_locked() || !f_cel())return;
  int i=(int)(s-f_cel()->s);
  u_tool(T_TEXT);
  Cel *c=f_cel();
  if(!c || i<0 || i>=c->ns || c->s[i].kind!=S_TEXT)return;
  f_desel(),s=c->s+i,s->sel=1,F.i=i,F.caret=(int)strlen(t_str(s)),F.anchor=0;
  F.cur=D.cur,F.lay=D.lay,F.f=D.f,F.written=0,F.live=T_TEXT,ui.sheet=0,ui_dirty();
}
static void u_props(R *r) {
  static const struct { const char *name; int off, kinds; float lo, hi, mul; const char *fmt; } o[] = {{"Alpha", offsetof(Shape, alpha), 7, 0, 100, 100, "%.0f%%"}, {"Width", offsetof(Shape, width), 1, 0, 200, 1, "%.1f px"},
    {"Blur", offsetof(Shape, blur), 7, 0, 100, 1, "%.0f px"}, {"Glow", offsetof(Shape, glow), 7, 0, 100, 1, "%.0f px"}, {"Shadow", offsetof(Shape, shadow), 7, 0, 100, 1, "%.0f px"}};
  static const char *const tw[] = {"None", "Motion", "Shape"}, *const act[] = {"None", "Stop", "Go to frame"}; Shape *s = u_selected(); Key *k = key_at(&LY, D.f); int f, n; float t; R q;
  if (s && u_head(r, s->kind == S_SYM ? "Symbol instance" : s->kind == S_TEXT ? "Text" : "Shape", 16)) {
    if (s->kind==S_TEXT) {
      const char *t=t_str(s);
      if (s->font>=T_FACES && !font_index(s->font)) u_text(u_row(r),t,0,DIM);
      else if (strlen(t)>=sizeof ui.buf || strchr(t,'\n')) {
        if (u_btn(u_row(r),T_TEXT,"Edit on canvas",0)&W_CLICK) u_textedit(s);
      } else {
        char b[128]; strcpy(b,t);
        if (u_field(u_row(r),b,128,"Text") && (s=u_shape(ui.first?W_DOWN:0))) t_assign(s,b),ui.first=0,t_bake(s),u_shaped();
      }
      u_typepick(r);
    }
    if (s->kind==S_PATH) {
      R q=u_row(r);u_text(u_cut(&q,'l',ui.big?96:70),"Line",0,DIM),u_linebutton(q,T_ARROW);
    }
    FR(i, LEN(o)) if ((s = u_selected()) && o[i].kinds >> s->kind & 1) { t = *(float *)((char *)s + o[i].off) * o[i].mul; if ((f = u_slide(u_row(r), o[i].name, &t, o[i].lo, o[i].hi, o[i].fmt, 1)) && (s = u_shape(f))) {
        *(float *)((char *)s + o[i].off) = t / o[i].mul;
        if (o[i].off == offsetof(Shape, width)) A.width = s->width;
        u_shaped();
      } }
    FR(i, 2) if ((s = u_selected())) {
      int g = i ? TG_FX : TG_TINT; q = u_row(r), u_text(u_cut(&q, 'l', ui.big ? 96 : 70), i ? "Filter colour" : "Tint", 0, TXT); R c = u_cut(&q, 'l', ui.row * 1.6f); if (u_wid(c) & W_CLICK) ui.tgt = ui.tgt == g ? TG_FG : g; u_chip(u_in(c, DP(2)), i ? s->fxcol : s->tint, ui.tgt == g);
      if (!i) { t = (s->tint >> 24) / 2.55f, u_cut(&q, 'l', 4); if ((f = u_slide(q, 0, &t, 0, 100, "%.0f%%", 1)) && (s = u_shape(f))) s->tint = (s->tint & 0xffffff) | (u32)(t * 2.55f + .5f) << 24, u_shaped(); }
    }
    u_stylebtn(r);
    if (s && s->kind == S_SYM) {
      t = s->sf + 1; if ((f = u_slide(u_row(r), "First frame", &t, 1, D.s[s->sym].nf, "%.0f", 1)) && (s = u_shape(f))) s->sf = (int)t - 1, u_shaped();
      q = u_row(r); if (s && u_check(u_col(q, 0, 2, 4), "Loop", s->loop) && (s = u_shape(W_DOWN))) s->loop ^= 1, u_shaped();
      if (s && u_btn(u_col(q, 1, 2, 4), -1, "Edit symbol", 0) & W_CLICK) sym_edit(s->sym);
    }
  }
  if (VEC && u_selected() && (ui.big || !ui.wide || !dk_on(DK_OPTIONS) || (u_choice(A.tool) != T_ARROW && A.tool != T_SUBSEL)) && u_head(r, "Transform", 19)) u_geometry(r);
  k = key_at(&LY, D.f);
  if (k && u_head(r, u_f("Keyframe %d", k->f + 1), 17)) {
    if ((n = u_combo(u_row(r), "Tween", tw, 3, k->tween)) >= 0) tl_tween(n), k = key_at(&LY, D.f);
    PICKS(tw,I_CLOSE,I_TWEEN,I_SHAPE);
    if (k && k->tween) { t = k->ease * 100; if ((f = u_slide(u_row(r), "Ease", &t, -100, 100, "%.0f", 1))) { u_keyed(f)->ease = t / 100; } t = k->spin; if (k->tween == TW_MOTION && (f = u_slide(u_row(r), "Spin", &t, -10, 10, "%.0f turns", 1))) { u_keyed(f)->spin = (int)t; } }
    if (k) { t = k->alpha * 100; if ((f = u_slide(u_row(r), "Frame alpha", &t, 0, 100, "%.0f%%", 1))) { u_keyed(f)->alpha = t / 100; } if ((n = u_combo(u_row(r), "Action", act, 3, k->act)) >= 0) { u_keyed(W_DOWN)->act = n; }
      if (k->act == ACT_GOTO) { t = k->arg + 1; if ((f = u_slide(u_row(r), "Target", &t, 1, CS.nf, "%.0f", 1))) { u_keyed(f)->arg = (int)t - 1; } } }
  }
  if (u_head(r, "Document", 18)) {
    u_rate(u_row(r));
    q = u_row(r), u_text(u_cut(&q, 'l', ui.big ? 96 : 70), "Paper", 0, TXT); R c = u_cut(&q, 'l', CL((q.x1-q.x0)/ui.k-99,30,ui.row*1.6f)); if (u_wid(c) & W_CLICK) ui.tgt = ui.tgt == TG_PAPER ? TG_FG : TG_PAPER; u_chip(u_in(c, DP(2)), D.bg, ui.tgt == TG_PAPER);
    u_cut(&q, 'l', 6); if (u_check(q, "Transparent", !(D.bg >> 24))) undo_push(), D.bg = D.bg >> 24 ? D.bg & 0xffffff : D.bg | 0xff000000, dirty_all();
    q = u_row(r), u_text(u_cut(&q, 'l', ui.big ? 96 : 70), "Size", 0, TXT); if (u_btn(q, -1, u_f("%d x %d", D.w, D.h), 0) & W_CLICK) ui.cmd = UC_RESIZE + 1;
  }
}
static void u_symbols(R r) {
  static Surf pv; static int key; static u32 ph; R b = u_cut(&r, 't', ui.big ? 130 : 110), q, v, old = ui.clip; int w, h, f; A.sym = CL(A.sym, 0, D.ns - 1); u_sunk(b, 1), b = u_in(b, ui.lw), w = b.x1 - b.x0, h = b.y1 - b.y0;
  int now = UH(ui.rev, A.sym); if (ui.mode == M_HASH && A.sym && w > 0 && h > 0 && (key != now || pv.w != w || pv.h != h)) {
    key = now, pv.p = realloc(pv.p, 4 * w * h), pv.w = w, pv.h = h, pv.clip = (R){0, 0, w, h}, memset(pv.p, 0, 4 * w * h); float s = MIN(w / (float)D.w, h / (float)D.h); render_sym(A.sym, 0, (M){s, 0, 0, s, (w - D.w * s) / 2, (h - D.h * s) / 2}, 1, &pv), ph = u_hash(pv.p, 4 * w * h); }
  if (A.sym && pv.p) u_image(b, &pv, ph); else u_text(b, "No symbol selected", 1, DIM);
  u_cut(&r, 't', 4), q = u_cut(&r, 't', ui.big ? 40 : 24); if (u_tip(u_btn(u_col(q, 0, 4, 2), I_PLUS, 0, 0), "Convert the selection to a symbol") & W_CLICK) ui.cmd = UC_SYM + 1;
  if (u_tip(u_btn(u_col(q, 1, 4, 2), I_TRANSFER, 0, A.sym ? 0 : OFF), "Place on the canvas") & W_CLICK) sym_place(A.sym, ui.c.x, ui.c.y);
  if (u_tip(u_btn(u_col(q, 2, 4, 2), T_PENCIL, 0, A.sym ? 0 : OFF), "Edit the symbol's own timeline") & W_CLICK) sym_edit(A.sym);
  if (u_tip(u_btn(u_col(q, 3, 4, 2), I_TRASH, 0, A.sym ? 0 : OFF), "Delete the symbol") & W_CLICK) sym_del(A.sym), A.sym = 0;
  u_cut(&r, 't', 4), u_sunk(r, 1), v = u_in(r, ui.lw), q = u_scroll(2, v); if (D.ns < 2) u_text(u_row(&q), "  Symbols you create appear here", 0, DIM);
  for (int i = 1; i < D.ns; i++) {
    R c = u_row(&q); f = u_cell(c, A.sym == i); int id = ui.id; if (f & W_DOWN) A.sym = i; if (f & W_DBL) u_editstart(id, D.s[i].name);
    u_icon(u_cut(&c, 'l', 24), I_LIB, 0); R e = u_cut(&c, 'r', 50); e.x1 -= DP(4); char t[24]; if (u_edit(c, id, t, sizeof t) == 2) { if (*t) undo_push(), strcpy(D.s[i].name, t); } else if (ui.edit != id) u_text(c, D.s[i].name, 0, TXT); u_text(e, u_f("%d fr", D.s[i].nf), 2, DIM);
  }
  u_scrolled(2, v, q, old);
}

static const char *const u_directions[]={"Forward","Reverse","Ping-pong","Reverse ping-pong"};
static int u_tagat(int f) {
  TimelineTag t;
  if (u_range(&t) && t.first<=f && f<=t.last) return u_anim.sel-1;
  for (int i=timeline_tags()-1;i>=0;i--) if (timeline_tag(i,&t) && t.first<=f && f<=t.last) return i;
  return -1;
}
static double u_elapsed(int frame) {
  static double seconds;
  static TimelineMeta *meta;
  static float rate;
  static int at;
  if (meta!=D.timing || D.fps!=rate || at!=frame || D.cur) {
    seconds=meta==D.timing && rate==D.fps && at+1==frame && !D.cur ? seconds+timeline_seconds(at):timeline_elapsed(frame);
    at=frame, rate=D.cur?0:D.fps, meta=D.timing;
  }
  return seconds;
}
static void u_tagrail(R q,int cell,int names) {
  R old=ui.clip,b=u_cut(&q,'l',names);
  TimelineTag t;
  int active=u_range(&t),nt=timeline_tags();
  if (nt) {
    if (u_tip(u_btn(u_cut(&b,'r',ui.big?34:23),I_PLUS,0,FLAT),"Add a frame tag")&W_CLICK) u_before(),u_dialog(DLG_TAG,-1);
    int hit=u_tip(u_btn(b,-1,0,FLAT|(active?ON:0)),"Play a tag or all frames");
    if (hit&W_CLICK) u_picktag(b);
    if (hit&W_RIGHT) ui.cmd=UC_TAG+1;
    u_iconx(u_cut(&b,'r',18),I_DOWN,HX(DIM),0),b.x0+=DP(6);
    u_text(b,active?t.name:"All frames",0,active?ACC:TXT);
  } else if (u_tip(u_btn(b,-1,"New tag...",FLAT),"Name a range of frames")&W_CLICK) u_before(),u_dialog(DLG_TAG,-1);
  int f=u_wid(q),at=CL(ui.tf0+(int)floorf((ui.x-q.x0)/cell),0,CS.nf-1);
  static int start;
  if (f&W_DOWN) start=at;
  int drag=(f&W_HELD) && at!=start && fabsf(ui.x-ui.px)>DP(4);
  if (drag && ui.mode==M_ACT) ui.own=1;
  if ((f&W_RIGHT) || ((f&W_DBL) && u_tagat(at)>=0)) u_before(),u_dialog(DLG_TAG,u_tagat(at));
  else if (f&W_CLICK) {
    int i=u_tagat(at);
    if (drag || i<0) {
      u_before(),u_dialog(DLG_TAG,-1),ui.dv[0]=MIN(start,at)+1;
      if (drag) ui.dv[1]=MAX(start,at)+1;
    } else u_selecttag(i+1==active?-1:i,0);
  }
  if (ui.mode<M_HASH) return;
  if (f&W_HOT && ui.mode==M_HASH) {
    if (timeline_tag(u_tagat(at),&t)) u_tip(f,u_f("%s    %d to %d    %s    Click to select, right-click to edit",t.name,t.first+1,t.last+1,u_directions[CL(t.dir,0,3)]));
    else u_tip(f,"Drag across frames to create a tag");
  }
  if (!u_show(q,UH((uintptr_t)D.timing,ui.tf0,cell,nt,active,drag?at:-1,start))) return;
  u_scissor(isect(old,q)),u_box(q,0,HX(0xf3f8ff),HX(0xe6eef9),0);
  int last=ui.tf0+(q.x1-q.x0)/cell;
  if (!nt) u_textx(q,"Drag to name a range",1,HX(DIM),ui.em*.9f);
  FR(j,nt+!!active) {
    int i=j==nt ? active-1:j,sel=active==i+1;
    if ((sel && j!=nt) || !timeline_tag(i,&t) || t.first>last || t.last<ui.tf0) continue;
    int x=q.x0+(t.first-ui.tf0)*cell,y=q.x0+(t.last-ui.tf0+1)*cell-ui.lw;
    R a={x,q.y0,y,q.y1-ui.lw}; u32 c=t.color|0xff000000;
    u_box(a,2,mix(c,~0u,162),mix(c,~0u,92),sel?HX(0x174069):mix(c,HX(0x153453),40));
    if (sel) u_box((R){x,a.y1-ui.lw,y,a.y1},0,HX(0x174069),HX(0x174069),0);
    a.x0=MAX(a.x0,q.x0)+DP(4);
    if (sel && a.x1-a.x0>DP(15)+u_tw(t.name,ui.em*.9f)) u_iconx(u_cut(&a,'l',15),I_PLAY,HX(0x12385d),HX(0x12385d));
    if (a.x1-a.x0>DP(16)) u_textx(a,t.name,0,HX(0x102031),ui.em*.9f);
  }
  if (drag) u_box((R){q.x0+(MIN(start,at)-ui.tf0)*cell,q.y0,q.x0+(MAX(start,at)-ui.tf0+1)*cell,q.y1},1,0x5044a5f6,0x7064aafa,HX(0x874000));
  u_scissor(old);
}
static void u_time(R r) {
  static const int tr[]={UC_FIRST,UC_PREV,UC_PLAY,UC_NEXT,UC_LAST,UC_LOOP,UC_ONION,UC_KEY,UC_BLANK,UC_FRAME,UC_MOTION};
  int f,nf=CS.nf,small=r.x1-r.x0<DP(ui.big?498:295),cur=A.play || ui.cue<nf ? D.f:ui.cue;
  float bh=ui.big?40:22,rh=ui.big?36:18,arrow=ui.big?26:16;
  R h=u_cut(&r,'t',bh),q,v,old=ui.clip;
  if (small) bh=MIN(bh,((h.x1-h.x0)/ui.k-arrow)/8);
  FR(i,LEN(tr)) {
    if (small && (!i || i==4 || i==10)) continue;
    if (!small && (i==5 || i==7)) u_cut(&h,'l',6);
    R b=u_cut(&h,'l',bh);
    if (tr[i]==UC_PLAY && A.play) {
      if (u_tip(u_btn(b,I_PAUSE,0,FLAT|ON),u_f("Pause    %s",u_chord(UC_PLAY)))&W_CLICK) tl_play(0);
    } else {
      int hit=u_cbtn(b,tr[i],FLAT);
      if (tr[i]==UC_ONION) {
        if (hit&W_RIGHT) ui.pop=0,ui.cmd=UC_SKIN+1;
        if (u_tip(u_btn(u_cut(&h,'l',arrow),I_DOWN,0,FLAT),"Onion skin settings")&W_CLICK) ui.cmd=UC_SKIN+1;
      }
      if (tr[i]==UC_PLAY && A.play==0 && ui.mode==M_HASH && (hit&W_HOT)) {
        TimelineTag t;
        u_tip(hit,nf<2?"Add a frame or keyframe to play":u_f("Play %s    %s",u_range(&t)?t.name:"all frames",u_chord(UC_PLAY)));
      }
    }
  }
  if (h.x1-h.x0>DP(96)) {
    u_cut(&h,'l',8),u_text(u_cut(&h,'l',102),u_f("Frame %d / %d",cur+1,nf),0,TXT);
    if (!D.cur && h.x1-h.x0>DP(72)) {
      R b=u_cut(&h,'l',70);
      if (u_tip(u_btn(b,-1,u_f("%.0f ms",timeline_seconds(D.f)*1000),FLAT),"Change the duration of this frame")&W_CLICK) ui.cmd=UC_DURATION+1;
    }
    if (h.x1-h.x0>DP(69)) u_text(u_cut(&h,'l',67),u_f("%.2f s",u_elapsed(MIN(cur,nf))),1,DIM);
    if (!D.cur && h.x1-h.x0>DP(75) && u_tip(u_btn(u_cut(&h,'l',74),I_KEY,"Tags",FLAT),"Edit frame tags")&W_CLICK) ui.cmd=UC_TAG+1;
    if (h.x1-h.x0>DP(168)) u_rate(u_cut(&h,'r',164));
  }
  u_cut(&r,'t',2); R box=r;
  u_wid(box),u_sunk(box,1),r=u_in(r,ui.lw);
  int names=ui.big?132:150;
  R tags={0};
  if (!D.cur && (timeline_tags() || (nf>1 && ui.big)) && r.y1-r.y0>=DP(ui.big?112:63)) tags=u_cut(&r,'t',ui.big?30:18);
  R bar=u_cut(&r,'b',ui.big?18:9),ru=u_cut(&r,'t',ui.big?26:18),nm=u_cut(&ru,'l',names);
  int x0=ru.x0,x,base=ui.big?20:11;
  int cell=DP(base*u_anim.zoom);
  float wheel=ui.wdy;
  if (!ui.big) {
    u_text(u_cut(&nm,'l',58),"  Layers",0,DIM);
    if (u_tip(u_btn(u_cut(&nm,'l',23),I_MINUS,0,FLAT),"Narrow timeline cells")&W_CLICK) u_anim.zoom=MAX(.7f,u_anim.zoom-.2f);
    if (u_tip(u_btn(u_cut(&nm,'r',23),I_PLUS,0,FLAT),"Widen timeline cells")&W_CLICK) u_anim.zoom=MIN(2.4f,u_anim.zoom+.2f);
    if (u_tip(u_btn(nm,-1,u_f("%.0f%%",u_anim.zoom*100),FLAT),"Reset timeline scale")&W_CLICK) u_anim.zoom=1;
  }
  if (ui.mode==M_ACT && ui.ev==E_WHEEL && ui.hot/U_ID==ui.sec && u_has(box,ui.x,ui.y)) {
    static float rem;
    if (ui.mods&MOD_CTRL) {
      float x=MAX(0,ui.x-x0);
      u_anim.zoom=CL(u_anim.zoom*expf(-.006f*wheel/ui.ds),.7f,2.4f);
      ui.tf0+=(int)roundf(x/cell-x/DP(base*u_anim.zoom)),ui.wdy=0;
    } else {
      rem+=ui.wdx;
      if (ui.mods&MOD_SHIFT || ui.y<ru.y1 || !u_sc[6].max) rem+=ui.wdy,ui.wdy=0;
      int steps=(int)(rem/cell); rem-=steps*cell,ui.tf0+=steps;
    }
    ui.prefms=ui.ms+1300;
  }
  cell=DP(base*u_anim.zoom);
  int shown=MAX(1,(ru.x1-x0)/cell),max=MAX(0,nf+10-shown);
  static int focus,layout;
  if ((cur!=focus || layout!=ru.x1-x0 || A.play) && (cur<ui.tf0 || cur>=ui.tf0+shown)) ui.tf0=MAX(0,cur-MIN(2,shown-1));
  focus=cur,layout=ru.x1-x0,ui.tf0=CL(ui.tf0,0,max);
  if (!empty(tags)) u_tagrail(tags,cell,names);
  f=u_wid(ru);
  if (f&(W_DOWN|W_DRAG|W_RIGHT)) {
    int to=CL(ui.tf0+(int)floorf((ui.x-x0)/cell),0,nf-1);
    if (A.play) tl_play(0);
    ui.own=!ui.big || fabsf(ui.x-ui.px)>DP(4),ui.cue=0;
    if (to!=D.f) tl_goto(to);
  }
  if (f&W_DBL && !D.cur) ui.cmd=UC_DURATION+1;
  if (f&W_RIGHT) u_context(MN_TIME,0);
  if (f&W_HOT && ui.mode==M_HASH) {
    int t=ui.tf0+(int)(ui.x-x0)/cell;
    u_tip(f,t<nf ? u_f("Frame %d    %.1f ms    Double-click to edit    %s+wheel to zoom",t+1,timeline_seconds(t)*1000,u_apple?"Cmd":"Ctrl"):"Drag to scrub");
  }
  u_box((R){x0,ru.y0,ru.x1,ru.y1},0,HX(0xf7fafd),HX(0xe2ebf5),0),u_box((R){x0,ru.y1-ui.lw,ru.x1,ru.y1},0,HX(LINE),HX(LINE),0);
  R clip=u_scissor(isect(old,ru));
  for (int i=ui.tf0;(x=x0+(i-ui.tf0)*cell)<ru.x1;i++) {
    int big=(i+1)%5==0 || !i;
    u_box((R){x,ru.y1-DP(big?5:3),x+ui.lw,ru.y1},0,HX(LINE),HX(LINE),0);
    if (big) u_textx((R){x+ui.lw*2,ru.y0,x+cell*5,ru.y1-DP(2)},u_f("%d",i+1),0,HX(i<nf?0x47617d:PALE),ui.em*.84f);
  }
  u_scissor(clip);
  if (ui.big) {
    if (!D.cur && u_tip(u_wid(nm),"Frame duration")&(W_CLICK|W_RIGHT)) ui.cmd=UC_DURATION+1;
    u_text(nm,u_f("%d / %d   %g fps",cur+1,nf,D.fps),1,DIM);
  }
  u_cut(&bar,'l',names);
  if (max) ui.tf0=(int)roundf(u_bar(bar,0,ui.tf0/(float)max,shown/(float)(nf+10))*max);
  else ui.id++,ui.tf0=0;
  v=r,q=u_scroll(6,r),ui.wdy=wheel;
  static int move=-1,held;
  int slot=-1,line=0;
  if (ui.mode==M_ACT && (ui.ev==E_DOWN || !ui.act || ui.act!=held)) move=-1;
  U_LAYERS(i) {
    int on = i == D.lay; Layer *l = CS.l + i; R c = u_cut(&q, 't', rh), a = c, e; a.x1 = x0, c.x0 = x0; if (c.y1 <= v.y0 || c.y0 >= v.y1) { ui.id += 4; continue; }
    f=u_tip(u_wid(a),"Drag to reorder layers. Double-click to rename. Right-click for options");
    int id=ui.id;
    if (f&W_DOWN) u_lay(i),ui.cue=0,held=id,ui.own=!ui.big || ui.x<a.x0+DP(28);
    if (f&W_DBL) u_editstart(id,l->name);
    if (f&W_RIGHT) u_lay(i),u_context(MN_LAYER,0);
    if (f&W_DRAG && ui.own && fabsf(ui.y-ui.py)>DP(4) && ui.edit!=id) move=i;
    if (ui.act==held && u_has(a,ui.x,ui.y)) {
      int top=ui.y<(a.y0+a.y1)*.5f;
      slot=i+top,line=top?a.y0:a.y1;
    }
    u_box(a, 0, HX(on ? 0xdcedfb : f & W_HOT ? 0xeef7fd : 0xffffff), HX(on ? 0xc6e1f6 : f & W_HOT ? 0xe2f1fb : 0xfafcfe), 0), u_cut(&a, 'l', 3 + l->depth * 8.f), u_icon(u_cut(&a, 'l', 18), l->kind == L_FOLDER ? I_FOLDER : l->kind == L_VECTOR ? I_VECTOR : I_RASTER, 0), u_cut(&a, 'l', 3);
    FR(z, 2) { e = u_cut(&a, 'r', ui.big ? 30 : 18); u8 *p = z ? &l->vis : &l->lock; if (u_tip(u_wid(e), z ? "Show or hide" : "Lock") & W_CLICK) ras_commit(), undo_push(), l = CS.l + i, p = z ? &l->vis : &l->lock, *p ^= 1, dirty_all();
      if (*p) u_iconx(e, z ? I_EYE : I_LOCK, HX(0x47617d), HX(z ? 0xffffff : 0xdfe8f1)); else u_ring((V){(e.x0 + e.x1) / 2.f, (e.y0 + e.y1) / 2.f}, 1.2f * ui.k, ui.lw, HX(PALE), 0); }
    u_layname(a, i, id);

    f = u_wid(c); int at = MAX(0, ui.tf0 + (int)floorf((ui.x - x0) / cell)), y = c.y1 - ui.lw; static int from; Key *k = key_at(l, at);
    if (f&W_HOT && ui.mode==M_HASH) u_tip(f,at<nf ? u_f("Frame %d    %.1f ms    %s    Right-click for options",at+1,timeline_seconds(at)*1000,k && k->f==at?"Drag the keyframe":"Double-click for a keyframe") : u_f("Frame %d    Double-click for a keyframe",at+1));
    if (f & (W_DOWN | W_RIGHT)) { if (A.play) tl_play(0); u_lay(i), ui.cue = at >= nf ? at : 0, tl_goto(MIN(at, nf - 1)), ui.dragto = at, l = CS.l + i, k = key_at(l, at), ui.drag = -1, from = k && k->f == at && f & W_DOWN ? at : -1; if (f & W_RIGHT) u_context(MN_TIME, 0); }
    if (f & W_DBL) ui.cmd = !k || k->f!=at ? UC_KEY+1 : D.cur ? 0 : UC_DURATION+1;
    if (f & W_DRAG) { if (from >= 0) ui.own = !ui.big || fabsf(ui.x-ui.px)>DP(4), ui.dragto = at; else if (!ui.big) ui.cue = at >= nf ? at : 0, tl_goto(MIN(at, nf - 1)); }
    if (ui.mode == M_ACT && ui.ev == E_UP && ui.act == ui.id && from >= 0) { if (ui.dragto != from && f & (W_HOT | W_HELD) && fabsf(ui.x - ui.px) > cell / 2) tl_movekey(i, from, ui.dragto); from = -1; }
    if (u_show(c, UH(ui.tf0, cell))) {
      R g = isect(c, ui.s.clip); for (int yy = g.y0; yy < g.y1; yy++) for (int xx = g.x0; xx < g.x1; xx++) { int d = xx - x0, i5 = (ui.tf0 + d / cell + 1) % 5 == 0; ui.s.p[yy * ui.w + xx] = yy >= y || d % cell >= cell - ui.lw ? HX(0xdde6ef) : i5 ? HX(0xeef3f8) : ~0u; }
    }
    if (ui.mode < M_HASH || (ui.mode == M_DRAW && empty(isect(c, ui.s.clip)))) continue;
    k = key_at(l, ui.tf0);
    for (int m = k ? (int)(k - l->k) : 0; m < l->nk; m++) {
      Key *p = l->k + m; int end = m + 1 < l->nk ? p[1].f : nf, a0 = x0 + (p->f - ui.tf0) * cell, a1 = x0 + (end - ui.tf0) * cell; if (a0 >= c.x1) break;
      int full = u_full(p->c);
      R s = {a0, c.y0, a1 - ui.lw, y}, sc = u_scissor(isect(ui.clip, c)); u32 t = p->tween == TW_MOTION ? 0xc5d3f8 : p->tween == TW_SHAPE ? 0xc3e6c6 : full ? 0xd9e0e8 : 0xffffff; u_box(s, 0, HX(t), HX(t), 0), u_box((R){s.x1, s.y0, s.x1 + ui.lw, s.y1}, 0, HX(0x8b9cb0), HX(0x8b9cb0), 0);
      V d = {a0 + (cell - ui.lw) / 2.f, c.y1 - DP(ui.big ? 12 : 6)}, z = {a1 - cell * .4f, d.y}; u_ring(d, 2.4f * ui.k, ui.lw, HX(0x22303f), full ? HX(0x22303f) : HX(0xffffff)); if (p->act) u_textx((R){a0, c.y0, a0 + cell, c.y0 + DP(9)}, "a", 1, HX(ACC), ui.em * .75f);
      if (p->tween && end - p->f > 1) { float g = 2.5f * ui.k; u32 k2 = HX(p->tween == TW_MOTION ? 0x3d5bb5 : 0x2f7d3c); u_line((V){d.x + 4 * ui.k, d.y}, z, ui.lw, k2, 0, m + 1 < l->nk ? 0 : DP(3), 0), u_line((V){z.x - g, z.y - g}, z, ui.lw, k2, 0, 0, 0), u_line((V){z.x - g, z.y + g}, z, ui.lw, k2, 0, 0, 0); }
      u_scissor(sc);
    }
    if (on && cur >= ui.tf0) { x = x0 + (cur - ui.tf0) * cell; R s = {x, c.y0, x + cell - ui.lw, y}; if (x < c.x1) u_box(s, 0, 0x5cd0802a, 0x5cd0802a, HX(ACC)); }
    if (from >= 0 && ui.act == ui.id && ui.dragto != from) { x = x0 + (ui.dragto - ui.tf0) * cell; u_box((R){x, c.y0, x + cell - ui.lw, y}, 0, 0x40d0802a, 0x40d0802a, HX(ACC)); }
  }
  if (move>=0 && ui.act==held && slot>=0 && u_has(v,ui.x,ui.y)) {
    int to=slot>move?slot-1:slot;
    if (to!=move) {
      if (ui.mode==M_ACT && ui.ev==E_UP) u_before(),ras_commit(),lay_move(move,to),move=-1;
      else u_box((R){v.x0,line-ui.lw,v.x1,line+ui.lw},0,HX(ACC),HX(ACC),0);
    }
  }
  u_scrolled(6, v, q, old);
  if (cur >= ui.tf0 && (x = x0 + (cur - ui.tf0) * cell) < v.x1) { R p = {x, ru.y0 + DP(1), x + cell - ui.lw, ru.y1 - ui.lw}; int c = (p.x0 + p.x1) / 2; u_box(p, 1, 0x60524be8, 0x8a4038d8, HX(0xb3261e)), u_box((R){c, ru.y1, c + ui.lw, v.y1}, 0, HX(0xd8433a), HX(0xd8433a), 0); }
  u_box((R){x0 - ui.lw, ru.y0, x0, v.y1}, 0, HX(LINE), HX(LINE), 0);
}

typedef struct { const char *name; float lo,hi,at; char fmt; } UFParam;
#define Y(k,n,g,h,...) [k]=n,
static const char *const u_fnames[]={U_FILTERS(Y)};
#undef Y
#define Y(k,n,g,h,...) [k]=g,
static const char *const u_fgroups[]={U_FILTERS(Y)};
#undef Y
#define Y(k,n,g,h,...) [k]={__VA_ARGS__},
static const UFParam u_fadj[F_N][3]={U_FILTERS(Y)};
#undef Y
#undef U_FILTERS
#undef BASE_FILTERS
static int u_fcmd(int k) { return k<F_ALPHACUT ? UC_F_HUE+k : UC_F_ALPHACUT+k-F_ALPHACUT; }
#undef U_FCMD
static struct { float v[3]; int set; V point; u32 col[2]; } u_fhist[F_N];
static float u_hist[256];
static struct { int on,at; u32 rev; } u_adj;
#include "fxsettings.h"
static int u_hashist(int k) { return k==F_CURVE || k==F_LEVELS || k==F_THRESHOLD; }
static void u_histogram(void) {
  memset(u_hist,0,sizeof u_hist);
  Key *k=key_at(&LY,D.f);
  const Cel *src=u_adj.on?(k?k->c:0):r_op.src;
  if(!src)return;
  R b=isect(r_bounds(src),CANVAS);
  if (empty(b)) return;
  int step=1+(int)sqrtf((b.x1-b.x0)*(b.y1-b.y0)/131072.f); float top=1;
  for (int y=b.y0+step/2;y<b.y1;y+=step) for (int x=b.x0+(y*107%step);x<b.x1;x+=step) {
    Tile *t=src->t[y/TS*(GRID(src)&65535)+x/TS]; u8 m;
    u32 c=t?t->px[y%TS*TS+x%TS]:0;
    if(c && u_adj.on)fx_run(fx_stage.fx,u_adj.at,&c,1,1,x,y);
    u32 a=c>>24;
    if (!a) continue;
    float mval=ui.fk==F_CURVES && uf.channel?CH(c,uf.channel-1):r_lum(r_in(c));
    int j=CL((int)(mval*255/a+.5f),0,255);
    u_hist[j]+=a * (u_adj.on?255:r_cov(D.sel,x,y,1,&m)[0]),top=MAX(top,u_hist[j]);
  }
  FR(i,256) u_hist[i]=sqrtf(u_hist[i]/top);
}
static void u_fload(int k,int recall) {
  ui.fk=k,ui.edit=0,u_sc[8].off=0;
  FR(i,3) ui.fv[i]=recall&&u_fhist[k].set?u_fhist[k].v[i]:u_fadj[k][i].at;
  ui.dv[2]=ui.fv[0]==ui.fv[1];
  uf_load(k,recall&&u_fhist[k].set);
}
static float u_fval(int i) { return ui.fv[i]/MAX(1,u_fadj[ui.fk][i].hi); }
static void u_adjsel(int i) {
  u_adj.at=i,ui.dv[7]=0;
  Adjust *q=fx_stage.fx+i;
  u_fload(q->kind,0),fx_data=q->data;
  FR(j,3)ui.fv[j]=q->v[j]*MAX(1,u_fadj[q->kind][j].hi);
}
static void u_adjadd(void) {
  int i=fx_stage.n++;
  fx_stage.fx[i]=fx_adjust(ui.fk,u_fval(0),u_fval(1),u_fval(2)),u_adjsel(i);
}
static void u_adjstart(int add) {
  if(add)ras_cancel();else ras_commit();
  u_adj.on=1,u_adj.rev=D.rev;
  if((fx_stage.n=LY.nfx))memcpy(fx_stage.fx,LY.fx,LY.nfx*sizeof(Adjust));
  if(add || !LY.nfx) {
    if(!add)u_fload(F_HUE,0);
    u_adjadd();
  } else u_adjsel(LY.nfx-1);
}
static void u_fpreview(int end) {
  if(u_adj.on) {
    int n=fx_stage.n,sz=n*(int)sizeof(Adjust);
    if(u_adj.rev!=D.rev)end=-1;
    if(n && end>=0) {
      Adjust *q=fx_stage.fx+u_adj.at;
      if(ui.fk!=q->kind)q->kind=ui.fk,q->ink=fx_adjust(ui.fk,0,0,0).ink,q->data=(Tone){0};
      if(ui.fk>=F_CURVES && ui.fk<=F_MIXER)q->data=fx_data;
      FR(i,3)if(ui.fv[i]!=q->v[i]*MAX(1,u_fadj[ui.fk][i].hi))q->v[i]=u_fval(i);
    }
    fx_stage.layer=end?0:&LY;
    if(end==1 && (n!=LY.nfx || (n && memcmp(fx_stage.fx,LY.fx,sz)))) {
      Adjust *p=sz?r_dup(fx_stage.fx,sz):0;
      if(!sz || p)undo_push(),free(LY.fx),LY.fx=p,LY.nfx=n;
      else toast("Not enough memory to update adjustments");
    }
    if(end<0 || end==1)u_adj.on=0;
    return dirty_all();
  }
  if(end==0 && uf_need(ui.fk))end=2;
  if(end==1)u_flast=ui.fk,u_fhist[ui.fk].set=1,memcpy(u_fhist[ui.fk].v,ui.fv,sizeof ui.fv),uf_save(ui.fk);
  uf_prepare(ui.fk),filter_preview(ui.fk,u_fval(0),u_fval(1),u_fval(2),end);
  if(end==1 || end<0)fx_brush.on=0;
}
static void u_frepeat(void) {
  u_fload(u_flast,1),memcpy(fx_brush.c,u_fhist[ui.fk].col,sizeof fx_brush.c);
  const char *why=uf_need(ui.fk);
  if(why)toast(why);else u_fpreview(1);
  fx_brush.on=0;
}
#include "gallery.h"
static int u_fbelow(void) { return ((ui.dlg!=DLG_STYLE && !u_surface(ui.dlg)) || ui.h>=ui.w) && ui.big && (ui.w<DP(520) || (ui.h>ui.w && ui.w<DP(740))); }
static int u_froom(void) { return (int)(ui.h/ui.k*(u_fbelow()?.68f:1.f))-(u_fbelow()?0:12); }
static int u_fshort(void) { return ui.big && u_froom()<526; }
static int u_fgraphic(int k) {
  switch (k) {
    case F_CUSTOM:return ui.big?188:120;
    case F_CURVES:case F_SHEAR:return CL(u_froom()-(ui.big?286:211),90,ui.big?208:173);
    case F_CURVE: return ui.big?CL(u_froom()-(u_fshort()?136+38*(u_adj.on?5:4):382),56,144):CL((int)(ui.h/ui.k)-195,55,118);
    case F_LEVELS: case F_THRESHOLD: return ui.big?82:62;
    case F_GRADMAP: case F_MOSAIC: case F_INVERT: case F_GRAY: return ui.big?42:24;
    case F_HUE: case F_TINT: return 14;
    case F_BALANCE: return 15;
    default: return 0;
  }
}
static int lq_height(void);
static int u_fheight(void) {
  if(ui.dlg==DLG_FILT && uf.browse)return MIN(ui.big?640:540,MAX(234,u_froom()));
  if(ui.dlg==DLG_WARP)return lq_height();
  if(ui.dlg==DLG_PLANE)return ui.big?MIN(384,MAX(246,u_froom())):260;
  if(ui.dlg==DLG_LENS)return MIN(MAX(208,u_froom()),ui.big?478:256);
  if(ui.dlg==DLG_STYLE)return MIN(MAX(300,u_froom()),ui.big?606:420);
  if(ui.dlg==DLG_FILL) {
    int k=u_pour.value.kind,n=k==INK_TILE?8:k==INK_GRAD?5:2;
    return MIN((ui.big?u_fshort()?166:196:138)+n*(ui.big?u_fshort()?38:42:20),MAX(218,u_froom()));
  }
  if(ui.dlg==DLG_REFINE)return MIN(ui.big?u_fshort()?366:428:246,MAX(218,u_froom()));
  if(u_adj.on && !fx_stage.n)return ui.big?178:118;
  int n=0;
  FR(i,3) n+=!!u_fadj[ui.fk][i].name;
  n+=u_adj.on?2:!D.sel && fx_live(ui.fk) && LY.nfx<FX_LIMIT;
  n+=uf_rows(ui.fk);
  int h=(u_fshort()?136+38*n:ui.big?172+42*n:118+21*n)+u_fgraphic(ui.fk);
  return MIN(h,MAX(226,u_froom()));
}
static R u_port(void) {
  R r=ui.cv;
  if(!u_previewing() || (unsigned)ui.fk>=F_N)return r;
  if(u_fbelow())r.y1=MAX(r.y0+DP(60),ui.h-DP(u_fheight()+8));
  else if(ui.o.lefty)r.x0=MAX(r.x0,DP(ui.dlg==DLG_STYLE?382:ui.dlg==DLG_WARP?314:344));
  else r.x1=MIN(r.x1,ui.w-DP(ui.dlg==DLG_STYLE?382:ui.dlg==DLG_WARP?314:344));
  return r.x1-r.x0<DP(140)?ui.cv:r;
}
static int u_fgraph(R r) {
  int curve=ui.fk==F_CURVE,threshold=ui.fk==F_THRESHOLD;
  int e=u_tip(u_wid(r),curve?"Drag a handle to adjust the curve. Right-click resets it":threshold?"Drag the threshold":"Drag the black and white points");
  u_sunk(r,1); R q=u_in(r,DP(3));
  u_ramp(u_cut(&q,'b',7),(u32[]){HX(0),~0u},2),u_cut(&q,'b',3);
  q=u_in(q,DP(4)); float w=MAX(1,q.x1-q.x0),h=MAX(1,q.y1-q.y0),x=u_clamp((ui.x-q.x0)/w);
  if (e&(W_DOWN|W_RIGHT)) ui.own=1,ui.dv[1]=curve?(int)(x>.35f)+(int)(x>.65f):threshold?0:x*510>ui.fv[0]+ui.fv[2]?2:0;
  int j=ui.dv[1];
  if (e&W_RIGHT) ui.fv[j]=u_fadj[ui.fk][j].at;
  if (e&(W_DOWN|W_DRAG)) {
    if (curve) {
      float at=(j+1)*.25f,base=at,k=1;
      FR(i,3) {
        float weight=r_curve(at,i==0,i==1,i==2)-at;
        if (i==j) k=weight; else base+=weight*u_fval(i);
      }
      ui.fv[j]=roundf(CL(((q.y1-ui.y)/h-base)/k,-1.f,1.f)*100);
    } else ui.fv[j]=threshold?roundf(x*255):j?MAX(ui.fv[0]+1,roundf(x*255)):MIN(ui.fv[2]-1,roundf(x*255));
  }
  if (ui.mode>=M_HASH && !empty(isect(r,ui.clip))) {
    FR(i,256) if (u_hist[i]>0) {
      int x0=q.x0+(int)(i*w/256),y1=(int)(u_hist[i]*h+.5f);
      u_box((R){x0,q.y1-y1,MAX(x0+1,q.x0+(int)((i+1)*w/256)),q.y1},0,HX(0xc4dced),HX(0x97b8d5),0);
    }
    if (curve) {
      FR(i,3) {
        float xt=q.x0+w*(i+1)/4,yt=q.y0+h*(i+1)/4;
        u_line((V){xt,q.y0},(V){xt,q.y1},ui.lw,HX(0xc1d5e3),0,0,0);
        u_line((V){q.x0,yt},(V){q.x1,yt},ui.lw,HX(0xc1d5e3),0,0,0);
      }
      V p={q.x0,q.y1},dots[3];
      u_line(p,(V){q.x1,q.y0},ui.lw,HX(0x7398b4),0,DP(4),0);
      for (int i=1;i<=96;i++) {
        float t=i/96.f,v=r_curve(t,u_fval(0),u_fval(1),u_fval(2));
        V m={q.x0+w*t,q.y1-h*v};
        u_line(p,m,ui.k*1.8f,HX(0x185fa8),0,0,0),p=m;
        if (!(i%24)&&i<96) dots[i/24-1]=m;
      }
      FR(i,3) u_ring(dots[i],(ui.big?6:4)*ui.k,ui.k*1.5f,HX(0x114b7f),i==j && (e&W_HELD)?HX(0xffbb52):~0u);
    } else FR(i,threshold?1:2) {
      float a=q.x0+w*u_fval(i*2);
      u_line((V){a,q.y0},(V){a,q.y1},2*ui.k,HX(ACC),0,0,0);
      u_ring((V){a,q.y1},(ui.big?6:4)*ui.k,ui.k*1.5f,HX(ACC),i?~0u:HX(0x151b22));
    }
  }
  return e&(W_DOWN|W_DRAG|W_RIGHT);
}
static int u_adjbar(R r) {
  static char rows[FX_LIMIT][72];
  static const char *list[FX_LIMIT];
  int n=fx_stage.n,i=u_adj.at,b=ui.big?36:23;
  Adjust *a=fx_stage.fx;
  if(!n) {
    if(u_btn(r,I_PLUS,"Add adjustment",0)&W_CLICK) { u_fload(F_HUE,0),u_adjadd();return 1; }
    return 0;
  }
  FR(j,n) {
    snprintf(rows[j],sizeof rows[j],"%d   %s%s",j+1,u_fnames[a[j].kind],a[j].mute?"   (off)":"");
    list[j]=rows[j];
  }
  R q=u_cut(&r,'r',b*4);
  u_cut(&r,'r',4);
  list[i]=u_f("Step %d of %d",i+1,n);
  int sel=u_combo(r,0,list,n,i);
  list[i]=rows[i];
  if(sel>=0)u_adjsel(sel);
  const char *tip[]={"Move earlier","Move later","Add adjustment","Remove adjustment"};
  int icons[]={I_PREV,I_NEXT,I_PLUS,I_TRASH},off[]={!i,i==n-1,n>=FX_LIMIT,0};
  FR(j,4)if(u_tip(u_btn(u_col(q,j,4,0),icons[j],0,off[j]?OFF:0),tip[j])&W_CLICK) {
    if(j==2)u_fload(F_HUE,0),u_adjadd();
    else if(j==3) {
      memmove(a+i,a+i+1,(--fx_stage.n-i)*sizeof *a);
      if(fx_stage.n)u_adjsel(MIN(i,fx_stage.n-1));
    } else {
      int k=i+(j?1:-1);
      Adjust t=a[k]; a[k]=a[i],a[i]=t,u_adjsel(k);
    }
    return 1;
  }
  return 0;
}
static int u_adjcombo(R r) {
  static const char *names[F_N],*groups[F_N];
  static int ids[F_N],n;
  if(!n)FR(i,F_N)if(fx_live(i))names[n]=u_fnames[i],groups[n]=u_fgroups[i],ids[n++]=i;
  int cur=0;
  FR(i,n)if(ids[i]==ui.fk)cur=i;
  int q=u_groupcombo(r,names,groups,n,cur);
  if(ui.pop==2&&ui.pl==names){u_pic.n=n;FR(i,n)u_pic.id[i]=u_cmds[u_fcmd(ids[i])].icon;}
  return q>=0?ids[q]:-1;
}
#include "fxui.h"
#include "toneui.h"
static void u_fopts(R c) {
  if(uf.browse)return fg_list(c);
  static const char *const formats[128]={[0]="%.0f%%",['n']="%.0f",['a']="%.1f%%",['f']="%.2f",['e']="%.2f EV",['p']="%.0f px",['r']="%.1f px",['d']="%.0f\302\260"};
  R old=ui.clip,s=u_scroll(8,c),q=u_row(&s);
  int f=0;
  if(u_adj.on) {
    f=u_adjbar(q);
    if(!fx_stage.n) {
      if(f)u_fpreview(ui.dv[0]?0:2);
      return u_scrolled(8,c,s,old);
    }
    q=u_row(&s);
  }
  int reset=u_tip(u_btn(u_cut(&q,'r',ui.big?44:29),I_UNDO,0,0),"Reset filter   R")&W_CLICK;
  u_cut(&q,'r',4);
  if(!u_adj.on) {
    if(u_tip(u_btn(u_cut(&q,'l',ui.big?44:29),I_GALLERY,0,0),"Search filter gallery   G")&W_CLICK)
      return u_scrolled(8,c,s,old),fg_open(1);
    u_cut(&q,'l',4);
  }
  int n=u_adj.on?u_adjcombo(q):u_groupcombo(q,u_fnames,u_fgroups,F_N,ui.fk);
  if (n>=0 || reset) u_fload(n<0?ui.fk:n,!reset),f=1;
  int k=ui.fk,h=u_fgraphic(k);
  u_cut(&s,'t',4);
  if (h && k!=F_BALANCE) {
    if(k==F_CURVES || k==F_SHEAR || k==F_CUSTOM)
      h+=(k==F_CURVES?2:1)*(ui.row+(ui.big?2:1));
    q=u_cut(&s,'t',h-4);
    if(k==F_CURVES || k==F_SHEAR)f|=uf_curve(q,k==F_SHEAR);
    else if(k==F_CUSTOM)f|=uf_kernel(q);
    else if (u_hashist(k)) {
      if (!ui.dv[7]) u_histogram(),ui.dv[7]=1;
      f|=u_fgraph(q);
    }
    else if (k==F_HUE || k==F_TINT) {
      u32 hue[13]; FR(i,13) hue[i]=u_hsv(i/12.f+.5f,.85f,1);
      int e=u_tip(u_wid(q),"Choose hue");
      if (e&(W_DOWN|W_DRAG)) ui.own=1,ui.fv[0]=roundf(360*u_clamp((ui.x-q.x0)/MAX(1,q.x1-q.x0))-180),f=1;
      u_box(q,0,~0u,~0u,HX(LINE)),u_ramp(u_in(q,ui.lw),hue,13);
      V marker={q.x0+DP(4)+(q.x1-q.x0-DP(8))*(.5f+u_fval(0)*.5f),(q.y0+q.y1)*.5f};
      u_ring(marker,4.5f*ui.k,ui.lw,HX(TXT),0),u_ring(marker,3.4f*ui.k,1.5f*ui.k,~0u,0);
    } else if (k==F_GRADMAP) {
      Paint *p=u_adj.on?&fx_stage.fx[u_adj.at].ink:&A.fill;
      if(u_adj.on && (p->kind!=P_LINEAR || reset)) *p=fx_adjust(k,0,0,0).ink;
      int has=p->kind>=P_LINEAR;
      u_text(u_cut(&q,'l',ui.big?96:70),has?"Gradient":"Colours",0,DIM);
      if(u_adj.on && (u_tip(u_wid(q),"Use the current gradient or colours")&W_CLICK)) *p=fx_adjust(k,0,0,0).ink,f=1;
      u_box(q,0,~0u,~0u,HX(LINE)), q=u_in(q,ui.lw);
      if (!has) u_ramp(q,A.col,2);
      else for (int i=0,x=q.x0;i<=p->n;i++) {
        int e=i==p->n?q.x1:q.x0+(q.x1-q.x0)*p->at[i]/255;
        u_ramp((R){x,q.y0,e,q.y1},(u32[]){*u_stop(p,i),*u_stop(p,i+1)},2),x=e;
      }

    } else if (k==F_MOSAIC) {
      if (u_check(q,"Square tiles",ui.dv[2])) { ui.dv[2]^=1; if (ui.dv[2]) ui.fv[1]=ui.fv[0],f=1; }
    } else u_text(q,k==F_INVERT?"Reverse light and dark colours":"Remove colour and keep brightness",0,DIM);
    u_cut(&s,'t',4);
  }
  FR(i,3) {
    const UFParam *p=u_fadj[k]+i;
    if (!p->name) break;
    if(k==F_FLOYD && !i && ui.fv[2])continue;
    q=u_row(&s);
    const char *const *opts=uf_modes(p->fmt);
    if(opts) {
      int choice=u_combo(q,p->name,opts,1+(int)p->hi,(int)ui.fv[i]);
      if(choice>=0)ui.fv[i]=choice,f=1;
      continue;
    }
    if (p->fmt=='b') {
      if (u_check(q,p->name,ui.fv[i]>0)) ui.fv[i]=!ui.fv[i],f=1;
      continue;
    }
    const char *label=p->name;
    if (k==F_BALANCE && ui.fv[i]<0) label=((const char *const[]){"Cyan","Magenta","Yellow"})[i];
    int base=DP(ui.big?96:70),width=MAX(base,MIN(q.x1-q.x0-DP(89),u_tw(label,ui.em)+DP(7)));
    R name=q;name.x1=q.x0+=width;
    u_text(name,label,0,TXT);
    if (u_slide(q,0,ui.fv+i,p->lo,p->hi,formats[(int)p->fmt],p->fmt=='r' && p->lo>=0?2:1)) {
      f=1;
      if (k==F_MOSAIC && ui.dv[2]) ui.fv[!i]=ui.fv[i];
      if (k==F_LEVELS) ui.fv[0]=MIN(ui.fv[0],254),ui.fv[2]=MAX(ui.fv[2],1);
      if (k==F_LEVELS && ui.fv[2]<=ui.fv[0]) ui.fv[i?0:2]=ui.fv[i]+(i?-1:1);
    }
    if (k==F_BALANCE) {
      q=u_cut(&s,'t',5),q.x0+=DP(ui.big?96:70),q.y1-=DP(2);
      u32 col=0xff000000u | 255u<<(8*i);
      u_ramp(q,(u32[]){col^0xffffffu,HX(0xededed),col},3);
    }
  }
  if(k==F_SELCOLOR || k==F_MIXER)f|=uf_mixcontrols(&s,k);
  f|=uf_more(&s,k);
  if(u_adj.on) {
    Adjust *a=fx_stage.fx+u_adj.at;
    q=u_row(&s);
    float op=a->mix*100;
    if(u_tip(u_btn(u_cut(&q,'r',ui.big?44:29),I_EYE,0,a->mute?0:ON),a->mute?"Enable adjustment":"Disable adjustment")&W_CLICK)a->mute^=1,f=1;
    u_cut(&q,'r',4);
    if(u_slide(q,"Opacity",&op,0,100,"%.0f%%",1))a->mix=op/100,f=1;
  } else if(!D.sel && fx_live(k) && LY.nfx<FX_LIMIT) {
    if(u_tip(u_btn(u_row(&s),I_SLIDERS,"Keep editable",0),"Add this filter to the layer on every frame")&W_CLICK)u_adjstart(1),f=1;
  }
  if(f && (ui.dv[0] || u_adj.on)) {
    if(r_op.k==O_FILT)r_op.h=0;
    u_fpreview(ui.dv[0]?0:2);
  }
  u_scrolled(8,c,s,old);
}
static TimelineTag u_tag;
static const Pressure u_force={1.32f,0,.65f};
static struct {
  int choice,mode,active,point,stage,n,steps,warning;
  float lo,hi,raw,offset,light,trail[192];
  int hist[257];
} u_cal;
static void u_settag(int i) {
  if (i<-1) i=u_tagat(D.f);
  if (!timeline_tag(i,&u_tag)) {
    i=-1, u_tag=(TimelineTag){D.f,CS.nf-1,0,0,HX(u_tilecol[timeline_tags()%3])};
    snprintf(u_tag.name,sizeof u_tag.name,"Tag %d",timeline_tags()+1);
  }
  ui.fk=i, ui.dv[0]=u_tag.first+1, ui.dv[1]=u_tag.last+1;
}
static struct { Refine value,last; R src,box; u8 *m; int view,ok; } u_ref;
static u8 *u_refmask(void) {
  if(!memcmp(&u_ref.value,&r_natural,sizeof(Refine)))return D.sel;
  if(memcmp(&u_ref.value,&u_ref.last,sizeof(Refine))) {
    if(!u_ref.m)u_ref.m=r_mask(0);
    u_ref.last=u_ref.value;
    u_ref.ok=r_refine(u_ref.m,u_ref.src,&u_ref.box,u_ref.value);
    if(!u_ref.ok)toast("Not enough memory to refine this selection");
  }
  return u_ref.ok?u_ref.m:0;
}
static void u_refclose(int ok) {
  u8 *m=ok?u_refmask():0;
  if(m && m!=D.sel && memcmp(m,D.sel,D.w*D.h))undo_push(),r_seltake(m),u_ref.m=0;
  r_unmask(u_ref.m),u_ref.m=0,r_refining=0,dirty_all();
}
static void u_refopts(R c) {
  static const char *const views[]={"Overlay","Mask","On white","On black","Transparency"};
  R old=ui.clip,s=u_scroll(8,c),r=u_row(&s);
  Refine *v=&u_ref.value;
  if(u_tip(u_btn(u_cut(&r,'r',ui.big?72:62),-1,"Reset",0),"Reset refinement   R")&W_CLICK)*v=r_natural;
  u_cut(&r,'r',6);
  int i=u_combo(r,ui.big?0:"View",views,LEN(views),u_ref.view);
  PICKS(views,I_ONION,I_MASK,I_FILLBG,I_FILLFG,I_PIXELSET);
  if(i>=0)u_ref.view=i;
  u_cut(&s,'t',3);
  u_slidei(u_row(&s),"Smooth",&v->smooth,0,64,"%.0f px");
  u_slidei(u_row(&s),"Shift edge",&v->shift,-128,128,"%+.0f px");
  if(ui.hot==ui.id)u_tip(W_HOT,"Drag left to contract or right to expand");
  u_slidei(u_row(&s),"Border",&v->border,0,128,"%.0f px");
  if(ui.hot==ui.id)u_tip(W_HOT,"Select only the inner rim");
  u_slide(u_row(&s),"Feather",&v->feather,0,128,"%.1f px",2);
  u_slidei(u_row(&s),"Contrast",&v->contrast,0,100,"%.0f%%");
  u_slidei(u_row(&s),"Opacity",&v->opacity,1,100,"%.0f%%");
  u_scrolled(8,c,s,old);
}
static void fp_open(void);
static int fp_close(int);
#include "styleui.h"
#include "resizeui.h"
#include "seamsui.h"
#include "liquifyui.h"
#include "planeui.h"
#include "lensui.h"
#define U_SURFACE(p) {p##_panel,p##_overlay,p##_preview,p##_tick,p##_close,p##_up,p##_down,p##_move,p##_key}
static const struct {
  void (*panel)(R),(*overlay)(void),(*preview)(void),(*tick)(void),(*close)(int),(*up)(int);
  int (*down)(int);
  void (*move)(float,float),(*key)(int,int);
} u_surfaces[]={U_SURFACE(lq),U_SURFACE(vp),U_SURFACE(ln)};
#define U_SURF u_surfaces[ui.dlg-DLG_WARP]
static void u_dialog(int d, int arg) {
  if(d==DLG_SEAMS && !seam_open())return;
  if(u_surface(d)) {
    u_before();
    if(!(d==DLG_WARP?lq_open(arg):d==DLG_PLANE?vp_open():ln_open(arg)))return;
  }
  if(d==DLG_STYLE)u_before(),ras_commit();
  if(d==DLG_FILL) {
    if(!r_begin(O_FILL,0))return;
    u_pour=(__typeof__(u_pour)){.value=A.bucket,.box=D.sel?r_maskbox(D.sel):CANVAS};
  }
  if(d==DLG_REFINE) {
    ras_commit();
    if(!D.sel)return;
    r_refining=1,u_ref=(__typeof__(u_ref)){.value=r_natural,.src=r_maskbox(D.sel)};
  }
  u_anim.back=d==DLG_LINE||d==DLG_FONTS?ui.sheet:(d==DLG_SKIN || d==DLG_TAG || d==DLG_DURATION) && ui.sheet==SH_TIME?SH_TIME:0;
  ui.dpos = (V){0}, ui.pop = ui.edit = ui.cat = ui.find = ui.jump = 0, ui.dim[0] = D.w, ui.dim[1] = D.h, ui.dlg = d, ui.fk = arg, ui.sheet = 0, ui.dv[0] = D.w, ui.dv[1] = D.h, ui.dv[2] = (int)D.fps, ui.dv[3] = D.bg, u_sc[7].off = u_sc[8].off = 0;
  memset(ui.form, 0, sizeof ui.form);
  if (d == DLG_NEW && arg) ui.dv[0] = ui.dv[1] = 32, ui.dv[2] = 12, ui.dv[3] = 0xffffff;
  if (d == DLG_TILE || d == DLG_SLICE) ui.dpos.x = ui.big ? 0 : ui.w * .24f;
  if(d==DLG_SIZE)resize_open();
  if (d == DLG_SLICE) ui.dv[0] = MIN(D.w,ui.o.tw), ui.dv[1] = MIN(D.h,ui.o.th), ui.dv[2] = ui.dv[3] = ui.dv[4] = ui.dv[5] = 0;
  if (d == DLG_MAP) ui.dv[0] = 0;
  if (d==DLG_DURATION) ui.dv[0]=ui.dv[1]=(int)CL(round(timeline_seconds(D.f)*1000),1,65535000),ui.dv[2]=0;
  if (d==DLG_SKIN || d==DLG_LINE) ui.dv[3]=0;
  if (d==DLG_LINE) ui.dv[1]=A.line.kind?A.line.kind:P_SOLID;
  if (d==DLG_TAG) u_settag(arg);
  if (d==DLG_CLOSE) u_copy(ui.file,sizeof ui.file,tab_name(arg));
  if (d==DLG_PEN) memset(&u_cal,0,sizeof u_cal);
  if (d==DLG_FONTS)fp_open();
  if(d==DLG_STYLE)su_open(arg);
  if (d == DLG_KEYS) *ui.search = 0, ui.bind = 0;
  if (d == DLG_RENAME) u_copy(ui.file,sizeof LY.name,LY.name),ui.dv[0]=1;
  if (d == DLG_EXPORT || d == DLG_SAVE || d == DLG_IMPORT) {
    ui.folded=0;
    if (d==DLG_EXPORT) A.embed=0,lib_outinit();
    u_copy(ui.file,sizeof ui.file,tab_name(tab_index())), *ui.search = 0;
    const Fmt *m; if (d != DLG_SAVE) for (int i = 0; (m = fmt_at(i)); i++) if ((d == DLG_EXPORT ? !!m->save : !!m->load) && (m->flags & FM_IMAGE) && !strncmp(m->ext, "png", 3)) { ui.fk = i; break; }
  }
  if(d==DLG_REFINE || d==DLG_FILL || u_surface(d))ui.dv[0]=1,ui.dv[3]=0;
  if (d==DLG_FILT) {
    ui.dv[0]=1,ui.dv[1]=ui.dv[3]=ui.dv[7]=0;
    if(arg==-1)u_adjstart(0);else u_fload(arg==-2?F_BRIGHT:arg,arg!=-2);
    u_fpreview(0);
    if(arg==-2)fg_open(0);
  }
}
static void u_sheetexport(void) {
  const Fmt *m; for (int i = 0; (m = fmt_at(i)); i++) if ((m->flags & FM_ANIM) && !strcmp(m->ext,"png")) {
    u_dialog(DLG_EXPORT,0), ui.cat = 2, ui.fk = i; return;
  }
}
static void u_save(void) { if (!*A.file) { u_dialog(DLG_SAVE, 0); return; } const Fmt *f; for (int i = 0; (f = fmt_at(i)); i++) if (f->flags & FM_PROJECT && f->save) { file_save(i); return; } }
static int u_sheetfmt(const Fmt *f) { return f && (f->flags & FM_ANIM) && !strcmp(f->ext,"png"); }
static int *u_outscale(const Fmt *m) { return m && (m->flags & FM_IMAGE) ? &A.image_scale : &A.sheet_scale; }
static int u_lossy(const Fmt *m) { return m && ((m->flags & FM_HOST) || !strncmp(m->ext,"avi",3) || !strncmp(m->ext,"jpg",3)); }
static int u_output(int *w, int *h, int *cols, int *rows) {
  const Fmt *m=fmt_at(ui.fk); if (!m) return 0;
  if (u_sheetfmt(m)) return v_sizes(w,h,cols,rows);
  if (!strcmp(m->ext,"pdf")) return *cols=*rows=1,*w=D.w,*h=D.h,1;
  if (!strcmp(m->ext,"fli")) return *cols=*rows=1,*w=320,*h=200,1;
  int k = CL(*u_outscale(m),1,64);
  *cols = *rows = 1, *w = D.w * k, *h = D.h * k;
  if (!z_dim(*w,*h)) return 0;
  int dim=MAX(*w,*h), s=16;
  if (!strcmp(m->ext,"icns")) { while (s<dim && s<1024) s*=2; *w=*h=s; }
  else if (dim > 256 && (!strcmp(m->ext,"cur") || !strcmp(m->ext,"ico") || !strcmp(m->ext,"ani")))
    *w=MAX(1,(*w*256+dim/2)/dim), *h=MAX(1,(*h*256+dim/2)/dim);
  return 1;
}
static int u_cellcount(int *x, int *y) {
  int gap = ui.dv[2], start = ui.dv[3] * 2;
  if (ui.dv[0]<1 || ui.dv[1]<1 || gap<0) return *x=*y=0;
  *x = MAX(0,(D.w - start + gap) / (ui.dv[0] + gap)), *y = MAX(0,(D.h - start + gap) / (ui.dv[1] + gap));
  int n = *x * *y;
  return ui.dv[4] > n ? 0 : ui.dv[4] ? ui.dv[4] : n;
}
static void u_close(int ok) {
  if(ui.dlg==DLG_FILT) {
    if(uf.browse && ok) {
      if(fg.count)fg_pick(fg.id[fg.pick],0);
      return;
    }
    if(ok && uf_need(ui.fk))return toast(uf_need(ui.fk));
    if(ok && !u_adj.on)fg_remember(ui.fk);
    if(uf.browse)fg_free();
  }
  if(ui.dlg==DLG_SEAMS && !seam_close(ok))return;
  if(u_surface(ui.dlg)) {
    if(ui.grab>=IN_WARP && ui.grab<=IN_LENS)U_SURF.up(!ok),ui.grab=IN_NONE;
    U_SURF.close(ok);
  }
  if(ui.dlg==DLG_STYLE)su_close(ok);
  if(ui.dlg==DLG_FONTS&&!fp_close(ok))return;
  int d = ui.dlg, w = ui.dv[0], h = ui.dv[1]; ui.dlg = 0, ui.edit = ui.bind = 0;
  if (d==DLG_CLOSE) {
    if (ok && (unsigned)ui.fk<(unsigned)tab_count() && !strcmp(ui.file,tab_name(ui.fk))) tab_close(ui.fk,ok==1?2:1);
    return;
  }
  if (d==DLG_PEN) u_cal.mode=u_cal.active=0;
  if (u_anim.back && ui.big) ui.sheet=u_anim.back;
  if (d==DLG_EXPORT && !ok) A.embed=0;
  if (ok && (d==DLG_EXPORT || d==DLG_IMPORT) && !fmt_at(ui.fk)) { ui.dlg=d,toast("Choose a format"); return; }
  if(d==DLG_FILL && r_op.k==O_FILL) {
    if(ok)u_fillpreview(1),A.bucket=u_pour.value,r_end();
    else ras_cancel();
  }
  if (d==DLG_REFINE) u_refclose(ok);
  if (d==DLG_FILT) u_fpreview(ok?1:-1);
  if (d == DLG_SHEET || (ok && d == DLG_EXPORT && fmt_at(ui.fk) && fmt_at(ui.fk)->flags & (FM_ANIM | FM_IMAGE))) {
    int a,b,c,e;
    if (ok && !u_output(&a,&b,&c,&e)) { ui.dlg = d, toast("Reduce the output size or spacing"); return; }
    if (d == DLG_SHEET) {
      if (!ok) A.sheet_scale = ui.dv[0], A.sheet_cols = ui.dv[1], A.sheet_gap = ui.dv[2], A.sheet_margin = ui.dv[3], A.sheet_col = ui.dv[4], A.quality = ui.dv[5], A.image_scale = ui.dv[6];
      ui.dlg = DLG_EXPORT, ui.dpos = (V){0}; return;
    }
  }
  if (!ok) return;
  if (d==DLG_DURATION && (ui.dv[2] || w!=h)) {
    if (!timeline_set_ms(ui.fk,ui.dv[2]?0:w)) ui.dlg=d,toast("Could not set frame duration");
    else if (u_anim.sel) u_anim.meta=D.timing;
  }
  if (d==DLG_TAG) {
    u_tag.first=w-1, u_tag.last=h-1;
    if (!*u_tag.name || w>h || w<1 || h>CS.nf) ui.dlg=d,toast("Enter a name and a valid frame range");
    else if (!timeline_set_tag(ui.fk,&u_tag)) ui.dlg=d,toast("Could not save frame tag");
    else if (u_anim.sel) u_anim.meta=D.timing;
  }
  if (d == DLG_RENAME && *ui.file) undo_push(),u_copy(LY.name,sizeof LY.name,ui.file);
  if (d == DLG_MAP) ras_quantize(ui.dv[0]);
  if (d == DLG_SLICE) {
    int x,y,n = u_cellcount(&x,&y);
    if (!n || n > 65535 || !doc_slice(w,h,ui.dv[2],ui.dv[3],ui.dv[4],ui.dv[5])) { ui.dlg = d, toast("Check the frame size, spacing and count"); return; }
    if (!PIXMODE) u_space(U_PIXEL);
    ui.ng[0] = ui.ng[1] = ui.tf0 = ui.cue = 0, A.wrap = 0, ui.o.tile = 0, u_zoom(0);
    if (!u_istime()) u_timeline();
  }
  if ((d == DLG_NEW || d == DLG_SIZE) && !z_dim(w, h)) { ui.dlg = d, toast(u_f("Reduce size below %.1f megapixels", PIX_MAX / 1e6)); return; }
  if (d == DLG_NEW && ui.fk && !PIXMODE) u_space(U_PIXEL);
  if (d == DLG_NEW) ras_commit(),tab_new(w,h,CL(ui.dv[2],1,120),ui.dv[3]);
  if (d == DLG_SIZE) resize_apply(w,h),u_zoom(0);
  if (d == DLG_EXPORT || d == DLG_SAVE) {
    char *s = ui.file; while (*s == ' ' || *s == '.') s++;
    for (char *p = s; *p; p++) if (strchr("/\\<>:\"|?*", *p)) *p = '_';
    int n = (int)strlen(s); while (n && (s[n - 1] == ' ' || s[n - 1] == '.')) s[--n] = 0;
    const Fmt *m = fmt_at(ui.fk); if (!m || !m->save) { ui.dlg = d; return; }
    char *dot=strrchr(s,'.');
    if (d==DLG_EXPORT && A.embed && fmt_bundle(m)==2 && dot && (dot[1]|32)=='z' && (dot[2]|32)=='i' && (dot[3]|32)=='p' && !dot[4]) *dot=0,dot=strrchr(s,'.');
    if (dot && dot[1]) {
      int n = (int)strlen(dot + 1); for (const char *e = m->ext; *e; e += strcspn(e, " "), e += *e == ' ') {
        int i = 0; while (i < n && (dot[1 + i] | 32) == e[i]) i++; if (i == n && (!e[i] || e[i] == ' ')) { *dot = 0; break; }
      }
    }
    char was[sizeof A.file]; memcpy(was, A.file, sizeof was);
    snprintf(A.file, sizeof A.file, "%s", *s ? s : "Untitled");
    if (d == DLG_SAVE) u_save(); else lib_outsave(ui.fk), memcpy(A.file, was, sizeof was),A.embed=0;
  }
  if (d == DLG_IMPORT) { const Fmt *f=fmt_at(ui.fk); file_pick(f && (f->flags & FM_FONT) ? 6 : 1); }
}
static int u_match(const char *s, const char *q) {
  if (!*q) return 1;
  for (; *s; s++) { int i = 0; while (q[i] && s[i] && (s[i] | 32) == (q[i] | 32)) i++; if (!q[i]) return 1; } return 0;
}
static int u_fmtgroup(const Fmt *m) {
  if (m->flags & FM_IMAGE) {
    const char *ext=m->ext;
    if (!strcmp(ext,"ico") || !strcmp(ext,"cur") || !strcmp(ext,"icns")) return 1;
    if (!strcmp(ext,"exr") || !strcmp(ext,"pfm") || !strncmp(ext,"hdr",3)) return 2;
    if (!strcmp(ext,"pdf")) return 3;
    if ((m->flags & FM_HOST) || !strcmp(ext,"png") || !strncmp(ext,"jpg",3) || !strcmp(ext,"gif") || !strcmp(ext,"webp") || !strncmp(ext,"tif",3) || !strcmp(ext,"bmp") || !strncmp(ext,"tga",3) || !strcmp(ext,"qoi")) return 0;
    return 4;
  }
  return m->flags&FM_ANIM ? 5 : m->flags&FM_PROJECT ? 6 : m->flags&FM_VECTOR ? 7 : m->flags&FM_BRUSH ? 8 : m->flags&FM_PALETTE ? 9 : 10;
}
static int u_brief(void) { return u_previewing()?(ui.big?u_fshort():ui.h<DP(344)):(ui.dlg==DLG_EXPORT || ui.dlg==DLG_IMPORT || ui.dlg==DLG_FONTS) && ui.h<DP(ui.big?434:344); }
static void u_embed(R q) {
  int zip=fmt_bundle(fmt_at(ui.fk))==2;
  if (u_check(q,zip?"ZIP with project":q.x1-q.x0<DP(143)?"Keep project":"Keep Paint project",A.embed)) A.embed^=1;
  if (ui.hot==ui.id) u_tip(W_HOT,zip?"Save both the exported image and full editable project in a ZIP. Includes hidden layers":"Include an editable copy with all layers, including hidden content");
}
static void u_fmtfind(R r) {
  R q=u_cut(&r,'r',24);
  if (u_field(r,ui.search,sizeof ui.search,u_brief() ? "Filter" : "Find a format or extension")) u_sc[7].off=0;
  ui.find=ui.id;
  if (*ui.search) {
    if (u_tip(u_btn(q,I_CLOSE,0,FLAT),"Clear search")&W_CLICK) *ui.search=0,u_sc[7].off=0;
  } else ui.id++,u_iconx(q,T_ZOOM,HX(DIM),0);
}
static int u_formats(R r, int save, R find) {
  static const struct { const char *title; int icon,tab; } groups[] = {
    {"Images",I_RASTER,1},{"Icons and cursors",T_ARROW,1},{"High dynamic range",T_DODGE,1},{"Documents",I_PROPS,1},
    {"More image formats",I_RASTER,1},{"Animation",I_FILM,2},{"Projects",I_LAYERS,3},{"Vector",T_PEN,3},
    {"Brushes and textures",T_BRUSH,4},{"Palettes and gradients",I_PALETTE,4},{"Fonts",T_TEXT,4}};
  static const char *const tabs[]={"All","Images","Motion","Layers","Assets"};
  static const Fmt **formats; static int *group,*list,total;
  if (!formats) {
    while (fmt_at(total)) total++;
    formats=malloc(total*sizeof *formats),group=malloc((total*2+LEN(groups))*sizeof *group);
    if(!formats || !group) { free(formats),free(group),formats=0,group=0,total=0;return 0; }
    list=group+total;
    FR(i,total) formats[i]=fmt_at(i),group[i]=u_fmtgroup(formats[i]);
  }
  const Fmt *m=fmt_at(ui.fk);
  int brief=u_brief(), limited=r.x1-r.x0<DP(365), rh=DP(brief && ui.big ? 32 : ui.big ? 40 : 23), show=!brief;
  int cnt[LEN(groups)]={0}, n=0, sel=-1, active=-1, first=-1, prev=ui.fk;
  if (show) {
    int tab=u_tabs(u_cut(&r,'t',ui.big?36:24),tabs,LEN(tabs),ui.cat);
    if (tab!=ui.cat) ui.cat=tab, u_sc[7].off=0, ui.folded=0, *ui.search=0;
    u_cut(&r,'t',5);
  } else ui.id+=LEN(tabs);
  if (!brief || !save) find=u_cut(&r,'t',brief&&ui.big ? 32 : ui.row),u_cut(&r,'t',4);
  u_fmtfind(find);
  int out=save && m && strcmp(m->ext,"pdf") && (m->flags&(FM_ANIM|FM_IMAGE)), bundle=save && m && fmt_bundle(m) && limited;
  int asset=save && m && (m->flags&(FM_BRUSH|FM_PALETTE));
  if (out || bundle || asset || !brief) {
    R row=u_cut(&r,'b',ui.big ? brief?33:39 : 22);
    if (out && strcmp(m->ext,"fli")) {
      R b=u_cut(&row,'r',ui.big ? 116:108);
      if (u_btn(b,-1,u_sheetfmt(m)?"Sheet layout...":"Output size...",0)&W_CLICK) {
        ui.dv[0]=A.sheet_scale,ui.dv[1]=A.sheet_cols,ui.dv[2]=A.sheet_gap,ui.dv[3]=A.sheet_margin,ui.dv[4]=A.sheet_col,ui.dv[5]=A.quality,ui.dv[6]=A.image_scale;
        ui.dlg=DLG_SHEET,ui.dpos=(V){0},u_sc[8].off=0;
      }
      u_cut(&row,'r',6);
    } else ui.id++;
    if(asset)lib_outopts(row,m);
    else if (bundle) u_embed(row);
    else {
      ui.id++;
      if (out) {
        int w,h,x,y,ok=u_output(&w,&h,&x,&y);
        const char *label=!ok?"Output too large":!strcmp(m->ext,"fli")?"320 x 200 px   Centred on white":u_f("%d x %d px   %s",w,h,(m->flags&FM_HOST)&&host_alpha&&!host_alpha(m->ext)?"On white":u_f("%dx",MAX(1,*u_outscale(m))));
        u_text(row,label,0,ok?DIM:0x9d301d);
      } else if (m) u_text(row,fmt_info(m),0,DIM);
    }
    u_cut(&r,'b',4);
  } else ui.id+=2;
  if (out && !brief && u_lossy(m)) u_slidei(u_cut(&r,'b',ui.row),"Quality",&A.quality,1,100,"%.0f"), u_cut(&r,'b',4); else ui.id++;
  if (limited && !brief && (out || bundle) && m) u_text(u_cut(&r,'b',22),fmt_info(m),0,DIM);
  const char *query=ui.search; while (*query==' ' || *query=='.') query++;
  FR(j,LEN(groups)) {
    if (show && ui.cat && ui.cat!=groups[j].tab) continue;
    int collapse=!*ui.search && (ui.folded>>j&1);
    FR(i,total) {
      m=formats[i];
      if (group[i]!=j || (save?!m->save:!m->load) || (!u_match(m->ext,query) && !u_match(m->name,query) && !u_match(fmt_info(m),query))) continue;
      if (!cnt[j]++) list[n++]=-j-1;
      if (i==ui.fk) active=j;
      if (collapse) continue;
      if (first<0) first=n;
      if (i==ui.fk) sel=n;
      list[n++]=i;
    }
  }
  u_sunk(r,1), r=u_in(r,ui.lw);
  if (ui.mode==M_ACT) {
    int k=ui.jump; ui.jump=0;
    if (!n) ui.fk=-1;
    else if (active<0 && first>=0) ui.fk=list[sel=first];
    if (k==K_LEFT || k==K_RIGHT) {
      if (active>=0 && !*ui.search) ui.folded=k==K_LEFT ? ui.folded|(1<<active) : ui.folded&~(1<<active);
    } else if (k && first>=0) {
      int d=k==K_UP || k==K_PGUP || k==K_END ? -1 : 1, page=MAX(1,(r.y1-r.y0)/rh-1);
      int p=k==K_HOME ? 0 : k==K_END ? n-1 : CL(sel+d*(k>=K_PGUP ? page:1),0,n-1);
      while (p>=0 && p<n && list[p]<0) p+=d;
      if (p>=0 && p<n) ui.fk=list[sel=p], u_sc[7].off=CL(u_sc[7].off,(sel+1)*rh-(r.y1-r.y0),sel*rh);
    }
  }
  R old=ui.clip, s=u_scroll(7,r); int ok=0;
  if (!n) u_text(u_row(&s),"No matching formats",1,DIM);
  FR(i,n) {
    R q=s; q.y1=s.y0+=rh; q.y1-=ui.lw;
    if (q.y1<=r.y0 || q.y0>=r.y1) { ui.id++; continue; }
    int v=list[i];
    if (v<0) {
      int j=-v-1, closed=!(*ui.search) && (ui.folded>>j&1), f=u_wid(q);
      if (!*ui.search) {
        u_tip(f,closed?"Expand category":"Collapse category");
        if (f&W_CLICK) ui.folded^=1<<j;
      }
      u_box(q,0,HX(f?0xe5f5ff:0xf3faff),HX(f?0xacdcfb:0xcee4f7),0);
      if (!*ui.search) u_iconx(u_cut(&q,'l',ui.big?30:19),closed?I_RIGHT:I_DOWN,HX(0x315672),0);
      u_icon(u_cut(&q,'l',ui.big ? 32:23),groups[j].icon,0);
      q.x1-=DP(8);
      u_text(u_cut(&q,'r',32),u_f("%d",cnt[j]),2,DIM), u_text(q,groups[j].title,0,0x154575);
      continue;
    }
    m=formats[v];
    int f=u_tip(u_cell(q,v==ui.fk),u_f("%s    %s",m->name,fmt_info(m)));
    if (f&W_CLICK) ui.fk=v;
    if (f&W_DBL) ui.fk=v,ok=1;
    q.x0+=DP(limited?9:18), q.x1-=DP(8);
    R e=u_cut(&q,'r',save ? limited?64:90 : limited?85:120);
    if (!limited) {
      R info=u_cut(&q,'r',MIN(188,(q.x1-q.x0)*.46f/ui.k));
      u_textx(info,fmt_info(m),0,HX(DIM),ui.em*.94f);
      q.x1-=DP(6);
    }
    u_text(q,m->name,0,TXT), u_text(e,save ? u_f(".%.*s",(int)strcspn(m->ext," "),m->ext) : m->ext,2,0x235b90);
  }
  if (save && ui.fk!=prev) A.embed=0;
  return u_scrolled(7,r,s,old),ok;
}
static void u_nat(R q, const char *label, int *v, int lo, int hi) {
  float n = *v; if (u_value(q,label,&n,(float)lo)) *v = CL((int)roundf(n),lo,hi);
}
static void u_gridopts(R *r) {
  static const int sizes[] = {4,8,16,24,32,48,64,128};
  static const char *const repeats[] = {"Off","Horizontal","Vertical","Both axes"};
  R q = u_row(r); int n;
  if (u_check(u_col(q,0,2,3),"Pixel grid",ui.o.grid)) ui.o.grid ^= 1;
  if (u_check(u_col(q,1,2,3),"Tile grid",ui.o.tile)) ui.o.tile ^= 1;
  q = u_row(r);
  FR(i,LEN(sizes)) if (u_btn(u_col(q,i,LEN(sizes),1),-1,u_f("%d",sizes[i]),ui.o.tile && ui.o.tw == sizes[i] && ui.o.th == sizes[i] ? ON : 0) & W_CLICK) ui.o.tile = 1, ui.o.tw = ui.o.th = sizes[i];
  u_cut(r,'t',4); int w = ui.o.tw, h = ui.o.th;
  u_number(u_row(r),"Width",&ui.o.tw,IMG_MAX,"px"), u_number(u_row(r),"Height",&ui.o.th,IMG_MAX,"px");
  if (w != ui.o.tw || h != ui.o.th) ui.o.tile = 1;
  q = u_row(r), u_nat(u_col(q,0,2,8),"Origin X",&ui.o.tx,0,IMG_MAX), u_nat(u_col(q,1,2,8),"Y",&ui.o.ty,0,IMG_MAX);
  q = u_row(r);
  FR(i,LEN(u_tilecol)) { R a = u_col(q,i,LEN(u_tilecol),3); if (u_wid(a)&W_CLICK) ui.o.tc=i; u_chip(a,HX(u_tilecol[i]),ui.o.tc==i); }
  u_slidei(u_row(r),"Opacity",&ui.o.ta,5,100,"%.0f%%");
  if (u_check(u_row(r),"Snap selection and shapes to grid",ui.o.tsnap)) ui.o.tsnap ^= 1;
  if ((n = u_combo(u_row(r),"Repeat",repeats,LEN(repeats),A.wrap)) >= 0) A.wrap = n;
  PICKS(repeats,I_CLOSE,I_DISTH,I_DISTV,I_PWRAP);
  if (u_check(u_row(r),"Show original tile border",ui.o.bounds)) ui.o.bounds ^= 1;
  u_text(u_row(r),"Pixel grid appears at 600% zoom",0,DIM);
}
static void u_mapimage(R r, int mode) {
  Key *k = key_at(&LY,D.f); const Color *palette;
  int n = lib_palette(&palette); if (!k || !k->c || !n) return;
  R q = u_cut(&r,'t',(r.y1-r.y0)<DP(75)?12:ui.row); n = MIN(n,32);
  FR(i,n) u_ramp(u_col(q,i,n,0),(u32[]){palette[i].c,palette[i].c},2);
  u_cut(&r,'t',6);
  if (!u_show(r,UH(mode,r_edits,ui.rev, D.lay)) || empty(r)) return;
  R b = r_bounds(k->c);
  if (empty(b)) { u_text(r,"Layer is empty",1,DIM); return; }
  float z = MIN((float)(r.x1-r.x0)/(b.x1-b.x0),(float)(r.y1-r.y0)/(b.y1-b.y0));
  int w = MAX(1,(int)((b.x1-b.x0)*z)), h = MAX(1,(int)((b.y1-b.y0)*z));
  R dst = u_mid(r,w/ui.k,h/ui.k);
  float scale = MIN(1.f,MIN(240.f/(b.x1-b.x0),140.f/(b.y1-b.y0)));
  int a = MAX(1,(int)((b.x1-b.x0)*scale)), d = MAX(1,(int)((b.y1-b.y0)*scale));
  u32 *p = malloc((size_t)a*d*4); if (!p) return;
  FR(y,d) FR(x,a) {
    int i=b.x0+(int)((x+.5f)*(b.x1-b.x0)/a), j=b.y0+(int)((y+.5f)*(b.y1-b.y0)/d);
    Tile *t=k->c->t[j/TS*TW+i/TS]; p[y*a+x]=t?unpremul(t->px[j%TS*TS+i%TS]):0;
  }
  lib_quantize((Img){p,a,d},mode);
  R q2 = isect(dst,ui.s.clip);
  for(int y=q2.y0;y<q2.y1;y++) for(int x=q2.x0;x<q2.x1;x++) {
    u32 c = p[(y-dst.y0)*d/h*a+(x-dst.x0)*a/w];
    ui.s.p[(size_t)y*ui.w+x] = over(((x/DP(6)+y/DP(6))&1)?HX(0xdce3ed):~0u,premul(c));
  }
  free(p);
}
static void u_sliceguides(M m,int small) {
  int x,y,n=u_cellcount(&x,&y), gap=ui.dv[2], p=ui.dv[3];
  if (!n || n>65535) return;
  float z=hypotf(m.a,m.b);
  FR(side,2) {
    int count=side?y:x, other=side?x:y, step=ui.dv[side]+gap, span=ui.dv[!side]+gap;
    int lines=step*z>=DP(8) && count<256 ? count:1;
    FR(i,lines+1) {
      int k=i==lines ? count:i;
      int last=p+span*other-gap;
      FR(j,1+(k && k<count && gap && gap*z>DP(2))) {
        int pos=p+k*step-((j||k==count)?gap:0);
        V a=app(m,side ? (V){p,pos}:(V){pos,p}),b=app(m,side ? (V){last,pos}:(V){pos,last});
        if (!m.b) a.x=roundf(a.x)+.5f,a.y=roundf(a.y)+.5f,b.x=roundf(b.x)+.5f,b.y=roundf(b.y)+.5f;
        u_line(a,b,ui.lw,small?HX(0x2685bd):HX(0x006db7),~0u,small?0:DP(4),0);
      }
    }
  }
  if (small && MIN(ui.dv[0],ui.dv[1])*z>=DP(22) && n<=64) FR(i,n) {
    int col=ui.dv[5]?i/y:i%x,row=ui.dv[5]?i%y:i/x;
    V a=app(m,(V){p+col*(ui.dv[0]+gap),p+row*(ui.dv[1]+gap)});
    int px=(int)a.x+ui.lw, py=(int)a.y+ui.lw;
    R q={px,py,px+DP(i<9?13:17),py+DP(13)};
    u_box(q,1,HX(0x297abc),HX(0x154b87),0),u_textx(q,u_f("%d",i+1),1,~0u,10*ui.k);
  }
}
static void u_sheetopts(R *r, int slice) {
  const Fmt *m = slice ? 0 : fmt_at(ui.fk); int sheet = slice || u_sheetfmt(m), x,y,w=0,h=0,n=CS.nf;
  R q;
  if (slice) {
    q = u_row(r); static const int size[] = {8,16,24,32,48,64,128};
    FR(i,LEN(size)) if (u_btn(u_col(q,i,LEN(size),2),-1,u_f("%d",size[i]),ui.dv[0] == size[i] && ui.dv[1] == size[i] ? ON : 0) & W_CLICK) ui.dv[0] = ui.dv[1] = size[i];
    u_number(u_row(r),"Width",ui.dv,IMG_MAX,"px"), u_number(u_row(r),"Height",ui.dv+1,IMG_MAX,"px");
  } else {
    int *scale=u_outscale(m); *scale=MAX(1,*scale);
    q = u_row(r); static const int levels[] = {1,2,3,4,6,8,16};
    FR(i,LEN(levels)) if (u_btn(u_col(q,i,LEN(levels),2),-1,u_f("%dx",levels[i]),levels[i] == *scale ? ON : 0)&W_CLICK) *scale=levels[i];
    u_number(u_row(r),"Scale",scale,64,"x");
    if (u_lossy(m)) u_slidei(u_row(r),"Quality",&A.quality,1,100,"%.0f");
  }
  if (sheet) {
    q = u_row(r);
    u_nat(u_col(q,0,2,8),"Gap",slice ? ui.dv+2 : &A.sheet_gap,0,1024);
    u_nat(u_col(q,1,2,8),"Margin",slice ? ui.dv+3 : &A.sheet_margin,0,1024);
    int *by = slice ? ui.dv+5 : &A.sheet_col, *count = slice ? ui.dv+4 : &A.sheet_cols;
    q = u_row(r); u_nat(u_col(q,0,2,8),slice ? "Frames":"Columns",count,0,slice ? 65535 : CS.nf);
    if (u_check(u_col(q,1,2,8),slice ? "Use all" : "Automatic",!*count)) *count = *count ? 0 : 1;
    if (u_check(u_row(r),"Read down columns first",*by)) *by ^= 1;
  }
  if (slice) n = u_cellcount(&x,&y); else if (!u_output(&w,&h,&x,&y)) n = 0;
  int valid = n > 0 && (!slice || n <= 65535);
  u_text(u_row(r),valid ? !sheet ? u_f("%s    %d x %d px", m->name,w,h) : u_f("%d frames    %d x %d    %d x %d px",n,x,y,slice ? D.w : w,slice ? D.h : h) : "Check size and spacing",0,valid ? TXT:0xb02d20);
  if (slice) u_text(u_row(r),"Splits visible layers into one animated layer",0,DIM);
  else if (sheet) u_text(u_row(r),"Open restores frames. Import keeps the sheet.",0,DIM);
  if (valid && slice) {
    q=u_cut(r,'t',ui.big?70:108);
    float z=MIN((q.x1-q.x0-4*ui.lw)/(float)D.w,(q.y1-q.y0-4*ui.lw)/(float)D.h);
    q=u_mid(q,D.w*z/ui.k,D.h*z/ui.k);
    M m={z,0,0,z,q.x0,q.y0};
    u_sunk(u_in(q,-ui.lw),1);
    if (u_show(q,UH(D.w,D.h,r_rev))) u_blit(q,m,1);
    u_sliceguides(m,1);
  } else if (valid && sheet) {
    q = u_cut(r,'t',ui.big ? 92:88); int cols=MIN(x,16), rows=MIN(y,6), by = A.sheet_col;
    float scale = MIN((q.x1-q.x0)/(float)(cols*D.w),(q.y1-q.y0)/(float)(rows*D.h));
    float a=MAX(1,scale*D.w/ui.k), b=MAX(1,scale*D.h/ui.k);
    q=u_mid(q,a*cols,b*rows);
    FR(j,rows) FR(i,cols) {
      int t=by ? i*y+j : j*x+i; R c = {q.x0+DP(a*i),q.y0+DP(b*j),q.x0+DP(a*(i+1)),q.y0+DP(b*(j+1))};
      u_box(c,1,HX(t<n?0xe5f3ff:0xf7fbff),HX(t<n?0xb7d6f3:0xf7fbff),HX(LINE));
      if (a>24 && b>14 && t<n) u_text(c,u_f("%d",t+1),1,DIM);
    }
  }
}
static void u_holdwindow(R r, int id, V pos) {
  if (!empty(r) && r.x0>=0 && r.y0>=0 && r.x1<=ui.w && r.y1<=ui.h) u_win.start=u_win.at=r, u_win.origin=pos, u_win.sec=ui.sec, u_win.id=id, ui.own=1;
}
static Pressure u_profile(int force) { return force ? A.force:(Pressure){A.press,A.plo,A.phi}; }
static void u_pressure(int force, Pressure p) {
  if (!isfinite(p.press+p.plo+p.phi)) p=force?u_force:(Pressure){1,0,1};
  p.press=CL(p.press,.25f,4), p.plo=CL(p.plo,0,.95f), p.phi=CL(p.phi,p.plo+.05f,1.f);
  if (force) A.force=p; else A.press=p.press,A.plo=p.plo,A.phi=p.phi;
}
static float u_percentile(int pct) {
  int n=(u_cal.n-1)*pct/100;
  FR(i,LEN(u_cal.hist))if((n-=u_cal.hist[i])<0)return i/256.f;
  return 0;
}
static void u_record(int ev) {
  int force=u_cal.active==DEV_FORCE;
  if(ev<2) {
    if(A.sensor!=u_cal.active || A.raw<0 || (force && !ev))return;
    float p=u_cal.raw=CL(A.raw,0.f,1.f);
    if((p>0||force) && u_cal.n<1000000) {
      u_cal.trail[u_cal.n++%LEN(u_cal.trail)]=p;
      if(!u_cal.hist[(int)(p*256+.5f)]++)u_cal.steps++;
      u_cal.lo=MIN(u_cal.lo,p),u_cal.hi=MAX(u_cal.hi,p);
    }
    return;
  }
  u_cal.active=0;
  if(ev==3) { u_cal.mode=u_cal.stage=u_cal.n=0;return; }
  u_cal.warning=force && !u_cal.n;
  if(u_cal.mode!=2)return;
  u_cal.mode=1;
  if(force) {
    if(u_cal.n<3) {
      u_cal.warning=!u_cal.n?1:2;
      return;
    }
    if(!u_cal.stage) {
      u_cal.light=u_percentile(50),u_cal.stage=1,u_cal.n=0;
      return;
    }
    float a=u_cal.light,b=u_percentile(80),span=b-a;
    if(span<.045f || u_cal.steps<4) {
      u_cal.warning=2;
      return;
    }
    u_cal.lo=MAX(0.f,a-.15f*span),u_cal.hi=MIN(1.f,b+.06f*span);
    A.curve[1]=(Response){0};
  } else if(u_cal.hi-u_cal.lo<.049999f) {
    toast(u_cal.hi?"Try a wider range or adjust the sliders":"No pen pressure data");
    return;
  }
  Pressure p=force?u_force:u_profile(0);
  p.plo=u_cal.lo,p.phi=u_cal.hi,u_pressure(force,p);
  toast(u_f("%s calibrated    %.1f%% to %.1f%%",force?"Force Touch":"Pen",100*p.plo,100*p.phi));
  ui.prefms=ui.ms+250,u_cal.mode=u_cal.stage=0;
}
static void u_trace(R pad,Pressure p) {
  int n=MIN(u_cal.n,LEN(u_cal.trail)),w=pad.x1-pad.x0,h=pad.y1-pad.y0;
  if(ui.mode<M_HASH || n<2 || w<2 || h<2)return;
  if(!u_show(pad,UH(u_cal.n,u_hash(u_cal.trail,n*sizeof(float)),u_hash(&p,sizeof p),u_hash(&A.curve[1],sizeof(Response)))))return;
  R clip=isect(pad,ui.s.clip);
  float d=MIN(h*.34f,DP(24)),y=(pad.y0+pad.y1)*.5f;
  V a={0};
  FR(i,n) {
    float q=pen_curve(p,u_cal.trail[(u_cal.n-n+i)%LEN(u_cal.trail)],1);
    V v={pad.x0+(i+.5f)*w/n,q};
    if(i) {
      int l=i==1?pad.x0:(int)a.x,r=i==n-1?pad.x1:(int)v.x;
      for(int x=MAX(l,clip.x0);x<MIN(r,clip.x1);x++) {
        float k=a.y+(q-a.y)*CL((x+.5f-a.x)/(v.x-a.x),0.f,1.f),z=.75f+k*d;
        u32 c=mix(HX(0x86c8ec),HX(0x104980),(int)(k*255));
        for(int j=MAX(clip.y0,(int)(y-z));j<MIN(clip.y1,(int)(y+z+1));j++) {
          u32 *v=ui.s.p+(size_t)j*ui.w+x;
          *v=mix(*v,c,(int)(255*CL(z+.5f-fabsf(j+.5f-y),0.f,1.f)));
        }
      }
    }
    a=v;
  }
}
static int u_inputheight(void) {
  int active=ui.o.input || (A.devices&(DEV_PEN|DEV_FORCE));
  return ui.big ? active ? ui.o.input?608:564 : 410 : active ? 366:252;
}
static void u_response(R box,Pressure *q,int force,float *raw) {
  int f=u_tip(u_wid(box),"Drag the ends to set the pressure range and the dots to shape the curve. Right-click to straighten");
  u_sunk(box,1);
  R g=u_in(box,DP(ui.big?9:7));
  float w=g.x1-g.x0,h=g.y1-g.y0;
  if(w<1 || h<1)return;
  if(f&W_RIGHT)A.curve[force]=(Response){0},q->press=1;
  V dot[5];
  int k=u_cal.point;
  float best=1e12f;
  FR(i,5) {
    float p=q->plo+(q->phi-q->plo)*(.25f*i);
    dot[i]=(V){g.x0+w*p,g.y1-h*pen_curve(*q,p,force)};
    float dx=dot[i].x-ui.x,dy=dot[i].y-ui.y,d=dx*dx+dy*dy;
    if(!(f&W_HELD) || (f&W_DOWN))if(d<best)best=d,k=i;
  }
  int end=!k || k==4;
  if(f&(W_HOT|W_HELD))ui.cur=end?CUR_WE:CUR_NS;
  if(f&W_DOWN) {
    ui.own=1,u_cal.point=k,u_cal.choice=force?DEV_FORCE:DEV_PEN;
    float reach=DP(ui.big?14:7);
    u_cal.offset=best<=reach*reach?(end?dot[k].x-ui.x:dot[k].y-ui.y):0;
  }
  if(f&(W_DOWN|W_DRAG)) {
    if(end) {
      float x=(ui.x+u_cal.offset-g.x0)/w;
      if(k)q->phi=CL(x,q->plo+.05f,1.f);else q->plo=CL(x,0.f,q->phi-.05f);
    } else {
      Response *r=A.curve+force;
      float y=powf(CL((g.y1-ui.y-u_cal.offset)/h,0.f,1.f),1/q->press);
      y=roundf(y*0x1p24f)*0x1p-24f;
      r->y[k-1]=CL(y,pen_knot(*r,k-1),pen_knot(*r,k+1))-.25f*k;
    }
  }
  if(f&(W_HOT|W_HELD))*raw=q->plo+(q->phi-q->plo)*(.25f*k);
  FR(i,3) {
    float x=g.x0+w*(i+1)/4,y=g.y0+h*(i+1)/4;
    u_line((V){x,g.y0},(V){x,g.y1},ui.lw,HX(0xe2ecf7),0,0,0),u_line((V){g.x0,y},(V){g.x1,y},ui.lw,HX(0xe2ecf7),0,0,0);
  }
  V last={dot[0].x,g.y1};
  u_line((V){g.x0,g.y1},last,ui.lw,HX(ACC),0,0,0);
  FR(i,48) {
    float x=q->plo+(q->phi-q->plo)*((i+1)/48.f);
    V v={g.x0+x*w,g.y1-pen_curve(*q,x,force)*h};
    u_line(last,v,ui.lw*1.5f,HX(ACC),0,0,0),last=v;
  }
  u_line(last,(V){g.x1,g.y0},ui.lw,HX(ACC),0,0,0);
  FR(i,5) {
    int hot=i==k && (f&(W_HOT|W_HELD));
    u_ring(dot[i],DP((ui.big?5:3)+!!hot),ui.lw,HX(0x1a6099),hot?HX(0xffc53f):i && i!=4?~0u:HX(0x72ceff));
  }
}
static void u_input(R c) {
  static const char *const taper[]={"Natural pressure","Mouse and basic pens","Always use speed"};
  static const char *const finger[]={"Automatic palm guard","Draw with finger","Pen only"};
  static const char *const profiles[]={"Pen","Force Touch"};
  int d=A.devices, pen=d&(DEV_PEN|DEV_PRESSURE|DEV_FORCE), advanced=ui.o.input, n;
  int touch=(d&DEV_TOUCH)||ui.touch, pressure=pen||advanced;
  int source=u_cal.active ? u_cal.active:u_cal.choice ? u_cal.choice:A.lastpen ? A.lastpen:d&DEV_FORCE ? DEV_FORCE:DEV_PEN;
  int force=source==DEV_FORCE, tilt=!force&&(d&DEV_TILT), twist=!force&&(d&DEV_TWIST);
  R old=ui.clip,s=u_scroll(8,c),q=u_row(&s);
  R more=u_cut(&q,'r',ui.big ? 72:78);
  if (u_tip(u_btn(more,-1,advanced?"Less":"More...",advanced?ON:0),"All input devices and pressure ranges")&W_CLICK) {
    ui.o.input^=1;
    if (!ui.o.input) u_cal.choice=u_cal.mode=u_cal.n=u_cal.warning=0;
  }
  if (advanced || ((d&DEV_PEN) && (d&DEV_FORCE))) {
    u_cut(&q,'r',6);
    int device=u_tabs(q,profiles,LEN(profiles),force);
    if (device!=force) u_cal.choice=device?DEV_FORCE:DEV_PEN,u_cal.mode=u_cal.n=u_cal.warning=0,u_cal.raw=0;
  } else {
    ui.id+=2;
    const char *device=pen ? profiles[force]:touch?"Touch":"Mouse";
    u_text(q,u_f("%s%s%s%s",device,tilt?"   Tilt":"",twist?"   Twist":"",!force&&(d&DEV_ERASER)?"   Eraser":""),0,0x1d5078);
  }
  Pressure profile=u_profile(force);
  u_cut(&s,'t',5);
  int rows=1+2*(touch||advanced)+(pressure?2+advanced+(advanced||force):0);
  int room=c.y1-s.y0-(int)u_sc[8].off-rows*(DP(ui.row)+DP(ui.big?2:1))-DP(ui.big?28:22);
  if (pressure && (force || u_cal.mode)) room-=DP(ui.big?26:21);
  float h=CL(room/ui.k,ui.big?84:79,ui.big?178:188);
  q=u_cut(&s,'t',h);
  R pad=q,g={0};
  if (pressure) g=u_cut(&pad,'l',MIN(h,(q.x1-q.x0)/ui.k*.41f)),u_cut(&pad,'l',7);
  int f=u_tip(u_wid(pad),"Test pressure without marking the picture");
  if (f&W_DOWN) {
    ui.own=1;
    if (A.sensor==source || (force && !A.sensor)) {
      u_cal.active=source,u_cal.lo=1,u_cal.hi=u_cal.raw=0,u_cal.warning=u_cal.n=0;
      if(!u_cal.mode || !u_cal.stage)u_cal.steps=0;
      memset(u_cal.hist,0,sizeof u_cal.hist);
      if (u_cal.mode) u_cal.mode=2;
      u_record(0);
    } else if (u_cal.mode) toast(force?"Use the trackpad to calibrate":"Use the pen to calibrate");
  }
  float p=u_cal.active ? u_cal.raw:0;
  u_sunk(pad,1);
  if (!empty(g)) u_response(g,&profile,force,&p); else ui.id++;
  float e=pen_curve(profile,p,force);
  if ((f&W_HELD) && !empty(g)) {
    g=u_in(g,DP(ui.big?9:7));
    u_ring((V){g.x0+p*(g.x1-g.x0),g.y1-e*(g.y1-g.y0)},DP(4),ui.lw,HX(0x8f5900),HX(0xffc53f));
  }
  if (u_cal.mode) u_box(pad,2,0x0aff9900,0x0aff9900,HX(ACC));
  if(force && u_cal.n>1 && (!u_cal.mode || (f&W_HELD))) u_trace(u_in(pad,DP(8)),profile);
  else if (!(f&W_HELD)) u_text(pad,u_cal.mode?u_cal.stage?"Firmer stroke":"Light stroke":force?"Test Force Touch":pen?"Test your pen":"Press here to test",1,DIM);
  else {
    V m={(pad.x0+pad.x1)/2.f,(pad.y0+pad.y1)/2.f}; float size=MIN(pad.y1-pad.y0,pad.x1-pad.x0)*.42f, ln=A.lean*6.2831853f, tw=A.twist*6.2831853f;
    u_ring(m,MAX(1,e*size),ui.lw,HX(0x2e81b8),HX(0xb5def6));
    if (tilt) u_line(m,(V){m.x+cosf(ln)*A.tilt*size,m.y+sinf(ln)*A.tilt*size},DP(2),HX(0x2b3e54),0,0,0);
    if (twist) u_line(m,(V){m.x+cosf(tw)*size,m.y+sinf(tw)*size},DP(2),HX(0xd8433a),0,0,0);
  }
  q=u_cut(&s,'t',ui.big ? 28:22);
  if (pressure) {
    const char *readout=u_f("Raw %.1f%%   Output %.1f%%%s%s",p*100,e*100,tilt?u_f("   Tilt %.0f\302\260",A.tilt*90):"",twist?u_f("   Twist %.0f\302\260",A.twist*360):"");
    u_textx(q,readout,1,HX(DIM),u_tw(readout,ui.em)>q.x1-q.x0 ? ui.em*.85f:ui.em);
    q=u_row(&s);
    if (u_tip(u_btn(u_cut(&q,'r',ui.big ? 67:70),-1,"Reset",0),"Reset this device's curve and pressure range")&W_CLICK) {
      profile=force?u_force:(Pressure){1,0,1},A.curve[force]=(Response){0},u_cal.mode=u_cal.warning=u_cal.n=0;
    }
    u_cut(&q,'r',5);
    if (u_tip(u_btn(u_cut(&q,'l',ui.big?95:107),-1,u_cal.mode?"Cancel":"Calibrate",u_cal.mode?ON:0),force?"Make one light stroke and one comfortably firm stroke":"Press lightly in the test area, vary pressure and lift to save")&W_CLICK) {
      u_cal.mode=!u_cal.mode,u_cal.choice=source,u_cal.stage=u_cal.warning=u_cal.n=0;
    }
    int reading=u_cal.mode==2&&u_cal.hi>=u_cal.lo;
    float a=100*(reading?u_cal.lo:profile.plo),b=100*(reading?u_cal.hi:profile.phi);
    u_text(q,u_f("%.0f%% to %.0f%%",a,b),1,DIM);
    if (force || u_cal.mode) {
      q=u_cut(&s,'t',ui.big?26:21);
      const char *t=u_cal.warning==1?"No Force Touch data. Try Safari or the Mac app":u_cal.warning?"Try again with a wider pressure range":
        u_cal.mode?force?u_cal.stage?"2 of 2    Draw a firmer stroke, then lift":"1 of 2    Draw lightly, then lift":"Vary pressure comfortably and lift to save":
        u_cal.n>1?"The stroke shows your pressure from left to right":"Press only as firmly as feels comfortable";
      u_textx(q,t,1,HX(u_cal.mode?ACC:DIM),MIN(ui.em*.93f,ui.em*(q.x1-q.x0)/u_tw(t,ui.em)));
    }
    u_slide(u_row(&s),"Curve",&profile.press,.25f,4,"%.2f",2);
    float lo=100*profile.plo,hi=100*profile.phi;
    if (advanced) {
      if(u_slide(u_row(&s),"Minimum",&lo,0,95,"%.0f%%",1))profile.plo=.01f*lo,profile.phi=MAX(profile.phi,profile.plo+.05f);
    } else ui.id++;
    if (advanced||force) {
      if(u_slide(u_row(&s),force?"Full at":"Maximum",&hi,5,100,"%.0f%%",1))profile.phi=.01f*hi,profile.plo=MIN(profile.plo,profile.phi-.05f);
      if(force&&ui.hot==ui.id)u_tip(W_HOT,"Reduce this to reach full pressure with a lighter touch");
    } else ui.id++;
    if (ui.mode==M_ACT) u_pressure(force,profile);
  } else ui.id+=5,u_textx(q,"Try a pen to see its controls.",1,HX(DIM),ui.em*.96f);
  if ((n=u_combo(u_row(&s),"Taper",taper,3,A.taper))>=0) A.taper=n;
  PICKS(taper,T_WIDTH,I_INPUT,T_VPENCIL);
  if (touch||advanced) { if ((n=u_combo(u_row(&s),"Finger",finger,3,A.finger))>=0) A.finger=n; } else ui.id++;
  PICKS(finger,I_TOUCH,T_HAND,I_INPUT);
  if (advanced||touch) {
    q=u_row(&s);
    if (u_check(u_col(q,0,2,4),"Touch layout",ui.big)) ui.cmd=UC_TOUCH+1;
    if (u_check(u_col(q,1,2,4),"Left-handed",ui.o.lefty)) ui.o.lefty^=1;
  }
  u_scrolled(8,c,s,old);
}
#include "strokeui.h"
#include "fontpicker.h"
static void u_dlg(void) {
  R find={0};
  static const struct { const char *title, *ok; short w, h; } t[] = {{0}, {"New canvas", "Create", 592, 432}, {"Canvas size", "Apply", 332, 258}, {"Filter", "Apply", 334, 184}, {"Export", "Export", 564, 510}, {"Import", "Choose files...", 564, 510}, {"Input settings", 0, 414, 366}, {"Keyboard shortcuts", 0, 664, 510}, {"About Paint", 0, 340, 196}, {"Save project as", "Save", 386, 146}, {"Workspace settings", 0, 372, 376}, {"Grid and tiling",0,384,386}, {"Map layer to palette","Apply",354,282}, {"Slice into frames","Slice",426,380}, {"Output size","Done",406,348},{"Rename layer","Rename",326,126},{"Frame duration","Apply",360,210},{"Frame tags","Apply",398,310},{"Onion skin settings",0,324,173},{"Close document",0,358,144},{"Line settings",0,358,326},{"Refine selection","Apply",334,246},{"Fill","Apply",334,298},{"Install or download",0,334,201},{"Fonts","Use font",526,492},{"Layer style","Apply",372,420},{"Content-aware scale","Apply",420,416},{"Liquify","Apply",304,248},{"Vanishing point","Apply",334,260},{"Adaptive wide angle","Apply",334,256}};
  int d = ui.dlg, f, ok = 0, brief=u_brief(),preview=u_previewing(); Sym *doc = D.s; if (!d) return;
  R scr = {0, 0, ui.w, ui.h}, w = u_mid(scr, MIN((d == DLG_NEW && ui.fk ? 346 : t[d].w) * (ui.big && d == DLG_NEW ? 1.28f : ui.big && d == DLG_SIZE ? 1.1f : 1), ui.w / ui.k - 12), MIN(d==DLG_PEN?u_inputheight():d==DLG_LINE?u_lineheight():preview ? u_fheight() : (d == DLG_NEW && ui.fk ? 322 : d == DLG_SHEET && !u_sheetfmt(fmt_at(ui.fk)) ? 196 : t[d].h) * (ui.big ? d == DLG_LAYOUT ? 1.72f : 1.4f : 1), ui.h / ui.k - 12)), c, q, old = ui.clip;
  if ((u_wid(scr)&W_HOT) && preview && d!=DLG_WARP && u_has(ui.cv,ui.x,ui.y)) ui.cur=(d==DLG_FILT && uf_focus(ui.fk) && !ui.space) || (d==DLG_LENS && !lu.tab && !(ui.mods&MOD_ALT)) || d==DLG_PLANE ? CUR_CROSS : CUR_HAND;
  if (d==DLG_SKIN && !ui.big) w.y1=w.y0+MIN(w.y1-w.y0,DP(65+4*(ui.row+1)));
  if (u_win.paint!=Z_DLG && d!=DLG_LINE && d!=DLG_SKIN && !preview && d != DLG_TILE && d != DLG_SLICE) u_box(scr, 0, 0x38402c1a, 0x38402c1a, 0);
  if (u_win.paint==-Z_DLG) return;
  if ((preview || d==DLG_SKIN || d==DLG_LINE) && (!ui.dv[3] || ui.dv[4]!=ui.w || ui.dv[5]!=ui.h)) {
    ui.dpos.x=(preview?u_fbelow():ui.big && ui.h>ui.w)?0:ui.o.lefty?DP(8)-w.x0:ui.w-w.x1-DP(8);
    ui.dpos.y=ui.big?ui.h-w.y1-DP(6):DP(68)-w.y0,ui.dv[4]=ui.w,ui.dv[5]=ui.h;
  } else if (preview || d==DLG_LINE) ui.dpos.y+=(ui.big?-1:1)*(ui.dv[3]-w.y0);
  if (preview || d==DLG_SKIN || d==DLG_LINE) ui.dv[3]=MAX(1,w.y0);
  ui.dpos.x = CL(ui.dpos.x, -w.x0, ui.w - w.x1), ui.dpos.y = CL(ui.dpos.y, -w.y0, ui.h - w.y1), w.x0 += (int)ui.dpos.x, w.x1 += (int)ui.dpos.x, w.y0 += (int)ui.dpos.y, w.y1 += (int)ui.dpos.y;
  ui.modal=w, u_frame(w), u_wid(w); c = u_in(w, ui.lw * 2);
  q = u_cut(&c, 't', ui.big ? brief ? 34 : 40 : 27); f = u_wid(q);
  if (f&W_DOWN) u_holdwindow(w,ui.id,ui.dpos);
  if (f&(W_HOT|W_HELD)) ui.cur=CUR_MOVE;
  if (f & W_DRAG && !u_win.sec) ui.dpos.x += ui.x - ui.lx, ui.dpos.y += ui.y - ui.ly;
  R x = u_cut(&q, 'r', ui.big ? 40 : 34); x.y1 -= DP(6); f = u_tip(u_wid(x),"Close   Esc"); u_skin(x,f&W_HOT ? 8:7), u_iconx(x,I_CLOSE,~0u,0); if (f & W_CLICK) { u_close(0); return; }
  q.x0 += DP(8), q.y1 -= DP(3), u_text(q,d==DLG_WARP && ui.fk?"Grid warp":d==DLG_FILL ? (r_op.under?"Fill layer mask":D.sel?"Fill selection":"Fill layer") : d==DLG_FILT ? (uf.browse?"Filter gallery":u_adj.on?u_f("Adjustments    %s",LY.name):u_f("Filter    %s",D.sel?"Selection":LY.name)) : d == DLG_NEW && ui.fk ? "New sprite" : t[d].title, 0, TXT); c = (R){c.x0 + DP(5), c.y0, c.x1 - DP(5), c.y1 - DP(5)}, u_box(c, 2, HX(0xfbfdff), HX(0xf1f6fb), HX(0x7c95b0)), c = u_in(c, DP(brief ? 6 : 11));
  if (t[d].ok) { q = u_cut(&c, 'b', ui.big ? brief ? 34 : 40 : 24); if (u_btn(u_cut(&q, 'r', preview && c.x1-c.x0<DP(260) ? 64:84), -1, "Cancel", 0) & W_CLICK) { u_close(0); return; } u_cut(&q, 'r', 8); if (u_btn(u_cut(&q, 'r', d == DLG_IMPORT ? 116 : preview && c.x1-c.x0<DP(260) ? 64:84), -1, uf.browse?"Open":t[d].ok, ((d==DLG_EXPORT || d==DLG_IMPORT) && ui.fk<0)||(d==DLG_FONTS&&!fo.ready)||(d==DLG_FILT&&(uf.browse?!fg.count:!!uf_need(ui.fk))) ? OFF : ON) & W_CLICK) ok = 1;
    if (preview) {
      if(uf.browse && !fg.returning)u_text(q,u_f("%d filters",fg.count),0,DIM);
      else if(u_check(q,"Preview",ui.dv[0])) {
        ui.dv[0]^=1;
        if(d==DLG_FILT)u_fpreview(ui.dv[0]?0:2);
        if(d==DLG_STYLE)su_preview();
        if(u_surface(d))U_SURF.preview();
      }
      if (ui.hot==ui.id) u_tip(W_HOT,"Compare with the original   P");
    } else if (d==DLG_EXPORT && c.x1-c.x0>=DP(365) && fmt_at(ui.fk) && fmt_bundle(fmt_at(ui.fk))) u_embed(q); else ui.id++;
    u_cut(&c,'b',brief ? 4 : 10);
  }
  if (d==DLG_RENAME) {
    q=u_row(&c);
    if (ui.dv[0]) u_editstart(ui.id+1,ui.file),ui.dv[0]=0;
    u_field(q,ui.file,sizeof LY.name,"Layer name");
  }
  if (d == DLG_SAVE || d == DLG_EXPORT) {
    q = u_cut(&c,'t',brief && ui.big ? 32 : ui.row);
    if (brief) { find=u_cut(&q,'r',(q.x1-q.x0)*.42f/ui.k), u_cut(&q,'r',5); }
    else u_text(u_cut(&q,'l',50),"Name",0,TXT);
    const Fmt *m = fmt_at(ui.fk);
    if (m) {
      const char *ext=A.embed&&d==DLG_EXPORT&&fmt_bundle(m)==2?".zip":u_f(".%.*s",(int)strcspn(m->ext," "),m->ext);
      u_text(u_cut(&q,'r',MAX(42,u_tw(ext,ui.em)/ui.k+8)),ext,1,DIM);
    }
    u_field(q, ui.file, sizeof ui.file, "Untitled"), ui.form[0] = ui.id, u_cut(&c, 't', brief ? 4 : 8);
    if (d == DLG_SAVE) u_text(u_row(&c), "Includes layers, shapes and animation", 0, DIM);
  }
  if (d == DLG_NEW && ui.fk) {
    R a = u_row(&c); static const int size[] = {8,16,24,32,48,64,128};
    FR(i,LEN(size)) if (u_btn(u_col(a,i,LEN(size),2),-1,u_f("%d",size[i]),ui.dv[0] == size[i] && ui.dv[1] == size[i] ? ON : 0) & W_CLICK) ui.dv[0] = ui.dv[1] = size[i];
    u_cut(&c,'t',6);
  } else if (d == DLG_NEW) {
    if (c.x1 - c.x0 > DP(500)) q = u_cut(&c, 'r', ui.big ? 258 : 218), u_cut(&c, 'r', 12);
    else if (c.y1 - c.y0 > DP(ui.big ? 345 : 245)) q = u_cut(&c, 't', ui.row * 4 + 24), u_cut(&c, 't', 8);
    else {
      static const char *const tabs[] = {"Dimensions", "Presets"};
      if (ui.edit) ui.cat=ui.edit!=ui.form[0] && ui.edit!=ui.form[1] && ui.edit!=ui.form[2];
      ui.cat = u_tabs(u_cut(&c, 't', ui.big ? 38 : 24), tabs, 2, ui.cat), u_cut(&c, 't', 5);
      if (ui.cat) { lib_panel(LB_CANVAS, c); if (ok) u_close(1); return; }
      q = c, c.y1 = c.y0;
    }
    if (!empty(c)) lib_panel(LB_CANVAS, c),ui.id++;
    c = q; if (D.s != doc) { ui.dlg = 0, u_zoom(0); return; }
  }
  if(d==DLG_SIZE)resize_panel(c,old);
  else if(d==DLG_NEW) {
    R v=c,s=u_scroll(8,v);
    FR(i,2) {
      u_number(u_row(&s),i?"Height":"Width",ui.dv+i,IMG_MAX,"px");
      ui.form[i]=ui.id,u_cut(&s,'t',3);
    }
    {
      u_number(u_row(&s), "Rate", ui.dv + 2, 120, "fps"), ui.form[2] = ui.id, u_cut(&s, 't', 3);
      if (u_check(u_row(&s), "Transparent paper", !((u32)ui.dv[3] >> 24))) ui.dv[3] = (u32)ui.dv[3] >> 24 ? ui.dv[3] & 0xffffff : ui.dv[3] | 0xff000000;
      if (v.y1 - s.y0 > DP(ui.row * 2)) {
        u_cut(&s, 't', 8), u_text(u_row(&s), u_f("%.1f megapixels", ui.dv[0] / 1e6 * ui.dv[1]), 0, z_dim(ui.dv[0], ui.dv[1]) ? DIM : 0xb02d20);
        q = u_cut(&s, 't', MIN(160, (v.y1 - s.y0) / ui.k - 4));
        float scale = MIN((q.x1 - q.x0) / ui.k / ui.dv[0], (q.y1 - q.y0) / ui.k / ui.dv[1]);
        u_chip(u_mid(q, MAX(6, ui.dv[0] * scale), MAX(6, ui.dv[1] * scale)), ui.dv[3], 0);
      }
    }
    u_scrolled(8, v, s, old);
  } else if (d == DLG_TILE || d == DLG_SLICE || d == DLG_SHEET) {
    R s = u_scroll(8,c);
    if (d == DLG_TILE) u_gridopts(&s); else u_sheetopts(&s,d == DLG_SLICE);
    u_scrolled(8,c,s,old);
  } else if (d == DLG_MAP) {
    static const char *const modes[] = {"Nearest colour","Ordered Bayer","Error diffusion"};
    int n = u_combo(u_row(&c),"Dither",modes,3,ui.dv[0]); if (n >= 0) ui.dv[0]=n;
    PICKS(modes,I_SWATCHES,I_F_DITHER,I_F_GRAIN);
    u_text(u_row(&c),u_f("%d colours   %s",lib_palette(0),D.sel ? "Selection" : LY.name),0,DIM);
    u_mapimage(c,ui.dv[0]);
  } else if(d==DLG_FILL) {
    R old=ui.clip,s=u_scroll(8,c);
    u_fillopts(&s,&u_pour.value,1),u_scrolled(8,c,s,old);
  } else if(d==DLG_REFINE) { u_refopts(c);
  } else if (d==DLG_FILT) { u_fopts(c);
  } else if (d == DLG_EXPORT || d == DLG_IMPORT) { ok |= u_formats(c, d == DLG_EXPORT, find);
  } else if (d==DLG_DURATION) {
    static const int ms[]={16,33,50,80,100,125,250,500};
    R s=u_scroll(8,c);
    u_text(u_row(&s),u_f("Frame %d of %d    %.2f s",ui.fk+1,CS.nf,u_elapsed(ui.fk)),0,DIM);
    q=u_row(&s);
    FR(i,LEN(ms)) if (u_btn(u_col(q,i,LEN(ms),1),-1,u_f("%d",ms[i]),!ui.dv[2]&&ms[i]==ui.dv[0]?ON:0)&W_CLICK) ui.dv[0]=ms[i],ui.dv[2]=0;
    if (u_number(u_row(&s),"Duration",ui.dv,65535000,"ms")) ui.dv[2]=0;
    if (u_check(u_row(&s),u_f("Use document rate   %.2f fps",D.fps),ui.dv[2])) ui.dv[2]^=1,ui.dv[0]=ui.dv[2]?(int)round(1000/D.fps):ui.dv[1];
    u_scrolled(8,c,s,old);
  } else if (d==DLG_LINE) u_linedlg(c);
  else if (d==DLG_CLOSE) {
    q=u_cut(&c,'b',ui.big?42:25);
    u_text(u_cut(&c,'t',ui.big?32:23),"Save changes before closing?",0,TXT);
    u_text(u_cut(&c,'t',ui.big?34:24),ui.file,0,0x16558f);
    if (u_btn(u_col(q,0,3,6),-1,"Save",ON)&W_CLICK) ok=1;
    if (u_btn(u_col(q,1,3,6),-1,"Discard",0)&W_CLICK) ok=2;
    if (u_btn(u_col(q,2,3,6),-1,"Cancel",0)&W_CLICK) u_close(0);
  } else if (d==DLG_SKIN) {
    static const char *const sides[]={"Before and after","Before only","After only"};
    int depth=A.onion,side=A.onion_side,alpha=A.onion_alpha;
    R s=u_scroll(8,c);
    q=u_row(&s);
    if (u_btn(u_cut(&q,'r',86),I_UNDO,"Reset",0)&W_CLICK) u_anim.depth=A.onion=2,A.onion_side=A.onion_alpha=0;
    if (u_check(q,"Show onion skin",A.onion)) A.onion=A.onion?0:u_anim.depth;
    float a=u_anim.depth,b=100.f*(A.onion_alpha?A.onion_alpha:140)/255;
    if (u_slide(u_row(&s),"Frames",&a,1,8,"%.0f",1)) u_anim.depth=A.onion=(int)roundf(a);
    if (u_slide(u_row(&s),"Opacity",&b,1,100,"%.0f%%",1)) A.onion_alpha=(int)roundf(2.55f*b),A.onion=u_anim.depth;
    int z=u_combo(u_row(&s),"Show",sides,3,A.onion_side);
    PICKS(sides,I_ONION,I_PREV,I_NEXT);
    if (z>=0) A.onion_side=z,A.onion=u_anim.depth;
    if (depth!=A.onion || side!=A.onion_side || alpha!=A.onion_alpha) dirty_all(),ui.prefms=ui.ms+1300;
    u_scrolled(8,c,s,old);
  } else if (d==DLG_TAG) {
    int nr=timeline_tags(),i=ui.fk,a=ui.big?40:28;
    R s=u_scroll(8,c);
    q=u_row(&s);
    if (u_tip(u_btn(u_cut(&q,'r',a),I_TRASH,0,i<0 ? OFF:0),"Delete tag")&W_CLICK && timeline_set_tag(i,0)) { u_close(0); return; }
    if (u_tip(u_btn(u_cut(&q,'r',a),I_PLUS,0,i<0?ON:0),"Add a tag")&W_CLICK) u_settag(-1);
    if (u_tip(u_btn(u_cut(&q,'l',a),I_PREV,0,nr?0:OFF),"Previous tag")&W_CLICK) u_settag(i>0?i-1:nr-1);
    if (u_tip(u_btn(u_cut(&q,'r',a),I_NEXT,0,nr?0:OFF),"Next tag")&W_CLICK) u_settag((i+1)%nr);
    u_text(q,i<0?"New tag":u_f("Tag %d of %d",i+1,nr),1,DIM);
    u_cut(&s,'t',5); u_field(u_row(&s),u_tag.name,sizeof u_tag.name,"Tag name");
    q=u_row(&s);
    u_nat(u_col(q,0,2,8),"First",ui.dv,1,CS.nf),u_nat(u_col(q,1,2,8),"Last",ui.dv+1,1,CS.nf);
    int direction=u_combo(u_row(&s),"Playback",u_directions,4,u_tag.dir);
    if (direction>=0) u_tag.dir=direction;
    q=u_row(&s);
    u_nat(u_col(q,0,2,8),"Repeat",&u_tag.repeat,0,65535);
    if (u_check(u_col(q,1,2,8),"Forever",!u_tag.repeat)) u_tag.repeat=u_tag.repeat?0:1;
    u_cut(&s,'t',6),q=u_row(&s);
    FR(j,8) {
      static const u32 colors[]={0x1486dd,0x00ae84,0x98cb3d,0xffbc20,0xff8532,0xd02952,0x9e42c8};
      u32 color=j<7?HX(colors[j]):A.col[0]|0xff000000;
      R b=u_col(q,j,8,3);
      if (u_tip(u_wid(b),j<7?u_hex(color):"Use foreground colour")&W_CLICK) u_tag.color=color;
      u_chip(b,color,color==u_tag.color);
    }
    u_cut(&s,'t',5);
    u_text(u_row(&s),u_f("%d frame%s    %s",MAX(0,ui.dv[1]-ui.dv[0]+1),ui.dv[1]==ui.dv[0]?"":"s",u_directions[u_tag.dir]),0,DIM);
    u_scrolled(8,c,s,old);
  } else if (d == DLG_PEN) {
    u_input(c);
  } else if (d == DLG_LAYOUT) {
    static const char *const sizes[] = {"100%", "110%", "125%", "150%", "175%", "200%"}, *const mats[] = {"Sky blue", "Silver", "Slate", "Graphite", "Warm grey"}, *const modes[] = {"Automatic", "Touch", "Desktop"};
    R v = c, s = u_scroll(8, v); int n;
    static const char *const density[]={"Normal","Compact","Roomy"};
    u_workspace(u_row(&s),"Workspace");
    if ((n=u_combo(u_row(&s),"Density",density,3,ui.o.density))>=0) ui.o.density=n,ui.reflow=1;
    PICKS(density,I_PANELS,I_TABS,I_TOOLSET);
    if ((n = u_combo(u_row(&s), "UI scale", sizes, LEN(sizes), ui.o.scale)) >= 0) ui.o.scale = n, ui.reflow = 1;
    if ((n = u_combo(u_row(&s), "Interface", modes, LEN(modes), ui.o.touch)) >= 0) ui.o.touch = n, ui.reflow = 1;
    PICKS(modes,I_SLIDERS,I_TOUCH,I_PANELS);
    if ((n = u_combo(u_row(&s), "Backdrop", mats, LEN(mats), ui.o.mat)) >= 0) ui.o.mat = n;
    q = u_row(&s); FR(i, LEN(mats)) {
      R b = u_col(q, i, LEN(mats), 4);
      if (u_tip(u_wid(b), mats[i]) & W_CLICK) ui.o.mat = i;
      u_box(b, 2, HX(u_mats[i][0]), HX(u_mats[i][1]), HX(ui.o.mat == i ? ACC : LINE));
      if (ui.o.mat == i) u_iconx(b, I_CHECK, i == 3 ? ~0u : HX(0x144479), 0);
    }
    u_cut(&s, 't', 5), q = u_row(&s);
    if (u_check(u_col(q, 0, 2, 4), "Left-handed", ui.o.lefty)) ui.o.lefty ^= 1;
    if (u_check(u_col(q, 1, 2, 4), "Tooltips", !ui.o.notips)) ui.o.notips ^= 1;
    q = u_row(&s);
    if (u_check(u_col(q, 0, 2, 4), "Pixel grid", ui.o.grid)) ui.o.grid ^= 1;
    if (u_check(u_col(q, 1, 2, 4), "Rulers", ui.o.ruler)) ui.o.ruler ^= 1;
    if (u_check(u_row(&s),"Zoom with mouse wheel",ui.o.zoomwheel)) ui.o.zoomwheel ^= 1;
    if (ui.o.mode==U_SIMPLE && !ui.big) {
      q=u_row(&s);
      if (u_check(u_col(q,0,2,4),"All tools",ui.o.basic&1)) ui.o.basic^=1;
      if (u_check(u_col(q,1,2,4),"Quick brushes",!(ui.o.basic&8))) ui.o.basic^=8;
    }
    u_cut(&s, 't', 7), q = u_cut(&s, 't', ui.big ? 40 : 24);
    if (u_btn(u_col(q, 0, 2, 6), -1, "Reset layout", 0) & W_CLICK) u_reset();
    if (u_btn(u_col(q, 1, 2, 6), -1, "Keyboard...", 0) & W_CLICK) ui.cmd = UC_KEYS + 1;
    u_cut(&s,'t',5); if (u_btn(u_cut(&s,'t',ui.big?40:24),T_PEN,"Input settings...",0)&W_CLICK) ui.cmd=UC_PEN+1;
    u_scrolled(8, v, s, old);
  } else if (d == DLG_KEYS) {
    q = u_row(&c);
    if (u_btn(u_cut(&q, 'r', ui.big ? 98 : 108), -1, "Reset keys", 0) & W_CLICK) u_defaults(), ui.bind = 0;
    u_cut(&q, 'r', 6); if (u_field(q, ui.search, sizeof ui.search, "Find an action or key") || ui.edit) ui.bind = 0, u_sc[8].off=0;
    q = u_cut(&c,'t',26);
    const char *hint=ui.bind ? u_f("%s    Press a key or Backspace to clear",u_action(ui.bind-1)) : "Select a shortcut to change it";
    if (ui.bind && u_tw(hint,ui.em)>q.x1-q.x0) hint=u_f("%s    Press a key",u_action(ui.bind-1));
    u_text(q,hint,0,DIM);
    u_sunk(c, 1), c = u_in(c, ui.lw); R s = u_scroll(8, c); int cols = c.x1 - c.x0 > DP(576) ? 2 : 1, num = 0, last = -2; s.x0 += DP(4), s.x1 -= DP(4);
    FR(k, LEN(u_keys)) {
      int i = (k + UC_N) % LEN(u_keys), group = i < UC_N ? u_cmds[i].menu : -1;
      if (i==UC_OFFLINE && !offline_copy) continue;
      const char *label = group < 0 ? "Tools" : group >= MN_N ? "Brush and colour" : u_menus[group];
      if (!u_match(u_action(i), ui.search) && !u_match(u_chord(i), ui.search) && !u_match(label, ui.search)) continue;
      if (last != group) {
        q = u_cut(&s, 't', ui.big ? 30 : 22), u_box(q, 0, HX(0xf5f9fe), HX(0xe2eef9), 0), q.x0 += DP(6), u_text(q, label, 0, 0x1f4d7a), last = group, num = 0;
      }
      if (!(num % cols)) q = u_cut(&s, 't', ui.big ? 42 : 24);
      R row = u_col(q, num++ % cols, cols, 12); int on = ui.bind == i + 1;
      int hit=u_tip(u_cell(row,on),"Click to assign. Right click to restore the default");
      if (hit&W_CLICK) ui.bind=on ? 0 : i+1;
      if (hit&W_RIGHT) U_MENU(i,CX_BIND,CX_DEFAULT);
      if (empty(isect(row, c))) continue;
      const char *key = on ? "Press key" : u_keys[i] ? u_chord(i) : "-";
      R b = u_cut(&row, 'r', MAX(58, u_tw(key, ui.em) / ui.k + 14)); b = u_in(b, DP(2));
      u_skin(b,on ? 3:0),u_text(b,key,1,0x1f4d7a), row.x0+=DP(4);
      if (i>=UC_N) { u_icon(u_cut(&row,'l',ui.big ? 30:23),i-UC_N,0); row.x0+=DP(4); }
      u_text(row,u_action(i),0,TXT);
    }
    if (last == -2) u_text(u_row(&s), "No matching actions", 1, DIM);
    u_scrolled(8, c, s, old);
  } else if(d==DLG_STYLE)su_panel(c);
  else if(d==DLG_SEAMS)seam_panel(c);
  else if(u_surface(d))U_SURF.panel(c);
  else if(d==DLG_FONTS)ok|=fp_panel(c);
  else if(d==DLG_OFFLINE && offline_copy) {
    int mode=offline_copy(0),save=0;
    static const char *const status[]={"Install from your browser if available","This copy opens offline","Paint is installed","Install Paint","Share > Add to Home Screen","File > Add to Dock","Paint is ready offline"};
    int h=(c.y1-c.y0)/ui.k;
    float row=MIN(ui.big?42:26,h*.2f),gap=MIN(ui.big?10:7,h*.05f);
    q=u_cut(&c,'t',row);
    if(mode==3) {
      if(u_btn(q,I_PLUS,status[3],ON)&W_CLICK)save=3;
    } else u_textx(q,status[mode],1,HX(0x1f4d7a),MIN(ui.em,ui.em*(q.x1-q.x0-4)/u_tw(status[mode],ui.em)));
    FR(i,2) {
      u_cut(&c,'t',gap);
      q=u_cut(&c,'t',(h-row)*.5f-gap);
      if(u_btn(q,-1,0,0)&W_CLICK)save=i+1;
      u_icon(u_cut(&q,'l',ui.big?42:35),i?I_EXPORT:I_SAVE,0);
      q.x1-=DP(5);
      R title=q;title.y1=q.y0=(q.y0+q.y1)/2;
      title.y0+=DP(4),q.y1-=DP(4);
      u_text(title,i?"Save offline site (.zip)":"Save offline app (.html)",0,TXT);
      const char *t=i?"Unzip on an HTTPS host":"One file without your artwork";
      u_textx(q,t,0,HX(DIM),MIN(ui.em*.92f,ui.em*(q.x1-q.x0-4)/u_tw(t,ui.em)));
    }
    if(save) {
      if(offline_copy(save))u_close(0);
      else toast("Could not prepare Paint. Try again");
    }
  } else if (d == DLG_ABOUT) {
    q=u_cut(&c,'t',38), u_iconx(u_cut(&q,'l',34),T_BRUSH,HX(0x1f4d7a),HX(0xb3d6f2)), u_textx(q,"Paint",0,HX(0x1f4d7a),24*ui.k);
    u_text(u_cut(&c,'t',22),"Paint, draw and animate.",0,TXT);
    u_text(u_cut(&c,'t',22),ui.big ? "Hold a tool for more options." : "Right-click a tool for more options.",0,DIM);
    q=u_cut(&c,'b',ui.big ? 40:25);
    if (u_btn(u_col(q,0,2,6),-1,"Shortcuts",0)&W_CLICK) ui.cmd=UC_KEYS+1;
    if (u_btn(u_col(q,1,2,6),-1,"Licences",0)&W_CLICK) ui.cmd=UC_LICENCE+1;
  }
  if (ok) u_close(d==DLG_CLOSE?ok:1);
}

typedef struct { int id, y, from, to, sep; } MenuRow;
typedef struct { MenuRow *row; int n, cap, w, h, active, next, pick, left; R box; } MenuPane;
static MenuPane u_pane[8];
static const char *u_group(int i) {
  if (ui.pop != 1) return ui.pop == 2 && ui.groups && ui.groups[i] ? ui.groups[i] : "";
  if (ui.pid < 0) return "";
  int fx=fg_kind(i);
  if(fx>=0)return u_fgroups[fx];
  static const struct { int lo, hi; const char *name; } g[] = {
    {UC_LIQUIFY,UC_LENS,"Distort"},{UC_DUPDOC,UC_NEXTDOC,"Documents"},{UC_GROW,UC_SELLAY,"Selection"},{UC_MARQUEE,UC_REFINE,"Selection"},{UC_FILL,UC_DEFINE,"Fill"},{UC_CFLIPH,UC_CROTL,"Flip and rotate"},
    {UC_LSHOW,UC_LCLIP,"Layer options"},{UC_LFLIPH,UC_LFLIPV,"Flip"},{UC_MSET,UC_MDROP,"Layer mask"},
    {UC_EFFECTS,UC_SCLEAR,"Layer style"},{UC_PMNEW,UC_PMDROP,"Path mask"},
    {UC_FRONT,UC_BACK,"Arrange"},{UC_UNION,UC_SECT,"Combine paths"},{UC_PATHXOR,UC_PATHXOR,"Combine paths"},
    {UC_PATHJOIN,UC_PATHSEPARATE,"Combine paths"},{UC_SMOOTH,UC_STRAIGHT,"Edit paths"},{UC_OUTLINE,UC_UNIFORM,"Edit paths"},
    {UC_PATHREVERSE,UC_PATHWIND,"Edit paths"},{UC_ONCURVE,UC_LINEDLG,"Edit paths"},
    {UC_ALEFT,UC_DISTV,"Align and distribute"},{UC_PPREV,UC_PMAP,"Palette tools"},
    {UC_MOTION,UC_UNTWEEN,"Tween"},{UC_FCUT,UC_FREV,"Frames"},{UC_FIRST,UC_LAST,"Go to frame"},
    {UC_VLEFT,UC_VZERO,"Rotate view"},{UC_PLEFT,UC_PDOCK,"Panels"},{UC_PCOLOR,UC_PRESET,"Panels"},{UC_LBRUSH,UC_LSTYLE,"Libraries"}
  };
  FR(j,LEN(g)) if (i >= g[j].lo && i <= g[j].hi) return g[j].name;
  return "";
}
static const char *u_mlabel(MenuRow a) {
  if (ui.pop==2 && ui.pid==-5) return u_f("%s%s",tab_name(a.id),tab_dirty(a.id)?" *":"");
  if (ui.pop==2 && ui.pid==-4) {
    TimelineTag t;
    return timeline_tag(a.id-1,&t)?u_f("%s    %d to %d",t.name,t.first+1,t.last+1):"All frames";
  }
  return a.to ? u_f("%.*s",a.to-a.from,u_group(a.id)+a.from) : ui.pop==4 ? u_cxname(a.id) : ui.pop == 1 ? u_label(a.id) : ui.pop == 3 ? u_menus[a.id] : ui.pl[a.id];
}
static int u_menabled(MenuRow a) { return a.to || (ui.pop!=1 && ui.pop!=4) || a.id>=UC_N ? 1 : u_state(a.id); }
static int u_mscroll(int d) { return d ? 24+d : 9; }
static int u_leftmenu(MenuPane *p, int w) {
  int left=p->box.x0-DP(4),right=ui.w-p->box.x1-DP(4);
  return !ui.big && (p->left ? left>=w || left>=right : right<w && left>right);
}
#include "menuart.h"
static void u_mbuild(int d, MenuRow branch) {
  MenuPane *p = u_pane+d; int rh = DP(ui.big ? 40 : 22);
  p->n = p->h = 0, p->active = p->next = p->pick = -1, p->w = DP(ui.big ? 206 : 112);
  const char *prefix = d ? u_group(branch.id) : "";
  int n = ui.pop==4 ? u_cx.n : ui.pop == 1 ? UC_N : ui.pop == 2 ? ui.pn : MN_N;
  static const int quick[]={UC_GALLERY,UC_FREPEAT,UC_FEDIT,UC_ADJUST,UC_BAKE};
  int extra=ui.pop==1 && ui.pm==MN_FILTER && !d ? LEN(quick):0;
  FR(index,n+extra) {
    int i=ui.pop==4 ? u_cx.id[index] : index<extra?quick[index]:index-extra;
    if(extra && index>=extra && (i==UC_GALLERY || i==UC_FREPEAT || i==UC_FEDIT || i==UC_ADJUST || i==UC_BAKE))continue;
    if(ui.pop==1 && ui.pm==MN_LAYER && i>UC_LDUP && i<=UC_VISIBLE)i=i==UC_LDUP+1?UC_VISIBLE:i-1;
    if (ui.pop==1 && i==UC_OFFLINE && !offline_copy) continue;
    if (ui.pop == 1 && ((u_cmds[i].menu != ui.pm && !(ui.pm==MN_LAYER && i==UC_ADJUST)) || (ui.pid==-1 && (i<UC_MSET || i>UC_MDROP)) || (ui.pid==-2 && (i<UC_PMNEW || i>UC_PMDROP)) || (ui.pid==-3 && (i<UC_EFFECTS || i>UC_SCLEAR)))) continue;
    const char *g = u_group(i); int from = branch.to;
    if (from && (strncmp(prefix,g,from) || (g[from] && g[from] != '/'))) continue;
    while (g[from] == '/') from++;
    int to = g[from] && d < LEN(u_pane)-1 ? from + (int)strcspn(g+from,"/") : 0;
    int cur = ui.pop == 2 && i == ui.pc, same = -1;
    if (to) FR(j,p->n) if (p->row[j].to == to && !strncmp(u_group(p->row[j].id),g,to)) { same=j; break; }
    if (same >= 0) { if (cur) p->pick = same; continue; }
    if(p->n==p->cap) {
      int k=MAX(16,p->cap*2);
      if(!resize_array(&p->row,k,sizeof(MenuRow)))break;
      p->cap=k;
    }
    int sep = p->n && (ui.pop==1 ? *u_cmds[i].label=='-' : ui.pop==4 && (i==CX_BIND || i==CX_TEXTALL || i==UC_ZFIT || i==UC_LNEW || i==UC_CUT || i==UC_ALL));
    if(extra)sep=i==UC_F_HUE || i==UC_ADJUST;
    if(ui.pop==2&&ui.pid==-6)sep=dk_sep(i);
    if (sep) p->h += DP(7);
    MenuRow a = {i,p->h,from,to,sep};
    if (cur) p->pick = p->n;
    p->row[p->n++] = a, p->h += rh;
    int w = u_tw(u_mlabel(a),ui.em) + DP(u_menuart()?ui.big?89:78:49);
    if ((ui.pop==1 || ui.pop==4) && !to) w+=u_tw(u_cxkey(i),ui.em);
    p->w = MAX(p->w,w);
  }
  if (!d && ui.pop == 2) p->w = MAX(p->w, ui.pr.x1 - ui.pr.x0);
  p->w = MIN(p->w,ui.w - DP(8));
  int head = ui.big && (d || (ui.pop == 1 && ui.pr.y1 != ui.pr.y0)), full = MIN(p->h + head * rh + 2 * DP(3),ui.h-DP(8));
  int x = ui.pr.x0, y = ui.pr.y1 + full + DP(4) <= ui.h ? ui.pr.y1 : ui.pr.y0 - full >= DP(2) ? ui.pr.y0 - full : ui.h - full - DP(4);
  p->left=0;
  if (d && !ui.big) {
    MenuPane *parent = p-1; R a = parent->box;
    p->left=u_leftmenu(parent,p->w), x=p->left ? a.x0-p->w+DP(2) : a.x1-DP(2);
    y = a.y0 + branch.y - (int)u_sc[u_mscroll(d-1)].off;
  }
  x = CL(x,DP(2),MAX(DP(2),ui.w-p->w-DP(6))), y = CL(y,DP(2),MAX(DP(2),ui.h-full-DP(4)));
  p->box = (R){x,y,x+p->w,y+full};
  u_sc[u_mscroll(d)].off = p->pick < 0 ? 0 : MAX(0,p->row[p->pick].y-full/2);
  ui.hoverid = ui.menums = 0, *ui.prefix = 0;
}
static void u_mback(void) {
  if (ui.depth > 0) ui.depth--, ui.pmove = u_pane[ui.depth].next, u_pane[ui.depth].next = -1;
  else if (ui.big && ui.pop == 1 && ui.pr.y1 != ui.pr.y0) ui.pop = 3, ui.pinit = 1;
  else ui.pop = 0;
  ui.hoverid = ui.menums = 0, *ui.prefix = 0;
}
static void u_mopen(int d, int j, int keys) {
  MenuPane *p = u_pane+d;
  if (p->next == j && ui.depth > d && !keys) return;
  p->next = j, ui.depth = d + 1, ui.pmove = -1;
  u_mbuild(d+1,p->row[j]);
  if (keys) FR(i,p[1].n) if (u_menabled(p[1].row[i])) { ui.pmove=i, u_sc[u_mscroll(d+1)].off=0; break; }
}
static void u_mchoose(int d, int j, int keys) {
  MenuRow a = u_pane[d].row[j];
  if (a.to) u_mopen(d,j,keys);
  else if (ui.pop == 3) ui.pop = 1, ui.pm = a.id, ui.pinit = 1;
  else if (ui.pop==2 && ui.pid==-6) dk_pick(a.id);
  else if (ui.pop==2 && ui.pid==-5) u_selectdoc(a.id);
  else if (ui.pop==2 && ui.pid==-4) u_selecttag(a.id-1,1);
  else if (ui.pop==2 && ui.pid==-3) u_pin(u_cx.focus-UC_N,a.id);
  else if (ui.pop == 2) ui.pres = a.id;
  else if (ui.pop==4 && u_menabled(a)) u_cxrun(a.id);
  else if (u_state(a.id)) ui.cmd = a.id+1, ui.pop = 0;
}
static void u_mkey(int k) {
  int d = ui.depth; MenuPane *p = u_pane+d;
  int n = p->n, x = ui.pmove, rh = DP(ui.big ? 40 : 22);
  if (!n || k == K_ESC) { u_mback(); return; }
  if (k == K_ENTER || (k == K_RIGHT && x >= 0 && (ui.pop == 3 || p->row[x].to))) {
    if (x < 0) x = p->pick;
    if (x >= 0 && x < n) u_mchoose(d,x,1);
    return;
  }
  if (k == K_RIGHT || k == K_LEFT) {
    if (k == K_LEFT && (d || ui.big)) u_mback();
    else if (ui.pop == 1 && ui.pid > 0 && !d) {
      int m = (ui.pm + MN_N + (k == K_LEFT ? -1:1)) % MN_N, pos=0;
      FR(i,m) pos += i ? u_tw(u_menus[i],ui.em)+DP(17) : DP(54);
      ui.pm=m, ui.pid=m+1, ui.pr.x0=pos, ui.pinit=1;
    }
    return;
  }
  int letter = k >= 32 && k < 127, delta = k == K_UP || k == K_PGUP || k == K_END ? -1 : 1;
  if (x < 0 && p->pick >= 0) x = p->pick;
  if (letter) {
    int len = (int)strlen(ui.prefix);
    if (ui.ms > ui.typems || len == LEN(ui.prefix)-1 || (len == 1 && *ui.prefix == k)) len=0;
    ui.prefix[len]=k, ui.prefix[len+1]=0, ui.typems=ui.ms+900;
    if (len && x >= 0) x--;
  } else *ui.prefix=0;
  if (k == K_HOME || k == K_END || x < 0) x = delta > 0 ? -1 : n;
  int view = p->box.y1-p->box.y0-DP(6) - (ui.big && (d || ui.pop==1) ? rh : 0);
  if (k == K_PGUP || k == K_PGDN) x=CL(x + MAX(0,view/rh-2)*delta,delta>0?-1:1,delta>0?n-2:n);
  FR(j,n) {
    x = (x+delta+n)%n;
    if (!u_menabled(p->row[x])) continue;
    if (letter) {
      const char *s=u_mlabel(p->row[x]); int e=0;
      while (ui.prefix[e] && s[e] && ((s[e]|32) == (ui.prefix[e]|32))) e++;
      if (ui.prefix[e]) continue;
    }
    ui.pmove=x; int top=p->row[x].y; float *off=&u_sc[u_mscroll(d)].off;
    *off=CL(*off, top+rh-view, top); break;
  }
}
static void u_popups(void) {
  if (!ui.pop) return;
  if (ui.pinit) ui.depth=ui.pinit=0, ui.pmove=-1, u_mbuild(0,(MenuRow){0});
  if (ui.jump && ui.mode == M_ACT) { int key = ui.jump; ui.jump = 0, u_mkey(key); return; }
  int pop=ui.pop, rh=DP(ui.big?40:22);
  static const u8 icon[]={I_FOLDER,I_CUT,I_CANVAS,I_LAYERS,I_F_HUE,T_PEN,I_SPRITE,I_FILM,T_ZOOM,I_ABOUT};
  int art=u_menuart(),tick=ui.big?20:15,pic=ui.big?30:25,rail=art?tick+pic:tick+4;
  for (int d=ui.big?ui.depth:0;d<=ui.depth;d++) {
    MenuPane *p=u_pane+d; R b=p->box, v=u_in(b,DP(3)), old=ui.clip;
    if (!p->n) { u_mback(); return; }
    ui.id=Z_POP*U_ID+d*65536;
    u_shadow(b), u_wid(b), u_box(b,3,HX(0xfdfefe),HX(0xf4f8fd),HX(0x6483a5));
    if (ui.big && (d || (pop==1 && ui.pr.y1!=ui.pr.y0))) {
      const char *title=d?u_mlabel(p[-1].row[p[-1].next]):u_menus[ui.pm];
      if (u_btn(u_cut(&v,'t',ui.row),I_UNDO,title,0)&W_CLICK) { u_mback(); return; }
    }
    int id=u_mscroll(d), view=v.y1-v.y0;
    u_sc[id].max=MAX(0,p->h-view);
    if(art) {
      R a=v;a.x1=a.x0+DP(rail);
      u_box(a,0,HX(0xf4f8fd),HX(0xe4eef8),0),a.x0=a.x1-ui.lw,u_box(a,0,HX(SOFT),HX(LINE),0);
    }
    float off=u_sc[id].off;
    R q=u_scroll(id,v); int pos=q.y0;
    if (off!=u_sc[id].off && d<ui.depth) p->next=-1,ui.depth=d;
    int start=pop==1 || pop==4 ? 0:MIN(p->n,(int)u_sc[id].off/rh);
    ui.id+=start;
    for (int j=start;j<p->n;j++) {
      MenuRow a=p->row[j]; int top=pos+a.y; if (top>=v.y1) break;
      R r={q.x0,top,q.x1,top+rh}; int f=u_wid(r), st=u_menabled(a);
      if (top+rh<v.y0) continue;
      int hot=ui.pmove<0 && (f&W_HOT), on=d<ui.depth && p->next==j;
      if (a.sep) { int at=top-DP(4); u_box((R){q.x0+DP(rail+1),at,q.x1,at+ui.lw},0,HX(SOFT),HX(SOFT),0); }
      int enter=(f&W_CLICK)||(!ui.big && f&W_UP && ui.act/U_ID!=Z_POP && hypotf(ui.x-ui.px,ui.y-ui.py)>DP(4));
      if (ui.mode==M_ACT && hot && !ui.big && !enter && !on && (a.to || d<ui.depth) && ui.ev!=E_WHEEL) {
        if (ui.hoverid!=ui.id) ui.hoverid=ui.id, ui.menums=ui.ms+(d<ui.depth?225:100);
        else if (ui.ms>=ui.menums) {
          if (a.to) u_mopen(d,j,0);
          else ui.depth=d,p->next=-1;
          ui.menums=0;
        }
      }
      if (st && (hot || on || (d==ui.depth && ui.pmove==j))) u_box(r,3,HX(0xf5fcff),HX(on?0xb1dcfc:0xc5e6fb),HX(0x79b8e4));
      R check=u_cut(&r,'l',art?tick:rail),k=art?u_cut(&r,'l',pic):check;
      if(art)u_cut(&r,'l',6);else u_cut(&r,'l',3);
      if((pop==2&&j==p->pick)||st==2) {
        if(art)u_box(u_mid(k,ui.big?28:22,ui.big?29:20),2,HX(0xe0f3ff),HX(0xc3e1f9),HX(0x8ab9dd));
        u_iconx(u_mid(check,14,14),I_CHECK,HX(0x17558d),0);
      }
      if (a.to || pop==3) {
        u_icon(k,a.to?u_familyicon(a.id):icon[j],0);
        R a=u_cut(&r,'r',18);
        if (on ? p[1].left : u_leftmenu(p,MIN(p->w,DP(172)))) {
          float x=(a.x0+a.x1)*.5f, y=(a.y0+a.y1)*.5f;
          FR(i,2) u_line((V){x-DP(2),y},(V){x+DP(2),y+DP(i?4:-4)},1.5f*ui.k,HX(DIM),0,0,0);
        } else u_iconx(a,I_RIGHT,HX(DIM),0);
      } else if(pop==2) {
        if(art)u_itemart(k,a.id);
        if(ui.pl==u_fnames && (f&W_HOT) && ui.mode==M_HASH)u_tip(f,fg_tip(a.id));
      } else {
        u_icon(k,u_cxicon(a.id),!st);
        r.x1-=DP(6); const char *key=u_cxkey(a.id);
        if((f&W_HOT) && ui.mode==M_HASH) {
          int k=fg_kind(a.id);
          if(k>=0)u_tip(f,st?fg_tip(k):"Choose an unlocked raster layer");
          if(a.id==UC_LIQUIFY)u_tip(f,"Push, twist or freeze parts of the active layer");
          if(a.id==UC_PLANE)u_tip(f,"Paint, clone or paste along perspective planes");
          if(a.id==UC_GRIDWARP)u_tip(f,"Drag grid points to reshape the layer");
          if(a.id==UC_VISIBLE)u_tip(f,"Stamp this frame on a new layer, keeping all source layers");
          if(a.id==UC_LENS)u_tip(f,"Draw guides to straighten curved lines or correct the lens manually");
          if(a.id==UC_SEAMS)u_tip(f,"Scale artwork within the canvas. Protect or remove the selected area");
          if(a.id==UC_GALLERY)u_tip(f,"Search filters and pin favourites. Right-click a preview for options");
          if(a.id==UC_ADJUST)u_tip(f,"Edit an ordered stack of adjustments for every frame");
          if(a.id==UC_PMSET)u_tip(f,"Use selected paths as an editable mask");
          if(a.id==UC_ONCURVE)u_tip(f,"Type along a copy of the first contour");
          if(a.id==UC_EFFECTS)u_tip(f,"Edit shadows, glows, bevels, edges and overlays");
        }
        if (a.id==UC_OFFLINE) u_tip(f,"Install Paint or save an offline copy without your artwork");
        if (a.id==UC_PLACE) u_tip(f,"Insert the layers of another project in an editable group");
        if (a.id==UC_IMPORT) u_tip(f,"Place each image on a layer, or load brushes, palettes and fonts");
        if (*key && r.x1-r.x0>u_tw(key,ui.em)+u_tw(u_mlabel(a),ui.em)+DP(4)) u_text(u_cut(&r,'r',u_tw(key,ui.em)/ui.k+2),key,2,st?DIM:PALE);
      }
      u_text(r,u_mlabel(a),0,st?TXT:PALE);
      if(pop==1 && !a.to && (f&W_RIGHT)) {
        u_scissor(old),U_MENU(a.id,a.id,CX_BIND,CX_DEFAULT,UC_KEYS);
        return;
      }
      if (enter && st) { u_scissor(old), u_mchoose(d,j,0); return; }
    }
    ui.id=Z_POP*U_ID+d*65536+60000, q.y0=pos+p->h, u_scrolled(id,v,q,old);
  }
}
static void u_note(const char *s,int tip) {
  int w=0,n=0,pad=DP(tip?7:12),edge=DP(5),line=DP(ui.big?20:17);
  int limit=MIN(ui.w-2*(pad+edge),DP(tip?338:426)); char row[4][128];
  if (limit<1 || !*s) return;
  while (*s && n<4) {
    const char *start=s,*space=0;int d=0;
    while (*s) {
      const char *at=s;
      d+=u_next(&s,ui.em)->adv;
      if (d>limit && at>start && n<3) { s=space?space:at; break; }
      if (*at==' ' && at>start) space=at;
    }
    int len=MIN((int)(s-start),127); memcpy(row[n],start,len),row[n][len]=0;
    int width=u_tw(row[n++],ui.em); w=MAX(w,width);
    while (*s==' ') s++;
  }
  w=MIN(limit,w)+2*pad;
  int h=n*line+DP(tip?6:ui.big?16:11),x=(ui.cv.x0+ui.cv.x1-w)/2,y=ui.cv.y1-h-DP(20);
  if (tip) {
    x=(int)ui.x+DP(6),y=(int)ui.y+DP(20);
    if (y+h>ui.h-edge) y=(int)ui.y-h-DP(8);
  } else if (ui.dlg) {
    R r=ui.modal;
    x=(r.x0+r.x1-w)/2;
    y=r.y0>=h+3*edge?r.y0-h-2*edge:r.y1+h+3*edge<=ui.h?r.y1+2*edge:edge;
    if (y==edge && r.x1+w+3*edge<=ui.w) x=r.x1+2*edge,y=r.y0;
    else if (y==edge && r.x0>=w+3*edge) x=r.x0-w-2*edge,y=r.y0;
  }
  x=CL(x,edge,ui.w-w-edge),y=CL(y,edge,ui.h-h-edge);
  R b={x,y,x+w,y+h};
  if (tip) u_box((R){x+DP(1),y+DP(2),x+w+DP(2),y+h+DP(2)},2,0x28302010,0x28302010,0);
  else u_shadow(b);
  u_box(b,tip?2:4,~0u,HX(0xe5eef8),HX(0x7286a1));
  b.x0+=pad,b.x1-=pad,b.y0+=(h-n*line)/2;
  FR(i,n) { b.y1=b.y0+line,u_text(b,row[i],!tip,TXT),b.y0+=line; }
}
static void u_tips(void) {
  if (ui.mode<M_HASH || u_win.paint>0) return;
  if (ui.ms<ui.toastms) u_note(ui.msg,0);
  if (ui.show && !ui.big && !ui.o.notips && !ui.act && (!ui.pop || ui.hot/U_ID==Z_POP)) u_note(ui.tip,1);
}
static void toast(const char *s) { u_copy(ui.msg,sizeof ui.msg,s), ui.toastms = ui.ms + 2600, ui.wake = 1; }

static void u_ground(R r) {
  u_wid(r);
  if (!u_show(r,0x36954a82u)) return;
  u_fill(r,0,HX(0xfaffff),HX(0xb9d5ed)), r=u_in(r,ui.lw);
  u_fill(r,0,HX(0xeaf5ff),HX(0xd4e6f6));
  R a=r; a.y1=MIN(a.y1,a.y0+DP(64)); u_fill(a,0,0x62ffffff,0x00ffffff);
}
static void u_maskview(R r,M k,const u8 *mask,int stride,R b,int step,int mods,int view) {
  int sub=mods&MOD_ALT,add=mods&MOD_SHIFT;
  u32 ink=scale8(HX(sub?(add?0x744ad4:0xe44527):0x1385fa),74);
  r=isect(r,ui.s.clip);
  for(int y=r.y0;y<r.y1;y++) {
    u32 *d=ui.s.p+y*ui.w;
    for(int x=r.x0;x<r.x1;x++) {
      V p=app(k,(V){x+.5f,y+.5f});
      if(!u_has(b,p.x,p.y))continue;
      int a=mask?mask[((int)p.y-b.y0)/step*stride+((int)p.x-b.x0)/step]:255;
      if(sub) {
        int old=D.sel?D.sel[(int)p.y*D.w+(int)p.x]:0;
        a=add?MIN(a,old):MAX(0,old+a-255);
      }
      if(view) {
        int light=view==2 || (view==4 && ((x/DP(8))^(y/DP(8)))&1);
        u32 bg=light?~0u:view==4?HX(0xc5ced9):HX(0);
        d[x]=view==1?HX(0)+(u32)a*0x010101u:mix(bg,d[x],a);
      } else if(a)d[x]=over(d[x],a==255?ink:scale8(ink,a));
    }
  }
}
static R u_draft(void) {
  int n,step=1;
  const V *v;
  R shape=isect(r_contour(&v,&n,1),CANVAS);
  if(n<3 || empty(shape))return shape;
  M m=u_vm(),k=inv(m);
  float f=A.feather*.6f;
  int pad=r_pad(f),flat=v==r_ring && n==4 && !pad;
  R visible=isect(isect(RR(shape,pad),CANVAS),r_bbox(k,ui.cv));
  if(empty(visible))return shape;
  R b=isect(isect(RR(visible,pad),CANVAS),RR(shape,pad)),r=r_bbox(m,visible);
  while(!flat && step*ui.z<.7f && u_area(b)/step/step>1048576)step*=2;
  R q={b.x0/step,b.y0/step,(b.x1+step-1)/step,(b.y1+step-1)/step};
  b.x0=q.x0*step,b.y0=q.y0*step;
  u32 stamp=UH(u_hash(v,n*sizeof(V)),u_hash(&q,sizeof q),step,A.hardedge,u_hash(&f,sizeof f));
  if(!u_show(r,UH(stamp,u_hash(&m,sizeof m),r_op.mods,D.sel?SELH(D.sel)[1]:0)))return shape;
  int stride=q.x1-q.x0,size=u_area(q);
  if(!flat && (!r_op.draft || stamp!=r_op.stamp)) {
    if(r_op.cap<size) {
      int cap=size+size/4;
      u8 *p=realloc(r_op.draft,cap);
      if(!p)return shape;
      r_op.draft=p,r_op.cap=cap;
    }
    if(f>0 && step==1)memset(r_op.draft,0,size);
    if(!r_patch(r_op.draft,stride,q,shape,v,n,step,f))return shape;
    r_op.stamp=stamp;
  }
  u_maskview(r,k,flat?0:r_op.draft,stride,b,step,r_op.mods,0);
  return shape;
}
static void u_overlay(void) {
  if (ui.mode < M_HASH || (ui.mode == M_DRAW && empty(isect(ui.cv, ui.s.clip)))) return;
  int h = ui.hot == U_CANVAS || ui.grab > IN_UI, t = u_choice(A.tool), on = !ui.space && ui.grab != IN_PAN && h; R old = u_scissor(ui.cv);
  if(ui.dlg==DLG_REFINE) {
    u8 *p=ui.dv[0]?u_refmask():D.sel;
    M m=u_vm();
    R r=r_bbox(m,CANVAS);
    if(p && u_show(r,UH(SELH(p)[1],u_ref.view,u_hash(&m,sizeof m))))
      u_maskview(r,inv(m),p,D.w,CANVAS,1,0,u_ref.view);
    return (void)u_scissor(old);
  }
  R shape=r_op.k==O_SEL?u_draft():(R){0};
  ras_overlay(), vec_overlay();
  if (ui.dlg==DLG_SLICE) u_sliceguides(u_vm(),0);
  if (on && tool_cursor(t)) {}
  else if (on && u_stroketool(t)) {
    const Brush *b = tool_brush(t); float r = b->size * (1 + 4 * b->tsize * A.tilt) * ui.z / 2, q = b->round > 0 ? r * b->round : r, w = (ui.flip ? -1 : 1) * (b->angle + (b->follow == 2 ? pen_angle(A.lean) : b->follow == 3 ? pen_angle(A.twist) : 0)) + ui.rot / 6.2831853f; V c = {ui.x, ui.y}; int big = r > 6 * ui.k; ui.cur = big ? CUR_NONE : CUR_CROSS;
    if (b->pixel && ui.z >= 4 && b->size <= 64) {
      float d = MAX(1, roundf(b->size)), h = d / 2; V o = r_cell(u_doc(c.x, c.y), h); int x0 = (int)(o.x - h), y0 = (int)(o.y - h);
      #define CELL(x, y) ((x) >= 0 && (y) >= 0 && (x) < d && (y) < d && hypotf((x) + .5f - h, (y) + .5f - h) <= h)
      for (int y = 0; y <= d; y++) for (int x = 0; x <= d; x++) { V p = {x0 + x, y0 + y}; if (CELL(x, y) != CELL(x, y - 1)) ov_line(p, (V){p.x + 1, p.y}, 0); if (CELL(x, y) != CELL(x - 1, y)) ov_line(p, (V){p.x, p.y + 1}, 0); }
    } else if (r > 2) u_oval(c, r + ui.lw, q + ui.lw, w, ui.lw, 0x70ffffff, 0), u_oval(c, r, q, w, ui.lw, 0xb0302418, 0);
    if (big) u_box((R){(int)c.x, (int)c.y, (int)c.x + ui.lw, (int)c.y + ui.lw}, 0, 0xb0302418, 0xb0302418, 0);
  } else if (h) ui.cur = ui.grab == IN_PAN || ui.space || t == T_HAND ? CUR_HAND : t == T_ARROW || t == T_SUBSEL || t == T_WIDTH ? CUR_ARROW : t == T_TEXT ? CUR_TEXT : t == T_MOVE ? CUR_MOVE : CUR_CROSS;
  if (on && ((!empty(shape) && (!ui.big || ui.grab)) || ui.grab==IN_SIZE || (!ui.grab && ui.sizems>ui.ms))) {
    const char *label;
    if(!empty(shape))label=u_f("%d \303\227 %d px",shape.x1-shape.x0,shape.y1-shape.y0);
    else { float px=*u_size();label=u_f(px==roundf(px)?"%.0f px":"%.1f px",px); }
    int w=u_tw(label,ui.em)+DP(16),h=DP(22),x=ui.x+DP(19),off=DP(ui.big?46:14),y=ui.y-h-off;
    if (x+w>ui.cv.x1) x=ui.x-w-DP(19);
    if (y<ui.cv.y0) y=ui.y+off;
    x=CL(x,ui.cv.x0,ui.cv.x1-w),y=CL(y,ui.cv.y0,ui.cv.y1-h);
    R badge={x,y,x+w,y+h};
    u_box(badge,3,0xf8ffffff,0xf8ffe8d6,HX(0x476b91)),u_text(badge,label,1,TXT);
  }
  u_scissor(old);
}
static float u_axis(V p, int i) { return i ? p.y : p.x; }
static void u_ruler(R r, M m, int side) {
  M v = inv(m); int axis = side ^ (fabsf(m.a) < fabsf(m.b));
  float d = side ? (axis ? v.d : v.c) : (axis ? v.b : v.a);
  float z = u_axis(app(v, (V){side ? ui.cv.x0 : 0, side ? 0 : ui.cv.y0}), axis);
  int f = u_tip(u_wid(r), "Drag onto the canvas to add a guide. Drag it off to remove it");
  if (f & W_DOWN) {
    ui.own = 1, ui.ga = 1 - axis, ui.gi = -1;
    FR(i, ui.ng[axis]) if (fabsf((ui.guides[axis][i] - z) / d - (side ? ui.y : ui.x)) < DP(7)) ui.ga = axis, ui.gi = i;
    ui.go = ui.gi < 0 ? -1 : ui.guides[ui.ga][ui.gi];
    if (ui.gi < 0 && ui.ng[ui.ga] < LEN(ui.guides[0])) ui.gi = ui.ng[ui.ga]++;
  }
  if (ui.gi >= 0 && (f & (W_DRAG | W_DOWN) || (ui.mode == M_ACT && ui.id == ui.act && ui.ev == E_UP))) {
    int a = ui.ga, n = (int)roundf(u_axis(u_doc(ui.x, ui.y), a)), end = a ? D.h : D.w;
    if (ui.ev == E_UP) {
      if (n < 0 || n > end || !u_has(ui.cv, ui.x, ui.y)) ui.guides[a][ui.gi] = ui.guides[a][--ui.ng[a]];
      else ui.guides[a][ui.gi] = n;
      ui.gi = -1;
    } else ui.guides[a][ui.gi] = CL(n, 0, end);
  }
  if (f & (W_HOT | W_HELD)) ui.cur = side ? CUR_WE : CUR_NS;
  R old = u_scissor(isect(ui.clip, r));
  if (u_show(r, u_hash(&m, sizeof m))) {
    u_fill(r, 0, HX(0xe5eef8), HX(0xf5f8fc));
    float major = 1, want = fabsf(d) * DP(side ? 38 : 54);
    while (major < want) major *= 10;
    if (major >= want * 5) major /= 5; else if (major >= want * 2) major /= 2;
    major = MAX(major, 1); int split = major < 5 ? (int)major : 5;
    float step = major / split, a = z + d * (side ? r.y0 : r.x0), b = z + d * (side ? r.y1 : r.x1);
    for (int i = (int)floorf(MIN(a,b) / step); i <= (int)ceilf(MAX(a,b) / step); i++) {
      int p = (int)roundf((i * step - z) / d), big = !(i % split), len = DP(big ? 7 : 3);
      R tick = side ? (R){r.x1 - len, p, r.x1, p + ui.lw} : (R){p, r.y1 - len, p + ui.lw, r.y1};
      u_fill(tick, 0, HX(0x7190ae), HX(0x7190ae));
      if (big) {
        R text = side ? (R){r.x0, p - DP(8), r.x1 - DP(6), p + DP(8)} : (R){p + DP(3), r.y0, p + DP(48), r.y1 - DP(1)};
        u_textx(text, u_f("%d", (int)(i * step)), side ? 2 : 0, HX(DIM), ui.em * .82f);
      }
    }
  }
  FR(i, ui.ng[axis]) {
    int p = (int)roundf((ui.guides[axis][i] - z) / d), a = DP(3);
    R mark = side ? (R){r.x1 - 3*a, p - a, r.x1, p + a} : (R){p - a, r.y1 - 3*a, p + a, r.y1};
    u_box(mark, 1, HX(0x5bdffc), HX(0x139cd8), HX(0x1a73b3));
  }
  u_scissor(old);
}
static void u_canvas(R r) {
  R axis[2], origin;
  if (ui.o.ruler) axis[1] = u_cut(&r, 'l', ui.big ? 44 : 36), axis[0] = u_cut(&r, 't', ui.big ? 26 : 18), origin = u_cut(axis + 1, 't', ui.big ? 26 : 18);
  ui.cv = r; if (!ui.big && !(ui.o.hide & HIDE_ALL)) ui.cv.x1 -= DP(11), ui.cv.y1 -= DP(11); if (ui.fit) ui.z = u_fitz(), ui.c = (V){D.w * .5f, D.h * .5f}, ui.rot = 0; u_wid(ui.cv); M m = u_vm();
  if (u_show(ui.cv, u_hash(&m, sizeof m) ^ UH(ui.o.grid, ui.o.mat, PIXMODE, A.wrap, ui.o.bounds, ui.o.tile, ui.o.tw, ui.o.th, ui.o.tx, ui.o.ty, ui.o.tc, ui.o.ta))) {
    u_blit(ui.cv, m, 0); if (ui.o.tile || A.wrap) u_tilegrid(m);
  }
  if (ui.o.ruler) {
    u_box(origin, 0, HX(0xe8f2fb), HX(0xd6e4f1), HX(LINE)), u_textx(origin, "px", 1, HX(DIM), ui.em * .82f);
    FR(i, 2) u_ruler(axis[i], m, i);
    R old = u_scissor(ui.cv);
    FR(a, 2) FR(i, ui.ng[a]) {
      float p = ui.guides[a][i]; V x = a ? (V){0, p} : (V){p, 0}, y = a ? (V){D.w, p} : (V){p, D.h};
      u_line(app(m, x), app(m, y), ui.lw, 0xdaf8b300, 0, 0, 0);
    }
    u_scissor(old);
  }
  if(u_surface(ui.dlg))return U_SURF.overlay();
  u_overlay(),uf_marker(); if (ui.big || ui.o.hide & HIDE_ALL) return;
  V s = {(ui.cv.x1 - ui.cv.x0) / ui.z, (ui.cv.y1 - ui.cv.y0) / ui.z}; u_box((R){ui.cv.x1, ui.cv.y1, r.x1, r.y1}, 0, HX(0xe9f0f7), HX(0xe9f0f7), 0);
  int id = ui.id;
  float y = u_bar((R){ui.cv.x1, r.y0, r.x1, ui.cv.y1}, 1, ui.c.y / D.h, s.y / (s.y + D.h)), x = u_bar((R){r.x0, ui.cv.y1, ui.cv.x1, r.y1}, 0, ui.c.x / D.w, s.x / (s.x + D.w));
  if (ui.mode == M_ACT && ui.act > id && ui.act <= ui.id) ui.c = (V){x * D.w, y * D.h}, ui.fit = 0;
}
static void u_glass(R r, int deep) {
  if (!u_show(r,0x36cb9657u+deep)) return;
  u_fill(r,0,HX(deep==1?0xb6e9ff:0xffffff),HX(deep==1?0x00418e:deep?0x759bbe:0x9ebedb));
  r.y0+=ui.lw,r.y1-=ui.lw;
  if(deep==1)u_coat(r,0x63b8f5,0x2483d4,0x0757ab,0x2284d7);
  else if(deep==2)u_lustre(r,0xf9fcff,0xe9f3fc,0xd0e4f7);
  else u_coat(r,0xf5fbff,0xe3f3ff,0xcfe7fb,0xe6f4ff);
}
static void u_tabtitle(R r,const char *name,int on) {
  if (ui.mode<M_HASH) return;
  int room=r.x1-r.x0;
  if (room>DP(38) && u_tw(name,ui.em)>room) {
    int n=(int)strlen(name),at=n,budget=room-u_glyph(127,ui.em)->adv,left=budget*3/5;
    const char *p=name;
    while (*p) {
      const char *a=p;
      int adv=u_next(&p,ui.em)->adv;
      if (adv>left) {p=a;break;}
      left-=adv,budget-=adv;
    }
    while (at>p-name) {
      int next=utf_step(name,at,-1);const char *a=name+next;
      int adv=u_next(&a,ui.em)->adv;
      if (adv>budget || next>=at) break;
      at=next,budget-=adv;
    }
    name=u_f("%.*s\177%s",(int)(p-name),name,name+at);
  }
  u_text(r,name,0,on?0x113d65:0x2b4d6d);
}
static void u_tabmenu(int i) {
  u_selectdoc(i);
  U_MENU(UC_SWDOC,UC_SAVE,UC_SAVEAS,UC_EXPORT,UC_DUPDOC,UC_CLOSE,UC_REOPEN,UC_NEW,UC_OPEN,UC_SWDOC);
}
static int u_visible(R r) { return !empty(r) && (ui.mode!=M_DRAW || !empty(isect(ui.dr,u_in(r,-2*ui.lw)))); }
static void u_drawingarea(R r) {
  static int first,focus=-1,drag=-1,target;
  int n=tab_count(),cur=tab_index(),mobile=ui.big && r.x1-r.x0<DP(620);
  R b={0};
  if (n>1 && !(ui.o.hide&HIDE_ALL)) b=u_cut(&r,'t',ui.big?38:26);
  u_sec(Z_CANVAS); if (u_visible(r) || ui.mode!=M_DRAW) u_canvas(r);
  if (!u_visible(b) || ui.quick) return;
  u_sec(Z_DOCS),u_glass(b,0);
  int h=u_wid(b);
  if (h&W_DBL) ui.cmd=UC_NEW+1;
  if (h&W_RIGHT) u_tabmenu(cur);
  b.x0+=DP(3),b.x1-=DP(3),b.y0+=DP(2);
  int a=ui.big?40:26;
  if (!mobile) {
    R q=u_cut(&b,'r',a);
    if (u_tip(u_btn(q,I_DOWN,0,FLAT),u_f("Switch document   %d open",n))&W_CLICK) u_tabpick(q);
  }
  int room=b.x1-b.x0-DP(a),count=mobile?1:CL(room/DP(ui.big?158:117),1,n);
  int w=MAX(1,MIN(DP(mobile?620:ui.big?224:186),room/count));
  first=CL(first,0,n-count);
  if (cur!=focus || mobile || cur<first || cur>=first+count) first=CL(first,MAX(0,cur-count+1),MIN(cur,n-count));
  focus=cur;
  if (ui.mode==M_ACT && ui.ev==E_WHEEL && ui.hot/U_ID==Z_DOCS && n>count) {
    static float rem;
    rem+=ui.wdx+ui.wdy;
    int step=(int)(rem/DP(54));rem-=step*DP(54);
    if (step) u_selectdoc(CL(cur+step,0,n-1));
  }
  int pos=-1,from=-1,to=-1,close=-1,pick=-1;
  FR(j,count) {
    int i=first+j,on=cur==i;
    R q={b.x0+j*w,b.y0,b.x0+(j+1)*w-ui.lw,b.y1},x=q;
    x=u_cut(&x,'r',ui.big?38:23);
    int f=u_wid(q),id=ui.id,g=u_wid(x),dirty=tab_dirty(i);
    const char *name=tab_name(i);
    u_tip(f,u_f("%s%s    %s",name,dirty?" *":"",mobile?"Choose a document":"Drag to reorder, right-click for options"));
    u_tip(g,u_f("Close %s    %s",name,u_chord(UC_CLOSE)));
    if (f&W_DOWN) drag=-1;
    if ((f|g)&W_RIGHT) u_tabmenu(i);
    if (g&W_CLICK || (f&W_CLICK && ui.btn==1)) close=i;
    if (!mobile && (f&W_DRAG) && (drag==i || fabsf(ui.x-ui.px)>DP(4))) {
      ui.own=1,drag=i,target=CL(first+(int)floorf((ui.x-b.x0)/w),0,n-1);
    }
    if (drag==i && ui.act==id) {
      if (ui.mode==M_ACT && ui.ev==E_UP) from=i,to=target,drag=-1;
      else if (target!=i) pos=b.x0+CL(target-first+(target>i),0,count)*w;
    } else if (f&W_CLICK && ui.btn!=1) {
      if (mobile) u_tabpick(q); else pick=i;
    }
    if (!on) q.y0+=DP(2);
    R old=u_scissor(isect(ui.clip,q)),s=q;s.y1+=DP(3);
    u_skin(s,on?5:(f|g)&W_HOT?1:6);
    if (on) u_box((R){q.x0+DP(3),q.y0,q.x1-DP(3),q.y0+DP(2)},1,HX(0x238bd4),HX(0x81d2ff),0);
    u_scissor(old);
    x=u_cut(&q,'r',ui.big?38:23);
    R k=u_mid(x,ui.big?28:18,ui.big?25:17);
    if (g&W_HOT) u_skin(k,g&W_HELD?8:7);
    u_iconx(k,I_CLOSE,g&W_HOT?~0u:HX(on?0x23496b:0x496986),0);
    q.x0+=DP(8);
    if (mobile) {
      u_iconx(u_cut(&q,'r',25),I_DOWN,HX(DIM),0);
      u_text(u_cut(&q,'l',53),u_f("%d / %d",i+1,n),0,DIM);
    } else if (q.x1-q.x0>DP(96)) u_icon(u_cut(&q,'l',23),I_PROPS,0);
    if (dirty) u_text(u_cut(&q,'r',13),"*",1,0x864200);
    u_tabtitle(q,name,on);
  }
  if (pos>=0) u_box((R){pos-ui.lw,b.y0,pos+ui.lw,b.y1},0,HX(ACC),HX(ACC),0);
  b.x0+=count*w;
  if (u_tip(u_btn(u_cut(&b,'l',a),I_PLUS,0,FLAT),u_f("New document   %s",u_chord(UC_NEW)))&W_CLICK) ui.cmd=UC_NEW+1;
  if (pick>=0) u_selectdoc(pick);
  if (close>=0) u_closedoc(close);
  if (from>=0 && from!=to) tab_move(from,to);
}
static void u_menubar(R r) {
  u_wid(r), u_glass(r, 0);
  FR(i, MN_N) {
    R b = u_cut(&r, 'l', i ? u_tw(u_menus[i], ui.em) / ui.k + 17 : 54); int f = u_wid(b), open = ui.pop == 1 && ui.pid == i + 1;
    if (f & W_DOWN || (ui.pop == 1 && ui.pid > 0 && !ui.jump && !open && ui.hot == ui.id && ui.mode == M_ACT)) {
      if (open) ui.pop = 0; else ui.pop = 1, ui.pm = i, ui.pid = i + 1, ui.pr = b, ui.pinit = 1;
    }
    if (!i) {
      u_glass(b, 1); if (open || f & W_HOT) u_box(b, 0, 0x26ffffff, 0x22ffffff, 0);
      u_cut(&b, 'r', 4), u_iconx(u_cut(&b, 'r', 12), I_DOWN, ~0u, 0), b.x0 += DP(4), u_text(b, u_menus[i], 1, 0xffffff);
    } else {
      b.y0 += DP(1), b.y1 -= DP(2);
      if (open || f & W_HOT) u_box(b, 2, HX(open ? 0xd8eaf8 : 0xf4fafe), HX(open ? 0xbcd9f0 : 0xdceefa), HX(open ? 0x7ba9cf : 0xa9cbe6));
      u_text(b, u_menus[i], 1, TXT);
    }
  }
  r.x1 -= DP(9);
  if(r.x1-r.x0>DP(216)) {
    R brand=r;brand.x0=r.x1-u_tw("Paint",ui.em);
    u_text(brand,"Paint",2,0x205489);
    r.x1=brand.x0-DP(10);
    R edge={r.x1-ui.lw,r.y0+DP(5),r.x1,r.y1-DP(5)};
    u_box(edge,0,HX(0xb0cde7),HX(0x8aabc9),0);
    r.x1=edge.x0;
  }
  r.x0 += DP(8), r.x1 -= DP(10), u_text(r, u_f("%s%s%s",tab_name(tab_index()),doc_modified()?" *":"",D.cur?u_f("   >   %s",CS.name):""), 2, DIM);
}
static int u_live(R r) {
  if(r_polygon()) {
    int w=MIN(ui.big?98:86,(int)((r.x1-r.x0)/(ui.k*3)));
    if(u_tip(u_btn(u_cut(&r,'l',w),I_CHECK,"Done",r_npt<3?OFF:ON),"Close polygon   Enter")&W_CLICK)ras_commit();
    if(u_tip(u_btn(u_cut(&r,'l',w),I_UNDO,"Undo",0),"Remove point   Backspace")&W_CLICK)r_polyback();
    if(u_tip(u_btn(u_cut(&r,'l',w),I_CLOSE,"Cancel",0),"Cancel polygon   Esc")&W_CLICK)ras_cancel();
    return 1;
  }
  int xf = r_op.k == O_XF;
  if (!xf && !F.live) return 0;
  u_cut(&r, 'l', 5);
  if (u_btn(u_cut(&r, 'l', ui.big ? 90 : 76), I_CHECK, xf ? "Apply" : "Done", ON) & W_CLICK) { if (xf) ras_commit(); else f_finish(); }
  if (!xf && F.live==T_TEXT) {
    static const int icons[]={T_RECTSEL,I_CUT,I_DUP,I_PASTE};
    static const char *const label[]={"Select all","Cut","Copy","Paste"};
    float w=MIN(ui.big?46:28,((r.x1-r.x0)/ui.k-8)*.25f);
    if (w>=(ui.big?35:21)) {
      u_cut(&r,'l',8);
      FR(i,4) {
        int k="axcv"[i];
        int f=u_btn(u_cut(&r,'l',w),icons[i],0,FLAT|((i==1||i==2)&&F.caret==F.anchor?OFF:0));
        if(u_tip(f,u_f("%s   %s",label[i],u_keyname(k,MOD_CTRL)))&W_CLICK) vec_key(k,MOD_CTRL);
      }
    }
  }
  if (xf) { u_cut(&r, 'l', 4); if (u_btn(u_cut(&r, 'l', ui.big ? 88 : 76), I_CLOSE, "Cancel", 0) & W_CLICK) ras_cancel(); }
  return 1;
}
#include "ribbon.h"
static void u_status(R r) {
  V p = u_doc(ui.x, ui.y); int in = ui.hot == U_CANVAS; u_ground(r), u_box((R){r.x0, r.y0, r.x1, r.y0 + ui.lw}, 0, HX(LINE), HX(LINE), 0), r.x0 += DP(6), r.x1 -= DP(6);
  R q=u_cut(&r,'r',104);
  if (u_tip(u_wid(q),"Canvas dimensions. Click to resize")&(W_CLICK|W_RIGHT)) ui.cmd=UC_RESIZE+1;
  u_text(q,u_f("%d x %d px",D.w,D.h),2,TXT);
  if (r.x1-r.x0>DP(440)) {
    int x=(int)floorf(p.x), y=(int)floorf(p.y);
    if (A.wrap&1) x=(x%D.w+D.w)%D.w;
    if (A.wrap&2) y=(y%D.h+D.h)%D.h;
    u_text(u_cut(&r,'r',98),in ? u_f("%d, %d",x,y):"",2,DIM);
  }
  int hot=u_overtool>=0, t=hot ? u_overtool:u_choice(A.tool), mask=!hot && u_masking(t);
  const Brush *brush=t<=T_ERASER ? tool_brush(t):0;
  const char *key=u_toolkey(t), *name=mask ? "Layer mask" : !hot && brush && *brush->name ? brush->name:u_tools[t].name;
  const Tip *tip=brush && brush->tip ? tip_get(brush->tip):0;
  q=u_cut(&r,'l',MIN(180,u_tw(name,ui.em)/ui.k)+(*key&&!mask ? u_tw(key,ui.em)/ui.k+26 : 8));
  int f=u_tip(u_wid(q),mask ? "Click to finish editing this mask":"Tool settings and shortcut");
  if (f&(W_CLICK|W_RIGHT)) { if (mask) ui.cmd=UC_MEDIT+1; else u_actionmenu(UC_N+t); }
  if (*key&&!mask) {
    R k=u_cut(&q,'r',u_tw(key,ui.em)/ui.k+18); k.y0+=DP(2),k.y1-=DP(2);
    u_box(k,2,HX(0xffffff),HX(0xd5e5f5),HX(0x93afc7)),u_textx(k,key,1,HX(0x1d527d),ui.em*.92f);
  }
  u_text(q,name,0,hot || f || mask ? ACC:TXT), r.x0+=DP(9);
  u_text(r,mask ? "Erase to hide, paint to reveal. Click the mask to finish." : tip && tip->c ? "Click to stamp. Drag to make a trail. Right-click the tool to reset." : u_hint(t),0,DIM);
}
static void u_navlayers(R r) {
  R v = r, old = ui.clip; u_scissor(r);
  if (!(ui.o.hide & HIDE_NAV) && dk_find(DK_NAV)<0 && v.y1-v.y0>DP(595)) u_nav(&v),dk_handle(u_cut(&v,'t',15),DK_NAV);
  u_layers(&v, (r.y1 - v.y0) / ui.k), u_scissor(old);
}
static void u_basics(R *r) {
  int vec=!!u_vectorgrid(), t=u_iconchoice(), found=0;
  if (ui.o.basic&1) {
    u_toolgrid(r),u_cut(r,'t',7);
    if (u_btn(u_cut(r,'t',22),I_DOWN,"Fewer tools",FLAT)&W_CLICK) ui.o.basic^=1;
  } else {
    float row=ui.o.density==1 ? 26 : ui.o.density==2 ? 36:31;
    R q=u_cut(r,'t',row*2+6);
    u_box(q,3,~0u,HX(0xe5f1ff),HX(LINE)),q=u_in(q,DP(3));
    R line=u_cut(&q,'t',row);
    FR(i,13) {
      int k=ui.o.slots[vec][i];
      if (k==t) found=1;
      if (u_toolbutton(u_col(i<7 ? line:q,i%7,7,0),k,0)) u_tool(k);
    }
    R b=u_col(q,6,7,0);
    int f=u_tip(u_btn(b,found?I_MENU:t,0,found?FLAT:ON),"Show every tool. Right-click a tool to assign its slot");
    if (f&W_CLICK) ui.o.basic|=1;
    if (f&W_RIGHT) u_actionmenu(UC_N+t);
    if (!found) u_iconx((R){b.x1-DP(10),b.y1-DP(10),b.x1,b.y1},I_DOWN,HX(0x185580),0);
  }
  u_cut(r,'t',6);
}
static void u_simple(R r) {
  u_basics(&r);
  dk_handle((R){r.x0,r.y0-DP(6),r.x1,r.y0},dk_link(DK_COLOR)?DK_COLOR:DK_OPTIONS);
  R old=ui.clip, s=u_scroll(33,r);
  if(dk_link(DK_COLOR)) {
    u_color(&s,1),u_cut(&s,'t',6);
  }
  if(dk_link(DK_OPTIONS)) {
  if(dk_link(DK_COLOR))dk_handle((R){s.x0,s.y0-DP(6),s.x1,s.y0},DK_OPTIONS);
  int tool=u_choice(A.tool),stroke=tool<=T_ERASER;
  Brush *b=tool_brush(tool);
  if (stroke && !b->pixel) {
    R h=u_cut(&s,'t',24);
    if (u_tip(u_btn(u_cut(&h,'r',27),I_SLIDERS,0,FLAT|(ui.o.basic&4?ON:0)),"Advanced brush settings")&W_CLICK) ui.o.basic^=4;
    if (ui.o.basic&4) u_text(h,"Brush settings",0,ACC);
    else {
      int f=u_tip(u_btn(h,tool,*b->name ? b->name:u_tools[tool].name,0),"Browse all brushes");
      if (f&W_CLICK) u_fly(LB_BRUSH);
      if (f&W_RIGHT) u_actionmenu(UC_N+tool);
      u_cut(&s,'t',3); R a=u_cut(&s,'t',38);u_sunk(a,1),lib_preview(u_in(a,ui.lw),b,A.col[0]);
      u_cut(&s,'t',4);
      float d=b->dens*100;
      u_bsize(u_cut(&s,'t',23),b,0);
      if (u_slide(u_cut(&s,'t',23),"Density",&d,0,100,"%.0f%%",1)) b->dens=.01f*d;
      int tips=ui.h>=DP(630) && ui.o.density!=1;
      R row=u_cut(&s,'t',tips?42:27); static const int sizes[]={1,2,4,8,16,32,64,128};
      FR(i,LEN(sizes)) {
        int px=sizes[i]; R q=u_col(row,i,LEN(sizes),1);
        if (u_tip(u_btn(q,-1,tips?0:u_f("%d",px),b->size==px ? ON:0),u_f("%d px",px))&W_CLICK) b->size=px;
        if (tips) {
          R label=u_cut(&q,'b',17);
          lib_tip_preview(u_in(q,2*ui.lw),b,HX(0x253d57),px);
          u_textx(label,u_f("%d",px),1,HX(TXT),ui.em*.88f);
        }
      }
    }
  }
  if (!stroke || b->pixel || ui.o.basic&4) u_settings(&s);
  }
  int spare=(r.y1-s.y0-(int)u_sc[33].off)/ui.k;
  if (!VEC && spare>=122 && !(ui.o.basic&8)) {
    u_cut(&s,'t',9);
    R q=u_cut(&s,'t',24);
    if (u_tip(u_btn(u_cut(&q,'r',76),-1,"Browse...",FLAT),"Open the brush library")&W_CLICK) u_fly(LB_BRUSH);
    u_text(q,"Brushes",0,DIM);
    lib_quick(u_cut(&s,'t',MIN(274,spare-34)));
  }
  u_scrolled(33,r,s,old);
}
#include "panels.h"
static const struct { u8 icon; const char *name; } u_sheets[] = {{T_BRUSH, "Tools"}, {I_PALETTE, "Colour"}, {I_SLIDERS, "Tool settings"}, {I_LAYERS, "Layers"}, {I_PROPS, "Properties"}, {I_FILM, "Timeline"}};
static void u_sheetbtn(R b, int s) {
  static const char *const labels[] = {"Tools", "Colour", "Brushes", "Layers", "Details", "Timeline"};
  int on=ui.sheet==s || dk_on(dk_sheetid(s)); R r = u_in(b, DP(2));
  if (u_tip(u_btn(r, -1, 0, FLAT | (on ? ON : 0)), u_sheets[s - 1].name) & W_CLICK) {
    if (s==SH_BRUSH && !on && u_choice(A.tool)<=T_ERASER && !ui.o.tab[1] && !(ui.o.basic&16)) ui.o.tab[1]=1;
    if (s==SH_BRUSH && !on && u_choice(A.tool)>T_ERASER && ui.o.tab[1]==1) ui.o.tab[1]=0;
    if (on && ui.sheet!=s) dk_queue(dk_sheetid(s),DK_CLOSE);
    else if(!on && dk_find(dk_sheetid(s))>=0)ui.sheet=0,dk_queue(dk_sheetid(s),DK_PICK+dk_sheetid(s));
    else if(s==SH_TIME && ui.pad)dk_toggle(DK_TIME);
    else ui.sheet=on?0:s;
  }
  if (b.y1 - b.y0 >= DP(48)) u_textx(u_cut(&r, 'b', 17), s == SH_BRUSH && u_choice(A.tool) > T_SELERASE ? "Options" : labels[s - 1], 1, HX(TXT), 11 * ui.k);
  if (s == SH_COLOR) {
    R t = u_mid(r, 26, 23), a = t, z = t; z.x0 += DP(8), z.y0 += DP(5), a.x1 -= DP(6), a.y1 -= DP(3);
    u_chip(z, A.col[1], 0), u_chip(a, A.col[0], 0);
  } else u_icon(r, s == SH_TOOLS ? u_iconchoice() : u_sheets[s - 1].icon, 0);
}
static R u_slice(R r, int side, int i, int n) { return side ? (R){r.x0, r.y0 + (r.y1 - r.y0) * i / n, r.x1, r.y0 + (r.y1 - r.y0) * (i + 1) / n} : u_col(r, i, n, 0); }
static void u_strip(R r, int side) {
  int count = u_vectorgrid() ? LEN(u_linework) : LEN(u_handy);
  int n = ui.pad ? MIN(count + 1, (r.y1 - r.y0) / DP(46)) : LEN(u_sheets); u_ground(r), u_glass(r, 0);
  FR(i, n) {
    R b = side && !ui.pad && r.y1-r.y0<DP(174)?u_col(u_slice(r,1,i/2,(n+1)/2),i%2,2,0):u_slice(r,side,i,n); int t = (u_vectorgrid() ? u_linework : u_handy)[MIN(i,count-1)];
    if (!ui.pad) u_sheetbtn(b, i + 1); else if (i == n - 1) { if (u_tip(u_btn(u_in(b, DP(2)), I_MENU, 0, FLAT | (ui.sheet == SH_TOOLS ? ON : 0)), "All tools") & W_CLICK) ui.sheet = ui.sheet == SH_TOOLS ? 0 : SH_TOOLS; }
    else if (u_toolbutton(u_in(b,DP(2)),t,0)) { if (u_iconchoice() == t) ui.sheet = ui.sheet == SH_BRUSH ? 0 : SH_BRUSH; else u_tool(t); }
  }
}
static void u_touchquick(R r) {
  int t = u_choice(A.tool), stroke = u_stroketool(t); Brush *b = tool_brush(t);
  if(D.cur && !F.live && rb_back(&r))return;
  if(F.live==T_TEXT)return rb_type(u_in(r,DP(3)));
  if(u_live(u_in(r,DP(3))))return;
  if(LY.pedit)return rb_pathmask(u_in(r,DP(3)));
  if(D.sel&&!u_selected()&&t!=T_TEXT)return rb_selection(u_in(r,DP(3)));
  if(t!=T_GRAD && (u_istext(t) || (u_selected() && (t==T_ARROW || t==T_SUBSEL || t==T_WIDTH || t==T_TEXT))))return rb_tools(u_in(r,DP(3)));
  if(t==T_GRAD)return rb_gradient(u_in(r,DP(3)),u_selected());
  if (t == T_STAMP) { stamp_quick(r); return; }
  if (t == T_ROTATE) {
    u_cbtn(u_in(u_cut(&r,'l',46),DP(2)),UC_VLEFT,FLAT),u_cbtn(u_in(u_cut(&r,'r',46),DP(2)),UC_VRIGHT,FLAT);
    if (u_btn(u_in(r,DP(3)),-1,u_f("%.0f\302\260    Upright",ui.rot*57.29578f),0)&W_CLICK) ui.cmd=UC_VZERO+1;
    return;
  }
  if (PIXMODE && !u_masking(t) && (t == T_PENCIL || t == T_ERASER) && b->pixel) {
    R q=u_in(u_cut(&r,'l',r.x1-r.x0>=DP(360)?94:68),DP(3));
    if (u_tip(u_btn(q,-1,0,b->size==1?ON:0),"Reset to 1 px")&W_CLICK) b->size=1;
    u_text(u_cut(&q,'r',35),"1 px",1,TXT),lib_tip_preview(u_in(q,DP(2)),b,HX(0x2b3e54),b->size);
    if (u_btn(u_in(u_cut(&r,'r',70),DP(3)),-1,"Wrap",A.wrap ? ON : 0) & W_CLICK) ui.cmd = UC_PWRAP+1;
    if (u_btn(u_in(u_cut(&r,'r',44),DP(3)),I_GRID,0,ui.o.tile ? ON : 0) & W_CLICK) ui.cmd = UC_PGRID+1;
    u_bsize(u_in(r,DP(2)),b,1); return;
  }
  if (u_masking(t)) {
    if (u_btn(u_in(u_cut(&r, 'l', 73), DP(3)), I_MASK, "Mask", ON) & W_CLICK) ui.cmd = UC_MEDIT + 1;
    if (t<=T_ERASER && r.x1 - r.x0 < DP(306)) { u_bsize(u_in(r,DP(3)),b,1); return; }
  }
  R a = u_in(u_cut(&r, 'l', CL((r.x1 - r.x0) / (3.5f * ui.k), 56, 134)), DP(3));
  if (u_sampling(t)) {
    if (u_btn(a,-1,A.source_set ? "Resample" : "Source",A.source_set ? 0 : ON)&W_CLICK) A.source_set=0;
  } else {
    int f=u_tip(u_btn(a,-1,0,0),u_tools[t].name);
    if (f&W_CLICK) {
      if (t<=T_ERASER) u_fly(LB_BRUSH); else ui.sheet=SH_BRUSH,ui.o.tab[1]=0;
    }
    if (f&W_RIGHT && u_lineable(t)) u_dialog(DLG_LINE,0);
  }
  if (t<=T_SELERASE || t==T_DODGE || t==T_BURN) {
    u_iconx(u_cut(&a,'r',18),I_DOWN,HX(DIM),0);
    u_sunk(u_in(a,DP(2)),1),lib_sample(u_in(a,DP(3)),b,A.col[0]);
  }
  else if (u_lineable(t) && t>=T_PEN) {
    u_iconx(u_cut(&a,'r',18),I_DOWN,HX(DIM),0);
    u_sunk(u_in(a,DP(2)),1),u_lineart(u_in(a,DP(3)),t,A.stroke);
  } else if (!u_sampling(t)) {
    const char *name=t==T_RECTSEL?"Marquee":t==T_PICK?"Picker":t==T_SUBSEL?"Nodes":u_tools[t].name;
    if (u_tw(name,12*ui.k)+DP(5)>a.x1-a.x0) u_icon(a,t,0);
    else u_textx(a,name,1,HX(TXT),12*ui.k);
  }
  r.x0 += DP(3), r.x1 -= DP(5);
  if (stroke) {
    float d = b->dens * 100; u_bsize(u_col(r,0,2,5),b,1);
    R q=u_col(r,1,2,5);
    if (u_slide(q,0,&d,0,100,q.x1-q.x0<DP(100)?"%.0f%%":"Density %.0f%%",1)) b->dens=d/100;
    u_tip(ui.hot==ui.id?W_HOT:0,"Density");
  } else if (t == T_WAND || t == T_BUCKET) u_slidei(r, 0, &A.tol, 0, 255, "Tolerance %.0f");
  else if(t==T_RECTSEL || t==T_LASSO) {
    if(D.sel)u_cbtn(u_cut(&r,'r',42),UC_NONE,FLAT);
    u_pickshape(r,t,0);
  }
  else if(t==T_WIDTH && VEC) {
    if(!u_pointwidth(r,F.i,F.node,1))u_text(r,"Drag across a stroke",1,DIM);
  }
  else if ((t == T_ARROW || t == T_SUBSEL) && VEC) {
    int sub = t == T_SUBSEL;
    if (u_btn(u_col(r,0,3,3), -1, "Multi", ui.vmod & MOD_SHIFT ? ON : 0) & W_CLICK) ui.vmod ^= MOD_SHIFT;
    if (u_btn(u_col(r,1,3,3), -1, sub ? "Split" : "Copy", ui.vmod & MOD_ALT ? ON : 0) & W_CLICK) ui.vmod ^= MOD_ALT;
    if (u_btn(u_col(r,2,3,3), -1, sub ? "Move" : "Nodes", 0) & W_CLICK) u_tool(sub ? T_ARROW : T_SUBSEL);
  }
  else if (t >= T_PEN && t <= T_INK) { if (u_slide(r, 0, u_size(), t == T_TEXT ? 2 : 0, t == T_TEXT ? 640 : 256, t == T_TEXT ? "Text size %.1f" : "Width %.1f", 3)) u_restyle(t==T_TEXT?FS_SIZE:FS_WIDTH); }
  else if (t >= T_HAND) { u_cbtn(u_cut(&r, 'l', 44), UC_ZOUT, FLAT), u_cbtn(u_cut(&r, 'r', 44), UC_ZIN, FLAT), u_text(r, u_f("%.0f%%", ui.z * 100), 1, TXT); }
  else if (D.sel) { u_cbtn(u_cut(&r, 'r', 42), UC_NONE, FLAT), u_text(r, "Clear selection", 2, DIM); }
  else u_textx(r, t==T_ARROW?"Move or reshape objects":t==T_MOVE?"Move, scale or rotate":u_hint(t), 0, HX(DIM), 12 * ui.k);
}
static void u_touched(R r, float w, float h) {
  if(u_previewing()) { u_sec(Z_CANVAS),u_canvas(r); return; }
  static const int c[] = {UC_UNDO, UC_REDO, UC_SAVE, UC_ZFIT, UC_VFLIP, UC_SNAP};
  int land = w > h, pad = ui.pad, hand = ui.o.lefty, all = ui.o.hide & HIDE_ALL, merged = w >= (pad ? 896 : 620), n = w < 318 ? 4 : pad || merged ? 7 : 6;
  R top = {0}, bar = {0}, s = {0}, q, t, tools = {0}, ink = {0};
  if (!all) {
    top = u_cut(&r, 't', 44); if (!merged) tools = u_cut(&r, 't', 40);
    bar = pad || land ? u_cut(&r, hand ? 'r' : 'l', pad ? 50 : 60) : u_cut(&r, 'b', 54);
    if (!(ui.o.hide & HIDE_COLOR) && h > 310 && !(land && w < 528)) ink = u_cut(&r, land && !pad ? hand ? 'l' : 'r' : 'b', 36);
  }
  int focus=ui.edit/U_ID-Z_PANEL;
  int editing=h<330 && (unsigned)focus<DK_N && dk_find(focus)>=0;
  if(editing)r=(R){0,0,ui.w,ui.h};
  dk_layout(&r);
  if (ui.sheet && !all && !editing) {
    s = dk.n ? dk.full : r;
    if (pad && land && !dk.n) s = u_cut(&r, hand ? 'l' : 'r', MIN(360, w * .4f));
    else if (pad || land) s = u_cut(&s, hand ? 'l' : 'r', MIN(!pad && ui.sheet==SH_TOOLS?472:360, (s.x1 - s.x0) / ui.k));
    else {
      if (ui.sheet == SH_COLOR && !empty(ink)) s.y1 = ink.y1;
      s = u_cut(&s, 'b', MIN((s.y1 - s.y0) / ui.k, ui.sheet == SH_TIME ? 254 : ui.sheet == SH_COLOR ? 546 : 510));
    }
    if((h<305 && !ui.edit) || (h<360 && ui.edit/U_ID==Z_SHEET)) {
      s.y0=0;
      if(w<390)s.x0=0,s.x1=ui.w;
    }
  }
  u_drawingarea(r); if (ui.quick) return;
  u_sec(Z_BAR); if (all) { q = (R){r.x1 - DP(48), r.y0, r.x1, r.y0 + DP(48)}; if (u_btn(u_in(q, DP(4)), I_MENU, 0, 0) & W_CLICK) ui.o.hide ^= HIDE_ALL; return; }
  u_wid(top), u_glass(top, 0);
  if (pad) { t = u_cut(&top, 'r', 46 * 5); FR(i, 5) u_sheetbtn(u_col(t, i, 5, 0), i + SH_COLOR); }
  q = u_cut(&top, 'l', 64), u_glass(q, 1);
  if (u_wid(q) & W_DOWN) ui.pop = ui.pop ? 0 : 3, ui.pid = 0, ui.pr = q, ui.pinit = 1;
  u_iconx(u_cut(&q, 'r', 18), I_DOWN, ~0u, 0), q.x0 += DP(4), u_text(q, "Paint", 1, 0xffffff);
  t = merged || pad ? u_cut(&top, 'l', 44 * n) : top;
  FR(i, n - 1) u_cbtn(u_in(u_col(t, i, n, 0), DP(2)), c[i], FLAT);
  u_symbtn(u_in(u_col(t, n - 1, n, 0), DP(2)));
  if (merged) tools = top; else u_ground(tools);
  u_touchquick(tools), u_strip(bar, pad || land);
  if (!empty(ink)) {
    int side = land && !pad, n = pad ? MIN(20, (ink.x1 - ink.x0) / DP(34)) : 10; u_ground(ink);
    FR(i, n) u_swatch(u_in(u_slice(ink, side, i, n), DP(3)), i, u_getcol(ui.tgt));
  }
  dk_draw();
  if (empty(s)) return;
  u_sec(Z_SHEET);
  if(pad && land && !dk.n)u_box(s,0,HX(BACK),HX(BACK),0);
  u_shadow(s), u_wid(s), u_box(s, 3, HX(0xf6fafd), HX(0xe6eff8), HX(LINE)), t = u_cut(&s, 't', 40), u_glass(t, 0);
  int done=ui.edit/U_ID==Z_SHEET || (ui.grab==IN_UI && ui.tap/U_ID==Z_SHEET);
  if (u_btn(u_in(u_cut(&t, 'r', 44), DP(2)), done?I_CHECK:I_CLOSE, 0, FLAT) & W_CLICK && !done) { ui.sheet = 0; return; }
  dk_head(t,dk_sheetid(ui.sheet));
  s = (R){s.x0 + DP(8), s.y0 + DP(5), s.x1 - DP(8), s.y1 - DP(7)}; R old = ui.clip; int k = ui.sheet;
  if (k == SH_TIME) u_time(s);
  else if (k == SH_TOOLS) {
    q = u_scroll(10,s),u_toolgrid(&q);
    int t=u_choice(A.tool);
    if (s.y1-q.y0-(int)u_sc[10].off >= DP(82)) {
      u_cut(&q,'t',10);
      R a=u_row(&q);
      if (u_btn(u_cut(&a,'r',121),I_SLIDERS,"Settings",0)&W_CLICK) ui.sheet=SH_BRUSH,ui.o.tab[1]=0;
      u_icon(u_cut(&a,'l',32),t,0),u_text(a,u_tools[t].name,0,TXT);
      u_textx(u_cut(&q,'t',26),u_hint(t),1,HX(DIM),12*ui.k);
    }
    u_scrolled(10,s,q,old);
  }
  else if (k == SH_LAYERS) u_navlayers(s);
  else dk_body(s,dk_sheetid(k));
}
static void u_all(void) {
  static const u8 ft[]={DK_BRUSH,DK_SWATCH,DK_GRAD,DK_TEXTURE,DK_STYLE};
  R r = {0, 0, ui.w, ui.h}, q; float w = ui.w / ui.k, h = ui.h / ui.k; int no = ui.o.hide & HIDE_ALL ? ~0 : ui.o.hide; if (ui.mode == M_HASH && !ui.quick) *ui.tip = 0;
  if (ui.mode!=M_DRAW) u_overtool=-1;
  if (ui.mode == M_HASH) ui.held = 0, ui.cur = CUR_ARROW;
  if (ui.big) u_touched(r, w, h);
  else {
    R bar={0},qb={0},stat={0};
    if (!(no&HIDE_ALL)) bar=u_cut(&r,'t',24),qb=u_cut(&r,'t',31),stat=u_cut(&r,'b',21);
    dk_layout(&r);
    u_drawingarea(r); if (ui.quick) { if (ui.quick==2 && !empty(stat)) u_sec(Z_STATUS),u_status(stat); u_sec(Z_N); return; }
    u_sec(Z_BAR); if (no & HIDE_ALL && ui.x > ui.w - DP(40) && ui.y < DP(40) && u_tip(u_btn((R){ui.w - DP(32), DP(2), ui.w - DP(2), DP(30)}, I_MENU, 0, 0), "Show interface") & W_CLICK) ui.o.hide &= ~HIDE_ALL;
    if (u_visible(join(bar,qb))) u_menubar(bar),u_quick(qb);
    dk_draw();
    u_sec(Z_STATUS); if (u_visible(stat)) u_status(stat);
    u_sec(Z_SHEET); if (ui.fly && u_win.paint!=-Z_SHEET) {
      float fw = MIN(ui.o.fw, w - 8), fh = MIN(ui.o.fh, h - 86), x = CL(ui.o.fx < 0 ? 12 + r.x0 / ui.k : ui.o.fx, 4, w - fw - 4), y = CL(ui.o.fy < 0 ? 8 + r.y0 / ui.k : ui.o.fy, 25, h - fh - 24);
      R frame=q = (R){DP(x), DP(y), DP(x)+DP(fw), DP(y)+DP(fh)};
      u_frame(q), u_wid(q), q = u_in(q, DP(5));
      R t = u_cut(&q, 't', 23), g = u_cut(&t, 'l', 18), close = u_cut(&t, 'r', 24);
      int move=dk_hook(u_wid(g),g,ft[ui.fly-1],1);
      if(move&W_DOWN)u_holdwindow(frame,ui.id,(V){x,y}),dk.start=frame;
      if (move & W_HOT) ui.cur = CUR_MOVE;
      if (move & W_CLICK && ui.dbl) ui.o.fx = ui.o.fy = -1;
      if (move & W_DRAG && !u_win.sec) ui.o.fx = CL(x + (ui.x - ui.lx) / ui.k, 4, w - fw - 4), ui.o.fy = CL(y + (ui.y - ui.ly) / ui.k, 25, h - fh - 24);
      FR(i, 2) FR(j, 4) { int a = g.x0 + DP(3 + 4 * i), b = g.y0 + DP(4 + 4 * j); u_box((R){a,b,a + DP(2),b + DP(3)}, 0, HX(move ? ACC : DIM), ~0u, 0); }
      close.y1 -= DP(3);
      int hit=u_tip(u_wid(close),"Close library   Esc"); u_skin(close,hit&W_HOT ? 8:7), u_iconx(close,I_CLOSE,~0u,0);
      if (hit&W_CLICK) ui.fly=0;
      if(ui.fly) {
        int who=ft[ui.fly-1];
        R opts=u_cut(&t,'r',24);
        if(u_tip(u_btn(opts,I_DOWN,0,FLAT),"Dock this library")&(W_CLICK|W_RIGHT))dk_menu(who,opts);
        int pick=dk_tabs(t,ft,LB_CANVAS,who,1);
        FR(i,LB_CANVAS)if(ft[i]==pick)ui.fly=i+1;
      }
      u_box(q, 1, HX(PANEL), HX(0xf1f6fb), 0); g = (R){q.x1 - DP(13), q.y1 - DP(13), q.x1, q.y1}; if (ui.fly) u_library(ui.fly - 1, (R){q.x0 + DP(6), q.y0 + DP(6), q.x1 - DP(6), q.y1 - DP(14)});
      int f = u_tip(u_wid(g), "Resize library"); if (f & W_DOWN) ui.own = 1;
      if (f & W_DRAG) ui.o.fw = CL(fw + (ui.x - ui.lx) / ui.k, 376, w - x - 4), ui.o.fh = CL(fh + (ui.y - ui.ly) / ui.k, 220, h - y - 24);
      FR(i, 3) u_line((V){g.x1 - DP(3 + 3 * i), g.y1 - DP(2)}, (V){g.x1 - DP(2), g.y1 - DP(3 + 3 * i)}, ui.lw, HX(0x7c95b0), 0, 0, 0);
    }
  }
  if (ui.quick) { u_sec(Z_N); return; }
  dk_feedback();
  float save=ui.row;
  if (ui.dlg) ui.row=u_previewing() && u_fshort()?36:ui.big?40:19;
  u_sec(Z_DLG), u_dlg(), u_sec(Z_POP), u_popups(), u_sec(Z_TIP), u_tips(), u_sec(Z_N), ui.row=save;
}

static void u_run(int mode, int ev) { ui.mode = mode, ui.ev = ev, ui.sec = -1, u_sections = 0; if (mode == M_HIT) {
    if (!ui.sheet && !ui.fly && !ui.pop && !ui.dlg && !(ui.o.hide & HIDE_ALL) && u_has(ui.cv, ui.x, ui.y) && !dk_overlap((R){ui.x,ui.y,ui.x+1,ui.y+1})) { ui.hot = U_CANVAS; return; }
    ui.hot = 0;
  }
  u_all(); }
static void u_dropwindow(void) {
  if (!u_win.sec) return;
  if (u_win.img) u_add(u_in(u_win.start,-DP(6))),u_add(u_in(u_win.at,-DP(6))),free(u_win.img);
  u_win.sec=0, u_win.img=0, ui.prefms=ui.ms+1200, ui.wake=1;
}
static void u_snapshot(R r, u32 *p, int write) {
  R c=isect(r,(R){0,0,ui.w,ui.h});
  for (int y=c.y0;y<c.y1;y++) {
    u32 *d=ui.s.p+(size_t)y*ui.w+c.x0, *b=p+(y-r.y0)*(r.x1-r.x0)+c.x0-r.x0;
    memcpy(write?d:b,write?b:d,4*(c.x1-c.x0));
  }
}
static int u_movewindow(void) {
  if (!u_win.sec) return 0;
  int dock=u_win.sec>=Z_PANEL;
  if (ui.grab!=IN_UI || (dock?!dk.hold:u_win.sec==Z_DLG ? !ui.dlg : !ui.fly)) return u_dropwindow(),0;
  if(dk.hold) {
    int moved=dk_where();
    if(dock&&!moved)return 0;
    if(moved && dk.area!=DK_FLOAT)return u_dropwindow(),0;
  }
  R r=u_win.start;
  int w=r.x1-r.x0, h=r.y1-r.y0, pad=DP(6), lib=u_win.sec==Z_SHEET;
  int dx=roundf(ui.x-ui.px), dy=roundf(ui.y-ui.py);
  if (!u_win.img) {
    if (!ui.moved || (abs(dx)<DP(2) && abs(dy)<DP(2))) return 0;
    if (ui.nd) return u_dropwindow(),0;
    size_t n=(size_t)w*h+(size_t)(w+2*pad)*(h+2*pad);
    if (n>12*1024*1024 || !(u_win.img=malloc(n*4))) return u_dropwindow(),0;
    ui.act=ui.hot=u_win.id, ui.quick=ui.show=0;
    ui.dr=r;
    for (int a=r.y0;a<r.y1;a++) memset(ui.s.p+(size_t)a*ui.w+r.x0,0,w*4);
    u_win.paint=u_win.sec, u_run(M_DRAW,0), u_snapshot(r,u_win.img,0);
    ui.dr=u_in(r,-pad), u_win.paint=-u_win.sec, u_run(M_DRAW,0), u_win.paint=0;
    u_add(ui.dr);
  } else {
    if (!ui.moved) return 1;
    R old=u_in(u_win.at,-pad); u_snapshot(old,u_win.img+w*h,1), u_add(old);
  }
  int left=lib ? DP(4):0, top=lib ? DP(25):0, bot=lib ? DP(24):0;
  dx=CL(dx,left-r.x0,ui.w-left-r.x1), dy=CL(dy,top-r.y0,ui.h-bot-r.y1);
  if(dock)dx=dk.ghost.x0-r.x0,dy=dk.ghost.y0-r.y0;
  else if (lib) ui.o.fx=u_win.origin.x+dx/ui.k, ui.o.fy=u_win.origin.y+dy/ui.k;
  else ui.dpos.x=(int)u_win.origin.x+dx, ui.dpos.y=(int)u_win.origin.y+dy;
  r.x0+=dx, r.x1+=dx, r.y0+=dy, r.y1+=dy, u_win.at=r;
  ui.dr=u_in(r,-pad), u_snapshot(ui.dr,u_win.img+w*h,0), u_add(ui.dr);
  ui.mode=M_DRAW, u_scissor((R){0,0,ui.w,ui.h}), u_shadow(r);
  FR(i,h) {
    u32 *p=u_win.img+i*w, *d=ui.s.p+(size_t)(r.y0+i)*ui.w+r.x0;
    if (i>=pad && i<h-pad) memcpy(d,p,w*4);
    else FR(j,w) d[j]=over(d[j],p[j]);
  }
  ui.lx=ui.x, ui.ly=ui.y, ui.moved=0, ui.wake=1, ui.cur=CUR_MOVE;
  return 1;
}
static void u_event(int ev) {
  if(dk_event(ev))return;
  ui.pres = -1, u_run(M_ACT, ev); if (ui.pres >= 0) u_run(M_ACT, E_NONE), ui.pop = 0;
  dk_apply();
  if (ui.cmd) { int c = ui.cmd - 1; ui.cmd = 0, u_do(c); }
  if (ui.reflow) u_layout();
  ui.wake = 1, ui.prefms = ui.ms + 2000;
}
static void u_commit(void) { if (ui.edit) ui.done = 1, u_event(E_NONE), ui.edit = 0; }
enum { U_PREF = 10 };
static int u_typing(void) { return !ui.dlg && A.tool == T_TEXT && F.live == T_TEXT && f_live(); }
static void u_release(int cancel) {
  u_dropwindow(),dk_cancel();
  int g = ui.grab; ui.grab = IN_NONE;
  if(g>=IN_WARP && g<=IN_LENS)u_surfaces[g-IN_WARP].up(cancel);
  if (g == IN_RAS) { if (cancel) ras_cancel(); else ras_up(); } if (g == IN_VEC) { if (cancel) vec_cancel(); else vec_up(); }
  if (g==IN_SIZE && cancel) *u_size()=ui.old;
  if (ui.saved >= 0) A.tool = ui.saved, ui.saved = -1;
  if (ui.gi >= 0) {
    if (ui.gi < ui.ng[ui.ga]) { if (ui.go < 0) ui.ng[ui.ga]--; else ui.guides[ui.ga][ui.gi] = ui.go; }
    ui.gi = -1;
  }
  if (g) ui.revms = 0;
}
static V u_snap(V p, int t) {
  if (((ui.o.ruler && A.snap) || (ui.o.tile && ui.o.tsnap)) && !(A.mods & MOD_ALT) && (t == T_GRAD || t == T_RECTSEL || t == T_MOVE || (t >= T_ARROW && t <= T_STAR) || t == T_TEXT || t == T_STAMP)) {
    FR(i, 2) {
      float *q = i ? &p.y : &p.x, a = *q, near = DP(6) / ui.z;
      if (ui.o.tile && ui.o.tsnap) { int step = i ? ui.o.th : ui.o.tw, off = i ? ui.o.ty : ui.o.tx; *q = off + step * roundf((a - off) / step); }
      if (ui.o.ruler && A.snap) FR(j, ui.ng[i]) { float d = fabsf(ui.guides[i][j] - a); if (d < near) near = d, *q = ui.guides[i][j]; }
    }
  }
  return p;
}
static void u_begin(int btn) {
  int t = A.tool, m = ui.mods, vec = VEC; V v = u_doc(ui.x, ui.y), s = u_scr(A.sym_c); ui.saved = -1;
  if (btn == 1 || btn == 6 || ui.space) t = btn == 6 ? T_HAND : m & MOD_CTRL ? T_ZOOM : m & MOD_SHIFT ? T_ROTATE : T_HAND;
  if (t >= T_HAND && t <= T_ROTATE) { u_spin = (Turn){0}, ui.grab = t == T_HAND ? IN_PAN : t == T_ZOOM ? IN_ZOOM : IN_ROT, ui.old = 0; return; }
  if ((A.sym_n > 1 || A.mirror) && hypotf(ui.x - s.x, ui.y - s.y) < DP(ui.big ? 18 : 9)) { ui.grab = IN_SYM; return; }
  if ((m & MOD_CTRL) && (m & MOD_ALT) && (u_stroketool(u_choice(t)) || t == T_STAMP)) { ui.grab=IN_SIZE,ui.old=*u_size(); return; }
  if (t==T_TEXT && btn==2 && u_typing()) { U_MENU(0,CX_TEXTCOPY,CX_TEXTCUT,CX_TEXTPASTE,CX_TEXTALL);return; }
  if ((t==T_ARROW || t==T_SUBSEL) && ui.dbl && VEC && !btn && !m) {
    Cel *c=f_view();
    int i=c?f_hit(c,app(inv(F.km),v),f_tol()*.6f):-1;
    if (i>=0 && c->s[i].kind==S_TEXT)t=T_TEXT,u_tool(t);
  }
  if (btn == 5) t = T_ERASER;
  if (btn == 2 || (m & MOD_ALT && t <= T_GRAD && t != T_SELPEN && t != T_SELERASE)) t = T_PICK;
  t = u_choice(t);
  A.mods |= ui.vmod, v = u_snap(v, t);
  if (u_masking(t)) vec = 0;
  if (vec && (t == T_BLUR || t >= T_CLONE)) { toast(u_f("%s works on raster layers",u_tools[t].name)); return; }
  if (t != T_PICK && !(t >= T_SELPEN && t <= T_SELERASE) && !(t >= T_WAND && t <= T_RECTSEL)) { const char *w = LY.kind == L_FOLDER && !u_masking(t) ? "Choose a layer inside the folder" : !LY.vis ? "This layer is hidden" : LY.lock ? "This layer is locked" : 0; if (w) { toast(w); return; } }
  if (t >= T_WAND && t <= T_RECTSEL && !(A.mods & (MOD_ALT | MOD_SHIFT))) A.mods |= (ui.selmode & 1 ? MOD_SHIFT : 0) | (ui.selmode & 2 ? MOD_ALT : 0);
  if (t != A.tool) ui.saved = A.tool, A.tool = t;
  if (ui.constrain && (t == T_GRAD || t == T_MOVE || (t >= T_LINE && t <= T_STAR))) A.mods |= MOD_SHIFT;
  if(t==T_LASSO && ui.dbl && r_polygon() && r_npt>=3) { ras_commit();return; }
  if (t == T_STAMP || (t >= T_ARROW && t <= T_INK) || (vec && btn != 2 && (t == T_BUCKET || t == T_ERASER || t == T_PICK || t == T_GRAD))) ui.grab = IN_VEC, vec_down(v.x, v.y, ui.p); else ui.grab = IN_RAS, ras_down(v.x, v.y, ui.p);
  if (t==T_TEXT && ui.dbl && u_typing()) f_word();
}
static void u_drag(float x, float y) {
  V v = u_snap(u_doc(x, y), A.tool); float dx = x - ui.x, dy = y - ui.y, cx = (ui.cv.x0 + ui.cv.x1) / 2.f, cy = (ui.cv.y0 + ui.cv.y1) / 2.f;
  switch (ui.grab) {
  case IN_RAS: ras_move(v.x, v.y, ui.p); break;
  case IN_FOCUS:uf_move(x,y,0);break;
  case IN_WARP:case IN_PLANE:case IN_LENS:u_surfaces[ui.grab-IN_WARP].move(x,y);break;
  case IN_VEC: vec_move(v.x, v.y, ui.p); break;
  case IN_PAN: u_look(ui.x, ui.y, dx, dy, 1, 0); break;
  case IN_ZOOM: ui.old += fabsf(dx) + fabsf(dy), u_look(ui.px, ui.py, 0, 0, exp2f((dx - dy) / (150 * ui.k)), 0); break;
  case IN_ROT: u_look(cx, cy, 0, 0, 1, u_detent(&u_spin,remainderf(atan2f(y - cy, x - cx) - atan2f(ui.y - cy, ui.x - cx), 6.2831853f),0)); break;
  case IN_SYM: A.sym_c = fabsf(v.x - D.w / 2.f) * ui.z < 6 * ui.k && fabsf(v.y - D.h / 2.f) * ui.z < 6 * ui.k ? (V){D.w / 2.f, D.h / 2.f} : v; break;
  case IN_SIZE: { float *v=u_size(); *v=u_limitedsize(v,ui.old*exp2f((x-ui.px)/(80*ui.k))); }
  }
}
static void u_clickmenu(void) {
  if (ui.edit && ui.edit==ui.hot) U_MENU(0,CX_TEXTCOPY,CX_TEXTCUT,CX_TEXTPASTE,CX_TEXTALL,CX_CLEAR);
  else u_event(E_RIGHT);
}
static int u_fback(void) { return u_previewing() && ui.hot==Z_DLG*U_ID+1 && u_has(ui.cv,ui.x,ui.y); }
API(app_ptr) void app_ptr(int ev, float x, float y, float p, int btn, int mods) {
  if (u_cal.active) u_record(ev);
  if (ev < 3) ui.p = p;
  ui.mods = A.mods = mods;
  if (ev == 3) { u_release(1), ui.act = ui.moved = 0, ui.drag = -1, ui.wake = 1; return; }
  if (ev && ui.grab > IN_UI) {
    A.mods |= ui.vmod;
    if (ui.constrain && (A.tool == T_GRAD || A.tool == T_MOVE || (A.tool >= T_LINE && A.tool <= T_STAR))) A.mods |= MOD_SHIFT;
    if (ev == 1 || x != ui.x || y != ui.y) u_drag(x, y);
    ui.x = x, ui.y = y, ui.wake = 1; if (ev == 1) return;
    if (ui.grab == IN_ZOOM && ui.old < 4 * ui.k) u_look(x, y, 0, 0, mods & MOD_ALT ? .5f : 2, 0);
    u_release(0), ui.moved = 1; return;
  }
  if (ev == 1) {
    ui.x=x,ui.y=y,ui.pmove=-1,ui.moved=1;
    if(r_polygon() && !ui.grab)r_op.p1=u_has(ui.cv,x,y)?u_snap(u_doc(x,y),T_LASSO):r_pts[r_npt-1];
    return;
  }
  if (ev == 2) { if (ui.grab == IN_UI) { u_dropwindow(); int changed = ui.moved || ui.x != x || ui.y != y; ui.x = x, ui.y = y; if (changed) u_event(E_MOVE); ui.moved = 0, u_run(M_HIT, 0), u_event(E_UP), ui.act = 0, ui.grab = IN_NONE, ui.drag = -1; } return; }
  if (btn == 6 || btn == 7) ui.touch = 1;
  u_release(0), ui.x = x, ui.y = y, ui.moved = 0, ui.dbl = ui.down && btn != 2 && ui.ms - ui.down < 400 && hypotf(x - ui.px, y - ui.py) < DP(ui.big ? 16 : 6), ui.down = ui.ms, ui.px = ui.lx = x, ui.py = ui.ly = y, ui.tipms = ui.show = 0;
  u_run(M_HIT, 0); int z = ui.hot / U_ID; ui.dbl &= ui.hot == ui.last, ui.last = btn == 2 ? 0 : ui.hot, ui.tap = ui.edit;
  if (ui.edit && ui.hot != ui.edit && z!=Z_POP) u_commit();
  if (ui.pop && z != Z_POP && !(ui.pop == 1 && !ui.big && z == Z_BAR && y < DP(24))) { ui.pop = 0, ui.wake = 1; return; }
  if(ui.dlg==DLG_FILT && ui.dv[0] && uf_focus(ui.fk) && u_fback() && !ui.space && btn!=1 && btn!=6) {
    if(btn!=2)ui.grab=IN_FOCUS;
    ui.btn=btn,ui.wake=1,uf_move(x,y,btn==2);
    return;
  }
  if(u_surface(ui.dlg) && u_fback() && U_SURF.down(btn))return;
  if (u_fback()) { ui.grab=IN_PAN,ui.btn=btn,ui.wake=1; return; }
  if (ui.hot == U_CANVAS) { ui.cue = 0; if (A.play) tl_play(0); if (ui.big && ui.sheet && (!ui.pad || ui.w <= ui.h)) { ui.sheet = 0, ui.wake = 1; return; } ui.wake=1,ui.btn=btn;
    int t=u_choice(A.tool);
    if (btn==2 && ((mods&(MOD_CTRL|MOD_SHIFT)) || t==T_SELPEN || t==T_SELERASE || (t>=T_WAND && t<=T_WIDTH) || (t>=T_HAND && t<=T_ROTATE))) u_canvasmenu();
    else u_begin(btn);
    return;
  }
  if (btn==2) { u_clickmenu(); return; }
  ui.btn=btn,ui.grab = IN_UI, u_event(E_DOWN);
}
API(app_wheel) void app_wheel(float x, float y, float dx, float dy, int mods) {
  ui.x = x, ui.y = y, ui.mods = mods, ui.wdx = dx, ui.wdy = dy, ui.tipms = ui.show = ui.last = 0, u_run(M_HIT, 0);
  if (ui.pop || (ui.hot!=U_CANVAS && !u_fback())) ui.pmove = -1, u_event(E_WHEEL);
  else if (mods & MOD_CTRL) u_look(x, y, 0, 0, expf(-dy * .01f / ui.ds), 0);
  else if (mods & MOD_SHIFT) u_look(x, y, dy ? -dy : -dx, 0, 1, 0);
  else if (mods & MOD_ALT) {
    if (ui.ms-u_wtime > 380) u_wspin=(Turn){0};
    u_wtime=ui.ms;
    u_look(x, y, 0, 0, 1, u_detent(&u_wspin,(dy ? dy : dx) * .002f / ui.ds,0));
  }
  else if (ui.o.zoomwheel && !(mods & MOD_PRECISE)) u_look(x, y, -dx, 0, exp2f(-dy / (160 * ui.ds)), 0);
  else u_look(x, y, -dx, -dy, 1, 0);
}
API(app_pad) void app_pad(float x, float y, float zoom, float radians) {
  if ((ui.dlg && !u_previewing()) || ui.pop) return;
  ui.x = x, ui.y = y, ui.tipms = ui.show = 0, u_run(M_HIT, 0);
  if (ui.hot != U_CANVAS && !u_fback()) x = (ui.cv.x0 + ui.cv.x1) * .5f, y = (ui.cv.y0 + ui.cv.y1) * .5f;
  u_look(x,y,0,0,zoom,radians);
}
API(app_gest) void app_gest(float x, float y, float dx, float dy, float zoom, float rot) { ui.touch = 1; u_look(x - dx, y - dy, dx, dy, zoom, rot); }
API(app_key) void app_key(int k, int mods, int down) {
  ui.wake = 1;
  if (!k && !down) { pen_active=0; if (u_cal.active) u_record(3); u_release(0), ui.space = ui.act = ui.pop = ui.moved = 0, ui.drag = -1; return; }
  if (!ui.pop && ui.bind && ui.dlg == DLG_KEYS) { if (down) u_bind(k, mods); return; }
  if (ui.grab > IN_UI || (ui.grab == IN_UI && !ui.edit)) { if (down && k == K_ESC) app_ptr(3, 0, 0, 0, 0, 0); else if (k == ' ' && !down) ui.space = 0; return; }
  if (k == ' ' || !k) { ui.space = k && down && !ui.edit && !u_typing(); if (!k || ui.space) return; }
  if (!down) return;
  if (ui.pop) {
    if (k == K_TAB) ui.pop = 0;
    else if (k == K_ESC) u_mback();
    else if (mods < 2) ui.jump = k, u_event(E_NONE);
    return;
  }
  if(ui.dlg==DLG_FONTS&&fp_key(k,mods))return;
  if ((ui.dlg == DLG_EXPORT || ui.dlg == DLG_IMPORT || uf.browse) && (!ui.edit || ui.edit == ui.find) && !ui.pop && k >= (ui.edit ? K_UP : K_LEFT) && k <= K_PGDN) { ui.jump = k, u_event(E_NONE); return; }
  if (ui.edit) {
    int n=(int)strlen(ui.buf),c=ui.caret,lo=MIN(c,ui.anchor),hi=MAX(c,ui.anchor); char *b=ui.buf;
    if (mods & MOD_CTRL && (k=='c' || k=='x')) {
      if (*b && copy_text) {
        if (lo==hi) lo=0,hi=n;
        char t=b[hi]; b[hi]=0,copy_text(b+lo),b[hi]=t;
        if (k=='x') memmove(b+lo,b+hi,n-hi+1),ui.anchor=ui.caret=lo,u_event(E_NONE);
      }
      return;
    }
    if (mods & MOD_CTRL && k=='v' && paste_text) { paste_text(); return; }
    if (k == K_ENTER || k == K_TAB) {
      int id = ui.edit, d = ui.dlg; u_commit();
      if (k == K_ENTER && (uf.browse || d == DLG_EXPORT || d == DLG_SAVE || d == DLG_IMPORT || d == DLG_RENAME || d==DLG_DURATION || d==DLG_TAG || d==DLG_FONTS)) u_close(1);
      if (k == K_TAB && d == DLG_EXPORT) {
        if (id == ui.find) u_editstart(ui.form[0], ui.file); else u_editstart(ui.find, ui.search);
      } else if (k==K_TAB && d==DLG_LINE && id>=ui.form[0] && id<ui.form[0]+A.stroke.n) {
        int n=A.stroke.n,j=(id-ui.form[0]+(mods&MOD_SHIFT?n-1:1))%n;
        u_editstart(ui.form[0]+j,u_f("%.7g",A.stroke.dash[j])),ui.decimal=1;
      } else if (k == K_TAB && (d == DLG_NEW || d == DLG_SIZE)) {
        int z = d == DLG_NEW ? 3 : 2;
        FR(i, z) if (id == ui.form[i]) { int j = (i + (mods & MOD_SHIFT ? z - 1 : 1)) % z; u_editstart(ui.form[j],u_f("%d",d==DLG_SIZE?resize_value(j):ui.dv[j])),ui.decimal=1; }
      }
    } else if (k==K_ESC) strcpy(ui.buf,ui.restore),ui.anchor=ui.caret=(int)strlen(ui.buf),u_event(E_NONE),ui.edit=0;
    else if (k=='a' && mods&MOD_CTRL) ui.anchor=0,ui.caret=n;
    else if (k==K_BACK || k==K_DEL) {
      if (lo==hi) { if (k==K_BACK) lo=utf_step(b,c,-1); else hi=utf_step(b,c,1); }
      memmove(b+lo,b+hi,n-hi+1),ui.caret=ui.anchor=lo,u_event(E_NONE);
    } else if (k>=K_LEFT && k<=K_END) {
      int right=k==K_RIGHT;
      if (k>=K_UP) c=k==K_UP||k==K_HOME ? 0:n;
      else if (lo!=hi && !(mods&MOD_SHIFT)) c=right?hi:lo;
      else if (mods&MOD_CTRL) {
        if (right) { while (c<n && b[c]!=' ') c=utf_step(b,c,1); while (c<n && b[c]==' ') c++; }
        else { while (c>0 && b[c-1]==' ') c--; while (c>0 && b[c-1]!=' ') c=utf_step(b,c,-1); }
      } else c=utf_step(b,c,right?1:-1);
      ui.caret=c; if (!(mods&MOD_SHIFT)) ui.anchor=c;
    }
    return;
  }
  if (k == K_ESC && (ui.dlg || ui.fly || ui.sheet || (ui.o.hide & HIDE_ALL))) { if (ui.dlg) u_close(0); else ui.fly = ui.sheet = 0, ui.o.hide &= ~HIDE_ALL; return; }
  if (ui.dlg) {
    if (k==K_ENTER) u_close(1);
    else if(u_surface(ui.dlg))U_SURF.key(k,mods);
    else if(ui.dlg==DLG_STYLE && !mods) {
      if(k=='p')ui.dv[0]^=1,su_preview();
    } else if(ui.dlg==DLG_FILL && !mods) {
      if(k=='p')ui.dv[0]^=1;
      if(k=='r')u_pour.value=r_plain;
    } else if(ui.dlg==DLG_REFINE && !mods) {
      if(k=='p')ui.dv[0]^=1;
      if(k=='r')u_ref.value=r_natural;
    } else if (ui.dlg==DLG_FILT && !mods && !uf.browse) {
      if(k=='g' && !u_adj.on)fg_open(1);
      if (k=='p') ui.dv[0]^=1,u_fpreview(ui.dv[0]?0:2);
      if (k=='r') u_fload(ui.fk,0),u_fpreview(ui.dv[0]?0:2);
    }
    return;
  }
  if (u_typing() && k >= 32 && k < 127 && !(mods & MOD_CTRL)) return;
  if(r_polygon() && (k==K_BACK || k==K_DEL))return r_polyback();
  if(r_polygon() && (k==K_ENTER || k==K_ESC))return k==K_ENTER?ras_commit():ras_cancel();
  if (!VEC && A.tool == T_MOVE && k >= K_LEFT && k <= K_DOWN && mods < 2) {
    float d = mods ? 10 : 1;
    u_transform((M){1, 0, 0, 1, ((k == K_RIGHT) - (k == K_LEFT)) * d, ((k == K_DOWN) - (k == K_UP)) * d}); return;
  }
  if ((VEC || A.tool == T_STAMP || (A.tool >= T_ARROW && A.tool <= T_INK)) && vec_key(k, mods)) return;
  if (r_op.k && (k == K_ESC || k == K_ENTER)) { if (k == K_ESC) ras_cancel(); else ras_commit(); return; }
  k = k == K_BACK ? K_DEL : k; ui.pop = 0;
  FR(i, LEN(u_keys)) if (u_keys[i] == (k | (mods << 9))) { if (i < UC_N) u_do(i); else u_tool(i - UC_N); return; }
  if (offline_copy && mods) FR(i,UC_N) if (u_cmds[i].key==k && u_cmds[i].mods==mods && u_keys[i]==u_defaultkey(i)) { u_do(i); return; }
  if(k=='f'&&!mods&&u_keys[UC_N+T_GRAD]=='d')u_tool(T_GRAD);
  if ((k == '+' || k == '=') && mods <= 1) u_do(UC_ZIN);
  if (k == 'z' && mods == 3) u_do(UC_REDO);
}
API(app_text) void app_text(int c) {
  if (ui.pop) return;
  if (ui.bind && ui.dlg == DLG_KEYS) { u_bind(c, 0); return; }
  if(!ui.edit&&(ui.dlg==DLG_FONTS || uf.browse)&&ui.find&&c>=32&&c!=127)u_editstart(ui.find,ui.search);
  if (!ui.edit && !ui.dlg && u_typing()) { vec_text(c); return; }
  if (!ui.edit || c < 32 || c == 127 || c > 0x10ffff) return;
  if (ui.decimal && c==',') c='.';
  char bytes[4]; int n = (int)strlen(ui.buf), m = utf_write(bytes,c);
  int lo=MIN(ui.caret,ui.anchor), hi=MAX(ui.caret,ui.anchor);
  if (n-hi+lo+m<ui.cap) memmove(ui.buf+lo+m,ui.buf+hi,n-hi+1),memcpy(ui.buf+lo,bytes,m),ui.caret=ui.anchor=lo+m,u_event(E_NONE);
}
API(app_string) void app_string(const char *p) {
  if(!p || ui.pop)return;
  if (!ui.edit && !ui.dlg && u_typing()) {
    char t[T_MAX+4];int n=0;
    while(*p && n<=T_MAX) {
      u32 c=utf_read(&p);
      if(c=='\r') { if(*p=='\n')p++;c='\n'; }
      if(c=='\n'||c=='\t'||(c>=32 && c!=127))n+=utf_write(t+n,c);
    }
    if(n)f_puttext(t,n);
    return;
  }
  const char *a=p;
  while(*p && p-a<(int)sizeof ui.buf)app_text((int)utf_read(&p));
}
typedef struct { __typeof__(ui.o) o; float press, plo, phi; int snap, stab, quality, taper, finger; Pressure force; u16 keys[LEN(u_keys)+(UC_N&1)]; u8 depth,side,alpha,zoom; Response curve[2]; __typeof__(dk_saved) panels; } Pref;
static Pref u_pref(void) { Pref p; memset(&p, 0, sizeof p), p.o = ui.o, p.press = A.press, p.plo = A.plo, p.phi = A.phi, p.snap = A.snap, p.stab = A.stab, p.quality = A.quality, p.taper=A.taper, p.finger=A.finger,p.force=A.force, p.depth=u_anim.depth,p.side=A.onion_side,p.alpha=A.onion_alpha,p.zoom=(u8)roundf(u_anim.zoom*100),memcpy(p.keys,u_keys,sizeof u_keys),memcpy(p.curve,A.curve,sizeof A.curve),memcpy(p.panels,dk_saved,sizeof dk_saved);
  FR(i,F_N)if(fg_star(i))p.keys[u_fcmd(i)]|=FG_PIN;
  return p;
}
static int u_restore(const u8 *d, int n) {
  Pref p=u_pref();
  FR(i,LEN(u_keys))p.keys[i]=u_defaultkey(i);
  int base=offsetof(Pref,keys),first=UC_N;
  if(n<base)return 0;
  u32 ver;memcpy(&ver,d,4);
  int saved=ver>>16,legacy=ver==9,size=legacy?offsetof(Pref,curve):n<=(int)offsetof(Pref,panels)?offsetof(Pref,panels):sizeof p;
  if(saved) {
    int off=base+2*(saved+T_N),at=(off+3)&~3,tail=sizeof p-(int)offsetof(Pref,depth);
    size=sizeof p;
    if((ver&65535)!=U_PREF || saved<UC_OUTLINE || n!=at+tail)return 0;
    first=MIN(saved,UC_N),memcpy(&p,d,base+2*first),p.o.ver=U_PREF;
    memcpy(p.keys+UC_N,d+off-T_N*2,T_N*2),memcpy(&p.depth,d+at,tail);
  } else if (n==size && !(UC_N&1)) memcpy(&p,d,n);
  else if (size>=n && size-n<=(UC_N+(UC_N&1)-UC_OUTLINE)*2 && !(n&3)) {
    int at=(int)offsetof(Pref,depth)-(size-n),off=at-2*T_N;
    first=(off-base)/2,memcpy(&p,d,off),memcpy(p.keys+UC_N,d+off,2*T_N),memcpy(&p.depth,d+at,n-at);
  } else {
    int skip=UC_FEDIT-UC_F_POSTER,files=UC_N+(UC_N&1)-UC_CLOSE;
    if(!legacy)return 0;
    int deficit=(int)offsetof(Pref,depth)-n;
    if (deficit!=files*2 && deficit!=(files+2)*2 && deficit!=(files+2+skip)*2) return 0;
    first=UC_CLOSE,memcpy(&p,d,base);
    int old=deficit>(files+2)*2;
    FR(i,LEN(u_keys)) {
      if ((i>=UC_CLOSE && i<UC_N) || (deficit>files*2 && (i==UC_SKIN || i==UC_PLAYTAG)) || (old && i>UC_F_POSTER && i<=UC_FEDIT)) continue;
      memcpy(p.keys+i,d+base,2),base+=2;
    }
    if (old) {
      static const u8 prior[]={6,7,4,5,8,3}; u16 prev[9];
      memcpy(prev,p.keys+UC_F_HUE,sizeof prev);
      FR(i,6) p.keys[UC_F_BLUR+i]=prev[prior[i]];
    }
    if (offline_copy) FR(i,UC_N) if (p.keys[i]==(u_cmds[i].key|u_cmds[i].mods<<9)) {
      int key=u_defaultkey(i),ok=1;
      if (key!=p.keys[i]) FR(j,LEN(u_keys)) if (p.keys[j]==key) ok=0;
      if (ok) p.keys[i]=key;
    }
  }
  if(legacy)p.o.ver=U_PREF,memset(p.curve,0,sizeof p.curve);
  if (p.o.ver != U_PREF || !(p.press > 0)) return 0;
  p.o.tw = CL(p.o.tw,1,IMG_MAX), p.o.th = CL(p.o.th,1,IMG_MAX), p.o.tx = CL(p.o.tx,0,IMG_MAX), p.o.ty = CL(p.o.ty,0,IMG_MAX), p.o.tc = CL(p.o.tc,0,LEN(u_tilecol)-1), p.o.ta = CL(p.o.ta,5,100);
  p.o.scale = CL(p.o.scale, 0, 5), p.o.mat = CL(p.o.mat, 0, LEN(u_mats) - 1), p.o.ruler = !!p.o.ruler, p.o.touch = CL(p.o.touch, 0, 2), p.o.density=CL(p.o.density,0,2), p.o.input=!!p.o.input;
  p.o.wl = CL(p.o.wl, 204, 360), p.o.wm = CL(p.o.wm, 204, 340), p.o.wd = CL(p.o.wd, 0, 1600), p.o.ph = CL(p.o.ph, 0, 1600), p.o.ht = CL(p.o.ht, 70, 400), p.o.fx = CL(p.o.fx, -1, 16384), p.o.fy = CL(p.o.fy, -1, 16384), p.o.fw = CL(p.o.fw, 376, 1200), p.o.fh = CL(p.o.fh, 220, 1000); FR(i, 3) p.o.tab[i] = CL(p.o.tab[i], 0, 2); p.o.side = CL(p.o.side, 0, 2), p.o.mode = CL(p.o.mode, 0, U_SIMPLE), p.o.dock = CL(p.o.dock, 0, 2), p.o.shelf = CL(p.o.shelf, 0, 2), p.o.lefty = !!p.o.lefty, p.o.grid = !!p.o.grid, p.o.hide &= ~HIDE_ALL;
  FR(k,2) {
    uint64_t used=0;
    FR(i,13) {
      int t=p.o.slots[k][i];
      if (t>=T_N || (used>>t&1)) { memcpy(p.o.slots[k],u_slots[k],13); break; }
      used|=UINT64_C(1)<<t;
    }
  }
  memset(fg_fav,0,sizeof fg_fav);
  FR(i,F_N) {
    u16 *key=p.keys+u_fcmd(i);
    if(*key&FG_PIN)fg_fav[i/32]|=1u<<(i&31),*key&=~FG_PIN;
  }
  for(int i=first;i<UC_N;i++)if(p.keys[i])FR(j,LEN(u_keys))if(j!=i && p.keys[j]==p.keys[i])p.keys[i]=0;
  if(p.keys[UC_N+T_WIDTH]=='f') {
    u16 key=u_defaultkey(UC_N+T_WIDTH);
    FR(i,LEN(u_keys))if(p.keys[i]==key)key=0;
    p.keys[UC_N+T_WIDTH]=key;
  }
  FR(i, LEN(u_keys)) if ((p.keys[i] & 511) < K_F1 + 12 && p.keys[i] < 4096) u_keys[i] = p.keys[i];
  u_anim.depth=CL(p.depth,1,8),u_anim.zoom=.01f*CL(p.zoom,70,240),A.onion_side=CL(p.side,0,2),A.onion_alpha=p.alpha;
  if (PIXMODE != (p.o.mode == U_PIXEL)) u_pixelmode(p.o.mode == U_PIXEL);
  u_pressure(0,(Pressure){p.press,p.plo,p.phi}),u_pressure(1,p.force);
  FR(i,2) {
    Response r=p.curve[i];
    FR(j,4)if(!(pen_knot(r,j)<=pen_knot(r,j+1)))r=(Response){0};
    A.curve[i]=r;
  }
  dk_clear();
  if(size==(int)sizeof p)FR(i,2)FR(j,U_SIMPLE+1)if(dk_valid(&p.panels[i][j]))dk_saved[i][j]=p.panels[i][j];
  ui.o = p.o, A.snap = p.snap, A.stab = CL(p.stab, 0, 15), A.quality = CL(p.quality, 1, 100), A.taper=CL(p.taper,0,2), A.finger=CL(p.finger,0,2); return u_layout(), 1;
}
API(app_file) int app_file(const char *name, const u8 *d, int n) { if(*name!=1 && u_previewing())u_close(0); int r = strcmp(name, "\1ui") ? file_open(name, d, n) : u_restore(d, n); if (*name!=1 && r && i_opened) ui.gi = -1, ui.ng[0] = ui.ng[1] = 0, u_zoom(0); return ui.wake = 1, r; }

static void u_flush(void) {
  static Pref was; Pref p = u_pref(); ui.prefms = 0;
  if (memcmp(&p, &was, sizeof p)) was=p,p.o.ver|=UC_N<<16,host_store("ui",&p,sizeof p);
}
static void u_layout(void) {
  static const float scale[] = {1, 1.1f, 1.25f, 1.5f, 1.75f, 2};
  ui.k = MIN(MIN(4.f, ui.ds * scale[ui.o.scale]), MAX(ui.ds, MIN(ui.w / 320.f, ui.h / 270.f))), ui.reflow = 0;
  float w = ui.w / ui.k, h = ui.h / ui.k; ui.big = ui.o.touch == 1 || (!ui.o.touch && ui.touch) || MIN(w, h) < 480 || w < 600, ui.pad = ui.big && MIN(w, h) >= 600, ui.wide = w >= 850;
  ui.em = roundf((ui.big ? 14 : 13) * ui.k), ui.lw = MAX(1, (int)(ui.k + .25f)), ui.row=ui.big ? ui.o.density==1 ? 36:ui.o.density==2 ? 44:40 : ui.o.density==1 ? 17:ui.o.density==2 ? 22:19, ui.sheet = ui.big ? ui.sheet : 0, ui.fly = ui.big ? 0 : ui.fly, ui.nd = 0, u_add((R){0, 0, ui.w, ui.h}), ui.wake = 1;
}
API(app_resize) void app_resize(int w, int h, float scale) { u_focus=ui.edit,u_dropwindow(); ui.pop = 0, ui.w = w = MAX(w, 1), ui.h = h = MAX(h, 1), ui.ds = CL(scale, 1, 4), ui.s = (Surf){realloc(ui.s.p, (size_t)w * h * 4), w, h, {0, 0, w, h}}, u_layout(); }
API(app_init) void app_init(int w, int h, float scale) {
  ui.z = ui.fit = 1, ui.saved = ui.drag = ui.gi = -1, ui.ratio = ui.dopt = ui.aspect = 1, ui.o.ver = U_PREF;
  A = (App){.bucket=r_plain,.corner=16,.edge=2,.force=u_force,.phi=1, .style_alpha = 1, .style_fxcol = 0xff000000, .tool = T_PENCIL, .col = {0xff000000, ~0u}, .fill = {P_SOLID, {~0u, 0xffe8b04a}, ID}, .line = {P_SOLID, {0xff000000, 0xffe8b04a}, ID}, .width = 4, .sides = 5, .inner = .45f, .tsize = 48, .font=ui_face?UI_FONT:0, .tol = 32, .contig = 1, .loop = 1, .quality = 90, .press = 1};
  u_hue.c = 1, u_hue.h = .586f, u_hue.s = .8f, u_hue.mix[0] = HX(0x2a7fc9), u_hue.mix[1] = HX(0xffd34d), app_resize(w, h, scale), u_reset(), u_layout(), u_defaults(), doc_new(ui.big ? 900 : 1280, ui.big && h > w ? 1200 : 960), lib_init(); FR(i, 2) ui.seen[i] = ui.seen[i + 2] = A.col[i];
}
static void u_damage(void) {
  static int was[7], revision; int now[7] = {D.w, D.h, D.cur, D.f, (int)D.bg, A.play ? 0 : A.onion, r_tint()}, all = revision != r_rev || memcmp(was, now, sizeof was) != 0 || r_cw != D.w || r_ch != D.h, w = TW, h = TH; memcpy(was, now, sizeof was); M m = u_vm(); if (!all) r_flush();
  static int edits; if (!all && edits == r_edits) return; edits = r_edits;
  FR(y, all ? 1 : h) for (int x = 0, n; x < (all ? 1 : w); x += n) {
    n = 1; if (!all) { int on = r_dt[y * w + x]; while (x + n < w && r_dt[y * w + x + n] == on) n++; if (!on) continue; }
    R c = all ? (R){0, 0, D.w, D.h} : (R){x * TS, y * TS, (x + n) * TS, (y + 1) * TS}; V a = {1e9f, 1e9f}, b = {-1e9f, -1e9f}; u_changed(c), ui.fresh = 1;
    FR(i, 4) { V p = app(m, (V){i & 1 ? c.x1 : c.x0, i & 2 ? c.y1 : c.y0}); a = (V){MIN(a.x, p.x), MIN(a.y, p.y)}, b = (V){MAX(b.x, p.x), MAX(b.y, p.y)}; }
    int wx = A.wrap & 1, wy = A.wrap >> 1;
    for (int i = -wy; i <= wy; i++) for (int j = -wx; j <= wx; j++) {
      float dx = m.a * D.w * j + m.c * D.h * i, dy = m.b * D.w * j + m.d * D.h * i;
      u_add(isect(ui.cv, (R){(int)MAX(a.x + dx, -9) - 2, (int)MAX(a.y + dy, -9) - 2, (int)MIN(b.x + dx, 1e6f) + 3, (int)MIN(b.y + dy, 1e6f) + 3}));
    }
  }
  composite(), revision = r_rev;
}
API(app_frame) Frame *app_frame(double ms) {
  double dt = CL((ms - ui.ms) / 1e3, 0, .1); R all = {0}; ui.ms = ms;
  if (u_movewindow()) {
    FR(i,ui.nd) all=join(all,ui.dirty[i]);
    goto present;
  }
  if(u_surface(ui.dlg))U_SURF.tick();
  lib_tick(), ras_tick(dt), vec_tick(dt), u_tick(dt), autosave(ms);
  if (ui.touch && !ui.o.touch && ui.grab == IN_NONE && !ui.big) u_layout();
  int hover=ui.moved && ui.hot==U_CANVAS && !ui.wake && !ui.grab && !ui.fresh && !A.sensor && !ui.sheet && !ui.fly && !ui.pop && !ui.dlg && !ui.toastms && !ui.sizems && !ui.show;
  if (ui.moved) { float x = ui.x, y = ui.y; int was = ui.hot; ui.moved = 0, u_run(M_HIT, 0); if (ui.hot != was) ui.show = 0, ui.tipms = ui.hot==U_CANVAS || ui.big || ui.o.notips ? 0:ms+500; if (ui.grab == IN_UI) u_event(E_MOVE); else if (ui.pop == 1 || (ui.pop == 2 && ui.groups)) u_event(E_NONE); ui.lx = x, ui.ly = y, ui.wake = 1; }
  if (ui.menums && ms >= ui.menums) {
    ui.menums=0;
    if (ui.pop && ui.hot==ui.hoverid && ui.pmove<0) u_event(E_NONE); else ui.hoverid=0;
  }
  if (!ui.dlg && ui.big && ui.grab==IN_PAN && (ui.btn==6 || ui.btn==7) && ms-ui.down>550 && hypotf(ui.x-ui.px,ui.y-ui.py)<DP(6)) u_release(0),u_canvasmenu();
  if (ui.big && ui.grab==IN_UI && !ui.own && ms-ui.down>550 && hypotf(ui.x-ui.px,ui.y-ui.py)<DP(8)) {
    u_run(M_HIT,0),ui.act=0,ui.grab=IN_NONE,u_clickmenu();
    if (*ui.tip && !ui.pop && !ui.edit && !ui.o.notips && ms>=ui.toastms) toast(ui.tip);
  }
  if (ui.sizems && ms>=ui.sizems) ui.sizems=0,ui.wake=1;
  double *due[] = {&ui.tipms, &ui.toastms}; FR(i, 2) if (*due[i] && ms > *due[i]) *due[i] = 0, ui.show = !i, ui.wake = 1;
  if (ui.prefms && ms > ui.prefms && !ui.grab) u_flush();
  if (!r_refining && (D.sel || r_op.k == O_SEL) && ms >= ui.antms) ui.antms = (floor(ms / 120) + 1) * 120, ui.wake = 1;
  if (ui.wake) {
    ui.wake=0, ui.quick=ui.grab>IN_UI && ui.grab!=IN_SIZE && ui.nd==0;
    if(ui.dlg==DLG_FILL)u_fillpreview(ui.dv[0]);
    u_sync(),u_damage();
    if (hover && ui.hot==U_CANVAS && !ui.fresh && !ui.nd) ui.quick=2;
    if (ui.fresh && !ui.quick) { if (ms > ui.revms) ui.rev++, ui.fresh = 0, ui.revms = ms + (A.play ? 500 : 60); else ui.wake = 1; }
    ui.again = 0, u_run(M_HASH, 0); if (ui.again) u_run(M_HASH, 0); if (ui.held) ui.wake = 1;
  }
  FR(i, ui.nd) {
    ui.dr = ui.dirty[i], all = join(all, ui.dr);
    R x = isect(ui.cv, ui.dr); ui.quick = !ui.sheet && !(ui.o.hide & HIDE_ALL) && !ui.fly && !ui.pop && !ui.dlg && !ui.toastms && !ui.show && !memcmp(&x, &ui.dr, sizeof x) && !dk_overlap(ui.dr) && !dk.moving;
    u_run(M_DRAW, 0);
  }
present:
  ui.quick = 0;
  if (empty(all) && ui.expose) all = (R){0, 0, 1, 1};
  ui.out = (Frame){ui.s.p, ui.w, ui.h, all, ui.cur, ui.edit || ui.bind || u_typing(), ui.nd, ui.dirty}, ui.nd = ui.expose = 0; return &ui.out;
}
