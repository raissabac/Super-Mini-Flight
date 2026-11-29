#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

#include "Simulador.hpp"
#include "Vec3.hpp"

namespace {
void imprimirUso(const char* programa) {
    std::cerr << "Uso: " << programa << " [raio xSol ySol zSol]\n"
              << "Sem argumentos, o programa solicita esses valores no terminal.\n"
              << "O raio deve ser positivo e o centro do Sol deve ficar fora do planeta.\n"
              << "Exemplo: " << programa << " 10 0 40 0\n";
}

bool converterNumero(const std::string& texto, double& valor) {
    errno = 0;
    char* fim = nullptr;
    valor = std::strtod(texto.c_str(), &fim);
    return errno != ERANGE && fim != texto.c_str() && *fim == '\0' &&
           std::isfinite(valor);
}
} // namespace

int main(int argc, char* argv[]) {
    double raioPlaneta = 0.0;
    Vec3 posSol;
    std::string entrada;

    if (argc == 1) {
        std::cout << "- Raio do planeta (maior que zero): ";
        if (!(std::cin >> entrada) || !converterNumero(entrada, raioPlaneta)) {
            std::cerr << "Erro: raio ausente ou nao numerico.\n";
            imprimirUso(argv[0]);
            return 2;
        }

        std::cout << "- Posicao do Sol (x y z, separados por espacos): ";
        std::string x, y, z;
        if (!(std::cin >> x >> y >> z) || !converterNumero(x, posSol.x) ||
            !converterNumero(y, posSol.y) || !converterNumero(z, posSol.z)) {
            std::cerr << "Erro: informe tres coordenadas finitas para o Sol.\n";
            imprimirUso(argv[0]);
            return 2;
        }
    } else if (argc == 5) {
        if (!converterNumero(argv[1], raioPlaneta) ||
            !converterNumero(argv[2], posSol.x) ||
            !converterNumero(argv[3], posSol.y) ||
            !converterNumero(argv[4], posSol.z)) {
            std::cerr << "Erro: os argumentos devem ser numeros finitos.\n";
            imprimirUso(argv[0]);
            return 2;
        }
    } else {
        std::cerr << "Erro: quantidade incorreta de argumentos.\n";
        imprimirUso(argv[0]);
        return 2;
    }

    if (raioPlaneta <= 0.0) {
        std::cerr << "Erro: o raio do planeta deve ser maior que zero.\n";
        imprimirUso(argv[0]);
        return 2;
    }

    const double distanciaSol = std::hypot(posSol.x, posSol.y, posSol.z);
    const double raioSol = 0.20 * raioPlaneta;
    if (!std::isfinite(distanciaSol) || distanciaSol <= raioPlaneta + raioSol) {
        std::cerr << "Erro: o centro do Sol deve ficar alem da superficie do planeta "
                  << "e do raio visual do Sol (0,20 * R).\n";
        imprimirUso(argv[0]);
        return 2;
    }

    Simulador simulador(raioPlaneta, posSol);
    if (!simulador.iniciar()) {
        return 1;
    }

    simulador.executar();
    return 0;
}
