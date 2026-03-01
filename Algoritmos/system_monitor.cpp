#include "system_monitor.h"
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>

SystemMonitor::SystemMonitor()
    : hQuery(NULL), hCpuCounter(NULL), hInterruptsCounter(NULL),
      hContextSwitchesCounter(NULL), hSystemCallsCounter(NULL),
      hPageFaultsCounter(NULL), hPagesInputCounter(NULL), hPagesOutputCounter(NULL),
      monitoring(false), updateIntervalMs(1000) {
    memset(&currentMetrics, 0, sizeof(currentMetrics));
}

SystemMonitor::~SystemMonitor() {
    shutdown();
}

bool SystemMonitor::initialize() {
    if (!initPdhCounters()) {
        addLog("Error al inicializar contadores PDH", 2);
        return false;
    }

    // Primera recolección de métricas
    updateMemoryInfo();
    addLog("Monitor del sistema inicializado", 0);
    return true;
}

bool SystemMonitor::initPdhCounters() {
    PDH_STATUS status;

    // Crear query
    status = PdhOpenQuery(NULL, 0, &hQuery);
    if (status != ERROR_SUCCESS) {
        return false;
    }

    // Agregar contadores
    // Uso de CPU
    status = PdhAddEnglishCounterA(hQuery, "\\Processor(_Total)\\% Processor Time", 0, &hCpuCounter);
    if (status != ERROR_SUCCESS) {
        // Intentar con nombre localizado
        PdhAddCounterA(hQuery, "\\Processor(_Total)\\% Processor Time", 0, &hCpuCounter);
    }

    // Interrupciones
    status = PdhAddEnglishCounterA(hQuery, "\\Processor(_Total)\\Interrupts/sec", 0, &hInterruptsCounter);
    if (status != ERROR_SUCCESS) {
        PdhAddCounterA(hQuery, "\\Processor(_Total)\\Interrupts/sec", 0, &hInterruptsCounter);
    }

    // Cambios de contexto
    status = PdhAddEnglishCounterA(hQuery, "\\System\\Context Switches/sec", 0, &hContextSwitchesCounter);
    if (status != ERROR_SUCCESS) {
        PdhAddCounterA(hQuery, "\\System\\Context Switches/sec", 0, &hContextSwitchesCounter);
    }

    // Llamadas al sistema
    status = PdhAddEnglishCounterA(hQuery, "\\System\\System Calls/sec", 0, &hSystemCallsCounter);
    if (status != ERROR_SUCCESS) {
        PdhAddCounterA(hQuery, "\\System\\System Calls/sec", 0, &hSystemCallsCounter);
    }

    // Fallos de página
    status = PdhAddEnglishCounterA(hQuery, "\\Memory\\Page Faults/sec", 0, &hPageFaultsCounter);
    if (status != ERROR_SUCCESS) {
        PdhAddCounterA(hQuery, "\\Memory\\Page Faults/sec", 0, &hPageFaultsCounter);
    }

    // Páginas leídas
    status = PdhAddEnglishCounterA(hQuery, "\\Memory\\Pages Input/sec", 0, &hPagesInputCounter);
    if (status != ERROR_SUCCESS) {
        PdhAddCounterA(hQuery, "\\Memory\\Pages Input/sec", 0, &hPagesInputCounter);
    }

    // Páginas escritas
    status = PdhAddEnglishCounterA(hQuery, "\\Memory\\Pages Output/sec", 0, &hPagesOutputCounter);
    if (status != ERROR_SUCCESS) {
        PdhAddCounterA(hQuery, "\\Memory\\Pages Output/sec", 0, &hPagesOutputCounter);
    }

    // Primera recolección (necesaria para contadores de tipo rate)
    PdhCollectQueryData(hQuery);

    return true;
}

void SystemMonitor::shutdown() {
    stopMonitoring();

    if (hQuery) {
        PdhCloseQuery(hQuery);
        hQuery = NULL;
    }

    addLog("Monitor del sistema detenido", 0);
}

void SystemMonitor::startMonitoring(int intervalMs) {
    if (monitoring) return;

    updateIntervalMs = intervalMs;
    monitoring = true;

    monitorThread = std::thread(&SystemMonitor::monitorLoop, this);
    addLog("Monitoreo iniciado", 0);
}

