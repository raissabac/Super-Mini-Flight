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
constexpr double PI = 3.14159265358979323846;
constexpr double DENSIDADE_NEVOA = 1.4; // Densidade relativa em GL_EXP2.
constexpr unsigned int NUM_ESTRELAS = 800; // Quantidade fixa de pontos no céu.
constexpr unsigned int SEMENTE_ESTRELAS = 2028; // Mantém o mesmo céu entre execuções.
constexpr double FATOR_RAIO_ESTRELAS = 10.0; // Menor que o plano distante (20 * raioCena).
constexpr GLfloat TAMANHO_ESTRELA = 1.5f; // Diâmetro em pixels.
constexpr double VELOCIDADE_CICLO = 3.0; // Uma volta solar em aproximadamente 120 s.
constexpr double VELOCIDADE_FASE_LUA = 0.25; // Deriva de fase da Lua em graus por segundo.
constexpr double INCLINACAO_LUA = 7.0 * PI / 180.0; // Inclinação orbital fixa.
constexpr double MULTIPLICADOR_MINIMO = 0.25; // Limite inferior da velocidade do ciclo.
constexpr double MULTIPLICADOR_MAXIMO = 16.0; // Limite superior da velocidade do ciclo.
constexpr double LIMIAR_VETOR = 1e-6;

constexpr std::array<double, 3> COR_SOL_HORIZONTE = {1.0, 0.50, 0.22}; // Sol baixo, alaranjado.
constexpr std::array<double, 3> COR_SOL_ZENITE = {1.0, 0.96, 0.86}; // Sol alto, quase branco.
constexpr std::array<double, 3> COR_SOL_PARA_LUA = {1.0, 0.98, 0.92}; // Luz usada na face lunar.
constexpr std::array<double, 3> COR_LUAR = {0.35, 0.40, 0.55}; // Tom azul da luz lunar.
constexpr std::array<double, 3> AMBIENTE_NOITE = {0.05, 0.06, 0.10}; // Ambiente noturno.
constexpr std::array<double, 3> AMBIENTE_DIA = {0.20, 0.24, 0.30}; // Ambiente diurno.
constexpr std::array<double, 3> COR_CREPUSCULO = {1.0, 0.28, 0.12}; // Reforço quente no crepúsculo.
constexpr double AMBIENTE_MINIMO = 0.06; // Piso para o lado sem luz direta não ficar preto.
constexpr double INTENSIDADE_LUAR = 0.35; // Escala máxima da luz da Lua.
constexpr double AMBIENTE_LUA = 0.05; // Ambiente reduzido ao desenhar as fases lunares.
constexpr double LIMIAR_DIFUSA_SOL_INFERIOR = -0.08; // Início da transição da luz solar.
constexpr double LIMIAR_DIFUSA_SOL_SUPERIOR = 0.30; // Intensidade solar plena acima deste nível.
constexpr double LIMIAR_COR_SOL_ZENITE = 0.55; // Transição da cor do Sol baixo para alto.
constexpr double LIMIAR_LUA_DIFUSA_SUPERIOR = 0.25; // Lua plenamente iluminada acima do horizonte.
constexpr double LIMIAR_DIA_INFERIOR = -0.15; // Início da transição noite/dia.
constexpr double LIMIAR_DIA_SUPERIOR = 0.15; // Fim da transição noite/dia.
constexpr double PESO_CREPUSCULO_AMBIENTE = 0.035; // Quanto o crepúsculo aquece a luz ambiente.
constexpr double PESO_LUAR_AMBIENTE = 0.25; // Parcela do luar somada à luz ambiente.
constexpr unsigned int FATIAS_CEU = 32; // Resolução angular da cúpula.
constexpr unsigned int PILHAS_CEU = 16; // Resolução vertical da cúpula.
constexpr double FATOR_RAIO_CEU = 12.0; // Dentro do plano distante (20 * raioCena).
constexpr std::array<double, 3> ZENITE_DIA = {0.015, 0.06, 0.20}; // Azul escuro no alto durante o dia.
constexpr std::array<double, 3> HORIZONTE_DIA = {0.25, 0.55, 0.90}; // Azul claro perto do horizonte.
constexpr std::array<double, 3> ZENITE_NOITE = {0.001, 0.003, 0.015}; // Quase preto no alto à noite.
constexpr std::array<double, 3> HORIZONTE_NOITE = {0.015, 0.025, 0.08}; // Azul escuro no horizonte.
constexpr std::array<double, 3> COR_BRILHO_SOL = {1.0, 0.30, 0.18}; // Cor quente do brilho solar.
constexpr double LIMIAR_OCULTAR_ESTRELAS = 0.99; // Esconde estrelas com céu diurno.
constexpr double LARGURA_BRILHO = 0.35; // Radianos em torno da direção solar.
constexpr double LARGURA_CREPUSCULO = 0.25; // Nível solar para a faixa de crepúsculo.
constexpr double LARGURA_BANDA_HORIZONTE = 0.25; // Radianos acima/abaixo do horizonte.
constexpr double LARGURA_ANGULAR_BANDA_SOL = 0.75; // Largura do brilho ao longo do horizonte.
constexpr double PESO_BRILHO_SOL_CEU = 0.55; // Peso do brilho concentrado no disco solar.
constexpr double PESO_BANDA_HORIZONTE = 0.16; // Peso da faixa quente do horizonte.
constexpr double EXPOENTE_GRADIENTE_CEU = 1.5; // Concentra a transição de cor perto do horizonte.

