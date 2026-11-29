#pragma once

#include "Aviao.hpp"

class Camera {
public:
    static constexpr double FOV_BASE = 55.0; // Campo de visao original do simulador.
    static constexpr double FOV_EXTRA = 10.0; // Abertura maxima para sugerir velocidade.

    Camera(double fov = FOV_BASE, double inclinacao = 0.5, double fatorAlturaOlho = 0.02);

    void atualizarFov(double fracaoVelocidade, double dt);
    void configurarProjecao(int largura, int altura, double raioPlaneta, double raioCena) const;
    void aplicarVisaoPiloto(const Aviao& aviao, double raioPlaneta) const;

private:
    static constexpr double FATOR_SUAVIZACAO_FOV = 3.0; // Rapidez de aproximacao do FOV.
    static constexpr double FRACAO_CRUZEIRO_INICIAL = 0.13 / 0.40; // 0,13R / 0,40R.

    double fovBase;
    double fovAtual;
    double inclinacao;
    double fatorAlturaOlho;
};
