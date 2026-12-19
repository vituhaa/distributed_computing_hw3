#!/bin/bash

N_LIST="100 300 500 1000 1500" # кол-во тел
P_LIST="1 2 3 4 5 6" # кол-во процессов
T_END="1.0"

# очистка итогового файла
> exp_results_third.csv

for n in $N_LIST; do
    INPUT_FILE="input_${n}.txt"
    
    # генерация данных дял входного файла
    awk -v n="$n" 'BEGIN {
        srand(42);
        print n;
        for (i = 0; i < n; i++) {
            m = 1 + rand() * 100;
            x = i * 10.0 + rand();
            y = -50 + rand() * 100;
            z = -50 + rand() * 100;
            vx = -5 + rand() * 10;
            vy = -5 + rand() * 10;
            vz = -5 + rand() * 10;
            printf "%.4f %.4f %.4f %.4f %.4f %.4f %.4f\n", m, x, y, z, vx, vy, vz;
        }
    }' > "$INPUT_FILE"

    for p in $P_LIST; do
        echo "Experiment: n=$n, p=$p" >&2
        mpiexec -n $p ./build/third_task $T_END "$INPUT_FILE" >> exp_results_third.csv
    done

    # удаляем входной файл
    rm -f "$INPUT_FILE"
done

echo "Results in exp_results_third.csv" >&2
