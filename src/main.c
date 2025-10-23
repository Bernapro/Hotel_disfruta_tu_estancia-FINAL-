#include <stdio.h>
#include <mpi.h>

int main(int argc, char **argv){
    int w_rank;
    int size;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &w_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Finalize();
}
