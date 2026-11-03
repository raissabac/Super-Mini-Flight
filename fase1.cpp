// Simulador de voo - Fase 1: planeta e Sol
// Compilar no Fedora:
// g++ -std=c++17 -Wall -Wextra fase1.cpp -o fase1 -lglfw -lGLU -lGL
// Executar: ./fase1_planeta

#include <GL/gl.h>
#include <GL/glu.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <iostream>

//o planeta permanece na origem (0, 0, 0).
//representação das esferas (sol e planeta)
float raioPlaneta = 1.0f;
float raioSol = 0.2f;
GLfloat posicaoSol[4] = {4.0f, 2.0f, 0.0f, 1.0f};

// Estado da interface e geometria compartilhada pelas duas esferas.
bool modoMalha = false;
GLUquadric* esfera = nullptr;

// Parametros da camera, calculados a partir das entradas.
double centroX = 0.0, centroY = 0.0, centroZ = 0.0;
double olhoX = 0.0, olhoY = 0.0, olhoZ = 0.0;
double raioCena = 1.0;

void prepararCamera()
{
    const double x = posicaoSol[0];
    const double y = posicaoSol[1];
    const double z = posicaoSol[2];
    const double distanciaSol = std::sqrt(x * x + y * y + z * z);

    // Ponto intermediario entre o planeta e o Sol.
    centroX = x / 2.0;
    centroY = y / 2.0;
    centroZ = z / 2.0;

    // Esfera imaginaria que contem os dois objetos.
    raioCena = distanciaSol / 2.0 + raioPlaneta;
}

void redimensionar(GLFWwindow* janela, int largura, int altura)
{
    (void)janela;
    if (largura <= 0 || altura <= 0)
        return;

    glViewport(0, 0, largura, altura);

    const double aspecto = static_cast<double>(largura) / altura;
    // Enquadra a cena mesmo em janelas mais estreitas.
    const double distanciaCamera = 3.5 * raioCena / std::min(1.0, aspecto);

    // Se o Sol estiver principalmente no eixo Z, olhamos pelo eixo X;
    // caso contrario, olhamos pelo eixo Z. Isso evita sobreposicao frequente.
    if (std::abs(posicaoSol[2]) > std::abs(posicaoSol[0]) &&
        std::abs(posicaoSol[2]) > std::abs(posicaoSol[1])) {
        olhoX = centroX + distanciaCamera;
        olhoY = centroY;
        olhoZ = centroZ;
    } else {
        olhoX = centroX;
        olhoY = centroY;
        olhoZ = centroZ + distanciaCamera;
    }

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(55.0, aspecto, distanciaCamera * 0.1, distanciaCamera * 10.0);
    glMatrixMode(GL_MODELVIEW);
}

void teclaPressionada(GLFWwindow* janela, int tecla, int scancode, int acao, int mods)
{
    (void)scancode;
    (void)mods;

    if (acao != GLFW_PRESS)
        return;

    if (tecla == GLFW_KEY_R) {
        modoMalha = !modoMalha;
        glPolygonMode(GL_FRONT_AND_BACK, modoMalha ? GL_LINE : GL_FILL);
        std::cout << (modoMalha ? "Modo malha\n" : "Modo solido\n");
    }
    if (tecla == GLFW_KEY_ESCAPE)
        glfwSetWindowShouldClose(janela, GLFW_TRUE);
}

bool iniciar()
{
    glClearColor(0.01f, 0.01f, 0.04f, 1.0f); // Fundo escuro (espaco)
    glEnable(GL_DEPTH_TEST);               // Oculta superficies que estao atras
    glShadeModel(GL_SMOOTH);                // Suaviza a iluminacao

    // Iluminacao do planeta.
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    const GLfloat luzAmbiente[] = {0.12f, 0.12f, 0.12f, 1.0f};
    const GLfloat luzDifusa[] = {1.0f, 0.97f, 0.85f, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, luzAmbiente);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, luzDifusa);

    // Geometria esferica da GLU, com normais para calcular a luz.
    esfera = gluNewQuadric();
    if (!esfera)
        return false;
    gluQuadricNormals(esfera, GLU_SMOOTH);
    gluQuadricOrientation(esfera, GLU_OUTSIDE);
    return true;
}

