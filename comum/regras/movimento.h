#pragma once
#include <algorithm>
#include <cmath>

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

constexpr Impulso SALTO_DE_FAISCA{ 6.0f, 0.18f, 5.0f };
constexpr Impulso PASSO_APAGADO{ 4.0f, 0.20f, 9.0f };
constexpr float TEMPO_INVULNERAVEL = 0.2f;

constexpr float VELOCIDADE = 5.0f;     // metros por segundo
constexpr float GIRO = 12.0f;          // radianos por segundo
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

    p.x = std::clamp(p.x + dx * VELOCIDADE * dt, -LIMITE_ARENA, LIMITE_ARENA);
    p.z = std::clamp(p.z + dz * VELOCIDADE * dt, -LIMITE_ARENA, LIMITE_ARENA);

    // vira pelo lado mais curto
    const float pi = 3.14159265f;
    const float falta = std::remainder(std::atan2(dx, dz) - p.angulo, 2.0f * pi);
    p.angulo += std::clamp(falta, -GIRO * dt, GIRO * dt);
}

// Anda em linha reta até o destino. Devolve true quando chega.
inline bool irPara(Personagem& p, const Ponto& destino, float dt) {
    const float dx = destino.x - p.x;
    const float dz = destino.z - p.z;
    const float falta = std::sqrt(dx * dx + dz * dz);
    if (falta < 0.05f) return true;
    // no último passo encurta o tempo, para não passar do ponto
    mover(p, dx, dz, std::min(dt, falta / VELOCIDADE));
    return falta <= VELOCIDADE * dt;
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
    iniciarImpulso(p, SALTO_DE_FAISCA, std::sin(p.angulo), std::cos(p.angulo));
    p.recargaSalto = SALTO_DE_FAISCA.recarga;
    p.invulneravel = TEMPO_INVULNERAVEL;
    return true;
}

// Recuo para trás, sem virar o boneco.
inline bool recuar(Personagem& p) {
    if (p.recargaRecuo > 0.0f || p.tempoImpulso > 0.0f) return false;
    iniciarImpulso(p, PASSO_APAGADO, -std::sin(p.angulo), -std::cos(p.angulo));
    p.recargaRecuo = PASSO_APAGADO.recarga;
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
