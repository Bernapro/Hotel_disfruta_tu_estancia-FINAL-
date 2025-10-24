
#include "validacion.h"

bool validar_filas(PGresult* resultado){
    int noFilas = PQntuples(resultado);
    bool estado = (noFilas > 0);
    if (!estado)
    {
        printf("La consulta no produjo ningún registro\n");
    }
    return estado;
}

bool estatus_conexion(PGconn* conn){

    bool estado = (PQstatus(conn) == CONNECTION_OK);
    return estado;
}

bool estatus_resultado(PGresult* resultado, PGconn* conn){
    ExecStatusType estado_r = PQresultStatus(resultado);
    bool estado = (estado_r == PGRES_COMMAND_OK || estado_r == PGRES_TUPLES_OK || estado_r == PGRES_SINGLE_TUPLE);
    if (!estado)
    {
        printf("\nError en la operación: %s\n", PQerrorMessage(conn));
    }
    
    return estado; 
}

bool validar_proceso(PGresult* resultado, PGconn* conn){
    bool estado = false;
    estado = estatus_resultado(resultado, conn);

    if (estado)
    {
        if (PQresultStatus(resultado) == PGRES_TUPLES_OK || PQresultStatus(resultado) == PGRES_SINGLE_TUPLE)
        {
            estado = validar_filas(resultado);
        }
        
    }
    return estado;
}