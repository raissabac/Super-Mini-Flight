#pragma once

#include <GL/gl.h>

#include <string>
#include <vector>

class MapaAltura {
public:
    bool carregar(const std::string& caminho);
    bool valido() const;
    double amostrar(double u, double v) const;

private:
    int largura = 0;
    int altura = 0;
    std::vector<GLubyte> valores;
};
