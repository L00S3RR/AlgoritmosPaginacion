#include "gui.h"
#include "utils.h"
#include <windowsx.h>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <set>

// Puntero global para WndProc
static MainWindow* g_mainWindow = nullptr;

MainWindow::MainWindow()
    : hwndMain(NULL), hwndTab(NULL), hInstance(NULL),
      stepByStepMode(false), currentStepIndex(0) {
    g_mainWindow = this;
}

MainWindow::~MainWindow() {
    systemMonitor.shutdown();
    g_mainWindow = nullptr;
}

bool MainWindow::create(HINSTANCE hInst) {
    hInstance = hInst;

    // Inicializar controles comunes
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES | ICC_UPDOWN_CLASS;
    InitCommonControlsEx(&icex);

    // Registrar clase de ventana
    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "PageReplacementSimulator";
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    if (!RegisterClassEx(&wc)) {
        MessageBox(NULL, "Error al registrar la clase de ventana", "Error", MB_ICONERROR);
        return false;
    }

    // Crear ventana principal
    hwndMain = CreateWindowEx(
        0,
        "PageReplacementSimulator",
        "Simulador de Algoritmos de Reemplazo de Páginas + Monitor de Sistema",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1300, 850,
        NULL, NULL, hInstance, NULL
    );

    if (!hwndMain) {
        MessageBox(NULL, "Error al crear la ventana principal", "Error", MB_ICONERROR);
        return false;
    }

    // Crear control de pestañas
    hwndTab = CreateWindowEx(
        0, WC_TABCONTROL, "",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
        0, 0, 1280, 810,
        hwndMain, (HMENU)IDC_TAB_CONTROL, hInstance, NULL
    );

    // Agregar pestañas
    TCITEM tie;
    tie.mask = TCIF_TEXT;

    tie.pszText = (LPSTR)"Simulador de Algoritmos";
    TabCtrl_InsertItem(hwndTab, 0, &tie);

    tie.pszText = (LPSTR)"Monitor del Sistema";
    TabCtrl_InsertItem(hwndTab, 1, &tie);

    // Crear controles de cada pestaña
    createSimulatorTab();
    createMonitorTab();

    // Inicializar monitor del sistema
    systemMonitor.initialize();

    // Mostrar pestaña inicial
    showSimulatorControls(true);
    showMonitorControls(false);

    return true;
}

