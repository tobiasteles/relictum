#pragma once
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

// Arquivo chave=valor, com # para comentários. Baseado no código do DeepSeek, revisado.
class Tabela {
public:
    static Tabela ler(std::string texto) {
        // o PowerShell e o Bloco de Notas podem gravar uma marca UTF-8 no começo
        if (texto.compare(0, 3, "\xEF\xBB\xBF") == 0) texto.erase(0, 3);
        Tabela t;
        std::istringstream linhas(texto);
        std::string linha;
        while (std::getline(linhas, linha)) {
            linha = linha.substr(0, linha.find('#'));
            const size_t igual = linha.find('=');
            if (igual == std::string::npos) continue;
            const std::string chave = aparar(linha.substr(0, igual));
            if (!chave.empty()) t.dados_[chave] = aparar(linha.substr(igual + 1));
        }
        return t;
    }

    // Número da chave, ou o padrão se faltar ou estiver errado.
    float numero(const std::string& chave, float padrao) const {
        const auto it = dados_.find(chave);
        if (it == dados_.end() || it->second.empty()) return padrao;
        char* fim = nullptr;
        const float v = std::strtof(it->second.c_str(), &fim);
        const bool inteiro = fim == it->second.c_str() + it->second.size();
        return inteiro && std::isfinite(v) ? v : padrao;
    }

private:
    static std::string aparar(const std::string& s) {
        const size_t a = s.find_first_not_of(" \t\r");
        if (a == std::string::npos) return "";
        return s.substr(a, s.find_last_not_of(" \t\r") - a + 1);
    }

    std::map<std::string, std::string> dados_;
};
