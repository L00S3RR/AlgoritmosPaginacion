# Makefile para Simulador de Algoritmos de Reemplazo de Páginas
# Compilador: MinGW-w64

CXX = g++
WINDRES = windres
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -DUNICODE -D_UNICODE
LDFLAGS = -mwindows -lpdh -lpsapi -lgdi32 -lcomctl32 -luser32 -lkernel32

# Archivos fuente
SOURCES = main.cpp gui.cpp algorithms.cpp system_monitor.cpp
HEADERS = gui.h algorithms.h system_monitor.h utils.h
RESOURCES = resources.rc
MANIFEST = manifest.xml

# Archivos objeto
OBJECTS = $(SOURCES:.cpp=.o)
RES_OBJ = resources.o

# Nombre del ejecutable
TARGET = Algoritmos.exe

# Regla principal
all: $(TARGET)

# Enlazar
$(TARGET): $(OBJECTS) $(RES_OBJ)
	$(CXX) -o $@ $^ $(LDFLAGS)
	@echo "Compilación completada: $(TARGET)"

# Compilar archivos fuente
%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Compilar recursos
$(RES_OBJ): $(RESOURCES) $(MANIFEST)
	$(WINDRES) $(RESOURCES) -o $(RES_OBJ)

# Limpiar
clean:
	del /Q *.o $(TARGET) 2>nul || rm -f *.o $(TARGET)

# Recompilar todo
rebuild: clean all

# Compilación rápida sin recursos (para pruebas)
quick:
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCES) $(LDFLAGS)

# Ejecutar
run: $(TARGET)
	./$(TARGET)

.PHONY: all clean rebuild quick run