void MainWindow::createSimulatorTab() {
    int yPos = 40;

    // Etiqueta de secuencia
    CreateWindow("STATIC", "Secuencia de páginas (separadas por coma):",
        WS_CHILD | WS_VISIBLE,
        20, yPos, 300, 20,
        hwndMain, NULL, hInstance, NULL);

    // Campo de secuencia
    hwndPageSequence = CreateWindowEx(
        WS_EX_CLIENTEDGE, "EDIT", "1,2,3,4,1,2,5,1,2,3,4,5",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        20, yPos + 25, 350, 25,
        hwndMain, (HMENU)IDC_PAGE_SEQUENCE, hInstance, NULL);

    // Etiqueta de marcos
    CreateWindow("STATIC", "Marcos:",
        WS_CHILD | WS_VISIBLE,
        390, yPos, 60, 20,
        hwndMain, NULL, hInstance, NULL);

    // Campo de marcos con spin
    hwndFrameCount = CreateWindowEx(
        WS_EX_CLIENTEDGE, "EDIT", "3",
        WS_CHILD | WS_VISIBLE | ES_NUMBER,
        390, yPos + 25, 50, 25,
        hwndMain, (HMENU)IDC_FRAME_COUNT, hInstance, NULL);

    hwndFrameSpin = CreateWindowEx(
        0, UPDOWN_CLASS, NULL,
        WS_CHILD | WS_VISIBLE | UDS_SETBUDDYINT | UDS_ALIGNRIGHT | UDS_ARROWKEYS,
        0, 0, 0, 0,
        hwndMain, (HMENU)IDC_FRAME_SPIN, hInstance, NULL);
    SendMessage(hwndFrameSpin, UDM_SETBUDDY, (WPARAM)hwndFrameCount, 0);
    SendMessage(hwndFrameSpin, UDM_SETRANGE, 0, MAKELPARAM(10, 1));
    SendMessage(hwndFrameSpin, UDM_SETPOS, 0, 3);

    // Etiqueta de algoritmo
    CreateWindow("STATIC", "Algoritmo:",
        WS_CHILD | WS_VISIBLE,
        460, yPos, 80, 20,
        hwndMain, NULL, hInstance, NULL);

    // ComboBox de algoritmo
    hwndAlgorithmCombo = CreateWindow(
        "COMBOBOX", "",
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
        460, yPos + 25, 180, 200,
        hwndMain, (HMENU)IDC_ALGORITHM_COMBO, hInstance, NULL);

    // Agregar algoritmos
    SendMessage(hwndAlgorithmCombo, CB_ADDSTRING, 0, (LPARAM)"FIFO");
    SendMessage(hwndAlgorithmCombo, CB_ADDSTRING, 0, (LPARAM)"Segunda Oportunidad");
    SendMessage(hwndAlgorithmCombo, CB_ADDSTRING, 0, (LPARAM)"NRU");
    SendMessage(hwndAlgorithmCombo, CB_ADDSTRING, 0, (LPARAM)"LRU");
    SendMessage(hwndAlgorithmCombo, CB_ADDSTRING, 0, (LPARAM)"Working Set");
    SendMessage(hwndAlgorithmCombo, CB_ADDSTRING, 0, (LPARAM)"Clock");
    SendMessage(hwndAlgorithmCombo, CB_ADDSTRING, 0, (LPARAM)"WSClock");
    SendMessage(hwndAlgorithmCombo, CB_ADDSTRING, 0, (LPARAM)"Óptimo");
    SendMessage(hwndAlgorithmCombo, CB_SETCURSEL, 0, 0);

    // Parámetros adicionales (Tau y Reset Interval)
    hwndTauLabel = CreateWindow("STATIC", "Tau (τ):",
        WS_CHILD,
        660, yPos, 50, 20,
        hwndMain, NULL, hInstance, NULL);

    hwndTauEdit = CreateWindowEx(
        WS_EX_CLIENTEDGE, "EDIT", "3",
        WS_CHILD | ES_NUMBER,
        660, yPos + 25, 50, 25,
        hwndMain, (HMENU)IDC_TAU_EDIT, hInstance, NULL);

    hwndResetLabel = CreateWindow("STATIC", "Reset R:",
        WS_CHILD,
        730, yPos, 60, 20,
        hwndMain, NULL, hInstance, NULL);

    hwndResetInterval = CreateWindowEx(
        WS_EX_CLIENTEDGE, "EDIT", "3",
        WS_CHILD | ES_NUMBER,
        730, yPos + 25, 50, 25,
        hwndMain, (HMENU)IDC_RESET_INTERVAL, hInstance, NULL);

    // Campo de páginas modificadas (para NRU/WSClock)
    hwndModifiedLabel = CreateWindow("STATIC", "Páginas con M=1:",
        WS_CHILD,
        800, yPos, 120, 20,
        hwndMain, NULL, hInstance, NULL);

    hwndModifiedPages = CreateWindowEx(
        WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | ES_AUTOHSCROLL,
        800, yPos + 25, 120, 25,
        hwndMain, (HMENU)IDC_MODIFIED_PAGES, hInstance, NULL);

    // Tooltip para páginas modificadas
    CreateWindow("STATIC", "(ej: 2,4,5)",
        WS_CHILD,
        925, yPos + 28, 80, 20,
        hwndMain, NULL, hInstance, NULL);

    // Botones
    yPos += 70;

    hwndRunButton = CreateWindow(
        "BUTTON", "Ejecutar Todo",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        20, yPos, 120, 30,
        hwndMain, (HMENU)IDC_RUN_BUTTON, hInstance, NULL);

    hwndStepButton = CreateWindow(
        "BUTTON", "Paso a Paso",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        150, yPos, 120, 30,
        hwndMain, (HMENU)IDC_STEP_BUTTON, hInstance, NULL);

    hwndResetButton = CreateWindow(
        "BUTTON", "Reiniciar",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        280, yPos, 100, 30,
        hwndMain, (HMENU)IDC_RESET_BUTTON, hInstance, NULL);

    // Estadísticas
    hwndStatsLabel = CreateWindow(
        "STATIC", "Fallos: 0 | Hits: 0 | Tasa de fallos: 0%",
        WS_CHILD | WS_VISIBLE,
        420, yPos + 5, 400, 25,
        hwndMain, (HMENU)IDC_STATS_LABEL, hInstance, NULL);

    // Tabla de resultados (ListView)
    yPos += 50;

    hwndResultTable = CreateWindowEx(
        WS_EX_CLIENTEDGE, WC_LISTVIEW, "",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | WS_VSCROLL | WS_HSCROLL,
        20, yPos, 850, 320,
        hwndMain, (HMENU)IDC_RESULT_TABLE, hInstance, NULL);

    ListView_SetExtendedListViewStyle(hwndResultTable,
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    // Inicializar columnas básicas de la tabla
    LVCOLUMN lvc;
    lvc.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT;
    lvc.fmt = LVCFMT_CENTER;

    lvc.cx = 50;
    lvc.pszText = (LPSTR)"#";
    ListView_InsertColumn(hwndResultTable, 0, &lvc);

    lvc.cx = 70;
    lvc.pszText = (LPSTR)"Página";
    ListView_InsertColumn(hwndResultTable, 1, &lvc);

    // Log de simulación (a la derecha de la tabla)
    CreateWindow("STATIC", "Log de Simulación:",
        WS_CHILD | WS_VISIBLE,
        890, yPos - 25, 150, 20,
        hwndMain, NULL, hInstance, NULL);

    hwndClearSimLog = CreateWindow(
        "BUTTON", "Limpiar",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        1050, yPos - 28, 70, 23,
        hwndMain, (HMENU)IDC_CLEAR_SIM_LOG, hInstance, NULL);

    hwndSimLogList = CreateWindowEx(
        WS_EX_CLIENTEDGE, WC_LISTVIEW, "",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | WS_VSCROLL,
        890, yPos, 370, 320,
        hwndMain, (HMENU)IDC_SIM_LOG_LIST, hInstance, NULL);

    ListView_SetExtendedListViewStyle(hwndSimLogList,
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    lvc.cx = 80;
    lvc.pszText = (LPSTR)"Hora";
    ListView_InsertColumn(hwndSimLogList, 0, &lvc);

    lvc.cx = 270;
    lvc.pszText = (LPSTR)"Evento";
    ListView_InsertColumn(hwndSimLogList, 1, &lvc);

    updateAlgorithmSpecificControls();
}

void MainWindow::createMonitorTab() {
    int yPos = 50;

    // Botones de control
    hwndStartMonitor = CreateWindow(
        "BUTTON", "Iniciar Monitor",
        WS_CHILD | BS_PUSHBUTTON,
        20, yPos, 130, 30,
        hwndMain, (HMENU)IDC_START_MONITOR, hInstance, NULL);

    hwndStopMonitor = CreateWindow(
        "BUTTON", "Detener Monitor",
        WS_CHILD | BS_PUSHBUTTON,
        160, yPos, 130, 30,
        hwndMain, (HMENU)IDC_STOP_MONITOR, hInstance, NULL);

    CreateWindow("STATIC", "Intervalo (ms):",
        WS_CHILD,
        310, yPos + 5, 100, 20,
        hwndMain, NULL, hInstance, NULL);

    hwndUpdateInterval = CreateWindowEx(
        WS_EX_CLIENTEDGE, "EDIT", "1000",
        WS_CHILD | ES_NUMBER,
        410, yPos, 60, 25,
        hwndMain, (HMENU)IDC_UPDATE_INTERVAL, hInstance, NULL);

    hwndClearLog = CreateWindow(
        "BUTTON", "Limpiar Log",
        WS_CHILD | BS_PUSHBUTTON,
        490, yPos, 100, 30,
        hwndMain, (HMENU)IDC_CLEAR_LOG, hInstance, NULL);

    yPos += 50;

    // Lista de métricas del sistema
    CreateWindow("STATIC", "Métricas del Sistema:",
        WS_CHILD,
        20, yPos, 200, 20,
        hwndMain, NULL, hInstance, NULL);

    yPos += 25;

    hwndMonitorList = CreateWindowEx(
        WS_EX_CLIENTEDGE, WC_LISTVIEW, "",
        WS_CHILD | LVS_REPORT | LVS_SINGLESEL | WS_VSCROLL,
        20, yPos, 400, 300,
        hwndMain, (HMENU)IDC_MONITOR_LIST, hInstance, NULL);

    ListView_SetExtendedListViewStyle(hwndMonitorList,
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    LVCOLUMN lvc;
    lvc.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT;
    lvc.fmt = LVCFMT_LEFT;

    lvc.cx = 200;
    lvc.pszText = (LPSTR)"Métrica";
    ListView_InsertColumn(hwndMonitorList, 0, &lvc);

    lvc.cx = 180;
    lvc.pszText = (LPSTR)"Valor";
    ListView_InsertColumn(hwndMonitorList, 1, &lvc);

    // Lista de procesos
    CreateWindow("STATIC", "Procesos (Top 10 por memoria):",
        WS_CHILD,
        440, yPos - 25, 250, 20,
        hwndMain, NULL, hInstance, NULL);

    hwndProcessList = CreateWindowEx(
        WS_EX_CLIENTEDGE, WC_LISTVIEW, "",
        WS_CHILD | LVS_REPORT | LVS_SINGLESEL | WS_VSCROLL,
        440, yPos, 350, 300,
        hwndMain, (HMENU)IDC_PROCESS_LIST, hInstance, NULL);

    ListView_SetExtendedListViewStyle(hwndProcessList,
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    lvc.cx = 50;
    lvc.pszText = (LPSTR)"PID";
    ListView_InsertColumn(hwndProcessList, 0, &lvc);

    lvc.cx = 180;
    lvc.pszText = (LPSTR)"Nombre";
    ListView_InsertColumn(hwndProcessList, 1, &lvc);

    lvc.cx = 100;
    lvc.pszText = (LPSTR)"Memoria";
    ListView_InsertColumn(hwndProcessList, 2, &lvc);

    // Log del sistema
    CreateWindow("STATIC", "Log del Sistema:",
        WS_CHILD,
        810, yPos - 25, 200, 20,
        hwndMain, NULL, hInstance, NULL);

    hwndLogList = CreateWindowEx(
        WS_EX_CLIENTEDGE, WC_LISTVIEW, "",
        WS_CHILD | LVS_REPORT | LVS_SINGLESEL | WS_VSCROLL,
        810, yPos, 350, 300,
        hwndMain, (HMENU)IDC_LOG_LIST, hInstance, NULL);

    ListView_SetExtendedListViewStyle(hwndLogList,
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    lvc.cx = 80;
    lvc.pszText = (LPSTR)"Hora";
    ListView_InsertColumn(hwndLogList, 0, &lvc);

    lvc.cx = 250;
    lvc.pszText = (LPSTR)"Mensaje";
    ListView_InsertColumn(hwndLogList, 1, &lvc);
}

void MainWindow::show(int nCmdShow) {
    ShowWindow(hwndMain, nCmdShow);
    UpdateWindow(hwndMain);
}

int MainWindow::messageLoop() {
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}

LRESULT CALLBACK MainWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (!g_mainWindow) {
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }

    switch (msg) {
        case WM_NOTIFY: {
            NMHDR* pnmhdr = (NMHDR*)lParam;
            if (pnmhdr->idFrom == IDC_TAB_CONTROL && pnmhdr->code == TCN_SELCHANGE) {
                g_mainWindow->onTabChanged();
            }
            break;
        }

        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            int wmEvent = HIWORD(wParam);

            switch (wmId) {
                case IDC_RUN_BUTTON:
                    g_mainWindow->onRunSimulation();
                    break;
                case IDC_STEP_BUTTON:
                    g_mainWindow->onStepSimulation();
                    break;
                case IDC_RESET_BUTTON:
                    g_mainWindow->onResetSimulation();
                    break;
                case IDC_ALGORITHM_COMBO:
                    if (wmEvent == CBN_SELCHANGE) {
                        g_mainWindow->onAlgorithmChanged();
                    }
                    break;
                case IDC_START_MONITOR:
                    g_mainWindow->onStartMonitor();
                    break;
                case IDC_STOP_MONITOR:
                    g_mainWindow->onStopMonitor();
                    break;
                case IDC_CLEAR_LOG:
                    g_mainWindow->systemMonitor.clearLogs();
                    ListView_DeleteAllItems(g_mainWindow->hwndLogList);
                    break;
                case IDC_CLEAR_SIM_LOG:
                    g_mainWindow->clearSimulationLog();
                    break;
            }
            break;
        }

        case WM_TIMER: {
            if (wParam == ID_TIMER_MONITOR) {
                g_mainWindow->updateMonitorDisplay();
                g_mainWindow->updateProcessList();
                g_mainWindow->updateLogList();
            }
            break;
        }

        case WM_SIZE: {
            int width = LOWORD(lParam);
            int height = HIWORD(lParam);
            SetWindowPos(g_mainWindow->hwndTab, NULL, 0, 0, width, height, SWP_NOZORDER);
            break;
        }

        case WM_DESTROY:
            KillTimer(hwnd, ID_TIMER_MONITOR);
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }

    return 0;
}

void MainWindow::onTabChanged() {
    int tabIndex = TabCtrl_GetCurSel(hwndTab);

    if (tabIndex == 0) {
        showSimulatorControls(true);
        showMonitorControls(false);
        KillTimer(hwndMain, ID_TIMER_MONITOR);
    } else {
        showSimulatorControls(false);
        showMonitorControls(true);

        // Actualizar inmediatamente
        updateMonitorDisplay();
        updateProcessList();
        updateLogList();
    }
}

void MainWindow::showSimulatorControls(bool show) {
    int cmd = show ? SW_SHOW : SW_HIDE;
    ShowWindow(hwndPageSequence, cmd);
    ShowWindow(hwndFrameCount, cmd);
    ShowWindow(hwndFrameSpin, cmd);
    ShowWindow(hwndAlgorithmCombo, cmd);
    ShowWindow(hwndRunButton, cmd);
    ShowWindow(hwndStepButton, cmd);
    ShowWindow(hwndResetButton, cmd);
    ShowWindow(hwndResultTable, cmd);
    ShowWindow(hwndStatsLabel, cmd);
    ShowWindow(hwndSimLogList, cmd);
    ShowWindow(hwndClearSimLog, cmd);

    updateAlgorithmSpecificControls();
}

void MainWindow::showMonitorControls(bool show) {
    int cmd = show ? SW_SHOW : SW_HIDE;
    ShowWindow(hwndMonitorList, cmd);
    ShowWindow(hwndProcessList, cmd);
    ShowWindow(hwndLogList, cmd);
    ShowWindow(hwndStartMonitor, cmd);
    ShowWindow(hwndStopMonitor, cmd);
    ShowWindow(hwndUpdateInterval, cmd);
    ShowWindow(hwndClearLog, cmd);
}

void MainWindow::onAlgorithmChanged() {
    updateAlgorithmSpecificControls();
}

void MainWindow::updateAlgorithmSpecificControls() {
    Algorithm algo = getSelectedAlgorithm();

    bool showTau = (algo == Algorithm::WORKING_SET || algo == Algorithm::WSCLOCK);
    bool showReset = (algo == Algorithm::NRU);
    bool showModified = (algo == Algorithm::NRU || algo == Algorithm::WSCLOCK);

    ShowWindow(hwndTauLabel, showTau ? SW_SHOW : SW_HIDE);
    ShowWindow(hwndTauEdit, showTau ? SW_SHOW : SW_HIDE);
    ShowWindow(hwndResetLabel, showReset ? SW_SHOW : SW_HIDE);
    ShowWindow(hwndResetInterval, showReset ? SW_SHOW : SW_HIDE);
    ShowWindow(hwndModifiedLabel, showModified ? SW_SHOW : SW_HIDE);
    ShowWindow(hwndModifiedPages, showModified ? SW_SHOW : SW_HIDE);
}

void MainWindow::onRunSimulation() {
    stepByStepMode = false;
    clearSimulationLog();

    // Configurar simulador
    simulator.setFrameCount(getFrameCount());
    simulator.setPageSequence(getPageSequence());
    simulator.setTau(getTau());
    simulator.setResetInterval(getResetInterval());

    // Configurar bits de modificación
    std::vector<int> modPages = getModifiedPages();
    std::map<int, bool> modBits;
    for (int p : modPages) {
        modBits[p] = true;
    }
    simulator.setModifiedBitsMap(modBits);

    // Log inicial
    Algorithm algo = getSelectedAlgorithm();
    addSimulationLog("=== Iniciando simulación ===", 0);
    addSimulationLog("Algoritmo: " + std::string(getAlgorithmName(algo)), 0);
    addSimulationLog("Marcos: " + std::to_string(getFrameCount()), 0);

    if (!modPages.empty()) {
        std::string modStr = "Páginas con M=1: ";
        for (size_t i = 0; i < modPages.size(); i++) {
            if (i > 0) modStr += ",";
            modStr += std::to_string(modPages[i]);
        }
        addSimulationLog(modStr, 0);
    }

    // Ejecutar algoritmo
    currentResult = simulator.runAlgorithm(algo);

    // Registrar cada paso en el log
    for (const auto& step : currentResult.steps) {
        std::string logMsg = "Paso " + std::to_string(step.stepNumber) +
                            ": Página " + std::to_string(step.page);
        if (step.pageFault) {
            logMsg += " -> FALLO";
            if (step.victimPage >= 0) {
                logMsg += " (víctima: " + std::to_string(step.victimPage) + ")";
            }
        } else {
            logMsg += " -> HIT";
        }
        addSimulationLog(logMsg, step.pageFault ? 1 : 0);
    }

    // Resumen
    int total = currentResult.totalFaults + currentResult.totalHits;
    double faultRate = total > 0 ? (100.0 * currentResult.totalFaults / total) : 0;
    addSimulationLog("=== Simulación completada ===", 0);
    addSimulationLog("Total fallos: " + std::to_string(currentResult.totalFaults) +
                    " | Hits: " + std::to_string(currentResult.totalHits) +
                    " | Tasa: " + std::to_string((int)faultRate) + "%", 0);

    // Mostrar resultados
    updateResultTable();
    updateStatsLabel();
}

void MainWindow::onStepSimulation() {
    Algorithm algo = getSelectedAlgorithm();

    if (!stepByStepMode) {
        // Iniciar modo paso a paso
        stepByStepMode = true;
        currentStepIndex = 0;
        clearSimulationLog();

        // Configurar simulador
        simulator.setFrameCount(getFrameCount());
        simulator.setPageSequence(getPageSequence());
        simulator.setTau(getTau());
        simulator.setResetInterval(getResetInterval());

        // Configurar bits de modificación
        std::vector<int> modPages = getModifiedPages();
        std::map<int, bool> modBits;
        for (int p : modPages) {
            modBits[p] = true;
        }
        simulator.setModifiedBitsMap(modBits);

        // Log inicial
        addSimulationLog("=== Iniciando simulación paso a paso ===", 0);
        addSimulationLog("Algoritmo: " + std::string(getAlgorithmName(algo)), 0);
        addSimulationLog("Marcos: " + std::to_string(getFrameCount()), 0);

        if (!modPages.empty()) {
            std::string modStr = "Páginas con M=1: ";
            for (size_t i = 0; i < modPages.size(); i++) {
                if (i > 0) modStr += ",";
                modStr += std::to_string(modPages[i]);
            }
            addSimulationLog(modStr, 0);
        }

        // Obtener resultado completo
        SimulationResult fullResult = simulator.runAlgorithm(algo);
        currentResult.algorithmName = fullResult.algorithmName;
        currentResult.steps.clear();
        currentResult.totalFaults = 0;
        currentResult.totalHits = 0;

        // Limpiar tabla
        ListView_DeleteAllItems(hwndResultTable);

        // Configurar columnas
        while (ListView_DeleteColumn(hwndResultTable, 2)) {}

        LVCOLUMN lvc;
        lvc.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT;
        lvc.fmt = LVCFMT_CENTER;
        lvc.cx = 60;

        int frameCount = getFrameCount();
        for (int i = 0; i < frameCount; i++) {
            char buffer[16];
            snprintf(buffer, sizeof(buffer), "B%d", i);
            lvc.pszText = buffer;
            ListView_InsertColumn(hwndResultTable, 2 + i, &lvc);
        }

        // Mostrar primer paso
        if (fullResult.steps.size() > 0) {
            currentResult.steps.push_back(fullResult.steps[0]);
            if (fullResult.steps[0].pageFault) {
                currentResult.totalFaults = 1;
            } else {
                currentResult.totalHits = 1;
            }

            // Log del paso
            const auto& step = fullResult.steps[0];
            std::string logMsg = ">>> Paso " + std::to_string(step.stepNumber) +
                                ": Página " + std::to_string(step.page);
            addSimulationLog(logMsg, 0);

            if (step.pageFault) {
                addSimulationLog("  FALLO DE PÁGINA", 2);
                if (step.victimPage >= 0) {
                    addSimulationLog("  Víctima seleccionada: " + std::to_string(step.victimPage), 1);
                } else {
                    addSimulationLog("  Cargado en marco vacío", 0);
                }
            } else {
                addSimulationLog("  HIT - Página en memoria", 0);
            }

            if (!step.notes.empty()) {
                addSimulationLog("  " + step.notes, 0);
            }

            currentStepIndex = 1;
        }
    } else {
        // Avanzar un paso
        SimulationResult fullResult = simulator.runAlgorithm(algo);

        if (currentStepIndex < (int)fullResult.steps.size()) {
            const auto& step = fullResult.steps[currentStepIndex];
            currentResult.steps.push_back(step);
            if (step.pageFault) {
                currentResult.totalFaults++;
            } else {
                currentResult.totalHits++;
            }

            // Log del paso
            std::string logMsg = ">>> Paso " + std::to_string(step.stepNumber) +
                                ": Página " + std::to_string(step.page);
            addSimulationLog(logMsg, 0);

            if (step.pageFault) {
                addSimulationLog("  FALLO DE PÁGINA", 2);
                if (step.victimPage >= 0) {
                    addSimulationLog("  Víctima seleccionada: " + std::to_string(step.victimPage), 1);
                } else {
                    addSimulationLog("  Cargado en marco vacío", 0);
                }
            } else {
                addSimulationLog("  HIT - Página en memoria", 0);
            }

            if (!step.notes.empty()) {
                addSimulationLog("  " + step.notes, 0);
            }

            // Mostrar estado actual de los marcos
            std::string framesStr = "  Marcos: [";
            for (size_t i = 0; i < step.frames.size(); i++) {
                if (i > 0) framesStr += ", ";
                if (step.frames[i].page >= 0) {
                    framesStr += std::to_string(step.frames[i].page);
                } else {
                    framesStr += "-";
                }
            }
            framesStr += "]";
            addSimulationLog(framesStr, 0);

            currentStepIndex++;
        }
    }

    updateResultTable();
    updateStatsLabel();

    // Verificar si terminó
    SimulationResult fullResult = simulator.runAlgorithm(algo);
    if (currentStepIndex >= (int)fullResult.steps.size()) {
        stepByStepMode = false;
        SetWindowText(hwndStepButton, "Paso a Paso");

        // Log final
        int total = currentResult.totalFaults + currentResult.totalHits;
        double faultRate = total > 0 ? (100.0 * currentResult.totalFaults / total) : 0;
        addSimulationLog("=== Simulación completada ===", 0);
        addSimulationLog("Total fallos: " + std::to_string(currentResult.totalFaults) +
                        " | Hits: " + std::to_string(currentResult.totalHits) +
                        " | Tasa: " + std::to_string((int)faultRate) + "%", 0);
    } else {
        SetWindowText(hwndStepButton, "Siguiente Paso");
    }
}

void MainWindow::onResetSimulation() {
    stepByStepMode = false;
    currentStepIndex = 0;
    currentResult.steps.clear();
    currentResult.totalFaults = 0;
    currentResult.totalHits = 0;

    ListView_DeleteAllItems(hwndResultTable);
    SetWindowText(hwndStatsLabel, "Fallos: 0 | Hits: 0 | Tasa de fallos: 0%");
    SetWindowText(hwndStepButton, "Paso a Paso");

    clearSimulationLog();
    addSimulationLog("Simulación reiniciada", 0);
}

void MainWindow::updateResultTable() {
    ListView_DeleteAllItems(hwndResultTable);

    // Asegurar que las columnas están configuradas
    while (ListView_DeleteColumn(hwndResultTable, 2)) {}

    LVCOLUMN lvc;
    lvc.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT;
    lvc.fmt = LVCFMT_CENTER;
    lvc.cx = 60;

    int frameCount = getFrameCount();
    for (int i = 0; i < frameCount; i++) {
        char buffer[16];
        snprintf(buffer, sizeof(buffer), "B%d", i);
        lvc.pszText = buffer;
        ListView_InsertColumn(hwndResultTable, 2 + i, &lvc);
    }

    Algorithm algo = getSelectedAlgorithm();
    bool showRefBit = (algo == Algorithm::SECOND_CHANCE || algo == Algorithm::NRU ||
                       algo == Algorithm::CLOCK || algo == Algorithm::WSCLOCK);
    bool showClock = (algo == Algorithm::CLOCK || algo == Algorithm::WSCLOCK);

    int extraCol = 2 + frameCount;

    if (showRefBit) {
        lvc.cx = 50;
        lvc.pszText = (LPSTR)"R";
        ListView_InsertColumn(hwndResultTable, extraCol++, &lvc);
    }

    if (algo == Algorithm::NRU || algo == Algorithm::WSCLOCK) {
        lvc.cx = 50;
        lvc.pszText = (LPSTR)"M";
        ListView_InsertColumn(hwndResultTable, extraCol++, &lvc);
    }

    if (showClock) {
        lvc.cx = 50;
        lvc.pszText = (LPSTR)"Ptr";
        ListView_InsertColumn(hwndResultTable, extraCol++, &lvc);
    }

    lvc.cx = 60;
    lvc.pszText = (LPSTR)"Fallo";
    ListView_InsertColumn(hwndResultTable, extraCol++, &lvc);

    lvc.cx = 70;
    lvc.pszText = (LPSTR)"Víctima";
    ListView_InsertColumn(hwndResultTable, extraCol++, &lvc);

    lvc.cx = 180;
    lvc.pszText = (LPSTR)"Notas";
    ListView_InsertColumn(hwndResultTable, extraCol++, &lvc);

    // Insertar filas
    for (const auto& step : currentResult.steps) {
        LVITEM lvi;
        lvi.mask = LVIF_TEXT;
        lvi.iItem = step.stepNumber - 1;
        lvi.iSubItem = 0;

        char buffer[64];

        // Número de paso
        snprintf(buffer, sizeof(buffer), "%d", step.stepNumber);
        lvi.pszText = buffer;
        ListView_InsertItem(hwndResultTable, &lvi);

        // Página
        snprintf(buffer, sizeof(buffer), "%d", step.page);
        ListView_SetItemText(hwndResultTable, lvi.iItem, 1, buffer);

        // Marcos
        for (int i = 0; i < frameCount && i < (int)step.frames.size(); i++) {
            if (step.frames[i].page >= 0) {
                snprintf(buffer, sizeof(buffer), "%d", step.frames[i].page);
            } else {
                strcpy(buffer, "-");
            }
            ListView_SetItemText(hwndResultTable, lvi.iItem, 2 + i, buffer);
        }

        int col = 2 + frameCount;

        // Bits R (si aplica)
        if (showRefBit) {
            std::string rBits;
            for (int i = 0; i < (int)step.frames.size() && i < frameCount; i++) {
                rBits += step.frames[i].referenceBit ? "1" : "0";
            }
            ListView_SetItemText(hwndResultTable, lvi.iItem, col++, (LPSTR)rBits.c_str());
        }

        // Bits M (si aplica)
        if (algo == Algorithm::NRU || algo == Algorithm::WSCLOCK) {
            std::string mBits;
            for (int i = 0; i < (int)step.frames.size() && i < frameCount; i++) {
                mBits += step.frames[i].modifiedBit ? "1" : "0";
            }
            ListView_SetItemText(hwndResultTable, lvi.iItem, col++, (LPSTR)mBits.c_str());
        }

        // Puntero del reloj
        if (showClock) {
            snprintf(buffer, sizeof(buffer), "%d", step.clockPointer);
            ListView_SetItemText(hwndResultTable, lvi.iItem, col++, buffer);
        }

        // Fallo
        ListView_SetItemText(hwndResultTable, lvi.iItem, col++, (LPSTR)(step.pageFault ? "Sí" : "No"));

        // Víctima
        if (step.victimPage >= 0) {
            snprintf(buffer, sizeof(buffer), "%d", step.victimPage);
        } else {
            strcpy(buffer, "-");
        }
        ListView_SetItemText(hwndResultTable, lvi.iItem, col++, buffer);

        // Notas
        ListView_SetItemText(hwndResultTable, lvi.iItem, col++, (LPSTR)step.notes.c_str());
    }

    // Auto-scroll a la última fila
    if (!currentResult.steps.empty()) {
        ListView_EnsureVisible(hwndResultTable, (int)currentResult.steps.size() - 1, FALSE);
    }
}

void MainWindow::updateStatsLabel() {
    int total = currentResult.totalFaults + currentResult.totalHits;
    double faultRate = total > 0 ? (100.0 * currentResult.totalFaults / total) : 0;

    char buffer[256];
    snprintf(buffer, sizeof(buffer), "Fallos: %d | Hits: %d | Tasa de fallos: %.1f%%",
             currentResult.totalFaults, currentResult.totalHits, faultRate);
    SetWindowText(hwndStatsLabel, buffer);
}

void MainWindow::onStartMonitor() {
    char buffer[16];
    GetWindowText(hwndUpdateInterval, buffer, sizeof(buffer));
    int interval = atoi(buffer);
    if (interval < 100) interval = 100;
    if (interval > 10000) interval = 10000;

    systemMonitor.setUpdateInterval(interval);
    systemMonitor.startMonitoring(interval);

    SetTimer(hwndMain, ID_TIMER_MONITOR, interval, NULL);

    EnableWindow(hwndStartMonitor, FALSE);
    EnableWindow(hwndStopMonitor, TRUE);
}

void MainWindow::onStopMonitor() {
    systemMonitor.stopMonitoring();
    KillTimer(hwndMain, ID_TIMER_MONITOR);

    EnableWindow(hwndStartMonitor, TRUE);
    EnableWindow(hwndStopMonitor, FALSE);
}

void MainWindow::updateMonitorDisplay() {
    SystemMetrics metrics = systemMonitor.getMetrics();

    ListView_DeleteAllItems(hwndMonitorList);

    auto addMetric = [this](const char* name, const char* value) {
        int index = ListView_GetItemCount(hwndMonitorList);
        LVITEM lvi;
        lvi.mask = LVIF_TEXT;
        lvi.iItem = index;
        lvi.iSubItem = 0;
        lvi.pszText = (LPSTR)name;
        ListView_InsertItem(hwndMonitorList, &lvi);
        ListView_SetItemText(hwndMonitorList, index, 1, (LPSTR)value);
    };

    char buffer[64];

    snprintf(buffer, sizeof(buffer), "%.1f%%", metrics.cpuUsage);
    addMetric("Uso de CPU", buffer);

    snprintf(buffer, sizeof(buffer), "%.0f", metrics.interruptsPerSec);
    addMetric("Interrupciones/seg", buffer);

    snprintf(buffer, sizeof(buffer), "%.0f", metrics.contextSwitchesPerSec);
    addMetric("Cambios contexto/seg", buffer);

    snprintf(buffer, sizeof(buffer), "%.0f", metrics.systemCallsPerSec);
    addMetric("Llamadas sistema/seg", buffer);

    addMetric("", "");  // Separador

    snprintf(buffer, sizeof(buffer), "%.1f%%", metrics.memoryUsagePercent);
    addMetric("Uso de memoria", buffer);

    addMetric("Memoria física total", formatMemoryGB(metrics.totalPhysicalMemory).c_str());
    addMetric("Memoria física usada", formatMemoryGB(metrics.usedPhysicalMemory).c_str());
    addMetric("Memoria física libre", formatMemoryGB(metrics.availablePhysicalMemory).c_str());

    addMetric("", "");  // Separador

    snprintf(buffer, sizeof(buffer), "%.0f", metrics.pageFaultsPerSec);
    addMetric("Fallos de página/seg", buffer);

    snprintf(buffer, sizeof(buffer), "%.0f", metrics.pagesInputPerSec);
    addMetric("Páginas leídas/seg", buffer);

    snprintf(buffer, sizeof(buffer), "%.0f", metrics.pagesOutputPerSec);
    addMetric("Páginas escritas/seg", buffer);

    addMetric("", "");  // Separador

    snprintf(buffer, sizeof(buffer), "%lu", metrics.processCount);
    addMetric("Procesos", buffer);

    snprintf(buffer, sizeof(buffer), "%lu", metrics.threadCount);
    addMetric("Hilos", buffer);

    snprintf(buffer, sizeof(buffer), "%lu", metrics.handleCount);
    addMetric("Handles", buffer);
}

void MainWindow::updateProcessList() {
    std::vector<ProcessInfo> processes = systemMonitor.getTopProcesses(10);

    ListView_DeleteAllItems(hwndProcessList);

    for (const auto& proc : processes) {
        int index = ListView_GetItemCount(hwndProcessList);
        LVITEM lvi;
        lvi.mask = LVIF_TEXT;
        lvi.iItem = index;
        lvi.iSubItem = 0;

        char buffer[64];
        snprintf(buffer, sizeof(buffer), "%lu", proc.pid);
        lvi.pszText = buffer;
        ListView_InsertItem(hwndProcessList, &lvi);

        ListView_SetItemText(hwndProcessList, index, 1, (LPSTR)proc.name.c_str());
        ListView_SetItemText(hwndProcessList, index, 2, (LPSTR)formatMemoryMB(proc.workingSetSize).c_str());
    }
}

void MainWindow::updateLogList() {
    std::vector<LogEntry> logs = systemMonitor.getRecentLogs(50);

    // Solo agregar nuevas entradas
    int currentCount = ListView_GetItemCount(hwndLogList);
    int newCount = (int)logs.size();

    for (int i = currentCount; i < newCount; i++) {
        const LogEntry& entry = logs[i];

        LVITEM lvi;
        lvi.mask = LVIF_TEXT;
        lvi.iItem = i;
        lvi.iSubItem = 0;
        lvi.pszText = (LPSTR)entry.timestamp.c_str();
        ListView_InsertItem(hwndLogList, &lvi);

        ListView_SetItemText(hwndLogList, i, 1, (LPSTR)entry.message.c_str());
    }

    // Auto-scroll
    if (newCount > currentCount) {
        ListView_EnsureVisible(hwndLogList, newCount - 1, FALSE);
    }
}

int MainWindow::getFrameCount() {
    char buffer[16];
    GetWindowText(hwndFrameCount, buffer, sizeof(buffer));
    int count = atoi(buffer);
    return count > 0 ? count : 3;
}

int MainWindow::getTau() {
    char buffer[16];
    GetWindowText(hwndTauEdit, buffer, sizeof(buffer));
    int tau = atoi(buffer);
    return tau > 0 ? tau : 3;
}

int MainWindow::getResetInterval() {
    char buffer[16];
    GetWindowText(hwndResetInterval, buffer, sizeof(buffer));
    int interval = atoi(buffer);
    return interval > 0 ? interval : 3;
}

Algorithm MainWindow::getSelectedAlgorithm() {
    int sel = (int)SendMessage(hwndAlgorithmCombo, CB_GETCURSEL, 0, 0);
    switch (sel) {
        case 0: return Algorithm::FIFO;
        case 1: return Algorithm::SECOND_CHANCE;
        case 2: return Algorithm::NRU;
        case 3: return Algorithm::LRU;
        case 4: return Algorithm::WORKING_SET;
        case 5: return Algorithm::CLOCK;
        case 6: return Algorithm::WSCLOCK;
        case 7: return Algorithm::OPTIMAL;
        default: return Algorithm::FIFO;
    }
}

std::vector<int> MainWindow::getPageSequence() {
    char buffer[1024];
    GetWindowText(hwndPageSequence, buffer, sizeof(buffer));
    return parsePageSequence(buffer);
}

std::vector<int> MainWindow::getModifiedPages() {
    char buffer[256];
    GetWindowText(hwndModifiedPages, buffer, sizeof(buffer));
    return parsePageSequence(buffer);
}

void MainWindow::addSimulationLog(const std::string& message, int level) {
    int index = ListView_GetItemCount(hwndSimLogList);

    LVITEM lvi;
    lvi.mask = LVIF_TEXT;
    lvi.iItem = index;
    lvi.iSubItem = 0;

    std::string timestamp = getCurrentTimestamp();
    lvi.pszText = (LPSTR)timestamp.c_str();
    ListView_InsertItem(hwndSimLogList, &lvi);

    ListView_SetItemText(hwndSimLogList, index, 1, (LPSTR)message.c_str());

    // Auto-scroll
    ListView_EnsureVisible(hwndSimLogList, index, FALSE);
}

void MainWindow::clearSimulationLog() {
    ListView_DeleteAllItems(hwndSimLogList);
}

std::string MainWindow::getCurrentTimestamp() {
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
