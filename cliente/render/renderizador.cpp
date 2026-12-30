#include "renderizador.h"

bool Renderizador::iniciar(HWND janela, UINT largura, UINT altura) {
    d3d_.Attach(Direct3DCreate9(D3D_SDK_VERSION));
    if (!d3d_) return false;

    parametros_.Windowed = TRUE;
    parametros_.SwapEffect = D3DSWAPEFFECT_DISCARD;
    parametros_.hDeviceWindow = janela;
    parametros_.BackBufferWidth = largura;
    parametros_.BackBufferHeight = altura;
    parametros_.BackBufferFormat = D3DFMT_UNKNOWN;
    parametros_.EnableAutoDepthStencil = TRUE;
    parametros_.AutoDepthStencilFormat = D3DFMT_D24S8;
    parametros_.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

    // tenta processar vértices na GPU; se não der, usa a CPU
    const DWORD modos[] = { D3DCREATE_HARDWARE_VERTEXPROCESSING,
                            D3DCREATE_SOFTWARE_VERTEXPROCESSING };
    for (DWORD modo : modos) {
        if (SUCCEEDED(d3d_->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, janela,
                                         modo, &parametros_,
                                         dispositivo_.ReleaseAndGetAddressOf())))
            return true;
    }
    return false;
}

void Renderizador::redimensionar(UINT largura, UINT altura) {
    if (largura == 0 || altura == 0) return;  // minimizada
    if (largura == parametros_.BackBufferWidth && altura == parametros_.BackBufferHeight) return;
    parametros_.BackBufferWidth = largura;
    parametros_.BackBufferHeight = altura;
    precisaRecriar_ = true;
}

bool Renderizador::recriar() {
    // Quando houver recursos em D3DPOOL_DEFAULT: liberar aqui, antes do Reset,
    // e criar de novo depois dele.
    if (FAILED(dispositivo_->Reset(&parametros_))) return false;
    precisaRecriar_ = false;
    perdido_ = false;
    return true;
}

void Renderizador::desenhar() {
    if (perdido_) {
        const HRESULT estado = dispositivo_->TestCooperativeLevel();
        if (estado == D3DERR_DEVICELOST) {  // ainda não dá para recuperar
            Sleep(50);
            return;
        }
        precisaRecriar_ = true;
    }
    if (precisaRecriar_ && !recriar()) {
        perdido_ = true;
        Sleep(50);
        return;
    }

    dispositivo_->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL,
                        D3DCOLOR_XRGB(0x17, 0x15, 0x12), 1.0f, 0);
    if (SUCCEEDED(dispositivo_->BeginScene())) {
        dispositivo_->EndScene();
    }
    if (dispositivo_->Present(nullptr, nullptr, nullptr, nullptr) == D3DERR_DEVICELOST)
        perdido_ = true;
}
