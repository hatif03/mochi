// What Blood cannot emit yet on CPUs with AVX-VNNI and no AVX-512 (anomalyco/blood#3819, #3545), measured in C:
// AVX-VNNI (vpdpbusd) against AVX2 (vpmaddubsw + vpmaddwd) and an f32 FMA kernel, 64 rows x 512 outputs x 512 inputs,
// int8 weights and activations with a scale per 64 inputs, one thread. The arithmetic is that of TinyASR's int8 x86
// kernels (src/kernels.rs, `int256`): w + 128 against the activation codes for vpdpbusd, less 128 x their sum; |w|
// against the codes with w's sign for vpmaddubsw; then f = f + cvt(d) x (sa x sw) per 64 inputs. The register layout
// is simpler than TinyASR's. Both integer kernels must give the scalar version's bits. tools/int8_probe.blood measures the engine's Blood forms of the
// same product. Build and run (Windows or Linux, x86-64 with AVX2; AVX-VNNI is enabled per function and checked with
// CPUID at run time):
//   clang -O2 -mavx2 -mfma -ffp-contract=off tools/vnni_probe.c -o vnni_probe && ./vnni_probe 5 [CPU]
// (5 runs; with CPU, the thread is pinned to that logical processor, as hybrid CPUs differ by core).
#ifndef _WIN32
#define _GNU_SOURCE
#include <sched.h>
#endif
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <cpuid.h>
#endif
#ifdef _WIN32
#include <windows.h>
#endif

// AVX-VNNI: CPUID leaf 7, subleaf 1, EAX bit 4 (AVX and the OS saving ymm are already required by AVX2).
static int cpu_avxvnni(void) {
#ifdef _MSC_VER
    int r[4];
    __cpuidex(r, 7, 1);
    return (r[0] >> 4) & 1;
#else
    unsigned a, b, c, d;
    return __get_cpuid_count(7, 1, &a, &b, &c, &d) && ((a >> 4) & 1);
#endif
}

enum { M = 64, K = 512, N = 512, G = 64, NG = K / G, NP = N / 8, R = 4 };

static int8_t a_code[M * K];        // activation codes, row-major
static float a_scale[M * NG];       // per row, per group
static int32_t a_sum[M * NG];       // sum of codes per row, per group (for the +128 weight offset)
static uint8_t w_u8[NP * K * 8];    // panel p, quad t: 32 bytes, output j at 4j..4j+3, as w + 128
static int8_t w_i8[NP * K * 8];     // the same layout, signed (AVX2)
static uint8_t w_abs[NP * K * 8];   // |w| (AVX2)
static float w_scale[NP * NG * 8];  // panel p, group g: 8 scales
static float w_f32[NP * K * 8];     // dequantized, panel p, input k: 8 outputs (the f32 kernel)
static float a_f32[M * K];
static float bias[N];
static float out_s[M * N], out_v[M * N], out_2[M * N], out_f[M * N];

