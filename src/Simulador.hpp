#pragma once

#include <GLFW/glfw3.h>

#include "Aviao.hpp"
#include "Camera.hpp"
#include "Cenario.hpp"
#include "Planeta.hpp"
#include "Vec3.hpp"

class Simulador {
public:
    Simulador(double raioPlaneta, const Vec3& posSol);
    ~Simulador();

    Simulador(const Simulador&) = delete;
    Simulador& operator=(const Simulador&) = delete;

    bool iniciar();
    void executar();

private:
    void processarEntrada(double dt);
    void renderizar();
    void onTecla(int tecla, int acao);
    void onRedimensionar(int largura, int altura);

    static void callbackTecla(GLFWwindow* janela, int tecla, int scancode, int acao, int mods);
    static void callbackRedimensionar(GLFWwindow* janela, int largura, int altura);

    GLFWwindow* janela;
    bool glfwIniciado;
    Planeta planeta;
    Cenario cenario;
    Aviao aviao;
    Camera camera;
    bool modoMalha;
    int larguraFramebuffer;
    int alturaFramebuffer;
};
