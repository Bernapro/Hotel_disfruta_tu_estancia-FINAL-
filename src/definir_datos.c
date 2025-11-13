#include "definir_datos.h"

void cargar_struct_cliente(MPI_Datatype *MPI_CLIENTE, cliente *carga_cliente)
{
    int elementos_por_campo[NCAMPOS_CLIENTE] = {80, 15, 15, 40};
    MPI_Datatype tipos_de_datos[NCAMPOS_CLIENTE] = {MPI_CHAR, MPI_CHAR, MPI_CHAR, MPI_CHAR};
    MPI_Aint punteros[NCAMPOS_CLIENTE];
    MPI_Aint puntero_inicial;

    MPI_Get_address(carga_cliente, &puntero_inicial);
    MPI_Get_address(&carga_cliente->nombre, &punteros[0]);
    MPI_Get_address(&carga_cliente->rfc, &punteros[1]);
    MPI_Get_address(&carga_cliente->telefono, &punteros[2]);
    MPI_Get_address(&carga_cliente->direccion, &punteros[3]);

    for (int i = 0; i < NCAMPOS_CLIENTE; i++)
    {
        punteros[i] = MPI_Aint_diff(punteros[i], puntero_inicial);
    }

    MPI_Type_create_struct(NCAMPOS_CLIENTE, elementos_por_campo, punteros, tipos_de_datos, MPI_CLIENTE);
    MPI_Type_commit(MPI_CLIENTE);
}

void cargar_struct_reservacion(MPI_Datatype *MPI_RESERVACION, reservacion *carga_reservacion)
{
    int elementos_por_campo[NCAMPOS_RESERVACION] = {1, 12, 12, 15};
    MPI_Datatype tipos_de_datos[NCAMPOS_RESERVACION] = {MPI_INT, MPI_CHAR, MPI_CHAR, MPI_CHAR};
    MPI_Aint punteros[NCAMPOS_RESERVACION];
    MPI_Aint puntero_inicial;

    MPI_Get_address(carga_reservacion, &puntero_inicial);
    MPI_Get_address(&carga_reservacion->id, &punteros[0]);
    MPI_Get_address(&carga_reservacion->fecha_llegada, &punteros[1]);
    MPI_Get_address(&carga_reservacion->fecha_salida, &punteros[2]);
    MPI_Get_address(&carga_reservacion->cliente, &punteros[3]);

    for (int i = 0; i < NCAMPOS_RESERVACION; i++)
    {
        punteros[i] = MPI_Aint_diff(punteros[i], puntero_inicial);
    }

    MPI_Type_create_struct(NCAMPOS_RESERVACION, elementos_por_campo, punteros, tipos_de_datos, MPI_RESERVACION);
    MPI_Type_commit(MPI_RESERVACION);
}

void cargar_struct_estancia(MPI_Datatype *MPI_ESTANCIA, estancia *carga_estancia)
{
    int elementos_por_campo[NCAMPOS_ESTANCIA] = {1, 12, 9, 1, 15, 1, 1};
    MPI_Datatype tipos_de_datos[NCAMPOS_ESTANCIA] = {
        MPI_INT, MPI_CHAR, MPI_CHAR, MPI_INT, MPI_CHAR, MPI_INT, MPI_INT};
    MPI_Aint punteros[NCAMPOS_ESTANCIA];
    MPI_Aint puntero_inicial;

    MPI_Get_address(carga_estancia, &puntero_inicial);
    MPI_Get_address(&carga_estancia->id_estancia, &punteros[0]);
    MPI_Get_address(&carga_estancia->fecha_llegada, &punteros[1]);
    MPI_Get_address(&carga_estancia->hora_llegada, &punteros[2]);
    MPI_Get_address(&carga_estancia->dias_estancia, &punteros[3]);
    MPI_Get_address(&carga_estancia->rfc_cliente, &punteros[4]);
    MPI_Get_address(&carga_estancia->numero_habitacion, &punteros[5]);
    MPI_Get_address(&carga_estancia->id_reservacion, &punteros[6]);

    for (int i = 0; i < NCAMPOS_ESTANCIA; i++)
    {
        punteros[i] = MPI_Aint_diff(punteros[i], puntero_inicial);
    }

    MPI_Type_create_struct(NCAMPOS_ESTANCIA, elementos_por_campo, punteros, tipos_de_datos, MPI_ESTANCIA);
    MPI_Type_commit(MPI_ESTANCIA);
}

void cargar_struct_consumo_servicio(MPI_Datatype *MPI_CONSUMO_SERVICIO, consumo_servicio *carga_consumo)
{
    int elementos_por_campo[NCAMPOS_CONSUMO_SERVICIO] = {1, 1, 1, 1, 1};
    MPI_Datatype tipos_de_datos[NCAMPOS_CONSUMO_SERVICIO] = {
        MPI_INT, MPI_INT, MPI_INT, MPI_INT, MPI_DOUBLE};
    MPI_Aint punteros[NCAMPOS_CONSUMO_SERVICIO];
    MPI_Aint puntero_inicial;

    MPI_Get_address(carga_consumo, &puntero_inicial);
    MPI_Get_address(&carga_consumo->id_consumo, &punteros[0]);
    MPI_Get_address(&carga_consumo->id_servicio, &punteros[1]);
    MPI_Get_address(&carga_consumo->id_estancia, &punteros[2]);
    MPI_Get_address(&carga_consumo->cantidad, &punteros[3]);
    MPI_Get_address(&carga_consumo->total_servicio, &punteros[4]);

    for (int i = 0; i < NCAMPOS_CONSUMO_SERVICIO; i++)
    {
        punteros[i] = MPI_Aint_diff(punteros[i], puntero_inicial);
    }

    MPI_Type_create_struct(NCAMPOS_CONSUMO_SERVICIO, elementos_por_campo, punteros, tipos_de_datos, MPI_CONSUMO_SERVICIO);
    MPI_Type_commit(MPI_CONSUMO_SERVICIO);
}

void cargar_struct_factura(MPI_Datatype *MPI_FACTURA, factura *carga_factura)
{
    // Cada campo ocupa 1 elemento excepto los double que también se cuentan como 1
    int elementos_por_campo[NCAMPOS_FACTURA] = {1, 1, 1, 1, 1};
    MPI_Datatype tipos_de_datos[NCAMPOS_FACTURA] = {
        MPI_INT,    // id_factura
        MPI_INT,    // id_estancia
        MPI_DOUBLE, // total_estancia
        MPI_DOUBLE, // total_servicios
        MPI_DOUBLE  // total_final
    };
    MPI_Aint punteros[NCAMPOS_FACTURA];
    MPI_Aint puntero_inicial;

    // Obtenemos las direcciones de cada campo
    MPI_Get_address(carga_factura, &puntero_inicial);
    MPI_Get_address(&carga_factura->id_factura, &punteros[0]);
    MPI_Get_address(&carga_factura->id_estancia, &punteros[1]);
    MPI_Get_address(&carga_factura->total_estancia, &punteros[2]);
    MPI_Get_address(&carga_factura->total_servicios, &punteros[3]);
    MPI_Get_address(&carga_factura->total_final, &punteros[4]);

    // Ajustamos offsets relativos
    for (int i = 0; i < NCAMPOS_FACTURA; i++)
    {
        punteros[i] = MPI_Aint_diff(punteros[i], puntero_inicial);
    }

    // Creamos el tipo MPI
    MPI_Type_create_struct(NCAMPOS_FACTURA, elementos_por_campo, punteros, tipos_de_datos, MPI_FACTURA);
    MPI_Type_commit(MPI_FACTURA);
}
