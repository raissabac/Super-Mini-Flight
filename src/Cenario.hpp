#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <GL/glu.h>
#include <vector>

#include "Aviao.hpp"
#include "Vec3.hpp"

struct Nuvem {
    double latitudeGraus;
    double longitudeGraus;
    double escala;
};

class Cenario {
public:
    Cenario(double raioPlaneta, const Vec3& posSol, double alturaMaxima);
    ~Cenario();

    Cenario(const Cenario&) = delete;
    Cenario& operator=(const Cenario&) = delete;

    bool iniciar();
    void atualizarCeu(const Aviao& aviao) const;
    void aplicarLuzSol() const;
    void desenharNuvens(double tempo) const;
    void desenharAstros() const;
    void desenharEstrelas() const;

    double getRaioCena() const { return raioCena; }
    double getRaioSol() const { return raioSol; }

private:
    void desenharNuvem(const Nuvem& nuvem) const;
    void gerarEstrelas();

    double raioPlaneta;
    double alturaMaxima;
    Vec3 posicaoSol;
    double raioSol;
    Vec3 posicaoLua;
    double raioLua;
    double raioCena;
    std::vector<Nuvem> nuvens;
    std::vector<GLfloat> verticesEstrelas;
    mutable double fatorDia;
    GLUquadric* quadrica;
    GLuint texSol;
};
