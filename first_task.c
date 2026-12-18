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
        }
    }
    MPI_Bcast(vector, cols, MPI_INT, 0, MPI_COMM_WORLD);
}

void input_matrix(FILE *input_file, int my_rank, int rows, int cols, double *matrix){
    if (my_rank == 0){
        for (int i = 0; i < rows; i++) // матрица
        {
            for (int j = 0; j < cols; j++){
                fscanf(input_file, "%lf ", &matrix[i * cols + j]);
            }
        }   
    }
    MPI_Bcast(matrix, cols, MPI_INT, 0, MPI_COMM_WORLD);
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

    double *matrix = malloc(rows * cols * sizeof(double));
    input_matrix(input_file, my_rank, rows, cols, matrix);    

    fclose(input_file);

    // проверка введённых данных
    printf("Длина вектора = %d\n", cols);
    printf("Размер матрицы = %d %d\n", rows, cols);
    printf("Вектор: \n");
    for (int i = 0; i < cols; i++){
        printf("%lf ", vector[i]);
    }
    printf("\n");
    printf("Матрица: \n");
    for (int i = 0; i < rows; i++){
        for (int j = 0; j < cols; j++){
            printf("%lf ", matrix[i * cols + j]);
        }
        printf("\n");
    }

    free(vector);
    free(matrix);

    MPI_Finalize();

    return 0;
}