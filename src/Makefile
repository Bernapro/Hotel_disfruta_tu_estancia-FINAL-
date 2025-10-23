# ---------------------------------------------------------------
#       Makefile para Proyecto C con Estructura Plana en src/
#              (Adaptado de la versión MVC)
# ---------------------------------------------------------------

# 1. VARIABLES DEL COMPILADOR Y BANDERAS
CC = mpicc
CFLAGS = -Wall -Wextra -g

# 2. VARIABLES DEL PROYECTO
TARGET = exe
# --- CAMBIO 1: Ahora solo incluimos el directorio actual (.) ---
PROJECT_INCLUDES = -I.

# 3. DEPENDENCIAS EXTERNAS (PostgreSQL) - Automático con pkg-config
# (Esto se mantiene igual)
POSTGRES_INCLUDES = $(shell pkg-config --cflags libpq)
POSTGRES_LIBS = $(shell pkg-config --libs libpq)

# 4. COMBINACIÓN DE VARIABLES Y ARCHIVOS
INCLUDES = $(PROJECT_INCLUDES) $(POSTGRES_INCLUDES)
LIBS = $(POSTGRES_LIBS)

# --- CAMBIO 2: Buscar archivos .c solo en el directorio actual ---
SOURCES = $(wildcard *.c)
OBJECTS = $(SOURCES:.c=.o)

# 5. REGLAS DE CONSTRUCCIÓN
all:
	@echo "--- Compilando el proyecto (Estructura Plana en src/) ---"
	@$(MAKE) $(TARGET)

$(TARGET): $(OBJECTS)
	@echo "--- Enlazando para crear $(TARGET) ---"
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
	@echo "--- ¡Proyecto compilado exitosamente! ---"

# La regla genérica %.o: %.c funciona perfectamente para una estructura plana
%.o: %.c
	@echo "Compilando $<..."
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# 6. REGLAS ADICIONALES
clean:
	@echo "--- Limpiando archivos compilados ---"
	rm -f $(TARGET) $(OBJECTS)

.PHONY: all clean
