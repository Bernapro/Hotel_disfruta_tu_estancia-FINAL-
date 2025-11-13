#ifndef DEFINIR_DATOS_H
#define DEFINIR_DATOS_H

#include <mpi.h>

#define NCAMPOS_CLIENTE 4     // constante para eL numero de atributos del cliente
#define NCAMPOS_RESERVACION 4 // no hace falta decir q es
#define NCAMPOS_ESTANCIA 7
#define NCAMPOS_CONSUMO_SERVICIO 5
#define NCAMPOS_FACTURA 5

// definición de la estructura
typedef struct
{
    char nombre[80];
    char rfc[15];
    char telefono[15];
    char direccion[40];
} cliente;
typedef struct
{
    int id;
    char fecha_llegada[12];
    char fecha_salida[12];
    char cliente[15];
} reservacion;

typedef struct
{
    int id_estancia;
    char fecha_llegada[12];
    char hora_llegada[9];
    int dias_estancia;
    char rfc_cliente[15];
    int numero_habitacion;
    int id_reservacion;
} estancia;

typedef struct
{
    int id_consumo;
    int id_servicio;
    int id_estancia;
    int cantidad;
    double total_servicio;
} consumo_servicio;

typedef struct
{
    int id_factura;
    int id_estancia;
    double total_estancia;
    double total_servicios;
    double total_final;
} factura;

// funciones para cargar y confirmar los tipos de dato
void cargar_struct_cliente(MPI_Datatype *MPI_CLIENTE, cliente *carga_cliente);
void cargar_struct_reservacion(MPI_Datatype *MPI_RESERVACION, reservacion *carga_reservacion);
void cargar_struct_estancia(MPI_Datatype *MPI_ESTANCIA, estancia *carga_estancia);
void cargar_struct_consumo_servicio(MPI_Datatype *MPI_CONSUMO_SERVICIO, consumo_servicio *carga_consumo);
void cargar_struct_factura(MPI_Datatype *MPI_FACTURA, factura *carga_factura);

#endif