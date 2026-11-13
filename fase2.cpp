// Simulador de voo - Fase 2: planeta e Sol
// Compilar no Fedora:
// g++ -std=c++17 -Wall -Wextra fase2.cpp -o fase2 -lglfw -lGLU -lGL
// Executar: ./fase2

#include <GL/gl.h>
#include <GL/glu.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <iostream>

// Inicializa as variaveis
float raioPlaneta = 1.0f;
float raioSol = 0.2f;
float raioLua = 0.15f;
GLfloat posicaoLua[3] = {-4.0f, -2.0f, 0.0f};

/*                      {x,    y,    z,    w}
Inicializa a posicao do sol mas o w indica o tipo de luz
W = 0 indica que x, y e z sao a direcao da luz
W = 1 indica que x, y e z e o ponto de luz

Valor de w	Posicao efetiva da luz
0.5	(8, 4, 0)
1.0	(4, 2, 0)
2.0	(2, 1, 0)

*/
GLfloat posicaoSol[4] = {4.0f, 2.0f, 0.0f, 1.0f};

// Estado da interface e geometria compartilhada pelas duas esferas.
bool modoMalha = false;
GLUquadric* esfera = nullptr;


enum class EstadoVoo{NoSolo, Decolando, Voando, Aterrissando};
EstadoVoo estadoVoo = EstadoVoo::NoSolo;

// Parametros do aviao
double aviaoX = 0.0, aviaoY = 0.0, aviaoZ = 0.0;
// Pararmetros da direcao
double upX = 0.0, upY = 0.0, upZ = 0.0, frontX = 0.0, frontY = 0.0, frontZ = 0.0;
// Altitude
double alturaAtual=0.0, alturaVoo=0.0, velocidadeVertical=0.0, altitudeNuvem=0.0;
// Parametros da camera, calculados a partir das entradas.
double raioCena = 1.0;

double velocidadeAtual = 0.0;
double velocidadeInicial = 0.0;
double velocidadeMinima = 0.0;
double velocidadeMaxima = 0.0;
double aceleracao = 0.0;
double velocidadeRotacao = 1.0; // rad/s

void inicializacaoAviao(){
    // 1) Posicao inicial do aviao (topo)
    aviaoX=0.0, aviaoY=raioPlaneta, aviaoZ=0.0;
    alturaAtual = 0.0, alturaVoo = 0.20 * raioPlaneta, altitudeNuvem=0.08*raioPlaneta; velocidadeVertical = alturaVoo / 3.0;
    estadoVoo = EstadoVoo::NoSolo;

    velocidadeAtual = 0.0;
    velocidadeInicial = 0.13 * raioPlaneta;
    velocidadeMinima = 0.03 * raioPlaneta;
    velocidadeMaxima = 0.40 * raioPlaneta;
    aceleracao = 0.10 * raioPlaneta;
    velocidadeRotacao = 1.0;
    
    // 2) Vetor com direcao para fora do planeta
    upX=0.0, upY=1.0, upZ=0.0;
    // 3) Vetor com direcao para Z negativo
    frontX=0.0, frontY=0.0, frontZ=-1.0;

    std::cout << "\n- DADOS DE VOO ---------------------------------------" << '\n';
    std::cout << "-- Posicao inicial do aviao ----------------- " << aviaoX << ", " << aviaoY << ", " << aviaoZ << '\n';
    std::cout << "-- Up inicial ------------------------------- " << upX << ", " << upY << ", " << upZ << '\n';
    std::cout << "-- Front inicial ---------------------------- " << frontX << ", " << frontY << ", " << frontZ << '\n';
    std::cout << "-- Altura atual ----------------------------- " << alturaAtual << '\n';std::cout << "-- Altura de voo ---------------------------- " << alturaVoo << '\n';
    std::cout << "-- Velocidade vertical ---------------------- " << velocidadeVertical << '\n';
    std::cout << "-- Estado inicial --------------------------- NoSolo\n";
    std::cout << "- ----------------------------------------------------" << '\n';
}

