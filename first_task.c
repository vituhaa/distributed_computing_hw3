#include <stdio.h>
#include <mpi.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int iterations = 10;

// 1) разбиение по строкам - rаждому процессу достается какое-то количество строк матрицы и весь столбец.
void input_dims(int my_rank, int *rows, int *cols){
    if (my_rank == 0){
        printf("Введите количество строк и столбцов: \n");
        scanf("%d %d", rows, cols);  // считываем размерности 
    }
    MPI_Bcast(rows, 1, MPI_INT, 0, MPI_COMM_WORLD); // передаём размерности всем процессам
    MPI_Bcast(cols, 1, MPI_INT, 0, MPI_COMM_WORLD);
}

void input_vec_rows(int my_rank, int cols, int *vector){
    if (my_rank == 0){
        printf("Вектор: ");
        for (int i = 0; i < cols; i++) // вектор
        {
            vector[i] = rand() % 5; // считываем значения вектора
            printf("%d ", vector[i]);
        }
        printf("\n");
    }
    MPI_Bcast(vector, cols, MPI_INT, 0, MPI_COMM_WORLD); // передаём остальным процессам
}

void build_sizes(int comm_sz, int rows, int cols, int *sizes){ // массивы размеров
    for (int i = 0; i < comm_sz; i++){
        sizes[i] = rows / comm_sz;
        if (i < rows % comm_sz){
            sizes[i]++; // количество строк с остатком
        }
        sizes[i] *= cols; // количество элементов
    }
}

void build_displs(int comm_sz , int *displs , int *sizes){ // массивы смещений
    displs[0] = 0;
    for (int i = 1; i < comm_sz; i++){
        displs[i] = displs[i - 1] + sizes[i - 1];
    }
}

void input_matrix_rows(int my_rank, int rows, int cols, int *matrix, int *sizes, int *displs){
    int *temp = NULL;
    if (my_rank == 0){
        printf("Матрица: \n");
        temp = calloc(rows * cols, sizeof(int));
        for (int i = 0; i < rows; i++) // матрица
        {
            for (int j = 0; j < cols; j++){
                temp[i * cols + j] = rand() % 5; // считывание матрицы
                printf("%d ", temp[i * cols + j]);
            }
            printf("\n");
        }
        printf("\n");
    }
    MPI_Scatterv(temp, sizes, displs, MPI_INT, matrix, sizes[my_rank], MPI_INT, 0, MPI_COMM_WORLD); // разделение матрицы на строки
    if (my_rank == 0){
        free(temp);
    }
}

void mul_rows(int *matrix, int *local_res, int *global_res, int cols, int *vector, int *sizes, int *displs, int my_rank){
    for (int i = 0; i < sizes[my_rank]; i++){
        for (int j = 0; j < cols; j++){
            local_res[i] += matrix[i * cols + j] * vector[j]; // умножение строки матрицы на вектор, запись суммы
        }
    }
    MPI_Gatherv(local_res, sizes[my_rank], MPI_INT, global_res, sizes, displs, MPI_INT, 0, MPI_COMM_WORLD);
}

void print_vec(int my_rank, int *vector, int cols){
    if (my_rank == 0){
        printf("Result = "); // вывод результата
        for (int i = 0; i < cols; i++){
            printf("%d ", vector[i]);
        }
        printf("\n");
    }
}

// 2) разбиение по столбцам
void input_vec_cols(int my_rank, int cols, int *vector, int *sizes_v, int *displs_v){ // чтение вектора
    int *temp = NULL;
    if (my_rank == 0){
        printf("Вектор: ");
        temp = calloc(cols, sizeof(int));
        for (int i = 0; i < cols; i++) // вектор
        {
            temp[i] = rand() % 5;
            printf("%d ", temp[i]);
        }
        printf("\n");
    }
    // разбиваем вектор на части для умножения на соответствующие столбцы матрицы
    MPI_Scatterv(temp, sizes_v, displs_v, MPI_INT, vector, sizes_v[my_rank], MPI_INT, 0, MPI_COMM_WORLD);
    if (my_rank == 0){
        free(temp);
    }
}

void input_matrix_cols(int my_rank, int rows, int cols, int *matrix, int *sizes, int *displs){
    int *temp = NULL;
    if (my_rank == 0){
        printf("Матрица: \n");
        temp = calloc(rows * cols, sizeof(int));
        for (int i = 0; i < rows; i++) // матрица
        {
            for (int j = 0; j < cols; j++){
                temp[j * rows + i] = rand() % 5;
                printf("%d ", temp[j * rows + i]); // транспонирование
            }
            printf("\n");
        }
        printf("\n");
    }
    MPI_Scatterv(temp, sizes, displs, MPI_INT, matrix, sizes[my_rank], MPI_INT, 0, MPI_COMM_WORLD);
    if (my_rank == 0){
        free(temp);
    }
}

