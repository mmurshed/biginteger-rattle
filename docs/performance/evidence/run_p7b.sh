#!/bin/sh
cd /Users/mahbub/orca/workspaces/biginteger-rattle/performance || exit 1
B=build/variants/probe2/build/twin/target/release/bench
for c in 1 256 320 384 448 512 576 600 640 100000; do
  for r in 1 2 3; do
    DIVEXACT_CUTOFF=$c $B 1 20 < build/perf/cases-exact.txt | awk -v c=$c -v r=$r '{print c, r, $0}' >> build/perf/p7b-raw.txt
  done
done
echo done
