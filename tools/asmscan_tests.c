/* Compiler probes for tools/asmscan.py: a_, c_, d_, e_, f_ plain C, b_ intrinsics, x_ inline asm. Not game code. */
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <conio.h>
#include <i86.h>
#pragma intrinsic(inp, inpw, inpd, outp, outpw, outpd)

typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef __int64 s64; typedef unsigned __int64 u64;
typedef struct { unsigned a:1, b:2, c:5; unsigned d:12, e:12; } BITS;
typedef struct { u8 a:1, b:2, c:5; } BITS8;
typedef struct { int v[3]; } S12; typedef struct { int v[16]; } S64; typedef struct { char v[7]; } S7;
extern int gi, gj, ga[]; extern u32 gu; extern short gs; extern u16 gus, guw[]; extern char gc; extern signed char gsc;
extern u8 gb, gbb[]; extern s64 gl; extern u64 gul; extern float gf, gfa[]; extern double gd, gda[];
extern int ext(int); extern float extf(void); extern void use(int, int, int, int); extern void usef(float, float, float);

/* ---- A: plain C ---- */
int a_int(int a, int b, int c) { return (a + b) * c - a / b + a % c + (a & b) - (a | c) + (a ^ b) + ~a - -b; }
void a_int_mem(int *p, int v) { p[0] += v; p[1] -= v; p[2] &= v; p[3] |= v; p[4] ^= v; p[5]++; p[6]--; p[7] = -p[7]; p[8] = ~p[8]; p[9] *= v; p[10] /= v; p[11] += 5; p[12] &= 0x7fff0000; p[13] |= 8; p[14] ^= 9; p[15] -= 7; p[16] &= ~0xfff; p[17] |= 0x100; }
int a_loadop(int a, int *p) { a += p[0]; a -= p[1]; a &= p[2]; a |= p[3]; a ^= p[4]; a *= p[5]; a /= p[6]; return a; }
int a_imul(int a, int *p) { return a * 108 + p[1] * 108 + p[2] * 1000 + a * 1000 + p[3] * 7 + a * 37; }
u32 a_uns(u32 a, u32 b, u32 *p) { return a / b + a % b + a / p[0] + a / 10 + a % 10 + a / 16; }
int a_shift(int a, u32 b, int n) { return (a << n) + (a >> n) + (b >> n) + (a << 3) + (a >> 3) + (b >> 3) + (a >> 1) + (b >> 1); }
void a_shift_mem(int *p, u32 *q, int n) { p[0] <<= n; p[1] >>= n; q[2] >>= n; p[3] <<= 3; p[4] >>= 3; q[5] >>= 3; p[6] >>= 1; q[7] >>= 1; p[8] <<= 1; p[9] /= 2; p[10] /= 8; }
u32 a_rot(u32 a, int n) { return ((a << 5) | (a >> 27)) + ((a << n) | (a >> (32 - n))); }
short a_short(short a, short b, short *p) { p[0] += a; p[1] -= b; p[2] &= a; p[3] |= b; p[4] ^= a; p[5]++; p[6]--; p[7] += 3; p[8] |= 8; p[9] &= 0xff0f; p[10] <<= 2; p[11] >>= 2; return a * b + (a >> 3); }
u16 a_ushort(u16 a, u16 b, u16 *p) { p[0] = a & b; p[1] = a | b; p[2] = a & 0xff0f; p[3] = a & 7; p[4] = a >> 3; p[5] = a << 3; p[6] = p[6] / 3; p[7] = a ^ b; p[8] = a - p[9]; p[10] = a + p[11]; return a == b; }
int a_shortcmp(short a, short b, u16 c, u16 d, short *p) { if (a == b) return 1; if (c < d) return 2; if (p[0] == 5) return 3; if (p[1] & 0x400) return 4; if (a & 0x1234) return 5; if (a > 7) return 6; if (c == p[4]) return 8; return a == 0x1234; }
char a_char(char a, char b, char *p) { p[0] += a; p[1] -= b; p[2] &= a; p[3] |= b; p[4] ^= a; p[5]++; p[6]--; p[7] += 3; p[8] |= 8; p[9] &= 15; p[10] <<= 2; p[11] >>= 2; p[12] = a + b; p[13] = a - b; p[14] = a & b; p[15] = a | b; p[16] = a ^ b; p[17] = a * b; p[18] = a / b; p[19] = -a; p[20] = ~a; p[21] = a << b; p[22] = a >> b; p[23] = a - p[24]; p[25] = a ^ p[26]; p[27] = a | p[28]; p[29] = a & p[30]; p[31] = a + p[32]; return a + 1; }
char a_char2(char a, char b, char c, int n, char *p) { p[0] = (a + 5) ^ (b - 7); p[1] = (c | 0x10) & ~(b >> 3); p[2] = (a ^ 0x55) | (c << 4); p[3] ^= 0x40; p[4] = b + c; p[5] ^= (a ^ b); p[6] = ((a & 1) << n); p[7] |= (1 << n); p[8] &= ~(1 << n); if (a & b) p[9] = 1; if (p[10] & c) p[11] = 2; b++; c--; return b ^ c ^ a; }
int a_scharload(signed char *p, signed char a, char *q) { gs = p[0]; gi = a; return p[0] + p[1] + p[2] * a + (char)gi + (signed char)gi; }
int a_ucharload(u8 *p, u16 *q, short *r) { return p[0] + p[1] + q[0] + q[1] + r[0] + r[1] + gus + gs; }
int a_shortret(short (*f)(void)) { short s = f(); return s == 1 ? 1 : s; }
s64 a_i64(s64 a, s64 b, u64 c, int n) { return a + b - (a & b) + (a | b) + a * b + a / b + a % b + (a << n) + (a >> n) + (s64)(c >> n) + (a << 3) + (a >> 3) + (s64)(c / 10) - -a + ~b; }
int a_i64cmp(s64 a, s64 b, u64 c) { if (a < b) return 1; if (c > 5) return 2; if (a == b) return 3; if (!a) return 4; return a >= 0; }
void a_i64mem(s64 *p, s64 v, int i) { p[0] += v; p[1] -= v; p[2] = v; p[3]++; p[4]--; p[5] = i; p[6] += i; p[7] = (u32)i; p[8] += 5; p[9] = p[10]; }
int a_cmp(int a, int b, u32 c, u32 d) { return (a < b) + (a > b) * 2 + (a <= b) * 4 + (a >= b) * 8 + (a == b) * 16 + (a != b) * 32 + (c < d) * 64 + (c > d) * 128 + (c <= d) * 256 + (c >= d) * 512; }
void a_cmpset(int a, int b, u32 c, u32 d, char *p) { p[0] = a < b; p[1] = a > b; p[2] = a <= b; p[3] = a >= b; p[4] = a == b; p[5] = a != b; p[6] = c < d; p[7] = c > d; p[8] = c <= d; p[9] = c >= d; }
void a_bits(BITS *p, BITS8 *q, int v) { p->a = v; p->b = v; p->c = 3; p->d = v; p->e = p->d; q->a = v; q->b = v; q->c = v; q->a = 1; q->b = 0; gi = p->a + p->c + p->e + q->a + q->b + q->c; if (p->a) gi = 1; if (q->c == 4) gi = 2; }
void a_copy(S12 *a, S12 *b, S64 *c, S64 *d, S7 *e, S7 *f) { *a = *b; *c = *d; *e = *f; }
int a_switch_dense(int a) { switch (a) { case 0: return ext(3); case 1: return ext(5); case 2: return 9; case 3: return 11; case 4: return ext(13); case 5: return 2; case 6: return ext(0); } return 7; }
int a_switch_sparse(int a) { switch (a) { case 1: return 3; case 100: return 5; case 2000: return 9; case 30000: return 11; case 400: return 13; case 5: return 2; } return 7; }
int a_switch_scan(char a) { switch (a) { case 'a': return ext(1); case 'q': return ext(2); case '%': return ext(3); case 'z': return ext(4); case 'A': return ext(5); case '0': return ext(6); case '~': return ext(7); case '@': return ext(8); case '+': return ext(9); case '-': return ext(10); } return 7; }
int a_switch_scanw(int a) { switch (a) { case 101: return ext(1); case 2123: return ext(2); case 31234: return ext(3); case 4123: return ext(4); case 51234: return ext(5); case 65000: return ext(6); case 700: return ext(7); case 8000: return ext(8); case 9999: return ext(9); case 10000: return ext(10); case 120000: return ext(11); case 130000: return ext(12); } return 7; }
void a_zero(int *p) { int i; for (i = 0; i < 100; i++) p[i] = 0; }
void a_copyloop(int *p, int *q, char *r, char *s, int n) { while (n--) *p++ = *q++; while ((*r++ = *s++) != 0); }
int a_strlenloop(char *s) { int n = 0; while (*s++) n++; return n; }
int a_swap(int *a, int *b) { int t = *a; *a = *b; *b = t; t = gi; gi = gj; gj = t; return ext(gj) ? gi : -1; }
int a_swapargs(int a, int b) { use(b, a, b, a); return a - b; }
int a_bool(int a, int b) { return (a && b) || !a; }
int a_neg1(u32 a, u32 b) { return a < b ? -1 : 0; }
int a_abs(int a, int b) { if (a < 0) a = -a; return a > b ? a : b; }
u32 a_bswap(u32 a) { return (a >> 24) | ((a >> 8) & 0xff00) | ((a << 8) & 0xff0000) | (a << 24); }
float a_flt(float a, float b, float c) { return a * b + c / a - b / (a - c) + (-a) * (b - a) * a * a; }
double a_dbl(double a, double b, double *p) { p[0] += a; p[1] = a / p[2]; p[3] = p[4] / b; p[5] = b - p[6]; p[7] = a * p[8]; p[8] = p[9] - a; return a * b + a / b; }
void a_flt2(float *p, float a, float b, int i, short s, u32 u) { float t = a * b, v = a - b; p[0] = t * t + v * v; p[1] = t / v; p[2] = v / t; p[3] = t - v * t; p[4] = v + t; p[5] = t * v; p[6] = i; p[7] = s; p[8] = u; p[9] = t - i; p[10] = a * a * a * a; p[11] = t + t; p[12] = 1.0f - t; p[13] = t - 1.0f; p[14] = 0.0f; p[15] = 1.0f / v; p[16] = (t - v) / (t + v); p[17] = (t + v) - (v * v); p[18] = -v; p[19] = a * (double)i / s; }
int a_fltcmp(float a, float b, double c, float *p) { float t = a * b; if (a < b) return 1; if (a == 0) return 2; if (c > b) return 3; if (c >= 1.5) return 4; if (t < a - b) return 5; if (p[0] * b <= t) return 6; if (p[1] != a) return 7; return t > 3.0f; }
void a_fltint(float a, double b, float *p, int *q, s64 *r) { q[0] = (int)a; q[1] = (int)b; q[2] = (u32)a; gs = (short)a; gb = (u8)(a * 255.0f); r[0] = (s64)a; q[3] = (int)(p[0] * b); q[4] = (int)(p[1] * b); q[5] = (int)(p[2] * b); p[4] = (float)(int)a; gc = (char)b; gus = (u16)b; r[1] = (s64)b; r[2] = (u64)b; q[6] = (int)(float)q[7]; }
void a_fltint2(float a, float b, float c) { use((int)(a * gf), (int)(b * gf), (int)(c * gf), (int)(a * b)); }
void a_i64flt(s64 a, u64 b, float *p, double *q) { p[0] = a; q[0] = a; p[1] = (float)(s64)b; }
void a_fltarr(float *m, float *a, float *b) { int i; for (i = 0; i < 3; i++) m[i] = a[0] * b[i] + a[1] * b[i + 4] + a[2] * b[i + 8]; m[0] = extf() * a[2] + extf(); }
void a_round(float a, int *p) { p[0] = (int)(a + 0.5f); p[1] = (int)floor(a); p[2] = (int)ceil(a); p[3] = (int)fmod(a, 3.0); p[4] = (int)fabs(a); }
void a_dblcopy(double *p, double *q, float *r) { p[0] = q[0]; p[1] = q[1]; r[0] = r[1]; p[2] = r[2]; r[3] = (float)q[3]; }

