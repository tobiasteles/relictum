#include <windows.h>
#include "../render/renderizador.h"

namespace {

Renderizador* g_renderizador = nullptr;
bool g_minimizada = false;

LRESULT CALLBACK tratarMensagem(HWND janela, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SIZE:
        g_minimizada = (wp == SIZE_MINIMIZED);
        if (g_renderizador && !g_minimizada)
            g_renderizador->redimensionar(LOWORD(lp), HIWORD(lp));
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(janela, msg, wp, lp);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instancia, HINSTANCE, PWSTR, int mostrar) {
    SetProcessDPIAware();

    WNDCLASSW classe{};
    classe.lpfnWndProc = tratarMensagem;
    classe.hInstance = instancia;
    classe.hCursor = LoadCursor(nullptr, IDC_ARROW);
    classe.lpszClassName = L"RelictumJanela";
    RegisterClassW(&classe);

    // 1280x720 de área útil, sem contar bordas e título
    RECT area{ 0, 0, 1280, 720 };
    AdjustWindowRect(&area, WS_OVERLAPPEDWINDOW, FALSE);
    HWND janela = CreateWindowW(classe.lpszClassName, L"Relictum", WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT, CW_USEDEFAULT,
                                area.right - area.left, area.bottom - area.top,
                                nullptr, nullptr, instancia, nullptr);
    if (!janela) return 1;

    Renderizador renderizador;
    if (!renderizador.iniciar(janela, 1280, 720)) {
        MessageBoxW(janela, L"Não foi possível iniciar o Direct3D 9.", L"Relictum", MB_ICONERROR);
        return 1;
    }
    g_renderizador = &renderizador;
    ShowWindow(janela, mostrar);

    MSG msg{};
    while (msg.message != WM_QUIT) {
        if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        } else if (g_minimizada) {
            WaitMessage();  // não gasta CPU minimizada
        } else {
            renderizador.desenhar();
        }
    }
    g_renderizador = nullptr;
    return 0;
}
