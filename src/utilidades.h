#ifndef UTILIDADES_H
#define UTILIDADES_H

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <errno.h>
#include <ctype.h>

void quitar_salto(char* cad);
char* entero_a_cadena(int valor);
void quitar_espacios(char* cad);
bool es_entero_valido(const char* token);
#endif