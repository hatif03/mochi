// Checks engine/int8_x86.c on its own, and times it: every kernel level this CPU has gives level 0's bits (the
// engine's tiles cut as the engine cuts them), the product stays close to the f32 one, groups with NaN or infinity
// quantize the same at every level, and bad sizes are refused. Then the 64 x 512 x 512 product of L130, best of 5 x 20,
// int4 and int8 codes. Build and run with Clang on x86-64 (Windows or Linux):
//   clang -O2 tools/int8_check.c engine/int8_x86.c -o int8_check && ./int8_check [CPU]
// (with CPU, the thread is pinned to that logical processor, as hybrid CPUs differ by core). MOCHI_INT8=0 or avx2
// lowers the level, as in the engine. Exit code 0 when every check passes.
#ifndef _WIN32
#define _GNU_SOURCE
#include <sched.h>
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif
int32_t tb_i8_level(void);
int32_t tb_i8_pack(const int8_t *q, size_t qn, const float *qs, size_t qsn, uint64_t n, uint64_t k, uint64_t g, int8_t *p, size_t pn, float *ps, size_t psn);
int32_t tb_i8_quant(int32_t level, const float *x, size_t xn, uint64_t rows, uint64_t k, uint64_t g, int8_t *q, size_t qn, float *s, size_t sn, int32_t *sum, size_t sumn);
int32_t tb_i8_gemm(int32_t level, int32_t i4, const int8_t *q, size_t qn, const float *s, size_t sn, const int32_t *sum, size_t sumn, uint64_t r0, uint64_t r1, uint64_t k, uint64_t g, const int8_t *w, size_t wn, const float *ws, size_t wsn, const float *bias, size_t bn, uint64_t jp0, uint64_t jp1, uint64_t n, float *out, size_t outn);

static uint32_t seed = 7;
static uint32_t rnd(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
static float frnd(void) { return (float)(rnd() & 0xFFFF) / 32768.0f - 1.0f; }
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); fails++; } } while (0)

static double now_us(void) { struct timespec t; timespec_get(&t, TIME_UTC); return t.tv_sec * 1e6 + t.tv_nsec / 1e3; }

static void one(uint64_t rows, uint64_t k, uint64_t n, int i4, int with_bias, int timing) {
    const uint64_t g = 64, ng = k / g, np = (n + 7) / 8;
    float *x = malloc(rows * k * 4), *qs = malloc(n * ng * 4), *bias = malloc(n * 4);
    int8_t *q = malloc(n * k);
    for (uint64_t i = 0; i < rows * k; i++) x[i] = 3.0f * frnd();
    if (rows * k > 200) { x[5] = -0.0f; x[70] = 0.0f; for (uint64_t i = 128; i < 192; i++) x[i] = 0.0f; } // a zero group
    for (uint64_t i = 0; i < n * k; i++) q[i] = i4 ? (int8_t)((int)(rnd() % 16) - 8) : (int8_t)((int)(rnd() % 256) - 128);
    for (uint64_t i = 0; i < n * ng; i++) qs[i] = 0.001f + 0.02f * fabsf(frnd());
    for (uint64_t i = 0; i < n; i++) bias[i] = 0.1f * frnd();
    int8_t *p = malloc(np * 8 * k); float *ps = malloc(np * ng * 8 * 4);
    int32_t sm = tb_i8_pack(q, n * k, qs, n * ng, n, k, g, p, np * 8 * k, ps, np * ng * 8);
    CHECK(sm == i4, "pack i4 %d want %d", sm, i4);
    int8_t *a[3]; float *sa[3]; int32_t *su[3];
    for (int l = 0; l < 2; l++) {
        a[l] = malloc(rows * k); sa[l] = malloc(rows * ng * 4); su[l] = malloc(rows * ng * 4);
        CHECK(tb_i8_quant(l, x, rows * k, rows, k, g, a[l], rows * k, sa[l], rows * ng, su[l], rows * ng) == 0, "quant %d", l);
    }
    CHECK(!memcmp(a[0], a[1], rows * k) && !memcmp(sa[0], sa[1], rows * ng * 4) && !memcmp(su[0], su[1], rows * ng * 4), "quant levels differ (rows %llu k %llu)", (unsigned long long)rows, (unsigned long long)k);
    int top = tb_i8_level();
    float *out[3];
    for (int l = 0; l <= top; l++) {
        out[l] = malloc(rows * n * 4);
        // two column ranges and two row ranges, as the engine's tiles cut it
        uint64_t jm = np / 2, rm = rows / 2;
        for (int half = 0; half < 2; half++) {
            uint64_t j0 = half ? jm : 0, j1 = half ? np : jm;
            uint64_t o0 = j0 * 8, o1 = j1 * 8 < n ? j1 * 8 : n, w = o1 > o0 ? o1 - o0 : 0;
            for (int rh = 0; rh < 2; rh++) {
                uint64_t r0 = rh ? rm : 0, r1 = rh ? rows : rm;
                float *t = malloc((r1 - r0) * w * 4 + 4);
                int32_t rc = tb_i8_gemm(l, sm, a[0], rows * k, sa[0], rows * ng, su[0], rows * ng, r0, r1, k, g, p, np * 8 * k, ps, np * ng * 8, with_bias ? bias : NULL, with_bias ? n : 0, j0, j1, n, t, (r1 - r0) * w);
                CHECK(rc == 0, "gemm level %d rc %d", l, rc);
                for (uint64_t r = r0; r < r1; r++) for (uint64_t o = o0; o < o1; o++) out[l][r * n + o] = t[(r - r0) * w + o - o0];
                free(t);
            }
        }
        if (l > 0) CHECK(!memcmp(out[l], out[0], rows * n * 4), "gemm level %d differs from level 0 (rows %llu k %llu n %llu i4 %d)", l, (unsigned long long)rows, (unsigned long long)k, (unsigned long long)n, i4);
    }
    double md = 0, mx = 0; // against f32 activations times the dequantized weights, in double
    for (uint64_t r = 0; r < rows; r++) for (uint64_t o = 0; o < n; o++) {
        double e = with_bias ? bias[o] : 0;
        for (uint64_t i = 0; i < k; i++) e += (double)x[r * k + i] * q[o * k + i] * qs[o * ng + i / g];
        md = fmax(md, fabs(e - out[0][r * n + o])); mx = fmax(mx, fabs(e));
    }
    CHECK(md < 0.02 * mx, "error %g of max %g", md, mx);
    printf("rows %3llu k %4llu n %4llu i4 %d bias %d: levels 0..%d same bits, largest error %.3g of %.3g\n", (unsigned long long)rows, (unsigned long long)k, (unsigned long long)n, i4, with_bias, top, md, mx);
    if (timing) {
        for (int l = 1; l <= top; l++) {
            double best = 1e30;
            for (int rep = 0; rep < 5; rep++) {
                double t0 = now_us();
                for (int it = 0; it < 20; it++) tb_i8_gemm(l, sm, a[0], rows * k, sa[0], rows * ng, su[0], rows * ng, 0, rows, k, g, p, np * 8 * k, ps, np * ng * 8, bias, n, 0, np, n, out[l], rows * n);
                double t = (now_us() - t0) / 20; if (t < best) best = t;
            }
            double tq = 1e30;
            for (int rep = 0; rep < 5; rep++) { double t0 = now_us(); for (int it = 0; it < 20; it++) tb_i8_quant(1, x, rows * k, rows, k, g, a[1], rows * k, sa[1], rows * ng, su[1], rows * ng); double t = (now_us() - t0) / 20; if (t < tq) tq = t; }
            printf("  level %d: product %.0f us, quantizing the rows %.1f us\n", l, best, tq);
        }
    }
    for (int l = 0; l <= top; l++) free(out[l]);
    free(x); free(qs); free(bias); free(q); free(p); free(ps); for (int l = 0; l < 2; l++) { free(a[l]); free(sa[l]); free(su[l]); }
}

