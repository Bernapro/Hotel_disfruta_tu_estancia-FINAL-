#ifndef DEFINIR_DATOS_H
#define DEFINIR_DATOS_H

#include <mpi.h>

#define NCAMPOS_CLIENTE 4 //constante para en numero de atributos del cliente
#define NCAMPOS_RESERVACION 4

//definición de la estructura
typedef struct
{
    char nombre[80];
    char rfc[15];
    char telefono[15];
    char direccion[40];
}cliente;
typedef struct
{
    int id;
    char fecha_llegada[12];
    char fecha_salida[12];
    char cliente[15];
}reservacion;

//funcion para cargar y confirmar el tipo de dato cliente
void cargar_struct_cliente(MPI_Datatype *MPI_CLIENTE, cliente* carga_cliente);
void cargar_struct_reservacion(MPI_Datatype *MPI_RESERVACION, reservacion* carga_reservacion);
#endif