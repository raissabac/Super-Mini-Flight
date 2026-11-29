#include "Textura.hpp"

#include <cctype>
#include <charconv>
#include <fstream>
#include <iostream>
#include <limits>
#include <new>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
bool lerToken(std::istream& entrada, std::string& token) {
    token.clear();

    while (true) {
        const int proximo = entrada.peek();
        if (proximo == std::char_traits<char>::eof()) return false;

        if (std::isspace(static_cast<unsigned char>(proximo))) {
            entrada.get();
        } else if (proximo == '#') {
            entrada.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        } else {
            break;
        }
    }

    while (true) {
        const int proximo = entrada.peek();
        if (proximo == std::char_traits<char>::eof() ||
            std::isspace(static_cast<unsigned char>(proximo)) || proximo == '#') {
            break;
        }
        token.push_back(static_cast<char>(entrada.get()));
    }
    return !token.empty();
}

bool converterInteiro(const std::string& token, int& valor) {
    const char* inicio = token.data();
    const char* fim = inicio + token.size();
    const auto resultado = std::from_chars(inicio, fim, valor);
    return resultado.ec == std::errc{} && resultado.ptr == fim;
}

bool calcularTamanho(int largura, int altura, std::size_t& bytes) {
    if (largura <= 0 || altura <= 0) return false;

    const std::size_t w = static_cast<std::size_t>(largura);
    const std::size_t h = static_cast<std::size_t>(altura);
    const std::size_t limite = std::numeric_limits<std::size_t>::max();
    if (w > limite / h) return false;

    const std::size_t pixels = w * h;
    if (pixels > limite / 3) return false;
    bytes = pixels * 3;
    return bytes <= static_cast<std::size_t>(
        std::numeric_limits<std::streamsize>::max());
}

GLubyte normalizarCanal(int valor, int valorMaximo) {
    return static_cast<GLubyte>((valor * 255 + valorMaximo / 2) / valorMaximo);
}
} // namespace

bool carregarPPM(const std::string& caminho, ImagemPPM& imagem) {
    imagem = {};
    auto falhar = [&](const std::string& motivo) {
        std::cerr << "Erro ao carregar PPM '" << caminho << "': " << motivo << '\n';
        imagem = {};
        return false;
    };

    std::ifstream arquivo(caminho, std::ios::binary);
    if (!arquivo) return falhar("arquivo inexistente ou sem permissao de leitura.");

    std::string formato;
    if (!lerToken(arquivo, formato) || (formato != "P6" && formato != "P3")) {
        return falhar("cabecalho invalido; formatos aceitos: P6 e P3.");
    }

    std::string token;
    int largura = 0;
    int altura = 0;
    int valorMaximo = 0;
    if (!lerToken(arquivo, token) || !converterInteiro(token, largura) ||
        !lerToken(arquivo, token) || !converterInteiro(token, altura) ||
        !lerToken(arquivo, token) || !converterInteiro(token, valorMaximo)) {
        return falhar("cabecalho incompleto ou com dimensoes/maxval nao numericos.");
    }
    if (largura <= 0 || altura <= 0) {
        return falhar("largura e altura precisam ser positivas.");
    }
    if (valorMaximo <= 0 || valorMaximo > 255) {
        return falhar("maxval deve estar entre 1 e 255; PPM de 16 bits nao e aceito.");
    }

    std::size_t totalBytes = 0;
    if (!calcularTamanho(largura, altura, totalBytes)) {
        return falhar("dimensoes excedem o tamanho de imagem suportado.");
    }

    try {
        ImagemPPM nova;
        nova.largura = largura;
        nova.altura = altura;
        nova.dados.resize(totalBytes);

        if (formato == "P6") {
            const int separador = arquivo.get();
            if (separador == std::char_traits<char>::eof() ||
                !std::isspace(static_cast<unsigned char>(separador))) {
                return falhar("falta a quebra de linha antes dos pixels P6.");
            }
            // CRLF representa uma única quebra de linha no cabeçalho P6.
            if (separador == '\r' && arquivo.peek() == '\n') arquivo.get();

            arquivo.read(reinterpret_cast<char*>(nova.dados.data()),
                         static_cast<std::streamsize>(totalBytes));
            if (arquivo.gcount() != static_cast<std::streamsize>(totalBytes)) {
                return falhar("dados binarios P6 truncados.");
            }

            for (GLubyte& canal : nova.dados) {
                if (canal > valorMaximo) {
                    return falhar("pixel P6 contem canal maior que maxval.");
                }
                canal = normalizarCanal(canal, valorMaximo);
            }
        } else {
            for (std::size_t i = 0; i < totalBytes; ++i) {
                int valor = 0;
                if (!lerToken(arquivo, token) || !converterInteiro(token, valor)) {
                    return falhar("dados de pixels P3 incompletos ou invalidos.");
                }
                if (valor < 0 || valor > valorMaximo) {
                    return falhar("pixel P3 fora do intervalo [0, maxval].");
                }
                nova.dados[i] = normalizarCanal(valor, valorMaximo);
            }
        }

        imagem = std::move(nova);
    } catch (const std::bad_alloc&) {
        return falhar("memoria insuficiente para a imagem.");
    } catch (const std::length_error&) {
        return falhar("dimensoes excedem a capacidade do vetor.");
    }

    return true;
}

GLuint criarTexturaOpenGL(const ImagemPPM& imagem, GLint wrapS, GLint wrapT) {
    std::size_t bytesEsperados = 0;
    if (!calcularTamanho(imagem.largura, imagem.altura, bytesEsperados) ||
        imagem.dados.size() != bytesEsperados) {
        std::cerr << "Aviso: imagem invalida; textura nao criada.\n";
        return 0;
    }

    GLint tamanhoMaximo = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &tamanhoMaximo);
    if (tamanhoMaximo <= 0 || imagem.largura > tamanhoMaximo ||
        imagem.altura > tamanhoMaximo) {
        std::cerr << "Aviso: textura de " << imagem.largura << 'x' << imagem.altura
                  << " excede o limite GL_MAX_TEXTURE_SIZE (" << tamanhoMaximo
                  << "); usando fallback sem textura.\n";
        return 0;
    }

    GLuint texId = 0;
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glGenTextures(1, &texId);
    if (texId == 0) {
        std::cerr << "Aviso: OpenGL nao criou um identificador de textura.\n";
        return 0;
    }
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
