enum { ID_NONE,ID_PACKAGE,ID_PNG,ID_JPEG,ID_GIF,ID_RIFF,ID_PSD,ID_TIFF,ID_SVG,ID_ARCHIVE,ID_PDF };
static int i_kind(const Fmt *f) {
  if (!f || !f->save || !(f->flags&(FM_PROJECT|FM_VECTOR|FM_ANIM|FM_IMAGE)) || f==project_fmts) return 0;
  const char *e=f->ext;
  if (!strcmp(e,"png") || !strncmp(e,"apng ",5)) return ID_PNG;
  if (!strncmp(e,"jpg ",4)) return ID_JPEG;
  if (!strcmp(e,"gif")) return ID_GIF;
  if (!strcmp(e,"webp") || !strcmp(e,"avi") || !strcmp(e,"ani")) return ID_RIFF;
  if (!strcmp(e,"psd") || !strcmp(e,"psb")) return ID_PSD;
  if (!strncmp(e,"tif ",4)) return ID_TIFF;
  if (!strncmp(e,"svg",3)) return ID_SVG;
  if (!strcmp(e,"odg") || !strcmp(e,"odp") || !strcmp(e,"ora") || !strcmp(e,"kra") || !strcmp(e,"zip") || !strcmp(e,"procreate")) return ID_ARCHIVE;
  if (!strcmp(e,"pdf")) return ID_PDF;
  return ID_PACKAGE;
}
static int fmt_bundle(const Fmt *f) {
  int k=i_kind(f);
  return k==ID_PACKAGE?2:!!k;
}
static const char *fmt_info(const Fmt *f) {
  if (f==project_fmts) return "Full editable project";
  const char *e=f->ext;
  if (!strcmp(e,"pdf") || !strcmp(e,"odg") || !strcmp(e,"odp") || !strcmp(e,"fodg")) return "Document pages";
  if (!strcmp(e,"ai")) return "Legacy paths and layers";
  if (!strcmp(e,"clip")) return "Raster layers and masks";
  if(!strcmp(e,"pat"))return "Pattern tile";
  if(!strcmp(e,"brushset") || !strcmp(e,"bundle"))return "Brush set";
  if(!strcmp(e,"ptset"))return "Preset set";
  if (f->flags&FM_BRUSH) return f->save?"Brush preset":"Import presets";
  if (f->flags&FM_PALETTE) return f->save?"Palette":"Import colours";
  if (f->flags&FM_FONT) return "Import typeface";
  if (f->flags&FM_VECTOR) return "Paths and pixels";
  if (f->flags&FM_ANIM) return !strcmp(e,"png")?"Frames on a grid":!strcmp(e,"zip")?"One PNG per frame":"Rendered frames";
  if (f->flags&FM_PROJECT) return !strncmp(e,"aseprite",8)?"Layers and frames":!strncmp(e,"sai",3)?"SAI layers":"Layered image";
  if (!strncmp(e,"jpg",3)) return "Lossy, opaque";
  if (!strcmp(e,"gif")) return "Up to 256 colours";
  return f->flags&FM_IMAGE?"Current frame":"";
}
static int i_blob(const u8 *p,int n,const u8 *left,int l,const u8 *right,int r) {
  if (n<69 || memcmp(p,"PTM1",4) || crc(left,l)!=i2_word(p+4,4,0) ||
      crc(right,r)!=i2_word(p+8,4,0) || crc(p+16,n-16)!=i2_word(p+12,4,0)) return 0;
  return j_take(p+16,n-16,0);
}
static const char i_tag[]="<metadata id=\"PaintV1\">";
static int i_svg(const char *s,int n) {
  if (as_image() || n<140 || memcmp(s,"<svg ",5)) return 0;
  const char *p=memchr(s,'\n',MIN(n,2048));
  if (!p || s+n-(++p)<120 || (memcmp(p,i_tag,sizeof i_tag-1) && memcmp(p,"<metadata id=\"" PREVIOUS_NAME "\">",sizeof i_tag-1))) return 0;
  const char *a=p+sizeof i_tag-1,*e=memchr(a,'<',s+n-a);
  if (!e || s+n-e<12 || memcmp(e,"</metadata>\n",12)) return 0;
  int l=(int)(e-a);
  u8 *d=malloc(l);if (!d)return 0;
  int k=j_un64(a,l,d,l),ok=i_blob(d,k,(const u8*)s,(int)(p-s),(const u8*)e+12,(int)(s+n-e-12));
  return free(d),ok;
}
static int i_jpeg(const u8 *p,int n) {
  int k=2;
  if (n>6 && p[2]==255 && p[3]==224) k+=2+i2_word(p+4,2,1);
  return k;
}
static int i_gif(const u8 *p) { return 13+(p[10]&128 ? 6<<(p[10]&7) : 0); }
static int i_psd(const u8 *p) { return 34+(int)MIN(MEM_MAX,i2_word(p+26,4,1)); }
static int i_embedded(const u8 *p,int n) {
  if (n<100 || as_image() || i_mode==6) return 0;
  if (!memcmp(p,"\211PNG\r\n\032\n",8) && !memcmp(p+37,"ptMP",4)) {
    u32 len=i2_word(p+33,4,1);
    if (len<=(u32)n-45) return i_blob(p+41,len,p,33,p+45+len,n-45-len);
  } else if (!memcmp(p,"RIFF",4) && i2_word(p+4,4,0)==(u32)n-8) {
    for (int i=12;i<=n-8;) {
      u32 l=i2_word(p+i+4,4,0);if (l>(u32)(n-i-8)) break;
      int end=i+8+l+(l&1);
      if (end==n && !memcmp(p+i,"PTMP",4)) return i_blob(p+i+8,l,p+8,i-8,0,0);
      i=end;
    }
  } else if (!memcmp(p,"8BPS",4)) {
    int i=i_psd(p);
    if (i<=n-20 && !memcmp(p+i,"8BIM\23\170\5Paint",12)) {
      u32 l=i2_word(p+i+12,4,1);
      if (l<=(u32)(n-i-17)) {
        int end=i+16+l+(l&1);
        return i_blob(p+i+16,l,p,i-4,p+end,n-end);
      }
    }
  } else if (!memcmp(p,"MM\0*",4)) {
    u32 i=i2_word(p+4,4,1);
    if (i<8 || i>(u32)n-18) return 0;
    int entries=i2_word(p+i,2,1),m=12*entries;
    if (!entries || i+m+6!=(u32)n) return 0;
    const u8 *q=p+i+m-10;
    if (memcmp(q,"\xfd\xe8\0\7",4)) return 0;
    u32 l=i2_word(q+4,4,1),off=i2_word(q+8,4,1);
    if (off>=8 && off<=i && l<=i-off && off+l+(l&1)==i)
      return i_blob(p+off,l,p+8,off-8,p+i,m-10);
  } else if (!memcmp(p,"PK\3\4",4) && (!memcmp(p+n-12,"Paint/v1",8)||!memcmp(p+n-12,PREVIOUS_NAME "1",8)) &&
      i2_word(p+n-14,2,0)==12 && !memcmp(p+n-34,"PK\5\6",4) && crc(p,n-14)==i2_word(p+n-4,4,0)) {
    Rd d=z_dir(p,n-12),r;char name[256];int m;
    while (z_entry(&d,n-12,name,&r,&m)) if (!m && r.p && i_ext("paint ptm",name)) return j_take(r.p,r.n,0);
  } else if (!memcmp(p,"\xff\xd8",2) || !memcmp(p,"GIF89a",6)) {
    int gif=*p=='G',at=gif?i_gif(p):i_jpeg(p,n);
    if (at>n-18) return 0;
    Rd r={p,n,at};Buf b={0};
    if (gif) {
      if (memcmp(p+at,"\x21\xff\x0bPAINTAPP001",14) && memcmp(p+at,"\x21\xff\x0bPAINTTM1001",14)) return 0;
      r.i+=14;
      for(int l;(l=rd8(&r));) { const u8 *d=rdn(&r,l); if (!d)break; put(&b,d,l); }
    } else {
      for(int j=0;r.i<=n-16 && !memcmp(p+r.i,"\xff\xef",2) && (!memcmp(p+r.i+4,"Paint/1",8)||!memcmp(p+r.i+4,PREVIOUS_NAME,8));j++){
        r.i+=2;int l=rd16b(&r)-14;
        r.i+=8;
        if (rd32(&r)!=(u32)j || l<1) { r.err=1;break; }
        const u8 *d=rdn(&r,l);if (!d)break;put(&b,d,l);
      }
    }
    int ok=!r.err && b.cap>=0 && i_blob(b.p,b.n,p,at,p+r.i,n-r.i);
    return free(b.p),ok;
  }
  return 0;
}
static int i_package(Buf *b,const Buf *src,char *name,int zip) {
  Zip z={0};
  if (zip) {
    Rd d=z_dir(b->p,b->n);
    if (!d.p || d.n>b->n-22) return 0;
    z.n=i2_word(b->p+d.n+10,2,0);
    put(&z.dir,b->p+d.i,d.n-d.i),z.b=*b,z.b.n=d.i;
    zip_add(&z,PROJECT_PATH,src->p,src->n,1);
  } else {
    char key[128]; i_stem(key,119,name);strcat(key,".paint");
    zip_add(&z,name,b->p,b->n,1),zip_add(&z,key,src->p,src->n,1);
    strcpy(strrchr(name,'.'),".zip");
    free(b->p);
  }
  zip_end(&z);
  *b=z.b;
  if (b->cap<0 || b->n<22) return 0;
  b->n-=2;
  u32 sum=crc(b->p,b->n);
  put16(b,12),put(b,"Paint/v1",8),put32(b,sum);
  return b->cap>=0;
}
static int i_attach(Buf *b,const Fmt *f,char *name) {
  int kind=i_kind(f);
  if (!A.embed || !kind || kind==ID_PDF) return 1;
  if (!j_begin(256)) return 0;
  while (j_step(1<<20)) {}
  if (j_error) return 0;
  Buf src=j_old.b;
  if (kind==ID_PACKAGE || kind==ID_ARCHIVE) return i_package(b,&src,name,kind==ID_ARCHIVE);
  u8 *p=b->p;
  int n=b->n,at=n,start=0,skip=0,end=n,tail=0,len=src.n+16,ifd=0,tags=0;
  Buf part={0};
  if (kind==ID_PNG) at=33;
  if (kind==ID_JPEG) at=i_jpeg(p,n);
  if (kind==ID_GIF) at=i_gif(p),memcpy(p,"GIF89a",6);
  if (kind==ID_SVG) { const u8 *q=memchr(p,'\n',n);if (!q)return 0;at=(int)(q-p)+1; }
  if (kind==ID_RIFF) start=8;
  if (kind==ID_PSD) at=i_psd(p),skip=4;
  if (kind==ID_TIFF) {
    ifd=i2_word(p+4,4,1);
    if (ifd<8 || ifd>n-6) return 0;
    tags=i2_word(p+ifd,2,1);
    if (tags==65535 || tags*12+6>n-ifd) return 0;
    if (n&1) {put8(b,0); if(b->cap<0)return 0; at=n=++end,p=b->p;}
    put16b(&part,tags+1),put(&part,p+ifd+2,tags*12);
    if(part.cap<0)return free(part.p),0;
    start=8;
  }
  if (at<skip+start || at>n) return free(part.p),0;
  end=at;tail=n-end;
  u32 h[]={0x314d5450,crc(p+start,at-start-skip),kind==ID_TIFF?crc(part.p,part.n):crc(p+at,tail),crc(src.p,src.n)};
  Buf data={0};
  put(&data,h,sizeof h),put(&data,src.p,src.n);
  if (data.cap<0) return free(part.p),free(data.p),0;
  if (kind==ID_RIFF || kind==ID_TIFF) {
    if (kind==ID_RIFF) put(b,"PTMP",4),put32(b,len);
    put(b,data.p,len);if (len&1)put8(b,0);
    if (kind==ID_RIFF) { u32 k=b->n-8;memcpy(b->p+4,&k,4); }
    else {
      put16b(&part,65000),put16b(&part,7),put32b(&part,len),put32b(&part,n),put(&part,b->p+ifd+2+tags*12,4);
      u32 k=__builtin_bswap32(b->n);memcpy(b->p+4,&k,4),put(b,part.p,part.n);
    }
  } else {
    if (kind==ID_PNG) z_png(&part,"ptMP",data.p,len);
    if (kind==ID_GIF) {
      put(&part,"\x21\xff\x0bPAINTAPP001",14);
      for (int i=0;i<len;i+=255) { int k=MIN(255,len-i);put8(&part,k),put(&part,data.p+i,k); }
      put8(&part,0);
    }
    if (kind==ID_JPEG) for(int i=0;i<len;i+=65521) {
      int k=MIN(65521,len-i);
      put16b(&part,0xffef),put16b(&part,k+14),put(&part,"Paint/1",8),put32(&part,i/65521),put(&part,data.p+i,k);
    }
    if (kind==ID_PSD) {
      put(&part,"8BIM\23\170\5Paint",12),put32b(&part,len),put(&part,data.p,len);
      if(len&1)put8(&part,0);
      u32 k=__builtin_bswap32(i2_word(p+at-4,4,1)+part.n);
      memcpy(p+at-4,&k,4);
    }
    if (kind==ID_SVG) put(&part,i_tag,sizeof i_tag-1),vg_b64(&part,data.p,data.n),put(&part,"</metadata>\n",12);
    if (z_room(b,part.n)) memmove(b->p+at+part.n,b->p+at,tail),memcpy(b->p+at,part.p,part.n),b->n+=part.n;
  }
  free(data.p),free(part.p);
  return part.cap>=0 && b->cap>=0;
}
