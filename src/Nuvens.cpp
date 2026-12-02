#include "Nuvens.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <utility>

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr unsigned int NUM_NUVENS = 40; // Número de aglomerados na camada.
constexpr unsigned int SEMENTE_NUVENS = 9017; // Mantém posições reprodutíveis.
constexpr double DISTANCIA_MINIMA_CENTROS = 0.14; // Em unidades do raio planetário.
constexpr double ESCALA_MINIMA_NUVEM = 0.045; // Fração de R; nuvens mais visíveis.
constexpr double ESCALA_MAXIMA_NUVEM = 0.055; // Limite para manter folga da altitude de voo.
constexpr double LIMITE_DESLOCAMENTO_TANGENCIAL = 0.45; // Metade da largura relativa do aglomerado.
constexpr double RAIO_PUFF_MINIMO = 0.34; // Raio mínimo relativo à escala da nuvem.
constexpr double RAIO_PUFF_MAXIMO = 0.48; // Raio máximo relativo à escala da nuvem.
constexpr int PUFFS_POR_NUVEM_MINIMO = 6; // Quantidade mínima de sprites em cada aglomerado.
constexpr int PUFFS_POR_NUVEM_MAXIMO = 10; // Quantidade máxima de sprites em cada aglomerado.
constexpr double PROPORCAO_MARGEM = 0.01; // Folga radial acima do relevo máximo.
constexpr double VELOCIDADE_DERIVA = 2.0; // Graus por segundo em torno de Y.
constexpr double FATOR_ALTURA_ELIPSOIDE = 0.35; // Altura dos aglomerados em relação à largura.
constexpr double FATOR_ALTURA_CENTRO = 1.2; // Eleva o centro para manter base e topo na faixa segura.
constexpr double FATOR_DESLOCAMENTO_ALTURA = 0.15; // Limite de deslocamento radial de cada puff.
constexpr double LIMIAR_SOL_NUVEM_INFERIOR = -0.10; // Início da iluminação diurna local.
constexpr double LIMIAR_SOL_NUVEM_SUPERIOR = 0.35; // Luz local plena acima deste produto escalar.
constexpr double LARGURA_TERMINADOR_NUVEM = 0.20; // Largura angular do tom de pôr do sol.
constexpr double PESO_COR_POR_DO_SOL = 0.45; // Intensidade máxima do tom alaranjado.
constexpr double PESO_COR_LUAR = 0.55; // Intensidade da contribuição azul lunar.
constexpr double SOMBRA_BASE_PUFF = 0.75; // Escurecimento mínimo dentro de cada aglomerado.
constexpr double VARIACAO_SOMBRA_PUFF = 0.25; // Faixa adicional de luz conforme a altura do puff.
constexpr int LADO_TEXTURA = 64; // Resolução da textura procedural RGBA.
constexpr double ALFA_NUVEM = 0.62; // Opacidade-base: permite sobreposição macia dos puffs.
constexpr std::array<double, 3> COR_NUVEM_NOITE = {0.10, 0.12, 0.20}; // Azul escuro noturno.
constexpr std::array<double, 3> COR_NUVEM_DIA = {1.0, 1.0, 1.0}; // Branco iluminado pelo Sol.
constexpr std::array<double, 3> COR_NUVEM_POR_DO_SOL = {1.0, 0.62, 0.45}; // Tom quente do terminador.
constexpr std::array<double, 3> COR_NUVEM_LUA = {0.20, 0.28, 0.48}; // Azul da iluminação lunar.
constexpr float RUIDO_MINIMO = 0.72f; // Contraste mínimo da grade de ruído.
constexpr float RUIDO_MAXIMO = 1.0f; // Contraste máximo da grade de ruído.
constexpr double ESCALA_GRADE_RUIDO = 7.0; // Frequência do ruído sobre a textura.
constexpr double RAIO_BORDA_TEXTURE = 0.83; // Raio médio do contorno macio.
constexpr double CENTRO_RUIDO_BORDA = 0.86; // Referência para modular o contorno.
constexpr double PESO_RUIDO_BORDA = 0.40; // Quanto o ruído irregulariza o contorno.
constexpr double LARGURA_TRANSICAO_ALFA = 0.38; // Suavidade da borda transparente.

double limitar(double valor, double minimo = 0.0, double maximo = 1.0) {
    return std::clamp(valor, minimo, maximo);
}

double suave(double inicio, double fim, double valor) {
    const double t = limitar((valor - inicio) / (fim - inicio));
    return t * t * (3.0 - 2.0 * t);
}

double componenteOlhoZ(const GLfloat matriz[16], const Vec3& ponto) {
    return matriz[2] * ponto.x + matriz[6] * ponto.y + matriz[10] * ponto.z + matriz[14];
}

