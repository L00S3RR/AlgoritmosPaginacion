# Simulador de Algoritmos de Reemplazo de Páginas + Monitor de Sistema

Aplicación de escritorio para Windows que incluye:
1. **Simulador de algoritmos de reemplazo de páginas** con visualización paso a paso
2. **Monitor de sistema en tiempo real** que muestra métricas del sistema operativo

## Requisitos

- Windows 10/11
- MinGW-w64 (g++ con soporte para C++17)
- Permisos de administrador (para algunas métricas del monitor)

## Compilación

### Con Make (recomendado)

```bash
cd D:\Nilson\S.O\Algoritmos
mingw32-make
```

### Compilación directa

```bash
g++ -std=c++17 -o Algoritmos.exe main.cpp gui.cpp algorithms.cpp system_monitor.cpp -mwindows -lpdh -lpsapi -lgdi32 -lcomctl32 -luser32 -lkernel32
```

### Comandos adicionales del Makefile

```bash
mingw32-make clean    # Limpiar archivos compilados
mingw32-make rebuild  # Recompilar todo
mingw32-make quick    # Compilación rápida sin recursos
mingw32-make run      # Compilar y ejecutar
```

## Uso

### Pestaña: Simulador de Algoritmos

1. **Ingrese la secuencia de páginas** separadas por comas (ej: `1,2,3,4,1,2,5,1,2,3,4,5`)
2. **Configure el número de marcos** (frames) de memoria
3. **Seleccione el algoritmo** a simular:
   - FIFO
   - Segunda Oportunidad
   - NRU (Not Recently Used)
   - LRU (Least Recently Used)
   - Working Set
   - Clock
   - WSClock
   - Óptimo

4. **Parámetros adicionales** (según el algoritmo):
   - **Tau (τ)**: Para Working Set y WSClock - define el tamaño de la ventana temporal
   - **Reset R**: Para NRU - intervalo para resetear los bits de referencia

5. **Controles de ejecución**:
   - **Ejecutar Todo**: Muestra el resultado completo
   - **Paso a Paso**: Avanza una referencia a la vez
   - **Reiniciar**: Limpia los resultados

6. **La tabla muestra**:
   - Número de paso
   - Página referenciada
   - Estado de cada marco (B0, B1, B2, ...)
   - Bits R y M (para algoritmos que los usan)
   - Posición del puntero (para Clock/WSClock)
   - Si hubo fallo de página
   - Página víctima (si hubo reemplazo)
   - Notas explicativas

### Pestaña: Monitor del Sistema

1. **Iniciar Monitor**: Comienza la recolección de métricas
2. **Detener Monitor**: Pausa la recolección
3. **Intervalo (ms)**: Frecuencia de actualización (por defecto 1000ms)
4. **Limpiar Log**: Limpia el registro de eventos

**Métricas mostradas**:
- Uso de CPU (%)
- Interrupciones por segundo
- Cambios de contexto por segundo
- Llamadas al sistema por segundo
- Uso de memoria física
- Fallos de página por segundo
- Páginas leídas/escritas por segundo
- Número de procesos, hilos y handles
- Lista de los 10 procesos con mayor uso de memoria

## Algoritmos Implementados

### FIFO (First In First Out)
Reemplaza la página que lleva más tiempo en memoria.

### Segunda Oportunidad
Variante de FIFO que da una "segunda oportunidad" a páginas con bit de referencia activo.

### NRU (Not Recently Used)
Clasifica páginas en 4 clases según bits R (referenciado) y M (modificado):
- Clase 0: R=0, M=0
- Clase 1: R=0, M=1
- Clase 2: R=1, M=0
- Clase 3: R=1, M=1

Reemplaza una página de la clase más baja.

### LRU (Least Recently Used)
Reemplaza la página que no ha sido usada por más tiempo.

### Working Set
Mantiene en memoria solo las páginas usadas en las últimas τ referencias.

### Clock
Implementación circular eficiente de Segunda Oportunidad con un puntero "reloj".

### WSClock
Combina Working Set y Clock para decisiones de reemplazo más inteligentes.

### Óptimo (Bélády)
Reemplaza la página que se usará más tarde en el futuro. Es el algoritmo teóricamente óptimo pero requiere conocer las referencias futuras.

## Estructura del Proyecto

```
Algoritmos/
├── main.cpp              # Punto de entrada de la aplicación
├── gui.h / gui.cpp       # Interfaz gráfica Win32
├── algorithms.h / .cpp   # Implementación de algoritmos
├── system_monitor.h/.cpp # Monitor del sistema con PDH API
├── utils.h               # Utilidades comunes
├── resources.rc          # Recursos de Windows
├── manifest.xml          # Manifest para estilos visuales
├── Makefile              # Script de compilación
└── README.md             # Este archivo
```

## Notas Técnicas

- La interfaz usa Win32 API nativo (sin dependencias externas)
- El monitor del sistema usa la API PDH (Performance Data Helper) de Windows
- La información de procesos se obtiene con PSAPI
- Los contadores PDH se actualizan en un hilo separado para no bloquear la UI

## Solución de Problemas

### Error "No se encuentra pdh.lib"
Asegúrese de que MinGW-w64 está correctamente instalado y en el PATH.

### Las métricas del monitor no se actualizan
Algunas métricas requieren permisos de administrador. Ejecute la aplicación como administrador.

### La compilación falla con errores de linking
Verifique que todas las librerías están disponibles:
```bash
g++ --print-search-dirs
```

## Licencia

Proyecto educativo para la materia de Sistemas Operativos.