/* ---- B: intrinsics ---- */
#pragma intrinsic(sin, cos, tan, sqrt, fabs, atan, atan2, exp, log, log10, pow, fmod, asin, acos, sinh, cosh, tanh)
double b_sin(double a) { return sin(a); }
double b_cos(double a) { return cos(a); }
double b_tan(double a) { return tan(a); }
double b_sqrt(double a) { return sqrt(a); }
double b_fabs(double a) { return fabs(a); }
double b_atan(double a) { return atan(a); }
double b_atan2(double a, double b) { return atan2(a, b); }
double b_exp(double a) { return exp(a); }
double b_log(double a) { return log(a); }
double b_log10(double a) { return log10(a); }
double b_pow(double a, double b) { return pow(a, b); }
double b_fmod(double a, double b) { return fmod(a, b); }
double b_asin(double a) { return asin(a); }
double b_acos(double a) { return acos(a); }
double b_sinh(double a) { return sinh(a); }
double b_cosh(double a) { return cosh(a); }
double b_tanh(double a) { return tanh(a); }
double b_sincos(double a) { return sin(a) * cos(a); }
u32 b_rotl(u32 a, int n) { return _rotl(a, n) + _rotl(a, 5) + _lrotl(a, 3); }
u32 b_rotr(u32 a, int n) { return _rotr(a, n) + _rotr(a, 5) + _lrotr(a, 3); }
int b_abs(int a) { return abs(a) + labs(a); }
int b_div(int a, int b) { div_t d = div(a, b); ldiv_t e = ldiv(b, a); return d.quot + d.rem + e.quot + e.rem; }
void b_enable(void) { _disable(); gi++; _enable(); }
int b_inp(int p) { return inp(p) + inpw(p) + inpd(p) + inp(0x60); }
void b_outp(int p, int v) { outp(p, v); outpw(p, v); outpd(p, v); outp(0x43, 3); }
void *b_memcpy(char *a, char *b, int n) { memcpy(a, b, n); memcpy(a, b, 12); memcpy(a, b, 100); return memcpy(a, b, 15); }
void *b_memset(char *a, int n) { memset(a, 0, n); memset(a, 1, 64); return a; }
int b_memcmp(char *a, char *b, int n) { return memcmp(a, b, n); }
void *b_memchr(char *a, int c, int n) { return memchr(a, c, n); }
int b_strlen(char *a) { return strlen(a); }
char *b_strcpy(char *a, char *b) { return strcpy(a, b); }
char *b_strcat(char *a, char *b) { return strcat(a, b); }
int b_strcmp(char *a, char *b) { return strcmp(a, b); }
int b_strcmp0(char *a, char *b) { if (strcmp(a, b) == 0) return 5; return 6; }
char *b_strchr(char *a, int c) { return strchr(a, c); }

