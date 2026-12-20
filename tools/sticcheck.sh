#!/bin/sh
# sticcheck.sh <out.txt> : a hash of the CPU trace and of the picture, after 900 frames
# (with -skip, so the games are past their titles), for games that use the MOBs and their
# collisions. Run before and after a STIC change : the two files must be the same.
R=$(cd "$(dirname "$0")/.." && pwd); W=$R/tools/work/stic; mkdir -p $W; : > "$1"
for c in "mob collision test.bin" "sdk-1600 movable object demo.bin" "sdk-1600 psycho balls #1.bin" \
         "sdk-1600 psycho balls #2.bin" "sdk-1600 bouncing pixels.bin" "sdk-1600 gram-based scrolling demo#1.bin" \
         "astrosmash.int" "brickout!.int" "snafu.int" "burgertime!.int" "lock 'n' chase.int" "night stalker.int" \
         "space armada.int" "utopia.int" "pinball.int" "shark! shark!.int" "demon attack.int" "beamrider.int" \
         "donkey kong.int" "frogger.int" "vectron.int" "thin ice.int" "intv - intelligent tv demo.int"; do
  timeout 300 "$R/build/intv" -headless -fast -skip -frames 900 -voice none -exec "$R/roms/executive rom, the.int" \
      -grom "$R/roms/grom, the.int" -cart "$R/roms/$c" -trace $W/trace.txt -screenshot $W/shot.bmp >/dev/null 2>&1
  echo "$(md5sum < $W/trace.txt | cut -c1-12) $(md5sum < $W/shot.bmp | cut -c1-12) $(wc -l < $W/trace.txt) $c" >> "$1"
done
