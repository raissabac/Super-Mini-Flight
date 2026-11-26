#pragma once

#include <GL/gl.h>
#include <string>
#include <vector>

struct ImagemPPM {
    int largura = 0;
    int altura = 0;
    std::vector<GLubyte> dados; // RGB (3 bytes por pixel)
};

bool carregarPPM(const std::string& caminho, ImagemPPM& imagem);

GLuint criarTexturaOpenGL(
    const ImagemPPM& imagem,
    GLint wrapS = GL_REPEAT,
    GLint wrapT = GL_CLAMP);