void mul_cols(int *matrix, int *local_res, int *global_res, int rows, int *vector, int local_cols, int my_rank){
    for (int j = 0; j < local_cols; j++){
        for (int i = 0; i < rows; i++){
            local_res[i] += matrix[j * rows + i] * vector[j];
        }
    }
    MPI_Reduce(local_res, global_res, rows, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);
}


// 3) разбиение по блокам
void input_matrix_blocks(int my_rank, int comm_sz, 
                         int rows, int cols, int block_cols,
                         int *matrix, int *row_sizes, int *row_displs,
                         int *col_sizes, int *col_displs, int *sizes_m, int *displs_m){
    int *output = NULL; // записываем туда результат разбиения на блоки (новую матрицу)
    int *temp = NULL;
    if (my_rank == 0){
        printf("Матрица: \n");
        temp = calloc(rows * cols, sizeof(int));
        output = calloc(rows * cols, sizeof(int));
        for (int i = 0; i < rows; i++) // матрица
        {
            for (int j = 0; j < cols; j++){
                temp[i * cols + j] = rand() % 5;
                printf("%d ", temp[i * cols + j]);
            }
            printf("\n");
        }
        printf("\n");

        for (int k = 0; k < comm_sz; k++){ // проходим по блокам матрицы
            int num_row = k / block_cols; // номер строки блока
            int num_col = k % block_cols; // номер столбца блока 

            int pos = displs_m[k]; // индекс откуда начинается блок

            for (int i = 0; i < row_sizes[num_row]; i++){ // проходимся по элементам текущего блока
                for (int j = 0; j < col_sizes[num_col]; j++){
                    output[pos++] = temp[(row_displs[num_row] + i) * cols + col_displs[num_col] + j]; // запись в output
                }
            }
        }
        free(temp);
    }
    MPI_Scatterv(output, sizes_m, displs_m, MPI_INT, matrix, sizes_m[my_rank], MPI_INT, 0, MPI_COMM_WORLD); // распределяем блоки по процессам
    free(output);
}

void mul_blocks(int *matrix, int *vector, int *local_res, int *global_res, int rows, int local_rows, int local_cols, 
                int start_row, int start_col){
    for (int i = 0; i < local_rows; i++){
        for (int j = 0; j < local_cols; j++){
            local_res[start_row + i] += matrix[i * local_cols + j] * vector[start_col + j];
        }
    }
    MPI_Reduce(local_res, global_res, rows, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);
}


