#include <stdio.h>
#include <mpi.h>
#include "gestionarConexiones.h"
#include "utilidades.h"
#include "CRUD.h"
#include "definir_datos.h"
#include "transacciones.h"
#include <time.h>

// definición de códigos de comunicación
#define SIN_RESULTADO -100
#define TAREA_FINALIZADA 99
#define CONFIRMACION 100
#define CLIENTE_EXISTE 101
#define ENVIA_DATOS 102
#define ESPACIO_IMPRESION 103
#define ENVIA_CLIENTE 104
#define ENVIA_ESTANCIA 105
#define ENVIA_CONSUMO 106
#define ENVIA_FACTURA 107
#define TIEMPO_R 108
#define TIEMPO_T 109
#define CODIGO_FINALIZACION -1

// prototipos
int menuPrincipal(void);
int menuReservaciones(void);
int menuHabitaciones(void);
int menuConsultasReservaciones(void);
int menuEstancia(void);

void crearEstancia(MPI_Datatype MPI_ESTANCIA, MPI_Datatype MPI_CLIENTE);
void consultarEstancias(void);
void asignarServicios(MPI_Datatype MPI_CONSUMO_SERVICIO);
void generarFactura(MPI_Datatype MPI_FACTURA);

int menuReportes(void);
void cancelarReservacion(void);
void consultarReservaciones(MPI_Datatype MPI_RESERVACION);
void reservarHabitacion(MPI_Datatype MPI_CLIENTE, MPI_Datatype MPI_RESERVACION);
int capturaDatosUsuario(cliente _cliente, MPI_Datatype MPI_CLIENTE, int w_rank);
void generarReportes(int opc);
void limpiarBuffer(void);
void obtenerHoraActual(char *buffer_hora);
void obtenerFechaActual(char *buffer_fecha);
void imprimir_tiempo_r(int nucleo);
void imprimir_tiempo_t(int nucleo);

