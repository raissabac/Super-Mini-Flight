#include "Simulador.hpp"

#include <GL/gl.h>
#include <algorithm>
#include <iostream>

Simulador::Simulador(double raioPlaneta, const Vec3& posSol)
    : janela(nullptr),
      glfwIniciado(false),
      planeta(raioPlaneta),
      cenario(raioPlaneta, posSol, planeta.getAlturaMaxima()),
      aviao(raioPlaneta),
      camera(),
      modoMalha(false) {}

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
    while (!glfwWindowShouldClose(janela)) {
        glfwPollEvents();

        const double currentTime = glfwGetTime();
        double deltaTempo = currentTime - lastTime;
        lastTime = currentTime;
        deltaTempo = std::min(deltaTempo, 0.1);

        processarEntrada(deltaTempo);
        aviao.atualizar(deltaTempo, planeta);
        renderizar();
        glfwSwapBuffers(janela);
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
    cenario.desenharNuvens();
    cenario.desenharAstros();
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
