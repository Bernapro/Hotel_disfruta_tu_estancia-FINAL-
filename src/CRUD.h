#ifndef CRUDABS_H
#define CRUDABS_H

#include <stdbool.h>
#include <stdio.h>
#include <libpq-fe.h>
#include "validacion.h"

int cuenta_parametros(const char* args[]);
bool f_crud(PGconn* conn, const char* args[], const char* query);
PGresult* solo_read(PGconn* conn, const char* args[], const char* query);
void imprimir_resultados(PGresult *resultado);

#endif