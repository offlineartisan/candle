#include <math.h>
#include <mpfr.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
extern void call(const double *, double *, size_t);
static uint64_t bits(double x) {
  union {
    double d;
    uint64_t u;
  } v = {x};
  return v.u;
}
int main() {
  double x[16], y[16];
  long all = 0, diff = 0, better = 0, worse = 0, down = 0, bad = 0;
  mpfr_t a;
  mpfr_init2(a, 192);
  for (int j = -1010; j < 100000; j++) {
    double z = j <= 1009 ? (j + .5) * log(2.)
                         : (j < 50000 ? ((j % 10000) - 5000) * .0001
                                      : (j - 75000) * .02799);
    x[0] = z;
    for (int i = 1; i < 16; i++)
      x[i] = nextafter(x[i - 1], INFINITY);
    call(x, y, 16);
    for (int i = 0; i < 16; i++) {
      all++;
      double r = exp(x[i]);
      if (i && y[i] < y[i - 1]) {
        if (!down)
          printf("decrease %.17g %.17g %.17g\n", x[i], y[i - 1], y[i]);
        down++;
      }
      if (r == y[i])
        continue;
      diff++;
      mpfr_set_d(a, x[i], MPFR_RNDN);
      mpfr_exp(a, a, MPFR_RNDN);
      double t = mpfr_get_d(a, MPFR_RNDN);
      better += t == y[i];
      worse += t == r;
      bad += llabs((long long)bits(y[i]) - (long long)bits(t)) > 1;
    }
  }
  printf("all=%ld diff=%ld better=%ld worse=%ld down=%ld bad=%ld\n", all, diff,
         better, worse, down, bad);
}
