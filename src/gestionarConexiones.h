
#ifndef GESTIONAR_CONEXIONES_H
#define GESTIONAR_CONEXIONES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libpq-fe.h>
#include <stdbool.h>

/*Esta es una biblioteca que gestiona los servicios de conexión de BDD mediante el patrón singleton,
utiliza una lista (FIFO) para guardar cada 'instancia' de conexión, es decir que cada canal de
comunicación solo es abierto una sola vez y se reutiliza a lo largo de todo el programa*/

// definición de la estructura
struct conx
{
    char *servicio;   // nombre del servicio definido de antemano en pg_service.config
    PGconn *conn;     // instancia del canal de conexión
    struct conx *sig; // puntero de enlace a la siguiente conexión (si se ocupan más de una)
};

// definición de las funciones
PGconn *crear_conn(char *nombreservicio, int rank);
struct conx *buscar(char *nombreservicio);
bool isEmpty(void);
bool push(struct conx *nuevo);
PGconn *obtener_conn(char *nombreservicio, int rank);
void liberar_conexiones(void);

#endif