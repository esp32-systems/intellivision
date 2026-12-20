#!/bin/sh
# run.sh <cart> <frames> <trace> [shot]
R=$(cd "$(dirname "$0")/.." && pwd)
timeout 120 "$R/build/intv" -headless -fast -frames $2 -exec "$R/roms/Executive ROM, The (1978) (Mattel).int" -grom "$R/roms/GROM, The (1978) (General Instruments) [!].int" -cart "$1" -trace $3 ${4:+-screenshot $4} >/dev/null 2>&1
