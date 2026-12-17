#include <stdio.h>
#include <mpi.h>
#include <stdlib.h>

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
    int vector_len, rows, cols;
    double *vector = NULL;
    double *matrix = NULL;

    fscanf(input_file, "%d", &vector_len); // длина вектора
    vector = malloc(vector_len * sizeof(double));

    fscanf(input_file, "%d %d", &rows, &cols); // размер матрицы
    matrix = malloc(rows * cols * sizeof(double));

    for (int i = 0; i < vector_len; i++) // вектор
    {
        fscanf(input_file, "%lf ", &vector[i]);
    }
    
    for (int i = 0; i < rows; i++) // матрица
    {
        for (int j = 0; j < cols; j++){
            fscanf(input_file, "%lf ", &matrix[i * cols + j]);
        }
    }

    fclose(input_file);

    // проверка введённых данных
    printf("Длина вектора = %d\n", vector_len);
    printf("Размер матрицы = %d %d\n", rows, cols);
    printf("Вектор: ");
    for (int i = 0; i < vector_len; i++){
        printf("%lf ", vector[i]);
    }
    printf("\n");
    printf("Матрица: ");
    for (int i = 0; i < rows; i++){
        for (int j = 0; j < cols; j++){
            printf("%lf ", matrix[i * cols + j]);
        }
        printf("\n");
    }

    free(vector);
    free(matrix);

    return 0;
}