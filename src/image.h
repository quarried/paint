static Img i2_img(int w, int h) { return (Img){io_ok() && z_dim(w, h) ? calloc((size_t)w * h, 4) : 0, w, h}; }
static int i2_pos(int o, int w, int h, int x, int y) {
  if (o>=5 && o<=8) { int t=x; x=y,y=t; }
  if (o==2 || o==3 || o==6 || o==7) x=w-1-x;
  if (o==3 || o==4 || o==7 || o==8) y=h-1-y;
  return y*w+x;
}
static Img i2_turn(const Img *m, int o) {
  Img d=i2_img(o>4 ? m->h : m->w,o>4 ? m->w : m->h);
  if (d.p) FR(y,m->h) FR(x,m->w) d.p[i2_pos(o,d.w,d.h,x,y)]=m->p[y*m->w+x];
  return d;
}
static int i2_end(const char *nm, Img *m, int ok) { if (ok && m->p && io_ok()) return img_place(nm, m); free(m->p); return m->p = 0, 0; }
static Img i2_frame(int f) {
  Img m = i2_img(D.w, D.h); Surf s = {m.p, D.w, D.h, {0, 0, D.w, D.h}}; if (!m.p) return m;
  u32 c = premul(D.bg); if (c) FR(i, D.w * D.h) m.p[i] = c;
  render_sym(D.cur, f, ID, 1, &s);
  if (!io_ok()) return free(m.p),(Img){0};
  FR(i, D.w * D.h) if (m.p[i] >> 24 < 255) m.p[i] = unpremul(m.p[i]);
  return m;
}
static void i2_stamp(u32 *dst, int stride, const Img *m, int k) {
  FR(y, m->h) {
    const u32 *p = m->p + y*m->w;
    if (k == 1) memcpy(dst, p, m->w*4);
    else {
      FR(x, m->w) FR(i, k) dst[x*k+i] = p[x];
      for (int i = 1; i < k; i++) memcpy(dst + i*stride, dst, m->w*k*4);
    }
    if (y+1 < m->h) dst += k*stride;
  }
}
static Img i2_scaled(int f, int k) {
  if (k<1 || k>64 || !z_dim(D.w,D.h)) return (Img){0};
  if (k == 1) return i2_frame(f);
  Img dst = i2_img(D.w*k, D.h*k); if (!dst.p) return dst;
  Img m = i2_frame(f);
  if (m.p) i2_stamp(dst.p, dst.w, &m, k);
  else free(dst.p), dst.p = 0;
  return free(m.p), dst;
}
static Img i2_flat(void) { return i2_frame(D.f); }
static int i2_opaque(const Img *m) { u32 a = ~0u; FR(i, m->w * m->h) a &= m->p[i]; return a >> 24 == 255; }

static int i2_qhash(u32 c) { return (CH(c, 0) * 3 + CH(c, 1) * 5 + CH(c, 2) * 7 + (c >> 24) * 11) & 63; }
static int i2_qoi(const u8 *p, int n, Img *m) {
  if (n < 23 || memcmp(p, "qoif", 4) || memcmp(p + n - 8, "\0\0\0\0\0\0\0\1", 8) || (p[12] != 3 && p[12] != 4) || p[13] > 1) return 0;
  Rd r = {p, n - 8, 4}; int w = rd32b(&r), h = rd32b(&r); r.i += 2;
  if (!z_dim(w, h) || w * h > (n - 22) * 62ll || !(*m = i2_img(w, h)).p) return 0;
  u32 t[64] = {0}, c = 0xff000000;
  for (int i = 0; i < w * h && !r.err;) {
    int b = rd8(&r), l = 1, a[3];
    if (b == 255) c = rd32(&r);
    else if (b == 254) { const u8 *q = rdn(&r, 3); if (!q) return 0; c = RGBA(q[0], q[1], q[2], c >> 24); }
    else if (b < 64) c = t[b];
    else if (b >= 192) l += b & 63;
    else {
      if (b < 128) FR(j, 3) a[j] = ((b >> (4 - j * 2)) & 3) - 2;
      else { int d = rd8(&r); a[1] = (b & 63) - 32, a[0] = a[1] + (d >> 4) - 8, a[2] = a[1] + (d & 15) - 8; }
      c = RGBA((u8)(c + a[0]), (u8)((c >> 8) + a[1]), (u8)((c >> 16) + a[2]), c >> 24);
    }
    if (l > w * h - i) return 0;
    t[i2_qhash(c)] = c; FR(j, l) m->p[i++] = c;
  }
  return !r.err && r.i == r.n;
}
static void i2_wqoi(Buf *b, Img *m) {
  u32 t[64] = {0}, prev = 0xff000000; int run = 0, n = m->w * m->h;
  put(b, "qoif", 4), put32b(b, m->w), put32b(b, m->h), put16b(b, i2_opaque(m) ? 768 : 1024);
  FR(i, n) {
    u32 c = m->p[i];
    if (prev == c) { if (++run == 62 || i == n - 1) put8(b, 191 + run), run = 0; continue; }
    if (run) put8(b, 191 + run), run = 0;
    int k = i2_qhash(c);
    if (t[k] == c) put8(b, k);
    else if ((c ^ prev) >> 24) put8(b, 255), put32(b, c);
    else {
      int r = (int8_t)(c - prev), g = (int8_t)((c >> 8) - (prev >> 8)), u = (int8_t)((c >> 16) - (prev >> 16));
      if ((unsigned)(r + 2) < 4 && (unsigned)(g + 2) < 4 && (unsigned)(u + 2) < 4) put8(b, 64 + (r + 2) * 16 + (g + 2) * 4 + u + 2);
      else if ((unsigned)(g + 32) < 64 && (unsigned)(r - g + 8) < 16 && (unsigned)(u - g + 8) < 16) put8(b, 160 + g), put8(b, (r - g + 8) * 16 + u - g + 8);
      else put8(b, 254), put(b, &c, 3);
    }
    t[k] = prev = c;
  }
  put(b, "\0\0\0\0\0\0\0\1", 8);
}

static void i2_skip(Rd *r) {
  while (r->i < r->n) {
    int c = r->p[r->i]; if (c == '#') while (r->i < r->n && r->p[r->i] != '\n') r->i++;
    else if (c > 0 && c <= ' ') r->i++; else break;
  }
}
static int i2_num(Rd *r) {
  i2_skip(r); int x = 0, at = r->i;
  while (r->i < r->n && r->p[r->i] >= '0' && r->p[r->i] <= '9' && x < 10000000) x = 10 * x + r->p[r->i++] - '0';
  return at < r->i ? x : (r->err = 1, -1);
}
static int i2_pnm(const u8 *p, int n, Img *m) {
  int ff = n >= 16 && !memcmp(p, "farbfeld", 8), k = ff ? 8 : n > 3 && *p == 'P' && p[2] <= ' ' ? p[1] - '0' : 0;
  if (k < 1 || k > 7 + ff) return 0;
  Rd r = {p, n, ff ? 8 : 2}; int w = 0, h = 0, ch = 1, max = 1, t = 0;
  if (ff) w = rd32b(&r), h = rd32b(&r), max = 65535, ch = 4;
  else if (k == 7) {
    for (;;) {
      i2_skip(&r); int a = r.i; while (r.i < n && p[r.i] > ' ') r.i++;
      int l = r.i - a; if (!l || r.err) return 0;
      if (l == 6 && !memcmp(p + a, "ENDHDR", 6)) break;
      if (l == 5 && !memcmp(p + a, "WIDTH", 5)) w = i2_num(&r);
      else if (l == 6 && !memcmp(p + a, "HEIGHT", 6)) h = i2_num(&r);
      else if (l == 5 && !memcmp(p + a, "DEPTH", 5)) ch = i2_num(&r);
      else if (l == 6 && !memcmp(p + a, "MAXVAL", 6)) max = i2_num(&r);
      else while (r.i < n && p[r.i] != '\n') r.i++;
    }
  } else w = i2_num(&r), h = i2_num(&r), ch = k % 3 ? 1 : 3, max = k % 3 == 1 ? 1 : i2_num(&r);
  if (!z_dim(w, h) || ch < 1 || ch > 4 || max < 1 || max > 65535 || r.err) return 0;
  if (k > 3 && !ff) { int c = rd8(&r); if (c > ' ' || !c) return 0; if (c == '\r' && r.i < n && p[r.i] == '\n') r.i++; }
  if ((k == 4 ? (w + 7) / 8 * h : w * h * ch * (k > 3 && max > 255 ? 2 : 1)) > n - r.i || !(*m = i2_img(w, h)).p) return 0;
  FR(y, h) FR(x, w) {
    u32 c[4] = {0, 0, 0, 255};
    if (k == 1) { i2_skip(&r); int u = rd8(&r) - '0'; if (u < 0 || u > 1) return 0; *c = u ? 0 : 255; }
    else if (k == 4) { if (!(x & 7)) t = rd8(&r); *c = t & 128 ? 0 : 255, t <<= 1; }
    else FR(j, ch) {
      int v = k <= 3 ? i2_num(&r) : max > 255 ? rd16b(&r) : rd8(&r);
      if (v < 0 || v > max) return 0;
      c[j] = (v * 255 + max / 2) / max;
    }
    if (ch < 3) { if (ch == 2) c[3] = c[1]; c[1] = c[2] = *c; }
    m->p[y * w + x] = RGBA(c[0], c[1], c[2], c[3]);
  }
  return !r.err;
}
static void i2_wppm(Buf *b, Img *m) {
  putfmt(b, "P6\n%d %d\n255\n", m->w, m->h);
  if (z_room(b,m->w*m->h*3)) FR(i,m->w*m->h) memcpy(b->p+b->n,m->p+i,3),b->n+=3;
}
static void i2_wpam(Buf *b, Img *m) {
  putfmt(b, "P7\nWIDTH %d\nHEIGHT %d\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n", m->w, m->h), put(b, m->p, m->w * m->h * 4);
}
static void i2_wff(Buf *b, Img *m) {
  put(b, "farbfeld", 8), put32b(b, m->w), put32b(b, m->h);
  if (z_room(b,m->w*m->h*8)) FR(i,m->w*m->h*4) { u8 c=((const u8 *)m->p)[i]; b->p[b->n++]=c,b->p[b->n++]=c; }
}
static int i2_gray(u32 c) { return (19595*CH(c,0)+38470*CH(c,1)+7471*CH(c,2)+32768)>>16; }
static void i2_wpgm(Buf *b, Img *m) {
  int n = m->w*m->h; putfmt(b,"P5\n%d %d\n255\n",m->w,m->h);
  if (z_room(b,n)) FR(i,n) b->p[b->n++] = i2_gray(m->p[i]);
}
static void i2_wpbm(Buf *b, Img *m) {
  putfmt(b,"P4\n%d %d\n",m->w,m->h);
  FR(y,m->h) for (int x=0; x<m->w; x+=8) {
    int c = 0; FR(i,MIN(8,m->w-x)) if (i2_gray(m->p[y*m->w+x+i])<128) c |= 128>>i;
    put8(b,c);
  }
}
static void i2_put32(Buf *b, int at, u32 n) {
  if (at<0 || at>b->n-4) b->cap=-1;
  else if (b->cap>=0) memcpy(b->p+at,&n,4);
}

static u32 i2_bgra(Rd *r, int bpp) {
  if (bpp <= 16) { int c = rd16(r); return RGBA(((c >> 10) & 31) * 255 / 31, ((c >> 5) & 31) * 255 / 31, (c & 31) * 255 / 31, bpp == 16 && !(c & 32768) ? 0 : 255); }
  const u8 *p = rdn(r, bpp / 8); return p ? RGBA(p[2], p[1], p[0], bpp == 32 ? p[3] : 255) : 0;
}
static int i2_mask(u32 c, u32 m) { return m ? ((u64)(c & m) * 255 + m / 2) / m : 255; }
static int i2_bmprle(Rd *r, Img *m, int bpp, const u32 *pal) {
  int w = m->w, h = m->h, x = 0, y = h - 1;
  FR(i, w * h) m->p[i] = pal[0];
  while (!r->err && y >= 0) {
    int l = rd8(r), c = rd8(r), raw = !l;
    if (raw && c < 3) {
      if (!c) x = 0, y--;
      else if (c == 1) break;
      else x += rd8(r), y -= rd8(r);
      if (x > w || y < -1) return 0;
      continue;
    }
    if (raw) l = c;
    if (x + l > w) return 0;
    FR(i, l) {
      if (raw && (bpp == 8 || !(i & 1))) c = rd8(r);
      m->p[y * w + x++] = pal[bpp == 8 ? c : i & 1 ? c & 15 : c >> 4];
    }
    if (raw && ((l * bpp + 7) / 8 & 1)) rd8(r);
  }
  return !r->err;
}
static int i2_dib(Rd r, int off, Img *m) {
  int base = r.i, len = rd32(&r), os = len == 12, ico = !off;
  if (len > r.n - base || (!os && len < 40)) return 0;
  int w = os ? rd16(&r) : (int)rd32(&r), h = os ? rd16(&r) : (int)rd32(&r), top = h < 0;
  if (h < -IMG_MAX * 2 || rd16(&r) != 1) return 0;
  h = (top ? -h : h) / (ico ? 2 : 1); if (!z_dim(w, h)) return 0;
  int bpp = rd16(&r), cm = os ? 0 : (int)rd32(&r), masks = cm == 3 || cm == 6, stride = (w * bpp + 31) / 32 * 4;
  if (bpp != 1 && bpp != 2 && bpp != 4 && bpp != 8 && bpp != 16 && bpp != 24 && bpp != 32) return 0;
  if (masks ? bpp < 16 : cm && !(cm == 1 && bpp == 8) && !(cm == 2 && bpp == 4)) return 0;
  u32 pal[256] = {0}, mask[4] = {0x7c00, 0x3e0, 31}; int np = 0;
  if (!os) r.i = base + 32, np = rd32(&r);
  if (masks) {
    r.i = base + 40; FR(i, cm == 6 || len >= 56 ? 4 : 3) mask[i] = rd32(&r);
    if (!mask[0] || !mask[1] || !mask[2]) return 0;
  }
  r.i = MAX(r.i, base + len);
  if (bpp <= 8) {
    if (!np) np = 1 << bpp;
    if (np < 0 || np > 1 << bpp) return 0;
    FR(i, np) pal[i] = i2_bgra(&r, os ? 24 : 32) | 0xff000000;
  }
  if (r.err || (!ico && (off < r.i || off >= r.n))) return 0;
  if (!ico) r.i = off;
  if (cm == 1 || cm == 2) return (u64)(r.n - r.i) * 255 >= (u64)w * h && (*m = i2_img(w, h)).p && i2_bmprle(&r, m, bpp, pal);
  if (stride * h > r.n - r.i || !(*m = i2_img(w, h)).p) return 0;
  u32 a = 0;
  FR(y, h) {
    const u8 *p = rdn(&r, stride); u32 *d = m->p + (top ? y : h - y - 1) * w;
    if (bpp <= 8) FR(x, w) d[x] = pal[(p[x * bpp >> 3] >> (8 - bpp - (x * bpp & 7))) & ((1 << bpp) - 1)];
    else if (masks || bpp == 16) FR(x, w) {
      u32 v = 0; memcpy(&v, p + x * (bpp / 8), bpp / 8);
      d[x] = RGBA(i2_mask(v, mask[0]), i2_mask(v, mask[1]), i2_mask(v, mask[2]), i2_mask(v, mask[3]));
    }
    else for (int x = 0; x < w; x++, p += bpp / 8) { d[x] = RGBA(p[2], p[1], p[0], ico && bpp == 32 ? p[3] : 255); a |= d[x]; }
  }
  if (ico && !(a >> 24)) {
    int row = (w + 31) / 32 * 4;
    if (r.n - r.i >= row * h) FR(y, h) {
      const u8 *p = rdn(&r, row); u32 *d = m->p + (top ? y : h - y - 1) * w;
      FR(x, w) d[x] = (p[x >> 3] >> (7 - (x & 7))) & 1 ? 0 : d[x] | 0xff000000;
    }
  }
  return !r.err;
}
static int i2_bmp(const u8 *p, int n, Img *m) {
  Rd r = {p, n, 10}; if (n < 26 || memcmp(p, "BM", 2)) return 0;
  int off = rd32(&r); return off >= 26 && i2_dib(r, off, m);
}
static void i2_wbmp(Buf *b, Img *m) {
  int a = !i2_opaque(m), len = a ? 108 : 40, bp = a ? 4 : 3, row = (m->w * bp + 3) & ~3;
  put(b, "BM", 2), put32(b, 14 + len + row * m->h), put32(b, 0), put32(b, 14 + len), put32(b, len), put32(b, m->w), put32(b, m->h), put16(b, 1), put16(b, bp * 8);
  put32(b, a ? 3 : 0), put32(b, row * m->h), put32(b, 3780), put32(b, 3780), put(b, 0, 8);
  if (a) put32(b, 0xff0000), put32(b, 0xff00), put32(b, 255), put32(b, 0xff000000), put(b, "BGRs", 4), put(b, 0, 48);
  if (!z_room(b, row * m->h)) return;
  for (int y = m->h - 1; y >= 0; y--) {
    u8 *p = b->p + b->n; const u32 *s = m->p + y * m->w;
    for (int x = 0; x < m->w; x++, p += bp) { p[0] = s[x] >> 16, p[1] = s[x] >> 8, p[2] = s[x]; if (a) p[3] = s[x] >> 24; }
    memset(p, 0, row - m->w * bp), b->n += row;
  }
}
static int i2_ico(const u8 *p, int n, Img *m) {
  if (n < 22 || p[0] || p[1] || (p[2] != 1 && p[2] != 2) || p[3]) return 0;
  Rd r = {p, n, 4}, pick = {0}; int k = rd16(&r), best = 0;
  if (k > (n - 6) / 16) return 0;
  FR(i, k) {
    int w = rd8(&r), h = rd8(&r); r.i += 4;
    int depth = rd16(&r), len = rd32(&r), off = rd32(&r), s = (w ? w : 256) * (h ? h : 256) * 64 + MIN(depth, 32);
    if (s > best && off >= 6 + k * 16 && off < n && len >= 12 && len <= n - off) pick = (Rd){p + off, len}, best = s;
  }
  return best && (png_read(pick.p, pick.n, m) || i2_dib(pick, 0, m));
}
static int i2_tga(const u8 *p, int n, Img *m) {
  if (n < 18 || p[1] > 1 || p[2] > 11 || p[17] & 0xc0) return 0;
  Rd r = {p, n, 3}; int t = p[2] & 7, rle = p[2] & 8, first = rd16(&r), np = rd16(&r), dep = rd8(&r); r.i = 12;
  int w = rd16(&r), h = rd16(&r), b = rd8(&r), a = rd8(&r), at = 0, bp = (b + 7) / 8; u32 pal[256];
  if (!z_dim(w, h) || t < 1 || t > 3 || p[1] != (t == 1) || (a & 15) > 8) return 0;
  if (t == 1 ? b != 8 || !np || first + np > 256 || (dep != 15 && dep != 16 && dep != 24 && dep != 32) : t == 3 ? b != 8 && b != 16 : b != 15 && b != 16 && b != 24 && b != 32) return 0;
  if (!p[1] && (np || first || dep)) return 0;
  rdn(&r, *p);
  FR(i, np) pal[first + i] = i2_bgra(&r, dep);
  if (r.err || (rle ? (w * h + 127) / 128 * (bp + 1) : w * h * bp) > n - r.i || !(*m = i2_img(w, h)).p) return 0;
  while (at < w * h && !r.err) {
    int head = rle ? rd8(&r) : 0, l = (head & 127) + 1; u32 v = 0;
    if (l > w * h - at) return 0;
    FR(j, l) {
      if (!j || head < 128) {
        if (t == 1) { int k = rd8(&r); if (k < first || k >= first + np) return 0; v = pal[k]; }
        else if (t == 3) { int c = rd8(&r); v = RGBA(c, c, c, b == 16 ? rd8(&r) : 255); }
        else v = i2_bgra(&r, b == 16 && !(a & 15) ? 15 : b);
      }
      int x = at % w, y = at / w; m->p[(a & 32 ? y : h - 1 - y) * w + (a & 16 ? w - 1 - x : x)] = v; at++;
    }
  }
  return !r.err;
}
static void i2_wtga(Buf *b, Img *m) {
  put16(b, 0), put8(b, 10), put(b, 0, 9), put16(b, m->w), put16(b, m->h), put8(b, 32), put8(b, 40);
  FR(y, m->h) for (int i = 0, j; i < m->w; i = j) {
    const u32 *p = m->p + y * m->w; int e = MIN(i + 128, m->w); j = i + 1;
    while (j < e && p[i] == p[j]) j++;
    int run = j > i + 1;
    if (!run) while (j < e && (j + 1 == m->w || p[j] != p[j + 1])) j++;
    put8(b, (run << 7) + j - i - 1);
    for (int a = i; a < (run ? i + 1 : j); a++) put32(b, RGBA(CH(p[a], 2), CH(p[a], 1), CH(p[a], 0), CH(p[a], 3)));
  }
  put(b, 0, 8), put(b, "TRUEVISION-XFILE.", 18);
}

