// Integer matrix products for the encoder on x86-64, with AVX2 (vpmaddubsw) or AVX-VNNI (vpdpbusd): the arithmetic
// of TinyASR's x86 kernels (vendor/tinyasr src/kernels.rs: `ActX`, `act_avx`, `int256`). Activations become int8
// codes per row and group of g inputs (scale = max / 127, codes rounded half away from zero); each output sums
// code times code exactly in int32 per group, then f = f + d * (sa * sw) group by group, and the bias last. Every
// level gives the bits of level 0, the plain C loops (the tests compare them). Blood cannot emit either instruction
// on CPUs without AVX-512 yet (anomalyco/blood#3819, #3545); when it can, this belongs in std.simd.
//
// Weights are "panels" (tb_i8_pack): 8 outputs side by side, for each 4 inputs 32 bytes, output j at 4j..4j+3, so
// one ymm holds 4 inputs of 8 outputs; a last partial panel is padded with code 0. Their scales: per panel and
// group, the 8 outputs' scales. Slices come from Blood as (pointer, element count); every size is checked.
#pragma STDC FP_CONTRACT OFF
#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS // getenv
#endif
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#if defined(__x86_64__) || defined(_M_X64)
#define TB_X86 1
#include <immintrin.h>
#else
#define TB_X86 0
#endif

enum { TB_R = 4 }; // rows per kernel call

#if TB_X86
static void tb_cpuid(uint32_t leaf, uint32_t sub, uint32_t r[4]) {
    __asm__ __volatile__("cpuid" : "=a"(r[0]), "=b"(r[1]), "=c"(r[2]), "=d"(r[3]) : "a"(leaf), "c"(sub));
}

// 1: AVX2 that the OS saves (ymm state in XCR0), 2: and AVX-VNNI, else 0.
static int32_t tb_cpu_detect(void) {
    uint32_t r[4];
    tb_cpuid(0, 0, r);
    if (r[0] < 7) return 0;
    tb_cpuid(1, 0, r);
    if (!((r[2] >> 27) & 1) || !((r[2] >> 28) & 1)) return 0; // OSXSAVE, AVX
    uint32_t lo, hi;
    __asm__ __volatile__("xgetbv" : "=a"(lo), "=d"(hi) : "c"(0));
    if ((lo & 6) != 6) return 0; // xmm and ymm state
    tb_cpuid(7, 0, r);
    if (!((r[1] >> 5) & 1)) return 0; // AVX2
    tb_cpuid(7, 1, r);
    return ((r[0] >> 4) & 1) ? 2 : 1; // AVX-VNNI
}
#else
static int32_t tb_cpu_detect(void) { return 0; }
#endif

// tb_cpu_detect once; any thread may be first (all store the same value).
static int32_t tb_cpu_level(void) {
    static int32_t lvl = -1;
    int32_t l = __atomic_load_n(&lvl, __ATOMIC_RELAXED);
    if (l < 0) {
        l = tb_cpu_detect();
        __atomic_store_n(&lvl, l, __ATOMIC_RELAXED);
    }
    return l;
}

// The kernel level to use: 0 (none: keep the f32 path), 1 (AVX2) or 2 (AVX-VNNI). MOCHI_INT8=0 turns the integer
// path off; MOCHI_INT8=avx2 keeps it off AVX-VNNI (to compare the two).
int32_t tb_i8_level(void) {
    const char *e = getenv("MOCHI_INT8");
    if (e && strcmp(e, "0") == 0) return 0;
    int32_t l = tb_cpu_level();
    if (l == 2 && e && strcmp(e, "avx2") == 0) l = 1;
    return l;
}

// Whether rows x k with groups of g fit the kernels, and the products fit in 64 bits.
static int tb_dims(uint64_t rows, uint64_t k, uint64_t g) {
    return g > 0 && g % 32 == 0 && k > 0 && k % g == 0 && k <= (1u << 30) && rows <= (1u << 30);
}

