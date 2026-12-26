#!/bin/sh
# one share of the pictures, on a machine of its own: job.sh OUT NAME  (the list: jobs.txt; joined by join.py)
set -e
cd "$(dirname "$0")"; mkdir -p "$1"
grep "^$2 " jobs.txt | while read -r name pct spp what x y w h; do python3 -W ignore scene.py "$1" "$pct" "$spp" "$what" $x $y $w $h "_$name" | grep -vE "^Fra|^$" | tail -2; done
