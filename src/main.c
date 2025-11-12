#include <stdio.h>
#include <mpi.h>
#include "gestionarConexiones.h"
#include "utilidades.h"
#include "CRUD.h"
#include "definir_datos.h"
#include "transacciones.h"
// definición de códigos de comunicación
// añadir más de ser necesario, porfa úsenlos para hacer más claro el flujo de la ejecución
#define SIN_RESULTADO -100
#define TAREA_FINALIZADA 99
#define CONFIRMACION 100
#define CLIENTE_EXISTE 101
#define ENVIA_DATOS 102
#define ESPACIO_IMPRESION 103
#define TIEMPO_R 104
#define TIEMPO_T 105
#define CODIGO_FINALIZACION -1

// definicion de las funciones
int menuPrincipal(void);
int menuReservaciones(void);
int menuHabitaciones(void);
int menuConsultasReservaciones(void);
int menuReportes(void);
void cancelarReservacion(void);
void consultarReservaciones(MPI_Datatype MPI_RESERVACION);
void reservarHabitacion(MPI_Datatype MPI_CLIENTE, MPI_Datatype MPI_RESERVACION);
int capturaDatosUsuario(cliente _cliente, MPI_Datatype MPI_CLIENTE);
void generarReportes(int opc);
void limpiarBuffer(void);
void imprimir_tiempo_r(int nucleo);
void imprimir_tiempo_t(int nucleo);

