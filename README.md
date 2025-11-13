# Hotel_disfruta_tu_estancia-FINAL-

Repositorio para proyecto final de la materia: Programación distribuida y en paralelo

Proyecto realizado con MPI
Cantidad de núcleos para tener todas las funciones: 5

Para compilar el proyecto se necesita incluir las rutas de libpq, y usar el wrapper mpigcc, para saltar este proceso incluimos un
Makefile con las rutas de los recursos 'hardcodeadas', esto lo hace portable para cualquier distro de Linux o SO basados en UNIX que cuenten
con GNU make, y claro, tengan las dependencias instaladas: alguna implementación de MPI (OpenMPI o MPICH), pkg-config y libpq, en
caso de ejecutar en macOS (usa BSD make) se debe instalar GNU make y ejecutar como 'gmake' en lugar de solo 'make', esto se debe al
uso de funciones como $(SHELL) o $(WILDCARD) que son exclusivas de GNU make o bien ejecutar con mpicc e incluyendo las rutas necesarias.

Antes de correr el programa (mpirun -np(numeroDeNucleos) ./nombreEjecutable) asegurese de tener los archivos '.pgpass' y '.pg_service.conf'
configurados correctamente para la BD, ya que en el programa solo se ocupan los servicios por nombre PostgreSQL se encarga de buscar en
estos archivos las credenciales para acceder a la BD. Los archivos deben contar con las siguientes estructuras:

Para '.pg_service.conf':

[hotel] --> Nombre del servicio, en el programa se usa 'Hotel' como nombre, si quiere ejecutar sin cambiar nada no modifique esta línea
host=localhost --> IP del host de la DB
port=5432 --> Puerto default de postgres
dbname=hoteldb --> Nombre de la db, este lo puede cambiar, no afecta en nada mientras exista la db y el contenido sea el esperado por el programa
user=postgres --> Usuario con el que desea conectarse

Nota\*: Tome las flechas(-->) como comentarios y no los coloque en ninguno de sus archivos.

Para '.pgpass':

localhost:5432:hoteldb:postgres:hola1

--> IP_del_host:puerto:nombredb:usuario:contraseña
--> Tenga en cuenta que los datos del '.pgpass' deben coincidir con los de '.pg_service.conf' (ip, puerto, nombredb y usuario), lo único que
--> se añade es la contraseña
--> Puede añadir más servicios en ambos archivos, pero cada servicio que esté en '.pg_service.conf' debe coincidir con una línea de '.pgpass'
--> para que pueda identificar que contraseña usar.

Con esto es suficiente para ejecutar el proyecto, usted puede revisar que en la implementación de la librería gestionarConexiones(.c)
se usa PQconnectdb(db) donde 'db' es una cadena con claúsula "service =".