static uint32_t seed = 12345;
static uint32_t rnd(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
static float frnd(void) { return (float)(rnd() & 0xFFFF) / 32768.0f - 1.0f; }

static void quantize_acts(void) {
    for (int r = 0; r < M; r++)
        for (int g = 0; g < NG; g++) {
            float mx = 0;
            for (int i = 0; i < G; i++) mx = fmaxf(mx, fabsf(a_f32[r * K + g * G + i]));
            float sc = mx / 127.0f, inv = mx > 0 ? 127.0f / mx : 0;
            int32_t s = 0;
            for (int i = 0; i < G; i++) {
                float v = a_f32[r * K + g * G + i];
                int c = (int)(v * inv + copysignf(0.5f, v));
                a_code[r * K + g * G + i] = (int8_t)c;
                s += c;
            }
            a_scale[r * NG + g] = sc;
            a_sum[r * NG + g] = s;
        }
}

static void scalar(void) {
    for (int r = 0; r < M; r++)
        for (int o = 0; o < N; o++) {
            int p = o / 8, j = o % 8;
            float f = 0;
            for (int g = 0; g < NG; g++) {
                int32_t d = 0;
                for (int i = 0; i < G; i++) {
                    int k = g * G + i;
                    d += (int32_t)a_code[r * K + k] * (int32_t)w_i8[(p * (K / 4) + k / 4) * 32 + j * 4 + k % 4];
                }
                f = f + (float)d * (a_scale[r * NG + g] * w_scale[(p * NG + g) * 8 + j]);
            }
            out_s[r * N + o] = f + bias[o];
        }
}

// One panel (8 outputs) for R rows from row r0: the group step is f = f + cvt(d) * (sa * sw), product then sum.
#define STEP(ACC, r)                                                                                          \
    do {                                                                                                      \
        __m256 sab = _mm256_set1_ps(a_scale[(r0 + (r)) * NG + g]);                                            \
        f[r] = _mm256_add_ps(f[r], _mm256_mul_ps(_mm256_cvtepi32_ps(ACC), _mm256_mul_ps(sab, sw)));           \
    } while (0)

__attribute__((target("avx2,fma,avxvnni"))) static void vnni(void) {
    for (int p = 0; p < NP; p++)
        for (int r0 = 0; r0 < M; r0 += R) {
            __m256 f[R];
            for (int r = 0; r < R; r++) f[r] = _mm256_setzero_ps();
            const uint8_t *w = w_u8 + (size_t)p * (K / 4) * 32;
            for (int g = 0; g < NG; g++) {
                __m256i acc[R];
                for (int r = 0; r < R; r++) acc[r] = _mm256_setzero_si256();
                for (int t = g * (G / 4); t < (g + 1) * (G / 4); t++) {
                    __m256i wv = _mm256_loadu_si256((const __m256i *)(w + t * 32));
                    for (int r = 0; r < R; r++) {
                        int32_t q; memcpy(&q, a_code + (r0 + r) * K + t * 4, 4);
                        acc[r] = _mm256_dpbusd_avx_epi32(acc[r], wv, _mm256_set1_epi32(q));
                    }
                }
                __m256 sw = _mm256_loadu_ps(w_scale + (p * NG + g) * 8);
                for (int r = 0; r < R; r++) {
                    __m256i d = _mm256_sub_epi32(acc[r], _mm256_set1_epi32(128 * a_sum[(r0 + r) * NG + g]));
                    STEP(d, r);
                }
            }
            __m256 b = _mm256_loadu_ps(bias + p * 8);
            for (int r = 0; r < R; r++) _mm256_storeu_ps(out_v + (r0 + r) * N + p * 8, _mm256_add_ps(f[r], b));
        }
}

__attribute__((target("avx2,fma"))) static void avx2(void) {
    const __m256i ones = _mm256_set1_epi16(1);
    for (int p = 0; p < NP; p++)
        for (int r0 = 0; r0 < M; r0 += R) {
            __m256 f[R];
            for (int r = 0; r < R; r++) f[r] = _mm256_setzero_ps();
            const int8_t *w = w_i8 + (size_t)p * (K / 4) * 32;
            const uint8_t *wa = w_abs + (size_t)p * (K / 4) * 32;
            for (int g = 0; g < NG; g++) {
                __m256i acc[R];
                for (int r = 0; r < R; r++) acc[r] = _mm256_setzero_si256();
                for (int t = g * (G / 4); t < (g + 1) * (G / 4); t++) {
                    __m256i wv = _mm256_loadu_si256((const __m256i *)(w + t * 32));
                    __m256i av = _mm256_loadu_si256((const __m256i *)(wa + t * 32));
                    for (int r = 0; r < R; r++) {
                        int32_t q; memcpy(&q, a_code + (r0 + r) * K + t * 4, 4);
                        __m256i s = _mm256_sign_epi8(_mm256_set1_epi32(q), wv);
                        acc[r] = _mm256_add_epi32(acc[r], _mm256_madd_epi16(_mm256_maddubs_epi16(av, s), ones));
                    }
                }
                __m256 sw = _mm256_loadu_ps(w_scale + (p * NG + g) * 8);
                for (int r = 0; r < R; r++) STEP(acc[r], r);
            }
            __m256 b = _mm256_loadu_ps(bias + p * 8);
            for (int r = 0; r < R; r++) _mm256_storeu_ps(out_2 + (r0 + r) * N + p * 8, _mm256_add_ps(f[r], b));
        }
}

// f32 activations times dequantized weights, fused multiply-add, the same panels and rows.
__attribute__((target("avx2,fma"))) static void f32fma(void) {
    for (int p = 0; p < NP; p++)
        for (int r0 = 0; r0 < M; r0 += R) {
            __m256 f[R];
            for (int r = 0; r < R; r++) f[r] = _mm256_loadu_ps(bias + p * 8);
            const float *w = w_f32 + (size_t)p * K * 8;
            for (int k = 0; k < K; k++) {
                __m256 wv = _mm256_loadu_ps(w + k * 8);
                for (int r = 0; r < R; r++) f[r] = _mm256_fmadd_ps(_mm256_set1_ps(a_f32[(r0 + r) * K + k]), wv, f[r]);
            }
            for (int r = 0; r < R; r++) _mm256_storeu_ps(out_f + (r0 + r) * N + p * 8, f[r]);
        }
}

static double now_us(void) {
    struct timespec t;
    timespec_get(&t, TIME_UTC);
    return (double)t.tv_sec * 1e6 + (double)t.tv_nsec / 1e3;
}

static double best(void (*fn)(void)) { // best of 5 rounds of 20 calls, per call
    double b = 1e30;
    for (int round = 0; round < 5; round++) {
        double t0 = now_us();
        for (int i = 0; i < 20; i++) fn();
        double t = (now_us() - t0) / 20;
        if (t < b) b = t;
    }
    return b;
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
    int runs = argc > 1 ? atoi(argv[1]) : 5;
    if (argc > 2 && !pin(atoi(argv[2]))) { fprintf(stderr, "cannot pin to CPU %s\n", argv[2]); return 1; }
    for (int i = 0; i < M * K; i++) a_f32[i] = 2.0f * frnd();
    for (int o = 0; o < N; o++) bias[o] = 0.1f * frnd();
    for (int o = 0; o < N; o++) {
        int p = o / 8, j = o % 8;
        for (int g = 0; g < NG; g++) w_scale[(p * NG + g) * 8 + j] = 0.001f + 0.01f * fabsf(frnd());
        for (int k = 0; k < K; k++) {
            int c = (int)(rnd() % 255) - 127;
            size_t at = ((size_t)p * (K / 4) + k / 4) * 32 + j * 4 + k % 4;
            w_i8[at] = (int8_t)c; w_u8[at] = (uint8_t)(c + 128); w_abs[at] = (uint8_t)abs(c);
            w_f32[((size_t)p * K + k) * 8 + j] = (float)c * w_scale[(p * NG + k / G) * 8 + j];
        }
    }
    quantize_acts();
    scalar();
    int has_vnni = cpu_avxvnni();
    if (has_vnni) vnni();
    avx2();
    f32fma();
    printf("avxvnni on this CPU: %s\n", has_vnni ? "yes" : "no");
    printf("vnni == scalar bits: %s; avx2 == scalar bits: %s\n",
           has_vnni ? (memcmp(out_v, out_s, sizeof out_s) ? "NO" : "yes") : "n/a", memcmp(out_2, out_s, sizeof out_s) ? "NO" : "yes");
    double md = 0; // integer scheme against the f32 product of f32 activations
    for (int i = 0; i < M * N; i++) md = fmax(md, fabs((double)out_s[i] - (double)out_f[i]));
    printf("largest |int8 scheme - f32|: %.3g\n", md);
    for (int run = 0; run < runs; run++)
        printf("run %d: vnni %.0f us, avx2 %.0f us, f32 fma %.0f us\n", run + 1, has_vnni ? best(vnni) : 0.0, best(avx2), best(f32fma));
    return 0;
}
