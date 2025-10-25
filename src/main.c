#include <stdio.h>
#include <mpi.h>
#include "gestionarConexiones.h"
#include "utilidades.h"
#include "CRUD.h"
#include "definir_datos.h"

void menuPrincipal(PGconn* conn, MPI_Datatype MPI_CLIENTE);
void reservarHabitacion(PGconn* conn, MPI_Datatype MPI_CLIENTE);
void datosUsuario(cliente _cliente, MPI_Datatype MPI_CLIENTE);

int main(int argc, char **argv){
    int w_rank;
    int size;
    cliente carga_cliente;
    MPI_Datatype MPI_CLIENTE;//Tipo de dato del cliente

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &w_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    cargar_struct_cliente(&MPI_CLIENTE,&carga_cliente);//cargar el struct cliente en el ambiente paralelo
    if(w_rank == 0){
        char* servicio = "hotel";
        PGconn* conn = obtener_conn(servicio, w_rank);
        menuPrincipal(conn, MPI_CLIENTE);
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
                    cliente _cliente;
                    MPI_Recv(&_cliente, 1, MPI_CLIENTE,0,0,MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                    char* insertar_cliente = "INSERT INTO cliente(nombre_completo,rfc,telefono,direccion) VALUES($1,$2,$3,$4)";
                    const char* args[5] = {_cliente.nombre, _cliente.rfc, _cliente.telefono, _cliente.direccion, NULL};
                    bool confirmar = f_crud(conn,args,insertar_cliente);
                    if (confirmar){
                        printf("\nAlta exitosa");
                    }
                }
            } 
        }
        
    }
    MPI_Finalize();

}

void limpiarBuffer(void) {
    while (getchar() != '\n' && !feof(stdin));
}




    void menuPrincipal(PGconn* conn, MPI_Datatype MPI_CLIENTE){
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
        if (opc == 1)
        {
            reservarHabitacion(conn, MPI_CLIENTE);
        }
        
   
    }while(opc!=0);
    opc=-1;
    MPI_Bcast(&opc, 1, MPI_INT, 0, MPI_COMM_WORLD);

}
 //Menu para reservar
void reservarHabitacion(PGconn* conn, MPI_Datatype MPI_CLIENTE){
    cliente clienteX;
    char* consulta_usuario = "SELECT id_cliente FROM cliente WHERE rfc = $1";
    printf("\n");
    printf("--------RESERVAR HABITACION----------");
    printf("\n");
    printf("Ingrese el rfc del cliente:\n");
    fgets(clienteX.rfc,sizeof(clienteX.rfc),stdin);
    quitar_salto(clienteX.rfc);
    const char* args[2] = {clienteX.rfc, NULL}; //arreglo para consulta
    PGresult* res = solo_leer(conn, args, consulta_usuario); //esta consulta la vamos a poner en un núcleo aparte, de mientras aquí está bien
    if (PQresultStatus(res) != PGRES_TUPLES_OK || PQntuples(res) == 0){//si el cliente no se encuentra hay que registrarlo
        datosUsuario(clienteX, MPI_CLIENTE);
    } else{
        clienteX.id =atoi(PQgetvalue(res,0,0)); //mostrar id
        printf("\nUsuario encontrado con ID: %d",clienteX.id);
        //Funcion en desarrollo
    }
    PQclear(res);
}
//recepcion de datos para registro del cliente
void datosUsuario(cliente _cliente, MPI_Datatype MPI_CLIENTE){
    printf("\n");
    printf("Nombre completo:\n");
    fgets(_cliente.nombre, sizeof(_cliente.nombre), stdin);
    quitar_salto(_cliente.nombre);
    printf("\n");
    printf("Dirección:\n");
    fgets(_cliente.direccion, sizeof(_cliente.direccion), stdin);
    quitar_salto(_cliente.direccion);
    printf("\n");
    printf("Número telefónico:\n");
    fgets(_cliente.telefono, sizeof(_cliente.telefono), stdin);
    quitar_salto(_cliente.telefono);
    MPI_Send(&_cliente, 1, MPI_CLIENTE, 1, 0, MPI_COMM_WORLD);
}