void desenhar()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // A camera observa o ponto intermediario entre o planeta e o Sol.
    gluLookAt(olhoX, olhoY, olhoZ,
              centroX, centroY, centroZ,
              0.0, 1.0, 0.0);

    // Importante: definir a posicao da luz DEPOIS da camera e
    // ANTES de transladar qualquer esfera.
    glLightfv(GL_LIGHT0, GL_POSITION, posicaoSol);

    // Planeta azul, centralizado na origem do sistema cartesiano.
    glColor3f(0.12f, 0.42f, 0.95f);
    gluSphere(esfera, raioPlaneta, 40, 28);

    // O Sol e' uma esfera amarela na mesma posicao da fonte de luz.
    // Desligamos a iluminacao apenas para desenhar o Sol sempre brilhante.
    glDisable(GL_LIGHTING);
    glPushMatrix();
        glTranslatef(posicaoSol[0], posicaoSol[1], posicaoSol[2]);
        glColor3f(1.0f, 0.9f, 0.08f);
        gluSphere(esfera, raioSol, 24, 16);
    glPopMatrix();
    glEnable(GL_LIGHTING);
}

int main()
{
    std::cout << "Raio do planeta (maior que zero): ";
    if (!(std::cin >> raioPlaneta) || !std::isfinite(raioPlaneta) || raioPlaneta <= 0.0f) {
        std::cerr << "Erro: informe um raio positivo valido.\n";
        return 1;
    }

    std::cout << "Posicao do Sol (x y z, separados por espacos): ";
    if (!(std::cin >> posicaoSol[0] >> posicaoSol[1] >> posicaoSol[2]) ||
        !std::isfinite(posicaoSol[0]) ||
        !std::isfinite(posicaoSol[1]) ||
        !std::isfinite(posicaoSol[2])) {
        std::cerr << "Erro: informe tres coordenadas validas.\n";
        return 1;
    }

    // O raio da representacao visual do Sol e' uma fracao do raio do planeta.
    raioSol = 0.20f * raioPlaneta;
    const double distanciaSol = std::sqrt(
        static_cast<double>(posicaoSol[0]) * posicaoSol[0] +
        static_cast<double>(posicaoSol[1]) * posicaoSol[1] +
        static_cast<double>(posicaoSol[2]) * posicaoSol[2]);
    if (distanciaSol <= raioPlaneta + raioSol)
        std::cout << "Aviso: o Sol toca ou atravessa o planeta; as esferas podem se sobrepor.\n";

    prepararCamera();

    if (!glfwInit()) {
        std::cerr << "Nao foi possivel iniciar o GLFW.\n";
        return 1;
    }

    // Usa OpenGL de compatibilidade, como os exemplos da disciplina.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    GLFWwindow* janela = glfwCreateWindow(1000, 700, "Simulador de voo - Fase 1", nullptr, nullptr);
    if (!janela) {
        std::cerr << "Nao foi possivel criar a janela OpenGL.\n";
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(janela);
    glfwSwapInterval(1);
    glfwSetKeyCallback(janela, teclaPressionada);
    glfwSetFramebufferSizeCallback(janela, redimensionar);

    int largura, altura;
    glfwGetFramebufferSize(janela, &largura, &altura);
    redimensionar(janela, largura, altura);

    if (!iniciar()) {
        std::cerr << "Nao foi possivel criar a geometria esferica.\n";
        glfwDestroyWindow(janela);
        glfwTerminate();
        return 1;
    }

    std::cout << "Teclas: R = solido/malha | ESC = sair\n";
    while (!glfwWindowShouldClose(janela)) {
        desenhar();
        glfwSwapBuffers(janela);
        glfwPollEvents();
    }

    gluDeleteQuadric(esfera);
    glfwDestroyWindow(janela);
    glfwTerminate();
    return 0;
}
