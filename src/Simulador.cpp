#include "Simulador.hpp"

#include <GL/gl.h>
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <iostream>

namespace {
const char* nomeEstadoVoo(EstadoVoo estado) {
    switch (estado) {
        case EstadoVoo::NoSolo: return "No solo";
        case EstadoVoo::Decolando: return "Decolando";
        case EstadoVoo::Voando: return "Voando";
        case EstadoVoo::Aterrissando: return "Aterrissando";
    }
    return "Desconhecido";
}
} // namespace

Simulador::Simulador(double raioPlaneta, const Vec3& posSol)
    : janela(nullptr),
      glfwIniciado(false),
      planeta(raioPlaneta),
      cenario(raioPlaneta, posSol, planeta.getAlturaMaxima()),
      aviao(raioPlaneta),
      camera(),
      modoMalha(false),
      larguraFramebuffer(0),
      alturaFramebuffer(0) {}

Simulador::~Simulador() {
    if (janela) {
        glfwDestroyWindow(janela);
    }
    if (glfwIniciado) {
        glfwTerminate();
    }
}

bool Simulador::iniciar() {
    if (!glfwInit()) {
        std::cerr << "Nao foi possivel iniciar o GLFW.\n";
        return false;
    }
    glfwIniciado = true;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

    janela = glfwCreateWindow(1000, 700, "Simulador de voo - Fase 3", nullptr, nullptr);
    if (!janela) {
        std::cerr << "Nao foi possivel criar a janela OpenGL.\n";
        return false;
    }

    glfwMakeContextCurrent(janela);
    glfwSwapInterval(1);

    glfwSetWindowUserPointer(janela, this);
    glfwSetKeyCallback(janela, callbackTecla);
    glfwSetFramebufferSizeCallback(janela, callbackRedimensionar);

    int largura = 0, altura = 0;
    glfwGetFramebufferSize(janela, &largura, &altura);
    onRedimensionar(largura, altura);

    glClearColor(0.01f, 0.01f, 0.04f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    const GLfloat luzAmbiente[] = {0.18f, 0.18f, 0.18f, 1.0f};
    const GLfloat luzDifusa[]   = {1.0f, 0.97f, 0.85f, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, luzAmbiente);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, luzDifusa);

    if (!planeta.iniciar() || !cenario.iniciar()) {
        std::cerr << "Nao foi possivel criar a geometria esferica.\n";
        return false;
    }

    return true;
}

void Simulador::executar() {
    std::cout << "\n-- Teclas: ESPACO = Decolar | ENTER = Aterrissar | ↑/↓ = Velocidade "
              << "| <-/-> = Rotacionar | R = Alterna Solido/Malha | ESC = Sair\n";

    double lastTime = glfwGetTime();
    double tempoAcumuladoHud = 0.0;
    unsigned int quadrosAcumulados = 0;
    while (!glfwWindowShouldClose(janela)) {
        glfwPollEvents();

        const double currentTime = glfwGetTime();
        const double tempoQuadro = std::max(0.0, currentTime - lastTime);
        lastTime = currentTime;
        const double deltaTempo = std::min(tempoQuadro, 0.1);

        processarEntrada(deltaTempo);
        aviao.atualizar(deltaTempo, planeta);
        camera.atualizarFov(aviao.getFracaoVelocidade(), deltaTempo);
        camera.configurarProjecao(larguraFramebuffer,
                                  alturaFramebuffer,
                                  planeta.getRaio(),
                                  cenario.getRaioCena());
        renderizar();
        glfwSwapBuffers(janela);

        tempoAcumuladoHud += tempoQuadro;
        ++quadrosAcumulados;
        if (tempoAcumuladoHud >= 0.25) {
            const double quadrosPorSegundo =
                tempoAcumuladoHud > 0.0 ? quadrosAcumulados / tempoAcumuladoHud : 0.0;
            char titulo[160];
            int tamanho = std::snprintf(
                titulo, sizeof(titulo),
                "Simulador de voo - Fase 3 | %s | Alt %.2f | Vel %.2f | %.0f FPS",
                nomeEstadoVoo(aviao.getEstado()), aviao.getAlturaAtual(),
                aviao.getVelocidadeAtual(), quadrosPorSegundo);

            // A forma cientifica de reserva evita truncar valores numericos extremos.
            if (tamanho < 0 || static_cast<std::size_t>(tamanho) >= sizeof(titulo)) {
                tamanho = std::snprintf(
                    titulo, sizeof(titulo),
                    "Simulador de voo - Fase 3 | %s | Alt %.4g | Vel %.4g | %.3g FPS",
                    nomeEstadoVoo(aviao.getEstado()), aviao.getAlturaAtual(),
                    aviao.getVelocidadeAtual(), quadrosPorSegundo);
            }
            if (tamanho >= 0 && static_cast<std::size_t>(tamanho) < sizeof(titulo)) {
                glfwSetWindowTitle(janela, titulo);
            } else {
                glfwSetWindowTitle(janela, "Simulador de voo - Fase 3");
            }

            tempoAcumuladoHud = 0.0;
            quadrosAcumulados = 0;
        }
    }
}

void Simulador::processarEntrada(double dt) {
    if (glfwGetKey(janela, GLFW_KEY_UP) == GLFW_PRESS) {
        aviao.acelerar(dt);
    }
    if (glfwGetKey(janela, GLFW_KEY_DOWN) == GLFW_PRESS) {
        aviao.desacelerar(dt);
    }

    double direcao = 0.0;
    if (glfwGetKey(janela, GLFW_KEY_LEFT) == GLFW_PRESS)  direcao += 1.0;
    if (glfwGetKey(janela, GLFW_KEY_RIGHT) == GLFW_PRESS) direcao -= 1.0;

    if (direcao != 0.0) {
        aviao.girar(direcao, dt);
    }
}

void Simulador::renderizar() {
    cenario.atualizarCeu(aviao);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    camera.aplicarVisaoPiloto(aviao, planeta.getRaio());
    cenario.aplicarLuzSol();

    planeta.desenhar();
    cenario.desenharNuvens(glfwGetTime());
    cenario.desenharAstros();
    cenario.desenharEstrelas();
}

void Simulador::onTecla(int tecla, int acao) {
    if (acao != GLFW_PRESS) return;

    if (tecla == GLFW_KEY_R) {
        modoMalha = !modoMalha;
        glPolygonMode(GL_FRONT_AND_BACK, modoMalha ? GL_LINE : GL_FILL);
        std::cout << (modoMalha ? "Modo malha\n" : "Modo solido\n");
    } else if (tecla == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(janela, GLFW_TRUE);
    } else if (tecla == GLFW_KEY_SPACE) {
        aviao.decolar();
    } else if (tecla == GLFW_KEY_ENTER) {
        aviao.aterrissar();
    }
}

void Simulador::onRedimensionar(int largura, int altura) {
    larguraFramebuffer = largura;
    alturaFramebuffer = altura;
    camera.configurarProjecao(largura, altura, planeta.getRaio(), cenario.getRaioCena());
}

void Simulador::callbackTecla(GLFWwindow* janela, int tecla, int scancode, int acao, int mods) {
    (void)scancode;
    (void)mods;
    auto* simulador = static_cast<Simulador*>(glfwGetWindowUserPointer(janela));
    if (simulador) {
        simulador->onTecla(tecla, acao);
    }
}

void Simulador::callbackRedimensionar(GLFWwindow* janela, int largura, int altura) {
    auto* simulador = static_cast<Simulador*>(glfwGetWindowUserPointer(janela));
    if (simulador) {
        simulador->onRedimensionar(largura, altura);
    }
}
