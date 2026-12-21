#!/bin/sh
cd /Users/mahbub/orca/workspaces/biginteger-rattle/performance || exit 1
for r in 1 2 3; do build/variants/probe/build/twin/target/release/bench 1 15 < build/perf/cases-p7a.txt > build/perf/p7a-run$r.txt; done
echo done
