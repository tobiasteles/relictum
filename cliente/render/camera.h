#pragma once
#include <algorithm>
#include <cmath>

// Matriz no padrão do Direct3D: vetor em linha, sistema de mão esquerda.
struct Matriz {
    float m[4][4];
};

inline Matriz multiplicar(const Matriz& a, const Matriz& b) {
    Matriz r{};
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            for (int k = 0; k < 4; ++k) r.m[i][j] += a.m[i][k] * b.m[k][j];
    return r;
}

// Giro em volta do eixo vertical.
inline Matriz rotacaoY(float angulo) {
    const float s = std::sin(angulo), c = std::cos(angulo);
    return { { { c, 0, -s, 0 }, { 0, 1, 0, 0 }, { s, 0, c, 0 }, { 0, 0, 0, 1 } } };
}

// Câmera orbital em volta do centro da arena.
class Camera {
public:
    void girar(float dx, float dy) {
        giro_ += dx * 0.005f;
        inclinacao_ = std::clamp(inclinacao_ + dy * 0.005f, 0.2f, 1.35f);
    }

    void aproximar(float passos) { distancia_ = std::clamp(distancia_ - passos, 5.0f, 14.0f); }

    // direções no chão, do ponto de vista da câmera
    void frente(float& x, float& z) const { x = -std::sin(giro_); z = std::cos(giro_); }
    void direita(float& x, float& z) const { x = std::cos(giro_); z = std::sin(giro_); }

    // Ponto do chão sob o mouse; (ndcX, ndcY) vão de -1 a 1. False se apontar para o céu.
    bool pontoNoChao(float ndcX, float ndcY, float proporcao, float alvoX, float alvoZ,
                     float& x, float& z) const {
        const Base b = base(alvoX, alvoZ);
        const float metade = std::tan(0.5f);  // mesma abertura da projeção
        float raio[3];
        for (int i = 0; i < 3; ++i)
            raio[i] = b.z[i] + b.x[i] * ndcX * metade * proporcao + b.y[i] * ndcY * metade;
        if (raio[1] > -0.001f) return false;
        const float t = -b.olho[1] / raio[1];
        x = b.olho[0] + raio[0] * t;
        z = b.olho[2] + raio[2] * t;
        return true;
    }

    Matriz visaoProjecao(float proporcao, float alvoX, float alvoZ) const {
        const Base eixos = base(alvoX, alvoZ);
        const float* olho = eixos.olho;
        const float* x = eixos.x;
        const float* y = eixos.y;
        const float* z = eixos.z;

        const Matriz visao{ { { x[0], y[0], z[0], 0.0f },
                              { x[1], y[1], z[1], 0.0f },
                              { x[2], y[2], z[2], 0.0f },
                              { -escalar(x, olho), -escalar(y, olho), -escalar(z, olho), 1.0f } } };

        const float perto = 0.1f, longe = 100.0f;
        const float escalaY = 1.0f / std::tan(0.5f);  // campo de visão de 1 radiano
        const Matriz projecao{ { { escalaY / proporcao, 0.0f, 0.0f, 0.0f },
                                 { 0.0f, escalaY, 0.0f, 0.0f },
                                 { 0.0f, 0.0f, longe / (longe - perto), 1.0f },
                                 { 0.0f, 0.0f, -perto * longe / (longe - perto), 0.0f } } };
        return multiplicar(visao, projecao);
    }

private:
    struct Base {
        float olho[3], x[3], y[3], z[3];
    };

    // Se a câmera fosse parar atrás de uma parede, inclina mais para olhar por cima.
    float inclinacaoLivre(float alvoX, float alvoZ) const {
        const float dirX = std::sin(giro_), dirZ = -std::cos(giro_);
        float ateParede = 1000.0f;  // distância no chão até a parede, atrás do alvo
        if (std::fabs(dirX) > 0.001f)
            ateParede = std::min(ateParede, ((dirX > 0 ? 10.0f : -10.0f) - alvoX) / dirX);
        if (std::fabs(dirZ) > 0.001f)
            ateParede = std::min(ateParede, ((dirZ > 0 ? 10.0f : -10.0f) - alvoZ) / dirZ);
        if (distancia_ * std::cos(inclinacao_) <= ateParede) return inclinacao_;
        // parede de 2,2 m e alvo a 1 m: precisa subir 1,4 m até chegar nela
        return std::max(inclinacao_, std::atan2(1.4f, std::max(ateParede, 0.0f)));
    }

    Base base(float alvoX, float alvoZ) const {
        const float inclinacao = inclinacaoLivre(alvoX, alvoZ);
        const float alvoY = 1.0f;
        const float afastamento[3] = { distancia_ * std::cos(inclinacao) * std::sin(giro_),
                                       distancia_ * std::sin(inclinacao),
                                       -distancia_ * std::cos(inclinacao) * std::cos(giro_) };
        const float olho[3] = { alvoX + afastamento[0], alvoY + afastamento[1],
                                alvoZ + afastamento[2] };

        // eixos da câmera: z para frente, x para a direita, y para cima
        float z[3] = { -afastamento[0], -afastamento[1], -afastamento[2] };
        normalizar(z);
        float x[3] = { z[2], 0.0f, -z[0] };
        normalizar(x);
        const float y[3] = { z[1] * x[2] - z[2] * x[1],
                             z[2] * x[0] - z[0] * x[2],
                             z[0] * x[1] - z[1] * x[0] };
        return { { olho[0], olho[1], olho[2] }, { x[0], x[1], x[2] },
                 { y[0], y[1], y[2] }, { z[0], z[1], z[2] } };
    }

    static float escalar(const float* a, const float* b) {
        return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    }
    static void normalizar(float* v) {
        const float tamanho = std::sqrt(escalar(v, v));
        for (int i = 0; i < 3; ++i) v[i] /= tamanho;
    }

    float giro_ = 0.6f;
    float inclinacao_ = 0.7f;
    float distancia_ = 10.0f;
};
