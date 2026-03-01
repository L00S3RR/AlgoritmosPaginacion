#ifndef GUI_H
#define GUI_H

#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include "algorithms.h"
#include "system_monitor.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdi32.lib")

// IDs de controles
#define IDC_TAB_CONTROL         1001
#define IDC_PAGE_SEQUENCE       1002
#define IDC_FRAME_COUNT         1003
#define IDC_FRAME_SPIN          1004
#define IDC_ALGORITHM_COMBO     1005
#define IDC_RUN_BUTTON          1006
#define IDC_STEP_BUTTON         1007
#define IDC_RESET_BUTTON        1008
#define IDC_RESULT_TABLE        1009
#define IDC_TAU_EDIT            1010
#define IDC_RESET_INTERVAL      1011
#define IDC_STATS_LABEL         1012
#define IDC_MONITOR_LIST        1013
#define IDC_PROCESS_LIST        1014
#define IDC_LOG_LIST            1015
#define IDC_START_MONITOR       1016
#define IDC_STOP_MONITOR        1017
#define IDC_UPDATE_INTERVAL     1018
#define IDC_CLEAR_LOG           1019
#define IDC_MODIFIED_PAGES      1020
#define IDC_SIM_LOG_LIST        1021
#define IDC_CLEAR_SIM_LOG       1022

#define ID_TIMER_MONITOR        2001
#define ID_TIMER_STEP           2002

class MainWindow {
public:
    MainWindow();
    ~MainWindow();

    bool create(HINSTANCE hInstance);
    void show(int nCmdShow);
    int messageLoop();

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

private:
    HWND hwndMain;
    HWND hwndTab;
    HINSTANCE hInstance;

    // Controles del simulador
    HWND hwndPageSequence;
    HWND hwndFrameCount;
    HWND hwndFrameSpin;
    HWND hwndAlgorithmCombo;
    HWND hwndRunButton;
    HWND hwndStepButton;
    HWND hwndResetButton;
    HWND hwndResultTable;
    HWND hwndTauEdit;
    HWND hwndResetInterval;
    HWND hwndStatsLabel;
    HWND hwndTauLabel;
    HWND hwndResetLabel;
    HWND hwndModifiedPages;
    HWND hwndModifiedLabel;
    HWND hwndSimLogList;
    HWND hwndClearSimLog;

    // Controles del monitor
    HWND hwndMonitorList;
    HWND hwndProcessList;
    HWND hwndLogList;
    HWND hwndStartMonitor;
    HWND hwndStopMonitor;
    HWND hwndUpdateInterval;
    HWND hwndClearLog;

    // Simulador
    PageReplacementSimulator simulator;
    SimulationResult currentResult;
    bool stepByStepMode;
    int currentStepIndex;

    // Monitor
    SystemMonitor systemMonitor;

    // Métodos privados
    void createSimulatorTab();
    void createMonitorTab();
    void onTabChanged();
    void onRunSimulation();
    void onStepSimulation();
    void onResetSimulation();
    void onAlgorithmChanged();
    void updateResultTable();
    void updateStatsLabel();
    void showSimulatorControls(bool show);
    void showMonitorControls(bool show);
    void updateAlgorithmSpecificControls();

    // Monitor
    void onStartMonitor();
    void onStopMonitor();
    void updateMonitorDisplay();
    void updateProcessList();
    void updateLogList();

    // Utilidades
    int getFrameCount();
    int getTau();
    int getResetInterval();
    Algorithm getSelectedAlgorithm();
    std::vector<int> getPageSequence();
    std::vector<int> getModifiedPages();

    // Log de simulación
    void addSimulationLog(const std::string& message, int level = 0);
    void clearSimulationLog();
    std::string getCurrentTimestamp();
};

#endif // GUI_H
