

#include "utilidades.h"

void quitar_salto(char *cad){
    cad[strcspn(cad, "\n")] = '\0';
}

char* entero_a_cadena(int valor){
    size_t longitud = snprintf(NULL, 0, "%i", valor);
    char* cadena = (char*) malloc(longitud + 1);
    if (!cadena) {
        perror("No se asignó memoria");
        return NULL;
    }

    snprintf(cadena, longitud + 1, "%i", valor);

    return cadena;
}

void quitar_espacios(char* cad){
if (cad == NULL) return;

    char *escritura = cad; 
    char *lectura = cad;  

    while (*lectura != '\0') {
        if (!isspace((unsigned char)*lectura)) {
            *escritura = *lectura;
            escritura++;
        }
        lectura++;
    }
    *escritura = '\0';
}

bool es_entero_valido(const char* token) {
    if (token == NULL || *token == '\0') {
        return false;
    }
    char* endptr;
    errno = 0; 
    long val = strtol(token, &endptr, 10);
    (void)val; //hago el cast pa q no me marque un warning el compilador
    if (errno == ERANGE) {
        return false; 
    }
    if (endptr == token) {
        return false;
    }
    if (*endptr != '\0') {
        return false;
    }
    return true;
}