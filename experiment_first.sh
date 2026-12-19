#!/bin/bash

set -euo pipefail

sizes=("5 5" "23 48" "126 38" "100 100" "1500 1300")
methods=(rows cols blocks)

echo "mode,rows,cols,procs,time" > res.csv

for mode in "${methods[@]}"; do
    for size in "${sizes[@]}"; do

        read -r rows cols <<< "$size"

        for p in {1..6}; do

            echo "Метод: $mode, матрица: ${rows}x${cols}, процессы: $p"

            elapsed=$(mpiexec --stdin 0 -n "$p" ./first_task "$mode" \
                <<< "$rows $cols" |
                awk '/Average time/ {print $(NF-1)}')

            echo "$mode,$rows,$cols,$p,$elapsed" >> res.csv

            echo "Время: $elapsed с"

        done
    done
done