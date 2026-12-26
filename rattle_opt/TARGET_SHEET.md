# Target Sheet: `huggingface/candle` (`candle-core` CPU `f64` `exp`)

- **Repository:** `huggingface/candle` (commit `e3e84bd`)
- **License:** Dual `Apache-2.0 OR MIT` (`LICENSE-APACHE`, `LICENSE-MIT`)
- **Policy check:** No AI ban, no root `CONTRIBUTING.md`, no issue-first gate.
- **Open PR conflict check:** Open PRs `#4347` (transposed copy), `#4341` (f16/bf16 sums), `#4343` (minimum/maximum NaN), and `#4304` (gelu_erf) do not touch `Exp::f64_vec`, `candle-core/src/cpu/avx.rs`, or `vec_exp_f64`.
- **Target kernel:** `candle-core/src/op.rs` (`Exp::f64_vec`), dispatched by `CpuStorage::unary_impl` -> `unary_map_vec_par` on default CPU builds (without `mkl` or `accelerate` features).
- **Bottleneck:** On default builds (`default = []`), `Exp::f64_vec` fell back to the default `UnaryOpT` scalar loop calling `f64::exp` element-by-element (~3.33 ns/elem on Ryzen 9 7900X3D).
- **Optimization:** Runtime-dispatched x86/x86_64 AVX2+FMA `vec_exp_f64` kernel in `candle-core/src/cpu/avx.rs` using `features::get().avx2 && features::get().fma`, evaluating 16-wide (`4 x f64x4`) and 8-wide (`2 x f64x4`) blocks via Cody-Waite `ln(2)` range reduction, degree-13 Estrin FMA polynomial for `expm1(r)`, and integer exponent bit-shift scaling on `|x| <= 700.0`, with scalar `f64::exp` fallback for blocks containing `|x| > 700.0`, `±Inf`, `NaN`, or tail elements.
- **Accuracy:** `<= 1 ULP` vs `f64::exp` across `[-700, 700]`, 0 monotonicity violations across 65,537 dense samples, and bit-exact fallback to `f64::exp` on `|x| > 700.0`, `±Inf`, `NaN`, and subnormal underflow.
