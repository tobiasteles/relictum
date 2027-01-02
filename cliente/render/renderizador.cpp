#include "renderizador.h"
#include "../nucleo/registro.h"

#include <d3dcompiler.h>
#include <cstring>
#include <vector>

namespace {

struct Vertice {
    float x, y, z;
    float nx, ny, nz;
    D3DCOLOR cor;
    float u, v;
};

using Cena = std::vector<Vertice>;

// Face plana: os quatro cantos em volta, todos com a mesma normal.
void adicionarFace(Cena& cena, const float (&p)[4][3], float nx, float ny, float nz,
                   D3DCOLOR cor) {
    for (int i : { 0, 1, 2, 0, 2, 3 }) {
        // a textura repete a cada 2 m, projetada conforme o lado da face
        const float u = (nx != 0 ? p[i][2] : p[i][0]) * 0.5f;
        const float v = (ny != 0 ? p[i][2] : -p[i][1]) * 0.5f;
        cena.push_back({ p[i][0], p[i][1], p[i][2], nx, ny, nz, cor, u, v });
    }
}

// Bloco apoiado no chão (sem a face de baixo, que nunca aparece).
void adicionarBloco(Cena& cena, float x0, float z0, float x1, float z1, float h,
                    D3DCOLOR cor, float y0 = 0.0f) {
    const float topo[4][3]   = { { x0, h, z0 }, { x0, h, z1 }, { x1, h, z1 }, { x1, h, z0 } };
    const float frente[4][3] = { { x0, y0, z0 }, { x0, h, z0 }, { x1, h, z0 }, { x1, y0, z0 } };
    const float fundo[4][3]  = { { x1, y0, z1 }, { x1, h, z1 }, { x0, h, z1 }, { x0, y0, z1 } };
    const float esq[4][3]    = { { x0, y0, z1 }, { x0, h, z1 }, { x0, h, z0 }, { x0, y0, z0 } };
    const float dir[4][3]    = { { x1, y0, z0 }, { x1, h, z0 }, { x1, h, z1 }, { x1, y0, z1 } };
    adicionarFace(cena, topo, 0, 1, 0, cor);
    adicionarFace(cena, frente, 0, 0, -1, cor);
    adicionarFace(cena, fundo, 0, 0, 1, cor);
    adicionarFace(cena, esq, -1, 0, 0, cor);
    adicionarFace(cena, dir, 1, 0, 0, cor);
}

const char* const CODIGO_SHADER = R"(
struct Entrada {
    float4 posicao : POSITION;
    float3 normal  : NORMAL;
    float4 cor     : COLOR0;
    float2 uv      : TEXCOORD0;
};
struct Saida {
    float4 posicao : POSITION;
    float4 cor     : COLOR0;
    float2 uv      : TEXCOORD0;
};
row_major float4x4 visaoProjecao : register(c0);
row_major float4x4 mundo          : register(c4);
Saida vertice(Entrada entrada) {
    // direção de onde vem a luz, cor do sol poeirento e luz ambiente
    const float3 direcao = normalize(float3(0.4, 0.8, -0.5));
    const float3 sol = float3(0.95, 0.85, 0.70);
    const float3 ambiente = float3(0.55, 0.55, 0.62);

    Saida saida;
    saida.posicao = mul(mul(entrada.posicao, mundo), visaoProjecao);
    const float incidencia = saturate(dot(mul(entrada.normal, (float3x3)mundo), direcao));
    saida.cor = float4(entrada.cor.rgb * (ambiente + sol * incidencia), 1.0);
    saida.uv = entrada.uv;
    return saida;
}
sampler2D imagem : register(s0);
float4 pixel(float4 cor : COLOR0, float2 uv : TEXCOORD0) : COLOR0 {
    return tex2D(imagem, uv) * cor;
}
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

