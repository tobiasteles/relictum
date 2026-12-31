#pragma once
#include <algorithm>
#include <cmath>

// Regras puras: sem Windows nem Direct3D, o servidor vai usar o mesmo arquivo.
struct Personagem {
    float x = 0.0f;
    float z = 0.0f;
    float angulo = 0.0f;  // 0 olha para +z
};

constexpr float VELOCIDADE = 5.0f;     // metros por segundo
constexpr float GIRO = 12.0f;          // radianos por segundo
constexpr float LIMITE_ARENA = 9.6f;   // parede em 10 m menos o raio do boneco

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
