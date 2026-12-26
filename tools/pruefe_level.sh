#!/bin/sh
# Spielt die Loesungen aller Bretter in Specht/srlevel.goh nach, einmal mit
# gcc und, wenn WATCOM gesetzt ist, mit dem 16-Bit-Uebersetzer des SDK (als
# DOS-Programm /tmp/lvl/PRUEF.EXE). Beide muessen dieselbe Pruefsumme melden.
cd "$(dirname "$0")" || exit 1
mkdir -p /tmp/lvl
sed -e 's/@chunk byte/static const byte/' -e '/^@/d' -e 's/^static const optr/static const byte * const/' \
    -e 's/levelTab/levels/' -e 's/@Lv/Lv/g' ../Specht/srlevel.goh > /tmp/lvl/level.tmp
gcc -O2 -w -DPRUEF -I/tmp/lvl level.c -o /tmp/lvl/pruef -lm && /tmp/lvl/pruef
if [ -n "$WATCOM" ]; then
    INCLUDE=$WATCOM/h wcc -q -ml -ox -3 -w0 -i=/tmp/lvl -fo=/tmp/lvl/level.o level.c &&
    wlink op q system dos name /tmp/lvl/PRUEF.EXE op stack=8000 file /tmp/lvl/level.o &&
    echo "/tmp/lvl/PRUEF.EXE unter DOS starten"
fi
