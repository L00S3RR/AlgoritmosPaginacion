#include "algorithms.h"
#include <algorithm>
#include <random>

PageReplacementSimulator::PageReplacementSimulator()
    : frameCount(3), tau(3), resetInterval(3), currentStepIndex(0), clockPointer(0) {
}

void PageReplacementSimulator::setFrameCount(int count) {
    frameCount = count;
}

void PageReplacementSimulator::setPageSequence(const std::vector<int>& sequence) {
    pageSequence = sequence;
}

void PageReplacementSimulator::setTau(int t) {
    tau = t;
}

void PageReplacementSimulator::setResetInterval(int interval) {
    resetInterval = interval;
}

void PageReplacementSimulator::setModifiedBits(const std::vector<bool>& bits) {
    modifiedBits.clear();
    for (size_t i = 0; i < bits.size() && i < pageSequence.size(); ++i) {
        modifiedBits[pageSequence[i]] = bits[i];
    }
}

void PageReplacementSimulator::setModifiedBitsMap(const std::map<int, bool>& bits) {
    modifiedBits = bits;
}

int PageReplacementSimulator::findPage(int page) const {
    for (int i = 0; i < (int)frames.size(); ++i) {
        if (frames[i].page == page) {
            return i;
        }
    }
    return -1;
}

int PageReplacementSimulator::findEmptyFrame() const {
    for (int i = 0; i < (int)frames.size(); ++i) {
        if (frames[i].page == -1) {
            return i;
        }
    }
    return -1;
}

SimulationResult PageReplacementSimulator::runAlgorithm(Algorithm algo) {
    switch (algo) {
        case Algorithm::FIFO: return runFIFO();
        case Algorithm::SECOND_CHANCE: return runSecondChance();
        case Algorithm::NRU: return runNRU();
        case Algorithm::LRU: return runLRU();
        case Algorithm::WORKING_SET: return runWorkingSet();
        case Algorithm::CLOCK: return runClock();
        case Algorithm::WSCLOCK: return runWSClock();
        case Algorithm::OPTIMAL: return runOptimal();
        default: return runFIFO();
    }
}

// FIFO - First In First Out
SimulationResult PageReplacementSimulator::runFIFO() {
    SimulationResult result;
    result.algorithmName = "FIFO";
    result.totalFaults = 0;
    result.totalHits = 0;

    frames.clear();
    frames.resize(frameCount);
    fifoQueue.clear();

    for (int step = 0; step < (int)pageSequence.size(); ++step) {
        int page = pageSequence[step];
        SimulationStep simStep;
        simStep.stepNumber = step + 1;
        simStep.page = page;
        simStep.victimPage = -1;
        simStep.clockPointer = -1;

        int frameIndex = findPage(page);

        if (frameIndex != -1) {
            // Hit
            simStep.pageFault = false;
            result.totalHits++;
            simStep.notes = "Hit";
        } else {
            // Page fault
            simStep.pageFault = true;
            result.totalFaults++;

            int emptyFrame = findEmptyFrame();
            if (emptyFrame != -1) {
                // Hay marco vacío
                frames[emptyFrame].page = page;
                frames[emptyFrame].loadTime = step;
                fifoQueue.push_back(emptyFrame);
                simStep.notes = "Cargado en marco vacío";
            } else {
                // Reemplazar el más antiguo
                int oldestFrame = fifoQueue.front();
                fifoQueue.pop_front();
                simStep.victimPage = frames[oldestFrame].page;
                frames[oldestFrame].page = page;
                frames[oldestFrame].loadTime = step;
                fifoQueue.push_back(oldestFrame);
                simStep.notes = "Reemplazo FIFO";
            }
        }

        simStep.frames = frames;
        result.steps.push_back(simStep);
    }

    return result;
}

