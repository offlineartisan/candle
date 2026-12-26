# Candle binary64 exponential

The scalar and vector Rattle kernels implement the same approximation. Their equality theorem does not assert correctly rounded exp or equality with Rust's f64::exp. The Rust patch uses per-lane fallbacks for outliers. The separate tests below cover it.

## Proof and comparison

Set RATTLE_DSP to the Rattle checkout and run `bash rattle_opt/scripts/check.sh` on the proof branch. The comparison used revision 2bf953f98f2ade10b7aca31f5a43814709d453fe. The harness uses CPU 0 on Linux.

## Native checks

Copy this folder beside candle-core on the proposed branch, or supply its avx.rs on the proof branch with `git show origin/opt-cpu-exp-f64-avx2:candle-core/src/cpu/avx.rs > candle-core/src/cpu/avx.rs`. On Linux x86-64 with AVX2, FMA, GCC, Rust and MPFR development files installed, run `bash rattle_opt/scripts/native.sh`. It extracts the native routines and checks 65,536 patterns of ordinary inputs and outliers. For each difference from system exp in a separate sample of adjacent floats, it rounds the 192-bit MPFR result to binary64 and counts which output matches.

To compare the public API, copy harness/bench.rs and harness/order.rs into candle-core/examples/ in each checkout. Run `cargo run --release -p candle-core --example order` for the block transition case. Build the benchmark with `cargo build --release -p candle-core --example bench`. Run `RAYON_NUM_THREADS=1 taskset -c 8 target/release/examples/bench` or use four threads and CPUs 8-11. Columns give length, input distribution and median nanoseconds over 31 calls.