void SystemMonitor::stopMonitoring() {
    if (!monitoring) return;

    monitoring = false;
    if (monitorThread.joinable()) {
        monitorThread.join();
    }
}

bool SystemMonitor::isMonitoring() const {
    return monitoring;
}

void SystemMonitor::monitorLoop() {
    while (monitoring) {
        collectMetrics();
        collectProcesses();

        std::this_thread::sleep_for(std::chrono::milliseconds(updateIntervalMs));
    }
}

void SystemMonitor::collectMetrics() {
    std::lock_guard<std::mutex> lock(metricsMutex);

    // Recolectar datos PDH
    PDH_STATUS status = PdhCollectQueryData(hQuery);
    if (status != ERROR_SUCCESS) {
        addLog("Error al recolectar datos PDH", 1);
        return;
    }

    PDH_FMT_COUNTERVALUE counterVal;
    DWORD counterType;

    // CPU
    if (hCpuCounter && PdhGetFormattedCounterValue(hCpuCounter, PDH_FMT_DOUBLE, &counterType, &counterVal) == ERROR_SUCCESS) {
        currentMetrics.cpuUsage = counterVal.doubleValue;
    }

    // Interrupciones
    if (hInterruptsCounter && PdhGetFormattedCounterValue(hInterruptsCounter, PDH_FMT_DOUBLE, &counterType, &counterVal) == ERROR_SUCCESS) {
        currentMetrics.interruptsPerSec = counterVal.doubleValue;
    }

    // Cambios de contexto
    if (hContextSwitchesCounter && PdhGetFormattedCounterValue(hContextSwitchesCounter, PDH_FMT_DOUBLE, &counterType, &counterVal) == ERROR_SUCCESS) {
        currentMetrics.contextSwitchesPerSec = counterVal.doubleValue;
    }

    // Llamadas al sistema
    if (hSystemCallsCounter && PdhGetFormattedCounterValue(hSystemCallsCounter, PDH_FMT_DOUBLE, &counterType, &counterVal) == ERROR_SUCCESS) {
        currentMetrics.systemCallsPerSec = counterVal.doubleValue;
    }

    // Fallos de página
    if (hPageFaultsCounter && PdhGetFormattedCounterValue(hPageFaultsCounter, PDH_FMT_DOUBLE, &counterType, &counterVal) == ERROR_SUCCESS) {
        currentMetrics.pageFaultsPerSec = counterVal.doubleValue;
    }

    // Páginas leídas
    if (hPagesInputCounter && PdhGetFormattedCounterValue(hPagesInputCounter, PDH_FMT_DOUBLE, &counterType, &counterVal) == ERROR_SUCCESS) {
        currentMetrics.pagesInputPerSec = counterVal.doubleValue;
    }

    // Páginas escritas
    if (hPagesOutputCounter && PdhGetFormattedCounterValue(hPagesOutputCounter, PDH_FMT_DOUBLE, &counterType, &counterVal) == ERROR_SUCCESS) {
        currentMetrics.pagesOutputPerSec = counterVal.doubleValue;
    }

    // Actualizar información de memoria
    updateMemoryInfo();
}

void SystemMonitor::updateMemoryInfo() {
    // Información de memoria global
    MEMORYSTATUSEX memStatus;
    memStatus.dwLength = sizeof(memStatus);
    if (GlobalMemoryStatusEx(&memStatus)) {
        currentMetrics.totalPhysicalMemory = memStatus.ullTotalPhys;
        currentMetrics.availablePhysicalMemory = memStatus.ullAvailPhys;
        currentMetrics.usedPhysicalMemory = memStatus.ullTotalPhys - memStatus.ullAvailPhys;
        currentMetrics.memoryUsagePercent = memStatus.dwMemoryLoad;
        currentMetrics.totalVirtualMemory = memStatus.ullTotalVirtual;
        currentMetrics.availableVirtualMemory = memStatus.ullAvailVirtual;
        currentMetrics.totalPageFile = memStatus.ullTotalPageFile;
        currentMetrics.availablePageFile = memStatus.ullAvailPageFile;
    }

    // Información de rendimiento
    PERFORMANCE_INFORMATION perfInfo;
    perfInfo.cb = sizeof(perfInfo);
    if (GetPerformanceInfo(&perfInfo, sizeof(perfInfo))) {
        currentMetrics.processCount = perfInfo.ProcessCount;
        currentMetrics.threadCount = perfInfo.ThreadCount;
        currentMetrics.handleCount = perfInfo.HandleCount;
    }
}

