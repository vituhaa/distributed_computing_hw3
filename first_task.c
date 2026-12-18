#include <stdio.h>
#include <mpi.h>
#include <stdlib.h>

// 1) разбиение по строкам - rаждому процессу достается какое-то количество строк матрицы и весь столбец.
// 2) разбиение по столбцам 
// 3) разбиение по блокам

void input_dims(FILE *input_file, int my_rank, int *rows, int *cols){
    if (my_rank == 0){
        fscanf(input_file, "%d %d", rows, cols); 
    }
    MPI_Bcast(rows, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(cols, 1, MPI_INT, 0, MPI_COMM_WORLD);
}

void input_vec(FILE *input_file, int my_rank, int cols, double *vector){
    if (my_rank == 0){
        for (int i = 0; i < cols; i++) // вектор
        {
            fscanf(input_file, "%lf ", &vector[i]);
            // printf("vector[%d] = %lf ", i, vector[i]);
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

void input_matrix_str(FILE *input_file, int my_rank, int rows, int cols, double *matrix, int *sizes, int *displs){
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

void mul(double *matrix, double *local_res, double *global_res, int cols, double *vector, int *sizes, int *displs, int my_rank){
    for (int i = 0; i < sizes[my_rank]; i++){
        for (int j = 0; j < cols; j++){
            local_res[i] += matrix[i * cols + j] * vector[j];
        }
        // if (my_rank == 0){
        //     printf("result = %lf ", local_res);
        // }
    }
    MPI_Gatherv(local_res, sizes[my_rank], MPI_DOUBLE, global_res, sizes, displs, MPI_DOUBLE, 0, MPI_COMM_WORLD);
}

void print_vec(int my_rank, double *vector, int cols){
    if (my_rank == 0){
        printf("Result = ");
        for (int i = 0; i < cols; i++){
            printf("%lf ", vector[i]);
        }
        printf("\n");
    }
}

int main(int argc, char** argv){
    if (argc < 2){
        printf("Неверное количество аргументов\n");
        return 1;
    }

    char* file_name = argv[1];

    // в файле - длина вектора, размер матрицы, вектор, матрица
    FILE* input_file = fopen(file_name, "r");
    if (!input_file){
        printf("Файл не открылся\n");
        return 1;
    }

    int my_rank, comm_sz;
    MPI_Init(NULL, NULL);
    MPI_Comm_size(MPI_COMM_WORLD, &comm_sz);
    MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);

    int rows, cols;
    input_dims(input_file, my_rank, &rows, &cols); 

    double *vector = malloc(cols * sizeof(double));
    input_vec(input_file, my_rank, cols, vector);

    int *sizes_v = malloc(comm_sz * sizeof(int));
    int *displs_v = malloc(comm_sz * sizeof(int));
    int *sizes_m = malloc(comm_sz * sizeof(int));
    int *displs_m = malloc(comm_sz * sizeof(int));

    build_sizes(comm_sz, rows, 1, sizes_v);
    build_sizes(comm_sz, rows, cols, sizes_m);
    build_displs(comm_sz, displs_v, sizes_v);
    build_displs(comm_sz, displs_m, sizes_m);

    double *matrix = malloc(rows / comm_sz * cols * sizeof(double));
    input_matrix_str(input_file, my_rank, rows, cols, matrix, sizes_m, displs_m);    
    double *local_res = calloc(rows / comm_sz, sizeof(double));
    double *global_res = NULL;

    if (my_rank == 0){
        global_res = malloc(rows * sizeof(double));
        mul(matrix, local_res, global_res, cols, vector, sizes_v, displs_v, my_rank);
    }

    fclose(input_file);

    // проверка введённых данных
    printf("Длина вектора = %d\n", cols);
    printf("Размер матрицы = %d %d\n", rows, cols);
    printf("Вектор: \n");
    for (int i = 0; i < cols; i++){
        printf("%lf ", vector[i]);
    }
    printf("\n");
    printf("Матрица: \n ");
    for (int i = 0; i < rows; i++){
        for (int j = 0; j < cols; j++){
            printf("%lf ", matrix[i * cols + j]);
        }
        printf("\n");
    }

    print_vec(my_rank, global_res, rows);

    free(vector);
    free(matrix);

    MPI_Finalize();

    return 0;
}