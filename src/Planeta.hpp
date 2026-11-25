#pragma once

#include <GL/glu.h>
#include "Vec3.hpp"

class Planeta {
public:
    explicit Planeta(double raio);
    ~Planeta();

    Planeta(const Planeta&) = delete;
    Planeta& operator=(const Planeta&) = delete;

    bool iniciar();
    void desenhar() const;

    double getRaio() const { return raio; }
    // Pronto para a Fase 3 (heightmap/bumpmap)
    double getAlturaTerreno(const Vec3& direcao) const;

private:
    double raio;
    GLUquadric* quadrica;
};