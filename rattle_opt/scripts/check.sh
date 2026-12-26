#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
D="${RATTLE_DSP:-$HOME/rattle}"
mkdir -p build
flags=(--disk_cache="$HOME/.cache/rattle-bazel-disk-cache" --override_module=rattle="$D/rattle" --override_module=rattle_dsp_proofs="$D/proofs")
bazel test --nocache_test_results "${flags[@]}" //base:candle_base_test //opt:candle_opt_test
bazel build "${flags[@]}" //:libcandle_rattle.so
gcc -O3 -ffp-contract=off harness/test_candle_rattle.c -Lbazel-bin -Wl,-rpath,"$PWD/bazel-bin" -lcandle_rattle -lm -o build/testproof
taskset -c 0 build/testproof
