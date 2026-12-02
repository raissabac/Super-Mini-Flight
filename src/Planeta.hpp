#pragma once

#include <GL/gl.h>

#include <vector>

#include "MapaAltura.hpp"
#include "Vec3.hpp"

class Planeta {
public:
    explicit Planeta(double raio);

    Planeta(const Planeta&) = delete;
    Planeta& operator=(const Planeta&) = delete;

    bool iniciar();
    void desenhar() const;

    double getRaio() const { return raio; }
    double getAlturaMaxima() const { return escalaRelevo; }
    GLuint getTexturaCor() const { return texCor; }
    // Pronto para a Fase 3 (heightmap/bumpmap)
    double getAlturaTerreno(const Vec3& direcao) const;

private:
    static constexpr unsigned int fatias = 256;
    static constexpr unsigned int pilhas = 128;

    double alturaEm(double longitude, double latitude) const;
    Vec3 direcaoEm(double longitude, double latitude) const;
    Vec3 pontoNaSuperficie(double longitude, double latitude) const;
    Vec3 normalEm(double longitude, double latitude) const;
    void gerarMalha();

    double raio;
    MapaAltura mapaAltura;
    double escalaRelevo;
    std::vector<GLfloat> vertices;
    std::vector<GLfloat> normais;
    std::vector<GLfloat> coordenadasTextura;
    std::vector<GLuint> indices;
    GLuint texCor;
};
