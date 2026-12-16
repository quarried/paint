#include <stdarg.h>
typedef uint64_t u64;
static int z_dim(int w, int h) { return w > 0 && h > 0 && w <= IMG_MAX && h <= IMG_MAX && w * h <= PIX_MAX; }

static int z_room(Buf *b, int n) {
  if (b->cap < 0 || !io_ok())return b->cap=-1,0;
  if ((u32)b->n>MEM_MAX || (u32)n>MEM_MAX-b->n) return b->cap=-1,io_limit();
  if (b->n + n <= b->cap) return 1;
  int need=b->n+n,c=MIN(MEM_MAX,MAX(need,b->cap/2*3)+256);
  if(io.depth && (size_t)(c-b->cap)>io_left()/2)c=need;
  void *p = realloc(b->p,c);
  return b->cap = p ? c : -1, p && (b->p = p);
}
static void put(Buf *b, const void *s, int n) { if (n && z_room(b, n)) s ? memcpy(b->p + b->n, s, n) : memset(b->p + b->n, 0, n), b->n += n; }
static void put8(Buf *b, int v) { if (b->n < b->cap || z_room(b, 1)) b->p[b->n++] = v; }
static void put16(Buf *b, int v) { put8(b, v), put8(b, v >> 8); }
static void put16b(Buf *b, int v) { put8(b, v >> 8), put8(b, v); }
static void put32(Buf *b, u32 v) { put(b, &v, 4); }
static void put32b(Buf *b, u32 v) { put32(b, __builtin_bswap32(v)); }
static void putfmt(Buf *b, const char *f, ...) {
  va_list a; va_start(a, f); int n = vsnprintf(0, 0, f, a); va_end(a);
  if ((u32)n>=MEM_MAX) {b->cap=-1;io_limit();return;}
  if (!z_room(b, n + 1)) return;
  va_start(a, f), vsnprintf((char *)b->p + b->n, n + 1, f, a), va_end(a), b->n += n;
}
static const u8 *rdn(Rd *r, int n) {
  if (r->err || n < 0 || r->i < 0 || r->i > r->n || n > r->n - r->i || !r->p) return r->err = 1, r->i = r->n, (u8 *)0;
  return r->i += n, r->p + r->i - n;
}
static int rd8(Rd *r) { const u8 *p = rdn(r, 1); return p ? *p : 0; }
static int rd16(Rd *r) { const u8 *p = rdn(r, 2); return p ? p[0] | p[1] << 8 : 0; }
static u32 rd32(Rd *r) { const u8 *p = rdn(r, 4); u32 v = 0; if (p) memcpy(&v, p, 4); return v; }
static int rd16b(Rd *r) { return __builtin_bswap16(rd16(r)); }
static u32 rd32b(Rd *r) { return __builtin_bswap32(rd32(r)); }
static double rdf64b(Rd *r) { u64 v = (u64)rd32b(r) << 32; v |= rd32b(r); double d; memcpy(&d, &v, 8); return d; }

static u32 crc(const void *d, int n) {
  static u32 t[4][256]; const u8 *p = d; u32 c = ~0u, v;
  if (!t[0][1]) { FR(i, 256) { u32 x = i; FR(k, 8) x = x >> 1 ^ (x & 1 ? 0xedb88320 : 0); t[0][i] = x; } FR(k, 3) FR(i, 256) t[k + 1][i] = t[k][i] >> 8 ^ t[0][t[k][i] & 255]; }
  for (; n > 3; n -= 4, p += 4) memcpy(&v, p, 4), c ^= v, c = t[3][c & 255] ^ t[2][c >> 8 & 255] ^ t[1][c >> 16 & 255] ^ t[0][c >> 24];
  while (n-- > 0) c = c >> 8 ^ t[0][(c ^ *p++) & 255];
  return ~c;
}
static void md5(const void *d, int n, u8 out[16]) {
  u32 h[4] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476}, w[16]; u8 t[128] = {0}; const u8 *p = d; int r = n % 64, e = r < 56 ? 64 : 128; u64 bits = (u64)n * 8;
  static u32 m[64]; if (!m[0]) FR(k, 64) m[k] = (u32)(int64_t)floor(fabs(sin(k + 1)) * 4294967296.);
  if (r) memcpy(t, p + n - r, r);
  t[r] = 128, memcpy(t + e - 8, &bits, 8);
  for (int i = 0; i < n - r + e; i += 64) {
    u32 a = h[0], b = h[1], c = h[2], f, g = h[3]; memcpy(w, i < n - r ? p + i : t + (i - (n - r)), 64);
    FR(k, 64) {
      int q = k / 16, s = "\7\14\21\26\5\11\16\24\4\13\20\27\6\12\17\25"[q * 4 + k % 4], j = (k * "\1\5\3\7"[q] + "\0\1\5\0"[q]) & 15;
      f = a + w[j] + m[k] + (q == 0 ? (b & c) | (~b & g) : q == 1 ? (b & g) | (c & ~g) : q == 2 ? b ^ c ^ g : c ^ (b | ~g));
      a = g, g = c, c = b, b += f << s | f >> (32 - s);
    }
    h[0] += a, h[1] += b, h[2] += c, h[3] += g;
  }
  memcpy(out, h, 16);
}

typedef struct { const u8 *p; int n, i; u64 b; int c, pad; } z_in;
typedef struct { u16 fast[1024], *sym; int cnt[17]; } z_huff;
static inline void z_fill(z_in *s, int msb) {
  if (s->c > 47) return;
  if (s->i + 8 <= s->n) {
    u64 v; memcpy(&v, s->p + s->i, 8);
    if (!msb || !((~v - 0x0101010101010101ull) & v & 0x8080808080808080ull)) {
      s->b |= msb ? __builtin_bswap64(v) >> s->c : v << s->c, s->i += (63 - s->c) >> 3, s->c |= 56; return;
    }
  }
  for (; s->c <= 56; s->c += 8) {
    u64 x = 0; int ok = s->i < s->n;
    if (ok) x = s->p[s->i], ok = !msb || x < 255 || (s->i + 1 < s->n && !s->p[s->i + 1]);
    if (ok) s->i += 1 + (msb && x == 255), s->b |= msb ? x << (56 - s->c) : x << s->c; else s->pad += 8;
  }
}
static inline u32 z_get(z_in *s, int n, int msb) { u32 v = !n ? 0 : msb ? s->b >> (64 - n) : s->b & ((1ull << n) - 1); s->b = msb ? s->b << n : s->b >> n, s->c -= n; return v; }
static inline int z_sym(z_in *s, const z_huff *h, int msb) {
  int e = h->fast[msb ? s->b >> 54 : s->b & 1023], code = 0, first = 0, at = 0;
  if (e) return z_get(s, e & 15, msb), e >> 4;
  for (int l = 1; l < 17; l++) {
    code = code << 1 | (s->b >> (msb ? 64 - l : l - 1) & 1), first <<= 1;
    if (code - first < h->cnt[l]) return z_get(s, l, msb), h->sym[at + code - first];
    at += h->cnt[l], first += h->cnt[l];
  }
  return -1;
}
static inline int z_rev(u16 x, int n) {
  x = (x & 0x5555) << 1 | (x >> 1 & 0x5555), x = (x & 0x3333) << 2 | (x >> 2 & 0x3333);
  return __builtin_bswap16((x & 0x0f0f) << 4 | (x >> 4 & 0x0f0f)) >> (16 - n);
}
static int z_table(z_huff *h, int msb) {
  memset(h->fast, 0, sizeof h->fast); int code = 0, at = 0;
  for (int l = 1; l < 17; l++, code <<= 1) FR(i, h->cnt[l]) {
    if (code >= 1 << l) return 0;
    int r = z_rev(code, l);
    if (l < 11) FR(k, 1 << (10 - l)) h->fast[msb ? code << (10 - l) | k : r | k << l] = h->sym[at] << 4 | l;
    code++, at++;
  }
  return 1;
}
static int z_huffman(z_huff *h, const u8 *len, int n, u16 *sym) {
  int at[17] = {0}; h->sym = sym; memset(h->cnt, 0, sizeof h->cnt);
  FR(i, n) h->cnt[len[i]]++;
  h->cnt[0] = 0;
  FR(i, 16) at[i + 1] = at[i] + h->cnt[i];
  FR(i, n) if (len[i]) sym[at[len[i]]++] = i;
  return z_table(h, 0);
}
static int z_cmp(const void *a, const void *b) { u64 x = *(u64 *)a, y = *(u64 *)b; return (x > y) - (x < y); }
static void z_lens(const u32 *freq, int n, int lim, u8 *len) {
  u64 key[300], w[600]; int up[600], d[600], cnt[17] = {0}, m = 0, sum = 0; memset(len, 0, n);
  FR(i, n) if (freq[i]) key[m++] = (u64)freq[i] << 9 | i;
  for (int i = 0; m < 2; i++) if (!freq[i]) key[m++] = 512 | i;
  qsort(key, m, 8, z_cmp); FR(i, m) w[i] = key[i] >> 9;
  for (int k = m, a = 0, b = m; k < 2 * m - 1; k++) { w[k] = 0; FR(t, 2) { int j = a < m && (b >= k || w[a] <= w[b]) ? a++ : b++; w[k] += w[j], up[j] = k; } }
  d[2 * m - 2] = 0; for (int i = 2 * m - 3; i >= 0; i--) { d[i] = d[up[i]] + 1; if (i < m) cnt[MIN(d[i], lim)]++, sum += 1 << (lim - MIN(d[i], lim)); }
  for (; sum > 1 << lim; sum--) { int l = lim - 1; while (!cnt[l]) l--; cnt[l]--, cnt[l + 1] += 2, cnt[lim]--; }
  for (int l = lim, i = 0; l; l--) FR(k, cnt[l]) len[key[i++] & 511] = l;
}
static void z_codes(const u8 *len, int n, u16 *code, int msb) {
  int count[17] = {0}, at[17] = {0};
  FR(i, n) count[len[i]]++;
  for (int i = 1; i < 16; i++) at[i + 1] = (at[i] + count[i]) * 2;
  FR(i, n) if (len[i]) { int v = at[len[i]]++; code[i] = msb ? v : z_rev(v, len[i]); }
}

