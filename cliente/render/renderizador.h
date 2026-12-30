#pragma once
#include <windows.h>
#include <d3d9.h>
#include <wrl/client.h>

class Renderizador {
public:
    bool iniciar(HWND janela, UINT largura, UINT altura);
    void redimensionar(UINT largura, UINT altura);
    void desenhar();

private:
    bool recriar();
    bool criarTriangulo();

    Microsoft::WRL::ComPtr<IDirect3D9> d3d_;
    Microsoft::WRL::ComPtr<IDirect3DDevice9> dispositivo_;
    Microsoft::WRL::ComPtr<IDirect3DVertexShader9> shaderVertice_;
    Microsoft::WRL::ComPtr<IDirect3DPixelShader9> shaderPixel_;
    Microsoft::WRL::ComPtr<IDirect3DVertexDeclaration9> formato_;
    Microsoft::WRL::ComPtr<IDirect3DVertexBuffer9> vertices_;
    D3DPRESENT_PARAMETERS parametros_{};
    bool perdido_ = false;
    bool precisaRecriar_ = false;
};
