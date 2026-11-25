#pragma once

#include "Aviao.hpp"

class Camera {
public:
    Camera(double fov = 55.0, double inclinacao = 0.5, double fatorAlturaOlho = 0.02);

    void configurarProjecao(int largura, int altura, double raioPlaneta, double raioCena) const;
    void aplicarVisaoPiloto(const Aviao& aviao, double raioPlaneta) const;

private:
    double fov;
    double inclinacao;
    double fatorAlturaOlho;
};