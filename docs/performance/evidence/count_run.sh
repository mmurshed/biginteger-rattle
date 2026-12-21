#!/bin/sh
# Requests and bytes of one warm call per case, one process per variant.
cd /Users/mahbub/orca/workspaces/biginteger-rattle/performance || exit 1
echo "variant,operation,n,m,requests,bytes" > build/perf/requests.csv
for v in base P1 P2 P3 P4 P5 P6 all; do
  build/perf/cnt-$v 1 0 < build/perf/cases-count.txt 2> build/perf/count-$v.err > /dev/null
  grep "^COUNT" build/perf/count-$v.err | awk -v v=$v 'NR>0{print v}' > /dev/null
  i=0
  while read op n m; do
    i=$((i+1))
    line=$(grep "^COUNT" build/perf/count-$v.err | sed -n "${i}p")
    echo "$line" | awk -v v=$v -v op=$op -v n=$n -v m=$m '{print v","op","n","m","$2","$3}' >> build/perf/requests.csv
  done < build/perf/cases-count.txt
done
echo done
