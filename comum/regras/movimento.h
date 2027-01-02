#pragma once
#include <algorithm>
#include <cmath>

#include "tabela.h"

// Regras puras: sem Windows nem Direct3D, o servidor vai usar o mesmo arquivo.
struct Personagem {
    float x = 0.0f;
    float z = 0.0f;
    float angulo = 0.0f;  // 0 olha para +z

    // impulso em andamento (salto ou recuo)
    float tempoImpulso = 0.0f;
    float impulsoX = 0.0f, impulsoZ = 0.0f;  // metros por segundo

    // contagens regressivas, em segundos
    float recargaSalto = 0.0f;
    float recargaRecuo = 0.0f;
    float invulneravel = 0.0f;
};

struct Impulso {
    float distancia;
    float duracao;
    float recarga;
};

// Valores de partida; tabelas/movimento.txt substitui sem recompilar.
struct Ajustes {
    float velocidade = 5.0f;
    float giro = 12.0f;
    Impulso salto{ 6.0f, 0.18f, 5.0f };
    Impulso recuo{ 4.0f, 0.20f, 9.0f };
    float invulneravel = 0.2f;
};
inline Ajustes g_ajustes;

inline Ajustes lerAjustes(const Tabela& t) {
    Ajustes a;
    const auto ler = [&t](const char* chave, float& v, float minimo) {
        v = std::max(minimo, t.numero(chave, v));
    };
    ler("velocidade", a.velocidade, 0.1f);
    ler("giro", a.giro, 0.1f);
    ler("salto_distancia", a.salto.distancia, 0.0f);
    ler("salto_duracao", a.salto.duracao, 0.01f);  // nunca zero: divide a distância
    ler("salto_recarga", a.salto.recarga, 0.0f);
    ler("recuo_distancia", a.recuo.distancia, 0.0f);
    ler("recuo_duracao", a.recuo.duracao, 0.01f);
    ler("recuo_recarga", a.recuo.recarga, 0.0f);
    ler("invulneravel", a.invulneravel, 0.0f);
    return a;
}



constexpr float LIMITE_ARENA = 9.6f;   // parede em 10 m menos o raio do boneco

struct Ponto {
    float x = 0.0f;
    float z = 0.0f;
};

// (dx, dz) é a direção desejada no mundo; (0, 0) é parado.
inline void mover(Personagem& p, float dx, float dz, float dt) {
    const float tamanho = std::sqrt(dx * dx + dz * dz);
    if (tamanho < 0.001f) return;
    dx /= tamanho;  // andar na diagonal não é mais rápido
    dz /= tamanho;

    p.x = std::clamp(p.x + dx * g_ajustes.velocidade * dt, -LIMITE_ARENA, LIMITE_ARENA);
    p.z = std::clamp(p.z + dz * g_ajustes.velocidade * dt, -LIMITE_ARENA, LIMITE_ARENA);

    // vira pelo lado mais curto
    const float pi = 3.14159265f;
    const float falta = std::remainder(std::atan2(dx, dz) - p.angulo, 2.0f * pi);
    p.angulo += std::clamp(falta, -g_ajustes.giro * dt, g_ajustes.giro * dt);
}

// Anda em linha reta até o destino. Devolve true quando chega.
inline bool irPara(Personagem& p, const Ponto& destino, float dt) {
    const float dx = destino.x - p.x;
    const float dz = destino.z - p.z;
    const float falta = std::sqrt(dx * dx + dz * dz);
    if (falta < 0.05f) return true;
    // no último passo encurta o tempo, para não passar do ponto
    mover(p, dx, dz, std::min(dt, falta / g_ajustes.velocidade));
    return falta <= g_ajustes.velocidade * dt;
}

inline void passarTempo(Personagem& p, float dt) {
    p.recargaSalto = std::max(0.0f, p.recargaSalto - dt);
    p.recargaRecuo = std::max(0.0f, p.recargaRecuo - dt);
    p.invulneravel = std::max(0.0f, p.invulneravel - dt);
}

inline void iniciarImpulso(Personagem& p, const Impulso& tipo, float dirX, float dirZ) {
    p.tempoImpulso = tipo.duracao;
    p.impulsoX = dirX * tipo.distancia / tipo.duracao;
    p.impulsoZ = dirZ * tipo.distancia / tipo.duracao;
}

// Salto para onde o jogador aponta; sem direção, para onde o boneco olha.
inline bool saltar(Personagem& p, float dx, float dz) {
    if (p.recargaSalto > 0.0f || p.tempoImpulso > 0.0f) return false;
    const float tamanho = std::sqrt(dx * dx + dz * dz);
    if (tamanho > 0.001f) p.angulo = std::atan2(dx, dz);
    iniciarImpulso(p, g_ajustes.salto, std::sin(p.angulo), std::cos(p.angulo));
    p.recargaSalto = g_ajustes.salto.recarga;
    p.invulneravel = g_ajustes.invulneravel;
    return true;
}

// Recuo para trás, sem virar o boneco.
inline bool recuar(Personagem& p) {
    if (p.recargaRecuo > 0.0f || p.tempoImpulso > 0.0f) return false;
    iniciarImpulso(p, g_ajustes.recuo, -std::sin(p.angulo), -std::cos(p.angulo));
    p.recargaRecuo = g_ajustes.recuo.recarga;
    return true;
}

// Move durante o impulso. Devolve false quando não há impulso.
inline bool andarImpulso(Personagem& p, float dt) {
    if (p.tempoImpulso <= 0.0f) return false;
    const float passo = std::min(dt, p.tempoImpulso);
    p.x = std::clamp(p.x + p.impulsoX * passo, -LIMITE_ARENA, LIMITE_ARENA);
    p.z = std::clamp(p.z + p.impulsoZ * passo, -LIMITE_ARENA, LIMITE_ARENA);
    p.tempoImpulso -= passo;
    if (p.tempoImpulso < 0.0001f) p.tempoImpulso = 0.0f;  // sobra de arredondamento
    return true;
}
