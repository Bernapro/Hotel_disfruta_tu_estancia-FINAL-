#include "CRUD.h"

void imprimir_resultados(PGresult *resultado)
{
    int filas = PQntuples(resultado);
    int columnas = PQnfields(resultado);
    for (int i = 0; i < columnas; i++)
    {
        printf("%-20s", PQfname(resultado, i));
    }
    printf("\n");
    for (int i = 0; i < columnas; i++)
    {
        printf("--------------------");
    }
    printf("\n");
    for (int i = 0; i < filas; i++)
    {
        for (int j = 0; j < columnas; j++)
        {
            printf("%-20s", PQgetvalue(resultado, i, j));
        }
        printf("\n");
    }
    PQclear(resultado);
}

int cuenta_parametros(const char *args[])
{
    int count = 0;
    if (args != NULL)
    {
        while (args[count] != NULL)
        {
            count++;
        }
    }
    return count;
}

bool f_crud(PGconn *conn, const char *args[], char *query)
{

    if (!estatus_conexion(conn))
        return false;

    int n_args = cuenta_parametros(args);
    PGresult *resultado = PQexecParams(conn, query, n_args, NULL, args, NULL, NULL, 0);

    if (!validar_proceso(resultado, conn))
    {
        PQclear(resultado);
        return false;
    }
    PQclear(resultado);
    return true;
}

PGresult *solo_leer(PGconn *conn, const char *args[], char *query)
{
    if (!estatus_conexion(conn))
        return NULL;

    int n_args = cuenta_parametros(args);
    PGresult *resultado = PQexecParams(conn, query, n_args, NULL, args, NULL, NULL, 0);

    if (!validar_proceso(resultado, conn))
    {
        PQclear(resultado);
        return NULL;
    }
    return resultado;
}