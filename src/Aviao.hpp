#pragma once

#include "Vec3.hpp"

class Planeta;

enum class EstadoVoo {
    NoSolo,
    Decolando,
    Voando,
    Aterrissando
};

class Aviao {
public:
    explicit Aviao(double raioPlaneta);

    void decolar();
    void aterrissar();
    void acelerar(double dt);
    void desacelerar(double dt);
    void girar(double direcao, double dt); // direcao > 0: esquerda | < 0: direita
    void atualizar(double dt, const Planeta& planeta);

    const Vec3& getPosicao() const { return posicao; }
    const Vec3& getUp() const { return up; }
    const Vec3& getFront() const { return front; }
    EstadoVoo getEstado() const { return estado; }
    double getAlturaAtual() const { return alturaAtual; }
    double getAlturaVoo() const { return alturaVoo; }
    double getVelocidadeAtual() const { return velocidadeAtual; }
    double getFracaoVelocidade() const;

private:
    void atualizarPosicao(const Planeta& planeta);
    void moverSobrePlaneta(double dt, const Planeta& planeta);

    EstadoVoo estado;
    Vec3 posicao;
    Vec3 up;
    Vec3 front;

    double raioPlaneta;
    double alturaAtual;
    double alturaVoo;
    double velocidadeVertical;

    double velocidadeAtual;
    double velocidadeInicial;
    double velocidadeMinima;
    double velocidadeMaxima;
    double aceleracao;
    double velocidadeRotacao;
};
