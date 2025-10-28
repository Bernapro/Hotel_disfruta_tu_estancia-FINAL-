#ifndef DEFINIR_DATOS_H
#define DEFINIR_DATOS_H

#include <mpi.h>

#define NCAMPOS_CLIENTE 5 //constante para en numero de atributos del cliente

//definición de la estructura
typedef struct
{
    int id;
    char nombre[80];
    char rfc[15];
    char telefono[15];
    char direccion[40];
}cliente;
//funcion para cargar y confirmar el tipo de dato cliente
void cargar_struct_cliente(MPI_Datatype *MPI_CLIENTE, cliente* carga_cliente);


#endif