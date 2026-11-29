#!/usr/bin/env bash
set -euo pipefail
mkdir -p results
printf 'experiment,mode,tellers,accounts,run,elapsed_s,done,refused,retries,audit_failures,final_total\n' > results/E1.csv
for mode in nosync ordered; do for T in 2 4 8; do for run in 1 2 3 4 5; do
  ./bank_server --accounts=64 --tellers="$T" > /tmp/g6_server.log 2>&1 & S=$!; sleep .2
  start=$(date +%s.%N); ps=(); for i in $(seq 0 $((T-1))); do ./teller --id="$i" --ops=20000 --mode="$mode" & ps+=("$!"); done
  ./auditor --every=5 --mode="$mode" & A=$!; for p in "${ps[@]}"; do wait "$p"; done; kill -INT "$A" 2>/dev/null || true
  end=$(date +%s.%N); kill -INT "$S"; wait "$S"; elapsed=$(awk -v a="$start" -v b="$end" 'BEGIN{print b-a}')
  line=$(grep FINAL /tmp/g6_server.log | tail -1); donev=$(sed -n 's/.*done=\([0-9]*\).*/\1/p' <<<"$line"); ref=$(sed -n 's/.*refused=\([0-9]*\).*/\1/p' <<<"$line"); retry=$(sed -n 's/.*retries=\([0-9]*\).*/\1/p' <<<"$line"); audit=$(sed -n 's/.*audit_failures=\([0-9]*\).*/\1/p' <<<"$line"); total=$(sed -n 's/FINAL total=\([0-9]*\).*/\1/p' <<<"$line")
  echo "E1,$mode,$T,64,$run,$elapsed,$donev,$ref,$retry,$audit,$total" >> results/E1.csv
 done; done; done
echo 'E1 written. Extend this harness for E2-E5 using the parameter sets in the project brief.'