static inline int z_pre(int v, int k, int *e) { if (v < 2 << k) return *e = 0, v; int n = 31 - __builtin_clz(v); *e = n - k; return ((n - k) << k) + (v >> (n - k)); }
static inline int z_unpre(int c, int k, int *e) { if (c < 2 << k) return *e = 0, c; *e = (c >> k) - 1; return ((1 << k) | (c & ((1 << k) - 1))) << *e; }
static const u8 z_order[] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
static void z_fixed(u8 *len) { memset(len, 8, 288), memset(len + 144, 9, 112), memset(len + 256, 7, 24), memset(len + 288, 5, 30); }
static u32 z_adler(u32 seed, const u8 *p, int n) {
  u32 a = seed & 65535, b = seed >> 16;
  for (int i = 0; i < n;) {
    int e = MIN(n, i + 5552);
    for (; i <= e - 16; i += 16) { u32 x = 0, y = a * 16; FR(j, 16) x += p[i+j], y += (16-j)*p[i+j]; a += x, b += y; }
    for (; i < e; i++) a += p[i], b += a;
    a %= 65521, b %= 65521;
  }
  return b << 16 | a;
}
static u8 *z_inflate(const u8 *p, int n, int raw, int *out, int max) {
  if (!p || max < 0 || n < (raw ? 2 : 8) || n > MEM_MAX || !io_ok()) return 0;
  if(io.depth && (u32)max>io.expanded)max=(int)io.expanded;
  z_in s = {p, raw ? n : n - 4}; Buf o = {0}; z_huff h[2]; u16 sym[320]; u8 len[320]; int last = 0, ok = 1;
  if (!raw) s.i = 2, ok = (p[0] & 15) == 8 && p[0] < 128 && !((p[0] << 8 | p[1]) % 31) && !(p[1] & 32);
  if (max <= (MEM_MAX >> 3) && (max <= 131072 || n * 128ll >= max) && !z_room(&o, max + 259)) return 0;
  while (ok && !last) {
    z_fill(&s, 0), last = z_get(&s, 1, 0); int t = z_get(&s, 2, 0), nl = 288, nd = 30;
    if (!t) {
      z_get(&s, s.c & 7, 0), s.i -= (s.c - s.pad) / 8, s.b = s.c = s.pad = 0; Rd r = {p, s.n, s.i}; int l = rd16(&r), x = rd16(&r); const u8 *d = rdn(&r, l);
      ok = d && l == (x ^ 65535) && l <= max - o.n && z_room(&o, l); if (ok) put(&o, d, l), s.i = r.i; continue;
    }
    if (t == 3) { ok = 0; break; }
    if (t == 1) z_fixed(len);
    else {
      nl = 257 + z_get(&s, 5, 0), nd = 1 + z_get(&s, 5, 0); int nc = 4 + z_get(&s, 4, 0), i = 0; u8 cl[19] = {0};
      FR(k, nc) z_fill(&s, 0), cl[z_order[k]] = z_get(&s, 3, 0);
      for (ok = z_huffman(h, cl, 19, sym); ok && i < nl + nd;) {
        z_fill(&s, 0); int c = z_sym(&s, h, 0), v = c == 16 && i ? len[i - 1] : 0, r = c < 16 ? 1 : c == 16 ? 3 + z_get(&s, 2, 0) : c == 17 ? 3 + z_get(&s, 3, 0) : 11 + z_get(&s, 7, 0);
        ok = c >= 0 && (c != 16 || i) && i + r <= nl + nd; if (ok) memset(len + i, c < 16 ? c : v, r), i += r;
      }
    }
    ok = ok && len[256] && z_huffman(h, len, nl, sym) && z_huffman(h + 1, len + nl, nd, sym + nl);
    while (ok) {
      z_fill(&s, 0); int c = z_sym(&s, h, 0), e, l, d;
      if (c < 0 || c > 285 || s.pad > s.c || (c != 256 && o.n >= max) || (o.n + 259 > o.cap && !z_room(&o, 259))) { ok = 0; break; }
      if (c < 256) {
        o.p[o.n++] = c;
        if (!s.pad && max - o.n >= 64) while (s.c >= 10) {
          u32 t = h->fast[s.b & 1023]; if (t - 1 >= 4095) break;
          o.p[o.n++] = t >> 4, s.b >>= t & 15, s.c -= t & 15;
        }
        continue;
      }
      if (c == 256) break;
      if (c == 285) l = 258; else l = 3 + z_unpre(c - 257, 2, &e), l += z_get(&s, e, 0);
      if ((c = z_sym(&s, h + 1, 0)) < 0 || c > 29) { ok = 0; break; }
      d = 1 + z_unpre(c, 1, &e), d += z_get(&s, e, 0); if (d > o.n || l > max - o.n || s.pad > s.c) { ok = 0; break; }
      u8 *q = o.p + o.n; o.n += l; if (d >= 8 && l <= 8) memcpy(q, q - d, 8); else if (d >= l) memcpy(q, q - d, l); else if (d == 1) memset(q, q[-1], l); else FR(i, l) q[i] = q[i - d];
    }
  }
  if (ok && !raw) { Rd r = {p, n, s.i - (s.c - s.pad) / 8}; ok = z_adler(1, o.p, o.n) == rd32b(&r) && !r.err; }
  if (!io_charge(o.n) || !ok || !z_room(&o, 1)) return free(o.p), (u8 *)0;
  o.p[o.n] = 0; if (out) *out = o.n;
  return o.p;
}
static u8 *unzlib(const u8 *p, int n, int raw, int *out) { return z_inflate(p, n, raw, out, MEM_MAX - 1); }
typedef struct { Buf *b; u64 v; int c; } z_out;
static inline void z_bits(z_out *o, u32 v, int n) { o->v |= (u64)v << o->c, o->c += n; if (o->c >= 32) put32(o->b, o->v), o->v >>= 32, o->c -= 32; }
static void z_flush(z_out *o) { for (; o->c > 0; o->c -= 8, o->v >>= 8) put8(o->b, o->v); o->c = 0; }
static int z_runs(const u8 *seq, int n, u16 *rl, u32 *fc) {
  int nr = 0;
  for (int i = 0, r; i < n; i += r) {
    for (r = 1; i + r < n && r < 138 && seq[i + r] == seq[i];) r++;
    if (!seq[i] && r > 2) rl[nr] = r < 11 ? 17 | (r - 3) << 5 : 18 | (r - 11) << 5;
    else if (i && seq[i] == seq[i - 1] && r > 2) r = MIN(r, 6), rl[nr] = 16 | (r - 3) << 5; else r = 1, rl[nr] = seq[i];
    fc[rl[nr++] & 31]++;
  }
  return nr;
}
static void z_runout(z_out *o, const u16 *rl, int nr, const u8 *cl) {
  u16 cc[19]; z_codes(cl, 19, cc, 0);
  FR(i, nr) { int c = rl[i] & 31; z_bits(o, cc[c], cl[c]); if (c > 15) z_bits(o, rl[i] >> 5, c == 16 ? 2 : c == 17 ? 3 : 7); }
}
static void z_block(z_out *o, const u32 *q, int nq, const u8 *src, int n, int last) {
  u32 f[318] = {0}, fc[19] = {0}; u8 len[2][318] = {0}, cl[19], seq[318]; u16 code[318], rl[318]; int nl = 286, nd = 30, nr = 0, nc = 19, e; u64 bits[2] = {3, 17}, extra = 0;
  f[256] = 1;
  FR(i, nq) if (q[i] < 512) f[q[i]]++; else {
    int l = q[i] & 511; f[l == 258 ? e = 0, 285 : 257 + z_pre(l - 3, 2, &e)]++, extra += e;
    f[288 + z_pre((q[i] >> 9) - 1, 1, &e)]++, extra += e;
  }
  z_fixed(len[0]), z_lens(f, 286, 15, len[1]), z_lens(f + 288, 30, 15, len[1] + 288); u8 *L = len[1];
  while (!L[nl - 1]) nl--;
  while (nd > 1 && !L[287 + nd]) nd--;
  memcpy(seq, L, nl), memcpy(seq + nl, L + 288, nd);
  nr = z_runs(seq, nl + nd, rl, fc);
  z_lens(fc, 19, 7, cl); while (nc > 4 && !cl[z_order[nc - 1]]) nc--;
  FR(i, 19) bits[1] += fc[i] * (cl[i] + (i < 16 ? 0 : i == 16 ? 2 : i == 17 ? 3 : 7));
  bits[1] += nc * 3; FR(k, 2) FR(i, 318) if (f[i]) bits[k] += (u64)f[i] * len[k][i];
  int dyn = bits[1] < bits[0];
  if (bits[dyn] + extra > (n + (n / 65535 + 1) * 5ull) * 8) {
    for (int l; l = MIN(n, 65535), z_bits(o, last && l == n, 3), z_flush(o), put16(o->b, l), put16(o->b, ~l), put(o->b, src, l), n -= l; src += l);
    return;
  }
  z_bits(o, last | (1 + dyn) << 1, 3), L = len[dyn];
  if (dyn) {
    z_bits(o, (nl - 257) | (nd - 1) << 5 | (nc - 4) << 10, 14); FR(i, nc) z_bits(o, cl[z_order[i]], 3);
    z_runout(o, rl, nr, cl);
  }
  z_codes(L, 288, code, 0), z_codes(L + 288, 30, code + 288, 0);
  FR(i, nq) if (q[i] < 512) z_bits(o, code[q[i]], L[q[i]]); else {
    int v = (q[i] & 511) - 3, c = v == 255 ? e = 0, 285 : 257 + z_pre(v, 2, &e); z_bits(o, code[c] | (v & ((1 << e) - 1)) << L[c], L[c] + e);
    v = (q[i] >> 9) - 1, c = 288 + z_pre(v, 1, &e), z_bits(o, code[c] | (v & ((1 << e) - 1)) << L[c], L[c] + e);
  }
  z_bits(o, code[256], L[256]);
}
typedef struct { const u8 *p; int n, at, *head, *prev, shift; } z_lz;
static inline u32 z_word(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static int z_find(z_lz *z, int i, int *dist) {
  const u8 *p = z->p; int best = 3, max = MIN(258, z->n - i); if (max < 4) return 0;
  if (i - z->at > 48) z->at = i - 8;
  for (; z->at <= i; z->at++) {
    u32 v = z_word(p + z->at) * 0x9e3779b1u >> z->shift;
    z->prev[z->at & 32767] = z->head[v], z->head[v] = z->at;
  }
  u32 cmp = z_word(p + i);
  for (int c = z->prev[i & 32767], k = 8, end = MAX(-1, i - 32768); c > end && k--; c = z->prev[c & 32767]) {
    if (z_word(p + c) != cmp || p[c + best] != p[i + best]) continue;
    int l = 4; u64 a, b;
    while (l + 8 <= max) { memcpy(&a, p + c + l, 8), memcpy(&b, p + i + l, 8); if (a ^= b) { l += __builtin_ctzll(a) >> 3; break; } l += 8; }
    if (l + 8 > max) while (l < max && p[c + l] == p[i + l]) l++;
    if (l > best) { best = l, *dist = i - c; if (l == max || l > 127) break; }
  }
  return best > 3 ? best : 0;
}
static void z_stream(z_out *o, const u8 *p, int n, int last) {
  Buf *b = o->b;
  enum { Q = 32768 }; int shift = MAX(17, __builtin_clz((u32)n | 255)), slots = 1 << (32 - shift), size = MIN(Q, MAX(1, n));
  int *t = malloc(sizeof(int) * (slots + 2 * size)), nq = 0, from = 0, i = 0, miss = 0;
  if (!t) { b->cap = -1; return; }
  u32 *q = (u32 *)t + slots + size;
  z_lz z = {p, n, 0, t, t + slots, shift}; memset(t, 255, sizeof(int) * slots);
  do {
    while (i < n && nq < Q) {
      int d = 0, l = z_find(&z, i, &d);
      if (l) q[nq++] = d << 9 | l, i += l, miss = 0;
      else {
        q[nq++] = p[i++];
        if (++miss > 32) {
          int skip = MIN(MIN(miss >> 5, 8), MIN(n - i, Q - nq));
          FR(j, skip) q[nq++] = p[i++];
          z.at = i;
        }
      }
    }
    z_block(o, q, nq, p ? p + from : 0, i - from, last && i == n), from = i, nq = 0;
  } while (i < n && b->cap >= 0);
  free(t);
}
static void zlib(Buf *b, const u8 *p, int n, int raw) {
  if((u32)n>MEM_MAX || (!p&&n) || !io_ok() || b->cap<0) {b->cap=-1;return;}
  z_out o = {b}; if (!raw) put16b(b, 0x789c);
  z_stream(&o, p, n, 1), z_flush(&o);
  if (!raw) put32b(b, z_adler(1, p, n));
}

static u8 *unpackbits(const u8 *p, int n, int want) {
  if (!p || want < 0 || want >= MEM_MAX || n < 0 || want / 64 > n || !io_charge(want)) return 0;
  u8 *o = malloc(want + 1); Rd r = {p, n}; int at = 0; if (!o) return 0;
  while (at < want && !r.err) {
    int c = (int8_t)rd8(&r), l = MIN(c < 0 ? 1 - c : c + 1, want - at); if (c == -128) continue;
    const u8 *s = rdn(&r, c < 0 ? 1 : l); if (!s) break;
    c < 0 ? memset(o + at, *s, l) : memcpy(o + at, s, l); at += l;
  }
  if (at < want) return free(o), (u8 *)0;
  return o[want] = 0, o;
}
static u8 *z_unlzw(const u8 *p, int n, int bits, int msb, int *out, int max) {
  if (!p || bits < 1 || bits > 11 || max < 0 || n < 1 || !io_ok()) return 0;
  if(io.depth && (u32)max>io.expanded)max=(int)io.expanded;
  int at[4096], len[4096], clr = 1 << bits, next = clr + 2, w = bits + 1, prev = 0, c = 0, i = 0, ok = 0; u32 v = 0; Buf o = {0};
  for (;;) {
    for (; c < w && i < n; c += 8) v = msb ? v << 8 | p[i++] : v | (u32)p[i++] << c;
    if (c < w) { ok = o.n == max; break; }
    int k = (msb ? v >> (c - w) : v) & ((1 << w) - 1); c -= w; if (!msb) v >>= w;
    if (k == clr) { next = clr + 2, w = bits + 1, prev = 0; continue; }
    if (prev && next < 4096) at[next] = o.n - prev, len[next++] = prev + 1;
    if (k == clr + 1 || k >= next) { ok = k == clr + 1; break; }
    if (next + msb >= 1 << w && w < 12) w++;
    int l = k < clr ? 1 : len[k]; if (l > max - o.n || !z_room(&o, l + 1)) break;
    u8 *d = o.p + o.n; if (k < clr) *d = k; else { const u8 *s = o.p + at[k]; FR(j, l) d[j] = s[j]; }
    o.n += prev = l;
  }
  if (!io_charge(o.n) || !ok || !z_room(&o, 1)) return free(o.p), (u8 *)0;
  o.p[o.n] = 0; if (out) *out = o.n;
  return o.p;
}
static u8 *unlzw(const u8 *p, int n, int bits, int msb, int *out) { return z_unlzw(p, n, bits, msb, out, MEM_MAX - 1); }

static Rd z_dir(const u8 *z, int n) {
  if(!z || n<22 || n>MEM_MAX || !io_ok())return (Rd){0};
  for (int i = n - 22; i >= MAX(0, n - 22 - 65535); i--) if (!memcmp(z + i, "PK\5\6", 4)) {
    Rd r = {z, n, i + 12}; u32 len = rd32(&r), at = rd32(&r); if (len > (u32)i || at > (u32)i - len) return (Rd){0};
    return (Rd){z, at+len, at};
  }
  return (Rd){0};
}
static const u8 *z_entry(Rd *d, int n, char *name, Rd *raw, int *method) {
  if(!io_ok() || d->n>n)return 0;
  const u8 *e = rdn(d, 46); if (!e || memcmp(e, "PK\1\2", 4)) return 0;
  Rd h = {e, 46, 8}; int enc = rd16(&h) & 1, m = rd16(&h); h.i = 20; u32 len = rd32(&h); h.i = 28; int nn = rd16(&h), skip = rd16(&h); skip += rd16(&h), h.i = 42; u32 at = rd32(&h);
  const u8 *s = rdn(d, nn); if (!s || !rdn(d, skip)) return 0;
  nn = MIN(nn, 255), memcpy(name, s, nn), name[nn] = 0, *raw = (Rd){.err = 1}, *method = enc ? -1 : m;
  Rd l = {d->p, n, at > (u32)n ? n : (int)at}; s = rdn(&l, 26);
  if (s && !memcmp(s, "PK\3\4", 4)) { int a = rd16(&l); a += rd16(&l), rdn(&l, a), s = rdn(&l, len > (u32)n ? -1 : (int)len); if (s) *raw = (Rd){s, len}; }
  return e;
}
static int zip_at(const u8 *z, int n, int i, char name[256], Rd *raw, int *method) { Rd d = z_dir(z, n); while (z_entry(&d, n, name, raw, method)) if (!i--) return 1; return 0; }
static u8 *z_extract(const u8 *e, Rd raw, int m, int *out) {
  u32 sum, want; u8 *p = 0; int len = 0;
  memcpy(&sum, e + 16, 4), memcpy(&want, e + 24, 4);
  if (!raw.p || raw.err || !io_ok()) return 0;
  if (want>=MEM_MAX || want>=io_left() || (io.depth && want>io.expanded))return io_limit(),(u8 *)0;
  if (!m && !io_charge(want))return 0;
  if (!m && (u32)raw.n == want && (p = malloc(raw.n + 1))) memcpy(p, raw.p, len = raw.n), p[len] = 0;
  if (m == 8) p = z_inflate(raw.p, raw.n, 1, &len, want);
  if (p && ((u32)len != want || crc(p, len) != sum)) free(p), p = 0;
  if (p && out) *out = len;
  return p;
}
static u8 *zip_get(const u8 *z, int n, const char *name, int *out) {
  Rd d = z_dir(z, n), raw; char s[256]; int m; const u8 *e;
  while ((e = z_entry(&d, n, s, &raw, &m))) if (!strcmp(s, name)) return z_extract(e, raw, m, out);
  return 0;
}
static void zip_add(Zip *z, const char *name, const void *d, int n, int store) {
  Buf c = {0}; int at = z->b.n, l = strlen(name);
  if (l > 65535 || (u32)n>MEM_MAX || (!d&&n) || z->n>=65535 || z->b.cap<0 || z->dir.cap<0 || !io_ok()) { z->b.cap = -1; return; }
  if (!store) zlib(&c, d, n, 1);
  int m = !store && c.n < n && c.cap >= 0 ? 8 : 0, size = m ? c.n : n; u32 sum = crc(d, n);
  FR(i, 2) {
    Buf *b = i ? &z->dir : &z->b;
    put(b, i ? "PK\1\2\24" : "PK\3\4", i ? 6 : 4), put32(b, 20 | 0x800 << 16), put16(b, m), put32(b, 0x21 << 16), put32(b, sum), put32(b, size), put32(b, n), put32(b, l);
    if (i) put(b, 0, 10), put32(b, at);
    put(b, name, l);
  }
  put(&z->b, m ? c.p : d, size), free(c.p), z->n++;
}
static void zip_end(Zip *z) {
  if (z->dir.cap < 0) z->b.cap = -1;
  int at = z->b.n; put(&z->b, z->dir.p, z->dir.n), put(&z->b, "PK\5\6\0\0\0", 8), put16(&z->b, z->n), put16(&z->b, z->n), put32(&z->b, z->dir.n), put32(&z->b, at), put16(&z->b, 0);
  free(z->dir.p), z->dir = (Buf){0};
}

static const u8 *z_chunk(Rd *r, const u8 **d, int *n) {
  if (!r->i && (!rdn(r, 8) || memcmp(r->p, "\x89PNG\r\n\x1a\n", 8))) return 0;
  u32 l = rd32b(r); const u8 *t = rdn(r, 4); *n = l > (u32)r->n ? -1 : (int)l;
  if (!t || !(*d = rdn(r, *n)) || !rdn(r, 4)) return 0;
  return t;
}
static inline int z_pred(int f, int a, int b, int c) {
  int pa = abs(b - c), pb = abs(a - c), pc = abs(a + b - 2 * c);
  return f == 4 ? pa <= pb && pa <= pc ? a : pb <= pc ? b : c : f == 3 ? (a + b) >> 1 : f == 2 ? b : f ? a : 0;
}
static inline void z_unfilter(int f, u8 *c, const u8 *u, const u8 *s, int n, int bp) { FR(i, n) c[i] = s[i] + z_pred(f, c[i - bp], u[i], u[i - bp]); }
static int png_read(const u8 *d, int n, Img *m) {
  Rd r = {d, n}, one = {0}; Buf z = {0}; u32 pal[256], *o = 0; const u8 *t, *c; int l, w = 0, h = 0, dep = 0, typ = 0, lace = 0, np = 0, key[3] = {-1, -1, -1}, got = 0;
  while ((t = z_chunk(&r, &c, &l)) && memcmp(t, "IEND", 4)) {
    Rd q = {c, l};
    if (!(*t & 32) && crc(t, l + 4) != rd32b(&(Rd){c + l, 4})) goto bad;
    if (!memcmp(t, "IHDR", 4)) {
      if (l != 13 || r.i != 33) goto bad;
      w = rd32b(&q), h = rd32b(&q), dep = rd8(&q), typ = rd8(&q);
      if (!z_dim(w, h) || rd16(&q) || (lace = rd8(&q)) > 1 || typ > 6 || typ == 1 || typ == 5 || !dep || dep > 16 || (dep & (dep - 1)) || (dep == 16 ? typ == 3 : dep < 8 && typ && typ != 3)) goto bad;
    } else if (!memcmp(t, "PLTE", 4)) {
      if (l % 3 || !(np = l / 3) || np > 256) goto bad;
      FR(i, np) pal[i] = RGBA(c[3 * i], c[3 * i + 1], c[3 * i + 2], 255);
    } else if (!memcmp(t, "tRNS", 4)) {
      if (typ == 3) { if (l > np) goto bad; FR(i, l) pal[i] = (pal[i] & 0xffffff) | (u32)c[i] << 24; }
      else { if (l != (typ == 2 ? 6 : 2)) goto bad; FR(i, l / 2) key[i] = rd16b(&q); }
    } else if (!memcmp(t, "IDAT", 4)) {
      if (!one.p && !z.n) one = q;
      else { if (one.p) put(&z, one.p, one.n), one.p = 0; put(&z, c, l); }
    } else if (!(*t & 32)) goto bad;
  }
  if (!t || l || !w || z.cap < 0 || (typ == 3 && !np) || memcmp(c, "\256B\140\202", 4)) goto bad;
  if (!one.p) one = (Rd){z.p, z.n};
  int ch = "\1\0\3\1\2\0\4"[typ], bpp = ch * dep, bp = (bpp + 7) / 8, max = (1 << dep) - 1, first = lace ? 0 : 7, last = lace ? 7 : 8; int64_t need = 0;
  if (key[1] < 0) key[1] = key[2] = key[0];
#define Z_PASS(p) int x0 = "\0\4\0\2\0\1\0\0"[p], y0 = "\0\0\4\0\2\0\1\0"[p], dx = "\10\10\4\4\2\2\1\1"[p], dy = "\10\10\10\4\4\2\2\1"[p], pw = (w - x0 + dx - 1) / dx, ph = pw > 0 ? (h - y0 + dy - 1) / dy : 0, rb = ((int64_t)pw * bpp + 7) / 8;
  for (int p = first; p < last; p++) { Z_PASS(p) need += ph * (int64_t)(rb + 1); }
  u8 *raw = need < MEM_MAX ? z_inflate(one.p, one.n, 0, &got, need) : 0, *s = raw, *ln = calloc(2, w * bp + 8); free(z.p);
  int reuse = !lace && typ == 6 && dep == 8;
  int ok = raw && ln && got == need && (o = reuse ? (u32 *)raw : malloc((size_t)w * h * 4));
  if (ok) for (int p = first; p < last; p++) {
    Z_PASS(p) u8 *cur = ln + 8, *up = cur + w * bp + 8; memset(ln, 0, 2 * (w * bp + 8));
    FR(y, ph) {
      int f = *s++; u32 *q = o + (size_t)(y0 + y * dy) * w + x0;
      if (f > 4) goto fail;
      switch (f) { case 1: z_unfilter(1, cur, up, s, rb, bp); break; case 2: z_unfilter(2, cur, up, s, rb, bp); break; case 3: z_unfilter(3, cur, up, s, rb, bp); break; case 4: z_unfilter(4, cur, up, s, rb, bp); break; default: memcpy(cur, s, rb); }
      s += rb;
      if (bpp == 32 && dep == 8 && dx == 1) memcpy(q, cur, rb);
      else if (typ == 2 && dep == 8 && key[0] < 0) for (int x = 0; x < pw; x++, q += dx) *q = RGBA(cur[3 * x], cur[3 * x + 1], cur[3 * x + 2], 255);
      else if (typ == 3 && dep == 8) for (int x = 0; x < pw; x++, q += dx) { if (cur[x] >= np) goto fail; *q = pal[cur[x]]; }
      else for (int x = 0; x < pw; x++, q += dx) {
        int v[4] = {0}, i = x * ch; FR(k, ch) v[k] = dep == 16 ? cur[2 * (i + k)] << 8 | cur[2 * (i + k) + 1] : dep == 8 ? cur[i + k] : cur[x * dep >> 3] >> (8 - dep - (x * dep & 7)) & max;
        if (typ == 3) { if (*v >= np) goto fail; *q = pal[*v]; continue; }
        if (ch < 3) { if (ch > 1) v[3] = v[1]; v[1] = v[2] = *v; }
        if (!(typ & 4)) v[3] = v[0] == key[0] && v[1] == key[1] && v[2] == key[2] ? 0 : max;
        if (dep != 8) FR(k, 4) v[k] = (v[k] * 255 + max / 2) / max;
        *q = RGBA(v[0], v[1], v[2], v[3]);
      }
      u8 *e = cur; cur = up, up = e;
    }
  }
  if (ok) { if (!reuse) free(raw); return free(ln), *m = (Img){o, w, h}, 1; }
fail:
  if (!reuse) free(o);
  return free(raw), free(ln), 0;
bad:
  return free(z.p), 0;
}
static void z_png(Buf *b, const char *type, const void *d, int n) { if (z_room(b, n + 12)) put32b(b, n), put(b, type, 4), put(b, d, n), put32b(b, crc(b->p + b->n - n - 4, n + 4)); }
static void z_pnghead(Buf *b, int w, int h, int bp) {
  u32 v[] = {__builtin_bswap32(w), __builtin_bswap32(h), bp == 4 ? 0x608 : 0x208, 0};
  put(b, "\x89PNG\r\n\x1a\n", 8), z_png(b, "IHDR", v, 13);
}
static void z_pngdata(Buf *b, const Img *m, int bp, int seq) {
  int rb = m->w * bp, band = (rb + 1) * MIN(m->h, (1 << 20) / (rb + 1)), at = b->n;
  u8 *ln = calloc(7, rb + 8); Buf z = {0}; z_out o = {b}; u32 hash = 1;
  if (!ln || !z_room(&z, band)) { free(ln); b->cap = -1; return; }
  put32(b, 0), put(b, seq < 0 ? "IDAT" : "fdAT", 4); if (seq >= 0) put32b(b, seq);
  put16b(b, 0x789c);
  u8 *cur = ln + 8, *up = cur + rb + 8;
  FR(y, m->h) {
    const u32 *s = m->p + (size_t)y * m->w; int best = 0; u32 low = ~0u;
    if (bp == 4) memcpy(cur, s, rb); else FR(x, m->w) cur[3 * x] = s[x], cur[3 * x + 1] = s[x] >> 8, cur[3 * x + 2] = s[x] >> 16;
#define Z_TRY(f) { u8 *t = ln + (f + 2) * (rb + 8); u32 sum = 0; FR(i, rb) { int v = (int8_t)(cur[i] - z_pred(f, cur[i - bp], up[i], up[i - bp])); t[i] = v, sum += abs(v); } if (sum < low) low = sum, best = f; }
    if (!memcmp(cur,up,rb)) put8(&z,y?2:0),put(&z,0,rb);
    else {
      Z_TRY(0) Z_TRY(1) Z_TRY(2) Z_TRY(3) Z_TRY(4)
      put8(&z,best),put(&z,ln+(best+2)*(rb+8),rb);
    }
    u8 *e = cur; cur = up, up = e;
    if (z.n == band || y + 1 == m->h) {
      z_stream(&o, z.p, z.n, y + 1 == m->h), hash = z_adler(hash, z.p, z.n), z.n = 0;
      if (b->cap < 0) break;
    }
  }
  z_flush(&o), put32b(b, hash), free(z.p), free(ln);
  if (b->cap >= 0) { u32 l = __builtin_bswap32(b->n - at - 8); memcpy(b->p + at, &l, 4), put32b(b, crc(b->p + at + 4, b->n - at - 4)); }
}
static void png_write(Buf *b, const Img *m) {
  if(!m->p || !z_dim(m->w,m->h) || !io_ok()) { b->cap=-1;return; }
  u32 all = ~0u; FR(i, m->w * m->h) all &= m->p[i];
  int bp = 3 + (all >> 24 < 255);
  z_pnghead(b, m->w, m->h, bp), z_pngdata(b, m, bp, -1), z_png(b, "IEND", 0, 0);
}
static const char *png_text(const u8 *d, int n, const char *key, int *len) {
  Rd r = {d, n}; const u8 *t, *c; int l, k = strlen(key) + 1;
  while ((t = z_chunk(&r, &c, &l))) {
    int z = !memcmp(t, "zTXt", 4), i = !memcmp(t, "iTXt", 4), at = k; if ((!z && !i && memcmp(t, "tEXt", 4)) || l < k || memcmp(c, key, k)) continue;
    if (z) at++;
    if (i && l > k) { z = c[k], at += 2; FR(j, 2) { while (at < l && c[at]) at++; at++; } }
    if(at>l || l-at>24<<20)continue;
    if(z)return (char *)z_inflate(c+at,l-at,0,len,24<<20);
    char *o = malloc(l - at + 1); if (o) memcpy(o, c + at, l - at), o[l - at] = 0, len ? *len = l - at : 0;
    return o;
  }
  return 0;
}

typedef struct { int id, h, v, q, w, n, bw, bh, dc, ac, pred; u16 *qt; int16_t *co; u8 *px; } z_comp;
static void z_zigzag(u8 *z) { int k = 0; FR(s, 15) FR(i, s + 1) { int x = s & 1 ? s - i : i, y = s - x; if (x < 8 && y < 8) z[k++] = y * 8 + x; } }
static inline int z_jsym(z_in *s, const z_huff *h) { z_fill(s, 1); return z_sym(s, h, 1); }
static inline int z_ext(z_in *s, int n) { z_fill(s, 1); int v = z_get(s, n, 1); return n && v < 1 << (n - 1) ? v - (1 << n) + 1 : v; }
static int z_jblock(z_in *s, int16_t *co, z_comp *c, z_huff *ht, const u8 *zz, const int *sp, int *eob) {
  int k = sp[0], se = sp[1], hi = sp[2], one = 1 << sp[3], rs, n, r;
  if (!k) {
    if (hi) { z_fill(s, 1); if (z_get(s, 1, 1)) *co |= one; }
    else { if ((n = z_jsym(s, ht + c->dc)) < 0 || n > 15) return 0; *co = (c->pred = (int16_t)(c->pred + z_ext(s, n))) * one; }
    k = 1;
  }
  if (*eob && !hi) return --*eob, 1;
  if (!hi) for (; k <= se; k++) {
    if ((rs = z_jsym(s, ht + c->ac)) < 0) return 0;
    r = rs >> 4, n = rs & 15; if (n) { if ((k += r) > 63) return 0; co[zz[k]] = z_ext(s, n) * one; continue; }
    if (r < 15) { *eob = (1 << r) - 1 + z_get(s, r, 1); break; }
    k += 15;
  } else {
    while (k <= se) {
      r = 64, n = 0;
      if (!*eob) {
        if ((rs = z_jsym(s, ht + c->ac)) < 0) return 0;
        r = rs >> 4, n = rs & 15; if (n) n = z_get(s, 1, 1) ? one : -one; else if (r < 15) *eob = (1 << r) + z_get(s, r, 1), r = 64;
      }
      for (; k <= se; k++) { int16_t *v = co + zz[k]; if (*v) { z_fill(s, 1); if (z_get(s, 1, 1) && !(*v & one)) *v += *v > 0 ? one : -one; } else if (!r--) { *v = n, k++; break; } }
    }
    if (*eob) --*eob;
  }
  return 1;
}
enum { Z_1, Z_2, Z_3, Z_4, Z_5, Z_6, Z_7 };
static const float z_cos[] = {.49039264f, .46193977f, .41573481f, .35355339f, .27778512f, .19134172f, .09754516f};
static inline void z_odd(const float *a, float *o) {
  static const signed char t[4][4] = {{1, 3, 5, 7}, {3, -7, -1, -5}, {5, -1, 7, 3}, {7, -5, 3, -1}};
  FR(i, 4) { o[i] = 0; FR(j, 4) o[i] += a[j] * (t[i][j] < 0 ? -z_cos[-t[i][j] - 1] : z_cos[t[i][j] - 1]); }
}
static void z_dct(float *v, int s, int t, int back) {
  const float *c = z_cos;
  FR(k, 8) {
    float *x = v + k * t, a[4], o[4];
    if (back) {
      float p = (x[0] + x[4 * s]) * c[Z_4], q = (x[0] - x[4 * s]) * c[Z_4], u = x[2 * s] * c[Z_2] + x[6 * s] * c[Z_6], w = x[2 * s] * c[Z_6] - x[6 * s] * c[Z_2], e[] = {p + u, q + w, q - w, p - u};
      FR(i, 4) a[i] = x[(2 * i + 1) * s];
      z_odd(a, o); FR(i, 4) x[i * s] = e[i] + o[i], x[(7 - i) * s] = e[i] - o[i];
    } else {
      float e[4]; FR(i, 4) e[i] = x[i * s] + x[(7 - i) * s], a[i] = x[i * s] - x[(7 - i) * s];
      z_odd(a, o); FR(i, 4) x[(2 * i + 1) * s] = o[i];
      float p = e[0] + e[3], q = e[1] + e[2], u = e[0] - e[3], w = e[1] - e[2];
      x[0] = (p + q) * c[Z_4], x[4 * s] = (p - q) * c[Z_4], x[2 * s] = u * c[Z_2] + w * c[Z_6], x[6 * s] = u * c[Z_6] - w * c[Z_2];
    }
  }
}
static int z_plane(z_comp *c) {
  int W = c->bw * 8; float q[64]; if (!c->qt || !(c->px = malloc((size_t)W * c->bh * 8))) return 0;
  FR(i, 64) q[i] = c->qt[i];
  FR(by, c->bh) FR(bx, c->bw) {
    int16_t *co = c->co + ((size_t)by * c->bw + bx) * 64, any = 0; u8 *o = c->px + ((size_t)by * W + bx) * 8; float v[64]; FR(i, 63) any |= co[i + 1];
    if (!any) { int k = (int)floorf(*co * *q / 8 + 128.5f); FR(y, 8) memset(o + y * W, CL(k, 0, 255), 8); continue; }
    FR(i, 64) v[i] = co[i] * q[i];
    z_dct(v, 8, 1, 1), z_dct(v, 1, 8, 1); FR(y, 8) FR(x, 8) { float k = v[y * 8 + x] + 128.5f; o[y * W + x] = CL(k, 0.f, 255.f); }
  }
  return free(c->co), c->co = 0, 1;
}
static void z_upsample(const z_comp *c, int hm, int vm, int y, int w, u8 *o) {
  int fy = MAX(0, ((2 * y + 1) * c->v * 128 + vm / 2) / vm - 128), y0 = MIN(fy >> 8, c->n - 1), y1 = MIN(y0 + 1, c->n - 1), W = c->bw * 8; const u8 *a = c->px + (size_t)y0 * W, *b = c->px + (size_t)y1 * W; fy &= 255;
  if (c->h == hm && !fy) { memcpy(o, a, w); return; }
  if (c->h * 2 == hm) {
    int last = c->w - 1, p = a[0] * (256 - fy) + b[0] * fy, q = p;
    for (int x = 0, i = 0; x < w; x += 2) { int r = i < last ? (i++, a[i] * (256 - fy) + b[i] * fy) : q; o[x] = (p + 3 * q + 512) >> 10; if (x + 1 < w) o[x + 1] = (r + 3 * q + 512) >> 10; p = q, q = r; }
    return;
  }
  FR(x, w) { int fx = MAX(0, ((2 * x + 1) * c->h * 128 + hm / 2) / hm - 128), i = MIN(fx >> 8, c->w - 1), j = MIN(i + 1, c->w - 1); fx &= 255; o[x] = ((a[i] * (256 - fx) + a[j] * fx) * (256 - fy) + (b[i] * (256 - fx) + b[j] * fx) * fy + 32768) >> 16; }
}
static int z_exif(Rd r) {
  if (r.n>=14 && !memcmp(r.p,"Exif\0",6)) r=(Rd){r.p+6,r.n-6};
  if (r.n<8 || (memcmp(r.p,"II*\0",4) && memcmp(r.p,"MM\0*",4))) return 1;
  int be=*r.p=='M'; r.i=4;
  u32 at=be?rd32b(&r):rd32(&r); if (at<8 || at>(u32)r.n-2) return 1;
  r.i=at; int n=be?rd16b(&r):rd16(&r);
  while (n-- && r.i<=r.n-12) {
    int tag=be?rd16b(&r):rd16(&r); r.i+=6;
    int v=be?rd16b(&r):rd16(&r); r.i+=2;
    if (tag==0x112) return v>=1 && v<=8 ? v : 1;
  }
  return 1;
}
static int jpg_read(const u8 *d, int n, Img *m) {
  if (n < 4 || d[0] != 255 || d[1] != 0xd8 || d[2] != 255) return 0;
  z_huff *ht = calloc(8, sizeof *ht); u16 qt[4][64] = {0}, qs[4][64], sym[8][256]; z_comp C[4] = {0}; u8 zz[64]; Rd r = {d, n, 2}; z_zigzag(zz);
  int w = 0, h = 0, nc = 0, hm = 1, vm = 1, mx = 0, my = 0, ri = 0, adobe = -1, turn = 1, scans = 0, ok = !!ht, end = 0;
  while (ok && scans < 1000) {
    while (r.i + 1 < n && (d[r.i] != 255 || !d[r.i + 1] || d[r.i + 1] == 255)) r.i++;
    int k = (rd8(&r), rd8(&r)), l; if (r.err || (end = k == 0xd9)) break;
    if ((k & 0xf8) == 0xd0 || k == 0xd8 || k == 1) continue;
    l = rd16b(&r) - 2; const u8 *c = rdn(&r, l); if (!c) break;
    Rd s = {c, l};
    if (k == 0xdb) while (s.i < l) { int t = rd8(&s); FR(i, 64) qt[t & 3][zz[i]] = t >> 4 ? rd16b(&s) : rd8(&s); }
    else if (k == 0xc4) while (ok && s.i < l) {
      int t = rd8(&s), sum = 0; z_huff *e = ht + (t >> 2 & 4) + (t & 3); e->sym = sym[e - ht]; FR(i, 16) sum += e->cnt[i + 1] = rd8(&s);
      ok = sum < 257; if (ok) { FR(i, sum) e->sym[i] = rd8(&s); ok = !s.err && z_table(e, 1); }
    }
    else if (k == 0xdd) ri = rd16b(&s);
    else if (k == 0xee && l > 11 && !memcmp(c, "Adobe", 5)) adobe = c[11];
    else if (k == 0xe1 && turn == 1) turn = z_exif(s);
    else if (k >= 0xc0 && k <= 0xc2) {
      ok = !nc && rd8(&s) == 8, h = rd16b(&s), w = rd16b(&s); int N = rd8(&s); int64_t blocks = 0; ok = ok && z_dim(w, h) && (N == 1 || N == 3 || N == 4);
      if (ok) FR(i, N) { C[i].id = rd8(&s); int t = rd8(&s); C[i].h = t >> 4, C[i].v = t & 15, C[i].q = rd8(&s) & 3; ok = ok && C[i].h > 0 && C[i].h < 5 && C[i].v > 0 && C[i].v < 5; hm = MAX(hm, C[i].h), vm = MAX(vm, C[i].v); }
      if (ok && N == 1) C->h = C->v = hm = vm = 1;
      if ((ok = ok && !s.err)) nc = N, mx = (w + 8 * hm - 1) / (8 * hm), my = (h + 8 * vm - 1) / (8 * vm);
      FR(i, nc) { z_comp *e = C + i; e->w = (w * e->h + hm - 1) / hm, e->n = (h * e->v + vm - 1) / vm, e->bw = mx * e->h, e->bh = my * e->v, blocks += (int64_t)e->bw * e->bh; }
      ok = ok && blocks <= n * 8ll && blocks <= MEM_MAX / 128; if (ok) FR(i, nc) ok = ok && (C[i].co = calloc((size_t)C[i].bw * C[i].bh, 128));
    } else if (k > 0xc2 && k < 0xd0) ok = 0;
    else if (k == 0xda) {
      int N = rd8(&s), sp[4], eob = 0, live = 1, gap = ri; z_comp *S[4]; ok = nc && N > 0 && N <= nc;
      if (ok) FR(i, N) { int id = rd8(&s), t = rd8(&s), j = 0; while (j < nc && C[j].id != id) j++; if (j == nc) { ok = 0; break; } S[i] = C + j, S[i]->dc = t >> 4 & 3, S[i]->ac = 4 + (t & 3), S[i]->pred = 0; if (!S[i]->qt) S[i]->qt = memcpy(qs[j], qt[S[i]->q], 128); }
      sp[0] = rd8(&s), sp[1] = rd8(&s), sp[3] = rd8(&s), sp[2] = sp[3] >> 4, sp[3] &= 15; if (!(ok = ok && !s.err && sp[0] <= sp[1] && sp[1] < 64 && sp[3] < 14)) break;
      z_in b = {d, n, r.i}; int one = N == 1, cw = one ? (S[0]->w + 7) / 8 : mx, total = cw * (one ? (S[0]->n + 7) / 8 : my); scans++;
      for (int u = 0; u < total && live; u++) {
        if (ri && !gap--) {
          while (b.i + 1 < n && (d[b.i] != 255 || !d[b.i + 1] || d[b.i + 1] == 255)) b.i++;
          if (b.i + 1 >= n || (d[b.i + 1] & 0xf8) != 0xd0) { live = 0; break; }
          b = (z_in){d, n, b.i + 2}, eob = 0, gap = ri - 1; FR(i, N) S[i]->pred = 0;
        }
        FR(i, N) { z_comp *e = S[i]; int x = u % cw, y = u / cw; if (one) live &= z_jblock(&b, e->co + ((size_t)y * e->bw + x) * 64, e, ht, zz, sp, &eob); else FR(j, e->h * e->v) live &= z_jblock(&b, e->co + ((size_t)(y * e->v + j / e->h) * e->bw + x * e->h + j % e->h) * 64, e, ht, zz, sp, &eob); }
        if (b.pad > b.c) live = 0;
      }
      r.i = b.i, ok = live;
    }
    if (s.err) ok = 0;
  }
  ok = ok && scans && end; u32 *o = 0; u8 *ln = 0; int W = turn > 4 ? h : w, H = turn > 4 ? w : h;
  FR(i, nc) ok = ok && z_plane(C + i);
  ok = ok && (ln = malloc((size_t)w * 4)) && (o = malloc((size_t)w * h * 4));
  if (ok) {
    int ycc = nc == 3 ? adobe != 0 && (adobe > 0 || C[0].id != 'R' || C[1].id != 'G') : nc == 4 && adobe == 2, sx = turn > 4 ? W : 1, sy = turn > 4 ? 1 : W; size_t at = 0;
    if (strchr("\2\3\6\7", turn)) { if (turn > 4) at += W - 1, sy = -sy; else at += W - 1, sx = -sx; }
    if (strchr("\3\4\7\10", turn)) at += (size_t)(H - 1) * W, turn > 4 ? (sx = -sx) : (sy = -sy);
    FR(y, h) {
      FR(i, nc) z_upsample(C + i, hm, vm, y, w, ln + i * w);
      u32 *q = o + at + y * sy; u8 *a = ln, *b = a + w, *c = b + w, *k = c + w;
      FR(x, w) {
        int R = a[x], G = R, B = R; if (nc > 1) G = b[x], B = c[x];
        if (ycc) { int Y = (R << 16) + 32768, cb = G - 128, cr = B - 128; R = (Y + 91881 * cr) >> 16, G = (Y - 22554 * cb - 46802 * cr) >> 16, B = (Y + 116130 * cb) >> 16, R = CL(R, 0, 255), G = CL(G, 0, 255), B = CL(B, 0, 255); }
        if (nc == 4) { int K = k[x]; if (ycc) R = 255 - R, G = 255 - G, B = 255 - B; if (adobe < 0) R = 255 - R, G = 255 - G, B = 255 - B, K = 255 - K; R = (R * K + 127) / 255, G = (G * K + 127) / 255, B = (B * K + 127) / 255; }
        q[x * sx] = RGBA(R, G, B, 255);
      }
    }
    *m = (Img){o, W, H};
  }
  FR(i, 4) free(C[i].co), free(C[i].px);
  return free(ln), free(ht), ok;
}

static inline void z_jput(z_out *o, u32 v, int n) { o->v = o->v << n | v, o->c += n; while (o->c >= 8) { u8 b = o->v >> (o->c -= 8); put8(o->b, b); if (b == 255) put8(o->b, 0); } }
static void jpg_write(Buf *b, const Img *m, int quality) {
  if(!m->p || !z_dim(m->w,m->h) || !io_ok()) { b->cap=-1;return; }
  static const u8 base[2][64] = {
    {16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62, 18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99},
    {17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99}};
  int q = CL(quality, 1, 100), sub = q > 90 ? 1 : 2, N = 8 * sub, scale = q < 50 ? 5000 / q : 200 - 2 * q; float qf[2][64]; u8 zz[64], len[4][257]; u16 code[4][257]; u32 freq[4][257] = {0}; z_zigzag(zz);
  put(b, "\xff\xd8\xff\xe0\0\20JFIF\0\1\1\0\0\1\0\1\0\0\xff\xdb\0\x84", 24);
  FR(t, 2) { put8(b, t); FR(i, 64) { int k = zz[i], v = CL(((base[t][k] ? base[t][k] : 99) * scale + 50) / 100, 1, 255); put8(b, v), qf[t][k] = 1.f / v; } }
  put(b, "\xff\xc0\0\21\10", 5), put16b(b, m->h), put16b(b, m->w), put(b, "\3\1", 2), put8(b, sub * 17), put(b, "\0\2\21\1\3\21\1", 7);
  z_out o = {b};
#define Z_EMIT(T, S, V, B) pass ? z_jput(&o, (u32)code[T][S] << (B) | (V), len[T][S] + (B)) : (void)freq[T][S]++;
  FR(pass, 2) {
    if (pass) {
      FR(t, 4) {
        FR(i, 256) freq[t][i] *= 2;
        freq[t][256] = 1, z_lens(freq[t], 257, 16, len[t]), z_codes(len[t], 257, code[t], 1); int cnt[17] = {0}, sum = 0; FR(i, 256) cnt[len[t][i]]++, sum += !!len[t][i];
        put(b, "\xff\xc4", 2), put16b(b, 19 + sum), put8(b, (t & 1) << 4 | t >> 1); FR(l, 16) put8(b, cnt[l + 1]);
        FR(l, 16) FR(i, 256) if (len[t][i] == l + 1) put8(b, i);
      }
      put(b, "\xff\xda\0\14\3\1\0\2\21\3\21\0\77\0", 14);
    }
    int pred[3] = {0};
    for (int y = 0; y < m->h; y += N) for (int x = 0; x < m->w; x += N) {
      const u32 *base = m->p + (size_t)y * m->w + x; u32 diff = 0;
      for (int j = 0; !diff && j < MIN(N, m->h - y); j++) FR(i, MIN(N, m->w - x)) diff |= base[j * m->w + i] ^ *base;
      int side = diff ? N : 1; float light[256], chroma[2][64] = {{0}}, f = diff ? 1.f / (sub * sub) : 1;
      FR(j, side) { const u32 *r = m->p + (size_t)MIN(y + j, m->h - 1) * m->w; FR(i, side) {
        u32 c = r[MIN(x + i, m->w - 1)]; if (c < 255u << 24) c = over(~0u, premul(c));
        float R = CH(c, 0), G = CH(c, 1), B = CH(c, 2); int k = j / sub * 8 + i / sub;
        light[j * N + i] = .299f * R + .587f * G + .114f * B - 128, chroma[0][k] += (-.168736f * R - .331264f * G + .5f * B) * f, chroma[1][k] += (.5f * R - .418688f * G - .081312f * B) * f;
      } }
      FR(c, 3) FR(g, c ? 1 : sub * sub) {
        int co[64], t = !!c, run = 0;
        if (!diff) co[0] = roundf((c ? chroma[c - 1][0] : *light) * 8 * qf[t][0]);
        else {
          float v[64]; if (c) memcpy(v, chroma[c - 1], sizeof v); else FR(j, 8) memcpy(v + j * 8, light + (g / sub * 8 + j) * N + g % sub * 8, 32);
          z_dct(v, 1, 8, 0), z_dct(v, 8, 1, 0); FR(i, 64) v[i] *= qf[t][i], co[i] = (int)(v[i] + (v[i] < 0 ? -.5f : .5f));
        }
        int e = co[0] - pred[c], n = e ? 32 - __builtin_clz(abs(e)) : 0; pred[c] = co[0]; Z_EMIT(2 * t, n, e < 0 ? e + (1 << n) - 1 : e, n)
        if (!diff) { Z_EMIT(2 * t + 1, 0, 0, 0) continue; }
        for (int i = 1; i < 64; i++) {
          if (!(e = co[zz[i]])) { run++; continue; }
          for (; run > 15; run -= 16) Z_EMIT(2 * t + 1, 0xf0, 0, 0)
          n = 32 - __builtin_clz(abs(e)); Z_EMIT(2 * t + 1, run << 4 | n, e < 0 ? e + (1 << n) - 1 : e, n) run = 0;
        }
        if (run) Z_EMIT(2 * t + 1, 0, 0, 0)
      }
    }
  }
#undef Z_EMIT
  z_jput(&o, 127, 7), put(b, "\xff\xd9", 2);
}

static int xml_attr(const char *t, const char *name, char *out, int cap) {
  static const char ws[] = " \t\r\n/", ent[] = "<lt;>gt;&amp;\"quot;'apos;"; int k = strlen(name), n = 0; t += strcspn(t, " \t\r\n/>");
  for (;;) {
    t += strspn(t, ws); if (!*t || *t == '>') return 0;
    const char *a = t; int l = strcspn(t, " \t\r\n=>"); t += l, t += strspn(t, " \t\r\n"); if (*t != '=') continue;
    t++, t += strspn(t, " \t\r\n"); char q = *t++; if (q != '"' && q != '\'') return 0;
    if (l != k || memcmp(a, name, k)) { if (!(t = strchr(t, q))) return 0; t++; continue; }
    while (*t && *t != q) {
      u32 c = (u8)*t++; int m = 0; char u[4];
      if (c == '&') {
        if (*t == '#') { char *e; c = strtoul(t + 1 + (t[1] == 'x'), &e, t[1] == 'x' ? 16 : 10), t = e + (*e == ';'); if (c > 0x10ffff) c = 0xfffd; if (c > 127) m = c < 0x800 ? 2 : c < 0x10000 ? 3 : 4; }
        else for (const char *e = ent; *e; e += strcspn(e, ";") + 1) { int s = strcspn(e, ";"); if (!strncmp(t, e + 1, s)) { c = *e, t += s; break; } }
      }
      if (n + MAX(m, 1) >= cap) break;
      if (m) { for (int i = m; --i; c >>= 6) u[i] = 128 | (c & 63); *u = (char)(0xf00 >> m | c), memcpy(out + n, u, m), n += m; } else out[n++] = c;
    }
    if (cap > 0) out[n] = 0;
    return 1;
  }
}
