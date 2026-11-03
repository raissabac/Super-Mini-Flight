# Super Mini Flight - Simulador de voo
Primeira etapa do projeto de Computação Gráfica, em C++ com OpenGL de compatibilidade, GLFW e GLU, no estilo dos exemplos da professora.

## 1 - Requisitos

### **Linux - Debian, Ubuntu e derivados**
    Passo 1 : Atualizar os repositórios

    ```bash
    sudo apt update
    ```
    Passo 2 : instalar as dependências

    ```bash
    sudo apt install build-essential libglfw3-dev libgl1-mesa-dev libglu1-mesa-dev pkg-config
    ```
    Passo 3 : Verificar instalações
    - Verificando do compilador

        ```bash
        g++ --version
        ```
    - Verificando o GLFW

        ```bash
        pkg-config --modversion glfw3
        ```
    - Verificando se os arquivos necessários estão presentes

        ```bash
        ls /usr/include/GL/gl.h
        ls /usr/include/GL/glu.h
        ls /usr/include/GLFW/glfw3.h
        ```
    Passo 4 : Compilar
    abra o terminal e execute:

    ```bash
    g++ -std=c++17 -Wall -Wextra fase1_planeta.cpp -o fase1_planeta -lglfw -lGLU -lGL
    ```
    Passo 5 : Executar

    ```bash
    ./fase1
    ```
    O programa vai solicitar os valores de entrada do planeta e do sol.
    Exemplo:
            text Raio do planeta (maior que zero): 2 Posicao do Sol (x y z, separados por espacos): 6 3 1

            Use ponto (.) como separador decimal no terminal.

### **Windows 10/11 - MSYS2 com MinGW-w64**
    Passo 1 : Instalar o MSYS2
        Instalar o programa pelo site: 
        [text](https://www.msys2.org/)
        Instale o programa e abra o terminal MSYS2 UCRT64, acessível pelo menu Iniciar.
     
    Passo 2 : Atualizar o sistema 
        No terminal UCRT64:

        ```bash
        pacman -Syu
        ```

    Passo 3 : Instalar as dependências

        ```bash
        pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-pkgconf
        ```

    Passo 4 : Verificar a instalação

        ```bash
        g++ --version
        ```

        ```bash
        pkg-config --modversion glfw3
        ```
        verificar os cabeçalhos:

        ```bash
        ls /ucrt64/include/GL/gl.h
        ls /ucrt64/include/GL/glu.h
        ls /ucrt64/include/GLFW/glfw3.h
        ```

    Passo 5 : Compilar

        ```bash
        g++ -std=c++17 -Wall -Wextra fase1_planeta.cpp -o fase1_planeta.exe -lglfw3 -lglu32 -lopengl32 -lgdi32
        ```

    Passo 6 : Executar
        

## Controles
R: alterna entre modo sólido e modo malha (wireframe).
ESC: fecha a aplicação.

## Implementação
O planeta é uma esfera azul centrada em (0, 0, 0) com raio informado na entrada.
Uma esfera amarela marca a posição (x, y, z) do Sol, que também é usada para GL_LIGHT0.
A câmera é enquadrada automaticamente usando gluLookAt e gluPerspective.
O modo de renderização troca entre GL_FILL e GL_LINE com glPolygonMode.
As esferas são desenhadas com gluSphere (GLU); não são necessárias texturas ou arquivos externos.
Observações: a esfera do Sol é uma representação visual, com raio fixado em 20% do raio do planeta. Se a posição fornecida colocar o Sol dentro do planeta, os objetos poderão se sobrepor. O código usa a API de compatibilidade do OpenGL, compatível com os exemplos da disciplina, não o perfil core moderno.