#include "../comum/regras/combo.h"

#include <cmath>
#include <cstdio>

static int falhas = 0;
#define CONFERIR(c) \
    do { if (!(c)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #c); ++falhas; } } while (0)

static Golpe apertarEm(Combo& combo, float t) {
    combo.iniciar();
    combo.passar(t * DURACAO_BARRA);
    return combo.apertar();
}

int main() {
    Combo c;
    CONFERIR(apertarEm(c, 0.60f) == Golpe::Bom);
    CONFERIR(apertarEm(c, 0.80f) == Golpe::Excelente);
    CONFERIR(apertarEm(c, 0.90f) == Golpe::Bom);
    CONFERIR(c.contador() == 3 && c.furia() == 18);

    CONFERIR(apertarEm(c, 0.20f) == Golpe::Cedo);
    CONFERIR(c.contador() == 0 && c.travado());
    CONFERIR(!c.iniciar());  // não fura a trava
    c.passar(0.41f);
    CONFERIR(c.iniciar());
    CONFERIR(c.passar(DURACAO_BARRA) == Golpe::Perdeu);

    for (int i = 0; i < 40; ++i) apertarEm(c, 0.80f);
    CONFERIR(c.furia() == 100);
    CONFERIR(std::fabs(c.dano() - 1.3f * 1.15f) < 0.001f);

    std::printf(falhas ? "%d falha(s)\n" : "combo: tudo certo\n", falhas);
    return falhas ? 1 : 0;
}
