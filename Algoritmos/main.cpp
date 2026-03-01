#include <windows.h>
#include "gui.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow) {
    // Evitar warning de parámetros no usados
    (void)hPrevInstance;
    (void)lpCmdLine;

    MainWindow mainWindow;

    if (!mainWindow.create(hInstance)) {
        return 1;
    }

    mainWindow.show(nCmdShow);

    return mainWindow.messageLoop();
}
