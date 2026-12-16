#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H
#include <hb-ft.h>
#include <hb-ot.h>
#ifdef PTM_BIDI
#include <fribidi.h>
#endif

enum { HL_FLAGS=FT_LOAD_NO_HINTING|FT_LOAD_NO_BITMAP|FT_LOAD_NO_AUTOHINT };
typedef struct { FT_Face face; hb_font_t *font; float scale; int ascii; } HLFont;
static struct {
  FT_Library lib; hb_buffer_t *buf; int users;
#ifdef PTM_FC
  struct { HLFont *f; int style; hb_script_t script; u32 used; } alt[8];
  u32 turn,miss[32];
#endif
} hl;
static void hl_close(HLFont *f) {
  if (!f) return;
  if (f->font) hb_font_destroy(f->font);
  if (f->face) FT_Done_Face(f->face);
  free(f);
}
static HLFont *hl_open(const char *path,int index) {
  if (!path || !*path || index<0) return 0;
  HLFont *f=calloc(1,sizeof *f);
  if (!f || FT_New_Face(hl.lib,path,index,&f->face)) goto fail;
  int units=f->face->units_per_EM;
  if (!FT_IS_SCALABLE(f->face) || !units || FT_Set_Pixel_Sizes(f->face,0,units)) goto fail;
  f->font=hb_ft_font_create_referenced(f->face);
  if (!f->font || f->font==hb_font_get_empty()) goto fail;
  hb_ft_font_set_load_flags(f->font,HL_FLAGS);
  f->ascii=1;
#ifdef PTM_FC
  for (int i=32;i<127;i++) if (!FT_Get_Char_Index(f->face,i)) { f->ascii=0;break; }
#endif
  return f->scale=1.f/(64*units),f;
fail:
  return hl_close(f),(void *)0;
}
static void hl_end(void) {
#ifdef PTM_FC
  FR(i,LEN(hl.alt)) hl_close(hl.alt[i].f);
#endif
  if (hl.buf) hb_buffer_destroy(hl.buf);
  FT_Done_FreeType(hl.lib),memset(&hl,0,sizeof hl);
}
static void *h_faceopen(const Face *v) {
  if (!v) return 0;
  if (!hl.users) {
    if (FT_Init_FreeType(&hl.lib)) return 0;
    hl.buf=hb_buffer_create();
    if (!hl.buf || !hb_buffer_allocation_successful(hl.buf)) return hl_end(),(void *)0;
  }
  HLFont *f=hl_open(v->path,v->face);
  if (f) hl.users++;
  else if (!hl.users) hl_end();
  return f;
}
static void h_faceclose(void *face) {
  if (!face) return;
  hl_close(face);
  if (!--hl.users) hl_end();
}
#ifdef PTM_FC
static HLFont *hl_alt(HLFont *f,u32 c,hb_script_t script,int *budget) {
  if (c<32 || FT_Get_Char_Index(f->face,c) || hl.miss[c%LEN(hl.miss)]==c) return f;
  int style=f->face->style_flags&3,slot=-1;
  FR(i,LEN(hl.alt)) {
    HLFont *a=hl.alt[i].f;
    if (a && hl.alt[i].style==style && hl.alt[i].script==script && FT_Get_Char_Index(a->face,c)) return hl.alt[i].used=hl.turn,a;
    if (!a || (hl.alt[i].used!=hl.turn && (slot<0 || hl.alt[i].used<hl.alt[slot].used))) slot=i;
  }
  if (slot<0 || !*budget) return f;
  --*budget;
  FcCharSet *set=FcCharSetCreate();
  FcPattern *p=FcPatternCreate();
  HLFont *a=0;
  if (p && set && FcCharSetAddChar(set,c) && FcPatternAddCharSet(p,FC_CHARSET,set)) {
    FcPatternAddBool(p,FC_OUTLINE,FcTrue);
    FcPatternAddInteger(p,FC_WEIGHT,style&FT_STYLE_FLAG_BOLD?FC_WEIGHT_BOLD:FC_WEIGHT_NORMAL);
    FcPatternAddInteger(p,FC_SLANT,style&FT_STYLE_FLAG_ITALIC?FC_SLANT_ITALIC:FC_SLANT_ROMAN);
    FcConfigSubstitute(0,p,FcMatchPattern),FcDefaultSubstitute(p);
    FcResult result;
    FcPattern *q=FcFontMatch(0,p,&result);
    if (q) {
      FcCharSet *known; int index=0;
      FcPatternGetInteger(q,FC_INDEX,0,&index);
      if (FcPatternGetCharSet(q,FC_CHARSET,0,&known)==FcResultMatch && FcCharSetHasChar(known,c))
        a=hl_open(h_fc(q,FC_FILE),index);
      FcPatternDestroy(q);
    }
  }
  if (p) FcPatternDestroy(p);
  if (set) FcCharSetDestroy(set);
  if (!a) return hl.miss[c%LEN(hl.miss)]=c,f;
  hl_close(hl.alt[slot].f);
  return hl.alt[slot].f=a,hl.alt[slot].style=style,hl.alt[slot].script=script,hl.alt[slot].used=hl.turn,a;
}
#endif
typedef struct { TPath t; float x,y,k; } HLPath;
static V hl_pt(HLPath *d,const FT_Vector *v) { return (V){d->x+v->x*d->k,d->y-v->y*d->k}; }
static int hl_move(const FT_Vector *v,void *p) {
  HLPath *d=p;
  return t_closepath(&d->t),t_move(&d->t,hl_pt(d,v)),d->t.fail;
}
static int hl_line(const FT_Vector *v,void *p) {
  HLPath *d=p;
  return t_lineto(&d->t,hl_pt(d,v)),d->t.fail;
}
static int hl_quad(const FT_Vector *a,const FT_Vector *v,void *p) {
  HLPath *d=p;
  return t_quadto(&d->t,hl_pt(d,a),hl_pt(d,v)),d->t.fail;
}
static int hl_cube(const FT_Vector *a,const FT_Vector *b,const FT_Vector *v,void *p) {
  HLPath *d=p;
  return t_cubicto(&d->t,hl_pt(d,a),hl_pt(d,b),hl_pt(d,v)),d->t.fail;
}
static int hl_glyph(HLFont *f,Shape *s,u32 id,float x,float y) {
  static const FT_Outline_Funcs fn={hl_move,hl_line,hl_quad,hl_cube,0,0};
  if (FT_Load_Glyph(f->face,id,HL_FLAGS) || f->face->glyph->format!=FT_GLYPH_FORMAT_OUTLINE) return 0;
  HLPath d={{.s=s,.first=s->nn},x,y,f->scale};
  if (FT_Outline_Decompose(&f->face->glyph->outline,&fn,&d)) return 0;
  return t_closepath(&d.t),!d.t.fail;
}
typedef struct { int a,b,level; hb_script_t script; HLFont *font; } HLRun;
static int hl_base(u32 c) {
  hb_unicode_general_category_t k=hb_unicode_general_category(hb_unicode_funcs_get_default(),c);
  return k!=HB_UNICODE_GENERAL_CATEGORY_FORMAT && k!=HB_UNICODE_GENERAL_CATEGORY_NON_SPACING_MARK &&
    k!=HB_UNICODE_GENERAL_CATEGORY_ENCLOSING_MARK && k!=HB_UNICODE_GENERAL_CATEGORY_SPACING_MARK;
}
static int hl_runs(HLRun *r,u32 *cp,int n,HLFont *f) {
#ifdef PTM_FC
  int budget=LEN(hl.alt);
  hl.turn++;
#endif
  int m=0,high=0;
#ifdef PTM_BIDI
  FriBidiParType base=FRIBIDI_PAR_ON;
  FriBidiLevel *level=(FriBidiLevel *)(cp+n);
  if (!fribidi_log2vis(cp,n,&base,0,0,0,level)) return 0;
#else
  int base=-1;
#endif
  FR(i,n) {
    hb_script_t s=hb_unicode_script(hb_unicode_funcs_get_default(),cp[i]);
    if (s==HB_SCRIPT_COMMON || s==HB_SCRIPT_INHERITED || s==HB_SCRIPT_UNKNOWN) s=0;
#ifdef PTM_BIDI
    int l=level[i];
#else
    int l=m?r[m-1].level:0;
    if (s) {
      int rtl=hb_script_get_horizontal_direction(s)==HB_DIRECTION_RTL;
      if (base<0) base=rtl;
      l=rtl?1:base*2;
    } else if (l && hb_unicode_general_category(hb_unicode_funcs_get_default(),cp[i])==HB_UNICODE_GENERAL_CATEGORY_DECIMAL_NUMBER) l=2;
#endif
    HLFont *g=f;
#ifdef PTM_FC
    g=m&&!hl_base(cp[i])?r[m-1].font:hl_alt(f,cp[i],s?s:m?r[m-1].script:0,&budget);
#endif
    if (!m || r[m-1].font!=g || r[m-1].level!=l || (s && r[m-1].script && s!=r[m-1].script)) r[m++]=(HLRun){i,i,l,s,g};
    if (s) r[m-1].script=s;
    r[m-1].b=i+1,high=MAX(high,l);
  }
  for (;high;high--) for (int i=0;i<m;) {
    if (r[i].level<high) { i++; continue; }
    int j=i;
    while (i<m && r[i].level>=high) i++;
    for (int k=i-1;j<k;j++,k--) { HLRun t=r[k];r[k]=r[j],r[j]=t; }
  }
  return m;
}
static void hl_carets(HLFont *f,TChar *ch,u32 *cp,int a,int b,int rtl,u32 gid,int single,float x,float advance) {
  int count=1;
  for (int i=a+1;i<b;i++) count+=!cp||hl_base(cp[i]);
  hb_position_t pos[16]; unsigned n=count-1;
  int real=n && n<=LEN(pos) && single && hb_ot_layout_get_ligature_carets(f->font,HB_DIRECTION_LTR,gid,0,&n,pos)==(u32)count-1 && n==(u32)count-1;
  for (int i=a,k=0;i<b;i++) {
    if (i>a) k+=!cp||hl_base(cp[i]);
    int j=rtl?count-k:k;
    float t=real && j && j<count?pos[j-1]*f->scale:advance*j/count;
    ch[i].x=x+t,ch[i].id=gid;
  }
}
static int h_faceline(void *face,const char *p,int len,float track,int align,float y,TChar *ch,Shape *out,float *width) {
  static const hb_feature_t spaced[]={{HB_TAG('l','i','g','a'),0,0,~0u},{HB_TAG('c','l','i','g'),0,0,~0u}};
  HLFont *f=face;
  if (!f || !p || (u32)len>T_MAX || !isfinite(track+y)) return -1;
  hb_buffer_t *b=hl.buf;
  hb_buffer_reset(b),hb_buffer_add_utf8(b,p,len,0,len);
  unsigned n; hb_glyph_info_t *info=hb_buffer_get_glyph_infos(b,&n);
  if (!hb_buffer_allocation_successful(b) || n>(u32)len) return -1;
  *width=0,ch[n]=(TChar){len,0,0};
  if (!n) return 0;
  HLRun latin={0,n,0,HB_SCRIPT_LATIN,f},*runs=&latin;
  int m=1,start=out?out->nn:0,ink=0;
  u32 *cp=0;
  if (n==(u32)len && f->ascii) {
    FR(i,len) ch[i]=(TChar){i,0,0};
  } else {
    runs=malloc(n*(sizeof(HLRun)+sizeof(u32)+1));
    if (!runs) return -1;
    cp=(u32 *)(runs+n);
    FR(i,(int)n) cp[i]=info[i].codepoint,ch[i]=(TChar){info[i].cluster,0,0};
    m=hl_runs(runs,cp,n,f);
  }
  float x=0;
  if (!m) goto fail;
  FR(j,m) {
    HLRun r=runs[j]; int rtl=r.level&1;f=r.font;
    if (cp) hb_buffer_reset(b),hb_buffer_add_utf32(b,cp,n,r.a,r.b-r.a);
    hb_buffer_set_direction(b,rtl?HB_DIRECTION_RTL:HB_DIRECTION_LTR);
    if (r.script) hb_buffer_set_script(b,r.script);
    hb_buffer_guess_segment_properties(b);
    if (!hb_shape_full(f->font,b,spaced,track?LEN(spaced):0,0) || !hb_buffer_allocation_successful(b)) goto fail;
    unsigned ng;
    info=hb_buffer_get_glyph_infos(b,&ng);
    hb_glyph_position_t *pos=hb_buffer_get_glyph_positions(b,0);
    if (!ng || ng>65536 || !pos || !info) goto fail;
    for (int i=0,prev=r.b;i<(int)ng;) {
      int first=i,a=info[i].cluster;
      float advance=0;
      do advance+=pos[i++].x_advance*f->scale; while (i<(int)ng && (int)info[i].cluster==a);
      int end=rtl?prev:i<(int)ng?(int)info[i].cluster:r.b;
      if (a<r.a || end<=a || end>r.b) goto fail;
      if (advance && ink) x+=track;
      ink|=advance!=0;
      hl_carets(f,ch,cp,a,end,rtl,info[first].codepoint,i==first+1,x,advance);
      if (end==(int)n) ch[n].x=x+(rtl?0:advance);
      float u=x;
      if (out) for (int k=first;k<i;k++) {
        if (!hl_glyph(f,out,info[k].codepoint,u+pos[k].x_offset*f->scale,y-pos[k].y_offset*f->scale)) goto fail;
        u+=pos[k].x_advance*f->scale;
      }
      x+=advance,prev=a;
    }
  }
  *width=x;
  if (align) {
    float shift=x*align*.5f;
    FR(i,(int)n+1) ch[i].x-=shift;
    if (out) for (int i=start;i<out->nn;i++) out->n[i].x-=shift;
  }
  if (cp) free(runs);
  return n;
fail:
  if (out) out->nn=start;
  if (cp) free(runs);
  return -1;
}
