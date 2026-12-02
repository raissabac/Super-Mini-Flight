#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <GL/glu.h>

#include <array>
#include <vector>

#include "Aviao.hpp"
#include "Vec3.hpp"

struct ResultadoIluminacao {
    std::array<double, 3> difusaSol;
    std::array<double, 3> ambiente;
    std::array<double, 3> difusaLuar;
    double intensidadeLuar;
    std::array<double, 3> corDiscoSol;
};

// Função sem estado do OpenGL: pode ser testada somente com dados numéricos.
ResultadoIluminacao calcularIluminacao(double nivelSol,
                                       double nivelLua,
                                       double fracaoLua,
                                       double fatorDia,
                                       double crepusculo);

class Cenario {
public:
    Cenario(double raioPlaneta, const Vec3& posSol, double alturaMaxima);
    ~Cenario();

    Cenario(const Cenario&) = delete;
    Cenario& operator=(const Cenario&) = delete;

    bool iniciar();
    void avancarTempo(double dt);
    bool alternarCiclo();
    void ajustarVelocidadeCiclo(double fator);
    void atualizarCeu(const Aviao& aviao) const;
    void aplicarIluminacao(const Aviao& aviao) const;
    void desenharCeu(const Aviao& aviao) const;
    void desenharAstros() const;
    void desenharEstrelas() const;

    double getRaioCena() const { return raioCena; }
    double getRaioSol() const { return raioSol; }
    const Vec3& getPosicaoSol() const { return posicaoSol; }
    const Vec3& getPosicaoLua() const { return posicaoLua; }
    double getFracaoIluminadaLua() const { return fracaoLuaAtual; }
    double getFatorDia() const { return fatorDia; }
    double getIntensidadeLuar() const { return iluminacaoAtual.intensidadeLuar; }
    double getElevacaoSolGraus(const Aviao& aviao) const;
    bool getCicloLigado() const { return cicloLigado; }
    double getMultiplicadorCiclo() const { return multiplicadorCiclo; }
    double getVelocidadeCicloGrausPorSegundo() const;

private:
    void recalcularPosicoesAstronomicas();
    void gerarMalhaCeu();
    std::array<double, 3> corCeuNaDirecao(const Vec3& direcao,
                                          const Vec3& up,
                                          const Vec3& direcaoSol,
                                          double dip) const;
    void gerarEstrelas();
    Vec3 direcaoSolVista(const Aviao& aviao) const;
    Vec3 direcaoLuaVista(const Aviao& aviao) const;

    double raioPlaneta;
    double alturaMaxima;
    Vec3 sol0;
    Vec3 eixoCiclo;
    Vec3 posicaoSol;
    double raioSol;
    Vec3 posicaoLua;
    double raioLua;
    double distanciaLua;
    double raioCena;
    double anguloCiclo;
    double anguloFaseLua;
    double velocidadeFaseLua;
    double multiplicadorCiclo;
    bool cicloLigado;
    std::vector<GLfloat> verticesEstrelas;
    std::vector<GLfloat> verticesCeu;
    mutable std::vector<GLfloat> coresCeu;
    std::vector<GLuint> indicesCeu;
    mutable double fatorDia;
    mutable double nivelSolAtual;
    mutable double nivelLuaAtual;
    mutable double fracaoLuaAtual;
    mutable double crepusculoAtual;
    mutable ResultadoIluminacao iluminacaoAtual;
    GLUquadric* quadrica;
    GLuint texSol;
};
