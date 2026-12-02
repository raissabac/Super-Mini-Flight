#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <GL/gl.h>

#include <cstddef>
#include <vector>

#include "Vec3.hpp"

struct ResultadoGeometriaNuvens {
    std::size_t quantidadePuffs;
    double folgaMinimaRelevo;
    double folgaMinimaVoo;
    double distanciaMinimaCentros;
};

class Nuvens {
public:
    Nuvens(double raioPlaneta, double alturaMaxima, double alturaVoo);

    bool iniciar();
    void desenhar(double tempo,
                  const Vec3& posicaoSol,
                  const Vec3& posicaoLua,
                  double intensidadeLuar) const;
    ResultadoGeometriaNuvens analisarGeometria() const;

private:
    struct Puff {
        Vec3 centro;
        Vec3 normalRadial;
        double raio;
        double alturaRelativa;
        double rotacao;
    };

    bool gerarNuvens();
    GLuint criarTexturaPuff() const;

    double raioPlaneta;
    double alturaMaxima;
    double alturaVoo;
    GLuint texturaPuff;
    std::vector<Vec3> centrosNuvens;
    std::vector<Puff> puffs;
};
