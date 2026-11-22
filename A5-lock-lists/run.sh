#!/bin/bash
echo "type,threads,ops_per_sec" > results.csv
for trial in 1 2 3; do
  for t in 1 2 4 8 16 32 64; do
    for type in global hoh; do
      ./bench $type $t 3 1024 20 >> results.csv
      sleep 2        # let the fanless Air cool down a bit
    done
  done
done