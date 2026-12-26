#include <assert.h>
#include <math.h>
#include <stdio.h>
extern void call(const double *, double *, size_t);
int main() {
  double x[32], y[32], z[32];
  for (int i = 0; i < 32; i++)
    x[i] = -0.35769999999999974 + i * 0.003;
  call(x, z, 32);
  for (int mask = 0; mask < 65536; mask++) {
    for (int i = 0; i < 16; i++)
      x[i] = (mask >> i) & 1 ? (i % 2 ? NAN : 701.)
                             : -0.35769999999999974 + i * 0.003;
    call(x, y, 16);
    for (int i = 0; i < 16; i++) {
      if ((mask >> i) & 1) {
        assert(isnan(x[i]) ? isnan(y[i]) : y[i] == exp(x[i]));
      } else
        assert(y[i] == z[i]);
    }
  }
  puts("65536 masks passed");
}
