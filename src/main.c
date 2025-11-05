#include <stdio.h>
#include <mpi.h>
#include "gestionarConexiones.h"
#include "utilidades.h"
#include "CRUD.h"
#include "definir_datos.h"

//definición de códigos de comunicación
//añadir más de ser necesario, porfa úsenlos para hacer más claro el flujo de la ejecución
#define SIN_RESULTADO -100
#define TAREA_FINALIZADA 99
#define CLIENTE_EXISTE  100
#define ENVIA_DATOS 101
#define ESPACIO_IMPRESION 102
#define CODIGO_FINALIZACION -1

//definicion de las funciones
int menuPrincipal(void);
int menuReservaciones(void);
int menuHabitaciones(void);
void reservarHabitacion(MPI_Datatype MPI_CLIENTE, MPI_Datatype MPI_RESERVACION);
void capturaDatosUsuario(cliente _cliente, MPI_Datatype MPI_CLIENTE);
void limpiarBuffer(void);

int main(int argc, char **argv){
    int w_rank;
    int size;
    cliente carga_cliente;
    reservacion carga_reservacion;
    MPI_Datatype MPI_CLIENTE;//Tipo de dato del cliente
    MPI_Datatype MPI_RESERVACION;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &w_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    cargar_struct_cliente(&MPI_CLIENTE,&carga_cliente);//cargar el struct cliente en el ambiente paralelo
    cargar_struct_reservacion(&MPI_RESERVACION, &carga_reservacion);
    if(w_rank == 0){
        int mainOpc;
        while (true)
        {
            mainOpc = menuPrincipal();
            MPI_Bcast(&mainOpc,1,MPI_INT,0,MPI_COMM_WORLD);
            if (mainOpc == 4){
                printf("Seguro que desea Salir?(s/n)\n: ");
                int c = getchar();
                limpiarBuffer();
                if(c == 's') break;
            }
            //añadan los demás casos de menú al switch-case porfawe
            switch (mainOpc)
            {
            case 1:{
                int opc;
                while (true)
                {
                    opc = menuReservaciones();
                    MPI_Bcast(&opc, 1, MPI_INT, 0, MPI_COMM_WORLD);
                    if (opc == 5) break;
                    if (opc == 1) reservarHabitacion(MPI_CLIENTE, MPI_RESERVACION);
                }
            }
                break;
            default:
                break;
            }
        }
        mainOpc = CODIGO_FINALIZACION;
        MPI_Bcast(&mainOpc, 1, MPI_INT , 0, MPI_COMM_WORLD);
        //menuReservaciones(MPI_CLIENTE);
    }else{
        while (true)
        {
            int mainOpc;
            MPI_Bcast(&mainOpc, 1, MPI_INT, 0, MPI_COMM_WORLD);
            if (mainOpc == CODIGO_FINALIZACION) break;
            switch (mainOpc)
            {
            case 1:{
            //uso switch-case con llaves para mantener controlado el alcance de mis variables, es por comodidad
            int opc;
            while (true){
                MPI_Bcast(&opc, 1, MPI_INT, 0, MPI_COMM_WORLD);
                if (opc == 5) break;
                if (opc == w_rank){
                    char* servicio = "hotel";
                    PGconn* conn = obtener_conn(servicio, w_rank);
                    if (opc==1){
                        int confirmar_operacion = 0;
                        cliente _cliente;
                        reservacion _reservacion;
                        char* insertar_cliente = "INSERT INTO cliente(rfc,nombre_completo,telefono,direccion) VALUES($1,$2,$3,$4)";
                        MPI_Recv(&_cliente, 1, MPI_CLIENTE,0,CLIENTE_EXISTE,MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                        char* consulta_usuario = "SELECT * FROM cliente WHERE rfc = $1";
                        const char* args[2] = {_cliente.rfc, NULL}; //arreglo para consulta
                        PGresult* res = solo_leer(conn, args, consulta_usuario); //esta consulta la vamos a poner en un núcleo aparte, de mientras aquí está bien
                        if (PQresultStatus(res) == PGRES_TUPLES_OK && PQntuples(res) != 0){//si el cliente se encuentra le asignamos el id
                        confirmar_operacion = 1;
                        }
                        MPI_Send(&confirmar_operacion, 1, MPI_INT, 0, CLIENTE_EXISTE, MPI_COMM_WORLD);
                        PQclear(res);
                        if (!confirmar_operacion)
                        {
                            MPI_Recv(&_cliente, 1, MPI_CLIENTE,0,ENVIA_DATOS,MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                            const char* args[5] = { _cliente.rfc,_cliente.nombre,_cliente.telefono,_cliente.direccion, NULL};
                            bool confirma = f_crud(conn,args,insertar_cliente);
                            confirmar_operacion = confirma?1:0;
                            }
                        MPI_Send(&confirmar_operacion, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                        confirmar_operacion = 0;
                        MPI_Recv(&_reservacion, 1, MPI_RESERVACION, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                        int comodin;
                        MPI_Recv(&comodin, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                        char* consulta_habitaciones = "SELECT T.nombre_tipo, "
                                                        "T.costo, STRING_AGG(H.numero_habitacion::text, ', ' ORDER BY H.numero_habitacion) AS habitaciones_disponibles "
                                                        "FROM Habitacion H "
                                                        "JOIN TipoHabitacion T ON H.id_tipo = T.id_tipo "
                                                        "WHERE H.estado = 'disponible' "
                                                        "GROUP BY T.id_tipo, T.nombre_tipo, T.costo  "
                                                        "ORDER BY T.costo; ";
                        PGresult* resultado = solo_leer(conn,NULL,consulta_habitaciones);
                        imprimir_resultados(resultado);
                        MPI_Send(&comodin, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD);
                        char* obtener_idres = "SELECT (COALESCE(MAX(id_reservacion), 0) + 1) FROM reservacion";
                        PGresult* res_id = solo_leer(conn, NULL, obtener_idres);
                        _reservacion.id = -1;
                        if (res_id != NULL)
                        {
                            _reservacion.id = atoi(PQgetvalue(res_id,0,0));
                        }
                        char habitaciones[100];
                        char pg_array_string[128]; 

                        const char coma = ',';
                        char* checkPoint;

                        MPI_Recv(&habitaciones, 100, MPI_CHAR, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                        quitar_espacios(habitaciones); 
                        strcpy(pg_array_string, "{");
                        bool es_el_primero = true;
                        char* token = __strtok_r(habitaciones, &coma, &checkPoint);

                        while (token != NULL)
                        {
                            if (es_entero_valido(token)) {
                                
                                if (!es_el_primero) {
                                    strcat(pg_array_string, ",");
                                }
                                strcat(pg_array_string, token);
                                
                                es_el_primero = false;
                            } 
                            
                            token = __strtok_r(NULL, &coma, &checkPoint);
                        }
                        strcat(pg_array_string, "}");

                        if (_reservacion.id != -1 && !es_el_primero)
                        {
                            char* in_reservacion = "INSERT INTO reservacion(id_reservacion,fecha_llegada,fecha_salida,rfc_cliente) VALUES($1,$2,$3,$4)";
                            const char* args_res[5] = {entero_a_cadena(_reservacion.id),_reservacion.fecha_llegada,_reservacion.fecha_salida,_reservacion.cliente};
                            bool confirma = f_crud(conn,args_res,in_reservacion);
                            confirmar_operacion = confirma?1:0;
                        }
                        if (confirmar_operacion)
                        {
                            char* func_lote = "SELECT insertar_lote_habitaciones($1, $2)";
                            const char* args_lote[3] = {entero_a_cadena(_reservacion.id), pg_array_string};
                            bool confirma = f_crud(conn,args_lote,func_lote);
                            confirmar_operacion = confirma?1:0;
                        }
                        MPI_Send(&confirmar_operacion, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);                       
                        }
                    }     
                }
                break;
            }
            default:
                break;
            }
        }
        
    }
    MPI_Finalize();

}

void limpiarBuffer(void) {
    while (getchar() != '\n' && !feof(stdin));
}

int menuReservaciones(void){
    int opc = 5;
    printf("\n");
    printf("\n");
    printf("--------MENU RESERVACIONES----------");
    printf("\n");
    printf("1. Reservar\n2. Consultar\n3. Modificar\n4. Cancelar\n5. Salir\n: ");
    scanf("%i", &opc);
    limpiarBuffer();
    return opc;

}
 //Menu para reservar
void reservarHabitacion(MPI_Datatype MPI_CLIENTE, MPI_Datatype MPI_RESERVACION){
    int confirmar_operacion;
    int comodin = 1;
    cliente clienteX;
    reservacion reservacionX;
    char habitaciones[100];
    printf("\n");
    printf("\n");
    printf("--------RESERVAR HABITACION----------");
    printf("\n");
    printf("\n");
    printf("Ingrese el rfc del cliente:\n");
    fgets(clienteX.rfc,sizeof(clienteX.rfc),stdin);
    quitar_salto(clienteX.rfc);
    MPI_Send(&clienteX, 1, MPI_CLIENTE, 1, CLIENTE_EXISTE, MPI_COMM_WORLD);
    MPI_Recv(&confirmar_operacion, 1, MPI_INT,1,CLIENTE_EXISTE,MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    if (confirmar_operacion == 0){//si el cliente no se encuentra hay que registrarlo
        capturaDatosUsuario(clienteX, MPI_CLIENTE);
    }
    MPI_Recv(&confirmar_operacion, 1, MPI_INT, 1, TAREA_FINALIZADA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    if (confirmar_operacion)
    {
        printf("\n");
        printf("RFC: %s", clienteX.rfc);
        strcpy(reservacionX.cliente, clienteX.rfc);
        printf("\n");
        printf("\n");
        printf("Ingrese la fecha de llegada (AAAA-MM-DD):\n ");
        fgets(reservacionX.fecha_llegada,sizeof(reservacionX.fecha_llegada),stdin);
        quitar_salto(reservacionX.fecha_llegada);
        printf("\n");
        printf("Ingrese la fecha de desalojo (AAAA-MM-DD):\n ");
        fgets(reservacionX.fecha_salida,sizeof(reservacionX.fecha_salida),stdin);
        quitar_salto(reservacionX.fecha_salida);
        printf("\n");
        MPI_Send(&reservacionX, 1, MPI_RESERVACION, 1, ENVIA_DATOS, MPI_COMM_WORLD);
        MPI_Send(&comodin, 1, MPI_INT, 1, ESPACIO_IMPRESION, MPI_COMM_WORLD);
        MPI_Recv(&comodin, 1, MPI_INT, 1, ESPACIO_IMPRESION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        printf("\n");
        printf("Ingrese las habitaciones separadas por comas (ej. 102,105 ...)");
        printf("\n");
        printf(": ");
        fgets(habitaciones,sizeof(habitaciones),stdin);
        quitar_salto(habitaciones);
        MPI_Send(&habitaciones, 100, MPI_CHAR, 1, ENVIA_DATOS,MPI_COMM_WORLD);
        MPI_Recv(&confirmar_operacion, 1, MPI_INT,1,TAREA_FINALIZADA,MPI_COMM_WORLD,MPI_STATUS_IGNORE);
    }
}
//recepcion de datos para registro del cliente
void capturaDatosUsuario(cliente _cliente, MPI_Datatype MPI_CLIENTE){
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
    MPI_Send(&_cliente, 1, MPI_CLIENTE, 1, ENVIA_DATOS, MPI_COMM_WORLD);
}

int menuPrincipal(void){
    int opc = 4;
    printf("\n-------- MENÚ PRINCIPAL ----------");
    printf("\n");
    printf("\n");
    printf("\n1.Reservaciones\n2.Gestionar Estancia\n3.Reportes\n4.Salir\n: ");
    printf("\n");
    scanf("%i", &opc);
    limpiarBuffer();
    return opc;
}