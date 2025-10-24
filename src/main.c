#include <stdio.h>
#include <mpi.h>
#include "gestionarConexiones.h"

int main(int argc, char **argv){
    int w_rank;
    int size;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &w_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    char* servicio = "uacme";
    PGconn* conn = obtener_conn(servicio, w_rank);
    if (PQstatus(conn) == CONNECTION_OK)
    {
        printf("proceso [%d] conectado a %s\n", w_rank, servicio);
    }
    MPI_Finalize();
}