/* ---- A: forms the first set missed ---- */
extern u32 gmask[], gshift; extern u8 gshb; extern char *gcp; struct Q { char a, b, c, d; short s[4]; int n, m; u16 hi, lo; float f; }; extern struct Q *gq, gqa[];
void c_andmem(u32 *p, int i, u32 m) { p[i >> 5] &= ~(1 << (i & 31)); gu &= m; gmask[i] &= gmask[i + 1]; }
u32 c_ormem(u32 a, int b, int c) { return gmask[a >> 31] | gmask[c >> 31] | gshift; }
void c_and16(u32 *p, int i) { p[0] = ((p[1] & 0xff) & 0xfffff0ff) | ((i & 15) << 8); i += 127; i &= 0xffffff80; p[2] = ext(i); }
int c_incm8(int n) { if (n) gq->a++; else gq->b--; gc++; gsc--; return gq->a == n; }
float c_fadd0(float a, float b) { float t = b; a *= a; gf = t + t; return a * 2.0f + (t + t) * gf; }
void c_fstst(float a, float b, float *p) { float k = a * 3.0f, l = b + 1.0f; p[0] = (a - b) * (k + l) + l; p[1] = k * l + b * l; p[2] = (k + l) * (a + l) - k; p[3] = (k * l) * (b * l) - l * a; }
float c_eps(void) { float e, x = extf(), o; do { o = x; x = x - 1.0f; } while (x > o * 0.5f); e = extf(); while (e - x > x) e -= x; return e; }
int c_idivm(int a, int *p, int b) { int i, t = 0; for (i = 0; i < a; i++) { t += (i / p[5]) * (b / p[5]) + i % p[6]; use(i, t, b, a); } return t / gq->n; }
void c_imulm(int n, int *p) { int i, j, k, l; for (i = 0; i < n; i++) for (j = 0; j < p[i]; j++) for (k = 0; k < p[j]; k++) for (l = 0; l < p[k]; l++) { gqa[i].n = ext(j); gqa[j].m = ext(k); ga[l * 104] = ext(l); ga[k * 104 + 1] = ext(i); use(i, j, k, l); } }
void c_ormem1(struct Q *p) { p->n |= -1; p->hi |= 0xffff; p->m |= 0x80000000; }
int c_or32(int a) { return (ext(a) & 0x7f39ffff) | 0x80000000; }
void c_testm16(struct Q *p, int n) { int i; if (p->hi & 0xffff) ext(1); if (p->lo & 0x0101) ext(2); for (i = 0; i < n; i++) if (!((short)i & 1)) ext(i); if (n & 0x80000000) ext(4); if ((n << 1) & 0x40000001) ext(5); }
int c_test32(int a) { int n = 0; if (a) while (!(a & 0x80000000)) { a += a; n++; } return n; }
void c_xor8(u8 *p, int n) { u8 m = (u8)(1 << n); p[0] = ~m; p[1] ^= 0x80; p[2] ^= 0x80; p[3] ^= 0x80; p[4] ^= 0x80; p[5] = m ^ 0x7f; p[6] = m ^ p[1]; p[7] = p[2] + 'P'; }
void c_sub8(u8 *p, int a, int b) { p[0] = (u8)(a - gb); p[1] = (u8)(a + 'P'); p[2] = (u8)(gi - gj); p[3] = (u8)(ext(1) + 80); p[4] = (u8)(gi + gj); }
int c_fset(float a, int b) { float t = a * gf; u8 f = t > 2.0f, g = t < 3.0f; ext(1); return f + g + (b > 5) + (gf > 100.0f) + (gf < 3.0f); }
void c_rgb(u8 *p, float f, int k) { int r = (int)(f * p[0]), g = (int)(f * p[1]), b = (int)(f * p[2]); p[0] += r; p[1] += g; p[2] += b; p[3] += k; }
int c_testr8(char *p, char *q) { char a = p[0], b = q[0], c = p[1]; while (a) { a = *++p; b = *++q; if (!b) return 1; if (!c) return 2; c = a ^ b; } return c; }
u32 c_div64(u64 a, u32 b) { return (u32)(a / b) + (u32)(a % b); }
s64 c_shl64(s64 a) { return (a << 1) + (a >> 1) + (a << 40); }
void c_xchg(int a, int b, int c, int d) { use(d, c, b, a); }
int c_swaploop(int a, int b) { int t; while (b) { t = a; a = b; b = t - b * (t / b); } return a; }

