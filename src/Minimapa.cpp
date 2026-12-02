#include "Minimapa.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr double MARGEM_MINIMAPA = 12.0; // Afastamento da borda inferior e esquerda.
constexpr double LARGURA_MINIMA_MINIMAPA = 160.0; // Largura mínima em pixels.
constexpr double LARGURA_MAXIMA_MINIMAPA = 480.0; // Largura máxima em pixels.
constexpr double FRACAO_LARGURA_MINIMAPA = 0.28; // Fração da largura do framebuffer.
constexpr double LIMIAR_EQUADOR = 1e-8; // Evita dividir por tan(latitudeSol) no equador.
constexpr double FOLGA_FUNDO_MINIMAPA = 3.0; // Expansão do painel sob a borda.
constexpr std::array<GLfloat, 4> COR_FUNDO_MINIMAPA = {0.015f, 0.025f, 0.045f, 0.82f}; // Fundo translúcido.
constexpr std::array<GLfloat, 4> COR_GRADE_MINIMAPA = {0.65f, 0.72f, 0.78f, 0.55f}; // Grade geográfica.
constexpr std::array<GLfloat, 4> COR_TERMINADOR_MINIMAPA = {1.0f, 0.90f, 0.48f, 0.95f}; // Linha dia/noite.
constexpr std::array<GLfloat, 4> COR_BORDA_MINIMAPA = {1.0f, 1.0f, 1.0f, 0.95f}; // Contorno claro.
constexpr std::array<GLfloat, 4> COR_SEM_TEXTURA = {0.25f, 0.29f, 0.31f, 1.0f}; // Fundo alternativo da grade.
const Vec3 COR_SOL_MINIMAPA = {1.0, 0.88, 0.10}; // Marcador solar amarelo.
const Vec3 COR_LUA_MINIMAPA = {0.72, 0.76, 0.82}; // Marcador lunar cinza.
const Vec3 COR_AVIAO_MINIMAPA = {0.95, 0.18, 0.12}; // Triângulo do avião.
constexpr double ESPESSURA_GRADE = 1.0; // Espessura das linhas geográficas.
constexpr double ESPESSURA_TERMINADOR = 1.5; // Espessura da linha dia/noite.
constexpr double ESPESSURA_BORDA = 2.0; // Contorno branco do painel.
constexpr double RAIO_MINIMO_MARCADOR = 3.0; // Raio mínimo dos marcadores em pixels.
constexpr double FRACAO_RAIO_MARCADOR = 0.018; // Escala do marcador em relação ao mapa.
constexpr double TAMANHO_MINIMO_AVIAO = 5.0; // Tamanho mínimo do triângulo em pixels.
constexpr double FRACAO_TAMANHO_AVIAO = 0.025; // Escala do triângulo em relação ao mapa.
constexpr double FRACAO_BASE_AVIAO_X = 0.62; // Metade da largura da base do triângulo.
constexpr double FRACAO_BASE_AVIAO_Y = 0.48; // Profundidade da base do triângulo.
constexpr int PASSOS_CIRCULO = 20; // Segmentos que aproximam cada marcador circular.
constexpr int DIVISOES_LONGITUDE = 12; // Intervalos verticais da grade.
constexpr int DIVISOES_LATITUDE = 6; // Intervalos horizontais da grade.
constexpr int AMOSTRAS_TERMINADOR = 180; // Segmentos da polilinha do terminador.

double limitar(double valor, double minimo, double maximo) {
    return std::clamp(valor, minimo, maximo);
}

Vec3 direcaoEsferica(double longitude, double latitude) {
    const double cosLat = std::cos(latitude);
    return {cosLat * std::cos(longitude), std::sin(latitude), cosLat * std::sin(longitude)};
}

double envolverU(double u) {
    u -= std::floor(u);
    return u < 0.0 ? u + 1.0 : u;
}
} // namespace

CoordenadaMapa Minimapa::converterDirecao(const Vec3& direcao) {
    const double comprimento = direcao.comprimento();
    if (comprimento <= 1e-12) return {0.0, 0.5};
    const Vec3 unitario = direcao / comprimento;
    const double latitude = std::asin(limitar(unitario.y, -1.0, 1.0));
    const double longitude = std::atan2(unitario.z, unitario.x);
    return {envolverU(longitude / (2.0 * PI)), 0.5 - latitude / PI};
}

double Minimapa::calcularRumo(const Vec3& direcaoRadial, const Vec3& frente) {
    const CoordenadaMapa coord = converterDirecao(direcaoRadial);
    const double longitude = coord.u * 2.0 * PI;
    const double latitude = (0.5 - coord.v) * PI;
    const Vec3 leste(-std::sin(longitude), 0.0, std::cos(longitude));
    const Vec3 norte(-std::sin(latitude) * std::cos(longitude), std::cos(latitude),
                     -std::sin(latitude) * std::sin(longitude));
    return std::atan2(frente.produtoEscalar(leste), frente.produtoEscalar(norte));
}