void prepararCamera()
{
    const double x = posicaoSol[0];
    const double y = posicaoSol[1];
    const double z = posicaoSol[2];
    const double distanciaSol = std::sqrt(x * x + y * y + z * z);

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
    const double nearPlane = std::max(0.001, 0.01*static_cast<double>(raioPlaneta));
    const double farPlane = 20.0*raioCena;


    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(55.0, aspecto, nearPlane, farPlane);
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

    if(tecla==GLFW_KEY_SPACE) if(estadoVoo==EstadoVoo::NoSolo){
        // Se estiver no solo, voa
        estadoVoo=EstadoVoo::Decolando;
        std::cout << "-- Estado ----------------------------------- NoSolo -> Decolando\n";
    }

    if(tecla==GLFW_KEY_ENTER) if(estadoVoo==EstadoVoo::Voando){
        // Se estiver voando, pousa
        estadoVoo=EstadoVoo::Aterrissando;
        std::cout << "-- Estado ----------------------------------- Voando -> Aterrissando\n";
    }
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

void proessamentoControles(GLFWwindow* janela, double deltaTempo)
{
    if(estadoVoo != EstadoVoo::Voando) return;

    if(glfwGetKey(janela, GLFW_KEY_UP) == GLFW_PRESS) {
        velocidadeAtual += aceleracao * deltaTempo;
        velocidadeAtual = std::min(velocidadeAtual, velocidadeMaxima);
    }

    if(glfwGetKey(janela, GLFW_KEY_DOWN) == GLFW_PRESS) {
        velocidadeAtual -= aceleracao * deltaTempo;
        velocidadeAtual = std::max(velocidadeAtual, velocidadeMinima);
    }

    double angulo = 0.0;
    if(glfwGetKey(janela, GLFW_KEY_LEFT) == GLFW_PRESS) angulo += velocidadeRotacao * deltaTempo;
    if(glfwGetKey(janela, GLFW_KEY_RIGHT) == GLFW_PRESS) angulo -= velocidadeRotacao * deltaTempo;
    if(angulo == 0.0) return;

    const double c = std::cos(angulo);
    const double s = std::sin(angulo);

    const double produtoX = upY*frontZ - upZ*frontY, produtoY = upZ*frontX - upX*frontZ, produtoZ = upX*frontY - upY*frontX;

    const double produtoEscalar = upX*frontX + upY*frontY + upZ*frontZ;
    const double novoFrontX = frontX*c + produtoX*s + upX*produtoEscalar*(1.0-c);

    const double novoFrontY = frontY*c + produtoY*s + upY*produtoEscalar*(1.0 - c);

    const double novoFrontZ = frontZ*c + produtoZ*s + upZ*produtoEscalar*(1.0-c);

    const double comprimento = std::sqrt(novoFrontX*novoFrontX +novoFrontY*novoFrontY + novoFrontZ*novoFrontZ
    );

    if (comprimento > 0.000001) {
        frontX = novoFrontX / comprimento, frontY = novoFrontY / comprimento, frontZ = novoFrontZ / comprimento;
    }
}

void moverSobrePlaneta(double deltaTempo)
{
    if (velocidadeAtual <= 0.0) return;

    const double deltaEspaco = velocidadeAtual * deltaTempo;

    const double tempX=aviaoX+frontX*deltaEspaco, tempY=aviaoY+frontY*deltaEspaco, tempZ=aviaoZ+frontZ*deltaEspaco;

    const double compPosicao = std::sqrt(tempX*tempX + tempY*tempY + tempZ*tempZ);

    if (compPosicao <= 0.000001) return;

    const double novoUpX = tempX/compPosicao, novoUpY = tempY/compPosicao, novoUpZ = tempZ/compPosicao;
    const double distanciaCentro = static_cast<double>(raioPlaneta) + alturaAtual;

    aviaoX = novoUpX*distanciaCentro, aviaoY = novoUpY*distanciaCentro, aviaoZ = novoUpZ*distanciaCentro;

    const double componenteRadial=frontX*novoUpX + frontY*novoUpY + frontZ*novoUpZ;

    frontX -= componenteRadial * novoUpX, frontY -= componenteRadial * novoUpY, frontZ -= componenteRadial * novoUpZ;

    const double compFront = std::sqrt(frontX*frontX + frontY*frontY + frontZ*frontZ);

    if (compFront > 0.000001) {
        frontX/=compFront, frontY/=compFront, frontZ /= compFront;
    }

    upX=novoUpX, upY=novoUpY; upZ=novoUpZ;
}

void atualizacaoAviao(double deltaTempo){
    if(estadoVoo==EstadoVoo::Decolando){
        alturaAtual+=velocidadeVertical*deltaTempo;
        if(alturaAtual>=alturaVoo){
            alturaAtual=alturaVoo;
            velocidadeAtual = velocidadeInicial;
            estadoVoo=EstadoVoo::Voando;

            std::cout << "\n-- Altura Atingida ------------------------ " << alturaAtual << "\n";
            std::cout << "\n-- Velocidade Inicial --------------------- " << velocidadeAtual << "\n";
            std::cout << "\n-- Estado --------------------------------- Decolando -> Voando" << "\n";
        }
        const double distanciaAviaoCentro = static_cast<double>(raioPlaneta)+alturaAtual;

        aviaoX=upX*distanciaAviaoCentro, aviaoY=upY*distanciaAviaoCentro, aviaoZ=upZ*distanciaAviaoCentro;
    } else if(estadoVoo==EstadoVoo::Voando) moverSobrePlaneta(deltaTempo);
      else if(estadoVoo==EstadoVoo::Aterrissando) {
        alturaAtual -= velocidadeVertical*deltaTempo;
        velocidadeAtual=std::max(0.0, velocidadeAtual-aceleracao*deltaTempo);

        if(alturaAtual<=0.0){
            alturaAtual=0.0, velocidadeAtual=0.0, estadoVoo=EstadoVoo::NoSolo;

            const double distanciaAviaoCentro = static_cast<double>(raioPlaneta);
            aviaoX=upX*distanciaAviaoCentro, aviaoY=upY*distanciaAviaoCentro, aviaoZ=upZ*distanciaAviaoCentro;
            
            std::cout << "\n-- Estado --------------------------------- Aterrisando -> NoSolo\n";
            std::cout << "\n-- ---------------------------------------- Aviao Parado no Solo\n";
            
            return;
        }

        const double distanciaAviaoCentro = static_cast<double>(raioPlaneta)+alturaAtual;
        aviaoX=upX*distanciaAviaoCentro, aviaoY=upY*distanciaAviaoCentro, aviaoZ=upZ*distanciaAviaoCentro;
        moverSobrePlaneta(deltaTempo);
    
    }
}

void atualizarCeu()
{
    const double solX = static_cast<double>(posicaoSol[0]) - aviaoX, solY = static_cast<double>(posicaoSol[1]) - aviaoY, solZ = static_cast<double>(posicaoSol[2]) - aviaoZ;

    const double comprimentoSol = std::sqrt(solX*solX + solY*solY + solZ*solZ);

    if (comprimentoSol <= 0.000001) {
        glClearColor(0.01f, 0.01f, 0.04f, 1.0f);
        return;
    }

    const double direcaoSolX = solX / comprimentoSol, direcaoSolY = solY / comprimentoSol, direcaoSolZ = solZ / comprimentoSol;

    // Nivel do Sol: positivo dia, negativo noite
    const double nivelSol = upX*direcaoSolX + upY*direcaoSolY + upZ*direcaoSolZ;
    // Transição
    const double fatorDia = std::clamp((nivelSol + 0.15)/0.30,0.0,1.0);

    // Cor Noite
    const double noiteR = 0.005, noiteG = 0.008, noiteB = 0.035;
    // Cor Tarde
    const double diaR = 0.12, diaG = 0.38, diaB = 0.75;

    const double vermelho = noiteR*(1.0-fatorDia) + diaR*fatorDia, verde = noiteG*(1.0-fatorDia) + diaG*fatorDia, azul = noiteB*(1.0-fatorDia) + diaB*fatorDia;

    glClearColor(static_cast<GLfloat>(vermelho), static_cast<GLfloat>(verde), static_cast<GLfloat>(azul), 1.0f);
}

void desenharNuvem(double latitudeGraus, double longitudeGraus, double escala)
{
    constexpr double PI = 3.14159265358979323846;

    const double latitude = latitudeGraus*PI/180.0, longitude=longitudeGraus*PI/180.0;

    // Vetor radial aponta do centro do planeta para a nuvem
    const double normalX = std::cos(latitude)*std::cos(longitude), normalY=std::sin(latitude), normalZ=std::cos(latitude)*std::sin(longitude);
    // Vetor tangente a superfície
    const double tangenteX = -std::sin(longitude), tangenteY = 0.0, tangenteZ = std::cos(longitude);

    // Nuvem acima da superficie e abaixo do avião
    const double altitudeNuvem=0.08*raioPlaneta, distanciaCentro=raioPlaneta+altitudeNuvem;
    const double centroX=normalX*distanciaCentro, centroY=normalY*distanciaCentro, centroZ=normalZ*distanciaCentro;
    const double raioBase = escala*raioPlaneta;

    glPushMatrix();
        glColor3f(0.95f, 0.95f, 1.0f);
        // Meio
        glPushMatrix();
            glTranslated(centroX, centroY, centroZ);
            gluSphere(esfera, raioBase, 16, 12);
        glPopMatrix();
        // Esquerda
        glPushMatrix();
            glTranslated(centroX-tangenteX*raioBase, centroY-tangenteY*raioBase, centroZ-tangenteZ*raioBase);
            gluSphere(esfera, raioBase*0.75, 16, 12);
        glPopMatrix();
        // Direita
        glPushMatrix();
            glTranslated(centroX+tangenteX*raioBase, centroY+tangenteY*raioBase, centroZ+tangenteZ*raioBase);
            gluSphere(esfera, raioBase*0.85, 16, 12);
        glPopMatrix();

    glPopMatrix();
}

void desenhar()
{
    atualizarCeu();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Calcula a altura dos olhos do piloto
    const double alturaOlho = 0.02* static_cast<double>(raioPlaneta);
    // Calcula a posicao da camera acima do aviao
    const double cameraX=aviaoX+upX*alturaOlho, cameraY=aviaoY+upY*alturaOlho, cameraZ=aviaoZ+upZ*alturaOlho;
    const double inclinacao=0.5;
    
    double visaoX=frontX-inclinacao*upX, visaoY=frontY-inclinacao*upY, visaoZ=frontZ-inclinacao*upZ;

    // Normalizando
    const double comprimentoVisao = std::sqrt(visaoX*visaoX + visaoY*visaoY + visaoZ*visaoZ);
    visaoX /= comprimentoVisao, visaoY /= comprimentoVisao, visaoZ /= comprimentoVisao;

    // Calcula o alvo
    const double alvoX=cameraX+visaoX, alvoY=cameraY+visaoY, alvoZ=cameraZ+visaoZ;

    gluLookAt(cameraX, cameraY, cameraZ,
              alvoX, alvoY, alvoZ,
              upX, upY, upZ);

    // Importante: definir a posicao da luz DEPOIS da camera e
    // ANTES de transladar qualquer esfera.
    glLightfv(GL_LIGHT0, GL_POSITION, posicaoSol);

    // Planeta azul, centralizado na origem do sistema cartesiano.
    glColor3f(0.12f, 0.42f, 0.95f);
    gluSphere(esfera, raioPlaneta, 40, 28);

    // Rascunho
    desenharNuvem(70.0, -30.0, 0.035);
    desenharNuvem(55.0, 40.0, 0.045);
    desenharNuvem(20.0, 90.0, 0.040);
    desenharNuvem(-15.0, 150.0, 0.035);
    desenharNuvem(-45.0, -70.0, 0.050);

    // O Sol e' uma esfera amarela na mesma posicao da fonte de luz.
    // Desligamos a iluminacao apenas para desenhar o Sol sempre brilhante.
    glDisable(GL_LIGHTING);
        // SOL
    glPushMatrix();
        glTranslatef(posicaoSol[0], posicaoSol[1], posicaoSol[2]);
        glColor3f(1.0f, 0.9f, 0.08f);
        gluSphere(esfera, raioSol, 24, 16);
    glPopMatrix();

        // LUA
    glPushMatrix();
        glTranslatef(posicaoLua[0], posicaoLua[1], posicaoLua[2]);
        glColor3f(0.75f, 0.78f, 0.85f);
        gluSphere(esfera, raioLua, 24, 16);
    glPopMatrix();

    glEnable(GL_LIGHTING);
}

int main()
{

    // 1) USUARIO INSERE RAIO DO PLANETA; POSICAO DO PLANETA -> (0, 0, 0)
    std::cout << "- Raio do planeta (maior que zero): ";
    if (!(std::cin >> raioPlaneta) || !std::isfinite(raioPlaneta) || raioPlaneta <= 0.0f) {
        std::cerr << "Erro: informe um raio positivo valido.\n";
        return 1;
    }

    inicializacaoAviao();



    // 2) USUARIO INSERE POSICAO DO SOL; RAIO DO SOL -> 20% DO RAIO DO PLANETA
    std::cout << "- Posicao do Sol (x y z, separados por espacos): ";
    if (!(std::cin >> posicaoSol[0] >> posicaoSol[1] >> posicaoSol[2]) ||
        !std::isfinite(posicaoSol[0]) ||
        !std::isfinite(posicaoSol[1]) ||
        !std::isfinite(posicaoSol[2])) {
        std::cerr << "Erro: informe tres coordenadas validas.\n";
        return 1;
    }

    // O raio da representacao visual do Sol e' uma fracao do raio do planeta.
    raioSol = 0.20f * raioPlaneta;
    raioLua = 0.15f * raioPlaneta;

    posicaoLua[0] = -posicaoSol[0], posicaoLua[1] = -posicaoSol[1], posicaoLua[2] = -posicaoSol[2];

    const double distanciaSol = std::sqrt(
        static_cast<double>(posicaoSol[0]) * posicaoSol[0] +
        static_cast<double>(posicaoSol[1]) * posicaoSol[1] +
        static_cast<double>(posicaoSol[2]) * posicaoSol[2]);
    if (distanciaSol <= raioPlaneta + raioSol)
        std::cout << "\nAviso: o Sol toca ou atravessa o planeta; as esferas podem se sobrepor.\n";

    prepararCamera();

    if (!glfwInit()) {
        std::cerr << "Nao foi possivel iniciar o GLFW.\n";
        return 1;
    }

    // Usa OpenGL de compatibilidade, como os exemplos da disciplina.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    GLFWwindow* janela = glfwCreateWindow(1000, 700, "Simulador de voo - Fase 2", nullptr, nullptr);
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

    std::cout << "\n-- Teclas: ESPACO = Decolar | ENTER = Aterrisar | ↑/↓ = Velocidade | ->/<- Rotacionar | R = Alterna Solido/Malha | ESC = Sair\n";

    double lastTime = glfwGetTime();
    while (!glfwWindowShouldClose(janela)) {
        glfwPollEvents();

        const double currentTime = glfwGetTime();
        double deltaTempo = currentTime - lastTime;
        lastTime = currentTime;

        // bug da janela sendo arrastada e o delta ficando muito grande
        deltaTempo = std::min(deltaTempo, 0.1);

        proessamentoControles(janela, deltaTempo);
        atualizacaoAviao(deltaTempo);
        desenhar();
        glfwSwapBuffers(janela);
        
    }

    gluDeleteQuadric(esfera);
    glfwDestroyWindow(janela);
    glfwTerminate();
    return 0;
}