static int i2_pcx(const u8 *p, int n, Img *m) {
  if (n < 128 || *p != 10 || p[1] > 5 || p[2] > 1 || (p[3] != 1 && p[3] != 2 && p[3] != 4 && p[3] != 8)) return 0;
  Rd r = {p, n, 4}; int x0 = rd16(&r), y0 = rd16(&r), w = rd16(&r) - x0 + 1, h = rd16(&r) - y0 + 1, b = p[3], planes = p[65]; r.i = 66;
  int row = rd16(&r), rgb = b == 8 && planes == 3, k = b * planes, at = 0, run = 0, v = 0; u32 pal[256] = {0};
  if (!z_dim(w, h) || !planes || (!rgb && k > 8) || row < (w * b + 7) / 8 || (int64_t)row * h * planes > (n - 128) * (p[2] ? 63ll : 1ll)) return 0;
  if ((u64)row*planes*h>MEM_MAX) return io_limit();
  if (!rgb) {
    const u8 *q = p + 16;
    if (k > 4) {
      if (n < 897 || p[n - 769] != 12) return 0;
      q = p + n - 768, r.n -= 769;
    }
    FR(i, 1 << k) pal[i] = RGBA(q[3 * i], q[3 * i + 1], q[3 * i + 2], 255);
    if (k == 1 && pal[0] == pal[1]) pal[0] = 0xff000000, pal[1] = ~0u;
  }
  r.i = 128; if (!(*m = i2_img(w, h)).p) return 0;
  u8 *s = malloc(row * planes); if (!s) return 0;
  FR(y, h) {
    FR(i, row * planes) {
      if (!run) {
        v = rd8(&r), run = 1;
        if (p[2] && v >= 192) run = v & 63, v = rd8(&r);
        if (r.err || !run) return free(s), 0;
      }
      s[i] = v, run--;
    }
    FR(x, w) {
      int c = 0;
      if (!rgb) FR(j, planes) c |= ((s[j * row + x * b / 8] >> (8 - b - (x * b & 7))) & ((1 << b) - 1)) << (j * b);
      m->p[at++] = rgb ? RGBA(s[x], s[row + x], s[2 * row + x], 255) : pal[c];
    }
  }
  return free(s), 1;
}
static void i2_wpcx(Buf *b, Img *m) {
  int row = m->w + (m->w & 1);
  put(b, "\12\5\1\10", 4), put32(b, 0), put16(b, m->w - 1), put16(b, m->h - 1), put16(b, 96), put16(b, 96), put(b, 0, 49), put8(b, 3), put16(b, row), put16(b, 1), put(b, 0, 58);
  FR(y, m->h) FR(c, 3) for (int x = 0, l; x < row; x += l) {
    const u32 *s = m->p + y * m->w; int k = x < m->w ? CH(s[x], c) : 0;
    for (l = 1; l < 63 && x + l < m->w && (int)CH(s[x + l], c) == k; l++);
    if (k >= 192 || l > 1) put8(b, 192 + l);
    put8(b, k);
  }
}