/* ---- A: the last forms, written after the original code that has them ---- */
extern u32 gneg[2], gpos[2]; extern double gk1; struct W { unsigned d:13, e:3, g:16; unsigned h:16, i:16; unsigned j:8, k:4, l:20; }; extern struct W *gw; extern float gx1, gx2;
u32 d_or(float x, float y) { float a = gx1 - y, b = gx2 - y; y = x; return gneg[*(int *)&a >> 31] | gpos[*(int *)&b >> 31]; }
void d_allones(struct W *p) { ext(1); p->h = 0xffff; p->i = 0xffff; p->d = 0x1fff; p->e = 7; }
int d_testfield(struct W *p, int n) { int i; struct W w = *p; if (!w.g) return 1; ext(2); if (w.k) return 2; w.k = n; *p = w; p->k = n; for (i = 0; i < n; i++) { short s = i; if (!(s & 1)) ext(i); } return w.k; }
void d_and16(struct W *p, int n, u16 *q) { u16 a = q[0]; short b = q[1]; u32 c = p->j | ((n & 15) << 8); struct W w; w = p[1]; w.j = c; w.k = n; p[2] = w; a = (a + 127) & 0xff80; q[2] = a; ext(a); b = (b + n) & ~15; ext(b); q[3] = b; b &= 0xf0ff; q[4] = b; }
int d_fsearch(float *t, float x) { int n = 0; x = x * gf; if (x < t[0]) return -1; do { t += 11; n++; } while (x > t[0]); return n; }
float d_fwrap(float x, float p) { float y; x = x * gf; if (x > p) { do { y = x; x -= p; } while (x > p); } while (x < 0.0f) x += p; return x; }
void d_fmix(float *p, float a, float b) { float s = a * a, c = s * b, k = 1.0f + c; float x = (s * k) + (c * k), y = (k * a) - (s * c), z = k * c + 2.0f * s; p[0] = x * z; p[1] = y * z + k; p[2] = (x + z) * (y + z); p[3] = z + y * 2.0 * s; p[4] = z; p[5] = k + k * gk1; }
void d_fpoly(float *p, float t) { float t2 = t * t, t3 = t2 * t; p[0] = 2 * t3 - 3 * t2 + 1; p[1] = t3 - 2 * t2 + t; p[2] = -2 * t3 + 3 * t2; p[3] = t3 - t2; p[4] = t2 + t3; }
void d_fdbl(struct Q *p, float f) { double d = p->f, e = f + d; p->f = (float)(d * gk1 + e); gf = (float)(e + d); gd = e * d + e; p[1].f = (float)-(e * gk1); }
void d_fadd0(float *p, int *q) { float a, b; *(int *)&a = q[0]; b = a + a; p[0] = *p * b; b = a + a; p[1] = p[1] * b; }
int d_imul(int n, int *p, int v) { int i, a = ext(1), b = ext(2), c = ext(3), d = ext(4), e = ext(5); for (i = 0; i < n; i++) { p[v * 104] = ext(a * 0x1a0); ga[b * 3] = ext(c * 12); gqa[d].n = ext(e * 100); gqa[c].m = a * 108 + e * 1000; use(a, b, c, d); use(e, v, n, i); } return v * 12; }
void d_sincos(double *p, double *q) { q[0] = sin(p[0]); q[1] = cos(p[0]); }

