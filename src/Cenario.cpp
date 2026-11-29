#include "Cenario.hpp"
#include "Textura.hpp"

#include <GL/gl.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

namespace {
constexpr double PROPORCAO_MARGEM_NUVENS = 0.01;
constexpr double DENSIDADE_NEVOA = 1.4; // Intensidade visual da nevoa em EXP2.
constexpr unsigned int NUM_ESTRELAS = 800; // Quantidade fixa de pontos no ceu.
constexpr unsigned int SEMENTE_ESTRELAS = 2028; // Mantem o mesmo ceu a cada execucao.
constexpr double FATOR_RAIO_ESTRELAS = 10.0; // Menor que o plano distante (20 * raioCena).
constexpr GLfloat TAMANHO_ESTRELA = 1.5f; // Tamanho dos pontos em pixels.
constexpr double VELOCIDADE_DERIVA = 2.0; // Rotacao das nuvens em graus por segundo.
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
          {-45.0, -70.0, 0.050 },
          { 35.0, -150.0, 0.040 },
          { 10.0, -125.0, 0.045 },
          {-30.0, -120.0, 0.040 },
          { 65.0,  130.0, 0.030 },
          {-65.0,   35.0, 0.035 },
          {  0.0,   20.0, 0.040 },
          { 25.0,  -80.0, 0.045 },
          {-25.0,  100.0, 0.040 },
          { 45.0,  170.0, 0.035 },
          { -5.0,  -10.0, 0.050 }
      }),
      verticesEstrelas(),
      fatorDia(0.0),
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

    gerarEstrelas();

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

void Cenario::gerarEstrelas() {
    constexpr double PI = 3.14159265358979323846;
    const double raioEstrelas = FATOR_RAIO_ESTRELAS * raioCena;
    std::mt19937 gerador(SEMENTE_ESTRELAS);
    std::uniform_real_distribution<double> distribuicaoY(-1.0, 1.0);
    std::uniform_real_distribution<double> distribuicaoLongitude(0.0, 2.0 * PI);

    verticesEstrelas.clear();
    verticesEstrelas.reserve(static_cast<std::size_t>(NUM_ESTRELAS) * 3);
    for (unsigned int i = 0; i < NUM_ESTRELAS; ++i) {
        const double y = distribuicaoY(gerador);
        const double longitude = distribuicaoLongitude(gerador);
        const double raioHorizontal = std::sqrt(std::max(0.0, 1.0 - y * y));

        verticesEstrelas.push_back(static_cast<GLfloat>(
            raioEstrelas * raioHorizontal * std::cos(longitude)));
        verticesEstrelas.push_back(static_cast<GLfloat>(raioEstrelas * y));
        verticesEstrelas.push_back(static_cast<GLfloat>(
            raioEstrelas * raioHorizontal * std::sin(longitude)));
    }
}

void Cenario::atualizarCeu(const Aviao& aviao) const {
    const Vec3 vetorSol = posicaoSol - aviao.getPosicao();
    fatorDia = 0.0;
    if (vetorSol.comprimento() > 0.000001) {
        const Vec3 direcaoSol = vetorSol.normalizado();

        // Nivel do Sol: positivo dia, negativo noite.
        const double nivelSol = aviao.getUp().produtoEscalar(direcaoSol);
        fatorDia = std::clamp((nivelSol + 0.15) / 0.30, 0.0, 1.0);
    }

    const double noiteR = 0.005, noiteG = 0.008, noiteB = 0.035;
    const double diaR   = 0.12,  diaG   = 0.38,  diaB   = 0.75;
    const GLfloat corCeu[4] = {
        static_cast<GLfloat>(noiteR * (1.0 - fatorDia) + diaR * fatorDia),
        static_cast<GLfloat>(noiteG * (1.0 - fatorDia) + diaG * fatorDia),
        static_cast<GLfloat>(noiteB * (1.0 - fatorDia) + diaB * fatorDia),
        1.0f
    };

    glClearColor(corCeu[0], corCeu[1], corCeu[2], corCeu[3]);
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_EXP2);
    glFogfv(GL_FOG_COLOR, corCeu);
    glFogf(GL_FOG_DENSITY, static_cast<GLfloat>(DENSIDADE_NEVOA / raioPlaneta));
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

void Cenario::desenharNuvens(double tempo) const {
    // Reduz o angulo modulo 360 para evitar perda de precisao em execucoes longas.
    const double angulo = std::fmod(tempo * VELOCIDADE_DERIVA, 360.0);
    glPushMatrix();
    glRotated(angulo, 0.0, 1.0, 0.0);
    for (const Nuvem& nuvem : nuvens) {
        desenharNuvem(nuvem);
    }
    glPopMatrix();
}

void Cenario::desenharAstros() const {
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);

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

    glPopAttrib();
}

void Cenario::desenharEstrelas() const {
    if (fatorDia >= 0.99 || verticesEstrelas.empty()) return;

    const GLfloat brilho = static_cast<GLfloat>(1.0 - fatorDia);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POINT_BIT);
    glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);

    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glPointSize(TAMANHO_ESTRELA);
    glColor3f(brilho, brilho, brilho);

    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, verticesEstrelas.data());
    glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(NUM_ESTRELAS));

    glPopClientAttrib();
    glPopAttrib();
}
