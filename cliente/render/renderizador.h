#pragma once
#include <windows.h>
#include <d3d9.h>
#include <wrl/client.h>

#include "../../comum/regras/movimento.h"

#include "camera.h"
#include "textura.h"

class Renderizador {
public:
    bool iniciar(HWND janela, UINT largura, UINT altura);
    void redimensionar(UINT largura, UINT altura);
    // marcador: destino do clique, ou nullptr
    void desenhar(const Camera& camera, float x, float z, float angulo, const Ponto* marcador,
                  const Ponto* rastro);  // rastro: direção do salto, ou nullptr

private:
    bool recriar();
    bool criarCena();

    Microsoft::WRL::ComPtr<IDirect3D9> d3d_;
    Microsoft::WRL::ComPtr<IDirect3DDevice9> dispositivo_;
    Microsoft::WRL::ComPtr<IDirect3DVertexShader9> shaderVertice_;
    Microsoft::WRL::ComPtr<IDirect3DPixelShader9> shaderPixel_;
    Microsoft::WRL::ComPtr<IDirect3DVertexDeclaration9> formato_;
    Microsoft::WRL::ComPtr<IDirect3DVertexBuffer9> vertices_;
    Textura concreto_;
    Textura ferro_;
    Textura branco_;  // para o que não tem textura
    UINT triangulosChao_ = 0;
    UINT triangulosParedes_ = 0;
    UINT triangulosBoneco_ = 0;
    D3DPRESENT_PARAMETERS parametros_{};
    bool perdido_ = false;
    bool precisaRecriar_ = false;
};