extern int gseed; extern int gtab[][3]; struct H { unsigned type:12, index:20; }; struct L { int *p; int x; int used; struct H h; }; extern struct L gl2[]; extern int gcount; struct E1 { int a[4]; int f; }; extern struct E1 *ge;
int e_rand(void) { gseed = gseed * 0x41c64e6d + 0x3039; return (gseed >> 16) & 0x7fff; }
int e_mulm(int n) { int r = gtab[gi][2] + gtab[gj][1]; return r + gseed * 100; }
struct H e_handle(int gen) { struct H h; gl2[gcount].x = gen; h.type = 2; h.index = gcount++; return h; }
u32 e_handle2(u32 x, int g) { struct { unsigned lo:4, gen:8, idx:20; } h; *(u32 *)&h = x; h.lo = 2; h.gen = g; h.idx = gcount++; return *(u32 *)&h; }
void e_ormin(void) { ge->f = 0; ge->f |= 0xffffffff; ext(1); ge->f = -1; ge->a[2] = 0; ge->a[2] = ~ge->a[2]; ge->a[1] |= ~0u; }
int e_align(u8 *p) { u32 n = *(u16 *)(p + 4); u32 e = n * 12 + (u32)p; e = ((e + 3) / 4) * 4; if (p[1] & 8) e = (e + n * 20 + 3) & ~3; return e; }
int e_align2(u32 p, int n) { u32 m = p & 0xffff; m = (m + n + 3) & 0xfffc; ga[m] = n; return m & 0xfff0; }
double e_fd(double a, double b, float *p) { double s = a * b, t = a + b, u; u = s + t; s *= u; t += u; p[0] = (float)u; p[1] = (float)(s * t); t *= s; return t * u + s; }
void e_fscale(float *p, float s, float *q) { float a = p[0] * s, b = p[1] * s, c = p[2] * s; float len = a * a + b * b + c * c; q[0] = a * len; q[1] = b * len; q[2] = c * len; q[3] = len; a *= len; b += len; c -= len; q[4] = a * b * c * len; }
float e_lerp(float a, float b, float t, float u) { float k = t * u, m = (1.0f - k) * (float)a; gf = k; m = m + k * b; k = k * m; m = m * k; return (m + k) * (m * a) + (k + a) * m; }

