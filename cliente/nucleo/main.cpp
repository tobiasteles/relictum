#include <windows.h>
#include <windowsx.h>
#include <psapi.h>
#include <objbase.h>

#include <chrono>
#include <cstdio>
#include "../../comum/regras/movimento.h"
#include "../render/renderizador.h"
#include "passo_fixo.h"
#include "registro.h"

namespace {

Renderizador* g_renderizador = nullptr;
bool g_minimizada = false;
Camera g_camera;
bool g_girando = false;
POINT g_mouse{};

LRESULT CALLBACK tratarMensagem(HWND janela, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SIZE:
        g_minimizada = (wp == SIZE_MINIMIZED);
        if (g_renderizador && !g_minimizada)
            g_renderizador->redimensionar(LOWORD(lp), HIWORD(lp));
        return 0;
    case WM_RBUTTONDOWN:
        g_girando = true;
        g_mouse = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        SetCapture(janela);
        return 0;
    case WM_MOUSEMOVE:
        if (g_girando) {
            const POINT agora{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            g_camera.girar(static_cast<float>(agora.x - g_mouse.x),
                           static_cast<float>(agora.y - g_mouse.y));
            g_mouse = agora;
        }
        return 0;
    case WM_RBUTTONUP:
        ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:  // vale também para alt-tab no meio do arrasto
        g_girando = false;
        return 0;
    case WM_MOUSEWHEEL:
        g_camera.aproximar(static_cast<float>(GET_WHEEL_DELTA_WPARAM(wp)) / WHEEL_DELTA);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(janela, msg, wp, lp);
}

// Direção pedida pelo WASD, convertida para o mundo conforme a câmera.
void lerDirecao(HWND janela, float& dx, float& dz) {
    dx = dz = 0.0f;
    if (GetForegroundWindow() != janela) return;  // não anda com outra janela em foco
    const auto apertada = [](int tecla) { return (GetAsyncKeyState(tecla) & 0x8000) != 0; };
    const float paraFrente = static_cast<float>(apertada('W') - apertada('S'));
    const float paraLado = static_cast<float>(apertada('D') - apertada('A'));
    float fx, fz, ldx, ldz;
    g_camera.frente(fx, fz);
    g_camera.direita(ldx, ldz);
    dx = fx * paraFrente + ldx * paraLado;
    dz = fz * paraFrente + ldz * paraLado;
}

// Uma vez por segundo mostra FPS e memória no título; a cada 10 s grava no registro.
class Medidor {
public:
    void reiniciar() {
        quadros_ = 0;
        inicio_ = Relogio::now();
    }

    void contar(HWND janela) {
        ++quadros_;
        const std::chrono::duration<double> passado = Relogio::now() - inicio_;
        if (passado.count() < 1.0) return;

        PROCESS_MEMORY_COUNTERS memoria{};
        GetProcessMemoryInfo(GetCurrentProcess(), &memoria, sizeof(memoria));
        const double fps = quadros_ / passado.count();
        const double mb = memoria.WorkingSetSize / (1024.0 * 1024.0);

        wchar_t titulo[128];
        std::swprintf(titulo, 128, L"Relictum | %.0f FPS | %.0f MB", fps, mb);
        SetWindowTextW(janela, titulo);

        if (++segundos_ % 10 == 0)
            registrar("FPS " + std::to_string(static_cast<int>(fps + 0.5)) + ", memória " +
                      std::to_string(static_cast<int>(mb + 0.5)) + " MB");
        reiniciar();
    }

private:
    using Relogio = std::chrono::steady_clock;
    Relogio::time_point inicio_ = Relogio::now();
    int quadros_ = 0;
    int segundos_ = 0;
};

}  // namespace

int WINAPI wWinMain(HINSTANCE instancia, HINSTANCE, PWSTR, int mostrar) {
    SetProcessDPIAware();
    registrar("Relictum iniciado");
    // o WIC usa COM; a guarda é criada antes do renderizador e destruída depois dele
    struct Com {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        ~Com() { if (SUCCEEDED(hr)) CoUninitialize(); }
    } com;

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
        registrar("Falha ao iniciar o Direct3D 9");
        MessageBoxW(janela, L"Não foi possível iniciar o Direct3D 9.", L"Relictum", MB_ICONERROR);
        return 1;
    }
    g_renderizador = &renderizador;
    ShowWindow(janela, mostrar);

    Medidor medidor;
    PassoFixo relogio;
    Personagem heroi, anterior;
    MSG msg{};
    while (msg.message != WM_QUIT) {
        if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        } else if (g_minimizada) {
            WaitMessage();  // não gasta CPU minimizada
            medidor.reiniciar();
            relogio.reiniciar();
        } else {
            relogio.acumular();
            float dx, dz;
            lerDirecao(janela, dx, dz);
            while (relogio.consumir()) {
                anterior = heroi;
                mover(heroi, dx, dz, PassoFixo::PASSO);
            }
            // desenha entre o passo anterior e o atual
            const float t = relogio.fracao();
            renderizador.desenhar(g_camera, anterior.x + (heroi.x - anterior.x) * t,
                                  anterior.z + (heroi.z - anterior.z) * t,
                                  anterior.angulo + (heroi.angulo - anterior.angulo) * t);
            medidor.contar(janela);
        }
    }
    g_renderizador = nullptr;
    registrar("Relictum encerrado");
    return 0;
}
