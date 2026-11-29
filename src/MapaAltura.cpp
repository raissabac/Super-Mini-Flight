#include "MapaAltura.hpp"

#include "Textura.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>

bool MapaAltura::carregar(const std::string& caminho) {
    ImagemPPM imagem;
    if (!carregarPPM(caminho, imagem)) {
        largura = 0;
        altura = 0;
        valores.clear();
        return false;
    }

    const std::size_t quantidadePixels =
        static_cast<std::size_t>(imagem.largura) * imagem.altura;
    if (imagem.largura < 2 || imagem.altura < 2 ||
        imagem.dados.size() != quantidadePixels * 3) {
        std::cerr << "Erro: mapa de altura invalido (dimensoes ou dados insuficientes): "
                  << caminho << '\n';
        largura = 0;
        altura = 0;
        valores.clear();
        return false;
    }

    std::vector<GLubyte> novosValores(quantidadePixels);
    for (std::size_t i = 0; i < quantidadePixels; ++i) {
        novosValores[i] = imagem.dados[i * 3];
    }

    for (int polo = 0; polo < 2; ++polo) {
        const int linha = polo == 0 ? 0 : imagem.altura - 1;
        unsigned int soma = 0;
        const std::size_t inicio = static_cast<std::size_t>(linha) * imagem.largura;
        for (int x = 0; x < imagem.largura; ++x) {
            soma += novosValores[inicio + static_cast<std::size_t>(x)];
        }
        const GLubyte media = static_cast<GLubyte>(
            std::lround(static_cast<double>(soma) / imagem.largura));
        std::fill(novosValores.begin() + static_cast<std::ptrdiff_t>(inicio),
                  novosValores.begin() + static_cast<std::ptrdiff_t>(inicio + imagem.largura),
                  media);
    }

    largura = imagem.largura;
    altura = imagem.altura;
    valores.swap(novosValores);
    return true;
}

bool MapaAltura::valido() const {
    return largura >= 2 && altura >= 2 &&
           valores.size() == static_cast<std::size_t>(largura) * altura;
}

double MapaAltura::amostrar(double u, double v) const {
    if (!valido() || !std::isfinite(u) || !std::isfinite(v)) return 0.0;

    u -= std::floor(u);
    v = std::clamp(v, 0.0, 1.0);

    const double x = u * largura;
    const int x0 = static_cast<int>(std::floor(x));
    const int x1 = (x0 + 1) % largura;
    const double tx = x - x0;

    const double y = v * (altura - 1);
    const int y0 = static_cast<int>(std::floor(y));
    const int y1 = std::min(y0 + 1, altura - 1);
    const double ty = y - y0;

    const auto texel = [this](int px, int py) {
        const std::size_t indice = static_cast<std::size_t>(py) * largura + px;
        return static_cast<double>(valores[indice]) / 255.0;
    };

    const double superior = texel(x0, y0) * (1.0 - tx) + texel(x1, y0) * tx;
    const double inferior = texel(x0, y1) * (1.0 - tx) + texel(x1, y1) * tx;
    return superior * (1.0 - ty) + inferior * ty;
}
