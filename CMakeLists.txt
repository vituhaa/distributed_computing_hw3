cmake_minimum_required(VERSION 3.10)
project(HW3 C)

find_package(MPI REQUIRED)

add_executable(first_task first_task.c)

target_link_libraries(first_task ${MPI_C_LIBRARIES})
target_include_directories(first_task PRIVATE ${MPI_C_INCLUDE_DIRS})
