#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
{
  echo 'use std::arch::x86_64::*;'
  sed -n '/^unsafe fn exp_core_f64x4/,$p' ../candle-core/src/cpu/avx.rs | sed '1i#[target_feature(enable = "avx2,fma")]'
  cat <<'RS'
#[no_mangle]
pub unsafe extern "C" fn call(x:*const f64,y:*mut f64,n:usize) {
 vec_exp_f64(std::slice::from_raw_parts(x,n),std::slice::from_raw_parts_mut(y,n))
}
RS
} >build/probe.rs
rustc --edition 2021 -O --crate-type cdylib build/probe.rs -o build/libprobe.so
for src in verify cases; do
  gcc -O3 "harness/$src.c" -Lbuild -Wl,-rpath,"$PWD/build" -lprobe -lmpfr -lm -o "build/$src"
  "build/$src"
done