Vec3 girarY(const Vec3& valor, double angulo) {
    if (valor.comprimento() < 1e-12) return valor;
    return valor.rotacionarEmTorno({0.0, 1.0, 0.0}, angulo) * valor.comprimento();
}
} // namespace

Nuvens::Nuvens(double raioPlaneta, double alturaMaxima, double alturaVoo)
    : raioPlaneta(raioPlaneta),
      alturaMaxima(alturaMaxima),
      alturaVoo(alturaVoo),
      texturaPuff(0),
      centrosNuvens(),
      puffs() {
    gerarNuvens();
}

bool Nuvens::gerarNuvens() {
    std::mt19937 gerador(SEMENTE_NUVENS);
    std::uniform_real_distribution<double> distribuicaoY(-1.0, 1.0);
    std::uniform_real_distribution<double> distribuicaoLongitude(0.0, 2.0 * PI);
    std::uniform_real_distribution<double> distribuicaoRotacao(0.0, 2.0 * PI);
    std::uniform_real_distribution<double> distribuicaoEscala(ESCALA_MINIMA_NUVEM,
                                                               ESCALA_MAXIMA_NUVEM);
    std::uniform_real_distribution<double> distribuicaoX(
        -LIMITE_DESLOCAMENTO_TANGENCIAL, LIMITE_DESLOCAMENTO_TANGENCIAL);
    std::uniform_real_distribution<double> distribuicaoAltura(
        -FATOR_DESLOCAMENTO_ALTURA, FATOR_DESLOCAMENTO_ALTURA);
    std::uniform_real_distribution<double> distribuicaoRaio(RAIO_PUFF_MINIMO, RAIO_PUFF_MAXIMO);
    std::uniform_int_distribution<int> distribuicaoPuffs(PUFFS_POR_NUVEM_MINIMO,
                                                         PUFFS_POR_NUVEM_MAXIMO);

    centrosNuvens.clear();
    puffs.clear();
    centrosNuvens.reserve(NUM_NUVENS);
    puffs.reserve(NUM_NUVENS * 8);

    const double raioCamada = raioPlaneta + alturaMaxima + PROPORCAO_MARGEM * raioPlaneta;
    unsigned int tentativas = 0;
    while (centrosNuvens.size() < NUM_NUVENS && tentativas < NUM_NUVENS * 1000) {
        ++tentativas;
        const double y = distribuicaoY(gerador);
        const double longitude = distribuicaoLongitude(gerador);
        const double raioHorizontal = std::sqrt(std::max(0.0, 1.0 - y * y));
        const Vec3 normal(raioHorizontal * std::cos(longitude), y,
                          raioHorizontal * std::sin(longitude));
        bool separada = true;
        for (const Vec3& centro : centrosNuvens) {
            const double distancia = (normal - centro).comprimento() * raioCamada;
            if (distancia < DISTANCIA_MINIMA_CENTROS * raioPlaneta) {
                separada = false;
                break;
            }
        }
        if (!separada) continue;

        const double latitude = std::asin(y);
        const Vec3 leste(-std::sin(longitude), 0.0, std::cos(longitude));
        const Vec3 norte(-std::sin(latitude) * std::cos(longitude), std::cos(latitude),
                         -std::sin(latitude) * std::sin(longitude));
        const double escala = distribuicaoEscala(gerador) * raioPlaneta;
        const double alturaCentro = alturaMaxima + PROPORCAO_MARGEM * raioPlaneta +
                                    FATOR_ALTURA_CENTRO * escala;
        const Vec3 centroNuvem = normal * (raioPlaneta + alturaCentro);
        centrosNuvens.push_back(normal);

        const int quantidade = distribuicaoPuffs(gerador);
        for (int i = 0; i < quantidade; ++i) {
            const double deslocamentoLeste = distribuicaoX(gerador) * escala;
            const double deslocamentoNorte = distribuicaoX(gerador) *
                                             FATOR_ALTURA_ELIPSOIDE * escala;
            const double deslocamentoAltura = distribuicaoAltura(gerador) * escala;
            const double raioPuff = distribuicaoRaio(gerador) * escala;
            const Vec3 centroPuff = centroNuvem + leste * deslocamentoLeste +
                                     norte * deslocamentoNorte + normal * deslocamentoAltura;
            const double alturaRelativa = limitar(
                (deslocamentoAltura / (FATOR_DESLOCAMENTO_ALTURA * escala) + 1.0) * 0.5);
            puffs.push_back({centroPuff, normal, raioPuff, alturaRelativa,
                             distribuicaoRotacao(gerador)});
        }
    }
    return centrosNuvens.size() == NUM_NUVENS;
}

