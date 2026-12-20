#!/bin/sh
# ctl.sh <cart> <shot> <ms> <events...> : run a cart in a private X server (Xvfb), with keys
# pressed (t:+key) and released (t:-key) at t seconds, and a screenshot after ms milliseconds.
# e.g. tools/ctl.sh cart.bin shot.bmp 7000 3:+0 3.3:-0 5:+Shift_L 5:+w
T=$(cd "$(dirname "$0")" && pwd); R=$(dirname "$T"); cart=$1; shot=$2; ms=$3; shift 3
xvfb-run -a -s "-screen 0 1024x768x24" sh -c '
T=$0; R=$1; cart=$2; shot=$3; ms=$4; shift 4
python3 "$T/keys.py" "$@" & P=$!
SDL_VIDEODRIVER=x11 timeout 60 "$R/build/intv" -time "$ms" -screenshot "$shot" -exec "$R/roms/Executive ROM, The (1978) (Mattel).int" -grom "$R/roms/GROM, The (1978) (General Instruments) [!].int" -cart "$cart" >/dev/null 2>&1
kill $P 2>/dev/null' "$T" "$R" "$cart" "$shot" "$ms" "$@"
