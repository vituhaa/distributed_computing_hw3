#include <stdio.h>
#include <mpi.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stddef.h>

const double g = 6.67430e-11;

typedef struct
{
	double mass;
	double radius_list[3];
	double speed_list[3];
} Body;

Body *bodies_list;
int n; // количество тел
double t_end;
double *forces; // size = n * 3, (Fx, Fy, Fz) для каждого тела

double dt = 0.1;
int iteration_count = 10;
FILE *output_csv;

// сила на тело q со стороны тела k
double calc_fqk(double mk, double mq, double r2, double delta)
{
    if (r2 == 0)
    {
        printf("Деление на ноль\n");
        MPI_Abort(MPI_COMM_WORLD, 1); // завершение всех процессов с кодом 1
    }

    double denominator = pow(fabs(r2), 1.5);
    double fqk = g * mq * mk * delta / denominator;

    return fqk;
}

void routine()
{
    int comm_sz;
	int my_rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &comm_sz);

    double* block_forces = malloc(n * 3 * sizeof(double)); // массив сил обрабатываемого процессом блока

    int pairs = n * (n - 1) / 2;
    int start, end;

    int blocks = pairs / comm_sz;
    int tail = pairs % comm_sz;

    start = my_rank * blocks + (my_rank < tail ? my_rank : tail);
    end = start + blocks + (my_rank < tail ? 1 : 0);

    double t = 0.0;

	while (t <= t_end)
    {
        memset(block_forces, 0, n * 3 * sizeof(double));
		
        int id = 0;
		for (int q = 0; q < n; ++q)
        {
			for (int k = q + 1; k < n; ++k, ++id)
            {
				if (id < start || id >= end)
                {
					continue;
				}

				double delta_x = bodies_list[k].radius_list[0] - bodies_list[q].radius_list[0];
				double delta_y = bodies_list[k].radius_list[1] - bodies_list[q].radius_list[1];
				double delta_z = bodies_list[k].radius_list[2] - bodies_list[q].radius_list[2];

				double r2 = pow(delta_x, 2) + pow(delta_y, 2) + pow(delta_z, 2);

				double f_xqk = calc_fqk(bodies_list[k].mass, bodies_list[q].mass, r2, delta_x);
				double f_yqk = calc_fqk(bodies_list[k].mass, bodies_list[q].mass, r2, delta_y);
				double f_zqk = calc_fqk(bodies_list[k].mass, bodies_list[q].mass, r2, delta_z);

				// третий з-н ньютона
				block_forces[3 * q + 0] += f_xqk;
				block_forces[3 * q + 1] += f_yqk;
				block_forces[3 * q + 2] += f_zqk;

				block_forces[3 * k + 0] -= f_xqk;
				block_forces[3 * k + 1] -= f_yqk;
				block_forces[3 * k + 2] -= f_zqk;
			}
		}

        MPI_Allreduce(block_forces, forces, n * 3, MPI_DOUBLE, MPI_SUM, MPI_COMM_WORLD); // сумма всех сил из block_forces записывается в forces и передаётся всем процессам
        
        for (int i = 0; i < n; i++)
        {
            for (int c = 0; c < 3; c++)
            {
                double total_f = forces[i * 3 + c];
                bodies_list[i].radius_list[c] += bodies_list[i].speed_list[c] * dt;
                bodies_list[i].speed_list[c] += (total_f / bodies_list[i].mass) * dt;
            }
        }

        // запись в файл
        // if (my_rank == 0)
        // {
		// 	fprintf(output_csv, "\n%lf", t);
		// 	for (int i = 0; i < n; i++)
        //     {
		// 		fprintf(output_csv, ",%lf,%lf,%lf\n", bodies_list[i].radius_list[0],
		// 			bodies_list[i].radius_list[1], bodies_list[i].radius_list[2]);
		// 	}
		// }

        t += dt;
    }

    free(block_forces);
}

