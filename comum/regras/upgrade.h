#pragma once

// Upgrade +1 a +15. Baseado no código do DeepSeek, revisado.
constexpr int NIVEL_MAX = 15;
constexpr int CHANCES[NIVEL_MAX] = { 100, 100, 100, 90, 85, 75, 65,
                                     55,  50,  45,  38, 32, 25, 20, 15 };

enum class Falha { Nenhuma, PerdeCusto, CaiNivel, SeloSegurou };

struct Tentativa {
    bool valida = false;
    bool sucesso = false;
    bool seloGasto = false;
    int nivel = 0;  // nível depois da tentativa
    Falha falha = Falha::Nenhuma;
};

// sorteio vem de fora, em [0, 1): quem sorteia é o servidor.
inline Tentativa tentarUpgrade(int atual, double sorteio, bool usarSelo = false) {
    Tentativa r;
    r.nivel = atual;
    if (atual < 0 || atual >= NIVEL_MAX) return r;
    r.valida = true;

    const int alvo = atual + 1;
    if (sorteio >= 0.0 && sorteio < CHANCES[atual] / 100.0) {
        r.sucesso = true;
        r.nivel = alvo;
    } else if (alvo >= 8) {
        r.seloGasto = usarSelo;
        r.nivel = usarSelo ? atual : atual - 1;
        r.falha = usarSelo ? Falha::SeloSegurou : Falha::CaiNivel;
    } else if (alvo >= 4) {
        r.falha = Falha::PerdeCusto;
    }
    return r;
}
