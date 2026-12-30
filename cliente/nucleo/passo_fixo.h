#pragma once
#include <algorithm>
#include <chrono>

// A simulação anda sempre em passos iguais, qualquer que seja o FPS.
class PassoFixo {
public:
    static constexpr float PASSO = 1.0f / 60.0f;

    // chamar uma vez por quadro, antes de consumir os passos
    void acumular() {
        const auto agora = Relogio::now();
        const float passado = std::chrono::duration<float>(agora - anterior_).count();
        anterior_ = agora;
        sobra_ += std::min(passado, 0.25f);  // depois de uma travada, não tenta compensar tudo
    }

    bool consumir() {
        if (sobra_ < PASSO) return false;
        sobra_ -= PASSO;
        return true;
    }

    // fração do próximo passo, para suavizar o desenho (0 a 1)
    float fracao() const { return sobra_ / PASSO; }

    void reiniciar() {
        anterior_ = Relogio::now();
        sobra_ = 0.0f;
    }

private:
    using Relogio = std::chrono::steady_clock;
    Relogio::time_point anterior_ = Relogio::now();
    float sobra_ = 0.0f;
};
