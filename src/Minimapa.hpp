#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <GL/gl.h>

#include <utility>
#include <vector>

#include "Aviao.hpp"
#include "Vec3.hpp"

struct CoordenadaMapa {
    double u;
    double v;
};

class Minimapa {
public:
    void desenhar(int larguraFramebuffer,
                  int alturaFramebuffer,
                  const Aviao& aviao,
                  const Vec3& posicaoSol,
                  const Vec3& posicaoLua,
                  GLuint texturaPlaneta) const;

    static CoordenadaMapa converterDirecao(const Vec3& direcao);
    static double calcularRumo(const Vec3& direcaoRadial,
                               const Vec3& frente);
    static std::vector<std::vector<Vec3>> gerarTerminator(double longitudeSol,
                                                           double latitudeSol);

private:
    static void desenharGrade(double x, double y, double largura, double altura);
    static void desenharMarcador(double x, double y, double largura,
                                 double u, double v,
                                 const Vec3& cor, double raio);
};