    D3DADAPTER_IDENTIFIER9 placa{};
    if (SUCCEEDED(d3d_->GetAdapterIdentifier(D3DADAPTER_DEFAULT, 0, &placa)))
        registrar(std::string("Placa de vídeo: ") + placa.Description);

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
                                         dispositivo_.ReleaseAndGetAddressOf()))) {
            registrar(modo == D3DCREATE_HARDWARE_VERTEXPROCESSING
                          ? "Vértices processados na GPU"
                          : "Vértices processados na CPU");
            return criarCena();
        }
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
        { 0, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
        { 0, 24, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
        { 0, 28, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        D3DDECL_END()
    };
    if (FAILED(dispositivo_->CreateVertexDeclaration(elementos, formato_.GetAddressOf())))
        return false;

    Cena cena;

    // chão da Fossa: 20 x 20 ladrilhos de 1 m, em dois tons de ferro oxidado
    for (int linha = 0; linha < 20; ++linha) {
        for (int coluna = 0; coluna < 20; ++coluna) {
            const float x0 = coluna - 10.0f, z0 = linha - 10.0f;
            const float x1 = x0 + 1.0f, z1 = z0 + 1.0f;
            const D3DCOLOR cor = (linha + coluna) % 2 == 0 ? D3DCOLOR_XRGB(0x80, 0x6C, 0x5E)
                                                           : D3DCOLOR_XRGB(0x6C, 0x5B, 0x50);
            const float ladrilho[4][3] = { { x0, 0, z0 }, { x0, 0, z1 }, { x1, 0, z1 }, { x1, 0, z0 } };
            adicionarFace(cena, ladrilho, 0, 1, 0, cor);
        }
    }

    triangulosChao_ = static_cast<UINT>(cena.size() / 3);

    // paredes em ruínas: blocos de 2 m com alturas diferentes nos quatro lados
    const float alturas[10] = { 1.8f, 2.2f, 1.4f, 2.0f, 1.0f, 1.6f, 2.2f, 1.2f, 1.9f, 1.5f };
    const D3DCOLOR ferro = D3DCOLOR_XRGB(0x9A, 0x8A, 0x7E);
    const D3DCOLOR ferrugem = D3DCOLOR_XRGB(0xC0, 0x80, 0x60);
    for (int i = 0; i < 10; ++i) {
        const float ini = -10.0f + 2.0f * i + 0.05f;  // fresta entre os blocos
        const float fim = ini + 1.9f;
        const D3DCOLOR cor = i % 3 == 0 ? ferrugem : ferro;
        adicionarBloco(cena, ini, 10.0f, fim, 10.6f, alturas[i], cor);
        adicionarBloco(cena, ini, -10.6f, fim, -10.0f, alturas[(i + 3) % 10], cor);
        adicionarBloco(cena, -10.6f, ini, -10.0f, fim, alturas[(i + 5) % 10], cor);
        adicionarBloco(cena, 10.0f, ini, 10.6f, fim, alturas[(i + 7) % 10], cor);
    }

    triangulosParedes_ = static_cast<UINT>(cena.size() / 3) - triangulosChao_;

    // boneco provisório, montado na origem e olhando para +z
    const size_t inicioBoneco = cena.size();
    const D3DCOLOR couro = D3DCOLOR_XRGB(0x6B, 0x58, 0x4A);
    const D3DCOLOR capa = D3DCOLOR_XRGB(0xC1, 0x57, 0x2B);
    const D3DCOLOR carga = D3DCOLOR_XRGB(0x3E, 0xD6, 0xB5);
    const D3DCOLOR osso = D3DCOLOR_XRGB(0xED, 0xE6, 0xD6);
    adicionarBloco(cena, -0.28f, -0.12f, -0.06f, 0.12f, 0.7f, couro);        // perna
    adicionarBloco(cena, 0.06f, -0.12f, 0.28f, 0.12f, 0.7f, couro);          // perna
    adicionarBloco(cena, -0.36f, -0.2f, 0.36f, 0.2f, 1.45f, capa, 0.7f);     // tronco
    adicionarBloco(cena, -0.2f, -0.2f, 0.2f, 0.2f, 1.88f, couro, 1.48f);     // cabeça
    adicionarBloco(cena, -0.16f, 0.2f, 0.16f, 0.24f, 1.74f, carga, 1.66f);   // visor (frente)
    adicionarBloco(cena, 0.44f, 0.0f, 0.52f, 1.1f, 1.0f, osso, 0.88f);       // lâmina
    triangulosBoneco_ = static_cast<UINT>((cena.size() - inicioBoneco) / 3);

    // marcador do clique: losango rente ao chão
    const float losango[4][3] = { { 0, 0.02f, 0.35f }, { 0.35f, 0.02f, 0 },
                                  { 0, 0.02f, -0.35f }, { -0.35f, 0.02f, 0 } };
    adicionarFace(cena, losango, 0, 1, 0, carga);

    const UINT bytes = static_cast<UINT>(cena.size() * sizeof(Vertice));
    if (FAILED(dispositivo_->CreateVertexBuffer(bytes, D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED,
                                                vertices_.GetAddressOf(), nullptr)))
        return false;
    void* destino = nullptr;
    if (FAILED(vertices_->Lock(0, 0, &destino, 0))) return false;
    std::memcpy(destino, cena.data(), bytes);
    vertices_->Unlock();

    // textura branca de 1 pixel: mantém a cor do triângulo como está
    if (FAILED(dispositivo_->CreateTexture(1, 1, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED,
                                           branco_.GetAddressOf(), nullptr)))
        return false;
    D3DLOCKED_RECT pixel{};
    if (FAILED(branco_->LockRect(0, &pixel, nullptr, 0))) return false;
    *static_cast<D3DCOLOR*>(pixel.pBits) = D3DCOLOR_XRGB(255, 255, 255);
    branco_->UnlockRect(0);

    return carregarTextura(dispositivo_.Get(), L"concreto.png", concreto_) &&
           carregarTextura(dispositivo_.Get(), L"ferro.png", ferro_);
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
    registrar("Dispositivo recriado em " + std::to_string(parametros_.BackBufferWidth) + "x" +
              std::to_string(parametros_.BackBufferHeight));
    return true;
}

void Renderizador::desenhar(const Camera& camera, float x, float z, float angulo,
                           const Ponto* marcador, const Ponto* rastro) {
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
            static_cast<float>(parametros_.BackBufferHeight), x, z);
        dispositivo_->SetVertexShaderConstantF(0, &matriz.m[0][0], 4);
        Matriz mundo = rotacaoY(0.0f);  // o cenário não se move
        dispositivo_->SetVertexShaderConstantF(4, &mundo.m[0][0], 4);

        dispositivo_->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        dispositivo_->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        dispositivo_->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);

        dispositivo_->SetTexture(0, concreto_.Get());
        dispositivo_->DrawPrimitive(D3DPT_TRIANGLELIST, 0, triangulosChao_);
        dispositivo_->SetTexture(0, ferro_.Get());
        dispositivo_->DrawPrimitive(D3DPT_TRIANGLELIST, triangulosChao_ * 3, triangulosParedes_);
        if (marcador) {
            mundo = rotacaoY(0.0f);
            mundo.m[3][0] = marcador->x;
            mundo.m[3][2] = marcador->z;
            dispositivo_->SetVertexShaderConstantF(4, &mundo.m[0][0], 4);
            dispositivo_->SetTexture(0, branco_.Get());
            dispositivo_->DrawPrimitive(
                D3DPT_TRIANGLELIST,
                (triangulosChao_ + triangulosParedes_ + triangulosBoneco_) * 3, 2);
        }

        // faíscas: losangos cada vez menores atrás do boneco
        if (rastro) {
            dispositivo_->SetTexture(0, branco_.Get());
            for (int i = 1; i <= 4; ++i) {
                const float escala = 1.0f - 0.2f * i;
                mundo = rotacaoY(0.0f);
                mundo.m[0][0] = mundo.m[2][2] = escala;
                mundo.m[3][0] = x - rastro->x * 0.55f * i;
                mundo.m[3][1] = 0.5f;
                mundo.m[3][2] = z - rastro->z * 0.55f * i;
                dispositivo_->SetVertexShaderConstantF(4, &mundo.m[0][0], 4);
                dispositivo_->DrawPrimitive(
                    D3DPT_TRIANGLELIST,
                    (triangulosChao_ + triangulosParedes_ + triangulosBoneco_) * 3, 2);
            }
        }

        // o boneco gira e depois vai para a posição dele
        mundo = rotacaoY(angulo);
        mundo.m[3][0] = x;
        mundo.m[3][2] = z;
        dispositivo_->SetVertexShaderConstantF(4, &mundo.m[0][0], 4);
        dispositivo_->SetTexture(0, branco_.Get());
        dispositivo_->DrawPrimitive(D3DPT_TRIANGLELIST,
                                    (triangulosChao_ + triangulosParedes_) * 3,
                                    triangulosBoneco_);
        dispositivo_->EndScene();
    }
    if (dispositivo_->Present(nullptr, nullptr, nullptr, nullptr) == D3DERR_DEVICELOST) {
        perdido_ = true;
        registrar("Dispositivo perdido");
    }
}
