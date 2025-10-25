#include <stdio.h>
#include <mpi.h>
#include "gestionarConexiones.h"
#include "utilidades.h"
#include "CRUD.h"

void menuPrincipal(void);
void reservarHabitacion(PGconn* conn);
void altaUsuario(PGconn* conn, char* rfc);

int main(int argc, char **argv){
    int w_rank;
    int size;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &w_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    if(w_rank == 0){
        menuPrincipal();
    }else{
        while (1)
        {
            int opc;
            MPI_Bcast(&opc, 1, MPI_INT, 0, MPI_COMM_WORLD);
            if (opc == -1) break;
            if (opc == w_rank){
                char* servicio = "hotel";
                PGconn* conn = obtener_conn(servicio, w_rank);
                if (opc==1){
                    reservarHabitacion(conn);
                }
            } 
        }
        
    }
    MPI_Finalize();

}

void limpiarBuffer(void) {
    while (getchar() != '\n' && !feof(stdin));
}




    void menuPrincipal(void){
        int opc;
    do {
        printf("\n--- MENÚ PRINCIPAL ---\n");
        printf("1. Reservar\n0. Salir\nOpción: ");
        fflush(stdout);
        if (scanf("%d", &opc) != 1) {
            while (getchar() != '\n');
            printf("Opción inválida.\n");
            continue;
        }
        limpiarBuffer();


        if (opc < 0 || opc > 1) {
            printf("Opción inválida.\n");
            continue;
        }
        MPI_Bcast(&opc, 1, MPI_INT, 0, MPI_COMM_WORLD);
   
    }while(opc!=0);
    opc=-1;
    MPI_Bcast(&opc, 1, MPI_INT, 0, MPI_COMM_WORLD);

}

void reservarHabitacion(PGconn* conn){
    char rfc[15];
    int id_cliente;
    char* consulta_usuario = "SELECT rfc FROM cliente WHERE rfc = $1";
    printf("\n--------RESERVAR HABITACION----------");
    printf("\nIngrese el rfc del cliente:");
    fgets(rfc,sizeof(rfc),stdin);
    quitar_salto(rfc);
    const char* args[2] = {rfc, NULL};
    PGresult* res = solo_leer(conn, args, consulta_usuario);
    if (PQresultStatus(res) != PGRES_TUPLES_OK || PQntuples(res) == 0){
        altaUsuario(conn, rfc);
    } else{
        id_cliente=atoi(PQgetvalue(res,0,0));
        printf("\nUsuario encontrado con ID: %d",id_cliente);
        //Funcion en desarrollo
    }
    PQclear(res);
}

void altaUsuario(PGconn* conn, char* rfc){
    char nombre[80];
    char direccion[40];
    char telefono[15];
    printf("\nNombre completo: ");
    fgets(nombre, sizeof(nombre), stdin);
    quitar_salto(nombre);
    printf("\nDirección: ");
    fgets(direccion, sizeof(direccion), stdin);
    quitar_salto(direccion);
    printf("\nNúmero telefónico: ");
    fgets(telefono, sizeof(telefono), stdin);
    quitar_salto(telefono);
    char* insertar_cliente = "INSERT INTO cliente(nombre_completo,rfc,telefono,direccion) VALUES($1,$2,$3,$4)";
    const char* args[5] = {nombre, rfc, telefono, direccion, NULL};
    bool confirmar = f_crud(conn,args,insertar_cliente);
    if (confirmar){
        printf("\nAlta exitosa");
    }
}