static int pin(int cpu) {
#ifdef _WIN32
    return SetThreadAffinityMask(GetCurrentThread(), (DWORD_PTR)1 << cpu) != 0;
#else
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    return sched_setaffinity(0, sizeof set, &set) == 0;
#endif
}

int main(int argc, char **argv) {
    if (argc > 1 && !pin(atoi(argv[1]))) { fprintf(stderr, "cannot pin to CPU %s\n", argv[1]); return 1; }
    printf("level %d\n", tb_i8_level());
    one(64, 512, 512, 1, 1, 1);
    one(64, 512, 512, 0, 1, 1);
    one(7, 192, 21, 1, 0, 0);
    one(5, 128, 13, 0, 1, 0);
    one(1, 64, 8, 1, 1, 0);
    one(33, 384, 100, 0, 0, 0);
    one(250, 1536, 384, 1, 1, 0);
    // NaN and infinities: every level the same codes and sums
    float x[64]; int8_t a0[64], a1[64]; float s0, s1; int32_t u0, u1;
    for (int i = 0; i < 64; i++) x[i] = frnd();
    x[3] = NAN; x[9] = -NAN;
    tb_i8_quant(0, x, 64, 1, 64, 64, a0, 64, &s0, 1, &u0, 1); tb_i8_quant(1, x, 64, 1, 64, 64, a1, 64, &s1, 1, &u1, 1);
    CHECK(!memcmp(a0, a1, 64) && s0 == s1 && u0 == u1, "NaN group differs");
    x[20] = INFINITY;
    tb_i8_quant(0, x, 64, 1, 64, 64, a0, 64, &s0, 1, &u0, 1); tb_i8_quant(1, x, 64, 1, 64, 64, a1, 64, &s1, 1, &u1, 1);
    CHECK(!memcmp(a0, a1, 64) && memcmp(&s0, &s1, 4) == 0 && u0 == u1, "inf group differs");
    // bad sizes are refused
    int8_t q8[64]; float sc[1]; int32_t su1[1];
    CHECK(tb_i8_quant(0, x, 63, 1, 64, 64, q8, 64, sc, 1, su1, 1) == -1, "short x accepted");
    CHECK(tb_i8_quant(0, x, 64, 1, 64, 48, q8, 64, sc, 1, su1, 1) == -1, "group 48 accepted");
    CHECK(tb_i8_quant(9, x, 64, 1, 64, 64, q8, 64, sc, 1, su1, 1) == -1, "level 9 accepted");
    printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails != 0;
}