// ------------------------------------------------------------------------------------------- weights

// q (n rows of k codes, row-major) and qs (n rows of k / g scales) into panels p (ceil(n / 8) * 8 * k codes) and ps
// (ceil(n / 8) * (k / g) * 8 scales). Returns 1 if every code is in -8..7 (an INT4 pack: the faster kernels), 0 if
// not, -1 for bad sizes.
int32_t tb_i8_pack(const int8_t *q, size_t qn, const float *qs, size_t qsn, uint64_t n, uint64_t k, uint64_t g,
                   int8_t *p, size_t pn, float *ps, size_t psn) {
    if (n == 0 || n > (1u << 30) || !tb_dims(0, k, g)) return -1;
    uint64_t ng = k / g, np = (n + 7) / 8, kq = k / 4;
    if (qn != n * k || qsn != n * ng || pn != np * 8 * k || psn != np * ng * 8) return -1;
    memset(p, 0, pn);
    memset(ps, 0, psn * sizeof(float));
    int i4 = 1;
    for (uint64_t o = 0; o < n; o++) {
        uint64_t jp = o / 8, j = o % 8;
        const int8_t *src = q + o * k;
        for (uint64_t t = 0; t < kq; t++) {
            int8_t *dst = p + (jp * kq + t) * 32 + j * 4;
            for (int i = 0; i < 4; i++) {
                int8_t c = src[t * 4 + i];
                if (c < -8 || c > 7) i4 = 0;
                dst[i] = c;
            }
        }
        for (uint64_t c = 0; c < ng; c++) ps[(jp * ng + c) * 8 + j] = qs[o * ng + c];
    }
    return i4;
}

// ------------------------------------------------------------------------------------------- activations

// cvttps2dq on one float: truncated toward zero, 0x80000000 for NaN and out of range.
static int32_t tb_cvtt(float y) {
    if (!(y > -2147483648.0f && y < 2147483648.0f)) return INT32_MIN;
    return (int32_t)y;
}

// One group of g values into codes, its scale and the (wrapping) sum of the codes, as TinyASR's `act_avx`.
static void tb_quant_group(const float *x, uint64_t g, int8_t *q, float *s, int32_t *sum) {
    float mx = 0.0f;
    for (uint64_t i = 0; i < g; i++) {
        float a = fabsf(x[i]);
        mx = a > mx ? a : mx; // vmaxps(|v|, mx): a NaN is skipped
    }
    float inv = mx > 0.0f ? 127.0f / mx : 0.0f;
    uint32_t sm = 0;
    for (uint64_t i = 0; i < g; i++) {
        float r = x[i] * inv;
        int32_t c = tb_cvtt(r + copysignf(0.5f, r));
        sm += (uint32_t)c;
        q[i] = (int8_t)(c > 127 ? 127 : c < -128 ? -128 : c); // the saturating packs
    }
    *s = mx / 127.0f;
    *sum = (int32_t)sm;
}

