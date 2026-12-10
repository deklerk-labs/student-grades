#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
make
if ! sha256sum --check results/dataset-sha256.txt; then
    ./student_grades generate data
    sha256sum --check results/dataset-sha256.txt
fi
mkdir -p results benchmark-output/v1
header='container,strategy,records,failed,passed,live_records,read_s,sort_s,split_s,write_s,total_s,peak_before_split_mib,peak_after_split_mib,peak_total_mib'
echo "$header" > results/strategies.csv
for n in 1000 10000 100000 1000000 10000000; do
    for container in vector list deque; do
        for strategy in copy move; do
            output="benchmark-output/v1/$container/$strategy/$n"
            ./student_grades bench "$container" "$strategy" "data/students${n}.txt" "$output" avg | tee -a results/strategies.csv
            if [[ "$container/$strategy" != vector/copy ]]; then
                for file in failed.txt passed.txt; do
                    cmp "benchmark-output/v1/vector/copy/$n/$file" "$output/$file"
                done
            fi
        done
    done
done
# Select the fastest baseline at the largest record count, using total time.
winner=$(awk -F, '$3==10000000{print $11, $1, $2}' results/strategies.csv | sort -n | head -1)
read -r elapsed container strategy <<< "$winner"
echo "Fastest baseline: $container $strategy ($elapsed seconds)"
if [[ "$strategy" != move ]]; then
    echo "The algorithm variant is strategy 2; benchmarking the fastest strategy-2 container instead."
    winner=$(awk -F, '$3==10000000 && $2=="move"{print $11, $1}' results/strategies.csv | sort -n | head -1)
    read -r elapsed container <<< "$winner"
fi
echo "$header" > results/algorithm.csv
for n in 1000 10000 100000 1000000 10000000; do
    output="benchmark-output/v1/$container/algorithm/$n"
    ./student_grades bench "$container" algorithm "data/students${n}.txt" "$output" avg | tee -a results/algorithm.csv
    for file in failed.txt passed.txt; do
        cmp "benchmark-output/v1/vector/copy/$n/$file" "$output/$file"
    done
done
echo "All strategy and algorithm outputs match the reference."
# Two more alternating trials at 10 million records, for a 3-trial median.
echo "trial,$header" > results/winner-repeats.csv
awk -F, -v c="$container" '$1==c && $2=="move" && $3==10000000 {print "1," $0}' results/strategies.csv >> results/winner-repeats.csv
awk -F, '$3==10000000 {print "1," $0}' results/algorithm.csv >> results/winner-repeats.csv
for trial in 2 3; do
    for strategy in move algorithm; do
        output="benchmark-output/v1/repeat/$strategy"
        row=$(./student_grades bench "$container" "$strategy" data/students10000000.txt "$output" avg)
        echo "$trial,$row" | tee -a results/winner-repeats.csv
        for file in failed.txt passed.txt; do
            cmp "benchmark-output/v1/vector/copy/10000000/$file" "$output/$file"
        done
    done
done
