#include <cmath>
#include <iostream>

#include "Simulador.hpp"
#include "Vec3.hpp"

int main() {
    double raioPlaneta = 1.0;
    std::cout << "- Raio do planeta (maior que zero): ";
    if (!(std::cin >> raioPlaneta) || !std::isfinite(raioPlaneta) || raioPlaneta <= 0.0) {
        std::cerr << "Erro: informe um raio positivo valido.\n";
        return 1;
    }

    Vec3 posSol;
    std::cout << "- Posicao do Sol (x y z, separados por espacos): ";
    if (!(std::cin >> posSol.x >> posSol.y >> posSol.z) ||
        !std::isfinite(posSol.x) ||
        !std::isfinite(posSol.y) ||
        !std::isfinite(posSol.z)) {
        std::cerr << "Erro: informe tres coordenadas validas.\n";
        return 1;
    }

    const double raioSol = 0.20 * raioPlaneta;
    if (posSol.comprimento() <= raioPlaneta + raioSol) {
        std::cout << "\nAviso: o Sol toca ou atravessa o planeta; as esferas podem se sobrepor.\n";
    }

    Simulador simulador(raioPlaneta, posSol);
    if (!simulador.iniciar()) {
        return 1;
    }

    simulador.executar();
    return 0;
}