#ifndef CANDLE_RATTLE_H
#define CANDLE_RATTLE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void candle_exp_f64_base_ffi(const double *inp, double *out, size_t n);
void candle_exp_f64_opt_ffi(const double *inp, double *out, size_t n);

#ifdef __cplusplus
}
#endif

#endif
