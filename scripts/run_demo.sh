#!/usr/bin/env bash
set -euo pipefail
MODE=${1:-ordered}
./bank_server > /tmp/g6_server.log 2>&1 & SERVER=$!
sleep 0.3
pids=()
for i in $(seq 0 7); do ./teller --id="$i" --ops=2000 --mode="$MODE" & pids+=("$!"); done
./auditor --every=5 --mode="$MODE" & AUD=$!
for p in "${pids[@]}"; do wait "$p"; done
kill -INT "$AUD" 2>/dev/null || true
kill -INT "$SERVER"; wait "$SERVER"
cat /tmp/g6_server.log