int main(int argc, char** argv){
    if (argc < 2){
        printf("Неверное количество аргументов\n");
        MPI_Finalize();
        return 1;
    }

    char *mode = argv[1];

    int my_rank, comm_sz;
    MPI_Init(&argc, &argv);
    MPI_Comm_size(MPI_COMM_WORLD, &comm_sz);
    MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);

    if (my_rank == 0){
        srand(time(NULL));
    }

    int rows, cols;
    input_dims(my_rank, &rows, &cols); // ввод размеров

    int *global_res = NULL;
    int *vector = NULL;
    int *matrix = NULL;

    if (strcmp(mode, "rows") == 0){
        vector = malloc(cols * sizeof(int));
        input_vec_rows(my_rank, cols, vector); // ввод значений вектора

        int *sizes_v = malloc(comm_sz * sizeof(int)); // кол-во элементов вектора для каждого процесса
        int *displs_v = malloc(comm_sz * sizeof(int)); // смещения частей вектора
        int *sizes_m = malloc(comm_sz * sizeof(int)); // кол-во элементов матрицы для каждого процесса
        int *displs_m = malloc(comm_sz * sizeof(int)); // смещения частей матрицы

        double total_time = 0;

        build_sizes(comm_sz, rows, 1, sizes_v); // для итогового вектора
        build_sizes(comm_sz, rows, cols, sizes_m); // для входящей матрицы
        build_displs(comm_sz, displs_v, sizes_v);
        build_displs(comm_sz, displs_m, sizes_m);

        matrix = malloc(sizes_m[my_rank] * sizeof(int));
        input_matrix_rows(my_rank, rows, cols, matrix, sizes_m, displs_m); // ввод значений матрицы, разбиение всеми процессами

        int *local_res = calloc(sizes_v[my_rank], sizeof(int));

        if (my_rank == 0){
            global_res = malloc(rows * sizeof(int));
        }

        for (int i = 0; i < iterations; i++){
            memset(local_res, 0, sizes_v[my_rank] * sizeof(int));

            MPI_Barrier(MPI_COMM_WORLD);
            double start = MPI_Wtime();

            mul_rows(matrix, local_res, global_res, cols, vector, sizes_v, displs_v, my_rank);

            MPI_Barrier(MPI_COMM_WORLD);
            double end = MPI_Wtime();

            if (my_rank == 0)
            {
                total_time += (end - start);
            }
        }

        if (my_rank == 0){
            printf("Average time = %.10f (sec)\n", total_time / iterations);
        }

        free(sizes_v);
        free(displs_v);
        free(sizes_m);
        free(displs_m);
        free(local_res);
    }
    else if (strcmp(mode, "cols") == 0){
        int *sizes_v = malloc(comm_sz * sizeof(int));
        int *displs_v = malloc(comm_sz * sizeof(int));
        int *sizes_m = malloc(comm_sz * sizeof(int));
        int *displs_m = malloc(comm_sz * sizeof(int));

        double total_time = 0.0;

        build_sizes(comm_sz, cols, 1, sizes_v);
        build_sizes(comm_sz, cols, rows, sizes_m);
        build_displs(comm_sz, displs_v, sizes_v);
        build_displs(comm_sz, displs_m, sizes_m);

        vector = malloc(sizes_v[my_rank] * sizeof(int));
        input_vec_cols(my_rank, cols, vector, sizes_v, displs_v); // ввод значений вектора

        matrix = malloc(sizes_m[my_rank] * sizeof(int));
        input_matrix_cols(my_rank, rows, cols, matrix, sizes_m, displs_m); // ввод значений матрицы

        int *local_res = calloc(rows, sizeof(int));

        if (my_rank == 0){
            global_res = malloc(rows * sizeof(int));
        }

        for (int i = 0; i < iterations; i++){
            memset(local_res, 0, rows * sizeof(int));

            MPI_Barrier(MPI_COMM_WORLD);
            double start = MPI_Wtime();

            mul_cols(matrix, local_res, global_res, rows, vector, sizes_v[my_rank], my_rank);

            MPI_Barrier(MPI_COMM_WORLD);
            double end = MPI_Wtime();

            if (my_rank == 0)
            {
                total_time += (end - start);
            }
        }

        if (my_rank == 0){
            printf("Average time = %.10f (sec)\n", total_time / iterations);
        }

        free(sizes_v);
        free(displs_v);
        free(sizes_m);
        free(displs_m);
        free(local_res);
    }
    else if (strcmp(mode, "blocks") == 0){
        int block_cols = 1;
        double total_time = 0.0;

        for (int i = 1; i <= comm_sz / i; i++){
            if (comm_sz % i == 0){
                block_cols = i; // количество блоков по столбцам
            }
        }
        int block_rows = comm_sz / block_cols; // количество блоков по строкам

        int blocks = my_rank / block_cols;
        int tail = my_rank % block_cols;

        int *row_sizes = malloc(block_rows * sizeof(int));
        int *row_displs = malloc(block_rows * sizeof(int));
        int *col_sizes = malloc(block_cols * sizeof(int));
        int *col_displs = malloc(block_cols * sizeof(int));

        // создаются массивы размеров и смещений по строкам и столбцам блоков
        build_sizes(block_rows, rows, 1, row_sizes);
        build_sizes(block_cols, cols, 1, col_sizes);
        build_displs(block_rows, row_displs, row_sizes);
        build_displs(block_cols, col_displs, col_sizes);

        // размеры локального блока
        int local_rows = row_sizes[blocks];
        int local_cols = col_sizes[tail];

        // начало блока в матрице
        int start_row = row_displs[blocks];
        int start_col = col_displs[tail];

        // размеры и смещения для входящей матрицы
        int *sizes_m = malloc(comm_sz * sizeof(int));
        int *displs_m = malloc(comm_sz * sizeof(int));

        for (int k = 0; k < comm_sz; k++){
            sizes_m[k] = row_sizes[k / block_cols] * col_sizes[k % block_cols];
        }

        build_displs(comm_sz, displs_m, sizes_m);

        vector = malloc(cols * sizeof(int));
        input_vec_rows(my_rank, cols, vector);

        matrix = malloc((sizes_m[my_rank] > 0 ? sizes_m[my_rank] : 1) * sizeof(int));
        input_matrix_blocks(my_rank, comm_sz, rows, cols, block_cols, matrix, row_sizes,
                            row_displs, col_sizes, col_displs, sizes_m, displs_m);

        int *local_res = calloc(rows, sizeof(int));

        if (my_rank == 0){
            global_res = malloc(rows * sizeof(int));
        }

        for (int i = 0; i < iterations; i++){
            memset(local_res, 0, rows * sizeof(int));

            MPI_Barrier(MPI_COMM_WORLD);
            double start = MPI_Wtime();

            mul_blocks(matrix, vector, local_res, global_res, rows, local_rows, local_cols, start_row, start_col);

            MPI_Barrier(MPI_COMM_WORLD);
            double end = MPI_Wtime();

            if (my_rank == 0)
            {
                total_time += (end - start);
            }
        }

        if (my_rank == 0){
            printf("Average time = %.10f (sec)\n", total_time / iterations);
        }

        free(local_res);
        free(row_sizes);
        free(row_displs);
        free(col_sizes);
        free(col_displs);
        free(sizes_m);
        free(displs_m);
    }

    print_vec(my_rank, global_res, rows);

    free(vector);
    free(matrix);
    free(global_res);

    MPI_Finalize();

    return 0;
}