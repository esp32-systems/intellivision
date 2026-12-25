#!/bin/sh
# run.sh <cart> <frames> <trace> [shot]
R=$(cd "$(dirname "$0")/../../.." && pwd)
timeout 120 "$R/build/intv" -headless -storage "$R/build/traces" -speed 0 -frames $2 -cart "$1" -trace $3 ${4:+-screenshot $4} >/dev/null 2>&1
