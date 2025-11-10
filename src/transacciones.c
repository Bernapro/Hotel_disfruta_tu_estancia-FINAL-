#include "transacciones.h"

void __begin(PGconn* conn){
    if (verificar_conexion(conn))
    {
        PGresult* res = PQexec(conn, "BEGIN");
        if (PQresultStatus(res) != PGRES_COMMAND_OK)
        {
            __rollback(conn);
        }
        PQclear(res);
    }
    
}
void __commit(PGconn* conn){
    if (verificar_conexion(conn))
    {
        PGresult* res = PQexec(conn, "COMMIT");
        if (PQresultStatus(res) != PGRES_COMMAND_OK)
        {
            __rollback(conn);
        }
        PQclear(res);
    }
}
void __rollback(PGconn* conn){
    if (verificar_conexion(conn))
    {
        PGresult* res = PQexec(conn, "ROLLBACK");
        if (PQresultStatus(res) != PGRES_COMMAND_OK)
        {
            //nose
        }
        PQclear(res);
    }
}

/*void __savepoint(PGconn* conn){
    //si lo van a ocupar hagan la lógica, yo no xd   
}*/

bool verificar_conexion(PGconn* conn){
    if (PQstatus(conn) != CONNECTION_OK)
    {
        return false;
    }
    return true;
}
