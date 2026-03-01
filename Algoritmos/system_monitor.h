#ifndef SYSTEM_MONITOR_H
#define SYSTEM_MONITOR_H

#include <windows.h>
#include <pdh.h>
#include <psapi.h>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>

#pragma comment(lib, "pdh.lib")
#pragma comment(lib, "psapi.lib")

// Información de un proceso
struct ProcessInfo {
    DWORD pid;
    std::string name;
    SIZE_T workingSetSize;      // Memoria física usada
    SIZE_T privateBytes;        // Memoria privada
    double cpuUsage;            // Uso de CPU (aproximado)
};

// Métricas del sistema
struct SystemMetrics {
    // CPU
    double cpuUsage;                    // % Processor Time
    double interruptsPerSec;            // Interrupciones/seg
    double contextSwitchesPerSec;       // Cambios de contexto/seg
    double systemCallsPerSec;           // Llamadas al sistema/seg

    // Memoria
    SIZE_T totalPhysicalMemory;         // Memoria física total
    SIZE_T availablePhysicalMemory;     // Memoria física disponible
    SIZE_T usedPhysicalMemory;          // Memoria física usada
    double memoryUsagePercent;          // % de uso de memoria
    SIZE_T totalVirtualMemory;          // Memoria virtual total
    SIZE_T availableVirtualMemory;      // Memoria virtual disponible
    SIZE_T totalPageFile;               // Tamaño del archivo de paginación
    SIZE_T availablePageFile;           // Espacio disponible en archivo de paginación

    // Paginación
    double pageFaultsPerSec;            // Fallos de página/seg
    double pagesInputPerSec;            // Páginas leídas/seg
    double pagesOutputPerSec;           // Páginas escritas/seg

    // Procesos
    DWORD processCount;                 // Número de procesos
    DWORD threadCount;                  // Número de hilos
    DWORD handleCount;                  // Número de handles
};

// Entrada del log
struct LogEntry {
    std::string timestamp;
    std::string message;
    int level;  // 0=info, 1=warning, 2=error
};

class SystemMonitor {
public:
    SystemMonitor();
    ~SystemMonitor();

    // Inicialización
    bool initialize();
    void shutdown();

    // Control del monitoreo
    void startMonitoring(int intervalMs = 1000);
    void stopMonitoring();
    bool isMonitoring() const;

    // Obtener métricas
    SystemMetrics getMetrics();
    std::vector<ProcessInfo> getTopProcesses(int count = 10);

    // Log
    std::vector<LogEntry> getRecentLogs(int count = 50);
    void clearLogs();

    // Intervalo de actualización
    void setUpdateInterval(int intervalMs);
    int getUpdateInterval() const;

private:
    // Contadores PDH
    PDH_HQUERY hQuery;
    PDH_HCOUNTER hCpuCounter;
    PDH_HCOUNTER hInterruptsCounter;
    PDH_HCOUNTER hContextSwitchesCounter;
    PDH_HCOUNTER hSystemCallsCounter;
    PDH_HCOUNTER hPageFaultsCounter;
    PDH_HCOUNTER hPagesInputCounter;
    PDH_HCOUNTER hPagesOutputCounter;

    // Estado
    std::atomic<bool> monitoring;
    std::thread monitorThread;
    std::mutex metricsMutex;
    std::mutex logMutex;
    int updateIntervalMs;

    // Datos
    SystemMetrics currentMetrics;
    std::vector<ProcessInfo> topProcesses;
    std::vector<LogEntry> logs;

    // Métodos internos
    void monitorLoop();
    void collectMetrics();
    void collectProcesses();
    void updateMemoryInfo();
    void addLog(const std::string& message, int level = 0);
    std::string getCurrentTimestamp();
    bool initPdhCounters();
};

#endif // SYSTEM_MONITOR_H