GLuint Nuvens::criarTexturaPuff() const {
    std::array<GLubyte, LADO_TEXTURA * LADO_TEXTURA * 4> pixels{};
    std::mt19937 gerador(SEMENTE_NUVENS + 1);
    std::uniform_real_distribution<float> ruidoBase(RUIDO_MINIMO, RUIDO_MAXIMO);
    std::array<float, 64> gradeRuido{};
    for (float& valor : gradeRuido) valor = ruidoBase(gerador);

    for (int y = 0; y < LADO_TEXTURA; ++y) {
        for (int x = 0; x < LADO_TEXTURA; ++x) {
            const double nx = 2.0 * x / (LADO_TEXTURA - 1) - 1.0;
            const double ny = 2.0 * y / (LADO_TEXTURA - 1) - 1.0;
            const double raio = std::sqrt(nx * nx + ny * ny);
            const double gx = static_cast<double>(x) * ESCALA_GRADE_RUIDO /
                              (LADO_TEXTURA - 1);
            const double gy = static_cast<double>(y) * ESCALA_GRADE_RUIDO /
                              (LADO_TEXTURA - 1);
            const int ix = std::min(6, static_cast<int>(gx));
            const int iy = std::min(6, static_cast<int>(gy));
            const double fx = gx - ix;
            const double fy = gy - iy;
            const auto ruido = [&](int px, int py) {
                return static_cast<double>(gradeRuido[static_cast<std::size_t>(py * 8 + px)]);
            };
            const double r0 = ruido(ix, iy) * (1.0 - fx) + ruido(ix + 1, iy) * fx;
            const double r1 = ruido(ix, iy + 1) * (1.0 - fx) + ruido(ix + 1, iy + 1) * fx;
            const double variacao = r0 * (1.0 - fy) + r1 * fy;
            const double borda = RAIO_BORDA_TEXTURE +
                                 (variacao - CENTRO_RUIDO_BORDA) * PESO_RUIDO_BORDA;
            const double t = limitar((borda - raio) / LARGURA_TRANSICAO_ALFA);
            const double alfa = t * t * (3.0 - 2.0 * t) * variacao;
            const std::size_t indice = static_cast<std::size_t>(y * LADO_TEXTURA + x) * 4;
            pixels[indice] = pixels[indice + 1] = pixels[indice + 2] = 255;
            pixels[indice + 3] = static_cast<GLubyte>(std::lround(255.0 * limitar(alfa)));
        }
    }

    GLuint textura = 0;
    glGenTextures(1, &textura);
    if (textura == 0) return 0;
    glBindTexture(GL_TEXTURE_2D, textura);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LADO_TEXTURA, LADO_TEXTURA, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);
    return textura;
}

bool Nuvens::iniciar() {
    if (centrosNuvens.size() != NUM_NUVENS) return false;
    texturaPuff = criarTexturaPuff();
    if (texturaPuff == 0) {
        std::cerr << "Aviso: textura procedural das nuvens indisponivel; nuvens ocultas.\n";
    }
    return true;
}

ResultadoGeometriaNuvens Nuvens::analisarGeometria() const {
    ResultadoGeometriaNuvens resultado{puffs.size(),
        std::numeric_limits<double>::infinity(),
        std::numeric_limits<double>::infinity(),
        std::numeric_limits<double>::infinity()};
    const double limiteSprite = std::sqrt(2.0);
    for (const Puff& puff : puffs) {
        const double distancia = puff.centro.comprimento();
        resultado.folgaMinimaRelevo = std::min(
            resultado.folgaMinimaRelevo,
            distancia - limiteSprite * puff.raio - raioPlaneta - alturaMaxima);
        resultado.folgaMinimaVoo = std::min(
            resultado.folgaMinimaVoo,
            raioPlaneta + alturaVoo - distancia - limiteSprite * puff.raio);
    }
    const double raioBase = raioPlaneta + alturaMaxima + PROPORCAO_MARGEM * raioPlaneta;
    for (std::size_t i = 0; i < centrosNuvens.size(); ++i) {
        for (std::size_t j = i + 1; j < centrosNuvens.size(); ++j) {
            resultado.distanciaMinimaCentros = std::min(
                resultado.distanciaMinimaCentros,
                (centrosNuvens[i] - centrosNuvens[j]).comprimento() * raioBase);
        }
    }
    return resultado;
}

