#!/bin/bash
# Klaenge bauen, messen, Lautheit angleichen. Aufruf: bash Tests/pegel.sh [Ergebnisdatei]
set -e; cd "$(dirname "$0")"; W=$(mktemp -d); O=${1:-$W/fertig.txt}
mess() { python3 klaenge.py; g++ -O3 -std=c++20 -ffast-math -fno-finite-math-only pegel.cpp -o "$W/pegel"; "$W/pegel" > "$1"; }
rm -f pegel.txt; mess "$W/roh.txt"
python3 - "$W/roh.txt" > "$W/pegel.txt" <<'E'
import sys
for l in open(sys.argv[1], encoding='utf8'):
    n, c, lu, pk = l.split('|')[:4]
    if c == 'Init': continue
    lu, pk = float(lu), float(pk)
    t = -11 - pk if c == 'Drums & FX' else min(-22 - lu, (-12 if c in ('Bass', 'Lead') else -9) - pk)
    print(n, round(max(-24, min(24, t)) * 2) / 2)
E
mv "$W/pegel.txt" pegel.txt; mess "$O"; cp "$W/pegel" /tmp/pegel; rm -r "$W"
