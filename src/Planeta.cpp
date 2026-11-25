#include "Planeta.hpp"

#include <GL/gl.h>

Planeta::Planeta(double raio)
    : raio(raio),
      quadrica(nullptr) {}

Planeta::~Planeta() {
    if (quadrica) {
        gluDeleteQuadric(quadrica);
    }
}

bool Planeta::iniciar() {
    quadrica = gluNewQuadric();
    if (!quadrica) return false;

    gluQuadricNormals(quadrica, GLU_SMOOTH);
    gluQuadricOrientation(quadrica, GLU_OUTSIDE);
    return true;
}

void Planeta::desenhar() const {
    glColor3f(0.12f, 0.42f, 0.95f);
    gluSphere(quadrica, raio, 40, 28);
}

double Planeta::getAlturaTerreno(const Vec3& direcao) const {
    (void)direcao;
    return 0.0;
}