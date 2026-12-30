#pragma once
#include <windows.h>
#include <d3d9.h>
#include <wrl/client.h>

#include <string>

using Textura = Microsoft::WRL::ComPtr<IDirect3DTexture9>;

// Carrega um PNG da pasta assets/texturas, ao lado do executável.
// A textura fica em D3DPOOL_MANAGED, então sobrevive ao Reset.
bool carregarTextura(IDirect3DDevice9* dispositivo, const std::wstring& nome, Textura& saida);
