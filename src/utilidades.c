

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