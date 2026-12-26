# Flow Ledger: `huggingface/candle` (`Exp::f64_vec`)

| Stage | Status | Details |
|---|---|---|
| Gate & Policy Audit | PASS | Dual `Apache-2.0 OR MIT`; no AI ban or issue-first gate; no conflicting open PRs on `Exp::f64_vec` / `avx.rs`. |
| Baseline Build & Tests | PASS | `cargo test -p candle-core --release --lib --test tensor_tests` (26 lib + 51 tensor_tests). |
| Rattle Standalone Proof | PASS | `//base:candle_base` and `//opt:candle_opt` (`#![total]`, `proved = True`, 0 axioms, 0 `dup_scan.py` duplicates) reuse `@rattle_dsp_proofs//math_f64` (`exp_f64_batch_scalar` / `exp_f64_batch_floor`) with explicit 0-ULP canonical equivalence theorem `candle_exp_f64_opt_eq_base`. |
| Rattle Planted-Bug Check | PASS | Corrupting `candle_exp_f64_opt` failed `candle_exp_f64_opt-returns-clause-lanes` in 3.0s; restored `--nocache_test_results` passed. |
| Rattle FFI Bridge & Disassembly | PASS | `//:libcandle_rattle.so` built cleanly; 0 `ud2` in `candle_exp_f64_{base,opt}_ffi`; C harness `0-ULP` exact `base == opt` across lengths `0..67` & `N=65537`, `<= 1 ULP` vs `libm`, 0 non-monotonic pairs; FFI bench `6.03x` vs `libm` (`N=16384`, pinned CPU-0). |
| Native Rust Implementation | PASS | Branch `opt-cpu-exp-f64-avx2` (`2c862a1`): `candle-core/src/cpu/avx.rs`, `candle-core/src/cpu/mod.rs`, `candle-core/src/op.rs` (+254/-2). |
| Native Verification | PASS | `candle-core` (208 passed, 0 failed, 1 ignored), `candle-nn` (65 passed, 0 failed), `cargo clippy -p candle-core --tests -- -D warnings` (0 warnings), `rustfmt --check` clean, native planted-bug check caught 12 ULP regression. |
| Native Pinned Benchmarks | PASS | Default `cargo build --release` (no `mkl`/`accelerate`): 1T CPU-0 **4.36x–4.77x** (`1K–1M` elems, `3.33 -> 0.71 ns/elem`); 4T CPUs 0-3 **4.39x–4.53x** (`64K–1M` elems, `0.83 -> 0.18 ns/elem`). |
