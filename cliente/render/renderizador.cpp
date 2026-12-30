#include "renderizador.h"

#include <d3dcompiler.h>
#include <cstring>
#include <vector>

namespace {

struct Vertice {
    float x, y, z;
    D3DCOLOR cor;
};

const char* const CODIGO_SHADER = R"(
struct Dados {
    float4 posicao : POSITION;
    float4 cor     : COLOR0;
};
row_major float4x4 visaoProjecao : register(c0);
Dados vertice(Dados entrada) {
    entrada.posicao = mul(entrada.posicao, visaoProjecao);
    return entrada;
}
float4 pixel(float4 cor : COLOR0) : COLOR0 { return cor; }
)";

bool compilar(const char* funcao, const char* perfil,
              Microsoft::WRL::ComPtr<ID3DBlob>& saida) {
    Microsoft::WRL::ComPtr<ID3DBlob> erros;
    const HRESULT hr = D3DCompile(CODIGO_SHADER, std::strlen(CODIGO_SHADER), nullptr,
                                  nullptr, nullptr, funcao, perfil, 0, 0,
                                  saida.GetAddressOf(), erros.GetAddressOf());
    if (FAILED(hr) && erros)
        OutputDebugStringA(static_cast<const char*>(erros->GetBufferPointer()));
    return SUCCEEDED(hr);
}

}  // namespace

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
            return criarCena();
    }
    return false;
}

// Shaders, formato e buffer MANAGED sobrevivem ao Reset: criar uma vez só.
bool Renderizador::criarCena() {
    Microsoft::WRL::ComPtr<ID3DBlob> vs, ps;
    if (!compilar("vertice", "vs_3_0", vs) || !compilar("pixel", "ps_3_0", ps)) return false;
    if (FAILED(dispositivo_->CreateVertexShader(
            static_cast<const DWORD*>(vs->GetBufferPointer()), shaderVertice_.GetAddressOf())))
        return false;
    if (FAILED(dispositivo_->CreatePixelShader(
            static_cast<const DWORD*>(ps->GetBufferPointer()), shaderPixel_.GetAddressOf())))
        return false;

    const D3DVERTEXELEMENT9 elementos[] = {
        { 0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 0, 12, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
        D3DDECL_END()
    };
    if (FAILED(dispositivo_->CreateVertexDeclaration(elementos, formato_.GetAddressOf())))
        return false;

    std::vector<Vertice> cena;

    // chão da Fossa: 20 x 20 ladrilhos de 1 m, em dois tons de ferro oxidado
    for (int linha = 0; linha < 20; ++linha) {
        for (int coluna = 0; coluna < 20; ++coluna) {
            const float x0 = coluna - 10.0f, z0 = linha - 10.0f;
            const float x1 = x0 + 1.0f, z1 = z0 + 1.0f;
            const D3DCOLOR cor = (linha + coluna) % 2 == 0 ? D3DCOLOR_XRGB(0x4A, 0x3B, 0x32)
                                                           : D3DCOLOR_XRGB(0x38, 0x2D, 0x26);
            cena.push_back({ x0, 0.0f, z0, cor });
            cena.push_back({ x0, 0.0f, z1, cor });
            cena.push_back({ x1, 0.0f, z1, cor });
            cena.push_back({ x0, 0.0f, z0, cor });
            cena.push_back({ x1, 0.0f, z1, cor });
            cena.push_back({ x1, 0.0f, z0, cor });
        }
    }

    // triângulo em pé no centro, como referência de altura
    cena.push_back({ 0.0f, 1.8f, 0.0f, D3DCOLOR_XRGB(0xC1, 0x57, 0x2B) });
    cena.push_back({ 0.6f, 0.1f, 0.0f, D3DCOLOR_XRGB(0x3E, 0xD6, 0xB5) });
    cena.push_back({ -0.6f, 0.1f, 0.0f, D3DCOLOR_XRGB(0xC7, 0x9A, 0x3B) });

    totalTriangulos_ = static_cast<UINT>(cena.size() / 3);
    const UINT bytes = static_cast<UINT>(cena.size() * sizeof(Vertice));
    if (FAILED(dispositivo_->CreateVertexBuffer(bytes, D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED,
                                                vertices_.GetAddressOf(), nullptr)))
        return false;
    void* destino = nullptr;
    if (FAILED(vertices_->Lock(0, 0, &destino, 0))) return false;
    std::memcpy(destino, cena.data(), bytes);
    vertices_->Unlock();
    return true;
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

void Renderizador::desenhar(const Camera& camera) {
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
        // o Reset zera os estados, por isso são definidos a cada quadro
        dispositivo_->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        dispositivo_->SetVertexDeclaration(formato_.Get());
        dispositivo_->SetStreamSource(0, vertices_.Get(), 0, sizeof(Vertice));
        dispositivo_->SetVertexShader(shaderVertice_.Get());
        dispositivo_->SetPixelShader(shaderPixel_.Get());
        const Matriz matriz = camera.visaoProjecao(
            static_cast<float>(parametros_.BackBufferWidth) /
            static_cast<float>(parametros_.BackBufferHeight));
        dispositivo_->SetVertexShaderConstantF(0, &matriz.m[0][0], 4);
        dispositivo_->DrawPrimitive(D3DPT_TRIANGLELIST, 0, totalTriangulos_);
        dispositivo_->EndScene();
    }
    if (dispositivo_->Present(nullptr, nullptr, nullptr, nullptr) == D3DERR_DEVICELOST)
        perdido_ = true;
}
