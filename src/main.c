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
#define CONFIRMACION 100
#define CLIENTE_EXISTE  101
#define ENVIA_DATOS 102
#define ESPACIO_IMPRESION 103
#define CODIGO_FINALIZACION -1

//definicion de las funciones
int menuPrincipal(void);
int menuReservaciones(void);
int menuHabitaciones(void);
int menuConsultasReservaciones(void);
void cancelarReservacion(void);
void consultarReservaciones(MPI_Datatype MPI_RESERVACION);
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
            if (mainOpc == 4){
                printf("Seguro que desea Salir?(s/n)\n: ");
                int c = getchar();
                limpiarBuffer();
                if(c == 's') break;
            }else{
                MPI_Bcast(&mainOpc,1,MPI_INT,0,MPI_COMM_WORLD);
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
                    if (opc == 4) break;
                    if (opc == 1) reservarHabitacion(MPI_CLIENTE, MPI_RESERVACION);
                    if (opc == 2) consultarReservaciones(MPI_RESERVACION);
                    if (opc == 3) cancelarReservacion();
                }
                break;
            }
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
                if (opc == 4) break;
                if (opc == w_rank){
                    char consulta_resv_const[] = "SELECT R.id_reservacion, R.fecha_reserva, R.hora_reserva, "
                    "R.fecha_llegada, R.fecha_salida, R.rfc_cliente, STRING_AGG(DR.numero_habitacion::text, ',' ORDER BY DR.numero_habitacion) AS habitaciones_reservadas "
                    "FROM reservacion R " 
                    "JOIN detalle_reservacion DR ON R.id_reservacion = DR.id_reservacion "; 
                    char clausula_ordenamiento[] = "GROUP BY R.id_reservacion ORDER BY R.id_reservacion ";
                    char caso_rfc[] = "WHERE R.rfc_cliente = $1 ";
                    char caso_id[] = "WHERE R.id_reservacion = $1 ";
                    char caso_rango[] = "WHERE R.fecha_reserva BETWEEN $1 AND $2 ";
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
                        }else if (opc == 2){
                            const char* casos[3] = {caso_id,caso_rfc,caso_rango};
                            int tam_relativo = snprintf(NULL,0,"%s%s",consulta_resv_const,clausula_ordenamiento); 
                            int opc;
                            while (true)
                            { 
                                reservacion reserva;
                                MPI_Recv(&opc, 1, MPI_INT, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                if (opc == 4) break;
                                int tam_total = snprintf(NULL,0,"%s",casos[opc-1]) + tam_relativo + 1;
                                char consulta_resv_compl[tam_total];
                                char *arg_rel[3];
                                arg_rel[2] = NULL;
                                MPI_Recv(&reserva, 1, MPI_RESERVACION, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                if (opc == 1)
                                {
                                    snprintf(consulta_resv_compl, sizeof(consulta_resv_compl), "%s%s%s", consulta_resv_const, caso_id, clausula_ordenamiento);
                                    arg_rel[0] = entero_a_cadena(reserva.id);
                                    arg_rel[1] = NULL;
                                }else if(opc == 2){
                                    snprintf(consulta_resv_compl, sizeof(consulta_resv_compl), "%s%s%s", consulta_resv_const, caso_rfc, clausula_ordenamiento);
                                    arg_rel[0] = reserva.cliente;
                                    arg_rel[1] = NULL;
                                }else if(opc == 3){
                                    snprintf(consulta_resv_compl, sizeof(consulta_resv_compl), "%s%s%s", consulta_resv_const, caso_rango, clausula_ordenamiento);
                                    arg_rel[0] = reserva.fecha_llegada;
                                    arg_rel[1] = reserva.fecha_salida;
                                }
                                const char* args[3] = {arg_rel[0], arg_rel[1], arg_rel[2]};
                                PGresult* res = solo_leer(conn, args, consulta_resv_compl);
                                int confirma = 0;
                                if (res != NULL)
                                {
                                    imprimir_resultados(res);
                                    confirma = 1;
                                }
                                MPI_Send(&confirma, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                            }                            
                        } else if(opc == 3){
                            int confirma = 0;
                            char rfc[15];
                            char eliminar_resrv[] = "INSERT INTO cancelacion(id_reservacion) VALUES($1)"; 
                            MPI_Recv(&rfc, 15, MPI_CHAR, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                            int tam = snprintf(NULL,0,"%s%s%s",consulta_resv_const,caso_rfc,clausula_ordenamiento); 
                            char consulta[tam + 1];
                            snprintf(consulta, sizeof(consulta), "%s%s%s", consulta_resv_const, caso_rfc, clausula_ordenamiento);
                            const char* args[2] = {rfc,NULL};
                            PGresult* res = solo_leer(conn, args, consulta);
                            if (res != NULL)
                            {
                                confirma = 1;
                                imprimir_resultados(res);

                            }
                            MPI_Send(&confirma, 1, MPI_INT, 0, CONFIRMACION, MPI_COMM_WORLD);
                            if (confirma)
                            {
                                int id;
                                MPI_Recv(&id, 1, MPI_INT, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                const char* args[] = {entero_a_cadena(id), NULL};
                                bool op_exitosa = f_crud(conn, args, eliminar_resrv);
                                if (!op_exitosa)
                                {
                                    confirma = 0;
                                }
                                
                            }
                            MPI_Send(&confirma, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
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
    printf("1. Reservar\n2. Consultar\n3. Cancelar\n4. Salir\n: ");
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
    scanf("%d",&opc);
    limpiarBuffer();
    return opc;
}

void consultarReservaciones(MPI_Datatype MPI_RESERVACION){
    int opc;
    int confirmacion;
    reservacion reserva;
    printf("\n");
    while (true)
    {
        opc = menuConsultasReservaciones();
        MPI_Send(&opc,1,MPI_INT,2,ENVIA_DATOS,MPI_COMM_WORLD);
        if (opc == 4) break;
        if (opc == 1)
        {
            printf("\nIngrese el ID de reservación: \n");
            scanf("%i",&reserva.id);
        }else if (opc == 2){
            limpiarBuffer();
            printf("\nIngrese el RFC: \n");
            fgets(reserva.cliente, sizeof(reserva.cliente), stdin);
            quitar_salto(reserva.cliente);
        }else if (opc == 3){
            limpiarBuffer();
            printf("\nIngrese inicio de intervalo (AAAA-MM-DD): \n");
            fgets(reserva.fecha_llegada, sizeof(reserva.fecha_llegada), stdin);
            quitar_salto(reserva.fecha_llegada);
            printf("\nIngrese final de intervalo (AAAA-MM-DD): \n");
            fgets(reserva.fecha_salida, sizeof(reserva.fecha_salida), stdin);
            quitar_salto(reserva.fecha_salida);
        }
        MPI_Send(&reserva, 1, MPI_RESERVACION, 2, ENVIA_DATOS, MPI_COMM_WORLD);
        MPI_Recv(&confirmacion, 1, MPI_INT, 2, TAREA_FINALIZADA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
}

int menuConsultasReservaciones(void){
    int opc = -1;
    printf("\n");
    printf("-------- CONSULTAR RESERVACIONES ----------");
    printf("\n");
    printf("1. Por ID \n2. Por cliente\n3. Por rango de fecha\n4. Atrás\n:");
    scanf("%i",&opc);
    return opc;
}

void cancelarReservacion(void){
    char rfc[15];
    int id;
    int confirma;
    printf("\n");
    printf("-------- CANCELAR RESERVACIONES ----------");
    printf("\n");
    printf("Ingrese RFC: \n");
    fgets(rfc,sizeof(rfc),stdin);
    quitar_salto(rfc);
    MPI_Send(&rfc, 15, MPI_CHAR, 3, ENVIA_DATOS, MPI_COMM_WORLD);
    MPI_Recv(&confirma, 1, MPI_INT, 3, CONFIRMACION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    if (confirma)
    {
        printf("\n");
        printf("Ingrese el ID: ");
        printf("\n");
        scanf("%i", &id);
        MPI_Send(&id, 1, MPI_INT, 3, ENVIA_DATOS, MPI_COMM_WORLD);
    }
    MPI_Recv(&confirma, 1, MPI_INT, 3, TAREA_FINALIZADA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    if (confirma)
    {
        printf("\n");
        printf("Reservacion %i cancelada con éxito", id);
        printf("\n");
    }
    
    
}