std::vector<std::vector<Vec3>> Minimapa::gerarTerminator(double longitudeSol,
                                                          double latitudeSol) {
    std::vector<std::vector<Vec3>> segmentos;
    if (std::abs(latitudeSol) < LIMIAR_EQUADOR) {
        for (double deslocamento : {PI / 2.0, 3.0 * PI / 2.0}) {
            const double longitude = longitudeSol + deslocamento;
            std::vector<Vec3> segmento;
            segmento.reserve(AMOSTRAS_TERMINADOR + 1);
            for (int i = 0; i <= AMOSTRAS_TERMINADOR; ++i) {
                const double latitude = -PI / 2.0 + PI * i / AMOSTRAS_TERMINADOR;
                segmento.push_back(direcaoEsferica(longitude, latitude));
            }
            segmentos.push_back(std::move(segmento));
        }
        return segmentos;
    }

    std::vector<Vec3> segmento;
    segmento.reserve(AMOSTRAS_TERMINADOR + 1);
    const double tangente = std::tan(latitudeSol);
    for (int i = 0; i <= AMOSTRAS_TERMINADOR; ++i) {
        const double longitude = 2.0 * PI * i / AMOSTRAS_TERMINADOR;
        const double latitude = std::atan(-std::cos(longitude - longitudeSol) / tangente);
        segmento.push_back(direcaoEsferica(longitude, latitude));
    }
    segmentos.push_back(std::move(segmento));
    return segmentos;
}

void Minimapa::desenharGrade(double x, double y, double largura, double altura) {
    glColor4fv(COR_GRADE_MINIMAPA.data());
    glLineWidth(static_cast<GLfloat>(ESPESSURA_GRADE));
    glBegin(GL_LINES);
    for (int i = 0; i <= DIVISOES_LONGITUDE; ++i) {
        const double px = x + largura * i / DIVISOES_LONGITUDE;
        glVertex2d(px, y);
        glVertex2d(px, y + altura);
    }
    for (int i = 1; i < DIVISOES_LATITUDE; ++i) {
        const double py = y + altura * i / DIVISOES_LATITUDE;
        glVertex2d(x, py);
        glVertex2d(x + largura, py);
    }
    glEnd();
}

void Minimapa::desenharMarcador(double x, double y, double largura,
                                double u, double v,
                                const Vec3& cor, double raio) {
    const double px = x + envolverU(u) * largura;
    const double py = y + (1.0 - v) * largura * 0.5;
    glColor3d(cor.x, cor.y, cor.z);
    for (double deslocamento : {-largura, 0.0, largura}) {
        if (px + deslocamento < x - raio || px + deslocamento > x + largura + raio) continue;
        glBegin(GL_TRIANGLE_FAN);
        glVertex2d(px + deslocamento, py);
        for (int i = 0; i <= PASSOS_CIRCULO; ++i) {
            const double angulo = 2.0 * PI * i / PASSOS_CIRCULO;
            glVertex2d(px + deslocamento + raio * std::cos(angulo),
                       py + raio * std::sin(angulo));
        }
        glEnd();
    }
}