double limitar(double valor, double minimo = 0.0, double maximo = 1.0) {
    return std::clamp(valor, minimo, maximo);
}

double suave(double inicio, double fim, double valor) {
    if (fim <= inicio) return valor >= fim ? 1.0 : 0.0;
    const double t = limitar((valor - inicio) / (fim - inicio));
    return t * t * (3.0 - 2.0 * t);
}

Vec3 calcularEixoCiclo(const Vec3& sol) {
    Vec3 eixo = sol.produtoVetorial({0.0, 1.0, 0.0});
    if (eixo.comprimento() < LIMIAR_VETOR) eixo = {1.0, 0.0, 0.0};
    return eixo.normalizado();
}

std::array<GLfloat, 4> paraGl(const std::array<double, 3>& cor, double alfa = 1.0) {
    return {static_cast<GLfloat>(cor[0]), static_cast<GLfloat>(cor[1]),
            static_cast<GLfloat>(cor[2]), static_cast<GLfloat>(alfa)};
}

} // namespace

ResultadoIluminacao calcularIluminacao(double nivelSol,
                                       double nivelLua,
                                       double fracaoLua,
                                       double fatorDia,
                                       double crepusculo) {
    const double intensidadeSol = suave(LIMIAR_DIFUSA_SOL_INFERIOR,
                                        LIMIAR_DIFUSA_SOL_SUPERIOR, nivelSol);
    const double misturaSol = suave(0.0, LIMIAR_COR_SOL_ZENITE, nivelSol);
    const double intensidadeLuar = suave(0.0, LIMIAR_LUA_DIFUSA_SUPERIOR, nivelLua) *
                                   limitar(fracaoLua) * INTENSIDADE_LUAR;

    ResultadoIluminacao resultado{};
    for (std::size_t i = 0; i < 3; ++i) {
        const double corSol = COR_SOL_HORIZONTE[i] * (1.0 - misturaSol) +
                              COR_SOL_ZENITE[i] * misturaSol;
        resultado.difusaSol[i] = limitar(corSol * intensidadeSol);
        resultado.difusaLuar[i] = COR_LUAR[i] * intensidadeLuar;

        const double base = AMBIENTE_NOITE[i] * (1.0 - limitar(fatorDia)) +
                            AMBIENTE_DIA[i] * limitar(fatorDia);
        const double crepusculoQuente = COR_CREPUSCULO[i] * PESO_CREPUSCULO_AMBIENTE *
                                        limitar(crepusculo);
        const double luzLunarAmbiente = COR_LUAR[i] * intensidadeLuar * PESO_LUAR_AMBIENTE;
        resultado.ambiente[i] = limitar(
            std::max(AMBIENTE_MINIMO, base + crepusculoQuente + luzLunarAmbiente));
        resultado.corDiscoSol[i] = corSol;
    }
    resultado.intensidadeLuar = intensidadeLuar;
    return resultado;
}