int main(int argc, char** argv)
{
    int comm_sz;
    int my_rank;

    MPI_Init(&argc, &argv);

    MPI_Comm_size(MPI_COMM_WORLD, &comm_sz);
    MPI_Comm_rank(MPI_COMM_WORLD, &my_rank);

    // тип для передачи структуры Body между процессами
    MPI_Datatype body_struct; // название
    int array_of_blocklength[3] = {1, 3, 3}; // массив длин полей структуры
    MPI_Aint array_of_sizes[3] = {offsetof(Body, mass), offsetof(Body, radius_list), offsetof(Body, speed_list)}; // массив смещений относительно начала структуры
    MPI_Datatype array_of_types[3] = {MPI_DOUBLE, MPI_DOUBLE, MPI_DOUBLE}; // массив типов данных полей структуры
    MPI_Type_create_struct(3, array_of_blocklength, array_of_sizes, array_of_types, &body_struct); // создание типа
    MPI_Type_commit(&body_struct); // регистрация типа

    if (argc < 3)
    {
        if (my_rank == 0)
        {
            printf("Invalid argument count\n");
        }
        MPI_Finalize();
		return 1;
    }

    t_end = atof(argv[1]);
    char* file_name = argv[2];
    
    // процесс 0 считывает файл и выделяет память под массив
    if (my_rank == 0)
    {
        FILE* descriptor = fopen(file_name, "r");
	    char bufer[100];
	    int lines_counter = 0; // счётчик сколько строк прочитали
	    int coords_count = 3;

        // считывание данных
        while (fgets(bufer, sizeof(bufer), descriptor))
        {
            if (lines_counter == 0)
            {
                sscanf(bufer, "%d", &n);
                bodies_list = malloc(n * sizeof(Body));
            }
            else
            {
                sscanf(bufer, "%lf %lf %lf %lf %lf %lf %lf", &bodies_list[lines_counter - 1].mass,
                    &bodies_list[lines_counter - 1].radius_list[0], &bodies_list[lines_counter - 1].radius_list[1], &bodies_list[lines_counter - 1].radius_list[2],
                    &bodies_list[lines_counter - 1].speed_list[0], &bodies_list[lines_counter - 1].speed_list[1], &bodies_list[lines_counter - 1].speed_list[2]);
            }

            lines_counter += 1;
	    }

	    fclose(descriptor);
    }
    
    MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if (my_rank != 0)
    {
        bodies_list = malloc(n * sizeof(Body));
    }
    
    MPI_Bcast(bodies_list, n, body_struct, 0, MPI_COMM_WORLD);

    Body* saved_bodies_list = malloc(n * sizeof(Body));
    memcpy(saved_bodies_list, bodies_list, n * sizeof(Body)); // сохраняем копию первоначальных данных

    forces = calloc(n * 3, sizeof(double)); // сразу заполняем нулями итоговый массив сил n тел для процесса

    double total_time = 0.0;

	for (int i = 0; i < iteration_count; i++)
    {
    
        // if (my_rank == 0) 
        // {
        //     printf("\nIteration %d\n", i + 1);

        //     output_csv = fopen("Trajectories.csv", "w");
        //     fprintf(output_csv, "t, ");
        //     for (int j = 0; j < n; j++)
        //     {
        //         fprintf(output_csv, "x%d, y%d, z%d ", j + 1, j + 1, j + 1);
        //     }
        // }

        // сброс forces и bodies_list для новой итерации
        memcpy(bodies_list, saved_bodies_list, n * sizeof(Body));
		memset(forces, 0, n * 3 * sizeof(double));

        MPI_Barrier(MPI_COMM_WORLD); // синхронизируем процессы, чтобы одновременно начать выполнение функции
        double start = MPI_Wtime();
        
        routine();

        MPI_Barrier(MPI_COMM_WORLD); // ждём завершения процессов
        double end = MPI_Wtime();

        if (my_rank == 0)
        {
            total_time += (end - start);
            //printf("Elapsed time = %.5f (sec)\n", end - start);
            //fclose(output_csv);
        }
    }

    if (my_rank == 0)
    {
        //printf("\nAverage time per %d iterations: %lf (sec)\n", iteration_count, total_time / iteration_count);
        printf("%d,%d,%.6f\n", n, comm_sz, total_time / iteration_count);
    }

    free(saved_bodies_list);
    free(forces);
    free(bodies_list);
    MPI_Type_free(&body_struct);
    MPI_Finalize();

    return 0;
}