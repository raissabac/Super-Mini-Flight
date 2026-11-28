#include "Planeta.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <new>

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr double PASSO_DIFERENCA = 0.00001;
constexpr double LIMIAR_POLO = 1e-12;
}

Planeta::Planeta(double raio)
    : raio(raio) {}

bool Planeta::iniciar() {
    try {
        gerarMalha();
    } catch (const std::bad_alloc&) {
        vertices.clear();
        normais.clear();
        coordenadasTextura.clear();
        indices.clear();
        std::cerr << "Erro: memoria insuficiente para gerar a malha do planeta.\n";
        return false;
    }
    return true;
}

double Planeta::alturaEm(double longitude, double latitude) const {
    (void)longitude;
    (void)latitude;
    // O valor será substituído pelo relevo do mapa de altura no próximo passo.
    return 0.0;
}

Vec3 Planeta::direcaoEm(double longitude, double latitude) const {
    if (std::abs(std::abs(latitude) - PI / 2.0) < LIMIAR_POLO) {
        return {0.0, latitude > 0.0 ? 1.0 : -1.0, 0.0};
    }

    const double cosLatitude = std::cos(latitude);
    return {
        cosLatitude * std::cos(longitude),
        std::sin(latitude),
        cosLatitude * std::sin(longitude)
    };
}

Vec3 Planeta::pontoNaSuperficie(double longitude, double latitude) const {
    const Vec3 direcao = direcaoEm(longitude, latitude);
    return direcao * (raio + alturaEm(longitude, latitude));
}

Vec3 Planeta::normalEm(double longitude, double latitude) const {
    if (std::abs(std::abs(latitude) - PI / 2.0) < LIMIAR_POLO) {
        return {0.0, latitude > 0.0 ? 1.0 : -1.0, 0.0};
    }

    const Vec3 derivadaLatitude =
        (pontoNaSuperficie(longitude, latitude + PASSO_DIFERENCA) -
         pontoNaSuperficie(longitude, latitude - PASSO_DIFERENCA)) /
        (2.0 * PASSO_DIFERENCA);
    const Vec3 derivadaLongitude =
        (pontoNaSuperficie(longitude + PASSO_DIFERENCA, latitude) -
         pontoNaSuperficie(longitude - PASSO_DIFERENCA, latitude)) /
        (2.0 * PASSO_DIFERENCA);

    Vec3 normal = derivadaLatitude.produtoVetorial(derivadaLongitude);
    const double comprimentoNormal = normal.comprimento();
    if (comprimentoNormal == 0.0 || !std::isfinite(comprimentoNormal)) {
        normal = direcaoEm(longitude, latitude);
    } else {
        normal = normal / comprimentoNormal;
    }

    const Vec3 direcaoRadial = direcaoEm(longitude, latitude);
    if (normal.produtoEscalar(direcaoRadial) < 0.0) {
        normal = -normal;
    }
    return normal;
}

void Planeta::gerarMalha() {
    const std::size_t quantidadeVertices =
        static_cast<std::size_t>(pilhas + 1) * (fatias + 1);

    vertices.clear();
    normais.clear();
    coordenadasTextura.clear();
    indices.clear();

    vertices.reserve(quantidadeVertices * 3);
    normais.reserve(quantidadeVertices * 3);
    coordenadasTextura.reserve(quantidadeVertices * 2);
    indices.reserve(static_cast<std::size_t>(pilhas) * fatias * 6);

    for (unsigned int i = 0; i <= pilhas; ++i) {
        const double latitude = PI / 2.0 - PI * i / pilhas;
        for (unsigned int j = 0; j <= fatias; ++j) {
            // A última coluna repete exatamente a primeira para fechar a costura.
            const double longitude = j == fatias ? 0.0 : 2.0 * PI * j / fatias;
            const Vec3 ponto = pontoNaSuperficie(longitude, latitude);
            const Vec3 normal = normalEm(longitude, latitude);

            vertices.push_back(static_cast<GLfloat>(ponto.x));
            vertices.push_back(static_cast<GLfloat>(ponto.y));
            vertices.push_back(static_cast<GLfloat>(ponto.z));

            normais.push_back(static_cast<GLfloat>(normal.x));
            normais.push_back(static_cast<GLfloat>(normal.y));
            normais.push_back(static_cast<GLfloat>(normal.z));

            coordenadasTextura.push_back(static_cast<GLfloat>(j) / fatias);
            coordenadasTextura.push_back(static_cast<GLfloat>(i) / pilhas);
        }
    }

    const unsigned int colunas = fatias + 1;
    for (unsigned int i = 0; i < pilhas; ++i) {
        for (unsigned int j = 0; j < fatias; ++j) {
            const GLuint a = static_cast<GLuint>(i * colunas + j);
            const GLuint b = static_cast<GLuint>((i + 1) * colunas + j);
            const GLuint c = static_cast<GLuint>(i * colunas + j + 1);
            const GLuint d = static_cast<GLuint>((i + 1) * colunas + j + 1);

            // A-C-B e B-C-D mantêm a orientação anti-horária vista de fora.
            indices.push_back(a);
            indices.push_back(c);
            indices.push_back(b);
            indices.push_back(b);
            indices.push_back(c);
            indices.push_back(d);
        }
    }
}

void Planeta::desenhar() const {
    if (indices.empty()) return;

    glColor3f(0.12f, 0.42f, 0.95f);

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);

    glVertexPointer(3, GL_FLOAT, 0, vertices.data());
    glNormalPointer(GL_FLOAT, 0, normais.data());
    glTexCoordPointer(2, GL_FLOAT, 0, coordenadasTextura.data());
    glDrawElements(GL_TRIANGLES,
                   static_cast<GLsizei>(indices.size()),
                   GL_UNSIGNED_INT,
                   indices.data());

    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
}

double Planeta::getAlturaTerreno(const Vec3& direcao) const {
    const double comprimento = direcao.comprimento();
    if (comprimento <= 1e-12) return 0.0;

    const Vec3 unitario = direcao / comprimento;
    const double latitude = std::asin(std::clamp(unitario.y, -1.0, 1.0));
    const double longitude = std::atan2(unitario.z, unitario.x);
    return alturaEm(longitude, latitude);
}