// Segunda Oportunidad
SimulationResult PageReplacementSimulator::runSecondChance() {
    SimulationResult result;
    result.algorithmName = "Segunda Oportunidad";
    result.totalFaults = 0;
    result.totalHits = 0;

    frames.clear();
    frames.resize(frameCount);
    fifoQueue.clear();

    for (int step = 0; step < (int)pageSequence.size(); ++step) {
        int page = pageSequence[step];
        SimulationStep simStep;
        simStep.stepNumber = step + 1;
        simStep.page = page;
        simStep.victimPage = -1;
        simStep.clockPointer = -1;

        int frameIndex = findPage(page);

        if (frameIndex != -1) {
            // Hit - activar bit de referencia
            frames[frameIndex].referenceBit = true;
            simStep.pageFault = false;
            result.totalHits++;
            simStep.notes = "Hit, R=1";
        } else {
            // Page fault
            simStep.pageFault = true;
            result.totalFaults++;

            int emptyFrame = findEmptyFrame();
            if (emptyFrame != -1) {
                frames[emptyFrame].page = page;
                frames[emptyFrame].referenceBit = true;
                frames[emptyFrame].loadTime = step;
                fifoQueue.push_back(emptyFrame);
                simStep.notes = "Cargado en marco vacío";
            } else {
                // Buscar víctima con segunda oportunidad
                while (true) {
                    int candidateFrame = fifoQueue.front();
                    fifoQueue.pop_front();

                    if (frames[candidateFrame].referenceBit) {
                        // Segunda oportunidad
                        frames[candidateFrame].referenceBit = false;
                        fifoQueue.push_back(candidateFrame);
                    } else {
                        // Víctima encontrada
                        simStep.victimPage = frames[candidateFrame].page;
                        frames[candidateFrame].page = page;
                        frames[candidateFrame].referenceBit = true;
                        frames[candidateFrame].loadTime = step;
                        fifoQueue.push_back(candidateFrame);
                        simStep.notes = "Reemplazo con segunda oportunidad";
                        break;
                    }
                }
            }
        }

        simStep.frames = frames;
        result.steps.push_back(simStep);
    }

    return result;
}

// NRU - Not Recently Used
SimulationResult PageReplacementSimulator::runNRU() {
    SimulationResult result;
    result.algorithmName = "NRU";
    result.totalFaults = 0;
    result.totalHits = 0;

    frames.clear();
    frames.resize(frameCount);

    for (int step = 0; step < (int)pageSequence.size(); ++step) {
        int page = pageSequence[step];
        SimulationStep simStep;
        simStep.stepNumber = step + 1;
        simStep.page = page;
        simStep.victimPage = -1;
        simStep.clockPointer = -1;

        // Reset de bits R cada resetInterval
        if (step > 0 && step % resetInterval == 0) {
            for (auto& frame : frames) {
                frame.referenceBit = false;
            }
        }

        int frameIndex = findPage(page);

        if (frameIndex != -1) {
            // Hit
            frames[frameIndex].referenceBit = true;
            simStep.pageFault = false;
            result.totalHits++;
            simStep.notes = "Hit, R=1";
        } else {
            // Page fault
            simStep.pageFault = true;
            result.totalFaults++;

            int emptyFrame = findEmptyFrame();
            if (emptyFrame != -1) {
                frames[emptyFrame].page = page;
                frames[emptyFrame].referenceBit = true;
                frames[emptyFrame].modifiedBit = modifiedBits.count(page) ? modifiedBits[page] : false;
                simStep.notes = "Cargado en marco vacío";
            } else {
                // Buscar víctima por clase NRU (0-3)
                // Clase 0: R=0, M=0
                // Clase 1: R=0, M=1
                // Clase 2: R=1, M=0
                // Clase 3: R=1, M=1
                int victimFrame = -1;
                int lowestClass = 4;

                for (int i = 0; i < frameCount; ++i) {
                    int cls = (frames[i].referenceBit ? 2 : 0) + (frames[i].modifiedBit ? 1 : 0);
                    if (cls < lowestClass) {
                        lowestClass = cls;
                        victimFrame = i;
                    }
                }

                simStep.victimPage = frames[victimFrame].page;
                simStep.notes = "Reemplazo NRU clase " + std::to_string(lowestClass);
                frames[victimFrame].page = page;
                frames[victimFrame].referenceBit = true;
                frames[victimFrame].modifiedBit = modifiedBits.count(page) ? modifiedBits[page] : false;
            }
        }

        simStep.frames = frames;
        result.steps.push_back(simStep);
    }

    return result;
}