struct FULL { int f; unsigned i:32; }; extern struct FULL *gfull;
void f_allones(void) { gfull->i = 0xffffffff; }
double f_fmuld(float *p, double a, float b, float c) { double t0, t1, t3; t0 = a + c; t1 = c * 0.5; t1 = (a + 2.0f) - b; t3 = (a + c) + t0; p[3] = a; t3 = (t3 * t1) - t3; return t3 * c; }
float f_faddd(float *p, float a, float b, float c) { float t1, t2, t4; b = c - 2.0f; t1 = (b * a) + a; t2 = (c * a) * t1; a = t1 + c; p[3] = a; t4 = b - 0.5; return t4 * t1; }

/* ---- X: inline asm on purpose: every x_* function must be flagged (positive controls) ---- */
void x_store_(double value, int *result);
#pragma aux x_store_ = "fistp dword ptr [edi]" parm [8087] [edi] modify exact [8087];
void x_fistp(float a, float b, int *p) { x_store_(a * 3.0f, p); }
void x_fistp_mixed(float a, float b, int *p) { int i = (int)(a * b), j; x_store_(b - a, &j); p[0] = i; p[1] = (int)(a + b); p[2] = j; }
double x_rint_(double value);
#pragma aux x_rint_ = "frndint" parm [8087] value [8087] modify exact [8087];
double x_frndint(double a) { return x_rint_(a); }
void x_setcw_(unsigned short *cw);
#pragma aux x_setcw_ = "fldcw word ptr [eax]" parm [eax] modify exact [];
void x_fldcw(unsigned short cw) { x_setcw_(&cw); }
unsigned x_tsc_(void);
#pragma aux x_tsc_ = 0x0f 0x31 value [eax] modify [edx];
unsigned x_rdtsc(void) { return x_tsc_(); }
unsigned x_swap_(unsigned v);
#pragma aux x_swap_ = "bswap eax" parm [eax] value [eax] modify exact [eax];
unsigned x_bswap(unsigned v) { return x_swap_(v); }
void x_fill_(void *p, int value, int n);
#pragma aux x_fill_ = "rep stosd" parm [edi] [eax] [ecx] modify exact [edi ecx];
void x_stosd(int *p, int n) { x_fill_(p, 0, n); }
void x_sc_(double a, double *s, double *c);
#pragma aux x_sc_ = "fsincos" "fstp qword ptr [edx]" "fstp qword ptr [eax]" parm [8087] [eax] [edx] modify exact [8087];
void x_fsincos(double a, double *p) { x_sc_(a, p, p + 1); }
int x_locals(int a) { int r; _asm { mov eax, a }; _asm { add eax, 3 }; _asm { mov r, eax }; return r; }
int x_add_(int a, int b);
#pragma aux x_add_ = "add eax, edx" parm [eax] [edx] value [eax] modify [ecx];
int x_modify(int a, int b) { return x_add_(a, b); }