void Minimapa::desenhar(int larguraFramebuffer,
                        int alturaFramebuffer,
                        const Aviao& aviao,
                        const Vec3& posicaoSol,
                        const Vec3& posicaoLua,
                        GLuint texturaPlaneta) const {
    if (larguraFramebuffer <= 0 || alturaFramebuffer <= 0) return;
    const double larguraDisponivel = std::max(0.0, larguraFramebuffer - 2.0 * MARGEM_MINIMAPA);
    const double alturaDisponivel = std::max(0.0, alturaFramebuffer - 2.0 * MARGEM_MINIMAPA);
    const double larguraAlvo = limitar(FRACAO_LARGURA_MINIMAPA * larguraFramebuffer,
                                       LARGURA_MINIMA_MINIMAPA, LARGURA_MAXIMA_MINIMAPA);
    const double largura = std::min({larguraAlvo, larguraDisponivel, 2.0 * alturaDisponivel});
    const double altura = largura * 0.5;
    if (largura < 40.0 || altura < 20.0) return;
    const double x = MARGEM_MINIMAPA;
    const double y = MARGEM_MINIMAPA;

    GLint matrizAnterior = GL_MODELVIEW;
    glGetIntegerv(GL_MATRIX_MODE, &matrizAnterior);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POLYGON_BIT | GL_DEPTH_BUFFER_BIT |
                 GL_COLOR_BUFFER_BIT | GL_LINE_BIT | GL_VIEWPORT_BIT | GL_TEXTURE_BIT |
                 GL_TRANSFORM_BIT);
    glViewport(0, 0, larguraFramebuffer, alturaFramebuffer);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0.0, larguraFramebuffer, 0.0, alturaFramebuffer, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4fv(COR_FUNDO_MINIMAPA.data());
    glBegin(GL_QUADS);
    glVertex2d(x - FOLGA_FUNDO_MINIMAPA, y - FOLGA_FUNDO_MINIMAPA);
    glVertex2d(x + largura + FOLGA_FUNDO_MINIMAPA, y - FOLGA_FUNDO_MINIMAPA);
    glVertex2d(x + largura + FOLGA_FUNDO_MINIMAPA, y + altura + FOLGA_FUNDO_MINIMAPA);
    glVertex2d(x - FOLGA_FUNDO_MINIMAPA, y + altura + FOLGA_FUNDO_MINIMAPA);
    glEnd();

    if (texturaPlaneta != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texturaPlaneta);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 1.0f); glVertex2d(x, y);
        glTexCoord2f(1.0f, 1.0f); glVertex2d(x + largura, y);
        glTexCoord2f(1.0f, 0.0f); glVertex2d(x + largura, y + altura);
        glTexCoord2f(0.0f, 0.0f); glVertex2d(x, y + altura);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    } else {
        glColor4fv(COR_SEM_TEXTURA.data());
        glBegin(GL_QUADS);
        glVertex2d(x, y); glVertex2d(x + largura, y);
        glVertex2d(x + largura, y + altura); glVertex2d(x, y + altura);
        glEnd();
        desenharGrade(x, y, largura, altura);
    }

    const double compSol = posicaoSol.comprimento();
    if (compSol > 1e-12) {
        const double longitudeSol = std::atan2(posicaoSol.z, posicaoSol.x);
        const double latitudeSol = std::asin(limitar(posicaoSol.y / compSol, -1.0, 1.0));
        const auto terminator = gerarTerminator(longitudeSol, latitudeSol);
        glColor4fv(COR_TERMINADOR_MINIMAPA.data());
        glLineWidth(static_cast<GLfloat>(ESPESSURA_TERMINADOR));
        for (const auto& segmento : terminator) {
            glBegin(GL_LINE_STRIP);
            for (const Vec3& ponto : segmento) {
                const CoordenadaMapa coord = converterDirecao(ponto);
                glVertex2d(x + coord.u * largura,
                           y + (1.0 - coord.v) * altura);
            }
            glEnd();
        }
    }

    const CoordenadaMapa sol = converterDirecao(posicaoSol);
    const CoordenadaMapa lua = converterDirecao(posicaoLua);
    const CoordenadaMapa aviaoCoord = converterDirecao(aviao.getPosicao());
    const double raioMarcador = std::max(RAIO_MINIMO_MARCADOR,
                                         largura * FRACAO_RAIO_MARCADOR);
    desenharMarcador(x, y, largura, sol.u, sol.v, COR_SOL_MINIMAPA, raioMarcador);
    desenharMarcador(x, y, largura, lua.u, lua.v, COR_LUA_MINIMAPA, raioMarcador);

    const double rumo = calcularRumo(aviao.getPosicao(), aviao.getFront());
    const double pxAviao = x + envolverU(aviaoCoord.u) * largura;
    const double pyAviao = y + (1.0 - aviaoCoord.v) * altura;
    const double tamanho = std::max(TAMANHO_MINIMO_AVIAO,
                                    largura * FRACAO_TAMANHO_AVIAO);
    glColor3d(COR_AVIAO_MINIMAPA.x, COR_AVIAO_MINIMAPA.y, COR_AVIAO_MINIMAPA.z);
    for (double deslocamento : {-largura, 0.0, largura}) {
        if (pxAviao + deslocamento < x - tamanho || pxAviao + deslocamento > x + largura + tamanho) continue;
        const auto transformar = [&](double localX, double localY) {
            const double cs = std::cos(rumo);
            const double sn = std::sin(rumo);
            const double mapaX = localX * cs + localY * sn;
            const double mapaY = -localX * sn + localY * cs;
            return std::pair<double, double>{pxAviao + deslocamento + mapaX,
                                            pyAviao + mapaY};
        };
        const auto ponta = transformar(0.0, tamanho);
        const auto baseEsq = transformar(-FRACAO_BASE_AVIAO_X * tamanho,
                                         -FRACAO_BASE_AVIAO_Y * tamanho);
        const auto baseDir = transformar(FRACAO_BASE_AVIAO_X * tamanho,
                                         -FRACAO_BASE_AVIAO_Y * tamanho);
        glBegin(GL_TRIANGLES);
        glVertex2d(ponta.first, ponta.second);
        glVertex2d(baseEsq.first, baseEsq.second);
        glVertex2d(baseDir.first, baseDir.second);
        glEnd();
    }

    glDisable(GL_TEXTURE_2D);
    glColor4fv(COR_BORDA_MINIMAPA.data());
    glLineWidth(static_cast<GLfloat>(ESPESSURA_BORDA));
    glBegin(GL_LINE_LOOP);
    glVertex2d(x, y); glVertex2d(x + largura, y);
    glVertex2d(x + largura, y + altura); glVertex2d(x, y + altura);
    glEnd();

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(matrizAnterior);
    glPopAttrib();
}
