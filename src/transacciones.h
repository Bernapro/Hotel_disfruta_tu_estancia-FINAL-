#ifndef TRANSACCIONES_H
#define TRANSACCIONES_H
#include <libpq-fe.h>
#include <stdbool.h>

void __begin(PGconn* conn);
void __commit(PGconn* conn);
void __rollback(PGconn* conn);
void __savepoint(PGconn* conn);
bool verificar_conexion(PGconn* conn);

#endif