int main(int argc, char **argv)
{
    int w_rank;
    int size;
    cliente carga_cliente;
    reservacion carga_reservacion;
    MPI_Datatype MPI_CLIENTE; // Tipo de dato del cliente
    MPI_Datatype MPI_RESERVACION;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &w_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    cargar_struct_cliente(&MPI_CLIENTE, &carga_cliente); // cargar el struct cliente en el ambiente paralelo
    cargar_struct_reservacion(&MPI_RESERVACION, &carga_reservacion);
    if (w_rank == 0)
    {
        int mainOpc;
        while (true)
        {
            mainOpc = menuPrincipal();
            if (mainOpc == 4)
            {
                printf("Seguro que desea Salir?(s/n)\n: ");
                int c = getchar();
                limpiarBuffer();
                if (c == 's')
                    break;
            }
            else
            {
                MPI_Bcast(&mainOpc, 1, MPI_INT, 0, MPI_COMM_WORLD);
            }
            // añadan los demás casos de menú al switch-case porfawe
            switch (mainOpc)
            {
            case 1:
            {
                int opc;
                while (true)
                {
                    opc = menuReservaciones();
                    MPI_Bcast(&opc, 1, MPI_INT, 0, MPI_COMM_WORLD);
                    if (opc == 4)
                        break;
                    if (opc == 1)
                        reservarHabitacion(MPI_CLIENTE, MPI_RESERVACION);
                    if (opc == 2)
                        consultarReservaciones(MPI_RESERVACION);
                    if (opc == 3)
                        cancelarReservacion();
                }
                break;
            }
            case 3:
            {
                int opc;
                while (true)
                {
                    opc = menuReportes();
                    MPI_Bcast(&opc, 1, MPI_INT, 0, MPI_COMM_WORLD);
                    if (opc == 8)
                        break;
                    generarReportes(opc);
                }
                break;
            }
            default:
                break;
            }
        }
        mainOpc = CODIGO_FINALIZACION;
        MPI_Bcast(&mainOpc, 1, MPI_INT, 0, MPI_COMM_WORLD);
        // menuReservaciones(MPI_CLIENTE);
    }
    else
    {
        while (true)
        {
            int mainOpc;
            MPI_Bcast(&mainOpc, 1, MPI_INT, 0, MPI_COMM_WORLD);
            if (mainOpc == CODIGO_FINALIZACION)
                break;
            switch (mainOpc)
            {
            case 1:
            {
                // uso switch-case con llaves para mantener controlado el alcance de mis variables, es por comodidad
                int opc;
                while (true)
                {
                    MPI_Bcast(&opc, 1, MPI_INT, 0, MPI_COMM_WORLD);
                    if (opc == 4)
                        break;
                    if (opc == w_rank)
                    {
                        bool ctrl_t = false;
                        double tmp_rel;
                        double tmp_t = MPI_Wtime();
                        double tmp_buff = MPI_Wtime();
                        int bd = 0;
                        char consulta_resv_const[] = "SELECT R.id_reservacion, R.fecha_reserva, R.hora_reserva, "
                                                     "R.fecha_llegada, R.fecha_salida, R.rfc_cliente, STRING_AGG(DR.numero_habitacion::text, ',' ORDER BY DR.numero_habitacion) AS habitaciones_reservadas "
                                                     "FROM reservacion R "
                                                     "JOIN detalle_reservacion DR ON R.id_reservacion = DR.id_reservacion ";
                        char clausula_ordenamiento[] = "GROUP BY R.id_reservacion ORDER BY R.id_reservacion ";
                        char caso_rfc[] = "WHERE R.rfc_cliente = $1 ";
                        char caso_id[] = "WHERE R.id_reservacion = $1 ";
                        char caso_rango[] = "WHERE R.fecha_reserva BETWEEN $1 AND $2 ";
                        char *servicio = "hotel";
                        PGconn *conn = obtener_conn(servicio, w_rank);
                        bd = conn == NULL ? 0 : 1;
                        tmp_rel += (MPI_Wtime() - tmp_buff);
                        MPI_Send(&bd, 1, MPI_INT, 0, CONFIRMACION, MPI_COMM_WORLD);
                        tmp_buff = MPI_Wtime();
                        if (conn != NULL)
                        {
                            if (opc == 1)
                            {
                                int confirmar_operacion = 0;
                                cliente _cliente;
                                reservacion _reservacion;
                                char *insertar_cliente = "INSERT INTO cliente(rfc,nombre_completo,telefono,direccion) VALUES($1,$2,$3,$4)";
                                tmp_rel += (MPI_Wtime() - tmp_buff);
                                MPI_Recv(&_cliente, 1, MPI_CLIENTE, 0, CLIENTE_EXISTE, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                tmp_buff = MPI_Wtime();
                                char *consulta_usuario = "SELECT * FROM cliente WHERE rfc = $1";
                                const char *args[2] = {_cliente.rfc, NULL}; // arreglo para consulta
                                __begin(conn);
                                PGresult *res = solo_leer(conn, args, consulta_usuario); // esta consulta la vamos a poner en un núcleo aparte, de mientras aquí está bien
                                if (PQresultStatus(res) == PGRES_TUPLES_OK && PQntuples(res) != 0)
                                { // si el cliente se encuentra le asignamos el id
                                    confirmar_operacion = 1;
                                }
                                tmp_rel += (MPI_Wtime() - tmp_buff);
                                MPI_Send(&confirmar_operacion, 1, MPI_INT, 0, CLIENTE_EXISTE, MPI_COMM_WORLD);
                                tmp_buff = MPI_Wtime();
                                PQclear(res);
                                if (!confirmar_operacion)
                                {
<<<<<<< HEAD
                                    __begin(conn);
                                    tmp_rel += (MPI_Wtime() - tmp_buff);
=======
>>>>>>> parent of 2dcb364 (más lógica de transacciones)
                                    MPI_Recv(&_cliente, 1, MPI_CLIENTE, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                    tmp_buff = MPI_Wtime();
                                    const char *args[5] = {_cliente.rfc, _cliente.nombre, _cliente.telefono, _cliente.direccion, NULL};
                                    bool confirma = f_crud(conn, args, insertar_cliente);
                                    if (!confirma)
                                    {
                                        __rollback(conn);
                                    }
                                    confirmar_operacion = confirma ? 1 : 0;
                                    tmp_rel += (MPI_Wtime() - tmp_buff);
                                    MPI_Send(&confirmar_operacion, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                                    tmp_buff = MPI_Wtime();
                                }
                                if (confirmar_operacion)
                                {
                                    confirmar_operacion = 0;
                                    tmp_rel += (MPI_Wtime() - tmp_buff);
                                    MPI_Recv(&_reservacion, 1, MPI_RESERVACION, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                    tmp_buff = MPI_Wtime();
                                    _reservacion.id = CODIGO_FINALIZACION;
                                    __begin(conn);
                                    char *in_reservacion = "INSERT INTO reservacion(fecha_llegada,fecha_salida,rfc_cliente) VALUES($1,$2,$3) RETURNING id_reservacion";
                                    const char *args_res[] = {_reservacion.fecha_llegada, _reservacion.fecha_salida, _reservacion.cliente};
                                    bool confirma = false;
                                    if (verificar_conexion(conn))
                                    {
<<<<<<< HEAD
                                        PGresult *resultado = PQexecParams(conn, in_reservacion, 3, NULL, args_res, NULL, NULL, 0);
                                        if (!validar_proceso(resultado, conn))
=======
                                        _reservacion.id = atoi(PQgetvalue(res_id, 0, 0));
                                    }

                                    if (_reservacion.id > 0)
                                    {
                                        char *in_reservacion = "INSERT INTO reservacion(id_reservacion,fecha_llegada,fecha_salida,rfc_cliente) VALUES($1,$2,$3,$4)";
                                        const char *args_res[5] = {entero_a_cadena(_reservacion.id), _reservacion.fecha_llegada, _reservacion.fecha_salida, _reservacion.cliente};
                                        bool confirma = f_crud(conn, args_res, in_reservacion);
                                        if (!confirma)
>>>>>>> parent of 2dcb364 (más lógica de transacciones)
                                        {
                                            PQclear(resultado);
                                            confirma = false;
                                        }
<<<<<<< HEAD
                                        else
                                        {
                                            _reservacion.id = atoi(PQgetvalue(resultado, 0, 0));
                                            PQclear(resultado);
                                            confirma = true;
                                        }
=======
                                        confirmar_operacion = confirma ? 1 : 0;
>>>>>>> parent of 2dcb364 (más lógica de transacciones)
                                    }
                                    if (!confirma)
                                    {
                                        __rollback(conn);
                                    }
                                    confirmar_operacion = confirma ? 1 : 0;

                                    tmp_rel += (MPI_Wtime() - tmp_buff);
                                    MPI_Send(&confirmar_operacion, 1, MPI_INT, 0, CONFIRMACION, MPI_COMM_WORLD);
                                    tmp_buff = MPI_Wtime();
                                    if (confirmar_operacion)
                                    {
                                        int comodin;
                                        tmp_rel += (MPI_Wtime() - tmp_buff);
                                        MPI_Recv(&comodin, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                        tmp_buff = MPI_Wtime();
                                        char *consulta_habitaciones = "SELECT T.nombre_tipo, "
                                                                      "T.costo, STRING_AGG(H.numero_habitacion::text, ', ' ORDER BY H.numero_habitacion) AS habitaciones_disponibles "
                                                                      "FROM Habitacion H "
                                                                      "JOIN TipoHabitacion T ON H.id_tipo = T.id_tipo "
                                                                      "WHERE H.estado = 'disponible' "
                                                                      "GROUP BY T.id_tipo, T.nombre_tipo, T.costo  "
                                                                      "ORDER BY T.costo; ";
                                        PGresult *resultado = solo_leer(conn, NULL, consulta_habitaciones);
                                        imprimir_resultados(resultado);
                                        tmp_rel += (MPI_Wtime() - tmp_buff);
                                        MPI_Send(&comodin, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD);
                                        tmp_buff = MPI_Wtime();
                                        char habitaciones[100];
                                        char pg_array_string[128];
                                        const char coma = ',';
                                        char *checkPoint;
                                        tmp_rel += (MPI_Wtime() - tmp_buff);
                                        MPI_Recv(&habitaciones, 100, MPI_CHAR, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                        tmp_buff = MPI_Wtime();
                                        quitar_espacios(habitaciones);
                                        strcpy(pg_array_string, "{");
                                        bool es_el_primero = true;
                                        char *token = __strtok_r(habitaciones, &coma, &checkPoint);
                                        while (token != NULL)
                                        {
                                            if (es_entero_valido(token))
                                            {
                                                if (!es_el_primero)
                                                {
                                                    strcat(pg_array_string, ",");
                                                }
                                                strcat(pg_array_string, token);
                                                es_el_primero = false;
                                            }
                                            token = __strtok_r(NULL, &coma, &checkPoint);
                                        }
                                        strcat(pg_array_string, "}");
                                        if (confirmar_operacion)
                                        {
                                            char *func_lote = "SELECT insertar_lote_habitaciones($1, $2)";
                                            const char *args_lote[3] = {entero_a_cadena(_reservacion.id), pg_array_string};
                                            bool confirma = f_crud(conn, args_lote, func_lote);
                                            if (confirma)
                                            {
                                                __commit(conn);
                                            }
                                            else
                                            {
                                                __rollback(conn);
                                            }
                                            confirmar_operacion = confirma ? 1 : 0;
                                        }
                                        ctrl_t = confirmar_operacion ? true : false;
                                        tmp_rel += (MPI_Wtime() - tmp_buff);
                                        MPI_Send(&_reservacion, 1, MPI_RESERVACION, 0, ENVIA_DATOS, MPI_COMM_WORLD);
                                        tmp_buff = MPI_Wtime();
                                        tmp_rel += (MPI_Wtime() - tmp_buff);
                                        MPI_Send(&confirmar_operacion, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                                        tmp_buff = MPI_Wtime();
                                    }
                                }
                            }
                            else if (opc == 2)
                            {
                                const char *casos[3] = {caso_id, caso_rfc, caso_rango};
                                int tam_relativo = snprintf(NULL, 0, "%s%s", consulta_resv_const, clausula_ordenamiento);
                                int opc;
                                while (true)
                                {
                                    reservacion reserva;
                                    tmp_rel += (MPI_Wtime() - tmp_buff);
                                    MPI_Recv(&opc, 1, MPI_INT, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                    tmp_buff = MPI_Wtime();
                                    if (opc == 4)
                                        break;
                                    int tam_total = snprintf(NULL, 0, "%s", casos[opc - 1]) + tam_relativo + 1;
                                    char consulta_resv_compl[tam_total];
                                    char *arg_rel[3];
                                    arg_rel[2] = NULL;
                                    tmp_rel += (MPI_Wtime() - tmp_buff);
                                    MPI_Recv(&reserva, 1, MPI_RESERVACION, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                    tmp_buff = MPI_Wtime();
                                    if (opc == 1)
                                    {
                                        snprintf(consulta_resv_compl, sizeof(consulta_resv_compl), "%s%s%s", consulta_resv_const, caso_id, clausula_ordenamiento);
                                        arg_rel[0] = entero_a_cadena(reserva.id);
                                        arg_rel[1] = NULL;
                                    }
                                    else if (opc == 2)
                                    {
                                        snprintf(consulta_resv_compl, sizeof(consulta_resv_compl), "%s%s%s", consulta_resv_const, caso_rfc, clausula_ordenamiento);
                                        arg_rel[0] = reserva.cliente;
                                        arg_rel[1] = NULL;
                                    }
                                    else if (opc == 3)
                                    {
                                        snprintf(consulta_resv_compl, sizeof(consulta_resv_compl), "%s%s%s", consulta_resv_const, caso_rango, clausula_ordenamiento);
                                        arg_rel[0] = reserva.fecha_llegada;
                                        arg_rel[1] = reserva.fecha_salida;
                                    }
                                    const char *args[3] = {arg_rel[0], arg_rel[1], arg_rel[2]};
                                    PGresult *res = solo_leer(conn, args, consulta_resv_compl);
                                    int confirma = 0;
                                    if (res != NULL)
                                    {
                                        imprimir_resultados(res);
                                        confirma = 1;
                                    }
                                    ctrl_t = confirma ? true : false;
                                    tmp_rel += (MPI_Wtime() - tmp_buff);
                                    MPI_Send(&confirma, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                                    tmp_buff = MPI_Wtime();
                                }
                            }
                            else if (opc == 3)
                            {
                                int confirma = 0;
                                char rfc[15];
                                char eliminar_resrv[] = "INSERT INTO cancelacion(id_reservacion) VALUES($1)";
                                MPI_Recv(&rfc, 15, MPI_CHAR, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                int tam = snprintf(NULL, 0, "%s%s%s", consulta_resv_const, caso_rfc, clausula_ordenamiento);
                                char consulta[tam + 1];
                                snprintf(consulta, sizeof(consulta), "%s%s%s", consulta_resv_const, caso_rfc, clausula_ordenamiento);
<<<<<<< HEAD
                                tmp_rel += (MPI_Wtime() - tmp_buff);
                                MPI_Recv(&rfc, 15, MPI_CHAR, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                tmp_buff = MPI_Wtime();
=======
>>>>>>> parent of 2dcb364 (más lógica de transacciones)
                                const char *args[2] = {rfc, NULL};
                                PGresult *res = solo_leer(conn, args, consulta);
                                if (res != NULL)
                                {
                                    confirma = 1;
                                    imprimir_resultados(res);
                                }
                                tmp_rel += (MPI_Wtime() - tmp_buff);
                                MPI_Send(&confirma, 1, MPI_INT, 0, CONFIRMACION, MPI_COMM_WORLD);
                                tmp_buff = MPI_Wtime();
                                if (confirma)
                                {
                                    int id;
                                    tmp_rel += (MPI_Wtime() - tmp_buff);
                                    MPI_Recv(&id, 1, MPI_INT, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
<<<<<<< HEAD
                                    tmp_buff = MPI_Wtime();
                                    if (id == CODIGO_FINALIZACION)
=======
                                    const char *args[] = {entero_a_cadena(id), NULL};
                                    bool op_exitosa = f_crud(conn, args, eliminar_resrv);
                                    if (!op_exitosa)
>>>>>>> parent of 2dcb364 (más lógica de transacciones)
                                    {
                                        confirma = 0;
                                    }
                                }
                                ctrl_t = confirma ? true : false;
                                tmp_rel += (MPI_Wtime() - tmp_buff);
                                MPI_Send(&confirma, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                                tmp_buff = MPI_Wtime();
                            }
                        }
                        tmp_t = (MPI_Wtime() - tmp_t);
                        if (ctrl_t)
                        {
                            MPI_Send(&tmp_rel, 1, MPI_DOUBLE, 0, TIEMPO_R, MPI_COMM_WORLD);
                        }
                        MPI_Send(&tmp_t, 1, MPI_DOUBLE, 0, TIEMPO_T, MPI_COMM_WORLD);
                    }
                }
                break;
            }
            case 3:
            {
                if (w_rank == 4)
                { // Núcleo para reportes
                    int confirma = 1;
                    char *servicio = "hotel";
                    PGconn *conn = obtener_conn(servicio, w_rank);
                    int opc;
                    while (true)
                    {
                        MPI_Bcast(&opc, 1, MPI_INT, 0, MPI_COMM_WORLD);
                        if (opc == 8)
                            break;

                        switch (opc)
                        {
                        case 1:
                        {
                            // Datos completos de clientes
                            char *query = "SELECT * FROM cliente ORDER BY nombre_completo";
                            PGresult *res = solo_leer(conn, NULL, query);
                            if (res != NULL)
                            {
                                imprimir_resultados(res);
                                confirma = 1;
                            }
                            else
                            {
                                confirma = 0;
                            }
                            MPI_Send(&confirma, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                            break;
                        }
                        case 2:
                        {
                            // Mes con más reservaciones
                            char *query = "SELECT EXTRACT(MONTH FROM fecha_reserva) as mes, "
                                          "COUNT(*) as total_reservaciones "
                                          "FROM reservacion "
                                          "GROUP BY mes "
                                          "ORDER BY total_reservaciones DESC";
                            PGresult *res = solo_leer(conn, NULL, query);
                            if (res != NULL)
                            {
                                imprimir_resultados(res);
                                confirma = 1;
                            }
                            else
                            {
                                confirma = 0;
                            }
                            MPI_Send(&confirma, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                            break;
                        }
                        case 3:
                        {
                            // Reservaciones por mes específico
                            char mes[4], anio[6];
                            MPI_Recv(mes, 4, MPI_CHAR, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                            MPI_Recv(anio, 6, MPI_CHAR, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                            // Ensure null-termination (should already be sent including '\0')
                            mes[3] = '\0';
                            anio[5] = '\0';
                            char *query = "SELECT * FROM reservacion WHERE EXTRACT(MONTH FROM fecha_reserva) = $1 "
                                          "AND EXTRACT(YEAR FROM fecha_reserva) = $2";
                            const char *args[] = {mes, anio, NULL};
                            PGresult *res = solo_leer(conn, args, query);
                            if (res != NULL)
                            {
                                imprimir_resultados(res);
                                confirma = 1;
                            }
                            else
                            {
                                confirma = 0;
                            }
                            MPI_Send(&confirma, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                            break;
                        }
                        case 4:
                        {
                            // Historial de cancelaciones
                            char *query = "SELECT c.*, r.fecha_reserva, r.rfc_cliente "
                                          "FROM cancelacion c "
                                          "JOIN reservacion r ON c.id_reservacion = r.id_reservacion "
                                          "ORDER BY c.fecha_cancelacion DESC";
                            PGresult *res = solo_leer(conn, NULL, query);
                            if (res != NULL)
                            {
                                imprimir_resultados(res);
                                confirma = 1;
                            }
                            else
                            {
                                confirma = 0;
                            }
                            MPI_Send(&confirma, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                            break;
                        }
                        case 5:
                        {
                            // Servicios más consumidos
                            char *query = "SELECT s.nombre_servicio, COUNT(cs.id_consumo) as veces_consumido, "
                                          "SUM(cs.total_servicio) as ingreso_total "
                                          "FROM servicio s "
                                          "JOIN consumoservicio cs ON s.id_servicio = cs.id_servicio "
                                          "GROUP BY s.id_servicio, s.nombre_servicio "
                                          "ORDER BY veces_consumido DESC";
                            PGresult *res = solo_leer(conn, NULL, query);
                            if (res != NULL)
                            {
                                imprimir_resultados(res);
                                confirma = 1;
                            }
                            else
                            {
                                confirma = 0;
                            }
                            MPI_Send(&confirma, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                            break;
                        }
                        case 6:
                        {
                            // Ingresos anuales
                            char anio[6];
                            MPI_Recv(anio, 6, MPI_CHAR, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                            anio[5] = '\0';
                            char *query = "SELECT SUM(monto_total) as ingreso_total "
                                          "FROM factura "
                                          "WHERE EXTRACT(YEAR FROM fecha_factura) = $1";
                            const char *args[] = {anio, NULL};
                            PGresult *res = solo_leer(conn, args, query);
                            if (res != NULL)
                            {
                                imprimir_resultados(res);
                                confirma = 1;
                            }
                            else
                            {
                                confirma = 0;
                            }
                            MPI_Send(&confirma, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                            break;
                        }
                        case 7:
                        {
                            // Estado de ocupación
                            char *query = "SELECT estado, COUNT(*) as cantidad, "
                                          "SUM(numero_camas) as total_camas "
                                          "FROM habitacion "
                                          "GROUP BY estado";
                            PGresult *res = solo_leer(conn, NULL, query);
                            if (res != NULL)
                            {
                                imprimir_resultados(res);
                                confirma = 1;
                            }
                            else
                            {
                                confirma = 0;
                            }
                            MPI_Send(&confirma, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                            break;
                        }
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

void limpiarBuffer(void)
{
    while (getchar() != '\n' && !feof(stdin))
        ;
}

int menuReservaciones(void)
{
    int opc = 5;
    printf("\n");
    printf("--------MENU RESERVACIONES----------");
    printf("\n");
    printf("\n");
    printf("1. Reservar\n2. Consultar\n3. Cancelar\n4. Salir\n: ");
    scanf("%i", &opc);
    limpiarBuffer();
    return opc;
}
// Menu para reservar
void reservarHabitacion(MPI_Datatype MPI_CLIENTE, MPI_Datatype MPI_RESERVACION)
{
    int confirmar_operacion;
    int bd = 0;
    int comodin = 1;
    cliente clienteX;
    reservacion reservacionX;
    char habitaciones[100];
    MPI_Recv(&bd, 1, MPI_INT, 1, CONFIRMACION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    if (!bd)
    {
        printf("\n De momento no se pudo conectar con la base de datos");
        return;
    }
    printf("\n");
    printf("\n");
    printf("--------RESERVAR HABITACION----------");
    printf("\n");
    printf("\n");
    printf("Ingrese el rfc del cliente:\n");
    fgets(clienteX.rfc, sizeof(clienteX.rfc), stdin);
    quitar_salto(clienteX.rfc);
    MPI_Send(&clienteX, 1, MPI_CLIENTE, 1, CLIENTE_EXISTE, MPI_COMM_WORLD);
    MPI_Recv(&confirmar_operacion, 1, MPI_INT, 1, CLIENTE_EXISTE, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    if (confirmar_operacion == 0)
    { // si el cliente no se encuentra hay que registrarlo
        confirmar_operacion = capturaDatosUsuario(clienteX, MPI_CLIENTE);
    }
    if (confirmar_operacion)
    {
        printf("\n");
        printf("RFC: %s", clienteX.rfc);
        strcpy(reservacionX.cliente, clienteX.rfc);
        printf("\n");
        printf("\n");
        printf("Ingrese la fecha de llegada (AAAA-MM-DD):\n ");
        fgets(reservacionX.fecha_llegada, sizeof(reservacionX.fecha_llegada), stdin);
        quitar_salto(reservacionX.fecha_llegada);
        printf("\n");
        printf("Ingrese la fecha de desalojo (AAAA-MM-DD):\n ");
        fgets(reservacionX.fecha_salida, sizeof(reservacionX.fecha_salida), stdin);
        quitar_salto(reservacionX.fecha_salida);
        printf("\n");
        MPI_Send(&reservacionX, 1, MPI_RESERVACION, 1, ENVIA_DATOS, MPI_COMM_WORLD);
        MPI_Recv(&confirmar_operacion, 1, MPI_INT, 1, CONFIRMACION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        if (!confirmar_operacion)
        {
            printf("\nOcurrió un error inesperado, no se puede continuar con la reservación");
            imprimir_tiempo_t(1);
            return;
        }

        MPI_Send(&comodin, 1, MPI_INT, 1, ESPACIO_IMPRESION, MPI_COMM_WORLD);
        MPI_Recv(&comodin, 1, MPI_INT, 1, ESPACIO_IMPRESION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        printf("\n");
        printf("Ingrese las habitaciones separadas por comas (ej. 102,105 ...)");
        printf("\n");
        printf(": ");
        fgets(habitaciones, sizeof(habitaciones), stdin);
        quitar_salto(habitaciones);
        MPI_Send(&habitaciones, 100, MPI_CHAR, 1, ENVIA_DATOS, MPI_COMM_WORLD);
        MPI_Recv(&reservacionX, 1, MPI_RESERVACION, 1, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Recv(&confirmar_operacion, 1, MPI_INT, 1, TAREA_FINALIZADA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        if (confirmar_operacion)
        {
            printf("\n");
            printf("Reservación para %s, con ID %i y fecha %s fue exitosa", reservacionX.cliente, reservacionX.id, reservacionX.fecha_llegada);
            imprimir_tiempo_r(1);
        }
        else
        {
            printf("\n");
            printf("Ocurrió un error inesperado");
        }
        imprimir_tiempo_t(1);
    }
}
// recepcion de datos para registro del cliente
int capturaDatosUsuario(cliente _cliente, MPI_Datatype MPI_CLIENTE)
{
    printf("\n");
    int confirmar_operacion = 0;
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
    MPI_Recv(&confirmar_operacion, 1, MPI_INT, 1, TAREA_FINALIZADA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    if (!confirmar_operacion)
    {
        printf("\n");
        printf("Error al insertar cliente, intente de nuevo");
    }
    return confirmar_operacion;
}

int menuPrincipal(void)
{
    int opc = 4;
    printf("\n-------- MENÚ PRINCIPAL ----------");
    printf("\n");
    printf("\n1.Reservaciones\n2.Gestionar Estancia\n3.Reportes\n4.Salir\n: ");
    printf("\n");
    scanf("%d", &opc);
    limpiarBuffer();
    return opc;
}

void consultarReservaciones(MPI_Datatype MPI_RESERVACION)
{
    int opc;
    int confirmacion;
    reservacion reserva;
    printf("\n");
    while (true)
    {
        opc = menuConsultasReservaciones();
        MPI_Send(&opc, 1, MPI_INT, 2, ENVIA_DATOS, MPI_COMM_WORLD);
        if (opc == 4)
            break;
        if (opc == 1)
        {
            printf("\nIngrese el ID de reservación: \n");
            scanf("%i", &reserva.id);
        }
        else if (opc == 2)
        {
            limpiarBuffer();
            printf("\nIngrese el RFC: \n");
            fgets(reserva.cliente, sizeof(reserva.cliente), stdin);
            quitar_salto(reserva.cliente);
        }
        else if (opc == 3)
        {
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
    if (confirmacion)
    {
        imprimir_tiempo_r(2);
    }
    imprimir_tiempo_t(2);
}

int menuConsultasReservaciones(void)
{
    int opc = -1;
    printf("\n");
    printf("-------- CONSULTAR RESERVACIONES ----------");
    printf("\n");
    printf("1. Por ID \n2. Por cliente\n3. Por rango de fecha\n4. Atrás\n:");
    scanf("%i", &opc);
    return opc;
}

void cancelarReservacion(void)
{
    char rfc[15];
    int id;
    int confirma;
    printf("\n");
    printf("-------- CANCELAR RESERVACIONES ----------");
    printf("\n");
    printf("Ingrese RFC: \n");
    fgets(rfc, sizeof(rfc), stdin);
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
        imprimir_tiempo_r(3);
    }
<<<<<<< HEAD
    else
    {
        printf("\n");
        printf("Operación fallida");
        printf("\n");
    }
    imprimir_tiempo_t(3);
}
void imprimir_tiempo_r(int nucleo)
{
    double tmp_rel;
    MPI_Recv(&tmp_rel, 1, MPI_DOUBLE, nucleo, TIEMPO_R, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    printf("\n");
    printf("Tiempo de ejecución núcleo[%i] (sin bloqueos): %lf", nucleo, tmp_rel);
}
void imprimir_tiempo_t(int nucleo)
{
    double tmp_t;
    MPI_Recv(&tmp_t, 1, MPI_DOUBLE, nucleo, TIEMPO_T, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    printf("\n");
    printf("Tiempo total núvleo[%i]: %lf", nucleo, tmp_t);
    printf("\n");
=======
>>>>>>> parent of 2dcb364 (más lógica de transacciones)
}

int menuReportes(void)
{
    int opc = 8;
    printf("\n");
    printf("-------- MENU REPORTES ----------");
    printf("\n");
    printf("1. Datos completos de clientes\n");
    printf("2. Mes con más reservaciones\n");
    printf("3. Reservaciones por mes\n");
    printf("4. Historial de cancelaciones\n");
    printf("5. Servicios más consumidos\n");
    printf("6. Ingresos anuales\n");
    printf("7. Estado de ocupación\n");
    printf("8. Atrás\n: ");
    scanf("%d", &opc);
    limpiarBuffer();
    return opc;
}

void generarReportes(int opc)
{
    char mes[4];  // 2 dígitos + '\0'
    char anio[6]; // 4 dígitos + '\0'
    int confirma;

    switch (opc)
    {
    case 1:
        printf("\nDatos de todos los clientes:\n");
        break;
    case 2:
        printf("\nEstadísticas de reservaciones por mes:\n");
        break;
    case 3:
    {
        // Leer mes y año con scanf para evitar lecturas vacías
        printf("\nIngrese el mes (01-12): ");
        fflush(stdout);
        if (scanf("%3s", mes) != 1)
            mes[0] = '\0';
        limpiarBuffer();
        printf("Ingrese el año (YYYY): ");
        fflush(stdout);
        if (scanf("%5s", anio) != 1)
            anio[0] = '\0';
        limpiarBuffer();
        // enviar buffers incluyendo '\0' (4 y 6 bytes)
        MPI_Send(mes, 4, MPI_CHAR, 4, ENVIA_DATOS, MPI_COMM_WORLD);
        MPI_Send(anio, 6, MPI_CHAR, 4, ENVIA_DATOS, MPI_COMM_WORLD);
        break;
    }
    case 4:
        printf("\nHistorial de cancelaciones:\n");
        break;
    case 5:
        printf("\nEstadísticas de consumo de servicios:\n");
        break;
    case 6:
    {
        printf("\nIngrese el año a consultar (YYYY): ");
        fflush(stdout);
        if (scanf("%5s", anio) != 1)
            anio[0] = '\0';
        limpiarBuffer();
        MPI_Send(anio, 6, MPI_CHAR, 4, ENVIA_DATOS, MPI_COMM_WORLD);
        break;
    }
    case 7:
        printf("\nEstado actual de ocupación:\n");
        break;
    }

    // Wait for query results
    MPI_Recv(&confirma, 1, MPI_INT, 4, TAREA_FINALIZADA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
}