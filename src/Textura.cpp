#include "Textura.hpp"

#include <fstream>
#include <iostream>
#include <limits>

namespace {
void pularEspacosEComentarios(std::istream& entrada) {
    while (true) {
        entrada >> std::ws;
        if (entrada.peek() == '#') {
            entrada.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        } else {
            break;
        }
    }
}
} // namespace

bool carregarPPM(const std::string& caminho, ImagemPPM& imagem) {
    std::ifstream arquivo(caminho, std::ios::binary);
    if (!arquivo) {
        std::cerr << "Erro ao abrir imagem PPM: " << caminho << '\n';
        return false;
    }

    std::string formato;
    arquivo >> formato;
    if (formato != "P6" && formato != "P3") {
        std::cerr << "Formato PPM nao suportado (" << formato << ") em: " << caminho << '\n';
        return false;
    }

    int largura = 0, altura = 0, valorMax = 0;
    pularEspacosEComentarios(arquivo);
    arquivo >> largura;
    pularEspacosEComentarios(arquivo);
    arquivo >> altura;
    pularEspacosEComentarios(arquivo);
    arquivo >> valorMax;

    if (!arquivo || largura <= 0 || altura <= 0 || valorMax <= 0) {
        std::cerr << "Cabecalho PPM invalido em: " << caminho << '\n';
        return false;
    }

    const std::size_t totalBytes = static_cast<std::size_t>(largura) * altura * 3;
    imagem.largura = largura;
    imagem.altura = altura;
    imagem.dados.resize(totalBytes);

    if (formato == "P6") {
        arquivo.get(); // consome exatamente 1 caractere de espaco/quebra de linha
        arquivo.read(reinterpret_cast<char*>(imagem.dados.data()),
                     static_cast<std::streamsize>(totalBytes));
        if (!arquivo) {
            std::cerr << "Erro ao ler pixels binarios de: " << caminho << '\n';
            return false;
        }
        if (valorMax != 255) {
            for (GLubyte& canal : imagem.dados) {
                canal = static_cast<GLubyte>((static_cast<int>(canal) * 255) / valorMax);
            }
        }
    } else {
        for (std::size_t i = 0; i < totalBytes; ++i) {
            int valor = 0;
            if (!(arquivo >> valor)) {
                std::cerr << "Erro ao ler pixels ASCII de: " << caminho << '\n';
                return false;
            }
            imagem.dados[i] = static_cast<GLubyte>((valor * 255) / valorMax);
        }
    }

    return true;
}

GLuint criarTexturaOpenGL(const ImagemPPM& imagem, GLint wrapS, GLint wrapT) {
    if (imagem.largura <= 0 || imagem.altura <= 0 || imagem.dados.empty()) {
        return 0;
    }

    GLuint texId = 0;
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapS);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB,
                 imagem.largura, imagem.altura, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, imagem.dados.data());

    glBindTexture(GL_TEXTURE_2D, 0);
    return texId;
}