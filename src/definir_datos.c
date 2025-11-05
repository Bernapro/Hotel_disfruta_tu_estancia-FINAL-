#include "definir_datos.h"


void cargar_struct_cliente(MPI_Datatype *MPI_CLIENTE, cliente* carga_cliente)
{
    int elementos_por_campo[NCAMPOS_CLIENTE] = {80, 15, 15, 40};//elementos por cada atributo del cliente
    MPI_Datatype tipos_de_datos[NCAMPOS_CLIENTE] = {MPI_CHAR, MPI_CHAR, MPI_CHAR, MPI_CHAR};//tipo de cada atributo
    MPI_Aint punteros[NCAMPOS_CLIENTE];//punteros para mapear la memoria que ocupa un struct cliente
    MPI_Aint puntero_inicial;//el puntero de referencia
    MPI_Get_address(carga_cliente, &puntero_inicial);//se obtiene la referencia
    MPI_Get_address(&(*carga_cliente).nombre, &punteros[0]);//se obtienen las demás referencias de los campos
    MPI_Get_address(&(*carga_cliente).rfc, &punteros[1]);
    MPI_Get_address(&(*carga_cliente).telefono, &punteros[2]);
    MPI_Get_address(&(*carga_cliente).direccion, &punteros[3]);
    for (int i = 0; i < NCAMPOS_CLIENTE; i++) {
        punteros[i] = MPI_Aint_diff(punteros[i], puntero_inicial); //Se calcula el 'desplacamiento' en la memoria, necesario para saber cual es el alcance en memoria de una estructura cliente
    }
    MPI_Type_create_struct(NCAMPOS_CLIENTE, elementos_por_campo, punteros, tipos_de_datos, MPI_CLIENTE);//se crea el struct
    MPI_Type_commit(MPI_CLIENTE);//se confirma
}
void cargar_struct_reservacion(MPI_Datatype *MPI_RESERVACION, reservacion* carga_reservacion){
    int elementos_por_campo[NCAMPOS_RESERVACION] = {1, 12, 12, 15};//elementos por cada atributo del cliente
    MPI_Datatype tipos_de_datos[NCAMPOS_RESERVACION] = {MPI_INT, MPI_CHAR, MPI_CHAR, MPI_CHAR};//tipo de cada atributo
    MPI_Aint punteros[NCAMPOS_RESERVACION];//punteros para mapear la memoria que ocupa un struct cliente
    MPI_Aint puntero_inicial;//el puntero de referencia
    MPI_Get_address(carga_reservacion, &puntero_inicial);//se obtiene la referencia
    MPI_Get_address(&(*carga_reservacion).id, &punteros[0]);//se obtienen las demás referencias de los campos
    MPI_Get_address(&(*carga_reservacion).fecha_llegada, &punteros[1]);
    MPI_Get_address(&(*carga_reservacion).fecha_salida, &punteros[2]);
    MPI_Get_address(&(*carga_reservacion).cliente, &punteros[3]);
    for (int i = 0; i < NCAMPOS_CLIENTE; i++) {
        punteros[i] = MPI_Aint_diff(punteros[i], puntero_inicial); //Se calcula el 'desplacamiento' en la memoria, necesario para saber cual es el alcance en memoria de una estructura cliente
    }
    MPI_Type_create_struct(NCAMPOS_CLIENTE, elementos_por_campo, punteros, tipos_de_datos, MPI_RESERVACION);//se crea el struct
    MPI_Type_commit(MPI_RESERVACION);//se confirma
}