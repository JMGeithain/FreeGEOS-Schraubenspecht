#!/bin/sh
# Loest die vorhandenen Bretter in Specht/srlevel.goh neu, etwa nachdem in
# srphysik.goh etwas geaendert wurde. Dauert ein paar Minuten.
cd "$(dirname "$0")" || exit 1
mkdir -p /tmp/lvl
sed -e 's/@chunk byte/static const byte/' -e '/^@/d' -e 's/^static const optr/static const byte * const/' \
    -e 's/levelTab/levels/' -e 's/@Lv/Lv/g' -e '/^#define NUM_LEVELS/d' ../Specht/srlevel.goh > /tmp/lvl/level.tmp
gcc -O3 -march=native -w -DNEU -I/tmp/lvl level.c -o /tmp/lvl/neu -lm &&
/tmp/lvl/neu > /tmp/lvl/srlevel.goh && cp /tmp/lvl/srlevel.goh ../Specht/srlevel.goh
