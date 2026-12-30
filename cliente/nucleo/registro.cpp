#include "registro.h"

#include <windows.h>

#include <cstdio>
#include <filesystem>
#include <fstream>

namespace {

std::filesystem::path caminhoDoRegistro() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    return std::filesystem::path(exe).parent_path() / L"relictum.log";
}

}  // namespace

void registrar(const std::string& texto) {
    // aberto uma vez só; cada execução começa um arquivo novo
    static std::ofstream arquivo(caminhoDoRegistro(), std::ios::trunc);

    SYSTEMTIME t{};
    GetLocalTime(&t);
    char hora[32];
    std::snprintf(hora, sizeof(hora), "%04d-%02d-%02d %02d:%02d:%02d ",
                  t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    arquivo << hora << texto << std::endl;  // endl grava na hora, mesmo se o jogo travar
}
