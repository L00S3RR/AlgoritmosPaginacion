#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <vector>
#include <string>
#include <deque>
#include <map>
#include <set>
#include <climits>

// Estructura para representar un marco de página
struct PageFrame {
    int page = -1;          // Número de página (-1 = vacío)
    bool referenceBit = false;  // Bit de referencia (R)
    bool modifiedBit = false;   // Bit de modificación (M)
    int lastUsedTime = 0;       // Último tiempo de uso (para LRU)
    int loadTime = 0;           // Tiempo de carga (para FIFO)
};

// Estructura para un paso de la simulación
struct SimulationStep {
    int stepNumber;
    int page;
    std::vector<PageFrame> frames;  // Estado de los marcos después del paso
    bool pageFault;
    int victimPage;                 // Página víctima (-1 si no hubo reemplazo)
    int clockPointer;               // Posición del puntero (para Clock/WSClock)
    std::string notes;              // Notas adicionales
};

// Resultado completo de la simulación
struct SimulationResult {
    std::vector<SimulationStep> steps;
    int totalFaults;
    int totalHits;
    std::string algorithmName;
};

// Enumeración de algoritmos
enum class Algorithm {
    FIFO,
    SECOND_CHANCE,
    NRU,
    LRU,
    WORKING_SET,
    CLOCK,
    WSCLOCK,
    OPTIMAL
};

// Clase principal del simulador
class PageReplacementSimulator {
public:
    PageReplacementSimulator();

    // Configuración
    void setFrameCount(int count);
    void setPageSequence(const std::vector<int>& sequence);
    void setTau(int tau);  // Para Working Set
    void setResetInterval(int interval);  // Para NRU
    void setModifiedBits(const std::vector<bool>& bits);  // Bits M para cada página
    void setModifiedBitsMap(const std::map<int, bool>& bits);  // Bits M por página

    // Ejecución
    SimulationResult runAlgorithm(Algorithm algo);

    // Ejecución paso a paso
    void initStepByStep(Algorithm algo);
    bool nextStep();  // Retorna false si terminó
    SimulationStep getCurrentStep() const;
    bool isFinished() const;
    void reset();

    // Obtener resultados
    SimulationResult getResult() const;

private:
    int frameCount;
    std::vector<int> pageSequence;
    int tau;  // Para Working Set/WSClock
    int resetInterval;  // Para NRU
    std::map<int, bool> modifiedBits;  // Bits M por página

    // Estado de simulación paso a paso
    Algorithm currentAlgorithm;
    int currentStepIndex;
    std::vector<PageFrame> frames;
    std::deque<int> fifoQueue;  // Para FIFO/Segunda Oportunidad
    int clockPointer;
    SimulationResult result;

    // Métodos de cada algoritmo
    SimulationResult runFIFO();
    SimulationResult runSecondChance();
    SimulationResult runNRU();
    SimulationResult runLRU();
    SimulationResult runWorkingSet();
    SimulationResult runClock();
    SimulationResult runWSClock();
    SimulationResult runOptimal();

    // Utilidades
    int findPage(int page) const;
    int findEmptyFrame() const;
    void updateReferenceBit(int frameIndex);
    int getNRUClass(const PageFrame& frame) const;
};

// Nombres de los algoritmos
inline const char* getAlgorithmName(Algorithm algo) {
    switch (algo) {
        case Algorithm::FIFO: return "FIFO";
        case Algorithm::SECOND_CHANCE: return "Segunda Oportunidad";
        case Algorithm::NRU: return "NRU (Not Recently Used)";
        case Algorithm::LRU: return "LRU (Least Recently Used)";
        case Algorithm::WORKING_SET: return "Working Set";
        case Algorithm::CLOCK: return "Clock";
        case Algorithm::WSCLOCK: return "WSClock";
        case Algorithm::OPTIMAL: return "Óptimo";
        default: return "Desconocido";
    }
}

#endif // ALGORITHMS_H