typedef struct { const u8 *p; int n, size, be; } I2tag;
static u32 i2_word(const u8 *p, int size, int be) {
  if (size == 1) return *p;
  if (size == 2) return be ? p[0] << 8 | p[1] : p[1] << 8 | p[0];
  u32 v; memcpy(&v, p, 4); return be ? __builtin_bswap32(v) : v;
}
static int i2_tag(I2tag a, int i, int fallback) { return i < a.n ? (int)i2_word(a.p + i * a.size, a.size, a.be) : fallback; }
static u32 i2_rev(u32 x) { x = ((x & 85) << 1) | ((x >> 1) & 85), x = ((x & 51) << 2) | ((x >> 2) & 51); return ((x & 15) << 4) | (x >> 4); }
typedef struct { const u8 *p; int n,i,rev,k; u32 v; } I2fax;
static int i2_fbit(I2fax *r) {
  if (!r->k) {
    if (r->i>=r->n) return -1;
    u32 x=r->p[r->i++]; r->v=r->rev?i2_rev(x):x,r->k=8;
  }
  return (r->v>>--r->k)&1;
}
static int16_t i2_ftree[2][128][2];
static void i2_fcodes(void) {
  static const u16 a[2][104]={{
    309,71,23,24,27,28,30,31,51,52,39,40,72,67,116,117,106,
    107,167,140,136,151,131,132,168,171,147,164,152,258,259,282,283,274,
    275,276,277,278,279,296,297,298,299,300,301,260,261,266,267,338,339,
    340,341,292,293,344,345,346,347,330,331,306,307,308,59,50,87,183,
    310,311,356,357,360,359,716,717,722,723,724,725,726,727,728,729,730,
    731,664,665,666,88,667,2056,2060,2061,4114,4115,4116,4117,4118,4119,4124,4125,
    4126,4127},{
    1079,10,7,6,11,19,18,35,69,68,132,133,135,260,263,536,1047,
    1048,1032,2151,2152,2156,2103,2088,2071,2072,4298,4299,4300,4301,4200,4201,4202,4203,
    4306,4307,4308,4309,4310,4311,4204,4205,4314,4315,4180,4181,4182,4183,4196,4197,4178,
    4179,4132,4151,4152,4135,4136,4184,4185,4139,4140,4186,4198,4199,1039,4296,4297,4187,
    4147,4148,4149,8300,8301,8266,8267,8268,8269,8306,8307,8308,8309,8310,8311,8274,8275,
    8276,8277,8282,8283,8292,8293,2056,2060,2061,4114,4115,4116,4117,4118,4119,4124,4125,
    4126,4127}};
  FR(c,2) {
    int m=0;
    FR(i,104) {
      int j=0,x=a[c][i];
      for (int b=30-__builtin_clz(x);b>=0;b--) {
        int16_t *e=&i2_ftree[c][j][(x>>b)&1];
        if (!b) *e=~(i<64?i:(i-63)*64);
        else { if (!*e) *e=++m; j=*e; }
      }
    }
  }
}
static int i2_frun(I2fax *r,int c,int w) {
  int len=0;
  do {
    int i=0;
    do {
      int b=i2_fbit(r); if (b<0 || !(i=i2_ftree[c][i][b])) return -1;
    } while (i>0);
    len+=~i;
    if (len>w) return -1;
    if (~i<64) return len;
  } while (len<=w);
  return -1;
}
static u8 *i2_fax(const u8 *p,int n,int w,int h,int mode,int align,int rev,int inv) {
  if (!z_dim(w,h)) return 0;
  int stride=(w+7)>>3, *a=malloc(2*(w+6)*sizeof(int));
  if (!a) return 0;
  u8 *out=calloc(stride,h); if (!out) return free(a),(u8 *)0;
  if (!i2_ftree[0][0][0]) i2_fcodes();
  I2fax r={p,n,0,rev}; int *prev=a,*cur=a+w+6;
  FR(i,4) prev[i]=w;
  FR(y,h) {
    int flat=!mode,x=0,j=0,m=0;
    if (align) r.k=0;
    if (mode>=0) {
      I2fax q=r; int z=0;
      while (z<32 && !i2_fbit(&q)) z++;
      if (z>=11) r=q;
      if (mode>0) flat=i2_fbit(&r);
    }
    while (x<w) {
      if (m>w+1) goto fail;
      int run=flat?1:0,c=m&1;
      if (!run) {
        int z=0,flag=0; while (z<6 && !(flag=i2_fbit(&r))) z++;
        if (flag<0) goto fail;
        if (z==2) run=2;
        else {
          if (z>5) goto fail;
          while (x && prev[j]<=x) j++;
          int b=j+((j^c)&1);
          if (z==3) { if (prev[b+1]<=x) goto fail; x=prev[b+1]; continue; }
          if (z && (flag=i2_fbit(&r))<0) goto fail;
          int delta=!z?0:(z==1?1:z-2)*(flag?1:-1);
          int end=prev[b]+delta; if (end<x || end>w) goto fail;
          cur[m++]=x=end;
        }
      }
      FR(i,run) {
        int k=i2_frun(&r,m&1,w-x); if (k<0) goto fail;
        x+=k,cur[m++]=x;
      }
    }
    u8 *d=out+y*stride;
    FR(i,3) cur[m+i]=w;
    for (int i=0;i<m;i+=2) for (int k=cur[i];k<cur[i+1];k++) d[k>>3]|=128>>(k&7);
    if (inv) FR(i,stride) d[i]^=255;
    int *t=cur; cur=prev,prev=t;
  }
  free(a); return out;
fail: free(a),free(out); return 0;
}
typedef struct { int w,h,dep,nc,photo,sub,us,repeat; u32 next; Rd layers; } I2page;
static int i2_webp(const u8 *,int,Img *);
static float i2_half(u32);
static int i2_tjpeg(const u8 *p, int n, Rd tables, Img *m) {
  if (!tables.p) return jpg_read(p,n,m);
  if (tables.n<4 || n<4 || memcmp(tables.p,"\xff\xd8",2) || memcmp(p,"\xff\xd8",2)) return 0;
  Buf b={0}; put(&b,tables.p,tables.n-2), put(&b,p+2,n-2);
  int ok=b.cap>=0 && jpg_read(b.p,b.n,m);
  return free(b.p),ok;
}
static int i2_tread(const u8 *p, int n, u32 off, Img *m, I2page *info) {
  if (n < 10 || (memcmp(p, "II*\0", 4) && memcmp(p, "MM\0*", 4))) return 0;
  int be = *p=='M'; if (!off) off = i2_word(p+4,4,be);
  if (off<8 || off>(u32)n-2) return 0;
  int count = i2_word(p + off, 2, be); if (count > (n - off - 2) / 12) return 0;
  I2tag t[84] = {0}; Rd tables={0};
  if (info) {
    *info = (I2page){0}; int pos = off+2+12*count;
    if (pos<=n-4) info->next = i2_word(p+pos,4,be);
  }
  FR(i, count) {
    const u8 *q = p + off + 2 + i * 12;
    int id = (int)i2_word(q, 2, be) - 256, type = i2_word(q + 2, 2, be), size = type == 1 ? 1 : type == 3 ? 2 : type == 4 ? 4 : 0;
    u32 l = i2_word(q+4,4,be), at = i2_word(q+8,4,be);
    if (id==347-256 && type==7 && l>4 && l<=(u32)n && at<=n-l) tables=(Rd){p+at,l};
    if (info) {
      if (id == 254-256 && type==4) info->sub = at;
      if (l>4 && l<=(u32)n && at<=n-l) {
        if (id==37724-256 && (type==7 || type==1)) info->layers = (Rd){p+at,l};
        if (id==270-256 && type==2 && l>9 && (!memcmp(p+at,"Paint/1 ",8) || !memcmp(p+at,PREVIOUS_NAME " ",8))) {
          Rd r = {p+at,l,8}; int d = i2_num(&r);
          if (d>0 && d<=1000000000) info->us = d, info->repeat = i2_num(&r)==0 ? -1 : 1;
        }
      }
    }
    if (id < 0 || id >= LEN(t) || !size) continue;
    if (!l || l > (u32)n / size || (l * size > 4 && at > n - l * size)) return 0;
    t[id] = (I2tag){l * size <= 4 ? q + 8 : p + at, l, size, be};
  }
#define I2T(k, def) i2_tag(t[(k) - 256], 0, def)
  int w = I2T(256, 0), h = I2T(257, 0), dep = I2T(258, 1), cm = I2T(259, 1), photo = I2T(262, 1), rev = I2T(266, 1) == 2;
  int nc = I2T(277, 1), planar = I2T(284, 1), pred = I2T(317, 1), orient = I2T(274, 1), extra = I2T(338, 2), fmt = I2T(339, 1);
  int tiled = !!t[322 - 256].n, tw = tiled ? I2T(322, 0) : w, th = tiled ? I2T(323, 0) : I2T(278, h);
  I2tag offsets = t[(tiled ? 324 : 273) - 256], sizes = t[(tiled ? 325 : 279) - 256], map = t[320 - 256];
#undef I2T
  if (info) info->w = w, info->h = h, info->dep = dep, info->nc = nc, info->photo = photo;
  if (!m) return z_dim(w,h);
  if (!tiled && (th == -1 || th > h)) th = h;
  if (!z_dim(w, h) || !z_dim(tw, th) || (dep != 1 && dep != 2 && dep != 4 && dep != 8 && dep != 16 && dep != 32)) return 0;
  int pic=cm==7 || cm==50001,fax=cm>=2 && cm<=4;
  if (fax && (nc!=1 || dep!=1 || pred!=1)) return 0;
  if (pic && (planar!=1 || dep!=8 || pred!=1)) return 0;
  if ((fmt!=1 && !(fmt==3 && dep>=16)) || (planar!=1 && planar!=2) || (pred!=1 && pred!=2 && !(pred==3 && fmt==3)) || (rev && dep>8)) return 0;
  if (photo == 0 || photo == 1) { if (nc != 1 && nc != 2) return 0; }
  else if (photo == 2 || (photo==6 && pic)) { if (nc != 3 && nc != 4) return 0; }
  else if (photo == 3) { if (nc != 1 || dep > 8 || map.size != 2 || map.n < 3 << dep) return 0; }
  else if (photo != 5 || nc != 4) return 0;
  FR(i, nc) if (i2_tag(t[258 - 256], i, dep) != dep) return 0;
  int sep = planar == 2, planes = sep ? nc : 1, step = sep ? 1 : nc, nx = (w + tw - 1) / tw, ny = (h + th - 1) / th;
  int stride = (tw * dep * step + 7) / 8, flip = orient >= 5 && orient <= 8, W = flip ? h : w, H = flip ? w : h;
  u32 mask = dep == 32 ? ~0u : (1u << dep) - 1, lut[256];
  if (photo == 3) FR(i, 1 << dep) {
    int c[3]; FR(j, 3) c[j] = i2_tag(map, i + (j << dep), 0) >> 8;
    lut[i] = RGBA(c[0], c[1], c[2], 255);
  }
  int blocks = nx * ny * planes;
  if (offsets.n < blocks || (sizes.n < blocks && (blocks != 1 || cm != 1))) return 0;
  if ((u64)stride*th>MEM_MAX || (u64)blocks*stride*th>8ull*MEM_MAX) return io_limit();
  if (!(*m=i2_img(W,H)).p) return 0;
  FR(k, blocks) {
    int x = k % nx * tw, y = k / nx % ny * th, chan = k / (nx * ny), at = i2_tag(offsets, k, -1);
    if (at < 0 || at >= n) return 0;
    int len = i2_tag(sizes, k, n - at), need = stride * (tiled ? th : MIN(h - y, th)), got = 0;
    if (len < 1 || len > n - at) return 0;
    const u8 *s = p + at; u8 *own = 0;
    if (pic) {
      Img a={0}; int ok=cm==7 ? i2_tjpeg(s,len,tables,&a) : i2_webp(s,len,&a);
      int rw=MIN(tw,w-x), rh=MIN(th,h-y);
      if (!ok || a.w<rw || a.h<rh || a.w>tw || a.h>th) return free(a.p),0;
      FR(j,rh) FR(i,rw) m->p[i2_pos(orient,W,H,x+i,y+j)]=a.p[j*a.w+i]^(photo==0 ? 0xffffff : 0);
      free(a.p); continue;
    }
    if (cm == 1) { if (len < need || pred==3) return 0; }
    else {
      if (fax) own=i2_fax(s,len,tw,need/stride,cm==4?-1:cm==3?(i2_tag(t[36],0,0)&1):0,cm==2,rev,0),got=need;
      if (cm == 5) own = z_unlzw(s, len, 8, 1, &got, need);
      if (cm == 8 || cm == 32946) own = z_inflate(s, len, 0, &got, need);
      if (cm == 32773) own = unpackbits(s, len, need), got = need;
      if (!own || got != need) return free(own), 0;
      s = own;
    }
    FR(j, MIN(th, h - y)) {
      const u8 *row = s + j * stride; u32 prev[4] = {0};
      if (pred==3) for (int b=step; b<stride; b++) own[j*stride+b]+=row[b-step];
      FR(i, MIN(tw, w - x)) {
        u8 *d=(u8 *)(m->p+i2_pos(orient,W,H,x+i,y+j));
        FR(c, step) {
          int bit = (i * step + c) * dep;
          u32 v = dep < 8 ? row[bit >> 3] : i2_word(row + (bit >> 3), dep >> 3, be);
          if (rev && !fax) v = i2_rev(v);
          if (dep < 8) v = (v >> (8 - dep - (bit & 7))) & mask;
          if (pred == 2) v = prev[c] = (v + prev[c]) & mask;
          if (pred==3) {
            v=0; FR(jj,dep/8) v=v<<8|row[jj*tw*step+i*step+c];
          }
          if (fmt==3) {
            float a;
            if (dep==16) a=i2_half(v);
            else if ((v&0x7f800000)==0x7f800000) a=0;
            else memcpy(&a,&v,4);
            v=(u32)(CL(a,0.f,1.f)*255+.5f);
          }
          else if (dep == 32) v >>= 24;
          else if (photo != 3 && dep != 8) v = (v * 255 + mask / 2) / mask;
          d[chan + c] = v;
        }
      }
    }
    free(own);
  }
  if (pic) return 1;
  FR(i, w * h) {
    u32 c = m->p[i];
    if (photo < 2) { u32 g = (c & 255) ^ (photo ? 0 : 255); c = RGBA(g, g, g, nc == 2 ? CH(c, 1) : 255); }
    else if (photo == 3) c = lut[c & 255];
    else if (photo == 5) c = scale8(~c, 255 - (c >> 24)) | 0xff000000;
    else if (nc == 3) c |= 0xff000000;
    m->p[i] = extra == 1 && photo != 5 ? unpremul(c) : c;
  }
  return 1;
}
static int i2_tif(const u8 *p, int n, Img *m) { return i2_tread(p,n,0,m,0); }
static int i2_twrite(Buf *b, Img *m, int prev, int mode) {
  if (!io_ok() || b->cap<0 || !m->p || !z_dim(m->w,m->h)) return b->cap=-1,0;
  if (!b->n) put(b,"MM\0*\0\0\0",8);
  int w = m->w, h = m->h, aux = mode==1 ? 8 : b->n;
  if (mode>=2) putfmt(b,"Paint/1 %d %d",mode-2,!!A.loop), put8(b,0);
  int len = b->n-aux, nt = 15+!!mode;
  if (b->n&1) put8(b,0);
  int at = b->n, val = at+6+12*nt, first = val+16;
  if (!z_room(b,first-at)) return 0;
  i2_put32(b,prev ? prev : 4,__builtin_bswap32(at));
  put(b,0,first-at); if (b->cap<0) return 0;
  FR(y,h) { u8 *p = (u8 *)(m->p+y*w); for (int i=w*4-1;i>=4;i--) p[i] -= p[i-4]; }
  zlib(b,(u8 *)m->p,w*h*4,0); if (b->cap<0) return 0;
  Buf d = {b->p+at,0,first-at}; put16b(&d,nt);
#define I2TAG(id,t,c,v) (put16b(&d,id),put16b(&d,t),put32b(&d,c),put32b(&d,(u32)(v)<<((t)==3&&(c)==1 ? 16 : 0)))
  I2TAG(256,4,1,w), I2TAG(257,4,1,h), I2TAG(258,3,4,val), I2TAG(259,3,1,8), I2TAG(262,3,1,2);
  if (mode>=2) I2TAG(270,2,len,aux);
  I2TAG(273,4,1,first), I2TAG(277,3,1,4), I2TAG(278,4,1,h), I2TAG(279,4,1,b->n-first);
  I2TAG(282,5,1,val+8), I2TAG(283,5,1,val+8), I2TAG(284,3,1,1), I2TAG(296,3,1,2), I2TAG(317,3,1,2), I2TAG(338,3,1,2);
  if (mode==1) I2TAG(37724,7,len,aux);
#undef I2TAG
  put32(&d,0); FR(i,4) put16b(&d,8);
  return put32b(&d,96),put32b(&d,1),d.cap>=0 && io_ok()?val-4:0;
}
static void i2_wtif(Buf *b, Img *m) { i2_twrite(b,m,0,0); }
static const u8 i2_vpmodes[] = {
  231,120,48,89,115,113,120,152,112,152,179,64,126,170,118,46,70,95,175,69,143,80,85,82,72,155,103,56,58,10,171,218,189,17,13,152,
  144,71,10,38,171,213,144,34,26,114,26,17,163,44,195,21,10,173,121,24,80,195,26,62,44,64,85,170,46,55,19,136,160,33,206,71,
  63,20,8,114,114,208,12,9,226,81,40,11,96,182,84,29,16,36,134,183,89,137,98,101,106,165,148,72,187,100,130,157,111,32,75,80,
  66,102,167,99,74,62,40,234,128,41,53,9,178,241,141,26,8,107,104,79,12,27,217,255,87,17,7,74,43,26,146,73,166,49,23,157,
  65,38,105,160,51,52,31,115,128,87,68,71,44,114,51,15,186,23,47,41,14,110,182,183,21,17,194,66,45,25,102,197,189,23,18,22,
  88,88,147,150,42,46,45,196,205,43,97,183,117,85,38,35,179,61,39,53,200,87,26,21,43,232,171,56,34,51,104,114,102,29,93,77,
  107,54,32,26,51,1,81,43,31,39,28,85,171,58,165,90,98,64,34,22,116,206,23,34,43,166,73,68,25,106,22,64,171,36,225,114,
  34,19,21,102,132,188,16,76,124,62,18,78,95,85,57,50,48,51,193,101,35,159,215,111,89,46,111,60,148,31,172,219,228,21,18,111,
  112,113,77,85,179,255,38,120,114,40,42,1,196,245,209,10,25,109,100,80,8,43,154,1,51,26,71,88,43,29,140,166,213,37,43,154,
  61,63,30,155,67,45,68,1,209,142,78,78,16,255,128,34,197,171,41,40,5,102,211,183,4,1,221,51,50,17,168,209,192,23,25,82,
  125,98,42,88,104,85,117,175,82,95,84,53,89,128,100,113,101,45,75,79,123,47,51,128,81,171,1,57,17,5,71,102,57,53,41,49,
  115,21,2,10,102,255,166,23,6,38,33,13,121,57,73,26,1,85,41,10,67,138,77,110,90,47,114,101,29,16,10,85,128,101,196,26,
  57,18,10,102,102,213,34,20,43,117,20,15,36,163,128,68,1,26,138,31,36,171,27,166,38,44,229,67,87,58,169,82,115,26,59,179,
  63,59,90,180,59,166,93,73,154,40,40,21,116,143,209,34,39,175,57,46,22,24,128,1,54,17,37,47,15,16,183,34,223,49,45,183,
  46,17,33,183,6,98,15,32,183,65,32,73,115,28,128,23,128,205,40,3,9,115,51,192,18,6,223,87,37,9,115,59,77,64,21,47,
  104,55,44,218,9,54,53,130,226,64,90,70,205,40,41,23,26,57,54,57,112,184,5,41,38,166,213,30,34,26,133,152,116,10,32,134,
  75,32,12,51,192,255,160,43,51,39,19,53,221,26,114,32,73,255,31,9,65,234,2,15,1,118,73,88,31,35,67,102,85,55,186,85,
  56,21,23,111,59,205,45,37,192,55,38,70,124,73,102,1,34,98,102,61,71,37,34,53,31,243,192,69,60,71,38,73,119,28,222,37,
  68,45,128,34,1,47,11,245,171,62,17,19,70,146,85,55,62,70,75,15,9,9,64,255,184,119,16,37,43,37,154,100,163,85,160,1,
  63,9,92,136,28,64,32,201,85,86,6,28,5,64,255,25,248,1,56,8,17,132,137,255,55,116,128,58,15,20,82,135,57,26,121,40,
  164,50,31,137,154,133,25,35,218,51,103,44,131,131,123,31,6,158,86,40,64,135,148,224,45,183,128,22,26,17,131,240,154,14,1,209,
  83,12,13,54,192,255,68,47,28,45,16,21,91,64,222,7,1,197,56,21,39,155,60,138,23,102,213,85,26,85,85,128,128,32,146,171,
  18,11,7,63,144,171,4,4,246,35,27,10,146,174,171,12,26,128,190,80,35,99,180,80,126,54,45,85,126,47,87,176,51,41,20,32,
  101,75,128,139,118,146,116,128,85,56,41,15,176,236,85,37,9,62,146,36,19,30,171,255,97,27,20,71,30,17,119,118,255,17,18,138,
  101,38,60,138,55,70,43,26,142,138,45,61,62,219,1,81,188,64,32,41,20,117,151,142,20,21,163,112,19,12,61,195,128,48,4,24,
};
static const u8 i2_vpchange[] = {
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,176,246,255,255,255,255,255,255,255,255,255,
  223,241,252,255,255,255,255,255,255,255,255,249,253,253,255,255,255,255,255,255,255,255,255,244,252,255,255,255,255,255,255,255,255,234,254,254,255,255,255,255,255,255,255,255,
  253,255,255,255,255,255,255,255,255,255,255,255,246,254,255,255,255,255,255,255,255,255,239,253,254,255,255,255,255,255,255,255,255,254,255,254,255,255,255,255,255,255,255,255,
  255,248,254,255,255,255,255,255,255,255,255,251,255,254,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,253,254,255,255,255,255,255,255,255,255,
  251,254,254,255,255,255,255,255,255,255,255,254,255,254,255,255,255,255,255,255,255,255,255,254,253,255,254,255,255,255,255,255,255,250,255,254,255,254,255,255,255,255,255,255,
  254,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  217,255,255,255,255,255,255,255,255,255,255,225,252,241,253,255,255,254,255,255,255,255,234,250,241,250,253,255,253,254,255,255,255,255,254,255,255,255,255,255,255,255,255,255,
  223,254,254,255,255,255,255,255,255,255,255,238,253,254,254,255,255,255,255,255,255,255,255,248,254,255,255,255,255,255,255,255,255,249,254,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,253,255,255,255,255,255,255,255,255,255,247,254,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,253,254,255,255,255,255,255,255,255,255,252,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,254,254,255,255,255,255,255,255,255,255,
  253,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,254,253,255,255,255,255,255,255,255,255,250,255,255,255,255,255,255,255,255,255,255,
  254,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  186,251,250,255,255,255,255,255,255,255,255,234,251,244,254,255,255,255,255,255,255,255,251,251,243,253,254,255,254,255,255,255,255,255,253,254,255,255,255,255,255,255,255,255,
  236,253,254,255,255,255,255,255,255,255,255,251,253,253,254,254,255,255,255,255,255,255,255,254,254,255,255,255,255,255,255,255,255,254,254,254,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,254,255,255,255,255,255,255,255,255,255,254,254,255,255,255,255,255,255,255,255,255,254,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,254,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  248,255,255,255,255,255,255,255,255,255,255,250,254,252,254,255,255,255,255,255,255,255,248,254,249,253,255,255,255,255,255,255,255,255,253,253,255,255,255,255,255,255,255,255,
  246,253,253,255,255,255,255,255,255,255,255,252,254,251,254,254,255,255,255,255,255,255,255,254,252,255,255,255,255,255,255,255,255,248,254,253,255,255,255,255,255,255,255,255,
  253,255,254,254,255,255,255,255,255,255,255,255,251,254,255,255,255,255,255,255,255,255,245,251,254,255,255,255,255,255,255,255,255,253,253,254,255,255,255,255,255,255,255,255,
  255,251,253,255,255,255,255,255,255,255,255,252,253,254,255,255,255,255,255,255,255,255,255,254,255,255,255,255,255,255,255,255,255,255,252,255,255,255,255,255,255,255,255,255,
  249,255,254,255,255,255,255,255,255,255,255,255,255,254,255,255,255,255,255,255,255,255,255,255,253,255,255,255,255,255,255,255,255,250,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,254,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
};
static const u8 i2_vpinit[] = {
  128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,253,136,254,255,228,219,128,128,128,128,128,
  189,129,242,255,227,213,255,219,128,128,128,106,126,227,252,214,209,255,255,128,128,128,1,98,248,255,236,226,255,255,128,128,128,181,133,238,254,221,234,255,154,128,128,128,
  78,134,202,247,198,180,255,219,128,128,128,1,185,249,255,243,255,128,128,128,128,128,184,150,247,255,236,224,128,128,128,128,128,77,110,216,255,236,230,128,128,128,128,128,
  1,101,251,255,241,255,128,128,128,128,128,170,139,241,252,236,209,255,255,128,128,128,37,116,196,243,228,255,255,255,128,128,128,1,204,254,255,245,255,128,128,128,128,128,
  207,160,250,255,238,128,128,128,128,128,128,102,103,231,255,211,171,128,128,128,128,128,1,152,252,255,240,255,128,128,128,128,128,177,135,243,255,234,225,128,128,128,128,128,
  80,129,211,255,194,224,128,128,128,128,128,1,1,255,128,128,128,128,128,128,128,128,246,1,255,128,128,128,128,128,128,128,128,255,128,128,128,128,128,128,128,128,128,128,
  198,35,237,223,193,187,162,160,145,155,62,131,45,198,221,172,176,220,157,252,221,1,68,47,146,208,149,167,221,162,255,223,128,1,149,241,255,221,224,255,255,128,128,128,
  184,141,234,253,222,220,255,199,128,128,128,81,99,181,242,176,190,249,202,255,255,128,1,129,232,253,214,197,242,196,255,255,128,99,121,210,250,201,198,255,202,128,128,128,
  23,91,163,242,170,187,247,210,255,255,128,1,200,246,255,234,255,128,128,128,128,128,109,178,241,255,231,245,255,255,128,128,128,44,130,201,253,205,192,255,255,128,128,128,
  1,132,239,251,219,209,255,165,128,128,128,94,136,225,251,218,190,255,255,128,128,128,22,100,174,245,186,161,255,199,128,128,128,1,182,249,255,232,235,128,128,128,128,128,
  124,143,241,255,227,234,128,128,128,128,128,35,77,181,251,193,211,255,205,128,128,128,1,157,247,255,236,231,255,255,128,128,128,121,141,235,255,225,227,255,255,128,128,128,
  45,99,188,251,195,217,255,224,128,128,128,1,1,251,255,213,255,128,128,128,128,128,203,1,248,255,255,128,128,128,128,128,128,137,1,177,255,224,255,128,128,128,128,128,
  253,9,248,251,207,208,255,192,128,128,128,175,13,224,243,193,185,249,198,255,255,128,73,17,171,221,161,179,236,167,255,234,128,1,95,247,253,212,183,255,255,128,128,128,
  239,90,244,250,211,209,255,255,128,128,128,155,77,195,248,188,195,255,255,128,128,128,1,24,239,251,218,219,255,205,128,128,128,201,51,219,255,196,186,128,128,128,128,128,
  69,46,190,239,201,218,255,228,128,128,128,1,191,251,255,255,128,128,128,128,128,128,223,165,249,255,213,255,128,128,128,128,128,141,124,248,255,255,128,128,128,128,128,128,
  1,16,248,255,255,128,128,128,128,128,128,190,36,230,255,236,255,128,128,128,128,128,149,1,255,128,128,128,128,128,128,128,128,1,226,255,128,128,128,128,128,128,128,128,
  247,192,255,128,128,128,128,128,128,128,128,240,128,255,128,128,128,128,128,128,128,128,1,134,252,255,255,128,128,128,128,128,128,213,62,250,255,255,128,128,128,128,128,128,
  55,93,255,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,
  202,24,213,235,186,191,220,160,240,175,255,126,38,182,232,169,184,228,174,255,187,128,61,46,138,219,151,178,240,170,255,216,128,1,112,230,250,199,191,247,159,255,255,128,
  166,109,228,252,211,215,255,174,128,128,128,39,77,162,232,172,180,245,178,255,255,128,1,52,220,246,198,199,249,220,255,255,128,124,74,191,243,183,193,250,221,255,255,128,
  24,71,130,219,154,170,243,182,255,255,128,1,182,225,249,219,240,255,224,128,128,128,149,150,226,252,216,205,255,171,128,128,128,28,108,170,242,183,194,254,223,255,255,128,
  1,81,230,252,204,203,255,192,128,128,128,123,102,209,247,188,196,255,233,128,128,128,20,95,153,243,164,173,255,203,128,128,128,1,222,248,255,216,213,128,128,128,128,128,
  168,175,246,252,235,205,255,255,128,128,128,47,116,215,255,211,212,255,255,128,128,128,1,121,236,253,212,214,255,255,128,128,128,141,84,213,252,201,202,255,219,128,128,128,
  42,80,160,240,162,185,255,205,128,128,128,1,1,255,128,128,128,128,128,128,128,128,244,1,255,128,128,128,128,128,128,128,128,238,1,255,128,128,128,128,128,128,128,128,
};
static const u16 i2_vpquant[] = {
  4,5,6,7,8,9,10,10,11,12,13,14,15,16,17,17,18,19,20,20,21,21,22,22,23,23,24,25,25,26,27,28,
  29,30,31,32,33,34,35,36,37,37,38,39,40,41,42,43,44,45,46,46,47,48,49,50,51,52,53,54,55,56,57,58,
  59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,76,77,78,79,80,81,82,83,84,85,86,87,88,89,
  91,93,95,96,98,100,101,102,104,106,108,110,112,114,116,118,122,124,126,128,130,132,134,136,138,140,143,145,148,151,154,157,
  4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,
  36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,60,62,64,66,68,70,72,74,76,
  78,80,82,84,86,88,90,92,94,96,98,100,102,104,106,108,110,112,114,116,119,122,125,128,131,134,137,140,143,146,149,152,
  155,158,161,164,167,170,173,177,181,185,189,193,197,201,205,209,213,217,221,225,229,234,239,245,249,254,259,264,269,274,279,284,
};
typedef struct { const u8 *p; int n, i, range, value, shift; } I2vp;
static I2vp i2_vstart(const u8 *p, int n) { return (I2vp){p, n, 2, 255, (n ? p[0] << 8 : 0) | (n > 1 ? p[1] : 0)}; }
static inline int i2_vbit(I2vp *s, int prob) {
  int v = 1 + (((s->range - 1) * prob) >> 8), bit = s->value >= (v << 8);
  s->range = bit ? s->range - v : v;
  int k = __builtin_clz((u32)s->range) - 24;
  s->range <<= k, s->value = (s->value - (bit ? v << 8 : 0)) << k, s->shift += k;
  if (s->shift >= 8) { s->shift -= 8; if (s->i < s->n) s->value |= s->p[s->i] << s->shift; s->i++; }
  return bit;
}
static int i2_vnum(I2vp *s, int n) { int x = 0; FR(i, n) x = x * 2 + i2_vbit(s, 128); return x; }
static int i2_vdelta(I2vp *s, int n) { if (!i2_vbit(s, 128)) return 0; int v = i2_vnum(s, n); return i2_vbit(s, 128) ? -v : v; }
static int i2_vmode(I2vp *s, const u8 *p) {
  FR(i, 3) if (!i2_vbit(s, p[i])) return i;
  if (!i2_vbit(s, p[3])) return i2_vbit(s, p[4]) ? 5 + i2_vbit(s, p[5]) : 3;
  if (!i2_vbit(s, p[6])) return 4;
  return i2_vbit(s, p[7]) ? 8 + i2_vbit(s, p[8]) : 7;
}
static int i2_vcoeff(I2vp *s, const u8 *prob, int type, u8 *u, u8 *l, const int *quant, int *c) {
  static const u8 band[] = {0,1,2,3,6,4,5,6,6,6,6,6,6,6,6,7}, zig[] = {0,1,4,8,5,2,3,6,9,12,13,10,7,11,14,15};
  static const u8 extra[6][12] = {{159},{165,145},{173,148,140},{176,155,140,135},{180,157,141,134,130},{254,254,243,230,196,177,153,140,133,130,129}};
  int ctx = *u + *l, start = !type, i;
  for (i = start; i < 16; i++) {
    const u8 *p = prob + ((type * 8 + band[i]) * 3 + ctx) * 11;
    if ((ctx || i == start) && !i2_vbit(s, *p)) break;
    if (!i2_vbit(s, p[1])) { ctx = 0; continue; }
    int v = 1;
    if (i2_vbit(s, p[2])) {
      if (!i2_vbit(s, p[3])) v = i2_vbit(s, p[4]) ? 3 + i2_vbit(s, p[5]) : 2;
      else {
        int k = !i2_vbit(s, p[6]) ? 0 : i2_vbit(s, p[8]) ? 4 : 2;
        k += i2_vbit(s, p[k ? k / 2 + 8 : 7]);
        v = 0; for (const u8 *q = extra[k]; *q; q++) v = v * 2 + i2_vbit(s, *q);
        v += (2 << k) + 3;
      }
    }
    ctx = 1 + (v > 1), c[zig[i]] = (int16_t)((i2_vbit(s, 128) ? -v : v) * quant[!!i]);
  }
  *u = *l = i != start;
  return i;
}
static void i2_vinv(int *p, int walsh) {
  FR(pass, 2) FR(i, 4) {
    int *x = p + (pass ? 4 * i : i), s = pass ? 1 : 4, a = x[0], b = x[s], c = x[s * 2], d = x[s * 3], v[4];
    if (walsh) v[0] = a+b+c+d, v[1] = a+b-c-d, v[2] = a-b-c+d, v[3] = a-b+c-d;
    else {
      int u = b + ((b * 20091) >> 16) + ((d * 35468) >> 16), t = ((b * 35468) >> 16) - d - ((d * 20091) >> 16);
      v[0] = a+c+u, v[1] = a-c+t, v[2] = a-c-t, v[3] = a+c-u;
    }
    FR(j, 4) x[s * j] = pass ? (v[j] + 4 - walsh) >> 3 : (int16_t)v[j];
  }
}
static inline u8 i2_vavg(u8 *p) { return (p[-1] + p[0] * 2 + p[1] + 2) >> 2; }
static void i2_vsmall(u8 *p, int s, int mode, u8 *extra) {
  u8 a[18], *v = a + 8; int sum = 4;
  v[0] = p[-s-1], memcpy(v + 1, p - s, 4), memcpy(v + 5, extra ? extra : p - s + 4, 4), v[9] = v[8];
  FR(i, 4) v[-i-1] = p[i * s - 1], sum += v[-i-1] + v[i+1];
  v[-5] = v[-6] = v[-7] = v[-8] = v[-4];
  FR(y, 4) FR(x, 4) {
    int z;
    switch (mode) {
    case 0: z = sum >> 3; break;
    case 1: z = CL(v[x+1] + v[-y-1] - v[0], 0, 255); break;
    case 2: z = i2_vavg(v + x + 1); break;
    case 3: z = i2_vavg(v - y - 1); break;
    case 4: z = i2_vavg(v + 2 + x + y); break;
    case 5: z = i2_vavg(v + x - y); break;
    default: {
      int dir = mode >= 8 ? -1 : 1, t = mode & 1, d = (dir < 0 ? 2 * y : 2 * x) + (t ? 1 : -1) * (dir < 0 ? x : y);
      int k = t && d >= 8 ? d - 2 : d < -1 ? d + 1 : ((d + 1) >> 1) + t;
      z = d >= 0 && d < 8 && !(d & 1) ? (v[dir * k] + v[dir * (k + 1)] + 1) / 2 : i2_vavg(v + dir * k);
    }}
    p[y * s + x] = z;
  }
}
static void i2_vbig(u8 *p, int s, int mode, int w, int left, int up) {
  int dc = 128, count = (left + up) * w;
  if (!mode && count) {
    int a = count / 2;
    if (up) FR(i, w) a += p[i - s];
    if (left) FR(i, w) a += p[i * s - 1];
    dc = a / count;
  }
  FR(y, w) {
    u8 *d = p + y * s;
    if (mode == 1) { int t = d[-1] - p[-s-1]; FR(x, w) d[x] = CL(p[x - s] + t, 0, 255); }
    else if (mode == 2) memcpy(d, p - s, w);
    else memset(d, mode == 3 ? d[-1] : dc, w);
  }
}
static void i2_vfilter(u8 *e, int s, int n, int x, int y, int f, int sharp, int simple) {
  int level = f & 63, limit = level;
  if (!level) return;
  if (sharp) limit = CL(level >> (1 + (sharp > 4)), 1, 9 - sharp);
  int hv = (level >= 40) + (level >= 15);
  FR(dir, 2) for (int i = (dir ? y : x) ? 0 : 4; i < n && (!i || (f & 64)); i += 4) {
    int step = dir ? s : 1, threshold = 2 * level + limit + 4 * !i;
    FR(j, n) {
      u8 *q = e + step * i + j * (dir ? 1 : s), *p = q - step;
      int d = *q - *p, outer = p[-step] - q[step];
      if (2 * abs(d) + abs(outer) / 2 > threshold) continue;
      int strong = simple || abs(p[-step] - *p) > hv || abs(q[step] - *q) > hv;
      if (!simple) {
        int skip = 0;
        FR(k, 3) skip |= abs(p[-k*step] - p[-(k+1)*step]) > limit || abs(q[k*step] - q[(k+1)*step]) > limit;
        if (skip) continue;
      }
      int v = (strong || !i ? CL(outer, -128, 127) : 0) + 3 * d; v = CL(v, -128, 127);
      if (i || strong) {
        int h = MIN(v + 4, 127) >> 3, a = MIN(v + 3, 127) >> 3;
        *p = CL(*p + a, 0, 255), *q = CL(*q - h, 0, 255);
        if (!strong) { h = (h + 1) >> 1; p[-step] = CL(p[-step] + h, 0, 255), q[step] = CL(q[step] - h, 0, 255); }
      } else FR(k, 3) {
        int a = ((3-k) * 9 * v + 63) >> 7;
        p[-k*step] = CL(p[-k*step] + a, 0, 255), q[k*step] = CL(q[k*step] - a, 0, 255);
      }
    }
  }
}
static int i2_chroma(const u8 *p, int x, int y) { return (9 * p[0] + 3 * (p[x] + p[y]) + p[x + y] + 8) >> 4; }
static int i2_vp8(const u8 *p, int n, Img *m) {
  if (n < 11 || (p[0] & 9) || memcmp(p + 3, "\235\1\52", 3)) return 0;
  int w = i2_word(p + 6, 2, 0) & 16383, h = i2_word(p + 8, 2, 0) & 16383, first = (i2_word(p, 4, 0) & 0xffffff) >> 5;
  if (!z_dim(w, h) || !first || first > n - 10) return 0;
  I2vp hdr = i2_vstart(p + 10, first), *s = &hdr, streams[8]; i2_vnum(s, 2);
  int seg = 0, abs = 0, adjust[8] = {0}, tree[3], lf[8] = {0}, delta[6] = {0};
  if (i2_vbit(s, 128)) {
    seg = i2_vbit(s, 128);
    if (i2_vbit(s, 128)) { abs = i2_vbit(s, 128); FR(i, 8) adjust[i] = i2_vdelta(s, 7 - (i >= 4)); }
    if (seg) FR(i, 3) tree[i] = i2_vbit(s, 128) ? i2_vnum(s, 8) : 255;
  }
  int simple = i2_vbit(s, 128), base = i2_vnum(s, 6), sharp = i2_vnum(s, 3);
  if (i2_vbit(s, 128) && i2_vbit(s, 128)) FR(i, 8) lf[i] = i2_vdelta(s, 6);
  int parts = 1 << i2_vnum(s, 2), qi = i2_vnum(s, 7), pos = first + 10, off = pos + 3 * (parts - 1);
  if (off > n) return 0;
  FR(i, parts) {
    int l = i + 1 == parts ? n - off : p[pos] + (p[pos+1] << 8) + (p[pos+2] << 16);
    if (l > n - off) return 0;
    streams[i] = i2_vstart(p + off, l), off += l, pos += 3;
  }
  FR(i, 6) if (i != 1) delta[i] = i2_vdelta(s, 4);
  i2_vbit(s, 128);
  u8 prob[sizeof i2_vpinit];
  FR(i, LEN(prob)) prob[i] = i2_vbit(s, i2_vpchange[i]) ? i2_vnum(s, 8) : i2_vpinit[i];
  int skipprob = i2_vbit(s, 128) ? i2_vnum(s, 8) : -1;
  if (s->i > s->n + 2) return 0;
  int nx = (w + 15) / 16, ny = (h + 15) / 16, stride = nx * 16 + 8, plane = stride * (ny * 16 + 2);
  struct { u8 mode[4], nz[9]; } top[1024] = {0}, left;
  u8 *buf = malloc(plane + plane / 2 + nx * ny); if (!buf) return 0;
  u8 *pix[3] = {buf + stride + 1, buf + plane + stride / 2 + 1, buf + plane + plane / 4 + stride / 2 + 1}, *level = buf + plane + plane / 2;
  FR(k, 3) {
    int st = stride >> !!k;
    memset(pix[k] - st - 1, 127, st);
    FR(i, ny * (16 >> !!k)) pix[k][i * st - 1] = 129;
  }
  FR(my, ny) {
    I2vp *bits = streams + (my & (parts - 1)); memset(&left, 0, sizeof left);
    FR(mx, nx) {
      int group = 0, quant[6], dc[16] = {0}, any = 0;
      if (seg) { int a = i2_vbit(s, *tree); group = 2 * a + i2_vbit(s, tree[1 + a]); }
      int skip = skipprob >= 0 && i2_vbit(s, skipprob), split = !i2_vbit(s, 145), ym = 0;
      if (!split) ym = i2_vbit(s, 156) ? i2_vbit(s, 128) ? 1 : 3 : i2_vbit(s, 163) ? 2 : 0;
      int q = adjust[group] + (abs ? 0 : qi);
      FR(i, 6) quant[i] = i2_vpquant[CL(q + delta[i], 0, 127) + (i & 1) * 128];
      quant[2] *= 2, quant[3] = MAX(8, quant[3] * 155 / 100), quant[4] = MIN(132, quant[4]);
      if (!split) {
        if (skip) left.nz[8] = top[mx].nz[8] = 0;
        else if (i2_vcoeff(bits, prob, 1, top[mx].nz + 8, left.nz + 8, quant + 2, dc)) i2_vinv(dc, 1), any = 1;
      }
      FR(k, 3) {
        int st = stride >> !!k, n4 = k ? 2 : 4, span = n4 * 4, ix = k ? k * 2 + 2 : 0, small = !k && split;
        u8 *block = pix[k] + span * (my * st + mx);
        if (k == 1) ym = !i2_vbit(s, 142) ? 0 : !i2_vbit(s, 114) ? 2 : i2_vbit(s, 183) ? 1 : 3;
        if (!small) i2_vbig(block, st, ym, span, !!mx, !!my);
        if (small && mx == nx - 1) memset(block + 16 - st, block[15 - st], 4);
        FR(y, n4) FR(x, n4) {
          u8 *d = block + 4 * (x + y * st), *u = top[mx].nz + ix + x, *l = left.nz + ix + y;
          if (!k) {
            int mode = small ? i2_vmode(s, i2_vpmodes + (top[mx].mode[x] * 10 + left.mode[y]) * 9) : ym;
            if (small) i2_vsmall(d, st, mode, x == 3 ? block + 16 - st : 0);
            top[mx].mode[x] = left.mode[y] = mode;
          }
          if (skip) { *u = *l = 0; continue; }
          int a[16] = {!k ? dc[4 * y + x] : 0}, end = i2_vcoeff(bits, prob, k ? 2 : small ? 3 : 0, u, l, quant + (k ? 4 : 0), a);
          any |= *u;
          if (end <= 1 && !*a) continue;
          if (end > 1) i2_vinv(a, 0); else { int b = (*a + 4) >> 3; FR(i, 16) a[i] = b; }
          FR(j, 4) FR(i, 4) { int z = d[j * st + i] + a[j * 4 + i]; d[j * st + i] = CL(z, 0, 255); }
        }
      }
      int strength = (abs ? 0 : base) + adjust[group+4] + lf[0] + split * lf[4];
      level[my * nx + mx] = CL(strength, 0, 63) | (split || any) * 64;
      if (s->i > s->n + 2 || bits->i > bits->n + 2) return free(buf), 0;
    }
  }
  if (base) FR(my, ny) FR(mx, nx) FR(k, simple ? 1 : 3) {
    int st = stride >> !!k, span = k ? 8 : 16;
    i2_vfilter(pix[k] + span * (my * st + mx), st, span, mx, my, level[my * nx + mx], sharp, simple);
  }
  if (!(*m = i2_img(w, h)).p) return free(buf), 0;
  FR(y, h) FR(x, w) {
    int i = (y >> 1) * (stride / 2) + (x >> 1);
    int dx = x & 1 ? x + 1 >= w ? 0 : 1 : x ? -1 : 0, dy = (y & 1 ? y + 1 >= h ? 0 : 1 : y ? -1 : 0) * (stride / 2);
    int u = i2_chroma(pix[1] + i, dx, dy), v = i2_chroma(pix[2] + i, dx, dy), t = 19077 * pix[0][y * stride + x] >> 8;
    int r = (t + (26149 * v >> 8) - 14234) >> 6, g = (t - (6419 * u >> 8) - (13320 * v >> 8) + 8708) >> 6, b = (t + (33050 * u >> 8) - 17685) >> 6;
    m->p[y * w + x] = RGBA(CL(r, 0, 255), CL(g, 0, 255), CL(b, 0, 255), 255);
  }
  return free(buf), 1;
}
static const u8 *i2_chunk(Rd *r, Rd *q) {
  if (r->i == r->n) return 0;
  const u8 *id = rdn(r, 4); int n = rd32(r); const u8 *p = rdn(r, n);
  if (n & 1) rd8(r);
  if (!p || r->err) return 0;
  return *q = (Rd){p, n}, id;
}
static const u8 i2_order[19] = {17, 18, 0, 1, 2, 3, 4, 5, 16, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
static inline int i2_bits(z_in *s, int n) { z_fill(s, 0); return z_get(s, n, 0); }
static inline int i2_sym(z_in *s, z_huff *h) { if (h->cnt[0]) return h->cnt[0] - 1; z_fill(s, 0); return z_sym(s, h, 0); }
static int i2_table(z_huff *h, const u8 *a, int n, u16 *sym) {
  int sum = 0, count = 0, one = 0;
  FR(i, n) if (a[i]) sum += 32768 >> a[i], count++, one = i;
  if (count == 1) return h->cnt[0] = one + 1, 1;
  return sum == 32768 && z_huffman(h, a, n, sym);
}
static int i2_tree(z_in *s, z_huff *h, int n, u16 *sym) {
  u8 a[2328] = {0};
  if (i2_bits(s, 1)) {
    int two = i2_bits(s, 1), x = i2_bits(s, i2_bits(s, 1) ? 8 : 1), y = two ? i2_bits(s, 8) : x;
    if (x >= n || y >= n) return 0;
    a[x] = a[y] = 1;
  } else {
    u8 lens[19] = {0}; z_huff cl; u16 st[19]; int k = 4 + i2_bits(s, 4), max = n, prev = 8;
    FR(j, k) lens[i2_order[j]] = i2_bits(s, 3);
    if (!i2_table(&cl, lens, 19, st)) return 0;
    if (i2_bits(s, 1)) max = 2 + i2_bits(s, 2 + 2 * i2_bits(s, 3));
    if (max > n) return 0;
    for (int i = 0; i < n && max--;) {
      int c = i2_sym(s, &cl); if (c < 0 || s->pad > s->c) return 0;
      if (c < 16) { a[i++] = c; if (c) prev = c; }
      else {
        int l = (c == 18 ? 11 : 3) + i2_bits(s, c == 18 ? 7 : c - 14);
        if (l > n - i) return 0;
        if (c == 16) memset(a + i, prev, l);
        i += l;
      }
    }
  }
  return s->pad <= s->c && i2_table(h, a, n, sym);
}
static int i2_dist(int code, int w) {
  static int8_t dx[121], dy[121];
  if (code > 120) return code - 120;
  if (!dy[1]) {
    int k = 1;
    for (int d = 1; d <= 113; d++) for (int y = 7; y >= 0; y--) FR(x, 9) if (x * x + y * y == d) {
      dx[k] = x, dy[k++] = y;
      if (x && y && x != 8) dx[k] = -x, dy[k++] = y;
    }
  }
  return MAX(1, dy[code] * w + dx[code]);
}
static int i2_int(z_in *s, int c) { int e, x = z_unpre(c, 1, &e); return x + 1 + i2_bits(s, e); }
static int i2_sub(int w, int k) { return (w + (1 << k) - 1) >> k; }
static u32 *i2_data(z_in *s, int w, int h, int full) {
  int bits = 0, size = 0, groups = 1, k = 0, mw = 0, n = w * h;
  u32 *meta = 0, *cache = 0, *p = 0; z_huff *tables = 0; u16 *syms = 0;
  if (i2_bits(s, 1)) {
    bits = i2_bits(s, 4); if (!bits || bits > 11) return 0;
    size = 1 << bits;
  }
  if (full && i2_bits(s, 1)) {
    k = 2 + i2_bits(s, 3), mw = i2_sub(w, k); int mh = i2_sub(h, k);
    meta = i2_data(s, mw, mh, 0); if (!meta) return 0;
    FR(i, mw * mh) { int id = (meta[i] >> 8) & 65535; meta[i] = id, groups = MAX(groups, id + 1); }
  }
  int per = 1088 + size, ns[] = {280 + size, 256, 256, 256, 40};
  if (groups > 8192 || groups * 20 > 8ll * (s->n - s->i) + s->c - s->pad) goto done;
  tables = malloc(5 * groups * sizeof *tables), syms = malloc((size_t)groups * per * 2);
  if (!tables || !syms) goto done;
  FR(i, groups) {
    u16 *t = syms + i * per;
    FR(j, 5) { if (!i2_tree(s, tables + i * 5 + j, ns[j], t)) goto done; t += ns[j]; }
  }
  if (bits && !(cache = calloc(size, 4))) goto done;
  p = malloc((size_t)(full ? full : w) * h * 4); if (!p) goto done;
  if (groups == 1 && tables[0].cnt[0] && tables[0].cnt[0] <= 256 && tables[1].cnt[0] && tables[2].cnt[0] && tables[3].cnt[0]) {
    u32 v = RGBA(tables[2].cnt[0]-1, tables[0].cnt[0]-1, tables[1].cnt[0]-1, tables[3].cnt[0]-1);
    FR(i, n) p[i] = v;
    goto done;
  }
  for (int i = 0; i < n;) {
    z_huff *t = tables + (meta ? 5 * meta[((i / w) >> k) * mw + ((i % w) >> k)] : 0);
    int g = i2_sym(s, t), j = i;
    if (g < 0) goto bad;
    if (g < 256) {
      int r = i2_sym(s, t + 1), b = i2_sym(s, t + 2), a = i2_sym(s, t + 3); if ((r | b | a) < 0) goto bad;
      p[i++] = RGBA(b, g, r, a);
    } else if (g < 280) {
      int l = i2_int(s, g - 256), c = i2_sym(s, t + 4); if (c < 0 || l > n - i) goto bad;
      int d = i2_dist(i2_int(s, c), w); if (d > i) goto bad;
      if (l <= d) memcpy(p + i, p + i - d, (size_t)l * 4);
      else FR(q, l) p[i + q] = p[i + q - d];
      i += l;
    } else {
      if (g - 280 >= size) goto bad;
      p[i++] = cache[g - 280];
    }
    if (s->pad > s->c) goto bad;
    if (bits) for (; j < i; j++) cache[(p[j] * 0x1e35a7bdu) >> (32 - bits)] = p[j];
  }
  goto done;
bad:
  free(p), p = 0;
done:
  return free(meta), free(cache), free(tables), free(syms), p;
}
static inline u32 i2_avg(u32 a, u32 b) { return (a & b) + (((a ^ b) & 0xfefefefe) >> 1); }
static inline u32 i2_add(u32 a, u32 b) { return (((a & 0xff00ff) + (b & 0xff00ff)) & 0xff00ff) | (((a & 0xff00ff00) + (b & 0xff00ff00)) & 0xff00ff00); }
static inline u32 i2_swap(u32 c) { return (c & 0xff00ff00) | (CH(c, 0) << 16) | CH(c, 2); }
static inline u32 i2_sat(u32 a, u32 b, u32 c) {
  u32 v = (a & 0xff00ff) + (b & 0xff00ff) + 0x1000100 - (c & 0xff00ff);
  return (v & ((v >> 8 & 0x10001) * 255)) | ((v >> 9 & 0x10001) * 255);
}
static u32 i2_pred(const u32 *p, int w, int mode) {
  u32 l = p[-1], t = p[-w], tl = p[-w - 1], tr = p[1 - w], c = 0;
  switch (mode) {
  case 0: return 0xff000000;
  case 1: return l;
  case 2: return t;
  case 3: return tr;
  case 4: return tl;
  case 5: return i2_avg(i2_avg(l, tr), t);
  case 6: return i2_avg(l, tl);
  case 7: return i2_avg(l, t);
  case 8: return i2_avg(tl, t);
  case 9: return i2_avg(t, tr);
  case 10: return i2_avg(i2_avg(l, tl), i2_avg(t, tr));
  case 11: {
    int s = 0; FR(j, 4) s += abs((int)CH(t, j) - (int)CH(tl, j)) - abs((int)CH(l, j) - (int)CH(tl, j));
    return s < 0 ? l : t;
  }
  case 12: return i2_sat(l, t, tl) | i2_sat(l >> 8, t >> 8, tl >> 8) << 8;
  default:
    FR(j, 4) {
      int a = CH(l, j) + CH(t, j), b = CH(tl, j), v = a / 2 + (a / 2 - b) / 2;
      c |= (u32)CL(v, 0, 255) << (8 * j);
    }
    return c;
  }
}
static int i2_vp8l(const u8 *p, int n, Img *m, int W, int h) {
  z_in s = {p, n};
  if (!W) {
    if (n < 6 || *p != 47) return 0;
    s.i = 1, W = 1 + i2_bits(&s, 14), h = 1 + i2_bits(&s, 14);
    if (!z_dim(W, h) || i2_bits(&s, 4) >= 2) return 0;
  }
  int w = W;
  struct { int type, shift, w; u32 *data; } t[4] = {0};
  int mask = 0, nt = 0; u32 *img = 0;
  while (i2_bits(&s, 1)) {
    int k = i2_bits(&s, 2), i = nt; if (mask & 1 << k) goto done;
    t[i].type = k, mask |= 1 << k, nt++;
    if (k == 2) continue;
    if (k == 3) {
      int num = i2_bits(&s, 8) + 1;
      t[i].w = num, t[i].data = i2_data(&s, num, 1, 0);
      t[i].shift = (num <= 16) + (num <= 4) + (num <= 2), w = i2_sub(w, t[i].shift);
      if (t[i].data) for (int j = 1; j < num; j++) t[i].data[j] = i2_add(t[i].data[j], t[i].data[j - 1]);
    } else {
      int b = 2 + i2_bits(&s, 3);
      t[i].shift = b, t[i].w = i2_sub(w, b), t[i].data = i2_data(&s, t[i].w, i2_sub(h, b), 0);
    }
    if (!t[i].data) goto done;
  }
  if (!(img = i2_data(&s, w, h, W))) goto done;
  for (int i = nt; i--;) {
    int type = t[i].type, b = t[i].shift;
    if (type == 3) {
      int bits = 8 >> b;
      for (int y = h; y--;) for (int x = W; x--;) {
        int q = (img[y * w + (x >> b)] >> (8 + (x * bits & 7))) & ((1 << bits) - 1);
        img[y * W + x] = q < t[i].w ? t[i].data[q] : 0;
      }
      w = W;
    } else if (type == 2) FR(j, w * h) img[j] = i2_add(img[j], CH(img[j], 1) * 65537);
    else FR(y, h) FR(x, w) {
      u32 *q = img + y * w + x, v = t[i].data[(y >> b) * t[i].w + (x >> b)];
      if (!type) {
        u32 pred = !y ? x ? q[-1] : 0xff000000 : !x ? q[-w] : i2_pred(q, w, CH(v, 1));
        *q = i2_add(*q, pred);
      } else {
        int g = (int8_t)CH(*q, 1), r = (int8_t)(CH(*q, 2) + ((int8_t)CH(v, 0) * g >> 5));
        int blue = CH(*q, 0) + ((int8_t)CH(v, 1) * g >> 5) + ((int8_t)CH(v, 2) * r >> 5);
        *q = (*q & 0xff00ff00) | (u32)(u8)r << 16 | (u8)blue;
      }
    }
  }
  FR(i, w * h) img[i] = i2_swap(img[i]);
  *m = (Img){img, w, h};
done:
  FR(i, nt) free(t[i].data);
  return !!img;
}
static int i2_valpha(Rd a, Img *m) {
  if (!a.p) return 1;
  int w = m->w, h = m->h, flags = rd8(&a), f = (flags >> 2) & 3, comp = flags & 3;
  Img mask = {0};
  if (comp > 1 || a.err || (comp ? !i2_vp8l(a.p + 1, a.n - 1, &mask, w, h) : a.n - 1 < w * h)) return 0;
  FR(i, w * h) {
    int v = comp ? CH(mask.p[i], 1) : a.p[1 + i], b = 0;
    u32 *p = m->p + i;
    if (f && i) {
      if (i < w || (f == 1 && i % w)) b = p[-1] >> 24;
      else if (f == 2 || !(i % w)) b = p[-w] >> 24;
      else { int l = p[-1] >> 24, t = p[-w] >> 24, c = p[-w-1] >> 24; b = CL(l + t - c, 0, 255); }
    }
    *p = (*p & 0xffffff) | (u32)(b + v) << 24;
  }
  return free(mask.p), 1;
}
static int i2_vframe(Rd r, Img *m) {
  Rd q, a = {0}; const u8 *id;
  while ((id = i2_chunk(&r, &q))) {
    if (!memcmp(id, "VP8L", 4)) return i2_vp8l(q.p, q.n, m, 0, 0);
    if (!memcmp(id, "ALPH", 4)) a = q;
    if (!memcmp(id, "VP8 ", 4)) return i2_vp8(q.p, q.n, m) && i2_valpha(a, m);
  }
  return 0;
}
static int i2_origin(const u8 *p, int n) {
  Rd r={p,n},q; const u8 *id,*d; int len;
  if (*p=='R') {
    r.i=12; while ((id=i2_chunk(&r,&q))) if (!memcmp(id,"EXIF",4)) return z_exif(q);
  } else while ((id=z_chunk(&r,&d,&len))) if (!memcmp(id,"eXIf",4)) return z_exif((Rd){d,len});
  return 1;
}
static int i2_orient(const u8 *p, int n, Img *m) {
  int o=i2_origin(p,n); if (o<=1) return 1;
  Img d=i2_turn(m,o); if (!d.p) return 0;
  return free(m->p),*m=d,1;
}
static int i2_png(const u8 *p, int n, Img *m) { return png_read(p,n,m) && i2_orient(p,n,m); }
static int i2_webp(const u8 *p, int n, Img *m) {
  return n >= 26 && !memcmp(p, "RIFF", 4) && !memcmp(p + 8, "WEBP", 4) && i2_vframe((Rd){p, n, 12}, m) && i2_orient(p,n,m);
}
static void i2_simple(z_out *o, int x, int two) { z_bits(o, 1 | two << 1 | (x > 1) << 2 | x << 3, x > 1 ? 11 : 4); }
static void i2_wecode(z_out *o, const u32 *f, int n, u8 *len, u16 *code) {
  int used = 0, x = 0, y = 0;
  FR(i, n) if (f[i]) { if (used++) y = i; else x = i; }
  if (used <= 2 && x < 256 && y < 256) {
    i2_simple(o, x, used == 2); if (used == 2) z_bits(o, y, 8), len[x] = len[y] = 1, code[y] = 1;
    return;
  }
  u8 cl[19]; u16 rl[280]; u32 freq[19] = {0};
  z_lens(f, n, 15, len), z_codes(len, n, code, 0);
  int k = z_runs(len, n, rl, freq), nc = 19;
  z_lens(freq, 19, 7, cl); while (nc > 4 && !cl[i2_order[nc - 1]]) nc--;
  z_bits(o, (nc - 4) << 1, 5); FR(i, nc) z_bits(o, cl[i2_order[i]], 3);
  z_bits(o, 0, 1), z_runout(o, rl, k, cl);
}
static int i2_match(const u32 *p, int n, int w, int i, int *tab, int shift, int *dist) {
  int max = MIN(n - i, 4096); if (max < 3) return 0;
  int key = (p[i] * 0x9e3779b1u + p[i + 1] * 0x1e35a7bdu) >> shift, at[] = {i - 1, i - w, tab[key]}, best = 2; tab[key] = i;
  FR(j, 3) {
    int a = at[j]; if (a < 0 || i - a > 1048456 || p[i] != p[a] || p[i + best] != p[a + best]) continue;
    int l = 1; while (l < max && p[i + l] == p[a + l]) l++;
    if (l > best) { *dist = !j ? 2 : j == 1 ? 1 : i - a + 120, best = l; if (l == max) break; }
  }
  return best > 2 ? best : 0;
}
static inline u32 i2_minus(u32 a, u32 b) { return i2_add(a, i2_add(~b, 0x01010101)); }
static void i2_wsolid(z_out *o, u32 c) {
  i2_simple(o, CH(c, 1), 0), i2_simple(o, CH(c, 0), 0), i2_simple(o, CH(c, 2), 0), i2_simple(o, c >> 24, 0), i2_simple(o, 0, 0);
}
static void i2_wpchunk(Buf *b, Img *m) {
  if (b->cap<0 || !io_ok() || !m->p || !z_dim(m->w,m->h)) { b->cap=-1; return; }
  int at = b->n + 8, n = m->w * m->h, w = m->w, shift = MAX(16, __builtin_clz((u32)n | 255)), bytes = 4 << (32 - shift);
  int changes = 0, *tab = 0; u32 *p = m->p, all = *p;
  for (int i = 1; i < n; i++) all &= p[i], changes += p[i] != p[i-1];
  put(b, "VP8L", 4), put32(b, 0), put8(b, 47), put32(b, (w - 1) | (m->h - 1) << 14 | (all >> 24 < 255) << 28);
  z_out o = {b}; int pred = changes > n / 8;
  if (pred) {
    z_bits(&o, 5, 3), z_bits(&o, 1, 3), z_bits(&o, 7, 3), z_bits(&o, 0, 1), i2_wsolid(&o, 0xff000c00);
    FR(i, n) p[i] = i2_minus(i2_swap(p[i]), CH(p[i], 1) * 65537);
    for (int i = n; i--;) {
      u32 guess = i < w ? i ? p[i - 1] : 0xff000000 : i % w ? i2_pred(p + i, w, 12) : p[i - w];
      p[i] = i2_minus(p[i], guess);
    }
  }
  z_bits(&o, 0, 3);
  if (!changes) { i2_wsolid(&o, *p); goto finish; }
  if (!(tab = malloc(bytes))) { b->cap = -1; return; }
  u32 freq[5][280] = {0}; u16 code[5][280] = {0}; u8 len[5][280] = {0};
#define I2_WRITE(j, c) do { int k = (c); if (pass) z_bits(&o, code[j][k], len[j][k]); else freq[j][k]++; } while (0)
  FR(pass, 2) {
    if (pass) FR(j, 5) i2_wecode(&o, freq[j], !j ? 280 : j == 4 ? 40 : 256, len[j], code[j]);
    memset(tab, 255, bytes);
    for (int i=0; i<n && b->cap>=0;) {
      int dist = 0, l = i2_match(p, n, w, i, tab, shift, &dist);
      if (l) {
        int a, c; I2_WRITE(0, 256 + z_pre(l - 1, 1, &a)); if (pass) z_bits(&o, (l - 1) & ((1 << a) - 1), a);
        I2_WRITE(4, z_pre(dist - 1, 1, &c)); if (pass) z_bits(&o, (dist - 1) & ((1 << c) - 1), c);
        i += l;
      } else {
        u32 v = p[i++]; if (!pred) v = i2_swap(v); I2_WRITE(0, CH(v, 1)); I2_WRITE(1, CH(v, 2)); I2_WRITE(2, CH(v, 0)); I2_WRITE(3, CH(v, 3));
      }
    }
  }
#undef I2_WRITE
finish:
  free(tab), z_flush(&o), i2_put32(b, at - 4, b->n - at); if (b->n & 1) put8(b, 0);
}
static void i2_wwebp(Buf *b, Img *m) {
  put(b, "RIFF\0\0\0\0WEBP", 12), i2_wpchunk(b, m), i2_put32(b, 4, b->n - 8);
}
static void i2_linear(float *t) {
  FR(i, 256) { float v = i / 255.f; t[i] = v <= .04045f ? v / 12.92f : powf((v + .055f) / 1.055f, 2.4f); }
}
static int i2_s8(float v) {
  if (!(v > 0)) return 0;
  if (v >= 1) return 255;
  return (int)((v <= .0031308f ? v * 12.92f : 1.055f * powf(v, 1.f / 2.4f) - .055f) * 255 + .5f);
}
static float i2_half(u32 v) {
  int e = (v >> 10) & 31;
  if (v >> 15 || e == 31) return 0;
  if (!e) return v * (1.f / 16777216.f);
  u32 bits = ((v & 1023) << 13) | (u32)(e + 112) << 23; float f; memcpy(&f, &bits, 4); return f;
}
static u16 i2_f16(float v) {
  if (v < 1.f / 16384) return (u16)(v * 16777216 + .5f);
  u32 bits; memcpy(&bits, &v, 4); return (bits - 0x38000000 + 4096) >> 13;
}
static const char *i2_zstr(Rd *r) {
  const u8 *s = r->p + r->i;
  while (r->i < r->n) if (!r->p[r->i++]) return (const char *)s;
  return r->err = 1, "";
}
static float i2_exval(const u8 *p, int i, int t) {
  if (t == 1) return i2_half(i2_word(p + i * 2, 2, 0));
  u32 u = i2_word(p + i * 4, 4, 0); if (!t) return u * (1.f / 4294967295.f);
  float v; memcpy(&v, &u, 4); return v > 0 ? v : 0;
}
static u8 *i2_exunpack(Rd q, int comp, int size) {
  int got = 0; u8 *p;
  if (comp == 1) {
    p = malloc(size); if (!p) return 0;
    while (got < size && !q.err) {
      int c = (int8_t)rd8(&q), n = c < 0 ? -c : c + 1;
      const u8 *s = rdn(&q, c < 0 ? n : 1); if (!s || n > size - got) break;
      if (c < 0) memcpy(p + got, s, n); else memset(p + got, *s, n);
      got += n;
    }
  } else p = z_inflate(q.p, q.n, 0, &got, size);
  if (!p || got != size) return free(p), (u8 *)0;
  for (int i = 1; i < size; i++) p[i] += p[i-1] - 128;
  return p;
}
typedef struct { int off, type; } I2XC;
typedef struct { const char *key; int len, layer; I2XC c[6]; } I2XG;
typedef struct I2EX {
  Rd tab,info,ch; int comp,w,h,x,y,y0,dw,dh,tw,th,bytes,count,groups,part,chunks; I2XG *g; struct I2EX *next; char name[24];
} I2EX;
static int i2_expart(Rd r, int ver, I2EX *e) {
  int dx[2] = {0}, dy[2] = {0}, w[2] = {0}, h[2] = {0}; e->comp = -1;
  for (;;) {
    const char *key = i2_zstr(&r); if (!*key) break;
    i2_zstr(&r); int size = rd32(&r); Rd q = {rdn(&r, size), size}; if (!q.p) return 0;
    if (!strcmp(key, "compression")) e->comp = rd8(&q);
    else if (!strcmp(key, "dataWindow") || !strcmp(key, "displayWindow")) {
      int i = key[1] == 'i'; dx[i] = rd32(&q), dy[i] = rd32(&q);
      u32 a = rd32(&q) - dx[i], b = rd32(&q) - dy[i]; if (a >= IMG_MAX || b >= IMG_MAX || !z_dim(a + 1, b + 1)) return 0;
      w[i] = a + 1, h[i] = b + 1;
    } else if (!strcmp(key, "tiles")) e->tw = rd32(&q), e->th = rd32(&q);
    else if (!strcmp(key,"chunkCount")) e->chunks=rd32(&q);
    else if (!strcmp(key,"name")) memcpy(e->name,q.p,MIN(23,q.n));
    else if (!strcmp(key, "channels")) e->ch = q;
    else if (!strcmp(key, "paintLayers")) e->info = q;
    if (q.err) return 0;
  }
  if (r.err || !e->ch.n || e->comp<0 || e->comp>7 || !w[0]) return 0;
  if ((ver==514 || (ver==4098 && (e->tw || e->th))) && (e->tw<1 || e->th<1 || e->tw>1<<24 || e->th>1<<24)) return 0;
  if (ver!=514 && ver!=4098) e->tw = e->th = 0;
  int view = !!w[1]; int64_t x = (int64_t)dx[0]-dx[view], y = (int64_t)dy[0]-dy[view];
  if (x>=w[view] || y>=h[view] || x<=-w[0] || y<=-h[0]) return 0;
  e->w=w[view], e->h=h[view], e->x=x, e->y=y, e->dw=w[0], e->dh=h[0], e->y0=dy[0], e->tab=r;
  Rd q = e->ch; int nc = MIN(16384, q.n/18);
  if (!nc || !(e->g = calloc(nc+1,sizeof *e->g))) return 0;
  while (q.i<q.n && !q.err) {
    const char *s = i2_zstr(&q); if (!*s) break;
    int fmt = rd32(&q); rd32(&q);
    if (fmt<0 || fmt>2 || rd32(&q)!=1 || rd32(&q)!=1 || ++e->count>nc) goto fail;
    const char *dot = strrchr(s,'.'), *nm = dot ? dot+1 : s;
    int k = -1, len = dot ? (int)(dot-s) : 0;
    if (*nm && !nm[1]) FR(i,6) if ((*nm|32)=="rgbaym"[i]) k=i;
    if (!strcmp(nm,"mask") || !strcmp(nm,"Mask")) k=5;
    if (k<0) k=4, len=strlen(s);
    if (len>255) goto fail;
    int j = len ? e->groups : 0;
    while (j && (len!=e->g[j].len || memcmp(s,e->g[j].key,len))) j--;
    if (!j && len) j=++e->groups, e->g[j].key=s, e->g[j].len=len;
    e->g[j].c[k]=(I2XC){e->bytes,fmt+1}, e->bytes += fmt==1 ? 2 : 4;
  }
  if (!e->bytes || q.err || (u64)e->bytes*e->dw*e->dh>16ull*MEM_MAX) goto fail;
  FR(i,e->groups+1) {
    I2XC *c = e->g[i].c;
    FR(k,3) if (!c[k].type) c[k]=c[4];
  }
  return 1;
fail: free(e->g); e->g=0; return 0;
}
static void i2_exfree(I2EX *e) {
  while (e->next) { I2EX *a=e->next; e->next=a->next,free(a->g),free(a); }
  free(e->g);
}
static int i2_exhead(const u8 *p, int n, I2EX *e) {
  if (n<40 || memcmp(p,"v/1\1",4)) return 0;
  Rd r={p,n,4}; u32 ver=rd32(&r)&~1024u;
  if (ver!=1 && ver!=2 && ver!=514 && ver!=4098) return 0;
  if (ver!=4098) return i2_expart(r,ver,e);
  I2EX *a=e; int parts=0; u64 bytes=0;
  while (r.i<n && r.p[r.i]) {
    if (parts && (parts>=512 || !(a=a->next=calloc(1,sizeof *a)))) goto fail;
    a->part=++parts;
    if (!i2_expart(r,ver,a) || a->chunks<1 || a->w!=e->w || a->h!=e->h) goto fail;
    if ((bytes+=(u64)a->bytes*a->dw*a->dh)>16ull*MEM_MAX) { io_limit(); goto fail; }
    r.i=a->tab.i;
  }
  r.i++;
  for (a=e; a; a=a->next) {
    if (a->chunks>(n-r.i)/8) goto fail;
    a->tab=r,r.i+=a->chunks*8;
  }
  if (parts) return 1;
fail: i2_exfree(e); return 0;
}
static int i2_excolor(const I2XC *c) { return c[0].type || c[1].type || c[2].type; }
static void i2_exrow(u32 *dst, const I2XC *c, const u8 *s, int w, int lo, int hi) {
  const u8 *ch[4]; FR(k,4) ch[k]=s+c[k].off*w;
  for (int i=lo; i<hi; i++) {
    float a = c[3].type ? i2_exval(ch[3],i,c[3].type-1) : 1, inv = a>0 ? 1/a : 1;
    u32 v=(u32)(MIN(1.f,a)*255+.5f)<<24;
    FR(k,3) if (c[k].type) v|=(u32)i2_s8(i2_exval(ch[k],i,c[k].type-1)*inv) << (k*8);
    *dst++=v;
  }
}
typedef struct { u16 lut[65536]; u8 len[65537]; u32 sym[65537], fast[4096]; } I2Piz;
typedef struct { const u8 *p,*end; u32 v; int n; } I2MB;
static u32 i2_msbits(I2MB *b, int n) {
  while (b->n<n) {
    if (b->p==b->end) return b->n=-1,0;
    b->v=(b->v<<8)|*b->p++,b->n+=8;
  }
  return (b->v>>(b->n-=n)) & ((1u<<n)-1);
}
static int i2_unhuf(Rd r, u16 *d, int size, I2Piz *a) {
  int lo=rd32(&r),hi=rd32(&r),bytes=rd32(&r); u32 bits=rd32(&r); rd32(&r);
  const u8 *tab=rdn(&r,bytes);
  if (!tab || lo<0 || hi<=lo || hi>65536 || bits>(u64)(r.n-r.i)*8) return 0;
  I2MB b={tab,tab+bytes}; int count[59]={0},start[59],at=0; u64 code[59],v=0;
  for (int i=lo; i<=hi;) {
    int k=i2_msbits(&b,6);
    if (k>58) i+=k==63 ? 6+i2_msbits(&b,8) : k-57;
    else count[k]++,a->len[i++]=k;
    if (b.n<0 || i>hi+1) return 0;
  }
  for (int k=58; k; k--) code[k]=v,v=(v+count[k])>>1;
  for (int j=1; j<=58; j++) start[j]=at,at+=count[j];
  for (int j=lo; j<=hi; j++) {
    int k=a->len[j]; if (!k) continue;
    a->sym[start[k]++]=j;
  }
  for (int k=1; k<=58; k++) {
    start[k]-=count[k];
    if (code[k]+count[k]>1ull<<k) return 0;
    if (k<=12) FR(i,count[k]) {
      u32 s=(a->sym[start[k]+i]<<6)|k, base=(code[k]+i)<<(12-k);
      FR(j,1<<(12-k)) a->fast[base+j]=s;
    }
  }
  b=(I2MB){r.p+r.i,r.p+r.n}; int n=0;
  while (n<size) {
    u32 sym=~0u;
    if (b.end-b.p>=2) {
      if (b.n<12) b.v=(b.v<<16)|b.p[0]<<8|b.p[1],b.n+=16,b.p+=2;
      u32 s=a->fast[(b.v>>(b.n-12))&4095];
      if (s) sym=s>>6,b.n-=s&63;
    }
    if (sym==~0u) {
      v=0;
      for (int k=1; k<=58; k++) {
        v=(v<<1)|i2_msbits(&b,1);
        if (b.n<0) return 0;
        if (v-code[k]<(u32)count[k]) { sym=a->sym[start[k]+v-code[k]]; break; }
        if (k==58) return 0;
      }
    }
    if (sym==(u32)hi) {
      int run=i2_msbits(&b,8);
      if (b.n<0 || !n || !run || run>size-n) return 0;
      u16 c=d[n-1]; FR(j,run) d[n++]=c;
    } else d[n++]=sym;
  }
  return (u64)(b.p-(r.p+r.i))*8-b.n==bits;
}
static void i2_wave(u16 *a, int step, int small) {
  u16 m=*a,d=a[step];
  if (small) *a=m+(((int16_t)d+1)>>1),a[step]=*a-d;
  else a[step]=m-(d>>1),*a=d+a[step]-32768;
}
static u8 *i2_piz(I2EX *e, const u8 *p, int n, int w, int h, int size) {
  Rd q={p,n}; int lo=rd16(&q), hi=rd16(&q), used=1;
  if (hi>8191 || size>MEM_MAX/8) return 0;
  I2Piz *a=calloc(1,sizeof *a); if (!a) return 0;
  for (int i=lo; i<=hi; i++) {
    int mask=rd8(&q); FR(j,8) if ((mask>>j&1) && i*8+j) a->lut[used++]=i*8+j;
  }
  int len=rd32(&q); Rd r={rdn(&q,len),len};
  u16 *out=r.p ? malloc(size*2) : 0, *s=out ? out+size/2 : 0;
  if (!s || !i2_unhuf(r,s,size/2,a)) return free(a),free(out),(u8 *)0;
  Rd c=e->ch; int pos=0;
  FR(k,e->count) {
    i2_zstr(&c); int step=rd32(&c)==1 ? 1 : 2; c.i+=12;
    for (int m=(1<<(31-__builtin_clz((unsigned)MIN(w,h))))/2; m>0; m>>=1) {
      int nx=w/m,ny=h/m,dx=step*m,dy=w*dx;
      FR(y,ny/2) FR(x,nx) FR(z,step) i2_wave(s+2*y*dy+x*dx+z,dy,used<=16384);
      FR(y,ny) FR(x,nx/2) FR(z,step) i2_wave(s+y*dy+2*x*dx+z,dx,used<=16384);
    }
    FR(y,h) FR(x,w*step) out[pos+y*(e->bytes/2)*w+x]=a->lut[s[y*w*step+x]];
    s+=w*h*step,pos+=w*step;
  }
  return free(a),(u8 *)out;
}
static u8 *i2_b44(I2EX *e, const u8 *p, int n, int w, int h, int size) {
  Rd r={p,n}, ch=e->ch; u8 *d=malloc(size); if (!d) return 0;
  int stride=w*e->bytes, pos=0;
  FR(k,e->count) {
    i2_zstr(&ch); int type=rd32(&ch),linear=rd32(&ch)&1; ch.i+=8;
    if (type!=1) {
      const u8 *a=rdn(&r,w*h*4); if (!a) goto fail;
      FR(j,h) memcpy(d+j*stride+pos,a+j*w*4,w*4);
      pos+=w*4; continue;
    }
    for (int y=0; y<h; y+=4) for (int x=0; x<w; x+=4) {
      u16 v[16]; v[0]=rd16b(&r); int shift=rd8(&r)>>2; if (r.err) goto fail;
      if (shift>=13) { FR(i,15) v[i+1]=*v; }
      else {
        r.i--; const u8 *s=rdn(&r,12); if (!s) goto fail;
        I2MB b={s,s+12}; i2_msbits(&b,6);
        FR(i,15) {
          int j=((i+1)&3)*4+((i+1)>>2);
          v[j]=v[j-(i<3?4:1)]+((int)i2_msbits(&b,6)-32)*(1<<shift);
        }
      }
      FR(j,MIN(h-y,4)) FR(i,MIN(w-x,4)) {
        u16 t=v[4*j+i]; t=t&32768 ? t^32768 : ~t;
        if (linear) t=t>15360 && t<31744 ? i2_f16(8*logf(i2_half(t))) : 0;
        memcpy(d+(y+j)*stride+pos+(x+i)*2,&t,2);
      }
    }
    pos+=w*2;
  }
  return d;
fail: free(d); return 0;
}
static u8 *i2_pxr(I2EX *e, const u8 *p, int n, int w, int h, int size) {
  int got=0; u8 *s=z_inflate(p,n,0,&got,size), *d=s ? malloc(size) : 0;
  if (!d) return free(s), (u8 *)0;
  int at=0, pos=0;
  FR(y,h) {
    Rd r=e->ch;
    FR(k,e->count) {
      i2_zstr(&r); int type=rd32(&r), step=type==1?2:4, bytes=step-(type==2); r.i+=12;
      if (at>got-w*bytes) return free(d),free(s),(u8 *)0;
      u32 a=0; FR(x,w) {
        u32 v=0; FR(j,bytes) v|=(u32)s[at+j*w+x]<<(8*(step-1-j));
        a+=v; FR(j,step) d[pos++]=a>>(8*j);
      }
      at+=w*bytes;
    }
  }
  return free(s), d;
}
typedef int (*I2XFn)(void *, const u8 *, int, int, int);
static int i2_exread(I2EX *e, I2XFn fn, void *ctx) {
  Rd r=e->tab; int tile=!!e->tw, tw=tile?e->tw:e->dw, th=tile?e->th:e->comp==4||e->comp>5?32:e->comp>=3?16:1;
  int nx=(e->dw+tw-1)/tw, blocks=nx*((e->dh+th-1)/th);
  if (!io_ok() || (e->part && blocks>e->chunks) || blocks>(r.n-r.i)/8) return 0;
  if ((u64)MIN(tw,e->dw)*MIN(th,e->dh)*e->bytes>MEM_MAX/4) return io_limit();
  u8 *line=malloc(MIN(tw,e->dw)*e->bytes); if (!line) return 0;
  FR(block,blocks) {
    int at=rd32(&r); if (rd32(&r) || at<8 || at>r.n-8) return free(line),0;
    int x=block%nx*tw, y=block/nx*th, w=MIN(tw,e->dw-x), h=MIN(th,e->dh-y), stride=e->bytes*w, size=stride*h;
    Rd q={r.p,r.n,at}; if (e->part && rd32(&q)!=(u32)(e->part-1)) return free(line),0;
    if (tile) {
      if (rd32(&q)!=(u32)(block%nx) || rd32(&q)!=(u32)(block/nx) || rd32(&q) || rd32(&q)) return free(line),0;
    } else if (rd32(&q)-e->y0!=(u32)y) return free(line),0;
    int n=rd32(&q); const u8 *src=rdn(&q,n); u8 *data=0;
    if (!src || n>size || n<=0) return free(line),0;
    if (n!=size) {
      if (e->comp>=6) data=i2_b44(e,src,n,w,h,size);
      else if (e->comp==5) data=i2_pxr(e,src,n,w,h,size);
      else if (e->comp==4) data=i2_piz(e,src,n,w,h,size);
      else if (e->comp) data=i2_exunpack((Rd){src,n},e->comp,size);
      if (!data) return free(line),0;
    }
    FR(j,h) {
      int v=e->y+y+j; if (v<0 || v>=e->h || e->x+x>=e->w || e->x+x+w<=0) continue;
      const u8 *s=src;
      if (data && e->comp<4) {
        const u8 *a=data+j*stride/2;
        FR(i,stride/2) line[i*2]=a[i], line[i*2+1]=a[i+size/2];
        s=line;
      } else s=(data?data:src)+j*stride;
      if (!fn(ctx,s,w,e->x+x,v) || !io_ok()) return free(data),free(line),0;
    }
    free(data);
  }
  return free(line),1;
}
typedef struct { Img *m; I2XC *c; } I2XF;
static int i2_exline(void *ctx, const u8 *s, int w, int x, int y) {
  I2XF *f=ctx; Img *m=f->m;
  i2_exrow(m->p+y*m->w+MAX(x,0),f->c,s,w,MAX(-x,0),MIN(w,m->w-x)); return 1;
}
static int i2_exr(const u8 *p, int n, Img *m) {
  I2EX e={0}; if (!i2_exhead(p,n,&e)) return 0;
  int i=0; while (i<=e.groups && !i2_excolor(e.g[i].c)) i++;
  int ok=i<=e.groups && (*m=i2_img(e.w,e.h)).p && i2_exread(&e,i2_exline,&(I2XF){m,e.g[i].c});
  return i2_exfree(&e),ok;
}
static void i2_exattr(Buf *b, const char *name, const char *kind, const void *p, int n) {
  put(b,name,strlen(name)+1), put(b,kind,strlen(kind)+1), put32(b,n); if (p) put(b,p,n);
}
static void i2_xch(Buf *b, const char *key, const char *nm) {
  if (key) put(b,key,strlen(key)),put8(b,'.');
  put(b,nm,strlen(nm)+1), put32(b,1), put32(b,0), put32(b,1), put32(b,1);
}
static void i2_xplanes(u16 *p, int stride, int w, int h, const u32 *s, const float *t) {
  FR(j,h) {
    FR(x,w) {
      u32 c=*s++; if (!c) { FR(k,4) p[k*w+x]=0; continue; }
      float a=(c>>24)/255.f;
      p[x]=i2_f16(a); FR(k,3) p[(3-k)*w+x]=i2_f16(a*t[CH(c,k)]);
    }
    if (j+1<h) p+=stride;
  }
}
typedef int (*I2XOut)(u16 *, int, int, int, const float *);
static void i2_exsave(Buf *b, Img *m, int nc, int at, I2XOut layers) {
  if (b->cap<0 || !io_ok() || !m->p || !z_dim(m->w,m->h) || nc<0 || nc>16380) { b->cap=-1; return; }
  int w=m->w,h=m->h,step=w*(nc+4), rows=step>1<<21 ? 1 : 16, blocks=(h+rows-1)/rows;
  if (step>MEM_MAX/8) { b->cap=-1; return; }
  int n=MIN(h,rows)*step*2,box[4]={0,0,w-1,h-1}; float one=1,t[256];
  u8 *p=malloc(2*n); if (!p) { b->cap=-1; return; }
  i2_linear(t);
  FR(k,4) i2_xch(b,0,(const char *[]){"A","B","G","R"}[k]);
  put8(b,0),i2_put32(b,at-4,b->n-at),i2_exattr(b,"compression","compression",rows==16 ? "\3" : "\2",1);
  i2_exattr(b,"dataWindow","box2i",box,16),i2_exattr(b,"displayWindow","box2i",box,16);
  i2_exattr(b,"lineOrder","lineOrder","",1),i2_exattr(b,"pixelAspectRatio","float",&one,4);
  i2_exattr(b,"screenWindowCenter","v2f",box,8),i2_exattr(b,"screenWindowWidth","float",&one,4),put8(b,0);
  int pos=b->n; put(b,0,blocks*8);
  FR(i,blocks) {
    if (b->cap<0) break;
    int y=i*rows,count=MIN(h-y,rows),size=count*step*2; u8 *z=p+n;
    if (layers && !layers((u16 *)p,step,y,count,t)) { b->cap=-1; break; }
    i2_xplanes((u16 *)p+nc*w,step,w,count,m->p+y*w,t);
    FR(j,size/2) z[j]=p[j*2],z[j+size/2]=p[j*2+1];
    for (int j=size; --j;) z[j]+=128-z[j-1];
    i2_put32(b,pos+i*8,b->n),put32(b,y),put32(b,0);
    int begin=b->n; zlib(b,z,size,0);
    if (b->cap<0 || !io_ok()) { b->cap=-1; break; }
    if (b->n-begin>=size) b->n=begin,put(b,p,size);
    i2_put32(b,begin-4,b->n-begin);
  }
  free(p);
}
static void i2_wexr(Buf *b, Img *m) {
  put32(b,0x1312f76),put32(b,2),i2_exattr(b,"channels","chlist",0,0),i2_exsave(b,m,0,b->n,0);
}
static int i2_hline(Rd *r, char *s) {
  int n = 0;
  while (r->i < r->n) { int c = rd8(r); if (c == '\n') return s[n] = 0, 1; if (c != '\r' && n < 127) s[n++] = c; }
  return 0;
}
static int i2_rgbescan(Rd *r, u8 *p, int n) {
  if (n >= 8 && r->i <= r->n-4 && i2_word(r->p + r->i, 4, 1) == (0x02020000u | n)) {
    r->i += 4;
    FR(k, 4) for (int i = 0; i < n;) {
      int code = rd8(r), l = code > 128 ? code - 128 : code;
      if (!l || l > n - i) return 0;
      const u8 *q = rdn(r, code > 128 ? 1 : l); if (!q) return 0;
      FR(j, l) p[4*(i+j)+k] = q[code > 128 ? 0 : j];
      i += l;
    }
  } else for (int i = 0, shift = 0; i < n;) {
    const u8 *q = rdn(r, 4); if (!q) return 0;
    if (*q == 1 && q[1] == 1 && q[2] == 1) {
      if (!i || shift > 16) return 0;
      int l = q[3] << shift; if (l > n-i) return 0;
      FR(j, l) memcpy(p + (i+j)*4, p + (i-1)*4, 4);
      i += l, shift += 8;
    } else memcpy(p+i++*4, q, 4), shift = 0;
  }
  return 1;
}
static int i2_hdr(const u8 *p, int n, Img *m) {
  if (n < 24 || (memcmp(p, "#?RADIANCE", 10) && memcmp(p, "#?RGBE", 6))) return 0;
  Rd r = {p,n}; char s[128]; int xyz = 0, step[2], size[2], dir[2], axis[2], origin = 0;
  while (i2_hline(&r, s) && *s) if (!strncmp(s, "FORMAT=", 7)) {
    xyz = !strcmp(s+7, "32-bit_rle_xyze"); if (!xyz && strcmp(s+7, "32-bit_rle_rgbe")) return 0;
  }
  FR(i, 2) {
    i2_skip(&r); int sign = rd8(&r), k = rd8(&r);
    if ((k != 'X' && k != 'Y') || (sign != '+' && sign != '-')) return 0;
    axis[i] = k == 'Y', dir[i] = sign == (axis[i] ? '-' : '+') ? 1 : -1, size[i] = i2_num(&r);
  }
  if (r.err || axis[0] == axis[1] || !i2_hline(&r, s) || !z_dim(size[0], size[1])) return 0;
  int w = size[axis[0]], h = size[axis[1]];
  if (!(*m = i2_img(w, h)).p) return 0;
  FR(i, 2) { step[i] = dir[i] * (axis[i] ? w : 1); if (step[i] < 0) origin -= step[i] * (size[i]-1); }
  u8 *row = malloc(size[1]*4); if (!row) return 0;
  FR(y, size[0]) {
    if (!i2_rgbescan(&r, row, size[1])) return free(row), 0;
    FR(i, size[1]) {
      u8 *q = row+4*i; float f = q[3] ? ldexpf(1.f, q[3] - 136) : 0;
      float R = q[0]*f, G = q[1]*f, B = q[2]*f;
      if (xyz) {
        float a = 3.24045f*R - 1.53714f*G - .49853f*B, b = -.96927f*R + 1.87601f*G + .04156f*B;
        B = .05564f*R - .20403f*G + 1.05723f*B, R = a, G = b;
      }
      m->p[origin + y*step[0] + i*step[1]] = RGBA(i2_s8(R), i2_s8(G), i2_s8(B), 255);
    }
  }
  return free(row), 1;
}
static void i2_rgberle(Buf *b, const u8 *p, int n) {
  for (int i = 0; i < n;) {
    int j = i+1; while (j < n && j-i < 127 && p[j] == p[i]) j++;
    if (j-i >= 4) put8(b, 128+j-i), put8(b, p[i]);
    else {
      while (j < n && j-i < 128 && !(j+3 < n && p[j] == p[j+1] && p[j] == p[j+2] && p[j] == p[j+3])) j++;
      put8(b, j-i), put(b, p+i, j-i);
    }
    i = j;
  }
}
static void i2_whdr(Buf *b, Img *m) {
  int w = m->w; float t[256]; i2_linear(t);
  u8 *row = malloc(w*4); if (!row) { b->cap = -1; return; }
  putfmt(b, "#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y %d +X %d\n", m->h, w);
  FR(y, m->h) {
    FR(x, w) {
      u32 c = m->p[y*w+x]; int v = MAX(CH(c, 0), MAX(CH(c, 1), CH(c, 2))), e = 0;
      if (v) frexpf(t[v], &e);
      float k = ldexpf(1.f, 8-e);
      FR(j, 4) row[w >= 8 ? j*w+x : x*4+j] = j == 3 ? v ? e+128 : 0 : MIN(255, (int)(k*t[CH(c,j)]+.5f));
    }
    if (w < 8) put(b, row, w*4);
    else { put32b(b, 0x02020000u | w); FR(j, 4) i2_rgberle(b, row+j*w, w); }
  }
  free(row);
}
static int i2_pfm(const u8 *p, int n, Img *m) {
  if (n < 14 || *p != 'P' || (p[1] != 'F' && p[1] != 'f') || p[2] > ' ') return 0;
  Rd r = {p,n,2}; int w = i2_num(&r), h = i2_num(&r), ch = p[1] == 'F' ? 3 : 1;
  char s[128]; i2_skip(&r); if (!i2_hline(&r, s) || !z_dim(w, h) || (n-r.i)/4/ch < w*h) return 0;
  float k = strtof(s, 0); if (!isfinite(k) || !k || !(*m = i2_img(w, h)).p) return 0;
  FR(y, h) FR(x, w) {
    int v[3] = {0};
    FR(j, ch) { u32 bits = k > 0 ? rd32b(&r) : rd32(&r); float f; memcpy(&f, &bits, 4); v[j] = i2_s8(f * fabsf(k)); }
    if (ch == 1) v[1] = v[2] = v[0];
    m->p[(h-1-y)*w+x] = RGBA(v[0], v[1], v[2], 255);
  }
  return !r.err;
}
static void i2_wpfm(Buf *b, Img *m) {
  float t[256]; i2_linear(t), putfmt(b, "PF\n%d %d\n-1.0\n", m->w, m->h);
  if (!z_room(b, m->w * m->h * 12)) return;
  for (int y = m->h; y--;) FR(x, m->w) FR(j, 3) { memcpy(b->p + b->n, t + CH(m->p[y*m->w+x],j), 4); b->n += 4; }
}
typedef struct { u64 lo, hi; } I2BC;
static int i2_grab(I2BC *b, int bits) {
  int v = b->lo & ((1 << bits)-1);
  b->lo = b->lo >> bits | b->hi << (64-bits), b->hi >>= bits; return v;
}
static void i2_bptc(const u8 *p, int bc, int sn, u32 *q) {
  static const u8 wt[3][16] = {{0,21,43,64},{0,9,18,27,37,46,55,64},{0,4,9,13,17,21,26,30,34,38,43,47,51,55,60,64}};
  static const u8 offset[] = {0,19,42,60,80,100,119,138,159,180,203,209,218,230,254};
  static const u16 op[] = {
    1049,1050,1054,160,161,162,84,1053,73,85,30,77,86,286,74,88,542,92,798,1305,
    1053,1309,112,30,286,1050,113,1306,542,1049,114,798,1310,1054,100,73,101,77,102,74,
    104,108,160,161,162,84,2576,73,69,2577,30,77,70,2578,286,74,88,542,92,798,
    160,161,162,68,2576,1053,73,85,2577,77,70,2578,286,74,72,30,542,76,1049,798,
    160,161,162,68,2576,1050,73,69,2577,30,77,86,2578,74,72,286,542,76,1054,798,
    144,1050,145,1049,146,1054,84,1053,73,85,30,77,86,286,74,88,542,92,798,128,
    1053,1050,129,542,1049,130,798,1054,100,73,85,30,77,86,286,74,104,108,128,30,
    1050,129,1305,1049,130,1309,1054,84,1053,73,101,77,86,286,74,88,542,92,798,128,
    286,1050,129,1306,1049,130,1310,1054,84,1053,73,85,30,77,102,74,88,542,92,798,
    96,1053,30,286,1050,97,1305,1306,542,1049,98,1309,798,1310,1054,100,73,101,77,102,
    74,104,108,160,161,162,164,165,166,160,161,162,148,2576,149,2577,150,2578,160,161,
    162,132,2832,2576,133,2833,2577,134,2834,2578,160,161,162,68,3856,3600,3344,3088,2832,2576,
    69,3857,3601,3345,3089,2833,2577,70,3858,3602,3346,3090,2834,2578,
  };
  static const u32 pattern[] = {
    0x50505050,0x40404040,0x54545454,0x54505040,0x50404000,0x55545450,0x55545040,0x54504000,
    0x50400000,0x55555450,0x55544000,0x54400000,0x55555440,0x55550000,0x55555500,0x55000000,
    0x55150100,0x00004054,0x15010000,0x00405054,0x00004050,0x15050100,0x05010000,0x40505054,
    0x00404050,0x05010100,0x14141414,0x05141450,0x01155440,0x00555500,0x15014054,0x05414150,
    0x44444444,0x55005500,0x11441144,0x05055050,0x05500550,0x11114444,0x41144114,0x44111144,
    0x15055054,0x01055040,0x05041050,0x05455150,0x14414114,0x50050550,0x41411414,0x00141400,
    0x00041504,0x00105410,0x10541000,0x04150400,0x50410514,0x41051450,0x05415014,0x14054150,
    0x41050514,0x41505014,0x40011554,0x54150140,0x50505500,0x00555050,0x15151010,0x54540404,
    0xaa685050,0x6a5a5040,0x5a5a4200,0x5450a0a8,0xa5a50000,0xa0a05050,0x5555a0a0,0x5a5a5050,
    0xaa550000,0xaa555500,0xaaaa5500,0x90909090,0x94949494,0xa4a4a4a4,0xa9a59450,0x2a0a4250,
    0xa5945040,0x0a425054,0xa5a5a500,0x55a0a0a0,0xa8a85454,0x6a6a4040,0xa4a45000,0x1a1a0500,
    0x0050a4a4,0xaaa59090,0x14696914,0x69691400,0xa08585a0,0xaa821414,0x50a4a450,0x6a5a0200,
    0xa9a58000,0x5090a0a8,0xa8a09050,0x24242424,0x00aa5500,0x24924924,0x24499224,0x50a50a50,
    0x500aa550,0xaaaa4444,0x66660000,0xa5a0a5a0,0x50a050a0,0x69286928,0x44aaaa44,0x66666600,
    0xaa444444,0x54a854a8,0x95809580,0x96969600,0xa85454a8,0x80959580,0xaa141414,0x96960000,
    0xaaaa1414,0xa05050a0,0xa0a5a5a0,0x96000000,0x40804080,0xa9a8a9a8,0xaaaaaa44,0x2a4a5254,
  };
  static const u8 anchor[] = {
    15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,
    15,2,8,2,2,8,8,15,2,8,2,2,8,8,2,2,
    15,15,6,8,2,8,15,15,2,8,2,2,2,15,15,6,
    6,2,6,8,15,15,2,2,15,15,15,15,15,2,2,15,
    243,131,143,63,248,243,63,143,248,248,246,246,246,245,243,131,
    243,131,248,63,243,131,246,138,53,248,104,166,248,245,175,143,
    248,63,243,165,166,138,152,175,111,243,143,245,63,111,111,143,
    243,63,245,245,245,248,245,250,245,250,248,253,63,252,243,131,
  };
  int e[6][4] = {{0}}, ns, id = 0, bits, extra = 0, rot = 0, swap = 0;
  I2BC b; memcpy(&b,p,16);
  if (bc == 7) {
    static const u8 fmt[8][4] = {{3,4,0,3},{2,6,0,3},{3,5,0,2},{2,7,0,2},{1,5,6,2},{1,7,8,2},{1,7,7,4},{2,5,5,2}};
    if (!*p) { memset(q,0,64); return; }
    int m = __builtin_ctz(*p), rgb = fmt[m][1], alpha = fmt[m][2], pb = m < 2 || m == 3 || m >= 6, lo = 0;
    i2_grab(&b,m+1), ns = fmt[m][0], bits = fmt[m][3];
    if (ns > 1) id = i2_grab(&b,m ? 6 : 4);
    if (m == 4 || m == 5) rot = i2_grab(&b,2), extra = 7-m;
    if (m == 4) swap = i2_grab(&b,1);
    FR(c,3+!!alpha) FR(i,2*ns) e[i][c] = i2_grab(&b,c == 3 ? alpha : rgb);
    FR(i,2*ns) {
      if (pb && (m != 1 || !(i&1))) lo = i2_grab(&b,1);
      FR(c,4) {
        int k = (c == 3 ? alpha : rgb) + pb, v = ((e[i][c]<<pb) | lo) << (8-k);
        e[i][c] = c == 3 && !alpha ? 255 : v | (v >> k);
      }
    }
  } else {
    static const u8 fmt[14][4] = {{10,5,5,5},{7,6,6,6},{11,5,4,4},{11,4,5,4},{11,4,4,5},{9,5,5,5},{8,6,5,5},
      {8,5,6,5},{8,5,5,6},{6,6,6,6},{10,10,10,10},{11,9,9,9},{12,8,8,8},{16,4,4,4}};
    int t = i2_grab(&b,2), m = t < 2 ? t : i2_grab(&b,3)+(t == 3 ? 10 : 2);
    if (m >= 14) { FR(i,16) q[i] = 0xff000000; return; }
    for (int i=offset[m]; i<offset[m+1]; i++) {
      int a = op[i]; e[a>>2&3][a&3] |= i2_grab(&b,a>>4&15) << (a>>8);
    }
    ns = 1 + (m < 10), bits = 5-ns;
    if (ns == 2) id = i2_grab(&b,5);
    int w = fmt[m][0], h = 1 << (w-1);
    for (int i=2*ns-1; i>=0; i--) FR(c,3) {
      int v = e[i][c];
      if (i && m != 9 && m != 10) {
        int d = 1 << (fmt[m][1+c]-1);
        v = (e[0][c] + (v^d) - d) & (2*h-1);
      }
      if (sn) v = (v^h)-h;
      int x = abs(v);
      if (x && w < 15+sn) x = x >= (1 << (w-sn))-1 ? 65535>>sn : ((x<<15)+16384)>>(w-1);
      e[i][c] = v < 0 ? -x : x;
    }
  }
  id += ns == 3 ? 64 : 0;
  u32 pat = ns == 1 ? 0 : pattern[id]; int a = ns == 1 ? 0 : anchor[id];
  u8 w[16]; FR(i,16) w[i] = wt[bits-2][i2_grab(&b,bits-(!i || i == (a&15) || i == a>>4))];
  FR(i,16) {
    int k = 2*(pat&3), wt2 = extra ? wt[extra-2][i2_grab(&b,extra-!i)] : 0; pat >>= 2;
    u8 v[4] = {0,0,0,255};
    FR(c,bc-3) {
      int f = extra && ((c == 3)^swap) ? wt2 : w[i], x = ((64-f)*e[k][c] + f*e[k+1][c] + 32)>>6;
      v[c] = bc == 7 ? x : x <= 0 ? 0 : i2_s8(i2_half(x*31 >> (6-sn)));
    }
    if (rot) { int t = v[rot-1]; v[rot-1] = v[3], v[3] = t; }
    memcpy(q+i,v,4);
  }
}
static u32 i2_565(int c) {
  int r = c >> 11, g = c >> 5 & 63, b = c & 31;
  return RGBA(r<<3 | r>>2, g<<2 | g>>4, b<<3 | b>>2, 255);
}
static void i2_bc4(const u8 *p, u8 *a, int sn) {
  int v[8] = {p[0], p[1], 0, 0, 0, 0, 0, 255};
  if (sn) v[0] ^= 128, v[1] ^= 128;
  int n = v[0] > v[1] ? 7 : 5;
  for (int i = 1; i < n; i++) v[i+1] = ((n-i)*v[0] + i*v[1])/n;
  u64 k; memcpy(&k, p, 8); k >>= 16;
  FR(i,16) a[i] = v[k&7], k >>= 3;
}
static void i2_bc(const u8 *p, int bc, int sn, u32 *q) {
  if (bc >= 6) { i2_bptc(p,bc,sn,q); return; }
  u8 a[16], b[16];
  if (bc >= 4) {
    i2_bc4(p, a, sn);
    if (bc == 5) i2_bc4(p+8, b, sn);
    FR(i,16) q[i] = bc == 4 ? RGBA(a[i],a[i],a[i],255) : RGBA(a[i],b[i],0,255);
    return;
  }
  if (bc == 2) FR(i,16) a[i] = ((p[i/2] >> (i%2*4)) & 15)*17;
  if (bc == 3) i2_bc4(p, a, 0);
  if (bc > 1) p += 8;
  int u = i2_word(p,2,0), v = i2_word(p+2,2,0), four = u > v || bc > 1;
  u32 c[4] = {i2_565(u), i2_565(v), 0xff000000, four ? 0xff000000 : 0}, ix = i2_word(p+4,4,0);
  FR(j,3) {
    unsigned x = CH(c[0],j), y = CH(c[1],j);
    c[2] |= (four ? (x+x+y)/3 : (x+y)/2) << (j*8);
    if (four) c[3] |= (x+y+y)/3 << (j*8);
  }
  FR(i,16) {
    u32 t = c[ix&3]; ix >>= 2;
    q[i] = bc == 1 ? t : (t & 0xffffff) | (u32)a[i]<<24;
  }
}
static int i2_dds(const u8 *p, int n, Img *m) {
  if (n < 128 || memcmp(p, "DDS |\0\0\0", 8) || i2_word(p+76,4,0) != 32) return 0;
  Rd r = {p,n,8}; int flags = rd32(&r), h = rd32(&r), w = rd32(&r), pitch = rd32(&r);
  if (!z_dim(w,h)) return 0;
  r.i = 80;
  int f = rd32(&r), four = rd32(&r), bits = rd32(&r), bc = 0, sn = 0, prem = 0, flt = 0;
  u32 a = rd32(&r), b = rd32(&r), c = rd32(&r), d = rd32(&r); r.i = 128;
  if (f & 4) {
    int t = 0;
    if (!memcmp(p+84,"DX10",4)) {
      t = rd32(&r); rdn(&r,12); prem = (rd32(&r)&7) == 2; if (r.err) return 0;
      if (t >= 70 && t <= 84) bc = (t-70)/3 + 1, sn = t == 81 || t == 84;
      else if (t >= 94 && t <= 99) bc = t >= 97 ? 7 : 6, sn = t == 96;
      else if (t == 2 || t == 10) flt = t == 2 ? 4 : 2;
      else if ((t >= 27 && t <= 29) || (t >= 87 && t <= 93 && t != 89)) {
        bits = 32, a = t < 87 ? 255 : 0xff0000, c = 0xff00ff ^ a, b = 0xff00;
        d = t == 88 || t >= 92 ? 0 : 0xff000000;
      } else if (t == 61) bits = 8, a = b = c = 255, d = 0;
      else if (t == 85 || t == 86) bits = 16, a = t == 85 ? 0xf800 : 0x7c00, b = t == 85 ? 0x7e0 : 0x3e0, c = 31, d = t == 85 ? 0 : 0x8000;
      else return 0;
    } else if (!memcmp(p+84,"DXT",3) && p[87] >= '1' && p[87] <= '5') bc = (p[87]-'0')/2 + 1, prem = !(p[87]&1);
    else if (!memcmp(p+84,"ATI1",4) || !memcmp(p+84,"ATI2",4)) bc = p[87]-'1'+4;
    else if (!memcmp(p+84,"BC4",3) || !memcmp(p+84,"BC5",3)) bc = p[86]-'0', sn = p[87] == 'S';
    else if (four == 113 || four == 116) flt = four == 113 ? 2 : 4;
    else return 0;
  } else if (f & 0x20000) { if (bits == 8 || (bits == 16 && (f & 1))) a = 255, d = bits == 16 ? 0xff00 : 0; b = c = a; }
  else if (f & 2) a = b = c = 0;
  else if (!(f & 64)) return 0;
  if (bc) {
    int k = bc == 1 || bc == 4 ? 8 : 16;
    if (k*((w+3)/4)*((h+3)/4) > n-r.i || !(*m = i2_img(w,h)).p) return 0;
    for (int y=0; y<h; y+=4) for (int x=0; x<w; x+=4) {
      u32 q[16]; i2_bc(p+r.i,bc,sn,q), r.i += k;
      FR(j,MIN(h-y,4)) memcpy(m->p+(y+j)*w+x, q+j*4, MIN(w-x,4)*4);
    }
  } else {
    if (!flt && (bits < 8 || bits > 32 || bits%8)) return 0;
    int k = flt ? flt*4 : bits/8;
    if (!(flags & 8) || pitch < w*k) pitch = w*k;
    if (pitch > (n-r.i)/h || !(*m = i2_img(w,h)).p) return 0;
    FR(y,h) {
      const u8 *q = p+r.i+y*pitch;
      if (k == 4 && a == 255 && b == 65280 && c == 16711680 && d == 0xff000000) { memcpy(m->p+y*w,q,w*4); continue; }
      FR(x,w) {
        if (flt) {
          float v[4]; FR(j,4) v[j] = i2_exval(q,j,flt == 2 ? 1 : 2);
          m->p[y*w+x] = RGBA(i2_s8(v[0]),i2_s8(v[1]),i2_s8(v[2]),(int)(MIN(1.f,v[3])*255+.5f));
        } else {
          u32 t = 0; memcpy(&t,q,k);
          m->p[y*w+x] = RGBA(i2_mask(t,a),i2_mask(t,b),i2_mask(t,c),i2_mask(t,d));
        }
        q += k;
      }
    }
  }
  if (prem) FR(i,w*h) m->p[i] = unpremul(m->p[i]);
  return 1;
}
static void i2_wdds(Buf *b, Img *m) {
  u32 hdr[32] = {0x20534444,124,0x100f,m->h,m->w,m->w*4,[19]=32,65,0,32,255,65280,16711680,0xff000000,4096};
  put(b,hdr,128), put(b,m->p,m->w*m->h*4);
}
static int i2_icns(const u8 *p, int n, Img *m) {
  if (n < 16 || memcmp(p,"icns",4)) return 0;
  Rd r = {p,n,4}, src = {0}; int len = rd32b(&r), best = 0, rgb = 0, ch = 0;
  if (len > n || len < 16) return 0;
  r.n = len;
  const u8 *mask[4] = {0};
  while (r.i <= len-8) {
    const u8 *id = rdn(&r,4); int l = rd32b(&r);
    if (l < 8) return 0;
    const u8 *s = rdn(&r,l-8); if (!s) return 0;
    int size = 0, type = 0, k = 0;
    if (l >= 41 && !memcmp(s,"\x89PNG\r\n\x1a\n",8)) size = i2_word(s+16,4,1);
    else {
      FR(i,4) {
        int u = 16 * "\1\2\3\10"[i];
        if (!memcmp(id,&"s8mkl8mkh8mkt8mk"[4*i],4) && l >= u*u+8) mask[i] = s;
        if (!memcmp(id,&"is32il32ih32it32"[4*i],4) || (i<2 && !memcmp(id,&"icp4icp5"[4*i],4))) size = u, type = 3, k = i;
      }
      if (l > 12 && !memcmp(s,"ARGB",4)) {
        size = !memcmp(id,"ic04",4) ? 16 : !memcmp(id,"ic05",4) ? 32 : !memcmp(id,"icsb",4) ? 18 : 0;
        type = 4;
      }
    }
    if (size > best && size <= 1024) best = size, src = (Rd){s,l-8}, rgb = type, ch = k;
  }
  if (!best) return 0;
  if (!rgb) return png_read(src.p,src.n,m);
  if (ch == 3 || rgb == 4) rdn(&src,4);
  int count = best*best;
  if (!(*m = i2_img(best,best)).p) return 0;
  if (rgb == 3) FR(i,count) m->p[i] = (u32)(mask[ch] ? mask[ch][i] : 255) << 24;
  FR(k,rgb) for (int i=0; i<count;) {
    int c = rd8(&src), l = c < 128 ? c+1 : c-125;
    const u8 *s = rdn(&src,c < 128 ? l : 1); if (!s || l > count-i) return 0;
    FR(j,l) m->p[i++] |= (u32)s[c < 128 ? j : 0] << (8*(rgb == 3 ? k : (k+3)&3));
  }
  return !src.err;
}
static void i2_cursor(Buf *b, Img s) {
  int row = (s.w+31)/32*4;
  u32 hdr[10] = {40,s.w,s.h*2,0x200001,0,(s.w*4+row)*s.h};
  put(b,hdr,40); if (!z_room(b,hdr[5])) return;
  for (int y=s.h; y--;) FR(x,s.w) {
    u32 c = s.p[y*s.w+x], v = RGBA(CH(c,2),CH(c,1),CH(c,0),c>>24);
    memcpy(b->p+b->n,&v,4), b->n += 4;
  }
  for (int y=s.h; y--;) {
    memset(b->p+b->n,0,row);
    FR(x,s.w) if (!(s.p[y*s.w+x]>>24)) b->p[b->n+x/8] |= 128>>(x%8);
    b->n += row;
  }
}
static void i2_icon(Buf *b, Img *m, int type) {
  int start = b->n, cur = type == 1, mac = type == 2, dim = MAX(m->w,m->h), level = 0, top = MIN(dim,256);
  if (mac) { while (level < 6 && (16<<level) < dim) level++; top = 16 << level; }
  int w = MAX(1,(m->w*top + dim/2)/dim), h = MAX(1,(m->h*top + dim/2)/dim);
  Img s = i2_img(mac ? top : w,mac ? top : h); if (!s.p) { b->cap = -1; return; }
  FR(y,h) FR(x,w) {
    int x0 = x*m->w/w, x1 = MAX(x0+1,(x+1)*m->w/w), y0 = y*m->h/h, y1 = MAX(y0+1,(y+1)*m->h/h);
    u32 *d = s.p + (y+(s.h-h)/2)*s.w+x+(s.w-w)/2;
    if (x1 == x0+1 && y1 == y0+1) { *d = m->p[y0*m->w+x0]; continue; }
    u32 a[4] = {0}, n = 0;
    for (int j=y0;j<y1;j++) for (int i=x0;i<x1;i++) {
      u32 v = m->p[j*m->w+i]; FR(c,3) a[c] += CH(v,c)*(v>>24);
      a[3] += v>>24, n++;
    }
    if (a[3]) { FR(c,3) a[c] = (a[c]+a[3]/2)/a[3]; *d = RGBA(a[0],a[1],a[2],(a[3]+n/2)/n); }
  }
  int count = 1; while (top >> count >= 16) count++;
  if (mac) put(b,"icns\0\0\0",8);
  else put32(b,(cur+1)<<16), put16(b,count), put(b,0,count*16);
  for (int i=0; i<count && b->cap >= 0; i++) {
    int at = b->n;
    if (mac) put(b,&"icp4icp5icp6ic07ic08ic09ic10"[4*(level-i)],4), put32(b,0);
    if (cur) i2_cursor(b,s); else png_write(b,&s);
    if (b->cap < 0) break;
    if (mac) i2_put32(b,at+4,__builtin_bswap32(b->n-at));
    else {
      Buf d = {b->p+start+6+i*16,0,16};
      put8(&d,s.w), put8(&d,s.h), put16(&d,0), put16(&d,cur ? s.w/2 : 1), put16(&d,cur ? s.h/2 : 32);
      put32(&d,b->n-at), put32(&d,at-start);
    }
    if (i+1 == count) break;
    w = MAX(s.w/2,1), h = MAX(s.h/2,1);
    FR(y,h) FR(x,w) {
      u32 *p = s.p+y*2*s.w+x*2; int dy = s.h > 1 ? s.w : 0, dx = s.w > 1;
      s.p[y*w+x] = unpremul(mix(mix(premul(p[0]),premul(p[dx]),128),mix(premul(p[dy]),premul(p[dy+dx]),128),128));
    }
    s.w = w, s.h = h;
  }
  if (mac) i2_put32(b,start+4,__builtin_bswap32(b->n-start));
  free(s.p);
}
static void i2_wico(Buf *b, Img *m) { i2_icon(b,m,0); }
static void i2_wcur(Buf *b, Img *m) { i2_icon(b,m,1); }
static void i2_wicns(Buf *b, Img *m) { i2_icon(b,m,2); }

typedef struct { double w, c[3]; } I2e;
typedef struct { int lo, hi, ax; double v, w; } I2box;
static int i2_ax;
static int i2_cmp(const void *a, const void *b) { double d = ((const I2e *)a)->c[i2_ax] - ((const I2e *)b)->c[i2_ax]; return (d > 0) - (d < 0); }
static I2box i2_score(const I2e *e, int lo, int hi, u32 *color) {
  double s[3] = {0}, q[3] = {0}, w = 0; I2box b = {lo, hi};
  for (int i = lo; i < hi; i++) {
    w += e[i].w;
    FR(j, 3) { double v = e[i].c[j]; s[j] += e[i].w * v, q[j] += e[i].w * v * v; }
  }
  b.w = w;
  if (hi > lo + 1) FR(j, 3) { double v = (q[j] - s[j] * s[j] / w) * (j == 1 ? 4 : j ? 2 : 3); if (v > b.v) b.v = v, b.ax = j; }
  *color = RGBA(s[0] / w + .5, s[1] / w + .5, s[2] / w + .5, 255);
  return b;
}
static int i2_bin(u32 c) { return ((c >> 3) & 31) | ((c >> 6) & 992) | ((c >> 9) & 31744); }
static int i2_exact(const Img *m, u32 *pal, u8 *ix, int t) {
  int n = m->w * m->h, np = t; u16 h[512] = {0};
  FR(i, n) {
    u32 c = m->p[i]; if (c >> 24 < 128) { ix[i] = 0; continue; }
    c |= 0xff000000; u32 j = c * 2654435761u >> 23; while (h[j] && pal[h[j] - 1] != c) j = (j + 1) & 511;
    if (!h[j]) { if (np == 256) return 0; pal[np++] = c, h[j] = np; }
    ix[i] = h[j] - 1;
  }
  return np;
}
static int i2_quant(const Img *m, u32 *pal, u8 *ix, int t) {
  int w = m->w, n = w * m->h, np = i2_exact(m,pal,ix,t);
  if (np) return np;
  I2e *e = calloc(32768, sizeof *e); I2box box[256]; int ne = 0; if (!e) return 0;
  FR(i, n) if (m->p[i] >> 24 >= 128) { I2e *b = e + i2_bin(m->p[i]); b->w++; FR(j, 3) b->c[j] += CH(m->p[i], j); }
  FR(i, 32768) if (e[i].w) { FR(j, 3) e[i].c[j] /= e[i].w; e[ne++] = e[i]; }
  box[t] = i2_score(e, 0, ne, pal + t);
  for (np = t + 1; np < 256; np++) {
    int k = t; for (int i = t + 1; i < np; i++) if (box[i].v > box[k].v) k = i;
    I2box b = box[k]; if (b.v <= 0) break;
    i2_ax = b.ax, qsort(e + b.lo, b.hi - b.lo, sizeof *e, i2_cmp);
    int j = b.lo + 1; for (double sum = e[b.lo].w; j < b.hi - 1 && sum < b.w / 2;) sum += e[j++].w;
    box[k] = i2_score(e, b.lo, j, pal + k), box[np] = i2_score(e, j, b.hi, pal + np);
  }
  free(e); u16 *map = calloc(32768, 2); int *er = calloc((w + 2) * 6, sizeof(int));
  if (!map || !er) return free(map), free(er), 0;
  FR(y, m->h) {
    int d = y & 1 ? -1 : 1, *cu = er + (y & 1) * 3 * (w + 2) + 3, *nx = er + (~y & 1) * 3 * (w + 2) + 3;
    memset(nx - 3, 0, sizeof(int) * 3 * (w + 2));
    for (int i = 0, x = d > 0 ? 0 : w - 1; i < w; i++, x += d) {
      int p = y * w + x, v[3]; u32 c = m->p[p]; if (c >> 24 < 128) { ix[p] = 0; continue; }
      FR(j, 3) v[j] = CL((int)CH(c, j) + cu[x * 3 + j] / 16, 0, 255);
      int k = i2_bin(RGBA(v[0], v[1], v[2], 255));
      if (!map[k]) {
        int bd = 1 << 30;
        for (int a = t; a < np; a++) {
          int r = v[0] - (int)CH(pal[a], 0), g = v[1] - (int)CH(pal[a], 1), b = v[2] - (int)CH(pal[a], 2), dist = 3 * r * r + 4 * g * g + 2 * b * b;
          if (dist < bd) bd = dist, map[k] = a + 1;
        }
      }
      ix[p] = map[k] - 1;
      FR(j, 3) { int a = v[j] - (int)CH(pal[ix[p]], j); cu[(x + d) * 3 + j] += a * 7, nx[(x - d) * 3 + j] += a * 3, nx[x * 3 + j] += a * 5, nx[(x + d) * 3 + j] += a; }
    }
  }
  return free(map), free(er), np;
}
typedef struct { Buf *b; u32 acc; int n; u8 k[256]; } I2bits;
static void i2_out(I2bits *s, int c, int sz) {
  if (sz > 0) s->acc |= (u32)c << s->n, s->n += sz;
  for (; s->n >= 8 || (sz < 0 && s->n > 0); s->acc >>= 8, s->n -= 8) if (s->k[++s->k[0]] = s->acc, s->k[0] == 255) put(s->b, s->k, 256), s->k[0] = 0;
  if (sz < 0) { if (s->k[0]) put(s->b, s->k, s->k[0] + 1); put8(s->b, 0); }
}
static void i2_lzw(Buf *b, const u8 *px, int n, int mb) {
  I2bits s = {b}; int clr = 1 << mb, nx = clr + 2, sz = mb + 1, p = n ? px[0] : 0;
  u32 *key = calloc(8192, sizeof(u32)); u16 repeat[4096] = {0}; if (!key) { b->cap = -1; return; }
  put8(b, mb), i2_out(&s, clr, sz);
  for (int i = 1; i < n; i++) {
    int c = px[i], same = c == px[i-1];
    if (same && repeat[p]) { p = repeat[p]; continue; }
    u32 k = (u32)p << 8 | c, h = k * 2654435761u >> 19;
    while (key[h] && key[h] >> 12 != k) h = (h + 1) & 8191;
    if (key[h]) { p = key[h] & 4095; continue; }
    i2_out(&s, p, sz), sz += nx >= 1 << sz;
    if (nx < 4095) { if (same) repeat[p] = nx; key[h] = k << 12 | nx++; }
    else i2_out(&s, clr, sz), memset(key, 0, sizeof(u32) * 8192), memset(repeat, 0, sizeof repeat), nx = clr + 2, sz = mb + 1;
    p = c;
  }
  if (n) i2_out(&s, p, sz), sz += nx >= 1 << sz;
  i2_out(&s, clr + 1, sz), i2_out(&s, 0, -1), free(key);
}

static int i2_gifpg(Buf *b, const Img *m, int delay, int x, int y, u32 plays, int keep) {
  int n = m->w * m->h, t = delay >= 0 && D.bg >> 24 < 255, bits = 1, local = !!b->n; u32 pal[256] = {0}; u8 *ix = malloc(n); if (!ix) return 0;
  if (!t) FR(i, n) t |= m->p[i] >> 24 < 128;
  int np = i2_quant(m, pal, ix, t); if (!np) return free(ix), 0;
  while (1 << bits < np) bits++;
  if (!local) {
    put(b, "GIF89a", 6), put16(b, m->w), put16(b, m->h), put8(b, 0xf0 | (bits - 1)), put16(b, 0);
    FR(i, 1 << bits) put(b, pal + i, 3);
    if (delay>=0 && plays!=1) put(b,"\x21\xff\13NETSCAPE2.0\3\1",16),put16(b,plays ? MIN(65535u,plays-1) : 0),put8(b,0);
  }
  if (t || delay >= 0) put(b, "\x21\xf9\4", 3), put8(b, delay < 0 ? 1 : !t ? 4 : keep ? 5 : 9), put16(b, MAX(0, delay)), put16(b, 0);
  put8(b, 0x2c), put16(b, x), put16(b, y), put16(b, m->w), put16(b, m->h), put8(b, local ? 127 + bits : 0);
  if (local) FR(i, 1 << bits) put(b, pal + i, 3);
  if (b->cap>=0) i2_lzw(b,ix,n,MAX(bits,2));
  return free(ix),b->cap>=0 && io_ok();
}
static void i2_wgif(Buf *b, Img *m) { if (i2_gifpg(b, m, -1, 0, 0, 1, 0)) put8(b, 0x3b); }
static int i2_pack(Buf *b, const u8 *p, int n, int mode) {
  int count = 0;
  for (int i=0,j; i<n; i=j) {
    int e = MIN(n,i+127); j = i+1;
    while (j<e && p[j] == p[i]) j++;
    if (j-i >= 3) put8(b,mode ? j-i : 1-(j-i)), put8(b,p[i]);
    else {
      while (j<e && (j+2>=n || p[j]!=p[j+1] || p[j]!=p[j+2])) j++;
      put8(b,mode == 2 ? 128+j-i : mode ? i-j : j-i-1), put(b,p+i,j-i);
    }
    count++;
  }
  return count;
}
static int i2_sgi(const u8 *p, int n, Img *m) {
  if (n < 512 || p[0]!=1 || p[1]!=218 || p[2]>1 || (p[3]!=1 && p[3]!=2)) return 0;
  Rd r = {p,n,4}; int dim = rd16b(&r), w = rd16b(&r), h = rd16b(&r), ch = rd16b(&r), b = p[3], packed = p[2];
  if (dim<1 || dim>3 || !z_dim(w,h) || ch<1 || ch>4 || i2_word(p+104,4,1)>1) return 0;
  int rows = ch*h;
  if ((packed ? 8 : w*b) > (n-512)/rows || !(*m = i2_img(w,h)).p) return 0;
  FR(i,rows) {
    int pos = 512 + i*w*b, len = w*b, k = i/h;
    if (packed) pos = i2_word(p+512+4*i,4,1), len = i2_word(p+512+4*(i+rows),4,1);
    if (pos<512 || len<0 || len>n-pos) return 0;
    const u8 *a = p+pos;
    u32 *dst = m->p+(h-1-i%h)*w;
    for (int x=0; x<w;) {
      int l = w, run = 0;
      if (packed) {
        if (len<b) return 0;
        l = a[b-1]&127, run = !(a[b-1]&128), a += b, len -= b;
      }
      int use = run ? b : l*b;
      if (!l || l>w-x || use>len) return 0;
      FR(j,l) {
        u32 v = a[run ? 0 : j*b];
        if (!k) dst[x] = (ch&1 ? 0xff000000 : 0) | (p[107] ? RGBA((v&7)*255/7,(v>>3&7)*255/7,(v>>6)*85,0) : ch<3 ? v*65793 : v);
        else dst[x] |= v << (ch == 2 ? 24 : k*8);
        x++;
      }
      a += use, len -= use;
    }
  }
  return 1;
}
static void i2_splanar(Buf *b, Img *m, int gray) {
  int w = m->w, h = m->h, ch = gray ? 1 : i2_opaque(m) ? 3 : 4, rows = h*ch;
  put32b(b,0x01da0101), put16b(b,gray ? 2 : 3), put16b(b,w), put16b(b,h), put16b(b,ch);
  put32b(b,0), put32b(b,255), put(b,0,492+rows*8);
  u8 line[IMG_MAX];
  for (int i=0; i<rows && b->cap>=0; i++) {
    int at = b->n; const u32 *q = m->p+(h-1-i%h)*w;
    FR(j,w) line[j] = gray ? (u32)i2_gray(q[j]) : q[j]>>(8*(i/h));
    i2_pack(b,line,w,2), put8(b,0);
    i2_put32(b,512+i*4,__builtin_bswap32(at)), i2_put32(b,512+(i+rows)*4,__builtin_bswap32(b->n-at));
  }
}
static void i2_wsgi(Buf *b, Img *m) { i2_splanar(b,m,0); }
static void i2_wbw(Buf *b, Img *m) { i2_splanar(b,m,1); }
static int i2_ras(const u8 *p, int n, Img *m) {
  if (n<32 || memcmp(p,"\x59\xa6\x6a\x95",4)) return 0;
  Rd r = {p,n,4}; int w = rd32b(&r), h = rd32b(&r), b = rd32b(&r); rd32b(&r);
  int type = rd32b(&r), map = rd32b(&r), size = rd32b(&r);
  if (!z_dim(w,h) || (b!=1 && b!=8 && b!=24 && b!=32) || type<0 || type>3 || size<0 || size>n-32) return 0;
  const u8 *c = rdn(&r,size); int stride = (w*b+15)/16*2, count = stride*h, np = map==1 ? size/3 : 0;
  if (np>256 || (type==2 ? (int64_t)(n-r.i)*256 : n-r.i)<count) return 0;
  u32 pal[256]; FR(i,256) pal[i] = i<np ? RGBA(c[i],c[i+np],c[i+np*2],255) : 0xff000000 | (b==1 ? i ? 0 : 0xffffff : i*65793);
  const u8 *data = p+r.i; u8 *own = 0;
  if (type==2) {
    own = malloc(count); if (!own) return 0;
    for (int i=0; i<count;) {
      int v = rd8(&r), l = 1; if (v==128 && (l += rd8(&r))>1) v = rd8(&r);
      if (r.err || l>count-i) return free(own),0;
      memset(own+i,v,l), i += l;
    }
    data = own;
  }
  if (!(*m = i2_img(w,h)).p) return free(own),0;
  FR(y,h) FR(x,w) {
    const u8 *s = data+y*stride+x*b/8+(b==32);
    m->p[y*w+x] = b==1 ? pal[(*s>>(7-x%8))&1] : b==8 ? pal[*s] : type==3 ? RGBA(s[0],s[1],s[2],255) : RGBA(s[2],s[1],s[0],255);
  }
  return free(own),1;
}
static void i2_wras(Buf *b, Img *m) {
  int w = m->w, h = m->h, size = (w*3+(w&1))*h;
  put32b(b,0x59a66a95), put32b(b,w), put32b(b,h), put32b(b,24), put32b(b,size), put32b(b,1), put(b,0,8);
  if (!z_room(b,size)) return;
  FR(y,h) {
    FR(x,w) { u32 c = m->p[y*w+x]; u8 *p = b->p+b->n; p[0] = c>>16, p[1] = c>>8, p[2] = c, b->n += 3; }
    if (w&1) b->p[b->n++] = 0;
  }
}
static int i2_iff(const u8 *p, int n, Img *m) {
  if (n<40 || memcmp(p,"FORM",4)) return 0;
  int pbm = !memcmp(p+8,"PBM ",4), acbm = !memcmp(p+8,"ACBM",4);
  if (!pbm && !acbm && memcmp(p+8,"ILBM",4)) return 0;
  Rd r = {p,n,12}, body = {0}; int w = 0, h = 0, np = 0, b = 0, mask = 0, tr = 0, comp = 0, mode = 0;
  u32 pal[256]; FR(i,256) pal[i] = 0xff000000;
  while (r.i<=n-8) {
    const u8 *id = rdn(&r,4); int l = rd32b(&r);
    const u8 *q = rdn(&r,l); if (!q) return 0;
    if (!memcmp(id,"BMHD",4) && l>=20) {
      w = i2_word(q,2,1), h = i2_word(q+2,2,1), b = q[8], mask = q[9], comp = q[10], tr = i2_word(q+12,2,1);
    } else if (!memcmp(id,"CMAP",4)) {
      np = MIN(l/3,256);
      FR(i,np) pal[i] = RGBA(q[3*i],q[3*i+1],q[3*i+2],255);
    } else if (!memcmp(id,"CAMG",4) && l>=4) mode = i2_word(q,4,1);
    else if (!memcmp(id,acbm ? "ABIT" : "BODY",4)) { body = (Rd){q,l}; break; }
    if (l&1) rd8(&r);
  }
  if (!body.p || !z_dim(w,h) || b<1 || (b>8 && b!=24 && b!=32) || comp>1 || mask>2 || (pbm && (b!=8 || mask==1))) return 0;
  int npix = pbm ? 1 : b+(mask==1), pitch = pbm ? (w+1)&~1 : (w+15)/16*2, need = npix*pitch*h;
  u8 *own = comp ? unpackbits(body.p,body.n,need) : 0;
  const u8 *raw = comp ? own : body.n>=need ? body.p : 0;
  if (!raw || !(*m = i2_img(w,h)).p) return free(own),0;
  int ham = (mode&2048) && (b==6 || b==8), low = ham ? b-2 : 0;
  if (!np && b<=8) FR(i,1<<b) pal[i] |= i*255/((1<<b)-1)*65793;
  if (b==6 && ((mode&128) || (!ham && np==32))) FR(i,32) pal[32+i] = 0xff000000 | ((pal[i]>>1)&0x7f7f7f);
  FR(y,h) {
    const u8 *row = raw+y*pitch*(acbm ? 1 : npix);
    int step = pitch*(acbm ? h : 1); u32 last = pal[0];
    FR(x,w) {
      u32 v = 0; int bit = 128>>(x%8);
      if (pbm) v = row[x]; else FR(k,b) if (row[step*k+x/8]&bit) v |= 1u<<k;
      if (ham && (v>>low)) {
        int shift = "\0\20\0\10"[v>>low], a = (v << (8-low))&255;
        if (low==4) a |= a>>4; else a |= (last>>shift)&3;
        last = (last&~(255u<<shift)) | ((u32)a<<shift);
      } else last = b<=8 ? pal[v] : b==24 ? v | 0xff000000 : v;
      int clear = (mask==1 && !(row[step*b+x/8]&bit)) || (mask==2 && v==(u32)tr);
      m->p[y*w+x] = clear ? 0 : last;
    }
  }
  return free(own),1;
}
static void i2_iform(Buf *out, Img *m, int mode) {
  int pbm = mode==1, acbm = mode==2;
  int w = m->w, h = m->h, t = !i2_opaque(m), b = 1, soft = 0;
  if (t && !mode) FR(i,w*h) soft |= (m->p[i]>>24) != 0 && (m->p[i]>>24) != 255;
  u32 pal[256] = {0}; u8 *ix = soft ? 0 : malloc(w*h); if (!soft && !ix) { out->cap=-1; return; }
  int np = mode ? i2_quant(m,pal,ix,t) : soft ? 0 : i2_exact(m,pal,ix,t);
  if (!np && mode) { out->cap=-1; free(ix); return; }
  if (pbm) b = 8; else if (!np) b = t ? 32 : 24; else while (1<<b < np) b++;
  int mask = t && b<24 ? 1+!!mode : 0, packed = !acbm && (!pbm || !(w&1)), pitch = pbm ? (w+1)&~1 : (w+15)/16*2;
  put(out,"FORM\0\0\0",8), put(out,pbm ? "PBM " : acbm ? "ACBM" : "ILBM",4), put(out,"BMHD",4), put32b(out,20);
  put16b(out,w), put16b(out,h), put32(out,0), put8(out,b), put8(out,mask), put8(out,packed), put8(out,0);
  put16b(out,0), put16b(out,257), put16b(out,w), put16b(out,h);
  if (np) {
    put(out,"CMAP",4), put32b(out,3*(1<<b));
    FR(i,1<<b) put(out,pal+i,3);
  }
  put(out,acbm ? "ABIT\0\0\0" : "BODY\0\0\0",8);
  int at = out->n; u8 row[IMG_MAX];
  if (acbm) put(out,0,b*pitch*h);
  for (int y=0; y<h && out->cap>=0; y++) {
    if (pbm) { memcpy(row,ix+y*w,w); if (!packed) row[w] = 0, put(out,row,pitch); else i2_pack(out,row,pitch,0); continue; }
    FR(k,b+(mask==1)) {
      memset(row,0,pitch);
      FR(x,w) {
        int i = y*w+x; u32 v = k==b ? m->p[i]>>31 : ((np ? (u32)ix[i] : m->p[i])>>k)&1;
        row[x/8] |= v<<(7-x%8);
      }
      if (acbm) memcpy(out->p+at+(k*h+y)*pitch,row,pitch); else i2_pack(out,row,pitch,0);
    }
  }
  free(ix), i2_put32(out,at-4,__builtin_bswap32(out->n-at));
  if (out->n&1) put8(out,0);
  i2_put32(out,4,__builtin_bswap32(out->n-8));
}
static void i2_wiff(Buf *b, Img *m) { i2_iform(b,m,0); }
static void i2_wlbm(Buf *b, Img *m) { i2_iform(b,m,1); }
static void i2_wacbm(Buf *b, Img *m) { i2_iform(b,m,2); }
static void i2_wpng(Buf *b, Img *m) { png_write(b, m); }
static void i2_wjpg(Buf *b, Img *m) { jpg_write(b, m, A.quality); }
#define I2R(x, read) static int i2_r##x(const char *nm, const u8 *p, int n) { Img m = {0}; int ok = read(p, n, &m); return i2_end(nm, &m, ok); }
#define I2S(x, white) static int i2_s##x(Buf *b) { Img m = i2_scaled(D.f, CL(A.image_scale, 1, 64)); if (!m.p) return 0; if (white) FR(i, m.w * m.h) m.p[i] = over(~0u, premul(m.p[i])); i2_w##x(b, &m); return free(m.p), b->n>0 && b->cap>=0 && io_ok(); }
I2R(png, i2_png) I2S(png, 0)
I2R(jpg, jpg_read) I2S(jpg, 0)
I2S(gif, 0)
I2R(webp, i2_webp) I2S(webp, 0)
I2R(tif, i2_tif) I2S(tif, 0)
I2R(bmp, i2_bmp) I2S(bmp, 0)
I2R(ico, i2_ico) I2S(ico, 0)
I2R(tga, i2_tga) I2S(tga, 0)
I2R(pcx, i2_pcx) I2S(pcx, 1)
I2R(qoi, i2_qoi) I2S(qoi, 0)
I2R(ppm, i2_pnm) I2S(ppm, 1)
I2S(pam, 0) I2S(pgm, 1) I2S(pbm, 1) I2S(bw, 1) I2S(acbm, 0)
I2S(ff, 0)
I2R(exr, i2_exr) I2S(exr, 0)
I2R(hdr, i2_hdr) I2S(hdr, 1)
I2R(pfm, i2_pfm) I2S(pfm, 1)
I2R(dds, i2_dds) I2S(dds, 0)
I2R(sgi, i2_sgi) I2S(sgi, 0)
I2R(ras, i2_ras) I2S(ras, 1)
I2R(iff, i2_iff) I2S(iff, 0) I2S(lbm, 1)
I2R(icns, i2_icns) I2S(icns, 0) I2S(cur, 0)
#define I2HOST(x) static void i2_w##x(Buf *b, Img *m) { if (!host_codec || !host_codec(#x, b, m, A.quality)) b->cap = -1; } I2S(x,0)
I2HOST(heic) I2HOST(avif) I2HOST(jxl) I2HOST(jp2)
#define I2F(x, ext, name) {ext, name, FM_IMAGE | FM_OPEN | FM_SAVE, i2_r##x, i2_s##x}
static const Fmt image_fmts[] = {
  I2F(png, "png", "PNG image"),
  I2F(jpg, "jpg jpeg jpe jfif", "JPEG image"),
  {"gif", "GIF image", FM_IMAGE | FM_SAVE, 0, i2_sgif},
  I2F(webp, "webp", "Lossless WebP"),
  I2F(tif, "tif tiff", "TIFF image"),
  I2F(bmp, "bmp", "Windows bitmap"),
  I2F(ico, "ico", "Windows icon"),
  {"cur", "Windows cursor", FM_IMAGE | FM_OPEN | FM_SAVE, i2_rico, i2_scur},
  I2F(icns, "icns", "Mac icon"),
  I2F(tga, "tga targa", "Targa"),
  I2F(pcx, "pcx", "PC Paintbrush"),
  I2F(qoi, "qoi", "Quite OK Image"),
  I2F(ppm, "ppm pnm", "Portable Pixmap"),
  {"pgm", "Portable Graymap", FM_IMAGE | FM_OPEN | FM_SAVE, i2_rppm, i2_spgm},
  {"pbm", "Portable Bitmap", FM_IMAGE | FM_OPEN | FM_SAVE, i2_rppm, i2_spbm},
  {"pam", "Portable Arbitrary Map", FM_IMAGE | FM_OPEN | FM_SAVE, i2_rppm, i2_spam},
  {"ff farbfeld", "Farbfeld", FM_IMAGE | FM_OPEN | FM_SAVE, i2_rppm, i2_sff},
  I2F(exr, "exr", "OpenEXR scanline"),
  I2F(hdr, "hdr rgbe pic", "Radiance RGBE"),
  I2F(pfm, "pfm", "Portable float map"),
  I2F(dds, "dds", "DirectDraw surface"),
  I2F(sgi, "sgi rgb rgba", "Silicon Graphics"),
  {"bw", "Silicon Graphics Gray", FM_IMAGE | FM_OPEN | FM_SAVE, i2_rsgi, i2_sbw},
  I2F(ras, "ras sun", "Sun Raster"),
  I2F(iff, "iff ilbm", "Amiga IFF"),
  {"acbm", "Amiga contiguous bitmap", FM_IMAGE | FM_OPEN | FM_SAVE, i2_riff, i2_sacbm},
  {"lbm", "Deluxe Paint bitmap", FM_IMAGE | FM_OPEN | FM_SAVE, i2_riff, i2_slbm},
  {"heic", "HEIC image", FM_IMAGE | FM_SAVE | FM_HOST, 0, i2_sheic},
  {"avif", "AVIF image", FM_IMAGE | FM_SAVE | FM_HOST, 0, i2_savif},
  {"jxl", "JPEG XL", FM_IMAGE | FM_SAVE | FM_HOST, 0, i2_sjxl},
  {"jp2", "JPEG 2000", FM_IMAGE | FM_SAVE | FM_HOST, 0, i2_sjp2},
  {0}};
