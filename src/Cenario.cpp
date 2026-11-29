#include "Cenario.hpp"
#include "Textura.hpp"

#include <GL/gl.h>
#include <algorithm>
#include <cmath>
#include <iostream>

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

namespace {
constexpr double PROPORCAO_MARGEM_NUVENS = 0.01;
}

Cenario::Cenario(double raioPlaneta, const Vec3& posSol, double alturaMaxima)
    : raioPlaneta(raioPlaneta),
      alturaMaxima(alturaMaxima),
      posicaoSol(posSol),
      raioSol(0.20 * raioPlaneta),
      posicaoLua(-posSol),
      raioLua(0.15 * raioPlaneta),
      raioCena(posSol.comprimento() / 2.0 + raioPlaneta),
      nuvens({
          { 70.0, -30.0, 0.035 },
          { 55.0,  40.0, 0.045 },
          { 20.0,  90.0, 0.040 },
          {-15.0, 150.0, 0.035 },
          {-45.0, -70.0, 0.050 }
      }),
      quadrica(nullptr),
      texSol(0) {}

Cenario::~Cenario() {
    if (quadrica) {
        gluDeleteQuadric(quadrica);
    }
}

bool Cenario::iniciar() {
    quadrica = gluNewQuadric();
    if (!quadrica) return false;

    gluQuadricNormals(quadrica, GLU_SMOOTH);
    gluQuadricOrientation(quadrica, GLU_OUTSIDE);
    gluQuadricTexture(quadrica, GL_TRUE);

    ImagemPPM imagem;
    if (carregarPPM("assets/sol_cor.ppm", imagem)) {
        texSol = criarTexturaOpenGL(imagem, GL_REPEAT, GL_CLAMP_TO_EDGE);
        if (texSol == 0) {
            std::cerr << "Aviso: nao foi possivel criar a textura do Sol; usando cor amarela.\n";
        }
    } else {
        std::cerr << "Aviso: Sol sem textura; usando cor amarela.\n";
    }
    return true;
}

void Cenario::atualizarCeu(const Aviao& aviao) const {
    const Vec3 vetorSol = posicaoSol - aviao.getPosicao();
    if (vetorSol.comprimento() <= 0.000001) {
        glClearColor(0.01f, 0.01f, 0.04f, 1.0f);
        return;
    }

    const Vec3 direcaoSol = vetorSol.normalizado();

    // Nivel do Sol: positivo dia, negativo noite
    const double nivelSol = aviao.getUp().produtoEscalar(direcaoSol);
    const double fatorDia = std::clamp((nivelSol + 0.15) / 0.30, 0.0, 1.0);

    const double noiteR = 0.005, noiteG = 0.008, noiteB = 0.035;
    const double diaR   = 0.12,  diaG   = 0.38,  diaB   = 0.75;

    const double vermelho = noiteR * (1.0 - fatorDia) + diaR * fatorDia;
    const double verde    = noiteG * (1.0 - fatorDia) + diaG * fatorDia;
    const double azul     = noiteB * (1.0 - fatorDia) + diaB * fatorDia;

    glClearColor(static_cast<GLfloat>(vermelho),
                 static_cast<GLfloat>(verde),
                 static_cast<GLfloat>(azul),
                 1.0f);
}

void Cenario::aplicarLuzSol() const {
    const GLfloat posLuz[4] = {
        static_cast<GLfloat>(posicaoSol.x),
        static_cast<GLfloat>(posicaoSol.y),
        static_cast<GLfloat>(posicaoSol.z),
        1.0f
    };
    glLightfv(GL_LIGHT0, GL_POSITION, posLuz);
}

void Cenario::desenharNuvem(const Nuvem& nuvem) const {
    constexpr double PI = 3.14159265358979323846;

    const double latitude  = nuvem.latitudeGraus * PI / 180.0;
    const double longitude = nuvem.longitudeGraus * PI / 180.0;

    const Vec3 normal(
        std::cos(latitude) * std::cos(longitude),
        std::sin(latitude),
        std::cos(latitude) * std::sin(longitude)
    );
    const Vec3 tangente(-std::sin(longitude), 0.0, std::cos(longitude));

    const double raioBase = nuvem.escala * raioPlaneta;
    const double margemNuvens = PROPORCAO_MARGEM_NUVENS * raioPlaneta;
    const double altitudeNuvem = alturaMaxima + raioBase + margemNuvens;
    const Vec3 centro = normal * (raioPlaneta + altitudeNuvem);

    const Vec3 esquerda = centro - tangente * raioBase;
    const Vec3 direita  = centro + tangente * raioBase;

    glPushMatrix();
        glColor3f(0.95f, 0.95f, 1.0f);

        glPushMatrix();
            glTranslated(centro.x, centro.y, centro.z);
            gluSphere(quadrica, raioBase, 16, 12);
        glPopMatrix();

        glPushMatrix();
            glTranslated(esquerda.x, esquerda.y, esquerda.z);
            gluSphere(quadrica, raioBase * 0.75, 16, 12);
        glPopMatrix();

        glPushMatrix();
            glTranslated(direita.x, direita.y, direita.z);
            gluSphere(quadrica, raioBase * 0.85, 16, 12);
        glPopMatrix();
    glPopMatrix();
}

void Cenario::desenharNuvens() const {
    for (const Nuvem& nuvem : nuvens) {
        desenharNuvem(nuvem);
    }
}

void Cenario::desenharAstros() const {
    glDisable(GL_LIGHTING);

    // Sol
    glPushMatrix();
        glTranslated(posicaoSol.x, posicaoSol.y, posicaoSol.z);
        if (texSol != 0) {
            glColor3f(1.0f, 1.0f, 1.0f);
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texSol);
            glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        } else {
            glColor3f(1.0f, 0.9f, 0.08f);
        }
        gluSphere(quadrica, raioSol, 24, 16);
        if (texSol != 0) {
            glBindTexture(GL_TEXTURE_2D, 0);
            glDisable(GL_TEXTURE_2D);
        }
    glPopMatrix();

    // Lua
    glPushMatrix();
        glTranslated(posicaoLua.x, posicaoLua.y, posicaoLua.z);
        glColor3f(0.75f, 0.78f, 0.85f);
        gluSphere(quadrica, raioLua, 24, 16);
    glPopMatrix();

    glEnable(GL_LIGHTING);
}