void SystemMonitor::collectProcesses() {
    std::lock_guard<std::mutex> lock(metricsMutex);

    topProcesses.clear();

    DWORD processes[1024];
    DWORD cbNeeded;

    if (!EnumProcesses(processes, sizeof(processes), &cbNeeded)) {
        return;
    }

    DWORD processCount = cbNeeded / sizeof(DWORD);
    std::vector<ProcessInfo> allProcesses;

    for (DWORD i = 0; i < processCount; i++) {
        if (processes[i] == 0) continue;

        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processes[i]);
        if (hProcess) {
            ProcessInfo info;
            info.pid = processes[i];
            info.cpuUsage = 0;

            // Obtener nombre del proceso
            char processName[MAX_PATH] = "<unknown>";
            HMODULE hMod;
            DWORD cbNeededMod;
            if (EnumProcessModules(hProcess, &hMod, sizeof(hMod), &cbNeededMod)) {
                GetModuleBaseNameA(hProcess, hMod, processName, sizeof(processName));
            }
            info.name = processName;

            // Obtener información de memoria
            PROCESS_MEMORY_COUNTERS pmc;
            if (GetProcessMemoryInfo(hProcess, &pmc, sizeof(pmc))) {
                info.workingSetSize = pmc.WorkingSetSize;
                info.privateBytes = pmc.PagefileUsage;
            } else {
                info.workingSetSize = 0;
                info.privateBytes = 0;
            }

            allProcesses.push_back(info);
            CloseHandle(hProcess);
        }
    }

    // Ordenar por uso de memoria (working set)
    std::sort(allProcesses.begin(), allProcesses.end(),
              [](const ProcessInfo& a, const ProcessInfo& b) {
                  return a.workingSetSize > b.workingSetSize;
              });

    // Mantener solo los top 15
    int count = std::min((int)allProcesses.size(), 15);
    topProcesses.assign(allProcesses.begin(), allProcesses.begin() + count);
}

SystemMetrics SystemMonitor::getMetrics() {
    std::lock_guard<std::mutex> lock(metricsMutex);
    return currentMetrics;
}

std::vector<ProcessInfo> SystemMonitor::getTopProcesses(int count) {
    std::lock_guard<std::mutex> lock(metricsMutex);
    int actualCount = std::min(count, (int)topProcesses.size());
    return std::vector<ProcessInfo>(topProcesses.begin(), topProcesses.begin() + actualCount);
}

std::vector<LogEntry> SystemMonitor::getRecentLogs(int count) {
    std::lock_guard<std::mutex> lock(logMutex);
    int actualCount = std::min(count, (int)logs.size());
    return std::vector<LogEntry>(logs.end() - actualCount, logs.end());
}

void SystemMonitor::clearLogs() {
    std::lock_guard<std::mutex> lock(logMutex);
    logs.clear();
}

void SystemMonitor::addLog(const std::string& message, int level) {
    std::lock_guard<std::mutex> lock(logMutex);

    LogEntry entry;
    entry.timestamp = getCurrentTimestamp();
    entry.message = message;
    entry.level = level;
    logs.push_back(entry);

    // Mantener máximo 200 entradas
    if (logs.size() > 200) {
        logs.erase(logs.begin());
    }
}

std::string SystemMonitor::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;

    std::tm tm;
    localtime_s(&tm, &time);

    std::ostringstream oss;
    oss << std::put_time(&tm, "%H:%M:%S") << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return oss.str();
}

void SystemMonitor::setUpdateInterval(int intervalMs) {
    updateIntervalMs = intervalMs;
}

int SystemMonitor::getUpdateInterval() const {
    return updateIntervalMs;
}
