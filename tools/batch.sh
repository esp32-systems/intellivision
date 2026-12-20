#!/bin/sh
# batch.sh <cart>... : our trace and MAME's, 200 frames, compared.
S=$(cd "$(dirname "$0")" && pwd)/work; mkdir -p $S; T=$(cd "$(dirname "$0")" && pwd)
for c in "$@"; do
  cp "$c" $S/cart.int
  rm -f $S/mtrace.txt
  (cd $S && timeout 300 mame intv -rompath $T/mrom -cart cart.int -video none -sound none -nothrottle -debug -debugger none -autoboot_script $T/trace.lua -skip_gameinfo -noplugins >/dev/null 2>&1)
  $T/run.sh $S/cart.int 200 $S/otrace.txt
  echo "== $(basename "$c") : $(python3 $T/cmptrace.py $S/otrace.txt $S/mtrace.txt | tail -1)"
done