Cenario::Cenario(double raioPlaneta, const Vec3& posSol, double alturaMaxima)
    : raioPlaneta(raioPlaneta),
      alturaMaxima(alturaMaxima),
      sol0(posSol),
      eixoCiclo(calcularEixoCiclo(posSol)),
      posicaoSol(posSol),
      raioSol(0.20 * raioPlaneta),
      posicaoLua(-posSol),
      raioLua(0.15 * raioPlaneta),
      distanciaLua(posSol.comprimento()),
      raioCena(posSol.comprimento() / 2.0 + raioPlaneta),
      anguloCiclo(0.0),
      anguloFaseLua(0.0),
      velocidadeFaseLua(VELOCIDADE_FASE_LUA),
      multiplicadorCiclo(1.0),
      cicloLigado(false),
      verticesEstrelas(),
      fatorDia(0.0),
      nivelSolAtual(0.0),
      nivelLuaAtual(0.0),
      fracaoLuaAtual(1.0),
      crepusculoAtual(0.0),
      iluminacaoAtual{},
      quadrica(nullptr),
      texSol(0) {}

Cenario::~Cenario() {
    if (quadrica) gluDeleteQuadric(quadrica);
}

bool Cenario::iniciar() {
    quadrica = gluNewQuadric();
    if (!quadrica) return false;

    gluQuadricNormals(quadrica, GLU_SMOOTH);
    gluQuadricOrientation(quadrica, GLU_OUTSIDE);
    gluQuadricTexture(quadrica, GL_TRUE);
    gerarEstrelas();
    gerarMalhaCeu();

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

void Cenario::avancarTempo(double dt) {
    if (!cicloLigado || dt <= 0.0) return;

    const double taxa = multiplicadorCiclo * PI / 180.0;
    anguloCiclo = std::fmod(anguloCiclo + VELOCIDADE_CICLO * taxa * dt, 2.0 * PI);
    anguloFaseLua = std::fmod(
        anguloFaseLua + velocidadeFaseLua * taxa * dt, 2.0 * PI);
    recalcularPosicoesAstronomicas();
}

void Cenario::recalcularPosicoesAstronomicas() {
    const Vec3 direcaoSol0 = sol0.normalizado();
    const Vec3 direcaoSol = direcaoSol0.rotacionarEmTorno(eixoCiclo, anguloCiclo);
    posicaoSol = direcaoSol * sol0.comprimento();

    Vec3 direcaoLua = (-direcaoSol).rotacionarEmTorno(eixoCiclo, anguloFaseLua);
    Vec3 eixoInclinacao = direcaoLua.produtoVetorial(eixoCiclo);
    if (eixoInclinacao.comprimento() > LIMIAR_VETOR) {
        direcaoLua = direcaoLua.rotacionarEmTorno(eixoInclinacao.normalizado(), INCLINACAO_LUA);
    }
    posicaoLua = direcaoLua * distanciaLua;
}

bool Cenario::alternarCiclo() {
    cicloLigado = !cicloLigado;
    return cicloLigado;
}

void Cenario::ajustarVelocidadeCiclo(double fator) {
    multiplicadorCiclo = limitar(multiplicadorCiclo * fator,
                                 MULTIPLICADOR_MINIMO,
                                 MULTIPLICADOR_MAXIMO);
}

double Cenario::getVelocidadeCicloGrausPorSegundo() const {
    return VELOCIDADE_CICLO * multiplicadorCiclo;
}

void Cenario::gerarEstrelas() {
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
        verticesEstrelas.push_back(static_cast<GLfloat>(raioEstrelas * raioHorizontal * std::cos(longitude)));
        verticesEstrelas.push_back(static_cast<GLfloat>(raioEstrelas * y));
        verticesEstrelas.push_back(static_cast<GLfloat>(raioEstrelas * raioHorizontal * std::sin(longitude)));
    }
}