// LRU - Least Recently Used
SimulationResult PageReplacementSimulator::runLRU() {
    SimulationResult result;
    result.algorithmName = "LRU";
    result.totalFaults = 0;
    result.totalHits = 0;

    frames.clear();
    frames.resize(frameCount);

    for (int step = 0; step < (int)pageSequence.size(); ++step) {
        int page = pageSequence[step];
        SimulationStep simStep;
        simStep.stepNumber = step + 1;
        simStep.page = page;
        simStep.victimPage = -1;
        simStep.clockPointer = -1;

        int frameIndex = findPage(page);

        if (frameIndex != -1) {
            // Hit - actualizar tiempo de uso
            frames[frameIndex].lastUsedTime = step;
            simStep.pageFault = false;
            result.totalHits++;
            simStep.notes = "Hit";
        } else {
            // Page fault
            simStep.pageFault = true;
            result.totalFaults++;

            int emptyFrame = findEmptyFrame();
            if (emptyFrame != -1) {
                frames[emptyFrame].page = page;
                frames[emptyFrame].lastUsedTime = step;
                simStep.notes = "Cargado en marco vacío";
            } else {
                // Encontrar el menos recientemente usado
                int lruFrame = 0;
                int minTime = frames[0].lastUsedTime;
                for (int i = 1; i < frameCount; ++i) {
                    if (frames[i].lastUsedTime < minTime) {
                        minTime = frames[i].lastUsedTime;
                        lruFrame = i;
                    }
                }

                simStep.victimPage = frames[lruFrame].page;
                frames[lruFrame].page = page;
                frames[lruFrame].lastUsedTime = step;
                simStep.notes = "Reemplazo LRU";
            }
        }

        simStep.frames = frames;
        result.steps.push_back(simStep);
    }

    return result;
}

// Working Set
SimulationResult PageReplacementSimulator::runWorkingSet() {
    SimulationResult result;
    result.algorithmName = "Working Set";
    result.totalFaults = 0;
    result.totalHits = 0;

    frames.clear();
    frames.resize(frameCount);
    std::set<int> workingSet;

    for (int step = 0; step < (int)pageSequence.size(); ++step) {
        int page = pageSequence[step];
        SimulationStep simStep;
        simStep.stepNumber = step + 1;
        simStep.page = page;
        simStep.victimPage = -1;
        simStep.clockPointer = -1;

        // Calcular el working set (últimas tau referencias)
        workingSet.clear();
        int start = std::max(0, step - tau + 1);
        for (int i = start; i <= step; ++i) {
            workingSet.insert(pageSequence[i]);
        }

        int frameIndex = findPage(page);

        if (frameIndex != -1) {
            // Hit
            frames[frameIndex].lastUsedTime = step;
            simStep.pageFault = false;
            result.totalHits++;
            simStep.notes = "Hit";
        } else {
            // Page fault
            simStep.pageFault = true;
            result.totalFaults++;

            // Primero, remover páginas que no están en el working set
            for (int i = 0; i < frameCount; ++i) {
                if (frames[i].page != -1 && workingSet.find(frames[i].page) == workingSet.end()) {
                    simStep.victimPage = frames[i].page;
                    frames[i].page = -1;
                }
            }

            int emptyFrame = findEmptyFrame();
            if (emptyFrame != -1) {
                frames[emptyFrame].page = page;
                frames[emptyFrame].lastUsedTime = step;
                simStep.notes = "Cargado (Working Set)";
            } else {
                // Si no hay espacio, usar LRU dentro del working set
                int lruFrame = 0;
                int minTime = INT_MAX;
                for (int i = 0; i < frameCount; ++i) {
                    if (frames[i].lastUsedTime < minTime) {
                        minTime = frames[i].lastUsedTime;
                        lruFrame = i;
                    }
                }

                simStep.victimPage = frames[lruFrame].page;
                frames[lruFrame].page = page;
                frames[lruFrame].lastUsedTime = step;
                simStep.notes = "Reemplazo Working Set";
            }
        }

        simStep.frames = frames;
        result.steps.push_back(simStep);
    }

    return result;
}

