#include "../comum/regras/tabela.h"

#include <cstdio>

static int falhas = 0;
#define CONFERIR(c) \
    do { if (!(c)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #c); ++falhas; } } while (0)

int main() {
    const Tabela t = Tabela::ler(
        "\xEF\xBB\xBFvelocidade = 5.5 # comentario\r\n"
        "ruim = 12abc\nvazio =\nsem_igual\ninf = inf\nrep = 1\nrep = 2\n");
    CONFERIR(t.numero("velocidade", 0) == 5.5f);  // mesmo com a marca UTF-8
    CONFERIR(t.numero("ruim", -1) == -1);
    CONFERIR(t.numero("vazio", -1) == -1);
    CONFERIR(t.numero("inf", -1) == -1);
    CONFERIR(t.numero("nao_existe", 7) == 7);
    CONFERIR(t.numero("rep", 0) == 2);

    std::printf(falhas ? "%d falha(s)\n" : "tabela: tudo certo\n", falhas);
    return falhas ? 1 : 0;
}
