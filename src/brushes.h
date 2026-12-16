enum { BN = 256, B_MAX = 32767, B_SIDE = 1024 };
static u32 b_seed;
static float b_rnd(void) { b_seed ^= b_seed << 13, b_seed ^= b_seed >> 17, b_seed ^= b_seed << 5; return (b_seed >> 8) / 16777216.f; }
static float b_hash(int x, int y) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u + b_seed; h = (h ^ h >> 13) * 1274126177u; return ((h ^ h >> 16) & 65535) / 65535.f; }
static float b_ramp(float v) { return CL(v, 0.f, 1.f); }
static float b_noise(float u, float v, int nx, int ny) {
  float s = 0, a = .5f;
  FR(o, 3) {
    float x = u * nx, y = v * ny; int i = (int)floorf(x), j = (int)floorf(y), q = (i % nx + nx) % nx, r = (j % ny + ny) % ny, Q = (q + 1) % nx, T = (r + 1) % ny;
    x -= i, y -= j, x *= x * (3 - 2 * x), y *= y * (3 - 2 * y), r += o * 977, T += o * 977;
    s += a * ((b_hash(q, r) * (1 - x) + b_hash(Q, r) * x) * (1 - y) + (b_hash(q, T) * (1 - x) + b_hash(Q, T) * x) * y), a /= 2, nx *= 2, ny *= 2;
  }
  return s / .875f;
}
static float b_at(const float *t, float x, float y, int wrap) {
  int i = (int)floorf(x), j = (int)floorf(y); x -= i, y -= j; float v[4];
  FR(k, 4) { int X = i + (k & 1), Y = j + (k >> 1); v[k] = wrap || ((u32)X < BN && (u32)Y < BN) ? t[(Y & (BN - 1)) * BN + (X & (BN - 1))] : 0; }
  return (v[0] * (1 - x) + v[1] * x) * (1 - y) + (v[2] * (1 - x) + v[3] * x) * y;
}
static void b_disc(float *q, float x, float y, float r, float soft, float al, int wrap) {
  x = (x + 1) * BN / 2, y = (y + 1) * BN / 2, r *= BN / 2; float k = 1 / MAX(1, r * soft); int x0 = (int)(x - r - 1), y0 = (int)(y - r - 1), x1 = (int)(x + r + 2), y1 = (int)(y + r + 2);
  if (!wrap) x0 = MAX(x0, 0), y0 = MAX(y0, 0), x1 = MIN(x1, BN), y1 = MIN(y1, BN);
  for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) {
    float v = (r + .5f - hypotf(i + .5f - x, j + .5f - y)) * k, *d = q + (j & (BN - 1)) * BN + (i & (BN - 1)); if (v > 0) v = MIN(v, 1), v = v * v * (3 - 2 * v) * al, *d = MAX(*d, v);
  }
}
static int b_count(float a) { return (int)(a + a * a / 10); }
static V b_place(int kind, float s) {
  float a = b_rnd() * 2 - 1, b = b_rnd() * 2 - 1, r = sqrtf(b_rnd()) * s, g = a * 3.14159265f;
  switch (kind) {
  case 0: return (V){r * cosf(g), r * sinf(g)};
  case 1: return (V){a * .94f, b * s};
  case 2: return (V){r * r / MAX(s, .01f) * cosf(g), r * r / MAX(s, .01f) * sinf(g)};
  case 3: return (V){.93f * sinf(a * 1.1f), .75f - (1.2f + b * s) * cosf(a * 1.1f)};
  case 4: return (V){s * cosf(g), s * sinf(g)};
  case 5: return (V){a * s, b * s};
  default: return (V){a * s, .96f};
  }
}
static const struct { char op; u8 n; } b_ops[] = {{'s', 6}, {'v', 4}, {'p', 5}, {'n', 4}, {'w', 5}, {'x', 3}, {'o', 4}, {'h', 0}, {'d', 7}, {'l', 8}, {'C', 6}, {'K', 1}, {'G', 2}, {'I', 0}, {'W', 2}};
static u8 *b_draw(const char *s, int wrap) {
  enum { SZ = BN * BN }; float *t = calloc(SZ, sizeof *t), *q = malloc(SZ * sizeof *q), tau = 6.2831853f; u8 *out = malloc(SZ);
  if (!t || !q || !out) return free(t),free(q),free(out),NULL;
  b_seed = 2166136261u; for (const char *p = s; *p; p++) b_seed = (b_seed ^ (u8)*p) * 16777619u;
  while (*s) {
    char mode = strchr("*-+", *s) ? *s++ : 0, op = *s++; float a[8] = {0}; int k = 0; while (b_ops[k].op != op) k++;
    FR(i, b_ops[k].n) a[i] = *s > '9' ? *s - 'a' + 10 : *s - '0', s++;
    memset(q, 0, SZ * sizeof *q); b_rnd();
    if (op == 'd') FR(i, (int)(a[0] * a[0])) { V c = b_place((int)a[1], a[2] / 35); float m = b_rnd(); b_disc(q, c.x, c.y, (a[3] + (a[4] - a[3]) * m * m) / 140, a[5] / 35, 1 - b_rnd() * a[6] / 35, wrap); }
    else if (op == 'l') FR(i, (int)(a[0] * a[0])) {
      V c = b_place((int)a[1], a[2] / 35); float n = a[3] / 17.5f * (a[0] > 1 ? .6f + .4f * b_rnd() : 1), g = (a[5] / 36 + (b_rnd() - .5f) * a[6] / 35) * tau, cu = (b_rnd() * 2 - 1) * a[7] / 9, al = a[0] > 1 ? .6f + .4f * b_rnd() : 1;
      for (float e = 0, z = 2.2f; e <= 1; e += z / (n * BN / 2 + 1)) b_disc(q, c.x, c.y, a[4] / 200 * sinf((.12f + .88f * e) * 3.1416f), .4f, al, wrap), c.x += z / (BN / 2) * cosf(g + cu * e), c.y -= z / (BN / 2) * sinf(g + cu * e);
    }
    else if (op == 'C') FR(i, (int)(a[0] * a[0])) {
      V c = b_place((int)a[1], a[2] / 35); float z = (a[3] + (a[4] - a[3]) * b_rnd()) / 35, g = (b_rnd() - .5f) * a[5] / 35 * tau, al = .55f + .45f * b_rnd(); M m = {z * cosf(g), z * sinf(g), -z * sinf(g), z * cosf(g), (c.x + 1) * BN / 2, (c.y + 1) * BN / 2}, v = inv(m);
      int r = (int)(z * BN * .72f) + 1, X = (int)m.e, Y = (int)m.f;
      for (int y = wrap ? Y - r : MAX(0, Y - r); y < (wrap ? Y + r : MIN(BN, Y + r)); y++) for (int x = wrap ? X - r : MAX(0, X - r); x < (wrap ? X + r : MIN(BN, X + r)); x++) {
        V p = app(v, (V){x + .5f, y + .5f}); float f = b_at(t, p.x + BN / 2 - .5f, p.y + BN / 2 - .5f, 0), *d = q + (y & (BN - 1)) * BN + (x & (BN - 1)); if (f > .02f) *d = *d * (1 - f) + f * al;
      }
    }
    else FR(y, BN) FR(x, BN) {
      float u = (x + .5f) / BN, v = (y + .5f) / BN, X = u * 2 - 1, Y = v * 2 - 1, r = hypotf(X, Y), f = 0, *d = t + y * BN + x; int n = b_count(a[0]), m = b_count(a[1]);
      switch (op) {
      case 's': { float w = a[1] / 35, h = a[2] / 35, e = powf(powf(fabsf(X - (a[4] - 18) / 18) / w, a[0]) + powf(fabsf(Y - (a[5] - 18) / 18) / h, a[0]), 1 / a[0]); f = (1 - e) * MIN(w, h) / MAX(a[3] / 35 * MIN(w, h), .012f); break; }
      case 'v': { float e = (1 - Y - a[2] / 18) / (a[0] / 17.5f); if (e > 0 && e < 1) f = (a[1] / 35 * sinf(3.14159f * powf(e, a[3] / 10)) - fabsf(X)) * BN / 2; break; }
      case 'p': { n = (int)a[0]; float g = fmodf(fabsf(atan2f(Y, X) / tau + a[2] / 36 + 4), 1.f / n), h = 3.14159265f / n, R = a[3] / 35, i = a[1] / 35 * R; g = fabsf(g * tau - h), g = h - g;
        float ax = R, bx = i * cosf(h), by = i * sinf(h), px = r * cosf(g), py = r * sinf(g); f = ((bx - ax) * -py + by * (px - ax)) / -hypotf(bx - ax, by) / MAX(a[4] / 35, .012f); break; }
      case 'n': f = (b_noise(u, v, n, m) - a[2] / 35) * a[3] / 2 + .5f; break;
      case 'w': f = ((a[4] == 2 ? cosf(tau * n * r) : sinf(tau * (n * (a[4] == 1 ? fabsf(X) : u) + (a[4] == 3 ? -m : m) * v))) * .5f + .5f - a[2] / 35) * (1 + a[3] / 2) + .5f; break;
      case 'x': { n=a[1]?(n+2)&~3:(n+1)&~1; int i = (int)(u * n), j = (int)(v * n), o = a[1] < 2 ? ((i + j * (a[1] ? -1 : 1) + 2 * n) >> (int)a[1] & 1) : (i >> 1 ^ j >> 1) & 1; float cu = u * n - i, cv = v * n - j;
        if (a[1]==3) { float x=fabsf(cu-.5f),y=cv; if (y>=.5f) x=.5f-x,y-=.5f; float d=hypotf(x,y); if (d>.5f) d=hypotf(.5f-x,.5f-y); f=(1-2*d)*a[2]/10; break; }
        f = powf(sinf(3.14159f * (o ? cv : cu)), a[2] / 10) * (.6f + .4f * sinf(3.14159f * (o ? cu : cv))); break; }
      case 'o': { float F = 9, S = 9, id = 0, gx = u * n, gy = v * n; for (int j = (int)gy - 1; j <= (int)gy + 1; j++) for (int i = (int)gx - 1; i <= (int)gx + 1; i++) {
          int I = (i + n) % n, J = (j + n) % n; float e = hypotf(i + .5f + (b_hash(I, J) - .5f) * a[3] / 35 - gx, j + .5f + (b_hash(I + 99, J) - .5f) * a[3] / 35 - gy); if (e < F) S = F, F = e, id = b_hash(I, J + 99); else S = MIN(S, e); }
        f = a[1] == 1 ? (S - F) * a[2] / 4 : a[1] == 2 ? id : 1 - F * a[2] / 10; break; }
      case 'h': f = b_hash(x, y); break;
      case 'K': FR(i, (int)a[0]) { float g = tau * i / (int)a[0], c = cosf(g), z = sinf(g); f = MAX(f, b_at(t, (X * c - Y * z + 1) * BN / 2 - .5f, (X * z + Y * c + 1) * BN / 2 - .5f, 0)); } break;
      case 'G': f = (*d - a[1] / 35) * a[0] / 4 + .5f; break;
      case 'I': f = 1 - *d; break;
      case 'W': f = b_at(t, x + (b_noise(u, v, m, m) - .5f) * a[0] * BN / 70, y + (b_noise(v, u, m, m) - .5f) * a[0] * BN / 70, wrap); break;
      }
      q[y * BN + x] = b_ramp(f);
    }
    FR(i, SZ) t[i] = op < 'a' ? q[i] : mode == '*' ? t[i] * q[i] : mode == '-' ? t[i] * (1 - q[i]) : mode == '+' ? MIN(1, t[i] + q[i]) : MAX(t[i], q[i]);
  }
  FR(i, SZ) out[i] = (u8)(b_ramp(t[i]) * 255 + .5f);
  return free(t), free(q), out;
}
static const char *const b_tips[] = {
  "s2zz3ii", "swzz1ii", "s4zz3ii", "s1zz1ii", "p3i0z1", "s2zz1ii-s2zz1i8", "vzn0c", "vzc0a",
  "s2zz2ii-s2qq2ii", "swzc1ii", "p6u0z1", "ld0t33000", "dd0w373f", "d90u7e6i", "lb1643900", "dc16472f",
  "lb1c44911+lb1222911", "lf3443900", "dc2x161f", "dg0w145a*njjiz", "dm0w121i", "s2zz6ii*nkkg8", "swxxaii*nggh8", "s2zz6ii*nzza8*n88g8",
  "s3zc8ii*nkkg9", "s2zzaii*n77if", "dd0v4b4f*niihg", "s2zz9ii*h*nggda", "s3zz9ii*n3hhe", "swz41ii*nz1da", "s2zzcii*n66gg", "dg0w148i",
  "db0v1i1a", "d70k2z1aW85", "s2nn2iiWl5d90y162a", "s2hh2iiWx5la0m3a0z5", "s2zz4ii-s2xxbii+s2zzkii*n55j6", "d94r282a", "d60p2s2hW95d70t162d", "s1zz1iiCa0u35z",
  "s2vv3iiWca", "vze0b", "w25sl1s21x1ii*vrc4cI*vxf1cW42", "vyi0h", "vzb0bCa0q8ez", "la62w3997*s2zz9ii", "lg6wt29a6*s2zzhii", "lb6zz3958*s2zzhii",
  "vrb79-w67hi1vy21dWe2", "lz0xb30z9*s2zzkii", "vz20a", "d70q8kz8", "d90k8zz8*n77g5", "s2zzzii*n44h7", "lb0zk3909*s2zzkii", "l60xa4900*s2zzhii",
  "vhaibK5-s2551iis2331ii", "p5h0z1", "p440z1+s2kkzii", "pc90z4+s2kkzii", "s2zzzii", "s2zz1ii-s2xx1ii", "s2zz3ii-s2xx9ii+s2447bb+s2226g8", "w44ii0*s4zz2ii",
  "w0aca0*s3zz2ii", "w55u80w55u83*s3zz3ii", "s2zi1ii-s2q91ii", "sw3h1iiswc21icswc21io", "swz61ii", "o70r0Gzf*s2zz2ii", "s1nn1ils2gg1cfs2gg1of", "s2gd1ins25816gs2581e9s2581m9s2581ug",
  "w24u91*s4581i8+vh2iaK6", "swz71ii+sw7z1ii", "s2uz1ii-s2sx1iiW62C60q5dz", "s2zz3ii-s2wwdiid40s3a8lC80q3ezW44*s2zzbii", "vhaibK5C60q7cz", "p5h0z1C70u4bz", "p5h0z2Wc6*w8bb41", "s2xx1ii-s2tt2iis2kk1ii-s2ii2iiW44",
  "o50fzGzlW84*n33c5*s2zznii", "w60vj0w06vj0*s2zz8iiW83",
};
static const struct { const char *name, *draw; } b_grains[] = {{"Smooth", ""},
  {"Fine paper", "nzzh5"}, {"Drawing paper", "nrrh5"}, {"Rough paper", "nkkh5"}, {"Hot-pressed paper", "nvvf3"}, {"Cold-pressed paper", "nhhg5*nttb4"}, {"Torchon paper", "nccg6*nppb4"}, {"Laid paper", "w0ki20*nkkc3"}, {"Rice paper", "ln5zz1999Inffh3"},
  {"Newsprint", "nkzh4"}, {"Crumpled paper", "o61azI*o715zW44*neeb5"}, {"Corrugated card", "w0dh10*nkk93"}, {"Fine canvas", "xj0aI"}, {"Canvas", "xe0aIW19"}, {"Coarse canvas", "x90aI*nkk93"}, {"Linen", "xk2a*nzb74I"}, {"Twill", "xh1aI"}, {"Basket weave", "xc2aI"}, {"Burlap", "xa05I*nkk84"},
  {"Silk", "nz4h4"}, {"Pine", "w80o30*nh1g3nz1r5Wc2"}, {"Oak", "nf2g4*nc2c3nw2m4Wm3"}, {"Bark", "nc3h8*nz7e5nk6q6W94"}, {"Cork", "oi0cz*nkka4"}, {"Sand", "h"}, {"Stone", "n55h4*hnkkh2"}, {"Concrete", "nkkd3*n55d4"}, {"Marble", "o41azIWg5*n99c6n55n3"}, {"Cracked earth", "o71azI"}, {"Cracked glaze", "oc1zzI"}, {"Leather", "oh17zI"},
  {"Scales", "x73j*nkk84IW13"}, {"Cells", "oc2zz"}, {"Pebbles", "od08z"}, {"Halftone", "wddi00*wddi03GngI"}, {"Fine halftone", "wjji00*wjji03GhfI"}, {"Line screen", "w0fi80"}, {"Diagonal lines", "wddi80"}, {"Crosshatch", "wddc80*wddc83"}, {"Grid", "wc0250*w0c250"}, {"Dry bristles", "nz2h8"}, {"Streaks", "nk1h5"}, {"Clouds", "n55h6"}, {"Speckle", "hG8g"}, {"Grunge", "n66h8*nkkd6"}, {"Dither 50%",""}, {"Dither 25%",""}, {"Dither 75%",""},
};
static const struct { const char *name, *art; } b_stickers[] = {
  {"Smiley","O@mmllY@mlkkU@kgfcK@ikbcK@qkbcP@gncbP@sncbKiokpopqoormskr"},
  {"Kitten","ObcjhphxcwpcpPdfiielPvfulqiO@mnkiS@mrheCiflfkjCnfqfojK@hmbcK@rmbcP@fpcbP@tpcbKkooomr"},
  {"Panda","K@ggffK@sgffL@mnlkW@mmkkK@hldeW@gkbbP@hqcbK@rldeW@qkbbP@rqcbK@mpcb"},
  {"Rainbow","R^lO^kY^jG^iT^hI^gV^fF@frfcW@fpdcF@trfcW@tpdc"},
  {"Daisy","M@tmeeP@rreeM@mteeP@hreeM@fmeeP@hheeM@mfeeP@rheeO@mmggY@mlffU@ljcb"},
  {"Butterfly","KligchcmgrcscniM@gjfgP@giddU@ghbbV@grefF@gqccM@sjfgP@siddU@shbbV@srefF@sqccK@mnchK@micc"},
  {"Heart","RbkmixkmxR@higgR@riggP@ggdcW@ffbb"},
  {"Star","OmbqixjsptxmtfxgpbjiiYmbpiwjrosvmrgvhocjjiK@kmbcK@ombcP@iocbP@qocb"},
  {"Cherries","CgpmctqrqmgipD@qffcG@hefcR@grffP@epccW@eobbR@rqffP@poccW@pnbb"},
  {"Watermelon","DmbysuvmxevasGmbxrtumvfubrRmbwqssmtgscqK@mibbK@jlbbK@plbbK@hpbbK@mobbK@rpbb"},
  {"Mushroom","C@msgfS@mrffK@ksbcK@osbcR@mklhR@miigW@gkccW@lgddW@rjdd"},
  {"Cactus","D@mjfiD@fkdfD@tidfG@lkdhG@inecG@qlecG@ticdCfptprxhxO@mqicK@kjbcK@ojbcM@kddc"},
  {"Bee","F@ihefF@phefKbpgmgrK@nokhY@moigK@kocgY@rofgK@snbcP@tqcb"},
  {"Goldfish","ObflmbtdmRihkcrgrtlwjrO@omjhU@nqgcW@skddK@tkcc"},
  {"Dragonfly","T@gifdB@gofdT@sifdB@sofdI@mocjK@mfddF@lebb"},
  {"Ghost","BdlvlwwrtnwjtewFekukvurrnujrfuB@mkjjF@mkiiW@kfecK@jkbcK@pkbcK@mobcP@gncbP@sncb"},
  {"Rocket","YbxfmmtOeuhmmrRdkdfmgsmtvnvBdlqcxbwinvWflrdwcvhntRoexbukI@nlddF@nlcc"},
  {"Planet","ObrentgxgwkrpjsctI@mmjjB@lliiF@jidcYcpcriqpnukwiwgyhxkunoqhtctasaqUdrjqrmwiulopgsds"},
  {"Comet","MatkfsqOaxmfsoYewnispYpbsgyhumurppkrkmghmgUperivisltppnlpmljini"},
  {"Crown","ObfhmmcrmxfuvevYchinmdqnwhttftR@mpcdU@hqbbU@rqbb"},
  {"Jewel","IbkgesexkmwBbkgesexkFhkmerkThkrkmwWsbtfxgthslrhngrf"},
  {"Ice cream","CglslmySglqlmvM@mkieP@mihhW@kfdcR@pdcc"},
  {"Donut","C@mnljO@mmljM@mlkiP@lkjhW@gkbbY@igbbB@kpbbY@smbbW@qhbbM@nfbbC@mledJ@mmec"},
  {"Lollipop","CllnlnxlxM@mjjjP@mjiiW@mjhhR@mjggP@mjffW@mjeeR@mjdd"},
  {"Puppy","E@mnkjC@ejehC@ujehS@mldiK@ilbcK@qlbcR@mscdP@mtbbS@kqddS@oqddJkooonqmrlqW@lobb"},
  {"Bunny","P@hhehP@rhehQ@hgcfQ@rgcfQ@mqkhW@mpjhK@iobcK@qobcP@grcbP@srcbR@mqcbHlrnrntltWlsnsnulu"},
  {"Fox","JbblhwbulxpmxbpelObcjhphwculxpmwbpelSbphomsroxpmxK@imbcK@qmbcK@msccW@lrbb"},
  {"Bear","J@fgffJ@tgffE@fgddE@tgddC@mnlkE@mlkiK@hlbcK@rlbcP@focbP@tocbS@mqfeJ@mpdcW@lobbClqnqntlt"},
  {"Koala","L@gjggL@sjggQ@gjeeQ@sjeeL@mojjN@mniiK@hmbcK@rmbcP@hqcbP@rqcbK@mpdeW@lnbb"},
  {"Mouse","L@ggggL@sgggP@ggeeP@sgeeL@mokjN@mnjiK@imbcK@qmbcQ@mrfeM@mqccKbojqbqKxopqxq"},
  {"Lion","CmaogscqiwgskymsowsqqswosmyksgwiqcsgoamgkcgiigckgO@mmkkY@ghddY@shddY@mniiK@imbcK@qmbcS@kqddS@oqddJkooonqmrlqOjeojoe"},
  {"Frog","D@ghffD@shffD@momjG@mnliG@ghffG@shffU@gheeU@sheeK@ghcdK@shcdW@fgbbW@tgbbP@encbP@uncbKjomppooqmrkqR@mrcdP@msbb"},
  {"Owl","IccmgwcvrmxdrI@mnkkV@mnjjQ@msgeU@hkffU@rkffK@hkddK@rkddW@gjbbW@sjbbOjnpnmrY@ivcbY@qvcb"},
  {"Piglet","M@fgefM@tgefM@moljP@mnljQ@iidbK@hlbcK@rlbcM@mqgeP@mpfdH@kqbcH@oqbcP@fpcbP@tpcb"},
  {"Chick","OjigbmeqbpiO@moljY@mnkjU@iicbU@qicbK@imbcK@qmbcO@mqecRiqqqmrP@focbP@tocb"},
  {"Unicorn","M@inhkV@gpfhFednivdupmwfpF@mnjiW@mmjiOjjmapjYkimaniT@iiecP@phecK@hmbcK@rmbcQ@mrgeM@krbbM@orbbWsctduetfsgrfqerd"},
  {"Whale","AnnsnxivrqvgvcrB@kojhBoosnxivqptF@kshdK@gnbcP@epcbNhgecidjglbodkhF@fdccF@ncccA@oqdc"},
  {"Jellyfish","V@gqcgP@krchM@opchI@sqcgP@mkkiM@mnkfP@mkkgQ@igdbK@ilbcK@qlbcP@gncbP@sncbKjmmnpmoompkoWresftgshriqhpgqf"},
  {"Octopus","H@esedH@usedM@eqedM@uqedM@judeM@pudeR@mljjP@mkjiQ@jfecK@ilbcK@qlbcM@moddH@moccP@erbbP@urbb"},
  {"Turtle","G@fiecG@tiecG@gudcG@sudcG@mfffK@jebcK@pebcD@mojjX@mniiG@mnhhDmgsksqmugqgkT@mmefX@kkcb"},
  {"Crab","R@fkeeR@tkeeO@eieeO@uieeWbegeeiWsexeuiR@gsecR@ssecR@hvdbR@rvdbR@mpigO@moifU@ikddU@qkddK@ikbcK@qkbcKjomppooqmrkq"},
  {"Puffer fish","OrmygxnysCkclhpdoithplumpntroqpvlrkwjrfvgqbrfnamflbhgifdjhO@kmjjY@kliiU@kqieK@glcdW@fkbbP@cocbO@omdcC@lgbbC@pibb"},
  {"Dolphin","IckfgnfocrhvluryutuqxrrkndnalB@lkifFbljlqnsriodnAilpmmrK@gjbbN@khdb"},
  {"Seashell","MambigemcsexiympwjwP@mkkhQluckelnuQluggifnuQlulgnfnuQluqgsfnuQluukwlnuM@mugcW@mredF@lqcb"},
  {"Sea star","CmbqixjsptxmtfxgpbjiiOmaqhxisotwmsfwgobiihYmeojukqnrsmqhsinekkjK@jlbcK@plbcKjnmopnopmqkpU@mfbbU@fkbbU@tkbbU@irbbU@qrbb"},
  {"Penguin","O@ivecO@qvecK@foecK@toecK@mlilW@mpggW@jjdeW@pjdeK@jjbcK@pjbcOjmmlpmmpP@hncbP@rncbN@ntcb"},
  {"Submarine","AmbpbpjmjAmbsbsemeRhfqfqkhkOqoxixuC@lpkhY@lokhK@ioffB@ioeeW@hncbA@qoccF@qnbbU@ljdb"},
  {"Rubber duck","OcmhpwjxprwfwbsY@mqkgO@ijhhY@iihhK@ghbcU@jfdbO@dkdcR@dldbO@prfdU@pqec"},
  {"Astronaut","KhjrjrvhvL@juddL@puddN@juccN@puccF@fndeF@tndeF@mqgfWinqnqtitIjppppsjsRkqmqmrkrTnqoqornrL@mijiW@mhjhK@mhhfI@mggeF@kedbWpeqfrgqhpiohngof"},
  {"Alien","ZcjwjrumyhuT@mkkjX@mjjiKeijjlpgnKuipjnpsnW@hkbbW@rkbbKjpmqppormskrU@ledb"},
  {"Flying saucer","FjopouxexI@mokfV@mnmeN@mmmdA@mkhgF@mjgfG@mkeeK@kkbcK@okbcW@jhcbM@eocbY@mpcbM@uocb"},
  {"Moon","OpcldighkinkqossswquurwnxiwetcpckegidmcYpcldighkinkqossswqutrvnwivescockegidmcU@fjbcO@hqbbO@ltbbYrdshwisjrnqjmiqhOwkxlymxnwovnumvl"},
  {"Solar flare","OmaogscqiwgskymsowsqqswosmyksgwiqcsgoamgkcgiigckgYmcnhrdqivhrlwmrnvrqqrvnrmwlrhviqdrhncmhldhiihdlhR@mmiiO@mliiY@lkhhU@jhdcRgnloskooip"},
  {"Robot","KlbnbnhlhR@mdccI@dmcfI@vmcfAdgvgvvdvNefufuueuKgisispgpT@jlccT@plccW@ikbbW@qkbbIirqrqsisWggpgphghMfqhqhrfr"},
  {"Rocket ship","RdwgpjnpntpvwmsOiqmyqqYjqmwpqL@mkgkW@ljfjRhemarerghgK@mleeB@mlddW@lkbbIiqqqqsis"},
  {"Satellite","AbjxjxnbnIaghghrarIrgygyrrrBbhdhdlblBbmdmdqbqBehghglelBemgmgqeqBshuhulslBsmumuqsqBvhxhxlvlBvmxmxqvqNihqhqsisWjioioqjqAklnlnnknR@lmbbKlrnrnuluO@mudcL@mgfcKkbnfmfR@kcbb"},
  {"Galaxy","I@mmkiV@mmihMcoejigmgqhsjtmsoqqnrjqhohmjkmjpkqmoomoomnlkljnlpoprnrkoikigkeodrQ@mmddW@mmccYfcgfjgghfkehbgefFtourxsuttwstpssrM@vhbb"},
  {"Meteor","RcmlckgxbuiyinvObpofkkvdmrO@jpiiY@iphhC@ipggE@gnccJ@krccE@lmbb"},
  {"Telescope","LlmnmuxsxmphxfxK@mnddIbotcwjdsBgmseuiipOqdtbxjulY@ufcdKcpfpftctWidjekfjgihhggfhe"},
  {"Stardust","BkdojunorkxgrangjFkenktnnqkwhqbnhkWkhmlqnmpktipenilYsaueyevhwlsjolphmeqeUsctewfuhujsiqjqhofreMtourxsuttwstpssrV@ffcc"},
  {"Taxi","OkepephkhYamelhgqgulymysasObnxnwqcqAglihmhmlNnhqhtlnlK@gsddL@gsccF@gsbbK@ssddL@ssccF@ssbbU@wocbKfnhnhofoKjnlnlojoKnnpnponoKrntntoro"},
  {"Race car","RamelhgqgulymysasMbnxnwqcqAglihmhmlNnhqhtlnlK@gsddL@gsccF@gsbbK@ssddL@ssccF@ssbbU@wocbKaieiekakRbjdjdnbnW@mpddKlnmnmrlrKknmnmoko"},
  {"School bus","CbgxgxsbsYbfufurbrOtlylyrtrAchfhfmcmAghjhjmgmAkhnhnmkmAphshsmpmNchehekckNghihikgkNkhmhmkkkNphrhrkpkJbnunuoboK@gsddL@gsccF@gsbbK@ssddL@ssccF@ssbbU@wnbb"},
  {"Fire engine","RaiqiqsasRqgwgwsqsMqmymyrqrKrhvhvmrmFshvhvlslLbeqeqgbgLcddddiciLfdgdgifiLidjdjiiiLldmdmiliLodpdpioiW@hmeeA@hmddF@hmbbBreueugrgK@fsddL@fsccF@fsbbK@ssddL@ssccF@ssbb"},
  {"Delivery van","AafpfptatNbfofosbsDpjujypytptFqktkwoqoOhgijmjjmkphoepfmcjgjK@fsddL@fsccF@fsbbK@tsddL@tsccF@tsbb"},
  {"Steam train","KpetetqpqKoeueugogRchlhlscsYbfmfmhbhNeijijnenDklwlwsksG@vodeObqwqwsbsK@fsddL@fsccF@fsbbK@nsddL@nsccF@nsbbK@usddL@usccF@usbbL@mddbN@icec"},
  {"Sailboat","JlcmcmtltRmcsemgFkdcpkpYnfnpvpOcrwrswgwResusuueuB@mwlcF@ivfb"},
  {"Airliner","IbmgkkkmcpbpkxjxpqoowlxkoeoF@mmldW@llkcBslwfyfwmBknqnnwlwA@flbbA@ilbbA@llbbA@olbbA@rlbb"},
  {"Helicopter","KldmdmklkKddvdvedeRdfgkrlqpdmO@pnigY@qmhfA@smeeF@tlddKkrlrlvkvKtruruvtvLhuxuxwhwI@ejddW@ejbb"},
  {"Hot air balloon","JhnmwrnR@mjjjO@mjgjY@mjdjU@lfbdCjtptpyjyEjtptpvjv"},
  {"Skateboard","AbnequqxmxrsufuarTblfotoxkyntrfraoR@guccR@succYmcogsgpjqnmlinjjggkg"},
  {"Traffic light","LkdodoykyKfatatxfxAgbsbswgwR@mfedW@lebbY@mledW@lkbbG@mredW@lqbb"},
};
static const u32 b_col[] = {HX(0x2aa4fa), HX(0xaf623a), HX(0x1f8a50), HX(0x9de9ff), HX(0x77c83b), HX(0x3b4acb), HX(0x262440), HX(0x8d8699), HX(0xf54294), HX(0xff852d), HX(0xff8d9e), HX(0xee3045), HX(0xffd9a9), HX(0x06c5ae), HX(0xfff394), HX(0xac46ce), HX(0xfffef3), HX(0xffce1b),HX(0x176699),HX(0xcd9869),HX(0x712758),HX(0x523337),HX(0xa6d5fd),HX(0xfee3df),HX(0xd0ec48),HX(0x327276)};
static const char b_letters[] = "BCDFGIKLMOPRSTUVWYAEHJNQXZ";
static const char *const b_play[]={"Stickers","Pet parade","Ocean friends","Space camp","On the move"};
static const struct { const char *name,*group,*draw; } b_extra[]={
  {"Fine strands","Hair","l46zz4900*s2zzkii"},
  {"Silky lock","Hair","s2zzhii*nz2ih"},
  {"Parted hair","Hair","l56zz5900*s2zz9ii"},
  {"Split nib","Shapes","s46w1ii-swz81ii"},
  {"Twin rails","Patterns","sw2c1disw2c1ni"},
  {"Zipper","Patterns","sw391gfsw391klswi21icswi21io"},
  {"Music staff","Patterns","swzc3ii*w40ca0"},
  {"Coffee ring","Spatter","s2vv2ii-s2uu7ii*n77g7W25d34w153f"},
  {"Backrun","Spatter","s2vw3ii-s2svcii+s2ruziiW96*n66a6"},
  {"Water ripples","Nature","s2ww1ii-s2tt1ii+s2nn1ii-s2ll1ii*n33faW34"},
  {"Sea foam","Nature","o71hzI*n44e7dg0v175fW84*s2zzjii"},
  {"Wildflower","Nature","vh8iaK7-s2771iis2441iiW43"},
  {"Seed heads","Nature","vh8ia-w46ki1vy21dW52"},
  {"Halo","Light","s2zzzii+s2bbzii"},
  {"Pine tree","Nature","@Wmbqhogqjtlpkrnvprpusxusuqtrvnunxlxluhvitcufrhodphmjkfliikgih"},
  {"Clover","Nature","@WmmnmptswrxntWmmkmgjfggeidjekcmcodpfnjWmmnksivjwmwouovpvrttrsnoWmmnomtkvivguhsftdrdpenjm"},
  {"Rosette","Nature","@WplsivhxkxowqvqultkWoospvrtvqxoxnwrsrrWlpmtmwixfvetesjtktWjngqdrbobkcidienfoWkkgjdhfdibkblchghhWnjmfmcqbtdufugpfofW@mmdd"},
};
enum { B_SINGLE=LEN(b_tips)+LEN(b_stickers), B_EXTRA=B_SINGLE+LEN(b_play), B_TIPS=B_EXTRA+LEN(b_extra) };
static int b_trail(int id) { return id>=B_SINGLE && id<B_EXTRA; }
static int b_start(int g) { return LEN(b_tips)+(g?12*(g+1):0); }
static int b_sticker(int id,int dab) { int g=id-B_SINGLE; return b_start(g)+(u32)dab%(g?12:24); }
static Tip b_badge(const char *s) {
  enum { N = 144, Z = N/24 }; Surf t = r_surf(N,N); if (!t.p) return (Tip){0};
  while (*s) {
    u32 c = b_col[strchr(b_letters,*s++)-b_letters]; V p[40]; int n = 0;
    if (*s == '^') {
      int r = s[1]-'a'; s += 2, n = 40;
      FR(i,20) { float f = i*3.141593f/19, x = cosf(f), y = -sinf(f); p[i] = (V){Z*(12+x*r),Z*(16+y*r)}, p[39-i] = (V){Z*(12+x*(r-1.5f)),Z*(16+y*(r-1.5f))}; }
    } else if (*s == '@') {
      float x = s[1]-'a', y = s[2]-'a', a = s[3]-'a', b = s[4]-'a';
      s += 5, n = 40; FR(i,n) { float f = i * 6.2831853f/n; p[i] = (V){Z*(x+a*cosf(f)),Z*(y+b*sinf(f))}; }
    } else while (*s >= 'a') p[n++] = (V){Z*(s[0]-'a'),Z*(s[1]-'a')}, s += 2;
    R r = r_vbox(p,n); Paint paint = {P_LINEAR,{mix(c,~0u,26),mix(c,HX(0x210637),30)},{0,r.y1-r.y0,r.x0-r.x1,0,r.x1,r.y0}};
    cov_begin(r); FR(i,n) cov_line(p[i],p[(i+1)%n]); cov_end(&t,&paint,ID,1,0);
  }
  u8 *a = malloc(N*N); if (!a) return free(t.p),(Tip){0}; FR(i,N*N) a[i] = t.p[i]>>24; return (Tip){N,N,a,t.p};
}
static struct { Tip *t; u32 *hash; int n; } b_store[2];
typedef struct { u16 n,rank[4]; u8 mode[4]; u16 frame[]; } BPipe;
static BPipe *b_pipe(int id) {
  if (id<B_TIPS) return 0;
  int i=id-B_TIPS;
  if ((u32)i>=b_store[0].n || b_store[0].t[i].w) return 0;
  return (BPipe *)b_store[0].t[i].a;
}
static int tip_pick(int id,int dab,float pressure,float turn,float tilt,float lean,u32 seed) {
  if (b_trail(id)) { seed^=seed>>16,seed*=0x7feb352du,seed^=seed>>15; return b_sticker(id,dab+(seed>>8)%24); }
  const BPipe *p=b_pipe(id); if (!p) return id;
  int index=0;
  FR(i,4) {
    int n=p->rank[i],v=0; if (!n) break;
    switch (p->mode[i]) {
      case 1:v=dab%n; break;
      case 2: {
        u32 x=seed+(u32)(dab*4u+i)*0x9e3779b9u; x^=x>>16,x*=0x45d9f3bu,x^=x>>16; v=x%n;
      } break;
      case 3:v=pressure*n; break;
      case 4:v=(int)floorf((turn+2.25f)*n+.5f)%n; break;
      case 5:v=(.5f+.5f*tilt*cosf(6.2831853f*lean))*n; break;
      case 6:v=(.5f+.5f*tilt*sinf(6.2831853f*lean))*n; break;
    }
    index=n*index+CL(v,0,n-1);
  }
  return p->frame[index];
}
static Tip b_made[2][MAX(B_TIPS, LEN(b_grains))];
static int b_ready(int kind, int id) { if (!kind && b_trail(id)) id=b_sticker(id,0); return id >= (kind ? LEN(b_grains) : B_TIPS) || b_made[kind][id].a; }
static const Tip *b_get(int kind, int id) {
  if (id<0) id=0;
  if (!kind) { if (b_trail(id)) id=b_sticker(id,0); BPipe *p=b_pipe(id); if (p) id=p->frame[0]; }
  int n = kind ? LEN(b_grains) : B_TIPS, i = id - n;
  if (i >= 0 && i < b_store[kind].n) return b_store[kind].t + i;
  Tip *t = b_made[kind] + (i < 0 && id > 0 ? id : 0);
  if (kind && id>=45 && id<LEN(b_grains)) {
    static u8 mask[][4]={{0,255,255,0},{0,255,255,255},{0,0,0,255}};
    *t=(Tip){2,2,mask[id-45]};
    return t;
  }
  if (!kind && id>=B_EXTRA && id<B_TIPS && !t->a) {
    const char *spec=b_extra[id-B_EXTRA].draw;
    if (*spec=='@') *t=b_badge(spec+1),free(t->c),t->c=0;
    else *t=(Tip){BN,BN,b_draw(spec,0),0};
  }
  else if (!kind && id >= LEN(b_tips) && id < B_SINGLE && !t->a) *t = b_badge(b_stickers[id-LEN(b_tips)].art);
  else if (!t->a) *t = (Tip){BN, BN, b_draw(kind ? b_grains[t - b_made[1]].draw : b_tips[t - b_made[0]], kind), 0};
  if (!t->a) {
    static u8 dot=255; static const Tip fallback={1,1,&dot};
    return io_limit(),&fallback;
  }
  return t;
}
static const Tip *tip_get(int id) { return b_get(0, id); }
static const Tip *grain_get(int id) { return b_get(1, id); }
static size_t b_bytes;
static size_t b_cost(Tip t) { return t.w?(size_t)t.w*t.h*(t.c?5:1):sizeof(BPipe)+t.h*2; }
static void b_revert(int count[2]) {
  FR(g,2) while (b_store[g].n>count[g]) {
    Tip *t=b_store[g].t+--b_store[g].n; b_bytes-=b_cost(*t), free(t->a), free(t->c);
  }
}
static int b_next(int n) { return !n?8:n<8 || (n&(n-1))?0:n*2; }
static int b_keep(int kind,Tip t,u32 hash) {
  int i=b_store[kind].n,cap=b_next(i);
  if (i>=B_MAX || b_bytes+b_cost(t)>MEM_MAX/4 || (cap && (!resize_array(&b_store[kind].t,cap,sizeof t) || !resize_array(&b_store[kind].hash,cap,sizeof hash))))
    return free(t.a),free(t.c),io_limit();
  b_store[kind].t[i]=t,b_store[kind].hash[i]=hash,b_store[kind].n++,b_bytes+=b_cost(t);
  return (kind?LEN(b_grains):B_TIPS)+i;
}
enum { IT_AUTO, IT_DARK, IT_LIGHT, IT_ALPHA, IT_COLOR };
static int b_build(int kind,const u8 *a,const u32 *c,int w,int h,int how,int color) {
  if ((u32)kind>1 || !z_dim(w,h) || (how?!c:!a) || !io_ok()) return 0;
  int n=kind?LEN(b_grains):B_TIPS,i=0,f=(MAX(w,h)+B_SIDE-1)/B_SIDE;
  Tip t={(w+f-1)/f,(h+f-1)/f}; size_t z=(size_t)t.w*t.h;
  t.a=malloc(z); if (color) t.c=malloc(z*4);
  if (!t.a || (color && !t.c)) return free(t.a),free(t.c),io_limit();
  if (f==1 && !how) { memcpy(t.a,a,z); if (c) memcpy(t.c,c,z*4); }
  else FR(y,t.h) FR(x,t.w) {
    u32 s[5]={0},k=0;
    for (int v=y*f;v<MIN(h,y*f+f);v++) for (int u=x*f;u<MIN(w,x*f+f);u++,k++) {
      int j=v*w+u; u32 p=c?c[j]:0;
      if (how) {
        int l=(CH(p,0)*77+CH(p,1)*150+CH(p,2)*29)>>8;
        s[4]+=(how==IT_DARK?255-l:how==IT_LIGHT?l:255)*(p>>24)/255;
      } else s[4]+=a[j];
      if (color) {
        if (kind?f>1:how!=0) p=premul(p);
        FR(q,4) s[q]+=CH(p,q);
      }
    }
    int j=y*t.w+x; t.a[j]=s[4]/k;
    if (color) { u32 p=RGBA(s[0]/k,s[1]/k,s[2]/k,s[3]/k); t.c[j]=kind && f>1?unpremul(p):p; }
  }
  c=t.c;
  u32 g = 2166136261u ^ t.w; for (size_t j = 0; j < z; j++) g = (g ^ t.a[j]) * 16777619u, g = c ? (g ^ t.c[j]) * 16777619u : g;
  while (i < b_store[kind].n && !(b_store[kind].hash[i] == g && b_store[kind].t[i].w == t.w && b_store[kind].t[i].h == t.h && !b_store[kind].t[i].c == !c && !memcmp(b_store[kind].t[i].a, t.a, z) && (!c || !memcmp(b_store[kind].t[i].c, t.c, z * 4)))) i++;
  if (i<b_store[kind].n) return free(t.a),free(t.c),n+i;
  return b_keep(kind,t,g);
}
static int b_add(int kind,const u8 *a,const u32 *c,int w,int h) { return b_build(kind,a,c,w,h,0,!!c); }
static int b_animated(BPipe *p) {
  int n=p->n,prod=1;
  FR(i,4) {
    int r=p->rank[i];
    if (!r) break;
    if (r>n/prod || p->mode[i]>6) return free(p),0;
    prod*=r;
  }
  if (!n || prod!=n) return free(p),0;
  FR(i,n) {
    int j=p->frame[i]-B_TIPS;
    if ((u32)j>=b_store[0].n || !b_store[0].t[j].w) return free(p),0;
  }
  Tip t={0,n,(u8 *)p}; size_t size=b_cost(t); int i=b_store[0].n;
  FR(j,i) if (!b_store[0].t[j].w && b_store[0].t[j].h==n && !memcmp(b_store[0].t[j].a,p,size)) return free(p),B_TIPS+j;
  return b_keep(0,t,0);
}
static int tip_add(const u8 *a, const u32 *c, int w, int h) { return b_add(0, a, c, w, h); }
static int grain_add(const u8 *a, int w, int h) { return b_add(1, a, 0, w, h); }


