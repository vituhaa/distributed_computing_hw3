#include <stdio.h>
#include <mpi.h>
#include <stdlib.h>
#include <string.h>

// 1) разбиение по строкам - rаждому процессу достается какое-то количество строк матрицы и весь столбец.
void input_dims(FILE *input_file, int my_rank, int *rows, int *cols){
    if (my_rank == 0){
        fscanf(input_file, "%d %d", rows, cols); 
    }
    MPI_Bcast(rows, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(cols, 1, MPI_INT, 0, MPI_COMM_WORLD);
}

void input_vec_rows(FILE *input_file, int my_rank, int cols, double *vector){
    if (my_rank == 0){
        for (int i = 0; i < cols; i++) // вектор
        {
            fscanf(input_file, "%lf ", &vector[i]);
        }
    }
    MPI_Bcast(vector, cols, MPI_DOUBLE, 0, MPI_COMM_WORLD);
}

void build_sizes(int comm_sz, int rows, int cols, int *sizes){
    for (int i = 0; i < comm_sz; i++){
        sizes[i] = rows / comm_sz;
        if (i < rows % comm_sz){
            sizes[i]++;
        }
        sizes[i] *= cols;
    }
}

void build_displs(int comm_sz , int *displs , int *sizes){
    displs[0] = 0;
    for (int i = 1; i < comm_sz; i++){
        displs[i] = displs[i - 1] + sizes[i - 1];
    }
}

void input_matrix_rows(FILE *input_file, int my_rank, int rows, int cols, double *matrix, int *sizes, int *displs){
    double *temp = NULL;
    if (my_rank == 0){
        temp = calloc(rows * cols, sizeof(double));
        for (int i = 0; i < rows; i++) // матрица
        {
            for (int j = 0; j < cols; j++){
                fscanf(input_file, "%lf ", &temp[i * cols + j]);
            }
        }
        
    }
    MPI_Scatterv(temp, sizes, displs, MPI_DOUBLE, matrix, sizes[my_rank], MPI_DOUBLE, 0, MPI_COMM_WORLD);
    if (my_rank == 0){
        free(temp);
    }
}

void mul_rows(double *matrix, double *local_res, double *global_res, int cols, double *vector, int *sizes, int *displs, int my_rank){
    for (int i = 0; i < sizes[my_rank]; i++){
        for (int j = 0; j < cols; j++){
            local_res[i] += matrix[i * cols + j] * vector[j];
        }
    }
    MPI_Gatherv(local_res, sizes[my_rank], MPI_DOUBLE, global_res, sizes, displs, MPI_DOUBLE, 0, MPI_COMM_WORLD);
}

void print_vec(int my_rank, double *vector, int cols){
    if (my_rank == 0){
        printf("Result = "); // вывод результата
        for (int i = 0; i < cols; i++){
            printf("%lf ", vector[i]);
        }
        printf("\n");
    }
}

// 2) разбиение по столбцам
void input_vec_cols(FILE *input_file, int my_rank, int cols, double *vector, int *sizes_v, int *displs_v){ // чтение вектора
    double *temp = NULL;
    if (my_rank == 0){
        temp = calloc(cols, sizeof(double));
        for (int i = 0; i < cols; i++) // вектор
        {
            fscanf(input_file, "%lf ", &temp[i]);
        }
    }
    MPI_Scatterv(temp, sizes_v, displs_v, MPI_DOUBLE, vector, sizes_v[my_rank], MPI_DOUBLE, 0, MPI_COMM_WORLD);
    if (my_rank == 0){
        free(temp);
    }
}

void input_matrix_cols(FILE *input_file, int my_rank, int rows, int cols, double *matrix, int *sizes, int *displs){
    double *temp = NULL;
    if (my_rank == 0){
        temp = calloc(rows * cols, sizeof(double));
        for (int i = 0; i < rows; i++) // матрица
        {
            for (int j = 0; j < cols; j++){
                fscanf(input_file, "%lf ", &temp[j * rows + i]);
            }
        }
    }
    MPI_Scatterv(temp, sizes, displs, MPI_DOUBLE, matrix, sizes[my_rank], MPI_DOUBLE, 0, MPI_COMM_WORLD);
    if (my_rank == 0){
        free(temp);
    }
}

void mul_cols(double *matrix, double *local_res, double *global_res, int rows, double *vector_local, int local_cols, int my_rank){
    for (int j = 0; j < local_cols; j++){
        double v = vector_local[j];
        for (int i = 0; i < rows; i++){
            local_res[i] += matrix[j * rows + i] * v;
        }
    }
    MPI_Reduce(local_res, global_res, rows, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
}


// 3) разбиение по блокам

int main(int argc, char** argv){
    if (argc < 3){
        printf("Неверное количество аргументов\n");
        MPI_Finalize();
        return 1;
    }

    char *file_name = argv[1];
    char *mode = argv[2];

    int my_rank, comm_sz;
    MPI_Init(NULL, NULL);
    MPI_Comm_size(MPI_COMM_WORLD, &comm_sz);
    MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);

    // в файле - длина вектора, размер матрицы, вектор, матрица
    FILE* input_file = NULL;
    int f = 1;
    if (my_rank == 0){
        input_file = fopen(file_name, "r");
        if (!input_file){
            printf("Файл не открылся\n");
            f = 0;
        }  
    } 

    MPI_Bcast(&f, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if (!f){
        MPI_Finalize();
        return 1;
    }

    int rows, cols;
    input_dims(input_file, my_rank, &rows, &cols); // ввод размеров

    double *global_res = NULL;
    double *vector = NULL;
    double *matrix = NULL;

    if (strcmp(mode, "rows") == 0){
        vector = malloc(cols * sizeof(double));
        input_vec_rows(input_file, my_rank, cols, vector); // ввод значений вектора

        int *sizes_v = malloc(comm_sz * sizeof(int));
        int *displs_v = malloc(comm_sz * sizeof(int));
        int *sizes_m = malloc(comm_sz * sizeof(int));
        int *displs_m = malloc(comm_sz * sizeof(int));

        build_sizes(comm_sz, rows, 1, sizes_v);
        build_sizes(comm_sz, rows, cols, sizes_m);
        build_displs(comm_sz, displs_v, sizes_v);
        build_displs(comm_sz, displs_m, sizes_m);

        matrix = malloc(sizes_m[my_rank] * sizeof(double));
        input_matrix_rows(input_file, my_rank, rows, cols, matrix, sizes_m, displs_m); // ввод значений матрицы

        double *local_res = calloc(sizes_v[my_rank], sizeof(double));

        if (my_rank == 0){
            global_res = malloc(rows * sizeof(double));
        }
        mul_rows(matrix, local_res, global_res, cols, vector, sizes_v, displs_v, my_rank);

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

        build_sizes(comm_sz, cols, 1, sizes_v);
        build_sizes(comm_sz, cols, rows, sizes_m);
        build_displs(comm_sz, displs_v, sizes_v);
        build_displs(comm_sz, displs_m, sizes_m);

        vector = malloc(sizes_v[my_rank] * sizeof(double));
        input_vec_cols(input_file, my_rank, cols, vector, sizes_v, displs_v); // ввод значений вектора

        matrix = malloc(sizes_m[my_rank] * sizeof(double));
        input_matrix_cols(input_file, my_rank, rows, cols, matrix, sizes_m, displs_m); // ввод значений матрицы

        double *local_res = calloc(rows, sizeof(double));

        if (my_rank == 0){
            global_res = malloc(rows * sizeof(double));
        }
        mul_cols(matrix, local_res, global_res, rows, vector, sizes_v[my_rank], my_rank);

        free(sizes_v);
        free(displs_v);
        free(sizes_m);
        free(displs_m);
        free(local_res);
    }
    else if (strcmp(mode, "blocks") == 0){
        printf("пока не сделано\n");
        MPI_Finalize();
        return 1;
    }

    if (my_rank == 0){
        fclose(input_file);
    }

    // проверка введённых данных
    if (my_rank == 0){
        printf("Длина вектора = %d\n", cols);
        printf("Размер матрицы = %d %d\n", rows, cols);
    }

    print_vec(my_rank, global_res, rows);

    free(vector);
    free(matrix);
    free(global_res);

    MPI_Finalize();

    return 0;
}