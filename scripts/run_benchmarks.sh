#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
make
./student_grades generate data
mkdir -p results benchmark-output
echo 'container,records,failed,passed,read_s,sort_s,split_s,write_s,total_s' > results/vector.csv
for n in 1000 10000 100000 1000000 10000000; do
    ./student_grades bench "data/students${n}.txt" "benchmark-output/vector/${n}" avg | tee -a results/vector.csv
done
sha256sum data/students*.txt > results/dataset-sha256.txt
