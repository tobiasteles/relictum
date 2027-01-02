#pragma once
#include <algorithm>

// Barra de combo. Primeira versão gerada pelo DeepSeek, revisada e corrigida.
constexpr float DURACAO_BARRA = 0.9f;
constexpr float TRAVA_CEDO = 0.4f;

enum class Golpe { Nenhum, Cedo, Bom, Excelente, Perdeu };

class Combo {
public:
    // Abre uma barra nova. Recusa durante a trava ou com uma barra em andamento.
    bool iniciar() {
        if (trava_ > 0.0f || ativa_) return false;
        tempo_ = 0.0f;
        ativa_ = true;
        return true;
    }

    // Avança o tempo. Devolve Perdeu quando a barra acaba sem aperto.
    Golpe passar(float dt) {
        trava_ = std::max(0.0f, trava_ - dt);
        if (!ativa_) return Golpe::Nenhum;
        tempo_ += dt;
        return t() >= 0.93f ? falhar(Golpe::Perdeu) : Golpe::Nenhum;
    }

    Golpe apertar() {
        if (!ativa_) return Golpe::Nenhum;
        const float agora = t();
        if (agora < 0.55f) {
            trava_ = TRAVA_CEDO;
            return falhar(Golpe::Cedo);
        }
        if (agora >= 0.93f) return falhar(Golpe::Perdeu);
        const bool excelente = agora >= 0.72f && agora < 0.87f;
        return acertar(excelente);
    }

    float t() const { return tempo_ / DURACAO_BARRA; }
    bool ativa() const { return ativa_; }
    bool travado() const { return trava_ > 0.0f; }
    int contador() const { return contador_; }
    int furia() const { return furia_; }
    float dano() const { return dano_; }  // multiplicador do último acerto

private:
    Golpe falhar(Golpe motivo) {
        ativa_ = false;
        contador_ = 0;  // a Fúria continua
        dano_ = 0.0f;
        return motivo;
    }

    Golpe acertar(bool excelente) {
        ativa_ = false;
        ++contador_;
        const float bonus = std::min(contador_ / 5 * 0.03f, 0.15f);
        dano_ = (excelente ? 1.3f : 1.0f) * (1.0f + bonus);
        furia_ = std::min(furia_ + (excelente ? 8 : 5), 100);
        return excelente ? Golpe::Excelente : Golpe::Bom;
    }

    float tempo_ = 0.0f;
    float trava_ = 0.0f;
    float dano_ = 0.0f;
    bool ativa_ = false;
    int contador_ = 0;
    int furia_ = 0;
};