static const struct { const char *group,*name,*brushes; } b_sets[]={
  {"Favourites","Essentials","Pencil:s4m10e35h70x55g1L60l45|Ink pen:s7m0i4|Marker:k4s30m80d60h85i5|Brush:k2s28m30d90e20h60b50w45p70i5|Watercolour:k2s60m30d55e10h35b60w85p70i5W150g5x35|Round oil:k2s40m40e45t12b45w10p75i3x24g4z65|Airbrush:k1s120d45e0h0i5L30|Charcoal:s36m40d80e10t23A100i8x80g3L70l40|Gouache:k2s44m50e70h88b25w10p50i4g4x30|Blender:k3s60m80d85e30h20i5p80|Eraser:k6s36m40h95i5|Brush pen:s18m0i3I3O8|Calligraphy:s22m85r16a12i3|Soft pencil:s14m35d75e5h30x80g2L70l60|Fine pencil:s2m40e20h90x35g1|Technical:s3i5|Highlighter:k4s36d35t1r45a12i4M1|Flat oil:k2s56m75e45t14a25f1b40w5p80i2x22g4z65|Pale wash:k2s180m70d35e25h15b40w90p60W90g5x45|Chalk:s30m60d90e30t21A100i9x75g3|Palette knife:k2s70m90t29a25f1b35p92i2|Soften:k5s70m80d70e20h10i15|Soft eraser:k6s110m80d60e10h0i5|Spatter:s90m50t34A100F1c45S70i60"},
  {"Pencils","Graphite","2H pencil:L60l45s3m40d45e20h92x45g4|HB pencil:L60l45s4m15d85e25h75x55g1|2B pencil:L60l35s5m15d95e31h67x58g2|4B pencil:L60l20s8m20e40h68x54g2|8B pencil:L60l12s14m30e48h69x42g3|Clutch:l45s2m80d90e35h95x30g1|Carpenter:L60l45s14m75d85e25t9a12x65g2|Sketchy 4B:L60l45s8m20d75e10h45x72g2n2c14S60|Smudged 8B:k2i5L60l45s28m30e8h20x82g3b55w25p70|Side shade:s42m80d85e35h34r49a12x60g2"},
  {"Pencils","Coloured pencils","Wax pencil:L65l35s7m30d75e15h55x78g2|Oil pencil:L65l35s8m35d95e30h65x55g1V5|Aquarelle:L65l35s7m30d60e10h45x65g5W60|Pastel pencil:L65l35s12m45d85e20h30x80g3|Crayon:L65l35s18m60d95e45t27A100x70g2z130|Wax sketch:L65l35s7m30d56e15h55x78g2n2c14S60"},
  {"Sketching","Sketching","Conte crayon:s16m40d90e20t22x70g3L60|Graphite stick:s30m65d52e15t24a25f1x80g2n2c14S60|Sanguine:s14m35d85e15t21A100x65g5L60|Graphite dust:s90m80d35e5h0x55g2c10|Lead wash:h18s40m70x38g5d60e20|Carbon:h70s10m20x69g24L50|Layout stick:s18m80t24x46g8"},
  {"Pencils","Drafting","1 px lead:s1i12|2 px lead:s2i12|3 px lead:s3i12d86x20g1|Lead holder:h90s4m40d90e40g1x28|Stencil:s14t1i4|Ruling pen:i3s10m30r30f1|Italic rule:i4s18m70t9a17"},
  {"Inking","Pens","Ballpoint:i4s3m70d85e35h80x25g24|Fineliner:i4s4m92|Gel pen:i4s5m75W25|Fountain pen:i3s7m25r45a12|Dip pen:i4s6m0I2O4|Mapping nib:i4s3m0I3O6|G nib:i4s9m0I1O5|Dry G nib:i3s9m0I1O5t28f1x55g42|Rollerball:i4s5m85d95e85W40|Reed pen:i3s14m55r35a14x28g1"},
  {"Inking","Brush and ink","Sable brush:i3s16m0I3O10|Ragged sable:i7s16m0I3O10t40A100S25|Sumi brush:i3s40m5d99e55t28x30g8O14f1|Round ink:i3s26m8O6|Dry ink:i3s26m8O6t28f1x55g42|Chinese ink:i3s60m10d85e35W90g8x25O10|Hake:i3s90m80e40t14a25f1x18g4z65|Ink wash:k2i3s80m30d35e10h40W130b35w85p60"},
  {"Line art","Clean lines","Crisp line:i4s5m10|Soft line:i4s6m15d90e40h45|Tooth:i4s7m20d95e50h80x45g24|Velvet:i4s9m5d75e20h20|Comic line:i4s11m0I4O12|Outline:i4s14|Cartoon:i4s18m4r85O15"},
  {"Markers","Markers","Alcohol:k4i5s34m80d55h92|Brush marker:k4i5s30m10d60h85|Chisel:k4i5s40m92d70t9a12|Felt-tip:k4i5s12m75d85h85x20g1|Permanent:k4i5s24m90d96h92|Paint specks:k4i10s24m90d96H12T45V35t13A100c10|Fluorescent:k4i5s36d32t1r45a12M1|Paint marker:i5s18m85W20|Worn felt:k4i3s34m70d70t9x80g1a25f1"},
  {"Oils","Oil brushes","Round bristle:k2i3g4s36m40e45t12b45w8p75x18z65|Flat bristle:k2i3g4s56m80e50t14a25f1b40w5p80x18z65|Filbert:k2i3g4s48m55e50t6a25f1b50w8p78x18z65|Bright:k2i3g3s44m88e65t9a25f1b25p60x18z65|Fan brush:k2i3g4s80m75d80e35t17a25f1b55w5p80x18z65|Rigger:k2i3g4s7m5e70h90b20w5p85x18O12z65|Sable glaze:k2i3g13s60m50d30e15h35b55w35p70x15|Scumble:k2i8g3s70m65d80e35t25A100b20p40x54z75|Impasto:k2i3g4s64m70e85t16a25f1b18p90x18V18T10z65|Hog bristle:k2i3g3s70m60e40t13b35p85x32z65|Broken colour:k2i10g13s70m60e40t13b35p85x45H12T45V35A100c10|Dry bristle:k2i4g3s36m40e45t26b15w8p75x48z70"},
  {"Oils","Knives","Flat blade:k2i2t29a25f1m90s72b30p90|Trowel:k2i2t9a25f1m90s120b20p70x45g13|Scraper:k2i2t28f1m90s90b70p95|Knife edge:k2i2t29f1m90s60r100b10p95|Loose knife:k2i2t28f1m90s80x60g40b40p88S20"},
  {"Acrylic","Acrylic","Round acrylic:k2i3g12s38m35e65h85b20w5p45x14z70|Flat acrylic:k2i3g12s60m85e75t9a25f1b18p50x18z70|Angle shader:k2i3g12s54m80e75t9a12b15p50x25|Acrylic rake:k2i3g4s50m60e60t11b25p65x18f1z65|Heavy body:k2i3g12s64m70e95t15a25f1b12p80x15V16|Fluid acrylic:k2i3s44m25d80e40h70b35w40p60W70|Foam brush:k2i3g26s100m96d90e75t2b10w10p30x52z60"},
  {"Gouache","Gouache","Opaque:k2i4g4s42m45e80h92b18w5p40x22|Dry gouache:k2i3g3s42m70e80b18w5p40x48t9a25f1z70|Matte:k2i7g4s52m65d95e60t21A100b22w10p45x45|Thin gouache:k2i4s48m35d55e20h70b35w55p55W50|Poster paint:k2i4g4s60m80h95b8p30x12|Dry poster:k2i3g4s60m70b8p30x12t9a25f1|Tempera:k2i4g4s26m30d75e40t11b25w10p60x18f1z65|Casein:k2i4g5s56m70d90e55t2b20w5p50x55"},
  {"Watercolour","Washes","Round wash:k2i5g5s50m20d72e18h55b45w85p65W140x30|Mop:k2i5g5s120m45d45e15h30b55w90p70W110x30|Flat wash:k2i5g5s140m92d40e25t2b35w90p60W120x40|Wet in wet:k2i5g5s100m50d56e12h0b68w85p80x20|Dry brush:k2i4g5s70m60d75e20t26x85b20w40p60|Glaze:k2i5g5s80m60d22e40h70b15w80p40W90x20|Dark edges:k2i5g5s64m40d50e20h85b25w80p50W255x15|Fine wash:k2i5s9m5d80e40h75b30w80p80W110O12|Bamboo wash:k2g5s120m32d66e32h18b35w76p60W180x29|Shaded wash:k2g5s80m40d60e22t36A100b40w80p65W140x35|Pigment tide:k2g5s90m50d70e18t40A100b40w80p68W210x50|Deep wash:k2g5s64m35d75e35h50b45w64p65W220x30|Dry mop:k2g5s160m60d79e48t25A100b20w45p40x56"},
  {"Watercolour","Water effects","Water drops:k2i20w85s90m60d45e30t36A100b70p60W160|Splash:k2i78w85s120m70d72t34A100F1S66c35b30p50W150|Bleed:k2i12w85s110m50d35e10t40A100b75p75W200|Backrun:k2i40w85s160m80d70t167A100S75b60p60W255e20x62g5c18|Splashed wash:k2i50s62m55d65e35t35A100c45b30w55p60W180|Salt wash:k2g5s64m35d75e35h50b45w64p65W220x75z70"},
  {"Airbrush","Airbrush","Soft air:k1i5s140d40e0h0L35|Fine mist:k1m40i5s24d55e0h20L35|Hard spray:k1i5s80d70e0h70|Spray can:k1i5s130d92e40t20A100F1n2|Mist:k1i5s260d15e0h0|Coarse spray:k1i11s160d92e40t31A100F1n2|Splutter:k1i30s180d90e30t32A100F1S60"},
  {"Pastel and chalk","Pastels","Soft pastel:i8A100s40m65d95e30t21x55g4|Hard pastel:i8A0s22m45d90e30t22x70g2|Oil pastel:i8A100s34m60e55t27x42g4z75|Pastel stick:i8A0s70m85d95e32t24a25f1x55g3z75|Blackboard:i8A100s26m70d90e40t27x82g3z130|Pavement:i8A100s64m80d95e40t23x70g26|Dusty pastel:i8A0s90m80d35e8h0x80g3"},
  {"Charcoal","Charcoal","Vine:i7L70l40s26m35d65e8t21A100x78g3|Willow:i7L70l40s18m25d75e12h35x82g3|Compressed:i7L70l40s30m40e35t22x60g2|Coal pencil:i7L70l40s9m15d95e15h50x52g3z50|Coal block:i7L70l40s90m85d88e25t24a25f1x66g3z60|Coal dust:i7L70l40s120m80d42e4h0x52g6z72"},
  {"Calligraphy","Calligraphy","Broad nib:i2s30m92t1r16a12|Steep nib:i2s30m92t1r16a20|Pointed nib:i2s16m0I1O3|Italic nib:i2s20m85r22a12|Copperplate:i2s12m0a15r40O2|Gothic nib:i2s44m96t1r24a12|Blackletter:i2s34m75t9a13x12g4|Scroll nib:i2s36m96t163r30a12"},
  {"Blenders","Blenders","Feather mix:k3s92m55d60e20h0i10p64|Smudge:k3s40m70d95e40h55i3p96|Grain smudge:g2k3s40m70d95e40h55i3p96x75z150|Bristle mix:k3s60m70d90e35t12i3p92f1|Stump:g2k3s24m55d90e30h45i4p88x50|Soft blur:k5s90m80d80e20h0i15|Finger:g2k3s50m75d80e35t2i4p90x25|Fan blend:k3s90m80d75e30t17a25f1i3p88|Water brush:k3s80m55d70e15h30i5p65"},
  {"Erasers","Erasers","Cut edge:k6i5s28m92r45a25f1|Ragged:k6i7s36m40t40A100S25|Paper lift:k6i5s36m40g2x75z150|Soft round:k6i5s120m85d55e8h0|Kneaded:k6i8s60m60d53e22t21A100x53g2|Eraser pencil:k6i5s7m25h75x35g1|Scrape:k6i3s50m80t28f1x32g3|Vinyl:k6i3s64t1|Texture lift:k6i9s90m75d80e30t25A100F1x60g3"},
  {"Texture","Surfaces","Sponge:m80e50i12s110t30A100F1|Canvas rub:m80e50i12s120h60x98g14|Pine grain:m80e50i5s130t2x98g20|Oak grain:m80e50i5s130t2x98g21|Concrete:m80e50i12s150t23A100x90g26|Stone:m80e50i12s120t40A100x85g25|Grunge:m80e50i12s150t36A100x98g44|Crackle:m80e50s140t2x100g29|Cork:m80e50i12s120t2x95g23|Crumple:m80e50s160t2d82x100g10|Leather:m80e50s130t2x92g30|Bark:m80e50i12s120t40x98g22A100"},
  {"Nature","Plants","Grass:s90m60t46i18S30V30H5c5|Tall grass:s130m60t47i20S35V30H5|Grass tuft:s80m50t45i31S36A12V35H6c20|Leaves:s50m50t42A100i90S55c80V35H8|Leafy branch:s42m60t41i40f1A25S35V30H6c45|Foliage:s110m60t44A100F1i30S50c45V40H7|Petals:s40m40t43A100i110S60c110V20H5|Pine needles:s54m50t50f1A16i3S40V25H4c32n2|Meadow stars:s40m50t78A100i120S60c140V30H12"},
  {"Nature","Weather","Clouds:k1s240m60d35e15t53A100F1i14S45c25|Puffy clouds:k1s160m60d55e25t52A100F1i14S50c30|Smoke:k1s170m50d22e8t53A100S50c20i10|Fog:k1s420m80d12h0c40i12|Rain:s160m70d90t55a4i28c16S40|Snowfall:s18m33d95A0F0i88S78c550h15n5|Snowflakes:s78m40t72A100i110S65c45|Stars in the sky:s14m20h40i400S90c700D70"},
  {"Nature","Hair and fur","Fur:s70m50t54f1a25i7S40V30A10O10I4|Dense fur:s90m60t49A100i10S40V35O8I3|Fine strands:s30m0t159a25f1i3I4O10|Silky lock:s60m10t160a25f1d98i3I3O10|Parted hair:s30m0t161a25f1i2I4O10|Feather:s80m50t48f1a25i70S30V15"},
  {"Effects","Light","Sparkle:M2s60m30t58i110S70c90|Starburst:M2s110m40t59A100i120S50c50|Glow:k1M2s120m60d35h0|Lens bokeh:M2s80m50d35h88i90S70c130|Hex lights:M2s80m50d35t10i90S60c130|Bubbles:M2s70m40d85t62i90S75c110|Fairy dust:M2s24m30d80h10i160S85c330D60|Light streak:M2s60m10t172r18f1i3I20O30|Fireflies:M2s30m40d95t172i260S70c300H8"},
  {"Effects","Ink and dirt","Fine spatter:s90m60t31A100F1i45S40c25|Big spatter:s120m60t32A100F1i60S50c35|Ink blots:s80m40t38A100S80i150c120|Splats:s110m40t34A100F1S65i110c60|Splash marks:s110m40t35A100F1S65i110c50|Drips:s30m30t43a50S60i120c60|Coffee ring:s140d78t166A100i300W60|Scratches:s90m60t55a25f1A12i20D25c10|Rust:s100m60t23A100F1i14x90g44H6V35"},
  {"Patterns","Stamps","Arrowheads:m80s30t4f1i140|Hearts:m80s40t70i130S30|Stars:m80s44t57a75i130S30A20|Paw prints:m80s50t71f1a25i170c25|Crosses:m80s36t73i140|Rings:m80s40t61i105|Diamonds:m80s34t3i110|Hexagons:m80s46t10i92|Crescents:m80s40t5f1a25i70|Beads:m80s18h70i100V12|Candy hearts:m80s40t70i130S30H190T30V15|Bright stars:m80s44t57a75i130S30A20H200T30V15|Jewel beads:m80s18h70i100V26H180T30"},
  {"Comics","Screentones","Dots:i5s110x100g34|Fine dots:i5s110x100g35|Lines:i5s110x100g36|Diagonal:i5s110x100g37|Crosshatch:i5s110x100g38|Grid:i5s110x100g39|Sand:i5s110x100g43|Cells:i5s110x100g32|Soft dots:i5s110x100g34h10z170|Wide stripes:i5s110x100g36z280t1r80"},
  {"Comics","Hatching","Hatch:s60m45g37x100i7z73|Level hatch:s60m40g36x100i7z55|Cross-hatch:s60m45g38x100i7z66|Speed lines:s78m60t165a25f1i3r35O24|Scribble:s70m50t74A100i45S40|Stipple:s70m60t12A100F1i23c16"},
  {"Play","Drawing box","Crayon tip:s18m80t27x50g2i5|Fat pencil:s14m50h88g2x35|Ribbon:s25m95r15a12i3|Candy stripe:s26m95t9f1a25r70i18H180V12|Block party:s40m95t9f1i4H200V12A100F1S55|Glitter trail:s54m70t58A100S40c45i42H200T20|Fairy glitter:s24m45t58A100S40c45i42H200T20|Fizzy stars:s44t57A100i80S60c75H200|Star dust:s20t57A100i80S60c75H185m45|Rainbow:s45m80t21i10H200g3x65|Magic marker:k4s32m75d82h98H160|Bubble trail:s62m60t62S40i80c30H200|Petal party:s70m75t43A100c55S45H175i32|Fluffy cloud:s80m60t52i16A100|Party spray:s64m75t39A100i18H200|Confetti:m80s90t39A100i70c60H200T40"},
  {"Inking","Nibs and quills","Swan quill:i3s20m10t6a14|Split nib:s24m65t162i3f1|Hollow nib:i3s35m60t8r24a13W150d75|Needle:i3s5m5r50a22|Reed brush:i4s24m60t14a21x34g5|Swash:i3s48m12t4f1O16|Dry swash:i3s48m12t28f1O16x55g42|Scroll pen:i3s42m95t7r26a14x15g7"},
  {"Line art","Line effects","Spring:s25t8i10A100F1S55|Sketch seam:s30t68f1i110a10|Broken dash:s15t9f1i150S50|Arrow trail:s36t4f1i90r58|Music staff:s45t165f1i8a25|Twin rails:s45t163f1i8a25|Pen scratches:s58t55a25f1i12D35|Loose rings:s32t66f1i90a13|Wire coil:s26t68f1r45A100x25g15F1S55"},
  {"Comics","Lettering","Bubble line:i3s16m40r90h85O8|Sign painter:i3s16r90h85O8|Black ink:i3s12m5h95O4|Tilted ink:i3s12h95O4|Brush script:i3s30m10t6a20O10|Comic nib:i3s24m45t9a11|Broad comic:i3s48m80t9a12r22|Lettering:i3s8m92h78x18g1|Wide quill:i3s32m65t9a17x34g4|Brush script XL:i3s40m20r46a11I3O7|Thin stroke:i3s40m0r46a11I14O22|Brush ribbon:i2s55m80t9f1r64|Flat ribbon:i2s110m80t9f1r22a12"},
  {"Nature","Garden","Wildflower:s68m50t170i140A100S45H14|Falling petals:s54m35t43i135S50c150H10|Flower bed:s140m60t76A100i60S45c40V35H14|Rose bush:s92m45t175i65A100S38c30H12|Pine tree:s156m55t173i62F0S32|Seed heads:s83m50t171A10i38c35S36H10|Clover:s58m50t174A100i70S28H4c22"},
  {"Nature","Coast","Sea foam:s90t169i17A100c12S42m55V16|Beach sand:s120t21i11A100x50g24|Reflection:s165t55a25i21S42H3V20c12|Water ripples:s130m60d95t168r30i60S50c25F1|Rocks:s90m60t33A100F1i60S50V40c25|Pebbles:s110m60t80A100i55S40V35"},
  {"Patterns","Ornaments","Scallop:s34t5i83f1|Diamond chain:s35t3i85f1|Cross stitch:s30t73i97a13f1|Zipper:s30t164i38f1|Loop trim:s36t8i60f1|Wire loops:s50t66i48f1a12|Star stitch:s48t58i47f1a10|Pennants:s40t4i52f1x75g36|Brush mesh:s80t81i60A15"},
  {"Texture","Fabric","Burlap:m85i8s120x92g18|Fine linen:m85i8s120x92g15z50|Twill:m85i8s120x90g16|Basket weave:m85i8s130x97g17|Scales:m85i8s120x100g31|Scrim:m85i8s90x98g39z63"},
  {"Patterns","Chains","Chain links:s30t66f1i50|Rope:s30m90t7f1a12i34r65|Stitches:m80s36t68f1i160|Dashes:m80s30t68f1i150r60|Dot trail:m80s10i210|Railway:s46t67f1i24|Candy chain:m80s34t66f1i78H200T30V15|Gumdrops:m80s10i210H200T30V15"},
  {"Pixel","Pixel art","1 px pencil:X1i10s1|2 px pencil:X1i10s2|3 px pencil:X1i10s3|4 px square:X1i10s4t1|8 px square:X1i10s8t1|12 px round:X1i10s12|16 px square:X1i10s16t1|Pixel dither:X1s16t1x100g45i10|Quarter tone:X1s16t1x100g46i10|Three-quarter:X1s16t1x100g47i10|Pixel spray:X1i100s1n3c500|1 px eraser:k6X1i10s1|Block eraser:k6X1i10s8t1"},
};
static const struct { char key; u8 type; u16 at; float unit; } b_keys[] = {
#define K(c, f, t, u) {c, t, offsetof(Brush, f), u}
  K('s', size, 0, 1), K('m', minsize, 0, .01f), K('d', dens, 0, .01f), K('e', mindens, 0, .01f), K('h', hard, 0, .01f), K('b', blend, 0, .01f), K('w', dilute, 0, .01f), K('p', persist, 0, .01f), K('i', space, 0, .01f), K('x', tex, 0, .01f),
  K('a', angle, 0, .01f), K('r', round, 0, .01f), K('c', scatter, 0, .01f), K('S', jsize, 0, .01f), K('A', jangle, 0, .01f), K('R', jround, 0, .01f), K('D', jdens, 0, .01f), K('H', jhue, 0, .01f), K('T', jsat, 0, .01f), K('V', jval, 0, .01f),
  K('z', gscale, 0, .01f), K('I', taperi, 0, .01f), K('O', tapero, 0, .01f), K('L', tsize, 0, .01f), K('l', tdens, 0, .01f), K('f', follow, 1, 1), K('F', flip, 1, 1), K('n', count, 1, 1), K('W', wet, 1, 1), K('M', mode, 1, 1), K('k', tool, 1, 1), K('X', pixel, 1, 1), K('t', tip, 2, 1), K('g', grain, 2, 1),
#undef K
};
static void b_spec(Brush *b, const char *s) {
  while (*s && *s != '|') {
    int k = 0; while (b_keys[k].key != *s) k++;
    float v = 0, *f = (float *)((u8 *)b + b_keys[k].at); while (*++s >= '0' && *s <= '9') v = v * 10 + *s - '0';
    v *= b_keys[k].unit;
    if (b_keys[k].type == 2) *(u16 *)f = v; else if (b_keys[k].type) *(u8 *)f = v; else *f = v;
  }
  b->psize = b->minsize < 1, b->pdens = b->mindens < 1, b->flip = !!b->flip;
}
static const u8 b_home[]={0,6,3,9,2,21,10};
static void brushes_init(void) {
  set_new(LB_GRAIN, "Surfaces", "Paper, cloth and patterns", 0); FR(i, LEN(b_grains)) { Grain g = {i}; snprintf(g.name, sizeof g.name, "%s", b_grains[i].name), lib_add(LB_GRAIN, &g); }
  FR(s, LEN(b_sets)) {
    if (s == 1) {
      set_new(LB_BRUSH,"Play","Sticker trails",0);
      FR(i,LEN(b_play)) {
        Brush b={.tip=B_SINGLE+i,.minsize=1,.dens=1,.mindens=1,.hard=1,.size=76,.space=1.13f};
        snprintf(b.name,sizeof b.name,"%s",i?b_play[i]:"Surprise"),lib_add(LB_BRUSH,&b);
      }
      for (int g=1;g<LEN(b_play);g++) {
        set_new(LB_BRUSH,"Play/Stickers",b_play[g],0);
        FR(i,12) {
          Brush b={.tip=b_start(g)+i,.minsize=1,.dens=1,.mindens=1,.hard=1,.size=96,.space=1.16f};
          strcpy(b.name,b_stickers[b.tip-LEN(b_tips)].name), lib_add(LB_BRUSH,&b);
        }
      }
    }
    if (s==1) {
      set_new(LB_BRUSH,"Play/Stickers","Storybook",0);
      FR(i,24) {
        Brush b={.tip=LEN(b_tips)+i,.minsize=1,.dens=1,.mindens=1,.hard=1,.size=88,.space=1.16f};
        strcpy(b.name,b_stickers[i].name),lib_add(LB_BRUSH,&b);
      }
    }
    set_new(LB_BRUSH,b_sets[s].group,b_sets[s].name,0);
    for (const char *p=b_sets[s].brushes;*p;p+=strcspn(p,"|"),p+=*p=='|') {
      Brush b={.minsize=1,.dens=1,.mindens=1,.hard=1,.space=.06f};
      int n=strcspn(p,":");
      snprintf(b.name,sizeof b.name,"%.*s",n,p),b_spec(&b,p+n+1),lib_add(LB_BRUSH,&b);
    }
  }
  FR(i,LEN(b_home)) A.b[i]=L.brush[b_home[i]], A.b[i].tool = i;
  A.b[T_SELPEN] = A.b[T_SELERASE] = (Brush){.size = 30, .minsize = 1, .dens = 1, .mindens = 1, .hard = .95f, .space = .05f, .tool = T_PENCIL, .name = "Selection"};
}

