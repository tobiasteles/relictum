#include "../comum/regras/upgrade.h"

#include <cstdio>

static int falhas = 0;
#define CONFERIR(c) \
    do { if (!(c)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #c); ++falhas; } } while (0)

int main() {
    for (int n = 0; n < 3; ++n) CONFERIR(tentarUpgrade(n, 0.9999).nivel == n + 1);
    CONFERIR(tentarUpgrade(3, 0.0).nivel == 4);
    CONFERIR(tentarUpgrade(3, 0.90).falha == Falha::PerdeCusto);
    CONFERIR(tentarUpgrade(6, 0.65).nivel == 6);
    CONFERIR(tentarUpgrade(7, 0.60).nivel == 6);

    const Tentativa comSelo = tentarUpgrade(7, 0.60, true);
    CONFERIR(comSelo.nivel == 7 && comSelo.seloGasto);
    CONFERIR(!tentarUpgrade(7, 0.10, true).seloGasto);  // sucesso não gasta
    CONFERIR(!tentarUpgrade(3, 0.95, true).seloGasto);  // até +7 não gasta
    CONFERIR(tentarUpgrade(14, 0.15).nivel == 13);
    CONFERIR(!tentarUpgrade(15, 0.0).valida);
    CONFERIR(!tentarUpgrade(-1, 0.0).valida);

    std::printf(falhas ? "%d falha(s)\n" : "upgrade: tudo certo\n", falhas);
    return falhas ? 1 : 0;
}