Vec3 Cenario::direcaoSolVista(const Aviao& aviao) const {
    return (posicaoSol - aviao.getPosicao()).normalizado();
}

Vec3 Cenario::direcaoLuaVista(const Aviao& aviao) const {
    return (posicaoLua - aviao.getPosicao()).normalizado();
}

double Cenario::getElevacaoSolGraus(const Aviao& aviao) const {
    const Vec3 direcao = direcaoSolVista(aviao);
    const double nivel = limitar(aviao.getUp().produtoEscalar(direcao), -1.0, 1.0);
    return std::asin(nivel) * 180.0 / PI;
}

void Cenario::atualizarCeu(const Aviao& aviao) const {
    const Vec3 direcaoSol = direcaoSolVista(aviao);
    const Vec3 direcaoLua = direcaoLuaVista(aviao);
    nivelSolAtual = aviao.getUp().produtoEscalar(direcaoSol);
    nivelLuaAtual = aviao.getUp().produtoEscalar(direcaoLua);
    fatorDia = suave(LIMIAR_DIA_INFERIOR, LIMIAR_DIA_SUPERIOR, nivelSolAtual);
    fracaoLuaAtual = limitar(0.5 * (1.0 - posicaoSol.normalizado().produtoEscalar(
        posicaoLua.normalizado())));
    crepusculoAtual = std::exp(-std::pow(nivelSolAtual / LARGURA_CREPUSCULO, 2.0));
    iluminacaoAtual = calcularIluminacao(nivelSolAtual, nivelLuaAtual,
                                         fracaoLuaAtual, fatorDia, crepusculoAtual);

    const double distanciaAviao = aviao.getPosicao().comprimento();
    const double dip = std::acos(limitar(raioPlaneta / std::max(raioPlaneta, distanciaAviao)));
    Vec3 frenteHorizontal = aviao.getFront() - aviao.getUp() *
        aviao.getFront().produtoEscalar(aviao.getUp());
    if (frenteHorizontal.comprimento() < LIMIAR_VETOR) frenteHorizontal = {1.0, 0.0, 0.0};
    const Vec3 direcaoHorizonte = frenteHorizontal.normalizado() * std::cos(dip) -
                                  aviao.getUp() * std::sin(dip);
    const std::array<double, 3> corCeu = corCeuNaDirecao(
        direcaoHorizonte, aviao.getUp(), direcaoSol, dip);
    const auto corGl = paraGl(corCeu);
    glClearColor(corGl[0], corGl[1], corGl[2], corGl[3]);
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_EXP2);
    glFogfv(GL_FOG_COLOR, corGl.data());
    glFogf(GL_FOG_DENSITY, static_cast<GLfloat>(DENSIDADE_NEVOA / raioPlaneta));
}

std::array<double, 3> Cenario::corCeuNaDirecao(const Vec3& direcao,
                                               const Vec3& up,
                                               const Vec3& direcaoSol,
                                               double dip) const {
    const Vec3 v = direcao.normalizado();
    const double zeta = std::acos(limitar(v.produtoEscalar(up.normalizado()), -1.0, 1.0));
    const double anguloSol = std::acos(limitar(
        v.produtoEscalar(direcaoSol.normalizado()), -1.0, 1.0));
    const double limiteHorizonte = PI / 2.0 + dip;
    const double t = std::pow(limitar(zeta / limiteHorizonte), EXPOENTE_GRADIENTE_CEU);
    const double glow = std::exp(-std::pow(anguloSol / LARGURA_BRILHO, 2.0)) *
                        crepusculoAtual;
    const double distBanda = (zeta - limiteHorizonte) / LARGURA_BANDA_HORIZONTE;
    const double banda = std::exp(-distBanda * distBanda) *
                         std::exp(-std::pow(anguloSol / LARGURA_ANGULAR_BANDA_SOL, 2.0)) *
                         crepusculoAtual;

    std::array<double, 3> cor{};
    for (std::size_t i = 0; i < 3; ++i) {
        const double zenite = ZENITE_NOITE[i] * (1.0 - fatorDia) + ZENITE_DIA[i] * fatorDia;
        const double horizonte = HORIZONTE_NOITE[i] * (1.0 - fatorDia) +
                                 HORIZONTE_DIA[i] * fatorDia;
        cor[i] = zenite * (1.0 - t) + horizonte * t +
                 COR_BRILHO_SOL[i] * (PESO_BRILHO_SOL_CEU * glow +
                                      PESO_BANDA_HORIZONTE * banda);
        cor[i] = limitar(cor[i]);
    }
    return cor;
}