#if TB_X86
__attribute__((target("avx2,fma"))) static void tb_quant_avx2(const float *x, uint64_t rows, uint64_t k, uint64_t g,
                                                               int8_t *q, float *s, int32_t *sum) {
    const __m256 half = _mm256_set1_ps(0.5f), sign = _mm256_set1_ps(-0.0f);
    uint64_t n = rows * (k / g);
    for (uint64_t i = 0; i < n; i++) {
        const float *v = x + i * g;
        __m256 m0 = _mm256_setzero_ps(), m1 = _mm256_setzero_ps();
        for (uint64_t j = 0; j < g; j += 16) {
            m0 = _mm256_max_ps(_mm256_andnot_ps(sign, _mm256_loadu_ps(v + j)), m0);
            m1 = _mm256_max_ps(_mm256_andnot_ps(sign, _mm256_loadu_ps(v + j + 8)), m1);
        }
        __m256 m8 = _mm256_max_ps(m0, m1);
        __m128 m4 = _mm_max_ps(_mm256_castps256_ps128(m8), _mm256_extractf128_ps(m8, 1));
        __m128 m2 = _mm_max_ps(m4, _mm_movehl_ps(m4, m4));
        float mx = _mm_cvtss_f32(_mm_max_ss(m2, _mm_shuffle_ps(m2, m2, 1)));
        float inv = mx > 0.0f ? 127.0f / mx : 0.0f;
        __m256 vi = _mm256_set1_ps(inv);
        __m128i s4 = _mm_setzero_si128();
        for (uint64_t j = 0; j < g; j += 16) {
            __m256 r0 = _mm256_mul_ps(_mm256_loadu_ps(v + j), vi), r1 = _mm256_mul_ps(_mm256_loadu_ps(v + j + 8), vi);
            __m256i c0 = _mm256_cvttps_epi32(_mm256_add_ps(r0, _mm256_or_ps(half, _mm256_and_ps(r0, sign))));
            __m256i c1 = _mm256_cvttps_epi32(_mm256_add_ps(r1, _mm256_or_ps(half, _mm256_and_ps(r1, sign))));
            __m128i t0 = _mm256_castsi256_si128(c0), t1 = _mm256_extractf128_si256(c0, 1);
            __m128i t2 = _mm256_castsi256_si128(c1), t3 = _mm256_extractf128_si256(c1, 1);
            s4 = _mm_add_epi32(s4, _mm_add_epi32(_mm_add_epi32(t0, t1), _mm_add_epi32(t2, t3)));
            _mm_storeu_si128((__m128i *)(q + i * g + j), _mm_packs_epi16(_mm_packs_epi32(t0, t1), _mm_packs_epi32(t2, t3)));
        }
        s[i] = mx / 127.0f;
        __m128i s2 = _mm_add_epi32(s4, _mm_unpackhi_epi64(s4, s4));
        sum[i] = _mm_cvtsi128_si32(_mm_add_epi32(s2, _mm_shuffle_epi32(s2, 1)));
    }
}
#endif

// x (rows x k) into codes q (rows x k), scales s and code sums (rows x k / g each). level 0: plain C, else AVX2; the
// same values. Returns 0, or -1 for bad sizes or a level the CPU lacks.
int32_t tb_i8_quant(int32_t level, const float *x, size_t xn, uint64_t rows, uint64_t k, uint64_t g, int8_t *q,
                    size_t qn, float *s, size_t sn, int32_t *sum, size_t sumn) {
    if (!tb_dims(rows, k, g) || level < 0 || level > tb_cpu_level()) return -1;
    uint64_t ng = k / g;
    if (xn != rows * k || qn != rows * k || sn != rows * ng || sumn != rows * ng) return -1;
#if TB_X86
    if (level > 0) {
        tb_quant_avx2(x, rows, k, g, q, s, sum);
        return 0;
    }
#endif
    for (uint64_t i = 0; i < rows * ng; i++) tb_quant_group(x + i * g, g, q + i * g, s + i, sum + i);
    return 0;
}

// ------------------------------------------------------------------------------------------- products

// R rows (codes a, k apart; scales sa and sums as, ng apart) times one panel (codes w, scales ws) into f[R][8],
// plain C: exact int32 sums per group, then the float steps.
static void tb_rows_c(int R, const int8_t *a, uint64_t k, const float *sa, uint64_t ng, uint64_t g, const int8_t *w,
                      const float *ws, float f[TB_R][8]) {
    for (int r = 0; r < R; r++)
        for (int j = 0; j < 8; j++) {
            float acc = 0.0f;
            for (uint64_t c = 0; c < ng; c++) {
                int32_t d = 0;
                for (uint64_t i = c * g; i < (c + 1) * g; i++) d += (int32_t)a[r * k + i] * (int32_t)w[(i / 4) * 32 + j * 4 + i % 4];
                float t = sa[r * ng + c] * ws[c * 8 + j];
                acc = acc + (float)d * t;
            }
            f[r][j] = acc;
        }
}

