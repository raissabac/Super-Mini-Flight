#pragma once

#include <GLFW/glfw3.h>

#include "Aviao.hpp"
#include "Camera.hpp"
#include "Cenario.hpp"
#include "Minimapa.hpp"
#include "Nuvens.hpp"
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
    void onCaractere(unsigned int caractere);
    void onRedimensionar(int largura, int altura);

    static void callbackTecla(GLFWwindow* janela, int tecla, int scancode, int acao, int mods);
    static void callbackCaractere(GLFWwindow* janela, unsigned int caractere);
    static void callbackRedimensionar(GLFWwindow* janela, int largura, int altura);

    GLFWwindow* janela;
    bool glfwIniciado;
    Planeta planeta;
    Cenario cenario;
    Aviao aviao;
    Nuvens nuvens;
    Camera camera;
    Minimapa minimapa;
    bool modoMalha;
    bool minimapaLigado;
    int larguraFramebuffer;
    int alturaFramebuffer;
};