void Cenario::gerarMalhaCeu() {
    const std::size_t quantidade = static_cast<std::size_t>(PILHAS_CEU + 1) *
                                   (FATIAS_CEU + 1);
    verticesCeu.clear();
    coresCeu.clear();
    indicesCeu.clear();
    verticesCeu.reserve(quantidade * 3);
    coresCeu.reserve(quantidade * 3);
    indicesCeu.reserve(static_cast<std::size_t>(PILHAS_CEU) * FATIAS_CEU * 6);
    const double raio = FATOR_RAIO_CEU * raioCena;
    for (unsigned int i = 0; i <= PILHAS_CEU; ++i) {
        const double latitude = PI / 2.0 - PI * i / PILHAS_CEU;
        for (unsigned int j = 0; j <= FATIAS_CEU; ++j) {
            const double longitude = 2.0 * PI * j / FATIAS_CEU;
            const double cosLat = std::cos(latitude);
            verticesCeu.push_back(static_cast<GLfloat>(raio * cosLat * std::cos(longitude)));
            verticesCeu.push_back(static_cast<GLfloat>(raio * std::sin(latitude)));
            verticesCeu.push_back(static_cast<GLfloat>(raio * cosLat * std::sin(longitude)));
            coresCeu.insert(coresCeu.end(), {0.0f, 0.0f, 0.0f});
        }
    }
    const unsigned int colunas = FATIAS_CEU + 1;
    for (unsigned int i = 0; i < PILHAS_CEU; ++i) {
        for (unsigned int j = 0; j < FATIAS_CEU; ++j) {
            const GLuint a = static_cast<GLuint>(i * colunas + j);
            const GLuint b = static_cast<GLuint>((i + 1) * colunas + j);
            const GLuint c = static_cast<GLuint>(i * colunas + j + 1);
            const GLuint d = static_cast<GLuint>((i + 1) * colunas + j + 1);
            indicesCeu.insert(indicesCeu.end(), {a, c, b, b, c, d});
        }
    }
}

void Cenario::desenharCeu(const Aviao& aviao) const {
    if (verticesCeu.empty()) return;
    GLfloat modelview[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, modelview);
    modelview[12] = modelview[13] = modelview[14] = 0.0f;

    const double distanciaAviao = aviao.getPosicao().comprimento();
    const double dip = std::acos(limitar(raioPlaneta / std::max(raioPlaneta, distanciaAviao)));
    const Vec3 direcaoSol = direcaoSolVista(aviao);
    coresCeu.clear();
    coresCeu.reserve(verticesCeu.size());
    for (std::size_t i = 0; i < verticesCeu.size(); i += 3) {
        const Vec3 direcao(verticesCeu[i], verticesCeu[i + 1], verticesCeu[i + 2]);
        const auto cor = corCeuNaDirecao(direcao, aviao.getUp(), direcaoSol, dip);
        for (double componente : cor) coresCeu.push_back(static_cast<GLfloat>(componente));
    }

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POLYGON_BIT | GL_DEPTH_BUFFER_BIT |
                 GL_TEXTURE_BIT);
    glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDepthMask(GL_FALSE);
    glPushMatrix();
    glLoadMatrixf(modelview);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, verticesCeu.data());
    glColorPointer(3, GL_FLOAT, 0, coresCeu.data());
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indicesCeu.size()),
                   GL_UNSIGNED_INT, indicesCeu.data());
    glPopMatrix();
    glPopClientAttrib();
    glPopAttrib();
}