#if TB_X86
#define TB_AVX2 __attribute__((target("avx2,fma"), always_inline)) static inline
#define TB_VNNI __attribute__((target("avx2,fma,avxvnni"), always_inline)) static inline

TB_AVX2 __m256i tb_bcast4(const int8_t *p) {
    int32_t v;
    memcpy(&v, p, 4);
    return _mm256_set1_epi32(v);
}

// AVX2. i4 (codes -8..7): w + 8 against the codes, int16 sums over 8 quads (8 x 2 x 15 x 127 < 2^15), less
// 8 x the code sum. Else |w| against the codes with w's sign (pairs <= 2 x 128 x 127 < 2^15), no offset.
TB_AVX2 void tb_rows_avx2(const int R, const int i4, const uint64_t g, const int8_t *a, uint64_t k,
                          const float *sa, const int32_t *as, uint64_t ng, const int8_t *w, const float *ws, __m256 *f) {
    const __m256i ones = _mm256_set1_epi16(1), eight = _mm256_set1_epi8(8);
    const uint64_t nq = g / 4;
    for (int r = 0; r < R; r++) f[r] = _mm256_setzero_ps();
    for (uint64_t c = 0; c < ng; c++) {
        __m256i acc[TB_R];
        for (int r = 0; r < R; r++) acc[r] = _mm256_setzero_si256();
        if (i4) {
            for (uint64_t t0 = c * nq; t0 < (c + 1) * nq; t0 += 8) {
                __m256i s16[TB_R];
                for (int r = 0; r < R; r++) s16[r] = _mm256_setzero_si256();
                for (uint64_t t = t0; t < t0 + 8; t++) {
                    __m256i u = _mm256_add_epi8(_mm256_loadu_si256((const __m256i *)(w + t * 32)), eight);
                    for (int r = 0; r < R; r++) s16[r] = _mm256_add_epi16(s16[r], _mm256_maddubs_epi16(u, tb_bcast4(a + r * k + t * 4)));
                }
                for (int r = 0; r < R; r++) acc[r] = _mm256_add_epi32(acc[r], _mm256_madd_epi16(s16[r], ones));
            }
            for (int r = 0; r < R; r++) acc[r] = _mm256_sub_epi32(acc[r], _mm256_set1_epi32(8 * as[r * ng + c]));
        } else {
            for (uint64_t t = c * nq; t < (c + 1) * nq; t++) {
                __m256i v = _mm256_loadu_si256((const __m256i *)(w + t * 32)), va = _mm256_abs_epi8(v);
                for (int r = 0; r < R; r++) {
                    __m256i x = _mm256_sign_epi8(tb_bcast4(a + r * k + t * 4), v);
                    acc[r] = _mm256_add_epi32(acc[r], _mm256_madd_epi16(_mm256_maddubs_epi16(va, x), ones));
                }
            }
        }
        __m256 sw = _mm256_loadu_ps(ws + c * 8);
        for (int r = 0; r < R; r++)
            f[r] = _mm256_add_ps(f[r], _mm256_mul_ps(_mm256_cvtepi32_ps(acc[r]), _mm256_mul_ps(_mm256_set1_ps(sa[r * ng + c]), sw)));
    }
}