// Clock
SimulationResult PageReplacementSimulator::runClock() {
    SimulationResult result;
    result.algorithmName = "Clock";
    result.totalFaults = 0;
    result.totalHits = 0;

    frames.clear();
    frames.resize(frameCount);
    clockPointer = 0;

    for (int step = 0; step < (int)pageSequence.size(); ++step) {
        int page = pageSequence[step];
        SimulationStep simStep;
        simStep.stepNumber = step + 1;
        simStep.page = page;
        simStep.victimPage = -1;

        int frameIndex = findPage(page);

        if (frameIndex != -1) {
            // Hit
            frames[frameIndex].referenceBit = true;
            simStep.pageFault = false;
            result.totalHits++;
            simStep.notes = "Hit, R=1";
        } else {
            // Page fault
            simStep.pageFault = true;
            result.totalFaults++;

            int emptyFrame = findEmptyFrame();
            if (emptyFrame != -1) {
                frames[emptyFrame].page = page;
                frames[emptyFrame].referenceBit = true;
                simStep.notes = "Cargado en marco vacío";
            } else {
                // Algoritmo del reloj
                while (true) {
                    if (!frames[clockPointer].referenceBit) {
                        // Víctima encontrada
                        simStep.victimPage = frames[clockPointer].page;
                        frames[clockPointer].page = page;
                        frames[clockPointer].referenceBit = true;
                        clockPointer = (clockPointer + 1) % frameCount;
                        simStep.notes = "Reemplazo Clock";
                        break;
                    } else {
                        // Dar segunda oportunidad
                        frames[clockPointer].referenceBit = false;
                        clockPointer = (clockPointer + 1) % frameCount;
                    }
                }
            }
        }

        simStep.clockPointer = clockPointer;
        simStep.frames = frames;
        result.steps.push_back(simStep);
    }

    return result;
}

// WSClock
SimulationResult PageReplacementSimulator::runWSClock() {
    SimulationResult result;
    result.algorithmName = "WSClock";
    result.totalFaults = 0;
    result.totalHits = 0;

    frames.clear();
    frames.resize(frameCount);
    clockPointer = 0;

    for (int step = 0; step < (int)pageSequence.size(); ++step) {
        int page = pageSequence[step];
        SimulationStep simStep;
        simStep.stepNumber = step + 1;
        simStep.page = page;
        simStep.victimPage = -1;

        int frameIndex = findPage(page);

        if (frameIndex != -1) {
            // Hit
            frames[frameIndex].referenceBit = true;
            frames[frameIndex].lastUsedTime = step;
            simStep.pageFault = false;
            result.totalHits++;
            simStep.notes = "Hit, R=1";
        } else {
            // Page fault
            simStep.pageFault = true;
            result.totalFaults++;

            int emptyFrame = findEmptyFrame();
            if (emptyFrame != -1) {
                frames[emptyFrame].page = page;
                frames[emptyFrame].referenceBit = true;
                frames[emptyFrame].lastUsedTime = step;
                frames[emptyFrame].modifiedBit = modifiedBits.count(page) ? modifiedBits[page] : false;
                simStep.notes = "Cargado en marco vacío";
            } else {
                // WSClock: combina Clock con Working Set
                int startPointer = clockPointer;
                int candidateFrame = -1;
                bool foundClean = false;

                do {
                    PageFrame& frame = frames[clockPointer];
                    int age = step - frame.lastUsedTime;

                    if (frame.referenceBit) {
                        // Dar segunda oportunidad
                        frame.referenceBit = false;
                    } else if (age > tau) {
                        // Página fuera del working set
                        if (!frame.modifiedBit) {
                            // Página limpia - víctima ideal
                            candidateFrame = clockPointer;
                            foundClean = true;
                            break;
                        } else if (candidateFrame == -1) {
                            // Página sucia - recordar como candidata
                            candidateFrame = clockPointer;
                        }
                    }

                    clockPointer = (clockPointer + 1) % frameCount;
                } while (clockPointer != startPointer);

                if (candidateFrame == -1) {
                    // No se encontró candidato, usar el actual
                    candidateFrame = clockPointer;
                }

                simStep.victimPage = frames[candidateFrame].page;
                frames[candidateFrame].page = page;
                frames[candidateFrame].referenceBit = true;
                frames[candidateFrame].lastUsedTime = step;
                frames[candidateFrame].modifiedBit = modifiedBits.count(page) ? modifiedBits[page] : false;
                clockPointer = (candidateFrame + 1) % frameCount;
                simStep.notes = foundClean ? "Reemplazo WSClock (limpia)" : "Reemplazo WSClock";
            }
        }

        simStep.clockPointer = clockPointer;
        simStep.frames = frames;
        result.steps.push_back(simStep);
    }

    return result;
}