int main(int argc, char **argv)
{
    int w_rank;
    int size;

    // instancias temporales para calcular offsets de los tipos MPI
    cliente carga_cliente;
    reservacion carga_reservacion;
    estancia carga_estancia;
    consumo_servicio carga_consumo;
    factura f_tmp;

    // tipos MPI
    MPI_Datatype MPI_CLIENTE;
    MPI_Datatype MPI_RESERVACION;
    MPI_Datatype MPI_ESTANCIA;
    MPI_Datatype MPI_CONSUMO_SERVICIO;
    MPI_Datatype MPI_FACTURA;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &w_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // inicialización de tipos MPI (evita warnings y asegura tipos válidos)
    cargar_struct_cliente(&MPI_CLIENTE, &carga_cliente);
    cargar_struct_reservacion(&MPI_RESERVACION, &carga_reservacion);
    cargar_struct_estancia(&MPI_ESTANCIA, &carga_estancia);
    cargar_struct_consumo_servicio(&MPI_CONSUMO_SERVICIO, &carga_consumo);
    cargar_struct_factura(&MPI_FACTURA, &f_tmp);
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
            case 2:
            {
                int opc;
                while (true)
                {
                    opc = menuEstancia();
                    MPI_Bcast(&opc, 1, MPI_INT, 0, MPI_COMM_WORLD);
                    if (opc == 5)
                        break;
                    if (opc == 1)
                        crearEstancia(MPI_ESTANCIA, MPI_CLIENTE);
                    if (opc == 2)
                        consultarEstancias();
                    if (opc == 3)
                        asignarServicios(MPI_CONSUMO_SERVICIO);
                    if (opc == 4)
                        generarFactura(MPI_FACTURA);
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
                                const char *args[2] = {_cliente.rfc, NULL};              // arreglo para consulta
                                PGresult *res = solo_leer(conn, args, consulta_usuario); // esta consulta la vamos a poner en un núcleo aparte, de mientras aquí está bien
                                if (PQresultStatus(res) == PGRES_TUPLES_OK && PQntuples(res) != 0)
                                { // si el cliente se encuentra se cambia la variable de control
                                    confirmar_operacion = 1;
                                }
                                tmp_rel += (MPI_Wtime() - tmp_buff);
                                MPI_Send(&confirmar_operacion, 1, MPI_INT, 0, CLIENTE_EXISTE, MPI_COMM_WORLD);
                                tmp_buff = MPI_Wtime();
                                PQclear(res);
                                if (!confirmar_operacion)
                                {
                                    __begin(conn);
                                    tmp_rel += (MPI_Wtime() - tmp_buff);
                                    MPI_Recv(&_cliente, 1, MPI_CLIENTE, 0, ENVIA_CLIENTE, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                    tmp_buff = MPI_Wtime();
                                    const char *args[5] = {_cliente.rfc, _cliente.nombre, _cliente.telefono, _cliente.direccion, NULL};
                                    bool confirma = f_crud(conn, args, insertar_cliente);
                                    if (!confirma)
                                    {
                                        __rollback(conn);
                                    }
                                    else
                                    {
                                        __commit(conn);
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
                                        PGresult *resultado = PQexecParams(conn, in_reservacion, 3, NULL, args_res, NULL, NULL, 0);
                                        if (!validar_proceso(resultado, conn))
                                        {
                                            PQclear(resultado);
                                            confirma = false;
                                        }
                                        else
                                        {
                                            _reservacion.id = atoi(PQgetvalue(resultado, 0, 0));
                                            PQclear(resultado);
                                            confirma = true;
                                        }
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
                                        const char *args_habitaciones[] = {_reservacion.fecha_llegada, _reservacion.fecha_salida, NULL};
                                        char *consulta_habitaciones = "WITH HabitacionesOcupadas AS (  SELECT DISTINCT det.numero_habitacion FROM Reservacion AS res "
                                                                      "JOIN detalle_reservacion AS det ON res.id_reservacion = det.id_reservacion WHERE "
                                                                      "(res.fecha_llegada, res.fecha_salida) OVERLAPS ($1::date, $2::date) ), "
                                                                      "HabitacionesDisponibles AS ( SELECT H.numero_habitacion, H.id_tipo FROM Habitacion AS H "
                                                                      "LEFT JOIN HabitacionesOcupadas AS O ON H.numero_habitacion = O.numero_habitacion WHERE "
                                                                      "O.numero_habitacion IS NULL ) SELECT T.nombre_tipo, T.costo, STRING_AGG(D.numero_habitacion::text, ', ' ORDER BY D.numero_habitacion) AS habitaciones_disponibles "
                                                                      "FROM HabitacionesDisponibles AS D JOIN TipoHabitacion AS T ON D.id_tipo = T.id_tipo "
                                                                      "GROUP BY T.id_tipo, T.nombre_tipo, T.costo ORDER BY T.costo";
                                        PGresult *resultado = solo_leer(conn, args_habitaciones, consulta_habitaciones);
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
                                        int ocupadas_len = CODIGO_FINALIZACION;
                                        char mensaje_error[250] = "Error al reservar, las siguientes habitaciones ya están reservadas para esas fechas: ";
                                        if (confirmar_operacion)
                                        {
                                            char *validar_disponibilidad = "SELECT DISTINCT det.numero_habitacion FROM "
                                                                           "Reservacion AS res JOIN detalle_reservacion AS det ON res.id_reservacion = det.id_reservacion "
                                                                           "WHERE det.numero_habitacion = ANY($1::int[]) AND(res.fecha_llegada, res.fecha_salida) OVERLAPS($2::date, $3::date); ";
                                            const char *args_dispo[] = {pg_array_string, _reservacion.fecha_llegada, _reservacion.fecha_salida, NULL};
                                            PGresult *res_validacion = solo_leer(conn, args_dispo, validar_disponibilidad);
                                            if (res_validacion != NULL)
                                            {
                                                __rollback(conn);
                                                confirmar_operacion = 0;
                                                int n_filas = PQntuples(res_validacion);
                                                ocupadas_len = n_filas;
                                                for (int i = 0; i < n_filas; i++)
                                                {
                                                    char *buff = PQgetvalue(res_validacion, i, 0);
                                                    size_t tmn_buff = sizeof(buff);
                                                    strncat(mensaje_error, buff, tmn_buff);
                                                    if (i < n_filas - 1)
                                                    {
                                                        char *esp_comma = ", ";
                                                        size_t tam_sep = sizeof(esp_comma);
                                                        strncat(mensaje_error, esp_comma, tam_sep);
                                                    }
                                                }
                                            }
                                        }
                                        tmp_rel += (MPI_Wtime() - tmp_buff);
                                        MPI_Send(&ocupadas_len, 1, MPI_INT, 0, CONFIRMACION, MPI_COMM_WORLD);
                                        tmp_buff = MPI_Wtime();
                                        if (ocupadas_len != CODIGO_FINALIZACION)
                                        {
                                            tmp_rel += (MPI_Wtime() - tmp_buff);
                                            MPI_Send(&mensaje_error, 250, MPI_CHAR, 0, ENVIA_DATOS, MPI_COMM_WORLD);
                                            tmp_buff = MPI_Wtime();
                                        }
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
                                int tam = snprintf(NULL, 0, "%s%s%s", consulta_resv_const, caso_rfc, clausula_ordenamiento);
                                char consulta[tam + 1];
                                snprintf(consulta, sizeof(consulta), "%s%s%s", consulta_resv_const, caso_rfc, clausula_ordenamiento);
                                tmp_rel += (MPI_Wtime() - tmp_buff);
                                MPI_Recv(&rfc, 15, MPI_CHAR, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                tmp_buff = MPI_Wtime();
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
                                    __begin(conn);
                                    int id;
                                    tmp_rel += (MPI_Wtime() - tmp_buff);
                                    MPI_Recv(&id, 1, MPI_INT, 0, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                    tmp_buff = MPI_Wtime();
                                    if (id == CODIGO_FINALIZACION)
                                    {
                                        __rollback(conn);
                                        confirma = 0;
                                    }
                                    if (confirma)
                                    {
                                        const char *args[] = {entero_a_cadena(id), NULL};
                                        bool op_exitosa = f_crud(conn, args, eliminar_resrv);
                                        if (!op_exitosa)
                                        {
                                            confirma = 0;
                                            __rollback(conn);
                                        }
                                        else
                                        {
                                            confirma = 1;
                                            __commit(conn);
                                        }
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

            case 2: // Gestión de estancias
            {
                if (w_rank == 2)
                {
                    char *servicio = "hotel";
                    PGconn *conn = obtener_conn(servicio, w_rank);

                    int bd_ok = (conn && PQstatus(conn) == CONNECTION_OK) ? 1 : 0;
                    MPI_Send(&bd_ok, 1, MPI_INT, 0, CONFIRMACION, MPI_COMM_WORLD);

                    int opc;
                    while (true)
                    {
                        MPI_Bcast(&opc, 1, MPI_INT, 0, MPI_COMM_WORLD);
                        if (opc == 5)
                            break;

                        if (opc == 1) // crear estancia
                        {
                            // 0) Handshake de entrada con maestro: confirmar BD
                            int bd_ok = (conn != NULL); // o tu verificación real
                            MPI_Send(&bd_ok, 1, MPI_INT, 0, CONFIRMACION, MPI_COMM_WORLD);

                            cliente c;
                            int existe = 0;

                            // 1) Recibir cliente para verificación
                            MPI_Recv(&c, 1, MPI_CLIENTE, 0, CLIENTE_EXISTE, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

                            PGresult *res_cli = solo_leer(conn,
                                                          (const char *[]){c.rfc, NULL},
                                                          (char *)"SELECT 1 FROM cliente WHERE rfc = $1");

                            if (res_cli && PQntuples(res_cli) > 0)
                                existe = 1;
                            if (res_cli)
                            {
                                PQclear(res_cli);
                                res_cli = NULL;
                            } // este sí se limpia aquí

                            // Responder existencia
                            MPI_Send(&existe, 1, MPI_INT, 0, CLIENTE_EXISTE, MPI_COMM_WORLD);

                            // 2) Si no existe, recibir cliente para registro y confirmar
                            if (!existe)
                            {
                                MPI_Recv(&c, 1, MPI_CLIENTE, 0, ENVIA_CLIENTE, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

                                __begin(conn);
                                bool ok = f_crud(conn,
                                                 (const char *[]){c.rfc, c.nombre, c.telefono, c.direccion, NULL},
                                                 (char *)"INSERT INTO cliente(rfc, nombre_completo, telefono, direccion) VALUES($1,$2,$3,$4)");
                                if (ok)
                                    __commit(conn);
                                else
                                    __rollback(conn);

                                int ok_cli = ok ? 1 : 0;
                                MPI_Send(&ok_cli, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                            }

                            // 3) Recibir comodín para impresión y hacer echo después de imprimir
                            int comodin = 0;
                            MPI_Recv(&comodin, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

                            if (comodin == 1)
                            {
                                const char *consulta_habitaciones =
                                    "SELECT T.nombre_tipo, "
                                    "       T.costo, STRING_AGG(H.numero_habitacion::text, ', ' ORDER BY H.numero_habitacion) AS habitaciones_disponibles "
                                    "FROM Habitacion H "
                                    "JOIN TipoHabitacion T ON H.id_tipo = T.id_tipo "
                                    "WHERE H.estado = 'disponible' "
                                    "GROUP BY T.id_tipo, T.nombre_tipo, T.costo "
                                    "ORDER BY T.costo;";

                                PGresult *resultado = solo_leer(conn, NULL, (char *)consulta_habitaciones);
                                imprimir_resultados(resultado);
                                // Si imprimir_resultados libera:
                                resultado = NULL;

                                MPI_Send(&comodin, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD);
                            }
                            else if (comodin == 2)
                            {
                                const char *consulta_reservaciones =
                                    "SELECT R.id_reservacion, R.fecha_reserva, R.rfc_cliente, C.nombre_completo "
                                    "FROM Reservacion R "
                                    "JOIN Cliente C ON R.rfc_cliente = C.rfc "
                                    "WHERE R.fecha_reserva <= CURRENT_DATE "
                                    "ORDER BY R.fecha_reserva DESC "
                                    "LIMIT 50;";

                                PGresult *res_reserv = solo_leer(conn, NULL, (char *)consulta_reservaciones);
                                imprimir_resultados(res_reserv);
                                // Si imprimir_resultados libera:
                                res_reserv = NULL;

                                MPI_Send(&comodin, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD);
                            }
                            else
                            {
                                // Echo defensivo
                                MPI_Send(&comodin, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD);
                            }

                            // 4) Recibir estancia y registrar
                            estancia _estancia;
                            int confirmar_operacion = 0;
                            MPI_Recv(&_estancia, 1, MPI_ESTANCIA, 0, ENVIA_ESTANCIA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

                            // Obtener nuevo id_estancia (si mantienes MAX+1)
                            char *obtener_idest = (char *)"SELECT (COALESCE(MAX(id_estancia), 0) + 1) FROM estancia";
                            PGresult *res_id = solo_leer(conn, NULL, obtener_idest);
                            _estancia.id_estancia = -1;
                            if (res_id != NULL)
                            {
                                _estancia.id_estancia = atoi(PQgetvalue(res_id, 0, 0));
                                PQclear(res_id);
                                res_id = NULL;
                            }

                            if (_estancia.id_estancia > 0)
                            {
                                __begin(conn);

                                char *insertar_estancia =
                                    "INSERT INTO estancia(id_estancia, fecha_llegada, hora_llegada, dias_estancia, rfc_cliente, numero_habitacion, id_reservacion) "
                                    "VALUES($1,$2,$3,$4,$5,$6,$7)";

                                const char *args_est[7] = {
                                    entero_a_cadena(_estancia.id_estancia),
                                    _estancia.fecha_llegada,
                                    _estancia.hora_llegada,
                                    entero_a_cadena(_estancia.dias_estancia),
                                    _estancia.rfc_cliente,
                                    entero_a_cadena(_estancia.numero_habitacion),
                                    (_estancia.id_reservacion == -1 ? NULL : entero_a_cadena(_estancia.id_reservacion))};

                                PGresult *resultado_ins = PQexecParams(conn, insertar_estancia, 7, NULL, args_est, NULL, NULL, 0);
                                bool confirma = validar_proceso(resultado_ins, conn);
                                if (confirma)
                                    __commit(conn);
                                else
                                    __rollback(conn);
                                if (resultado_ins)
                                {
                                    PQclear(resultado_ins);
                                    resultado_ins = NULL;
                                }

                                confirmar_operacion = confirma ? 1 : 0;
                            }
                            else
                            {
                                confirmar_operacion = 0;
                            }

                            // 5) Confirmar al maestro
                            MPI_Send(&confirmar_operacion, 1, MPI_INT, 0, TAREA_FINALIZADA, MPI_COMM_WORLD);
                        }
                        else if (opc == 2) // consultar estancias
                        {
                            MPI_Status status;
                            int subop;
                            // recibir subopción desde el maestro
                            MPI_Recv(&subop, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD, &status);

                            const char *consulta_estancias;

                            if (subop == 1)
                            {
                                // consulta de estancias activas
                                consulta_estancias =
                                    "SELECT E.id_estancia, "
                                    "       E.fecha_llegada, "
                                    "       E.hora_llegada, "
                                    "       E.dias_estancia, "
                                    "       C.nombre_completo AS cliente, "
                                    "       E.rfc_cliente, "
                                    "       E.numero_habitacion, "
                                    "       T.costo AS costo_habitacion, "
                                    "       COALESCE(SUM(CS.total_servicio), 0) AS total_servicios, "
                                    "       (E.dias_estancia * T.costo + COALESCE(SUM(CS.total_servicio), 0)) AS costo_total_estimado "
                                    "FROM estancia E "
                                    "JOIN cliente C ON E.rfc_cliente = C.rfc "
                                    "JOIN habitacion H ON E.numero_habitacion = H.numero_habitacion "
                                    "JOIN tipohabitacion T ON H.id_tipo = T.id_tipo "
                                    "LEFT JOIN ConsumoServicio CS ON E.id_estancia = CS.id_estancia "
                                    "WHERE E.estado = 'activa' "
                                    "GROUP BY E.id_estancia, E.fecha_llegada, E.hora_llegada, E.dias_estancia, "
                                    "         C.nombre_completo, E.rfc_cliente, E.numero_habitacion, T.costo "
                                    "ORDER BY E.id_estancia;";
                            }
                            else if (subop == 2)
                            {
                                // consulta de últimas 100 estancias
                                consulta_estancias =
                                    "SELECT E.id_estancia, "
                                    "       E.fecha_llegada, "
                                    "       E.hora_llegada, "
                                    "       E.dias_estancia, "
                                    "       C.nombre_completo AS cliente, "
                                    "       E.rfc_cliente, "
                                    "       E.numero_habitacion, "
                                    "       T.costo AS costo_habitacion, "
                                    "       COALESCE(SUM(CS.total_servicio), 0) AS total_servicios, "
                                    "       (E.dias_estancia * T.costo + COALESCE(SUM(CS.total_servicio), 0)) AS costo_total_estimado "
                                    "FROM estancia E "
                                    "JOIN cliente C ON E.rfc_cliente = C.rfc "
                                    "JOIN habitacion H ON E.numero_habitacion = H.numero_habitacion "
                                    "JOIN tipohabitacion T ON H.id_tipo = T.id_tipo "
                                    "LEFT JOIN ConsumoServicio CS ON E.id_estancia = CS.id_estancia "
                                    "GROUP BY E.id_estancia, E.fecha_llegada, E.hora_llegada, E.dias_estancia, "
                                    "         C.nombre_completo, E.rfc_cliente, E.numero_habitacion, T.costo "
                                    "ORDER BY E.id_estancia DESC "
                                    "LIMIT 100;";
                            }

                            PGresult *res_estancias = solo_leer(conn, NULL, (char *)consulta_estancias);
                            imprimir_resultados(res_estancias);

                            // avisar al maestro que terminó
                            MPI_Send(&subop, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD);
                        }
                        else if (opc == 3) // Agregar servicios
                        {
                            MPI_Status status;
                            int comodin;

                            // Aqui se recibe el comodin para impresion
                            MPI_Recv(&comodin, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD, &status);

                            if (comodin == 1)
                            {
                                // CONSULTA DE ESTANCIAS ACTIVAS (HABITACIONES OCUPADAS)
                                const char *consulta_estancias =
                                    "SELECT e.id_estancia, c.nombre_completo, e.numero_habitacion "
                                    "FROM Estancia e "
                                    "JOIN Cliente c ON e.RFC_cliente = c.RFC "
                                    "JOIN Habitacion h ON e.numero_habitacion = h.numero_habitacion "
                                    "WHERE h.estado = 'ocupado' "
                                    "ORDER BY e.id_estancia;";

                                PGresult *resultado = solo_leer(conn, NULL, (char *)consulta_estancias);
                                imprimir_resultados(resultado);
                            }
                            else if (comodin == 2)
                            {
                                // Consultamos que servicios hay
                                const char *consulta_servicios =
                                    "SELECT id_servicio, nombre_servicio, costo "
                                    "FROM Servicio "
                                    "ORDER BY id_servicio;";

                                PGresult *resultado = solo_leer(conn, NULL, (char *)consulta_servicios);
                                imprimir_resultados(resultado);
                            }

                            // Enviamos confirmacion al maestro
                            MPI_Send(&comodin, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD);

                            // esperar el segundo comodín antes de recibir el struct
                            MPI_Recv(&comodin, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD, &status);

                            if (comodin == 2) // imprimir catálogo de servicios si llega comodín 2
                            {
                                // Consultamos que servicios hay
                                const char *consulta_servicios =
                                    "SELECT id_servicio, nombre_servicio, costo "
                                    "FROM Servicio "
                                    "ORDER BY id_servicio;";

                                PGresult *resultado = solo_leer(conn, NULL, (char *)consulta_servicios);
                                imprimir_resultados(resultado);
                            }

                            // enviar confirmación del segundo comodín
                            MPI_Send(&comodin, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD);

                            // Aqui recibimos el struct
                            consumo_servicio cs;
                            MPI_Recv(&cs, 1, MPI_CONSUMO_SERVICIO, 0, ENVIA_CONSUMO, MPI_COMM_WORLD, &status);

                            // Obtenemos el costo real del servicio
                            char query_costo[128];
                            snprintf(query_costo, sizeof(query_costo),
                                     "SELECT costo FROM Servicio WHERE id_servicio=%d;", cs.id_servicio);

                            PGresult *res_costo = PQexec(conn, query_costo);
                            double costo = 0.0;
                            if (PQresultStatus(res_costo) == PGRES_TUPLES_OK && PQntuples(res_costo) > 0)
                            {
                                costo = atof(PQgetvalue(res_costo, 0, 0));
                            }
                            PQclear(res_costo);

                            // Calcular total
                            cs.total_servicio = costo * cs.cantidad;

                            // Creando el insert para tabla consumo_servicio
                            char query[256];
                            snprintf(query, sizeof(query),
                                     "INSERT INTO ConsumoServicio (cantidad, total_servicio, id_servicio, id_estancia) "
                                     "VALUES (%d, %.2f, %d, %d);",
                                     cs.cantidad, cs.total_servicio, cs.id_servicio, cs.id_estancia);

                            PGresult *res = PQexec(conn, query);
                            int confirmar_operacion = 0;
                            if (PQresultStatus(res) == PGRES_COMMAND_OK)
                            {
                                printf("Consumo insertado correctamente (estancia %d, servicio %d, total %.2f).\n",
                                       cs.id_estancia, cs.id_servicio, cs.total_servicio);
                                confirmar_operacion = 1;
                            }
                            else
                            {
                                fprintf(stderr, "Error al insertar consumo de servicio: %s\n", PQerrorMessage(conn));
                            }
                            PQclear(res);

                            // Enviamos otra confirmacion al maestro
                            MPI_Send(&confirmar_operacion, 1, MPI_INT, 0, CONFIRMACION, MPI_COMM_WORLD);
                        }
                        else if (opc == 4) // Generar factura y liberar estancia
                        {
                            MPI_Status status;

                            // Enviar confirmación de BD al maestro (handshake inicial esperado por el maestro)
                            int bd_ok = (conn != NULL && PQstatus(conn) == CONNECTION_OK) ? 1 : 0;
                            MPI_Send(&bd_ok, 1, MPI_INT, 0, CONFIRMACION, MPI_COMM_WORLD);
                            if (!bd_ok)
                            {
                                fprintf(stderr, "Worker 2: no hay conexión a BD.\n");
                                return 0; // corta el flujo si BD no está disponible
                            }

                            // Recibir comodín para impresión (estancias activas)
                            int comodin = 0;
                            MPI_Recv(&comodin, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD, &status);

                            if (comodin == 1)
                            {
                                const char *consulta_estancias =
                                    "SELECT e.id_estancia, c.nombre_completo, e.numero_habitacion "
                                    "FROM Estancia e "
                                    "JOIN Cliente c ON e.RFC_cliente = c.RFC "
                                    "JOIN Habitacion h ON e.numero_habitacion = h.numero_habitacion "
                                    "WHERE h.estado = 'ocupado' "
                                    "ORDER BY e.id_estancia;";

                                PGresult *resultado = solo_leer(conn, NULL, (char *)consulta_estancias);
                                imprimir_resultados(resultado); // solo_leer limpia automáticamente
                            }

                            // Enviar confirmación de impresión al maestro
                            int impresion_ok = 1;
                            MPI_Send(&impresion_ok, 1, MPI_INT, 0, ESPACIO_IMPRESION, MPI_COMM_WORLD);

                            // Recibir el struct factura
                            factura f;
                            MPI_Recv(&f, 1, MPI_FACTURA, 0, ENVIA_FACTURA, MPI_COMM_WORLD, &status);

                            // Calcular total_estancia y obtener RFC_cliente
                            char query_estancia[256];
                            snprintf(query_estancia, sizeof(query_estancia),
                                     "SELECT e.dias_estancia, th.costo, e.RFC_cliente "
                                     "FROM Estancia e "
                                     "JOIN Habitacion h ON e.numero_habitacion = h.numero_habitacion "
                                     "JOIN TipoHabitacion th ON h.id_tipo = th.id_tipo "
                                     "WHERE e.id_estancia = %d;",
                                     f.id_estancia);

                            PGresult *res_estancia = PQexec(conn, query_estancia);
                            char rfc_cliente[20] = "";
                            if (PQresultStatus(res_estancia) == PGRES_TUPLES_OK && PQntuples(res_estancia) > 0)
                            {
                                int dias = atoi(PQgetvalue(res_estancia, 0, 0));
                                double costo_noche = atof(PQgetvalue(res_estancia, 0, 1));
                                strcpy(rfc_cliente, PQgetvalue(res_estancia, 0, 2));
                                f.total_estancia = dias * costo_noche;
                            }
                            else
                            {
                                fprintf(stderr, "Error al obtener datos de estancia: %s\n", PQerrorMessage(conn));
                                f.total_estancia = 0.0;
                            }
                            PQclear(res_estancia);

                            // Calcular total_servicios
                            char query_servicios[256];
                            snprintf(query_servicios, sizeof(query_servicios),
                                     "SELECT COALESCE(SUM(total_servicio),0) "
                                     "FROM ConsumoServicio WHERE id_estancia = %d;",
                                     f.id_estancia);

                            PGresult *res_servicios = PQexec(conn, query_servicios);
                            if (PQresultStatus(res_servicios) == PGRES_TUPLES_OK && PQntuples(res_servicios) > 0)
                            {
                                f.total_servicios = atof(PQgetvalue(res_servicios, 0, 0));
                            }
                            else
                            {
                                fprintf(stderr, "Error al obtener consumos de servicios: %s\n", PQerrorMessage(conn));
                                f.total_servicios = 0.0;
                            }
                            PQclear(res_servicios);

                            // Calcular monto_total (total_final)
                            f.total_final = f.total_estancia + f.total_servicios;

                            // Insertar factura en la BD (usa CURRENT_DATE y CURRENT_TIME)
                            char query_factura[512];
                            snprintf(query_factura, sizeof(query_factura),
                                     "INSERT INTO Factura (fecha_factura, hora_factura, monto_total, RFC_cliente, id_estancia) "
                                     "VALUES (CURRENT_DATE, CURRENT_TIME, %.2f, '%s', %d);",
                                     f.total_final, rfc_cliente, f.id_estancia);

                            PGresult *res_factura = PQexec(conn, query_factura);
                            int confirmar_operacion = 0;
                            if (PQresultStatus(res_factura) == PGRES_COMMAND_OK)
                            {
                                printf("Factura generada correctamente (estancia %d, total $ %.2f).\n",
                                       f.id_estancia, f.total_final);
                                confirmar_operacion = 1;
                            }
                            else
                            {
                                fprintf(stderr, "Error al generar factura: %s\n", PQerrorMessage(conn));
                            }
                            PQclear(res_factura);

                            // Enviar confirmación final al maestro
                            MPI_Send(&confirmar_operacion, 1, MPI_INT, 0, CONFIRMACION, MPI_COMM_WORLD);
                        }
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
    if (!isEmpty())
    {
        liberar_conexiones();
    }
    MPI_Finalize();
    return 0;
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
        confirmar_operacion = capturaDatosUsuario(clienteX, MPI_CLIENTE, 1);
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
        int hab_ocupadas;
        MPI_Recv(&hab_ocupadas, 1, MPI_INT, 1, CONFIRMACION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        if (hab_ocupadas != CODIGO_FINALIZACION)
        {
            char mensaje_error[250];
            MPI_Recv(&mensaje_error, 250, MPI_CHAR, 1, ENVIA_DATOS, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            printf("\n");
            printf("%s", mensaje_error);
            printf("\n");
            imprimir_tiempo_t(1);
            return;
        }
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
int capturaDatosUsuario(cliente _cliente, MPI_Datatype MPI_CLIENTE, int destino_rank)
{
    int confirmar_operacion = 0;

    // Captura de datos
    printf("Nombre completo:\n");
    fgets(_cliente.nombre, sizeof(_cliente.nombre), stdin);
    quitar_salto(_cliente.nombre);

    printf("\nDirección:\n");
    fgets(_cliente.direccion, sizeof(_cliente.direccion), stdin);
    quitar_salto(_cliente.direccion);

    printf("\nNúmero telefónico:\n");
    fgets(_cliente.telefono, sizeof(_cliente.telefono), stdin);
    quitar_salto(_cliente.telefono);

    // Solo enviar si el destino_rank es el que espera el envío
    if (destino_rank == 1)
    {
        MPI_Send(&_cliente, 1, MPI_CLIENTE, destino_rank, ENVIA_CLIENTE, MPI_COMM_WORLD);
    }

    MPI_Recv(&confirmar_operacion, 1, MPI_INT, destino_rank, TAREA_FINALIZADA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    if (!confirmar_operacion)
    {
        printf("\nError al insertar cliente, intente de nuevo");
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
    int confirma = 0;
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
        printf("\n");
        printf("Seguro que desea cancelar la reservación de %s, con ID = %i ? (s/n)", rfc, id);
        printf("\n");
        int c = getchar();
        limpiarBuffer();
        if (c == 'n')
            id = CODIGO_FINALIZACION;
        MPI_Send(&id, 1, MPI_INT, 3, ENVIA_DATOS, MPI_COMM_WORLD);
    }
    else
    {
        printf("\nOcurrió un error inesperado");
    }
    MPI_Recv(&confirma, 1, MPI_INT, 3, TAREA_FINALIZADA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    if (confirma)
    {
        printf("\n");
        printf("Reservacion %i cancelada con éxito", id);
        printf("\n");
        imprimir_tiempo_r(3);
    }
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
}

int menuEstancia(void)
{
    int opc = 5;
    printf("\n");
    printf("----------MENU ESTANCIA----------");
    printf("\n");
    printf("1.-Check in\n2.-Consultar estancias\n3.-Servicios\n4.-Facturar y liberar\n5.-Atras\n");
    scanf("%d", &opc);
    limpiarBuffer();
    return opc;
}

void crearEstancia(MPI_Datatype MPI_ESTANCIA, MPI_Datatype MPI_CLIENTE)
{
    int confirmar_operacion = 0;
    int bd = 0;
    estancia estanciaX;
    cliente clienteX;

    estanciaX.id_reservacion = -1;

    // handshake con el worker para confirmar conexión a la bd
    MPI_Recv(&bd, 1, MPI_INT, 2, CONFIRMACION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    if (!bd)
    {
        printf("\n de momento no se pudo conectar con la base de datos");
        return;
    }

    printf("\n--------check in----------\n");

    // capturar rfc
    printf("ingrese el rfc del cliente: \n");
    fgets(clienteX.rfc, sizeof(clienteX.rfc), stdin);
    quitar_salto(clienteX.rfc);

    // verificar existencia del cliente
    MPI_Send(&clienteX, 1, MPI_CLIENTE, 2, CLIENTE_EXISTE, MPI_COMM_WORLD);
    MPI_Recv(&confirmar_operacion, 1, MPI_INT, 2, CLIENTE_EXISTE, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    // si no existe, capturar datos completos y enviarlos al worker
    if (confirmar_operacion == 0)
    {
        printf("nombre completo:\n");
        fgets(clienteX.nombre, sizeof(clienteX.nombre), stdin);
        quitar_salto(clienteX.nombre);

        printf("\ndirección:\n");
        fgets(clienteX.direccion, sizeof(clienteX.direccion), stdin);
        quitar_salto(clienteX.direccion);

        printf("\nnúmero telefónico:\n");
        fgets(clienteX.telefono, sizeof(clienteX.telefono), stdin);
        quitar_salto(clienteX.telefono);

        MPI_Send(&clienteX, 1, MPI_CLIENTE, 2, ENVIA_CLIENTE, MPI_COMM_WORLD);

        MPI_Recv(&confirmar_operacion, 1, MPI_INT, 2, TAREA_FINALIZADA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }

    if (!confirmar_operacion)
    {
        printf("\n error al registrar/validar cliente.\n");
        return;
    }

    // completar datos de la estancia
    strcpy(estanciaX.rfc_cliente, clienteX.rfc);
    obtenerFechaActual(estanciaX.fecha_llegada);
    obtenerHoraActual(estanciaX.hora_llegada);

    // mostrar habitaciones disponibles
    int comodin = 1;
    MPI_Send(&comodin, 1, MPI_INT, 2, ESPACIO_IMPRESION, MPI_COMM_WORLD);
    MPI_Recv(&comodin, 1, MPI_INT, 2, ESPACIO_IMPRESION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    printf("\n\ningrese el número de habitación:\n");
    scanf("%d", &estanciaX.numero_habitacion);
    limpiarBuffer();

    printf("\ningrese el número de días de estancia:\n");
    scanf("%d", &estanciaX.dias_estancia);
    limpiarBuffer();

    printf("\n¿tiene reservación previa? (s/n): \n");
    char tiene_reservacion;
    scanf(" %c", &tiene_reservacion);
    limpiarBuffer();

    if (tiene_reservacion == 's' || tiene_reservacion == 'S')
    {
        comodin = 2;
        MPI_Send(&comodin, 1, MPI_INT, 2, ESPACIO_IMPRESION, MPI_COMM_WORLD);
        MPI_Recv(&comodin, 1, MPI_INT, 2, ESPACIO_IMPRESION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        printf("\nseleccione el id de reservación de la lista mostrada:\n");
        scanf("%d", &estanciaX.id_reservacion);
        limpiarBuffer();
    }

    // enviar estancia y esperar confirmación final
    MPI_Send(&estanciaX, 1, MPI_ESTANCIA, 2, ENVIA_ESTANCIA, MPI_COMM_WORLD);
    MPI_Recv(&confirmar_operacion, 1, MPI_INT, 2, TAREA_FINALIZADA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    if (confirmar_operacion)
    {
        printf("\n estancia registrada con éxito para el cliente %s\n", estanciaX.rfc_cliente);
    }
    else
    {
        printf("\n error al registrar la estancia.\n");
    }
}

void consultarEstancias()
{
    int subop;
    printf("\n--- Consultar Estancias ---\n");
    printf("1. Estancias activas\n");
    printf("2. Últimas 100 estancias\n");
    printf("Seleccione una opción: ");
    scanf("%d", &subop);
    limpiarBuffer();

    // Enviar subopción al worker
    MPI_Send(&subop, 1, MPI_INT, 2, ESPACIO_IMPRESION, MPI_COMM_WORLD);

    // Esperar confirmación
    MPI_Recv(&subop, 1, MPI_INT, 2, ESPACIO_IMPRESION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    printf("\n--- Consulta de estancias finalizada ---\n");
}

void asignarServicios(MPI_Datatype MPI_CONSUMO_SERVICIO)
{
    int confirmar_operacion;
    int bd = 0;
    consumo_servicio cs;

    MPI_Recv(&bd, 1, MPI_INT, 2, CONFIRMACION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    if (!bd)
    {
        printf("\n De momento no se pudo conectar con la base de datos");
        return;
    }

    printf("\n--------Asignar Servicios a Estancia----------\n");

    // Mostramos estancias activas
    int comodin = 1; // comodín 1 = estancias activas
    MPI_Send(&comodin, 1, MPI_INT, 2, ESPACIO_IMPRESION, MPI_COMM_WORLD);
    MPI_Recv(&comodin, 1, MPI_INT, 2, ESPACIO_IMPRESION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    // En este punto el worker ya imprimió la tabla de estancias activas

    printf("\nIngrese el ID de la estancia:\n");
    scanf("%d", &cs.id_estancia);
    limpiarBuffer();

    // Mostrar servicios
    int comodin2 = 2; // comodín 2 = catálogo de servicios
    MPI_Send(&comodin2, 1, MPI_INT, 2, ESPACIO_IMPRESION, MPI_COMM_WORLD);
    MPI_Recv(&comodin2, 1, MPI_INT, 2, ESPACIO_IMPRESION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    // En este punto el worker ya imprimió la tabla de servicios

    // Pedimos ID de servicio
    printf("\nSeleccione el id_servicio:\n");
    scanf("%d", &cs.id_servicio);
    limpiarBuffer();

    printf("\nIngrese la cantidad:\n");
    scanf("%d", &cs.cantidad);
    limpiarBuffer();

    // Aquí no es necesario consultar la BD, el worker rank 2 lo hará al insertar.
    cs.total_servicio = 0; // se recalcula en el worker
    cs.id_consumo = 0;     // lo asigna la BD (SERIAL)

    // Aqui enviamos el struct(envia_consumo)
    MPI_Send(&cs, 1, MPI_CONSUMO_SERVICIO, 2, ENVIA_CONSUMO, MPI_COMM_WORLD);

    // Recibir confirmacion
    MPI_Recv(&confirmar_operacion, 1, MPI_INT, 2, CONFIRMACION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    if (confirmar_operacion)
    {
        printf("\n Servicio asignado correctamente a la estancia %d.\n", cs.id_estancia);
    }
    else
    {
        printf("\n Error al asignar el servicio.\n");
    }
}

void generarFactura(MPI_Datatype MPI_FACTURA)
{
    int confirmar_operacion;
    int bd = 0;
    factura f;

    // Recibir confirmación de BD del worker
    MPI_Recv(&bd, 1, MPI_INT, 2, CONFIRMACION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    if (!bd)
    {
        printf("\n De momento no se pudo conectar con la base de datos");
        return;
    }

    printf("\n--------Generar Factura y Liberar Estancia----------\n");

    // Enviar comodín y recibir confirmación de impresión
    int comodin = 1; // estancias activas
    MPI_Send(&comodin, 1, MPI_INT, 2, ESPACIO_IMPRESION, MPI_COMM_WORLD);
    int impresion_ok = 0;
    MPI_Recv(&impresion_ok, 1, MPI_INT, 2, ESPACIO_IMPRESION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    // Pedir ID de estancia
    printf("\nIngrese el ID de la estancia a facturar:\n");
    scanf("%d", &f.id_estancia);
    limpiarBuffer();

    // Inicializar y enviar struct factura
    f.id_factura = 0;
    f.total_estancia = 0.0;
    f.total_servicios = 0.0;
    f.total_final = 0.0;

    MPI_Send(&f, 1, MPI_FACTURA, 2, ENVIA_FACTURA, MPI_COMM_WORLD);

    // Recibir confirmación final
    MPI_Recv(&confirmar_operacion, 1, MPI_INT, 2, CONFIRMACION, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    if (confirmar_operacion)
    {
        printf("\n Factura generada correctamente y habitación liberada (estancia %d).\n", f.id_estancia);
    }
    else
    {
        printf("\n Error al generar la factura.\n");
    }
}

void obtenerHoraActual(char *buffer_hora)
{
    time_t tiempo_actual;
    struct tm *info_tiempo;

    time(&tiempo_actual);                    // obtiene el tiempo actual
    info_tiempo = localtime(&tiempo_actual); // lo convierte a hora local

    strftime(buffer_hora, 9, "%H:%M:%S", info_tiempo); // lo formatea como HH:MM:SS
}

void obtenerFechaActual(char *buffer_fecha)
{
    time_t tiempo_actual;
    struct tm *info_tiempo;

    time(&tiempo_actual);
    info_tiempo = localtime(&tiempo_actual);

    strftime(buffer_fecha, 12, "%Y-%m-%d", info_tiempo); // formato AAAA-MM-DD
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

    MPI_Recv(&confirma, 1, MPI_INT, 4, TAREA_FINALIZADA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
}