// AVX-VNNI: w + 8 (i4) or w + 128 (w xor 0x80) against the codes, less that offset x the code sum.
TB_VNNI void tb_rows_vnni(const int R, const int i4, const uint64_t g, const int8_t *a, uint64_t k,
                          const float *sa, const int32_t *as, uint64_t ng, const int8_t *w, const float *ws, __m256 *f) {
    const __m256i off = i4 ? _mm256_set1_epi8(8) : _mm256_set1_epi8((char)0x80);
    const int32_t offv = i4 ? 8 : 128;
    const uint64_t nq = g / 4;
    for (int r = 0; r < R; r++) f[r] = _mm256_setzero_ps();
    for (uint64_t c = 0; c < ng; c++) {
        __m256i acc[TB_R];
        for (int r = 0; r < R; r++) acc[r] = _mm256_setzero_si256();
        for (uint64_t t = c * nq; t < (c + 1) * nq; t++) {
            __m256i v = _mm256_loadu_si256((const __m256i *)(w + t * 32));
            __m256i u = i4 ? _mm256_add_epi8(v, off) : _mm256_xor_si256(v, off);
            for (int r = 0; r < R; r++) acc[r] = _mm256_dpbusd_avx_epi32(acc[r], u, tb_bcast4(a + r * k + t * 4));
        }
        __m256 sw = _mm256_loadu_ps(ws + c * 8);
        for (int r = 0; r < R; r++) {
            __m256i d = _mm256_sub_epi32(acc[r], _mm256_set1_epi32(offv * as[r * ng + c]));
            f[r] = _mm256_add_ps(f[r], _mm256_mul_ps(_mm256_cvtepi32_ps(d), _mm256_mul_ps(_mm256_set1_ps(sa[r * ng + c]), sw)));
        }
    }
}

// R, i4 and the usual group of 64 as constants, so the accumulators stay in registers and the quads unroll.
#define TB_CASES(FN, i4, rows, g, ...)                                                                             \
    switch ((g == 64) * 16 + (i4) * 8 + (rows)) {                                                                 \
    case 4: FN(4, 0, g, __VA_ARGS__); break;                                                                       \
    case 3: FN(3, 0, g, __VA_ARGS__); break;                                                                       \
    case 2: FN(2, 0, g, __VA_ARGS__); break;                                                                       \
    case 1: FN(1, 0, g, __VA_ARGS__); break;                                                                       \
    case 12: FN(4, 1, g, __VA_ARGS__); break;                                                                      \
    case 11: FN(3, 1, g, __VA_ARGS__); break;                                                                      \
    case 10: FN(2, 1, g, __VA_ARGS__); break;                                                                      \
    case 9: FN(1, 1, g, __VA_ARGS__); break;                                                                       \
    case 20: FN(4, 0, 64, __VA_ARGS__); break;                                                                     \
    case 19: FN(3, 0, 64, __VA_ARGS__); break;                                                                     \
    case 18: FN(2, 0, 64, __VA_ARGS__); break;                                                                     \
    case 17: FN(1, 0, 64, __VA_ARGS__); break;                                                                     \
    case 28: FN(4, 1, 64, __VA_ARGS__); break;                                                                     \
    case 27: FN(3, 1, 64, __VA_ARGS__); break;                                                                     \
    case 26: FN(2, 1, 64, __VA_ARGS__); break;                                                                     \
    case 25: FN(1, 1, 64, __VA_ARGS__); break;                                                                     \
    }

// f + bias into `rows` rows of o (stride apart): whole panels straight from the registers, else the first cols.
#define TB_STORE()                                                                                                 \
    do {                                                                                                          \
        __m256 b = _mm256_loadu_ps(b8);                                                                           \
        for (int r = 0; r < rows; r++) {                                                                          \
            __m256 y = _mm256_add_ps(v[r], b);                                                                    \
            if (cols == 8) {                                                                                      \
                _mm256_storeu_ps(o + r * stride, y);                                                              \
            } else {                                                                                              \
                float t[8];                                                                                       \
                _mm256_storeu_ps(t, y);                                                                           \
                for (int j = 0; j < cols; j++) o[r * stride + j] = t[j];                                          \
            }                                                                                                     \
        }                                                                                                         \
    } while (0)

__attribute__((target("avx2,fma"))) static void tb_block_avx2(int i4, int rows, const int8_t *a, uint64_t k,
                                                               const float *sa, const int32_t *as, uint64_t ng,
                                                               uint64_t g, const int8_t *w, const float *ws,
                                                               const float *b8, float *o, uint64_t stride, int cols) {
    __m256 v[TB_R];
    TB_CASES(tb_rows_avx2, i4, rows, g, a, k, sa, as, ng, w, ws, v)
    TB_STORE();
}