void Cenario::aplicarIluminacao(const Aviao&) const {
    const GLfloat posicaoSolGl[4] = {
        static_cast<GLfloat>(posicaoSol.x), static_cast<GLfloat>(posicaoSol.y),
        static_cast<GLfloat>(posicaoSol.z), 1.0f
    };
    const auto difusaSol = paraGl(iluminacaoAtual.difusaSol);
    const GLfloat posicaoLuaGl[4] = {
        static_cast<GLfloat>(posicaoLua.x), static_cast<GLfloat>(posicaoLua.y),
        static_cast<GLfloat>(posicaoLua.z), 1.0f
    };
    const auto difusaLuar = paraGl(iluminacaoAtual.difusaLuar);
    const auto ambiente = paraGl(iluminacaoAtual.ambiente);

    glLightfv(GL_LIGHT0, GL_DIFFUSE, difusaSol.data());
    glLightfv(GL_LIGHT0, GL_POSITION, posicaoSolGl);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, difusaLuar.data());
    glLightfv(GL_LIGHT1, GL_POSITION, posicaoLuaGl);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambiente.data());
    if (iluminacaoAtual.intensidadeLuar > 1e-4) glEnable(GL_LIGHT1);
    else glDisable(GL_LIGHT1);
}

void Cenario::desenharAstros() const {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_POLYGON_BIT);
    glDisable(GL_FOG);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glDisable(GL_LIGHTING);
    glPushMatrix();
    glTranslated(posicaoSol.x, posicaoSol.y, posicaoSol.z);
    glColor3f(static_cast<GLfloat>(iluminacaoAtual.corDiscoSol[0]),
              static_cast<GLfloat>(iluminacaoAtual.corDiscoSol[1]),
              static_cast<GLfloat>(iluminacaoAtual.corDiscoSol[2]));
    if (texSol != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texSol);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }
    gluSphere(quadrica, raioSol, 24, 16);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
    glEnable(GL_LIGHTING);
    glDisable(GL_LIGHT1);
    const GLfloat ambienteLua[4] = {AMBIENTE_LUA, AMBIENTE_LUA, AMBIENTE_LUA, 1.0f};
    const GLfloat difusaLua[4] = {static_cast<GLfloat>(COR_SOL_PARA_LUA[0]),
                                   static_cast<GLfloat>(COR_SOL_PARA_LUA[1]),
                                   static_cast<GLfloat>(COR_SOL_PARA_LUA[2]), 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambienteLua);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, difusaLua);
    glColor3f(0.75f, 0.78f, 0.85f);
    glPushMatrix();
    glTranslated(posicaoLua.x, posicaoLua.y, posicaoLua.z);
    gluSphere(quadrica, raioLua, 24, 16);
    glPopMatrix();
    glPopAttrib();

    glPopAttrib();
}

void Cenario::desenharEstrelas() const {
    if (fatorDia >= LIMIAR_OCULTAR_ESTRELAS || verticesEstrelas.empty()) return;
    const GLfloat brilho = static_cast<GLfloat>((1.0 - fatorDia) * (1.0 - crepusculoAtual));
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POINT_BIT | GL_POLYGON_BIT);
    glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glPointSize(TAMANHO_ESTRELA);
    glColor3f(brilho, brilho, brilho);
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, verticesEstrelas.data());
    glPushMatrix();
    glRotated(anguloCiclo * 180.0 / PI, eixoCiclo.x, eixoCiclo.y, eixoCiclo.z);
    glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(NUM_ESTRELAS));
    glPopMatrix();
    glPopClientAttrib();
    glPopAttrib();
}
