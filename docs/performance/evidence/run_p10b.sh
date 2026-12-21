#!/bin/sh
cd /Users/mahbub/orca/workspaces/biginteger-rattle/performance || exit 1
B=build/variants/probe3/build/twin/target/release/bench
rm -f build/perf/p10b-raw.txt
for t in 0 2400 4800 1200; do
  for r in 1 2 3; do
    if [ $t = 0 ]; then env -u TRANSFORM_THREADED $B 2 20 < build/perf/cases-p10b.txt; else TRANSFORM_THREADED=$t $B 2 20 < build/perf/cases-p10b.txt; fi | awk -v t=$t -v r=$r '{print t, r, $0}' >> build/perf/p10b-raw.txt
  done
done
echo done
