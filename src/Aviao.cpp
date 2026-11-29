#include "Aviao.hpp"
#include "Planeta.hpp"

#include <algorithm>
#include <iostream>

Aviao::Aviao(double raioPlaneta)
    : estado(EstadoVoo::NoSolo),
      posicao(0.0, raioPlaneta, 0.0),
      up(0.0, 1.0, 0.0),
      front(0.0, 0.0, -1.0),
      raioPlaneta(raioPlaneta),
      alturaAtual(0.0),
      alturaVoo(0.20 * raioPlaneta),
      velocidadeVertical(alturaVoo / 3.0),
      velocidadeAtual(0.0),
      velocidadeInicial(0.13 * raioPlaneta),
      velocidadeMinima(0.03 * raioPlaneta),
      velocidadeMaxima(0.40 * raioPlaneta),
      aceleracao(0.10 * raioPlaneta),
      velocidadeRotacao(1.0)
{
    std::cout << "\n- DADOS DE VOO ---------------------------------------\n";
    std::cout << "-- Posicao inicial do aviao ----------------- "
              << posicao.x << ", " << posicao.y << ", " << posicao.z << '\n';
    std::cout << "-- Up inicial ------------------------------- "
              << up.x << ", " << up.y << ", " << up.z << '\n';
    std::cout << "-- Front inicial ---------------------------- "
              << front.x << ", " << front.y << ", " << front.z << '\n';
    std::cout << "-- Altura atual ----------------------------- " << alturaAtual << '\n';
    std::cout << "-- Altura de voo ---------------------------- " << alturaVoo << '\n';
    std::cout << "-- Velocidade vertical ---------------------- " << velocidadeVertical << '\n';
    std::cout << "-- Estado inicial --------------------------- NoSolo\n";
    std::cout << "- ----------------------------------------------------\n";
}

void Aviao::decolar() {
    if (estado == EstadoVoo::NoSolo) {
        estado = EstadoVoo::Decolando;
        std::cout << "-- Estado ----------------------------------- NoSolo -> Decolando\n";
    }
}

void Aviao::aterrissar() {
    if (estado == EstadoVoo::Voando) {
        estado = EstadoVoo::Aterrissando;
        std::cout << "-- Estado ----------------------------------- Voando -> Aterrissando\n";
    }
}

void Aviao::acelerar(double dt) {
    if (estado != EstadoVoo::Voando) return;
    velocidadeAtual = std::min(velocidadeAtual + aceleracao * dt, velocidadeMaxima);
}

void Aviao::desacelerar(double dt) {
    if (estado != EstadoVoo::Voando) return;
    velocidadeAtual = std::max(velocidadeAtual - aceleracao * dt, velocidadeMinima);
}

void Aviao::girar(double direcao, double dt) {
    if (estado != EstadoVoo::Voando || direcao == 0.0) return;
    const double angulo = direcao * velocidadeRotacao * dt;
    front = front.rotacionarEmTorno(up, angulo);
}

double Aviao::getFracaoVelocidade() const {
    if (velocidadeMaxima <= 0.0) return 0.0;
    return std::clamp(velocidadeAtual / velocidadeMaxima, 0.0, 1.0);
}

void Aviao::atualizarPosicao(const Planeta& planeta) {
    const double alturaTerreno = planeta.getAlturaTerreno(up);
    const double distanciaCentro = raioPlaneta + alturaTerreno + alturaAtual;
    posicao = up * distanciaCentro;
}

void Aviao::moverSobrePlaneta(double dt, const Planeta& planeta) {
    atualizarPosicao(planeta);
    if (velocidadeAtual <= 0.0) return;

    const Vec3 temp = posicao + front * (velocidadeAtual * dt);
    if (temp.comprimento() <= 0.000001) return;

    const Vec3 novoUp = temp.normalizado();

    // Re-ortogonaliza front em relacao ao novoUp (Gram-Schmidt)
    const double componenteRadial = front.produtoEscalar(novoUp);
    front = (front - novoUp * componenteRadial).normalizado();
    up = novoUp;
    atualizarPosicao(planeta);
}

void Aviao::atualizar(double dt, const Planeta& planeta) {
    if (estado == EstadoVoo::NoSolo) {
        atualizarPosicao(planeta);
        return;
    }

    if (estado == EstadoVoo::Decolando) {
        alturaAtual += velocidadeVertical * dt;
        if (alturaAtual >= alturaVoo) {
            alturaAtual = alturaVoo;
            velocidadeAtual = velocidadeInicial;
            estado = EstadoVoo::Voando;

            std::cout << "\n-- Altura Atingida ------------------------ " << alturaAtual << '\n';
            std::cout << "\n-- Velocidade Inicial --------------------- " << velocidadeAtual << '\n';
            std::cout << "\n-- Estado --------------------------------- Decolando -> Voando\n";
        }
        atualizarPosicao(planeta);
    } else if (estado == EstadoVoo::Voando) {
        moverSobrePlaneta(dt, planeta);
    } else if (estado == EstadoVoo::Aterrissando) {
        alturaAtual -= velocidadeVertical * dt;
        velocidadeAtual = std::max(0.0, velocidadeAtual - aceleracao * dt);

        if (alturaAtual <= 0.0) {
            alturaAtual = 0.0;
            velocidadeAtual = 0.0;
            estado = EstadoVoo::NoSolo;
            atualizarPosicao(planeta);

            std::cout << "\n-- Estado --------------------------------- Aterrissando -> NoSolo\n";
            std::cout << "\n-- ---------------------------------------- Aviao Parado no Solo\n";
            return;
        }

        moverSobrePlaneta(dt, planeta);
    }
}