static int b_img(const Img *m,int how,int grain) {
  if (!m->p || !z_dim(m->w,m->h) || !io_ok()) return 0;
  int al=0,ch=0,rgb=0,n=m->w*m->h;
  if (grain || how==IT_AUTO) FR(i,n) {
    u32 p=m->p[i]; al|=p>>24<250,rgb|=(p&0xffffff)!=0x10101*(p&255) || p>>24<255;
    ch+=p>>24>99 && MAX(CH(p,0),MAX(CH(p,1),CH(p,2)))-MIN(CH(p,0),MIN(CH(p,1),CH(p,2)))>24;
    if (how!=IT_AUTO && rgb) break;
  }
  if (how==IT_AUTO) how=ch>n/50?IT_COLOR:al?IT_ALPHA:IT_DARK;
  return b_build(grain,0,m->p,m->w,m->h,how,grain?rgb:how==IT_COLOR);
}
static Brush b_new(const char *name, float size, int tip) {
  Brush b = {.tool = T_PENCIL, .size = size, .minsize = .1f, .dens = 1, .hard = 1, .space = .1f, .tip = tip};
  return snprintf(b.name, sizeof b.name, "%s", name), b;
}
static void b_bound(Brush *b) {
  b->angle=c_num(b->angle);
  b->jhue=CL(b->jhue,0,2), b->size=CL(b->size,.5f,2000), b->space=CL(b->space,0,4), b->scatter=CL(b->scatter,0,8);
  b->gscale=b->gscale ? CL(b->gscale,.1f,4) : 0, b->angle-=floorf(b->angle);
  b->tool=MIN(b->tool,T_ERASER), b->mode=b->mode<B_N?b->mode:0, b->follow=MIN(b->follow,3), b->count=MIN(b->count,16);
  b->pixel=!!b->pixel, b->psize=!!b->psize, b->pdens=!!b->pdens, b->flip=!!b->flip;
  float *x[]={&b->minsize,&b->dens,&b->mindens,&b->hard,&b->blend,&b->dilute,&b->persist,&b->tex,&b->round,&b->jsize,&b->jangle,&b->jround,&b->jdens,&b->jsat,&b->jval,&b->taperi,&b->tapero,&b->tsize,&b->tdens};
  FR(i,LEN(x)) *x[i]=c_unit(*x[i]);
}
static void b_push(Buf *buf, Brush b) {
  if (buf->n>=65535*(int)sizeof b || !io_ok()) { buf->cap=-1,io_limit(); return; }
  b_bound(&b); b.name[sizeof b.name-1]=0; size_t n=strlen(b.name);
  memset(b.name+n,0,sizeof b.name-n),put(buf,&b,sizeof b);
}
static u32 b_pattern(const Tip *t,int i) { return t->c?t->c[i]:0xff000000u+0x10101u*(255-t->a[i]); }
static const char *b_surface(int id) {
  FR(i,L.n[LB_GRAIN])if(L.grain[i].id==id && *L.grain[i].name)return L.grain[i].name;
  return "Texture";
}
static int b_guess(const char *s) {
  static const struct { char hint[14]; u8 tip; } h[]={
    {"star",57},{"snowflake",72},{"bristle",12},{"splat",34},{"freckle",31},{"spray",20},{"spong",25},{"dry",26},{"hair",54},{"smoke",53},{"leaf",42},{"grass",46},{"flower",56},{"cloud",52},{"chalk",21},{"pencil",21},{"chisel",9},{"square",1},{"flat",14},{"acrylic",13},{"water",37},{"ink",40},{"charcoal",23},{"confetti",39},{"dots",69},{"oval",6}
  };
  FR(i,LEN(h)) if (u_match(s,h[i].hint)) return h[i].tip;
  return 0;
}
static Tip b_tip(Brush b, u8 **tmp) {
  *tmp=0; b_bound(&b); if (b.tip) return *tip_get(b.tip);
  int n=CL((int)(b.size+.5f),1,B_SIDE), h=MAX(1,(int)((b.round?b.round:1)*n+.5f)); u8 *a=*tmp=malloc((size_t)n*h);
  if (!a) return (Tip){0};
  FR(y,h) FR(x,n) {
    float v=1-hypotf((2*x+1.f)/n-1,(2*y+1.f)/h-1);
    a[y*n+x]=c_byte(b.pixel?v>=0:v/MAX(1.f/n,1-b.hard));
  }
  return (Tip){n,h,a};
}