__attribute__((target("avx2,fma,avxvnni"))) static void tb_block_vnni(int i4, int rows, const int8_t *a, uint64_t k,
                                                                       const float *sa, const int32_t *as, uint64_t ng,
                                                                       uint64_t g, const int8_t *w, const float *ws,
                                                                       const float *b8, float *o, uint64_t stride, int cols) {
    __m256 v[TB_R];
    TB_CASES(tb_rows_vnni, i4, rows, g, a, k, sa, as, ng, w, ws, v)
    TB_STORE();
}
#endif

// Rows r0..r1 of the codes (q, s, sum from tb_i8_quant: rows x k, k / g per row) times panels jp0..jp1 of the
// weights (w, ws from tb_i8_pack for n outputs), + bias (n values, or none), into out: row r, output o at
// (r - r0) * width + o - 8 jp0, width = min(8 jp1, n) - 8 jp0. level 0: plain C; 1: AVX2; 2: AVX-VNNI; i4:
// tb_i8_pack's answer (codes in -8..7). Returns 0, or -1 for bad sizes or a level the CPU lacks.
int32_t tb_i8_gemm(int32_t level, int32_t i4, const int8_t *q, size_t qn, const float *s, size_t sn,
                   const int32_t *sum, size_t sumn, uint64_t r0, uint64_t r1, uint64_t k, uint64_t g, const int8_t *w,
                   size_t wn, const float *ws, size_t wsn, const float *bias, size_t bn, uint64_t jp0, uint64_t jp1,
                   uint64_t n, float *out, size_t outn) {
    if (!tb_dims(r1, k, g) || r0 > r1 || n == 0 || n > (1u << 30) || level < 0 || level > tb_cpu_level()) return -1;
    if (i4 != 0 && i4 != 1) return -1;
    (void)sum; // only the x86 kernels read the sums
    uint64_t ng = k / g, np = (n + 7) / 8;
    if (qn < r1 * k || sn < r1 * ng || sumn < r1 * ng || wn != np * 8 * k || wsn != np * ng * 8) return -1;
    if ((bn != 0 && bn != n) || jp0 > jp1 || jp1 > np) return -1;
    uint64_t o1 = jp1 * 8 < n ? jp1 * 8 : n, width = o1 > jp0 * 8 ? o1 - jp0 * 8 : 0;
    if (outn != (r1 - r0) * width) return -1;
    for (uint64_t jp = jp0; jp < jp1; jp++) {
        uint64_t o0 = jp * 8;
        int cols = n - o0 < 8 ? (int)(n - o0) : 8;
        float b8[8] = {0};
        for (int j = 0; j < cols && bn; j++) b8[j] = bias[o0 + j];
        const int8_t *wp = w + jp * 8 * k;
        const float *wsp = ws + jp * ng * 8;
        for (uint64_t r = r0; r < r1; r += TB_R) {
            int rows = r1 - r < TB_R ? (int)(r1 - r) : TB_R;
            const int8_t *a = q + r * k;
            const float *sa = s + r * ng;
            float *o = out + (r - r0) * width + (o0 - jp0 * 8);
#if TB_X86
            const int32_t *as = sum + r * ng;
            if (level == 2) {
                tb_block_vnni(i4, rows, a, k, sa, as, ng, g, wp, wsp, b8, o, width, cols);
                continue;
            }
            if (level == 1) {
                tb_block_avx2(i4, rows, a, k, sa, as, ng, g, wp, wsp, b8, o, width, cols);
                continue;
            }
#endif
            float f[TB_R][8];
            tb_rows_c(rows, a, k, sa, ng, g, wp, wsp, f);
            for (int i = 0; i < rows; i++)
                for (int j = 0; j < cols; j++) o[i * width + j] = f[i][j] + b8[j];
        }
    }
    return 0;
}
