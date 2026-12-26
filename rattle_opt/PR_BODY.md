## Summary

Vectorize contiguous CPU `f64` `Tensor::exp` on x86/x86_64 hosts with AVX2 and FMA when neither `mkl` nor `accelerate` is enabled.

Currently, `Exp::f64_vec` in `candle-core/src/op.rs` only overrides the default scalar loop under `feature = "mkl"` or `feature = "accelerate"`. On default CPU builds, `Tensor::exp` for `DType::F64` falls back to element-wise `f64::exp` calls through `unary_map_vec_par`.

This change adds a runtime-dispatched `vec_exp_f64` kernel using the existing `cpu::features::get()` cache (`avx2 && fma`):
- Processes 16-element (`4 x __m256d`) and 8-element (`2 x __m256d`) blocks with Cody-Waite `ln(2)` range reduction, a degree-13 Estrin FMA polynomial for `expm1(r)`, and bit-shifted `2^q` exponent scaling when all lanes satisfy `|x| <= 700.0` (checked with ordered `_CMP_LE_OQ`, rejecting `NaN` and `±Inf`).
- Falls back to scalar `f64::exp` on any block containing `|x| > 700.0`, `NaN`, or `±Inf`, as well as on trailing elements and non-AVX2+FMA targets.
- Leaves `mkl` and `accelerate` feature paths unchanged.

## Benchmarks

Default release build (`cargo build --release`, no `mkl`/`accelerate`), AMD Ryzen 9 7900X3D (x86-64 Linux), interleaved A/B median of 3 runs on `candle_core::Tensor::exp` (`DType::F64`, inputs in `[-20, 20]`):

| Elements | Mode | `main` (us) | Patch (us) | Speedup |
|---:|---|---:|---:|---:|
| 1,024 | 1T pinned CPU-0 | 3.464 | 0.795 | 4.36x |
| 4,096 | 1T pinned CPU-0 | 13.905 | 2.991 | 4.65x |
| 16,384 | 1T pinned CPU-0 | 54.449 | 11.426 | 4.77x |
| 32,768 | 1T pinned CPU-0 | 108.774 | 23.249 | 4.68x |
| 65,536 | 1T pinned CPU-0 | 218.581 | 46.979 | 4.65x |
| 262,144 | 1T pinned CPU-0 | 874.256 | 187.878 | 4.65x |
| 1,048,576 | 1T pinned CPU-0 | 3497.139 | 749.847 | 4.66x |
| 65,536 | 4T CPUs 0-3 | 54.539 | 12.423 | 4.39x |
| 262,144 | 4T CPUs 0-3 | 218.342 | 48.210 | 4.53x |
| 1,048,576 | 4T CPUs 0-3 | 870.660 | 192.880 | 4.51x |

## Accuracy and Testing

- Added `cpu::tests::vec_exp_f64_accuracy_and_edges` verifying:
  - Bit-exact fallback against `f64::exp` for `|x| > 700.0`, `±Inf`, `NaN`, subnormal underflow, and `±0.0` across all slice lengths `0..=68`.
  - `<= 1 ULP` error against `f64::exp` and zero monotonicity violations across 65,537 uniformly spaced points in `[-700.0, 700.0]`.
- `cargo test -p candle-core --release --lib --tests`: 208 passed, 0 failed (1 ignored).
- `cargo test -p candle-nn --release --lib --tests`: 65 passed, 0 failed.
- `cargo clippy -p candle-core --tests -- -D warnings`: 0 warnings.
- `rustfmt --edition 2021 --check` passed on all modified files.

> **AI disclosure:** Parts of this patch, test coverage, and benchmark harness were developed with AI assistance and reviewed, built, and verified locally on x86-64 Linux.

> **Proof scope:** The range-reduction and degree-13 Estrin FMA algorithm was independently proved in a separate Rattle proof artifact (`<= 1 ULP` lane-for-lane scalar-to-`f64x4` equivalence with zero axioms); the native Rust AVX2 intrinsics in this PR are a manual port verified by unit tests and differential checks rather than machine-checked directly.
