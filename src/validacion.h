#ifndef VALIDACION_H
#define VALIDACION_H

#include <stdlib.h>
#include <stdio.h>
#include <libpq-fe.h>
#include <stdbool.h>

bool estatus_conexion(PGconn* conn);
bool estatus_resultado(PGresult* resultado, PGconn* conn);
bool validar_filas(PGresult* resultado);
bool validar_proceso(PGresult* resultado, PGconn* conn);

#endif