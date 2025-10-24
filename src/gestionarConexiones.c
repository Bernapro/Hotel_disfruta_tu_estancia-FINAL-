#include "gestionarConexiones.h"

struct conx *lista = NULL;
struct conx *final = NULL;

PGconn* crear_conn(char* nombreservicio, int rank){
    PGconn* conn = NULL;
    char db[20] = "service=";
    size_t longitud = (sizeof(db) - strlen(db) - 1);
    strncat(db,nombreservicio, longitud);
    conn = PQconnectdb(db);
    if (PQstatus(conn) != CONNECTION_OK) {
        fprintf(stderr, "[Proceso %d] Conexión fallida: %s\n", rank, PQerrorMessage(conn));
        PQfinish(conn);
        return NULL;
    }
    return conn;
}

bool isEmpty(void){
    return (lista == NULL);
}

struct conx* buscar(char* nombreservicio){
    if (isEmpty() || nombreservicio == NULL) return NULL;
    struct conx* buff = lista;
    while (buff != NULL){
        if (strcmp(buff->servicio, nombreservicio) == 0) {
            return buff;
        }
        buff = buff->sig;
    }
    return NULL;
}

bool push(struct conx* nuevo) {
    if (nuevo == NULL) return false;
    if (isEmpty()) {
        lista = nuevo;
        final = nuevo;
    } else {
        final->sig = nuevo;
        final = nuevo;
    }
    nuevo->sig = NULL; 
    return true;
}

PGconn* obtener_conn(char* nombreservicio, int rank) {
    if (nombreservicio == NULL) return NULL;
    struct conx* resultado = buscar(nombreservicio);
    if (resultado != NULL) {
        return resultado->conn;
    }

    PGconn* nueva_conn = crear_conn(nombreservicio, rank);
    if (nueva_conn != NULL) {
        struct conx* nuevo = malloc(sizeof(struct conx));
        if (nuevo != NULL) {
            nuevo->servicio = strdup(nombreservicio);
            nuevo->conn = nueva_conn;
            nuevo->sig = NULL;
            if (push(nuevo)) {
                return nuevo->conn;
            } else {
                free(nuevo->servicio);
                free(nuevo);
                PQfinish(nueva_conn);
            }
        } else {
            PQfinish(nueva_conn);
        }
    }
    return NULL;
}