// Óptimo
SimulationResult PageReplacementSimulator::runOptimal() {
    SimulationResult result;
    result.algorithmName = "Óptimo";
    result.totalFaults = 0;
    result.totalHits = 0;

    frames.clear();
    frames.resize(frameCount);

    for (int step = 0; step < (int)pageSequence.size(); ++step) {
        int page = pageSequence[step];
        SimulationStep simStep;
        simStep.stepNumber = step + 1;
        simStep.page = page;
        simStep.victimPage = -1;
        simStep.clockPointer = -1;

        int frameIndex = findPage(page);

        if (frameIndex != -1) {
            // Hit
            simStep.pageFault = false;
            result.totalHits++;
            simStep.notes = "Hit";
        } else {
            // Page fault
            simStep.pageFault = true;
            result.totalFaults++;

            int emptyFrame = findEmptyFrame();
            if (emptyFrame != -1) {
                frames[emptyFrame].page = page;
                simStep.notes = "Cargado en marco vacío";
            } else {
                // Encontrar la página que se usará más tarde (o nunca)
                int victimFrame = 0;
                int farthestUse = -1;

                for (int i = 0; i < frameCount; ++i) {
                    int nextUse = INT_MAX;
                    // Buscar próximo uso de esta página
                    for (int j = step + 1; j < (int)pageSequence.size(); ++j) {
                        if (pageSequence[j] == frames[i].page) {
                            nextUse = j;
                            break;
                        }
                    }

                    if (nextUse > farthestUse) {
                        farthestUse = nextUse;
                        victimFrame = i;
                    }
                }

                simStep.victimPage = frames[victimFrame].page;
                frames[victimFrame].page = page;
                if (farthestUse == INT_MAX) {
                    simStep.notes = "Reemplazo Óptimo (nunca se usa)";
                } else {
                    simStep.notes = "Reemplazo Óptimo";
                }
            }
        }

        simStep.frames = frames;
        result.steps.push_back(simStep);
    }

    return result;
}

// Métodos para simulación paso a paso
void PageReplacementSimulator::initStepByStep(Algorithm algo) {
    currentAlgorithm = algo;
    currentStepIndex = 0;
    frames.clear();
    frames.resize(frameCount);
    fifoQueue.clear();
    clockPointer = 0;
    result = SimulationResult();
    result.algorithmName = getAlgorithmName(algo);
    result.totalFaults = 0;
    result.totalHits = 0;
}

bool PageReplacementSimulator::nextStep() {
    if (currentStepIndex >= (int)pageSequence.size()) {
        return false;
    }

    // Ejecutar un paso del algoritmo correspondiente
    SimulationResult fullResult = runAlgorithm(currentAlgorithm);
    if (currentStepIndex < (int)fullResult.steps.size()) {
        result.steps.push_back(fullResult.steps[currentStepIndex]);
        if (fullResult.steps[currentStepIndex].pageFault) {
            result.totalFaults++;
        } else {
            result.totalHits++;
        }
    }

    currentStepIndex++;
    return currentStepIndex < (int)pageSequence.size();
}

SimulationStep PageReplacementSimulator::getCurrentStep() const {
    if (result.steps.empty()) {
        return SimulationStep();
    }
    return result.steps.back();
}

bool PageReplacementSimulator::isFinished() const {
    return currentStepIndex >= (int)pageSequence.size();
}

void PageReplacementSimulator::reset() {
    currentStepIndex = 0;
    frames.clear();
    frames.resize(frameCount);
    fifoQueue.clear();
    clockPointer = 0;
    result.steps.clear();
    result.totalFaults = 0;
    result.totalHits = 0;
}

SimulationResult PageReplacementSimulator::getResult() const {
    return result;
}
