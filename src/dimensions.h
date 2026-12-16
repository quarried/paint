static int dm_size(u64 w,u64 h) {
  return !w || !h ? 0 : w>IMG_MAX || h>IMG_MAX || w*h>PIX_MAX ? -1 : (int)(w|h<<16);
}
static int dm_max(int a,int b) {
  if (a<0 || b<0) return -1;
  return (a&65535)*(a>>16)>(b&65535)*(b>>16)?a:b;
}
static u64 dm_long(const u8 *p,int be) {
  return (u64)i2_word(p+(be?0:4),4,be)<<32 | i2_word(p+be*4,4,be);
}
static int dm_tiff(const u8 *p,int n) {
  int be=*p=='M',v=i2_word(p+2,2,be),big=v==43,k=big?8:2,size=big?20:12;
  if (big?(n<16 || i2_word(p+4,2,be)!=8):v!=42) return 0;
  u64 off=big?dm_long(p+8,be):i2_word(p+4,4,be);
  if (off<8 || off>(u32)(n-k)) return 0;
  u64 count=big?dm_long(p+off,be):i2_word(p+off,2,be),a[2]={0};
  if (count>65536 || count>(n-off-k)/size) return 0;
  const u8 *e=p+off+k;
  for (int i=0;i<(int)count;i++,e+=size) {
    int id=i2_word(e,2,be)-256,typ=i2_word(e+2,2,be);
    if ((u32)id>1 || (big?dm_long(e+4,be):i2_word(e+4,4,be))!=1) continue;
    const u8 *q=e+(big?12:8);
    a[id]=typ==1?*q:typ==3?i2_word(q,2,be):typ==4?i2_word(q,4,be):big && typ==16?dm_long(q,be):0;
    if (a[0] && a[1]) return dm_size(a[0],a[1]);
  }
  return 0;
}
static int dm_jpeg(Rd r) {
  r.i=2;
  while (r.i<r.n && rd8(&r)==255) {
    int tag; do tag=rd8(&r); while (tag==255);
    if (tag==0xd9 || tag==0xda || !tag) break;
    if (tag==1 || (tag&248)==208) continue;
    int n=rd16b(&r)-2; const u8 *s=rdn(&r,n); if (!s) break;
    if (n>=6 && (tag==0xf7 || (tag>=192 && tag<208 && tag!=196 && tag!=200 && tag!=204)))
      return dm_size(i2_word(s+3,2,1),i2_word(s+1,2,1));
  }
  return 0;
}
static int dm_webp(Rd r) {
  r.i=12;
  while (r.i<=r.n-8) {
    const u8 *id=rdn(&r,4); u32 n=rd32(&r);
    if (n>(u32)(r.n-r.i)) break;
    const u8 *s=rdn(&r,n);
    if (n>=10 && !memcmp(id,"VP8X",4)) return dm_size((z_word(s+3)>>8)+1,(z_word(s+6)>>8)+1);
    if (n>=10 && !memcmp(id,"VP8 ",4) && !memcmp(s+3,"\x9d\x01\x2a",3)) return dm_size(i2_word(s+6,2,0)&16383,i2_word(s+8,2,0)&16383);
    if (n>=5 && !memcmp(id,"VP8L",4) && *s==47) {
      u32 v=z_word(s+1); return dm_size((v&16383)+1,((v>>14)&16383)+1);
    }
    r.i+=n&1;
  }
  return 0;
}
static Rd dm_box(Rd *r,const char *name) {
  for (int i=0;i<65536 && r->i<=r->n-8;i++) {
    int at=r->i; u64 len=rd32b(r); const u8 *id=rdn(r,4);
    if (!len) len=r->n-at;
    else if (len==1) { const u8 *s=rdn(r,8); if (!s) break; len=dm_long(s,1); }
    if (len<(u32)(r->i-at) || len>(u32)(r->n-at)) break;
    int n=(int)len-(r->i-at); const u8 *p=rdn(r,n);
    if (!name || !memcmp(id,name,4)) return (Rd){p,n};
  }
  return (Rd){0};
}
static Rd dm_get(Rd r,const char *name) { return dm_box(&r,name); }
static int dm_heif(Rd r) {
  Rd meta=dm_get(r,"meta"); meta.i=4;
  Rd primary=dm_get(meta,"pitm"),props=dm_get(meta,"iprp"),list=dm_get(props,"ipco");
  if (primary.n<6 || !list.p) return 0;
  primary.i=4; u32 id=primary.p[0]?rd32b(&primary):rd16b(&primary);
  u16 indices[256]; int num=0;
  for (Rd a; !num && (a=dm_box(&props,"ipma")).p;) {
    u32 flags=rd32b(&a),entries=rd32b(&a);
    if (entries>65536) return 0;
    for (u32 i=0;!num && !a.err && i<entries;i++) {
      u32 key=flags>>24?rd32b(&a):rd16b(&a); int n=rd8(&a);
      if (key!=id) rdn(&a,n*(1+(flags&1)));
      else FR(j,n) indices[num++]=flags&1?rd16b(&a)&32767:rd8(&a)&127;
    }
    if (a.err) return 0;
  }
  for (int i=1;num && i<=32767 && list.i<=list.n-8;i++) {
    const u8 *tag=list.p+list.i+4;
    Rd d=dm_box(&list,0); if (!d.p) break;
    if (d.n>=12 && !memcmp(tag,"ispe",4)) FR(j,num) if (indices[j]==i)
      return dm_size(i2_word(d.p+4,4,1),i2_word(d.p+8,4,1));
  }
  return 0;
}
static u32 dm_jxl_side(z_in *s,int small) {
  static const u8 sizes[]={9,13,18,30};
  return small ? 8*(i2_bits(s,5)+1) : i2_bits(s,sizes[i2_bits(s,2)])+1;
}
static int dm_jxl(Rd r) {
  u8 header[11];
  if (r.n>=12 && !memcmp(r.p+4,"JXL \r\n\207\n",8)) {
    Rd stream=dm_get(r,"jxlc");
    if (!stream.p) {
      int len=0; Rd part;
      while (len<11 && (part=dm_box(&r,"jxlp")).n>=4) {
        int n=MIN(11-len,part.n-4); memcpy(header+len,part.p+4,n),len+=n;
      }
      stream=(Rd){header,len};
    }
    r=stream;
  }
  if (r.n<4 || r.p[0]!=255 || r.p[1]!=10) return 0;
  static const u8 mul[]={0,1,6,4,3,16,5,2},div[]={1,1,5,3,2,9,4,1};
  z_in s={r.p,r.n,2}; int small=i2_bits(&s,1);
  u64 h=dm_jxl_side(&s,small); int ratio=i2_bits(&s,3);
  u64 w=ratio?h*mul[ratio]/div[ratio]:dm_jxl_side(&s,small);
  return s.pad>s.c?0:dm_size(w,h);
}
static int dm_boxes(const u8 *p,int n) {
  if (n>=24 && !memcmp(p,"\211PNG\r\n\032\n\0\0\0\rIHDR",16)) return dm_size(i2_word(p+16,4,1),i2_word(p+20,4,1));
  if (n>=12 && !memcmp(p+4,"jP  \r\n\207\n",8)) {
    Rd r={p,n},h=dm_get(dm_get(r,"jp2h"),"ihdr");
    if (h.n>=8) return dm_size(i2_word(h.p+4,4,1),i2_word(h.p,4,1));
    r=dm_get(r,"jp2c"),p=r.p,n=r.n;
  }
  if (n>=24 && !memcmp(p,"\377O\377Q",4)) {
    u32 w=i2_word(p+8,4,1),h=i2_word(p+12,4,1),x=i2_word(p+16,4,1),y=i2_word(p+20,4,1);
    return w>x && h>y ? dm_size(w-x,h-y) : 0;
  }
  return 0;
}
static int dm_bitmap(const u8 *p,int n,int icon) {
  if (n<12) return 0;
  u32 size=z_word(p),w=z_word(p+4),h=z_word(p+8);
  if (size==12) w=i2_word(p+4,2,0),h=i2_word(p+6,2,0);
  else if (size<40 || size>(u32)n) return 0;
  if (h>>31) h=0u-h;
  return dm_size(w,h>>icon);
}
static int dm_icons(const u8 *p,int n) {
  int best=0;
  if (!memcmp(p,"icns",4)) {
    u32 size=i2_word(p+4,4,1);
    if (size>(u32)n) return 0;
    for (u32 i=8;i+8<=size;) {
      const u8 *s=p+i; u32 len=i2_word(s+4,4,1); if (len<8 || len>size-i) break;
      int q=dm_boxes(s+8,len-8);
      if (!q) {
        static const u8 side[]={16,32,48,128,16,32,18,16,32,64};
        FR(j,LEN(side)) if (!memcmp(s,&"is32il32ih32it32ic04ic05icsbicp4icp5icp6"[j*4],4)) q=dm_size(side[j],side[j]);
      }
      best=dm_max(q,best),i+=len;
    }
  } else {
    int count=i2_word(p+4,2,0); if (count>(n-6)/16) return 0;
    FR(i,count) {
      const u8 *a=p+6+i*16; u32 off=z_word(a+12),len=z_word(a+8);
      if (off>(u32)n || len>n-off) return 0;
      int q=dm_boxes(p+off,len);
      best=dm_max(best,q?q:dm_bitmap(p+off,len,1));
    }
  }
  return best;
}
static int dm_read(const u8 *p,int n) {
  if (!p || n<12) return 0;
  if (p[0]==255 && p[1]==216) return dm_jpeg((Rd){p,n});
  if ((p[0]==255 && p[1]==10) || !memcmp(p+4,"JXL \r\n\207\n",8)) return dm_jxl((Rd){p,n});
  if (!memcmp(p+4,"ftyp",4)) return dm_heif((Rd){p,n});
  if (!memcmp(p,"RIFF",4) && !memcmp(p+8,"WEBP",4)) return dm_webp((Rd){p,n});
  if (!memcmp(p,"GIF87a",6) || !memcmp(p,"GIF89a",6)) return dm_size(i2_word(p+6,2,0),i2_word(p+8,2,0));
  if (!memcmp(p,"II",2) || !memcmp(p,"MM",2)) return dm_tiff(p,n);
  if (n>=26 && !memcmp(p,"BM",2)) return dm_bitmap(p+14,n-14,0);
  if (n>=26 && !memcmp(p+n-18,"TRUEVISION-XFILE.",18)) return dm_size(i2_word(p+12,2,0),i2_word(p+14,2,0));
  if (!memcmp(p,"icns",4) || z_word(p)==65536 || z_word(p)==131072) return dm_icons(p,n);
  if (!memcmp(p,"qoif",4)) return dm_size(i2_word(p+4,4,1),i2_word(p+8,4,1));
  if (n>=22 && !memcmp(p,"gimp xcf ",9)) return dm_size(i2_word(p+14,4,1),i2_word(p+18,4,1));
  if (n>=26 && !memcmp(p,"8BPS",4)) return dm_size(i2_word(p+18,4,1),i2_word(p+14,4,1));
  if (n>=128 && p[0]==10 && p[1]<=5 && p[2]<=1 && p[3] && p[3]<=8 && p[65] && p[65]<=4) {
    int w=i2_word(p+8,2,0)-i2_word(p+4,2,0)+1,h=i2_word(p+10,2,0)-i2_word(p+6,2,0)+1;
    return w>0 && h>0?dm_size(w,h):0;
  }
  if (p[0]=='P' && p[1]>='1' && p[1]<='6' && p[2]<=32) {
    Rd r={p,n,2}; int w=i2_num(&r),h=i2_num(&r);
    return r.err?0:dm_size(w,h);
  }
  if (n>=16 && !memcmp(p,"farbfeld",8)) return dm_size(i2_word(p+8,4,1),i2_word(p+12,4,1));
  return dm_boxes(p,n);
}
static int image_dimensions(const u8 *p,int n,int *w,int *h) {
  int dim=dm_read(p,n);
  *w=dim>0?dim&65535:0,*h=dim>0?dim>>16:0;
  return dim>0?1:dim;
}
