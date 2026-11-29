#!/usr/bin/env bash
set -euo pipefail
for mode in global ordered trylock monitor; do echo "TEST mode=$mode"; bash scripts/run_demo.sh "$mode"; done
