#define _POSIX_C_SOURCE 200809L
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/candle_rattle.h"

static uint64_t f64_to_bits(double x) {
    uint64_t u;
    memcpy(&u, &x, sizeof(u));
    return u;
}

static uint64_t ordered_f64(double x) {
    uint64_t b = f64_to_bits(x);
    return (b >> 63) ? ~b : (b | (1ULL << 63));
}

static uint64_t ulp_diff(double a, double b) {
    uint64_t oa = ordered_f64(a);
    uint64_t ob = ordered_f64(b);
    return oa > ob ? (oa - ob) : (ob - oa);
}

static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

int main(void) {
    /* 1. Exhaustive special values + tail lengths 0..67 */
    double special[70] = {
        -INFINITY, -1000.0, -746.0, -745.1332191019412, -709.0,
        -708.3964185322641, -700.0001, -700.0, -100.0, -1.0,
        -1e-16, -2.2250738585072014e-308, -5e-324, -0.0, 0.0,
        5e-324, 2.2250738585072014e-308, 1e-16, 0.5, 1.0,
        10.0, 100.0, 700.0, 700.0001, 709.782712893384,
        710.0, INFINITY, NAN
    };
    for (int k = 28; k < 70; ++k) {
        special[k] = -30.0 + (double)(k - 28) * 1.43;
    }

    double out_base[70], out_opt[70];
    for (size_t len = 0; len <= 67; ++len) {
        candle_exp_f64_base_ffi(special, out_base, len);
        candle_exp_f64_opt_ffi(special, out_opt, len);
        for (size_t i = 0; i < len; ++i) {
            if (isnan(out_base[i])) {
                if (!isnan(out_opt[i])) {
                    fprintf(stderr, "FAIL NaN mismatch len=%zu i=%zu\n", len, i);
                    return 1;
                }
            } else if (f64_to_bits(out_base[i]) != f64_to_bits(out_opt[i])) {
                fprintf(stderr, "FAIL bit mismatch len=%zu i=%zu x=%g base=%a opt=%a\n",
                        len, i, special[i], out_base[i], out_opt[i]);
                return 1;
            }
        }
    }

    /* 2. Dense sweep over [-700, 700]: 0-ULP base==opt, <=1 ULP vs libm, monotonic */
    const size_t N = 65537;
    double *xs = (double *)malloc(N * sizeof(double));
    double *yb = (double *)malloc(N * sizeof(double));
    double *yo = (double *)malloc(N * sizeof(double));
    for (size_t i = 0; i < N; ++i) {
        xs[i] = -700.0 + (1400.0 * (double)i) / (double)(N - 1);
    }
    candle_exp_f64_base_ffi(xs, yb, N);
    candle_exp_f64_opt_ffi(xs, yo, N);

    uint64_t max_ulp_libm = 0;
    size_t non_mono = 0;
    for (size_t i = 0; i < N; ++i) {
        if (f64_to_bits(yb[i]) != f64_to_bits(yo[i])) {
            fprintf(stderr, "FAIL dense bit mismatch i=%zu\n", i);
            return 1;
        }
        uint64_t u = ulp_diff(yo[i], exp(xs[i]));
        if (u > max_ulp_libm) max_ulp_libm = u;
        if (i > 0 && yo[i] < yo[i - 1]) non_mono++;
    }
    if (max_ulp_libm > 1 || non_mono != 0) {
        fprintf(stderr, "FAIL dense accuracy: max_ulp=%llu non_mono=%zu\n",
                (unsigned long long)max_ulp_libm, non_mono);
        return 1;
    }
    printf("PARITY PASS: 0-ULP exact base==opt across lengths 0..67 & N=%zu; max_ulp_vs_libm=%llu; non_mono=%zu\n",
           N, (unsigned long long)max_ulp_libm, non_mono);

    /* 3. Pinned FFI microbenchmark (N=16384) */
    const size_t BN = 16384;
    const int ITERS = 2000;
    for (size_t i = 0; i < BN; ++i) {
        xs[i] = -20.0 + 40.0 * (double)((i * 2654435761ULL) % BN) / (double)BN;
    }
    double t0 = now_sec();
    for (int it = 0; it < ITERS; ++it) {
        for (size_t i = 0; i < BN; ++i) yb[i] = exp(xs[i]);
    }
    double dt_libm = (now_sec() - t0) / ITERS * 1e6;

    t0 = now_sec();
    for (int it = 0; it < ITERS; ++it) {
        candle_exp_f64_base_ffi(xs, yb, BN);
    }
    double dt_base = (now_sec() - t0) / ITERS * 1e6;

    t0 = now_sec();
    for (int it = 0; it < ITERS; ++it) {
        candle_exp_f64_opt_ffi(xs, yo, BN);
    }
    double dt_opt = (now_sec() - t0) / ITERS * 1e6;

    printf("BENCH N=%zu: libm=%.3f us (%.3f ns/el), rattle_base=%.3f us, rattle_opt=%.3f us (%.3f ns/el), opt_vs_libm=%.2fx, opt_vs_base=%.2fx, chk=%.6e\n",
           BN, dt_libm, dt_libm * 1000.0 / BN, dt_base, dt_opt, dt_opt * 1000.0 / BN,
           dt_libm / dt_opt, dt_base / dt_opt, yo[BN - 1]);

    free(xs);
    free(yb);
    free(yo);
    return 0;
}
