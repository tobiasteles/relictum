#include "textura.h"
#include "../nucleo/registro.h"

#include <wincodec.h>

#include <filesystem>

using Microsoft::WRL::ComPtr;

namespace {

std::filesystem::path pastaDeTexturas() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    return std::filesystem::path(exe).parent_path() / L"assets" / L"texturas";
}

bool lerImagem(IDirect3DDevice9* dispositivo, const std::filesystem::path& caminho,
               Textura& saida) {
    ComPtr<IWICImagingFactory> fabrica;
    ComPtr<IWICBitmapDecoder> leitor;
    ComPtr<IWICBitmapFrameDecode> quadro;
    ComPtr<IWICFormatConverter> conversor;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(fabrica.GetAddressOf()))) ||
        FAILED(fabrica->CreateDecoderFromFilename(caminho.c_str(), nullptr, GENERIC_READ,
                                                  WICDecodeMetadataCacheOnDemand,
                                                  leitor.GetAddressOf())) ||
        FAILED(leitor->GetFrame(0, quadro.GetAddressOf())) ||
        FAILED(fabrica->CreateFormatConverter(conversor.GetAddressOf())) ||
        FAILED(conversor->Initialize(quadro.Get(), GUID_WICPixelFormat32bppBGRA,
                                     WICBitmapDitherTypeNone, nullptr, 0.0,
                                     WICBitmapPaletteTypeCustom)))
        return false;

    UINT largura = 0, altura = 0;
    if (FAILED(conversor->GetSize(&largura, &altura))) return false;

    // AUTOGENMIPMAP: a placa cria as versões menores, que evitam cintilação ao longe
    if (FAILED(dispositivo->CreateTexture(largura, altura, 0, D3DUSAGE_AUTOGENMIPMAP,
                                          D3DFMT_A8R8G8B8, D3DPOOL_MANAGED,
                                          saida.ReleaseAndGetAddressOf(), nullptr)))
        return false;

    D3DLOCKED_RECT area{};
    if (FAILED(saida->LockRect(0, &area, nullptr, 0))) return false;
    const HRESULT hr = conversor->CopyPixels(nullptr, area.Pitch, area.Pitch * altura,
                                             static_cast<BYTE*>(area.pBits));
    saida->UnlockRect(0);
    return SUCCEEDED(hr);
}

}  // namespace

bool carregarTextura(IDirect3DDevice9* dispositivo, const std::wstring& nome, Textura& saida) {
    const bool ok = lerImagem(dispositivo, pastaDeTexturas() / nome, saida);
    const std::string texto(nome.begin(), nome.end());  // nomes de arquivo só em ASCII
    registrar((ok ? "Textura carregada: " : "Falha ao carregar textura: ") + texto);
    return ok;
}