void Nuvens::desenhar(double tempo,
                      const Vec3& posicaoSol,
                      const Vec3& posicaoLua,
                      double intensidadeLuar) const {
    if (texturaPuff == 0 || puffs.empty()) return;

    GLfloat modelview[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, modelview);
    const Vec3 direita(modelview[0], modelview[4], modelview[8]);
    const Vec3 cima(modelview[1], modelview[5], modelview[9]);
    const double angulo = std::fmod(tempo * VELOCIDADE_DERIVA, 360.0) * PI / 180.0;

    struct PuffVisivel {
        Vec3 centro;
        Vec3 normal;
        double raio;
        double alturaRelativa;
        double rotacao;
        double profundidade;
    };
    std::vector<PuffVisivel> visiveis;
    visiveis.reserve(puffs.size());
    for (const Puff& puff : puffs) {
        const Vec3 centro = girarY(puff.centro, angulo);
        visiveis.push_back({centro, girarY(puff.normalRadial, angulo), puff.raio,
                            puff.alturaRelativa, puff.rotacao,
                            -componenteOlhoZ(modelview, centro)});
    }
    std::sort(visiveis.begin(), visiveis.end(), [](const PuffVisivel& a, const PuffVisivel& b) {
        return a.profundidade > b.profundidade;
    });

    std::vector<GLfloat> vertices;
    std::vector<GLfloat> coordenadas;
    std::vector<GLfloat> cores;
    vertices.reserve(visiveis.size() * 12);
    coordenadas.reserve(visiveis.size() * 8);
    cores.reserve(visiveis.size() * 16);
    for (const PuffVisivel& puff : visiveis) {
        const Vec3 direcaoSol = (posicaoSol - puff.centro).normalizado();
        const Vec3 direcaoLua = (posicaoLua - puff.centro).normalizado();
        const double c = puff.normal.produtoEscalar(direcaoSol);
        const double nivelNuvem = suave(LIMIAR_SOL_NUVEM_INFERIOR,
                                        LIMIAR_SOL_NUVEM_SUPERIOR, c);
        const double pesoPorDoSol = std::exp(-std::pow(c / LARGURA_TERMINADOR_NUVEM, 2.0));
        const double luzLua = limitar(intensidadeLuar) *
                              std::max(0.0, puff.normal.produtoEscalar(direcaoLua));
        const double sombraPropria = SOMBRA_BASE_PUFF +
                                     VARIACAO_SOMBRA_PUFF * puff.alturaRelativa;
        std::array<double, 3> cor{};
        for (std::size_t i = 0; i < 3; ++i) {
            const double base = COR_NUVEM_NOITE[i] * (1.0 - nivelNuvem) +
                                COR_NUVEM_DIA[i] * nivelNuvem;
            cor[i] = limitar((base + COR_NUVEM_POR_DO_SOL[i] * PESO_COR_POR_DO_SOL *
                              pesoPorDoSol + COR_NUVEM_LUA[i] * PESO_COR_LUAR * luzLua) *
                             sombraPropria);
        }

        const double cosRotacao = std::cos(puff.rotacao);
        const double sinRotacao = std::sin(puff.rotacao);
        const Vec3 eixoHorizontal = direita * cosRotacao + cima * sinRotacao;
        const Vec3 eixoVertical = cima * cosRotacao - direita * sinRotacao;
        const Vec3 horizontal = eixoHorizontal * puff.raio;
        const Vec3 vertical = eixoVertical * puff.raio;
        const Vec3 pontos[4] = {puff.centro - horizontal - vertical,
                                puff.centro + horizontal - vertical,
                                puff.centro + horizontal + vertical,
                                puff.centro - horizontal + vertical};
        for (const Vec3& ponto : pontos) {
            vertices.insert(vertices.end(), {static_cast<GLfloat>(ponto.x),
                                             static_cast<GLfloat>(ponto.y),
                                             static_cast<GLfloat>(ponto.z)});
            cores.insert(cores.end(), {static_cast<GLfloat>(cor[0]),
                                       static_cast<GLfloat>(cor[1]),
                                       static_cast<GLfloat>(cor[2]),
                                       static_cast<GLfloat>(ALFA_NUVEM)});
        }
        coordenadas.insert(coordenadas.end(), {0.0f, 0.0f, 1.0f, 0.0f,
                                               1.0f, 1.0f, 0.0f, 1.0f});
    }

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POLYGON_BIT | GL_DEPTH_BUFFER_BIT |
                 GL_COLOR_BUFFER_BIT | GL_TEXTURE_BIT);
    glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texturaPuff);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, vertices.data());
    glColorPointer(4, GL_FLOAT, 0, cores.data());
    glTexCoordPointer(2, GL_FLOAT, 0, coordenadas.data());
    glDrawArrays(GL_QUADS, 0, static_cast<GLsizei>(vertices.size() / 3));
    glPopClientAttrib();
    glPopAttrib();
}
