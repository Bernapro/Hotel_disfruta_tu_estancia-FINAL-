#include "gestionarConexiones.h"
// variables globales para inicio y fin de la lista
struct conx *lista = NULL;
struct conx *final = NULL;

// crea la conexión, utilizando los archivos .pg_service.conf y .pgpass
// se recibe el rank como argumento para saber si algún núcleo en específico falla
PGconn *crear_conn(char *nombreservicio, int rank)
{
    PGconn *conn = NULL;
    char db[20] = "service=";
    size_t longitud = (sizeof(db) - strlen(db) - 1); // cálculo sobre el espacio disponible en db
    strncat(db, nombreservicio, longitud);           // concatenar para formato 'service=nombredb'
    conn = PQconnectdb(db);                          // retorna instancia de conexión
    if (PQstatus(conn) != CONNECTION_OK)
    { // validar conexión
        fprintf(stderr, "[Proceso %d] Conexión fallida: %s\n", rank, PQerrorMessage(conn));
        PQfinish(conn); // imprimir error y cerrar canal
        return NULL;
    }
    return conn; // retornar instancia
}

// simplemente verifica si no hay nada en la lista
bool isEmpty(void)
{
    return (lista == NULL);
}

// busca entre todas las conexiones creadas, retorna la coincidencia
struct conx *buscar(char *nombreservicio)
{
    if (isEmpty() || nombreservicio == NULL)
        return NULL; // si no hay nada retorna aquí
    struct conx *buff = lista;
    while (buff != NULL)
    { // iterar sobre la lista
        if (strcmp(buff->servicio, nombreservicio) == 0)
        {                // compara el nombre
            return buff; // si coincide retorna la instancia
        }
        buff = buff->sig; // buff recorre la lista
    }
    return NULL; // retorna NULL si no hay coincidencias
}

// ingresa nueva instancia a la lista
bool push(struct conx *nuevo)
{
    if (nuevo == NULL)
        return false;
    if (isEmpty())
    { // si es la primera simplemente la apuntamos
        lista = nuevo;
        final = nuevo;
    }
    else
    {
        final->sig = nuevo; // solo se modifica el final, la variable lista es constante y guarda la primera instancia
        final = nuevo;
    }
    nuevo->sig = NULL;
    return true; // retorna verdadero si todo sale bien
}

// Obtiene la conexión, si no existe la crea
PGconn *obtener_conn(char *nombreservicio, int rank)
{
    if (nombreservicio == NULL)
        return NULL;
    struct conx *resultado = buscar(nombreservicio); // buscar conexión
    if (resultado != NULL)
    { // si fue encontrada se retorna
        return resultado->conn;
    }

    PGconn *nueva_conn = crear_conn(nombreservicio, rank); // si no se encontró, se crea
    if (nueva_conn != NULL)
    {
        struct conx *nuevo = malloc(sizeof(struct conx));
        if (nuevo != NULL)
        {                                             // se añaden valores a los campos
            nuevo->servicio = strdup(nombreservicio); // strdup() duplica una cadena asignando memoria dinámica para la copia
            nuevo->conn = nueva_conn;
            nuevo->sig = NULL;
            if (push(nuevo))
            { // se añade a la lista y se retorna
                return nuevo->conn;
            }
            else
            { // se evitan fugas de memoria en caso que push() devuelva false
                free(nuevo->servicio);
                free(nuevo);
                PQfinish(nueva_conn);
            }
        }
        else
        { // si algo falla se limpia la conexión
            PQfinish(nueva_conn);
        }
    }
    return NULL; // si no ha retornado antes de este punto no sé lo que voy a hacer
}

void liberar_conexiones(void)
{
    struct conx *actual = lista;
    struct conx *siguiente = NULL;

    while (actual != NULL)
    {
        siguiente = actual->sig;
        PQfinish(actual->conn);
        free(actual->servicio);
        free(actual);
        actual = siguiente;
    }
    lista = NULL;
    final = NULL;

    printf("memoria liberada\n");
}
