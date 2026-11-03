# Super Mini Flight — Simulador de Voo

Primeira etapa do projeto de Computação Gráfica, desenvolvido em C++ com OpenGL (perfil de compatibilidade), GLFW e GLU.

## 1. Requisitos, compilação e execução

### Linux — Debian, Ubuntu e derivados

#### Passo 1 — Atualizar os repositórios

```bash
sudo apt update
```

#### Passo 2 — Instalar as dependências

```bash
sudo apt install build-essential libglfw3-dev libgl1-mesa-dev libglu1-mesa-dev pkg-config
```

#### Passo 3 — Verificar as instalações

Verifique o compilador:

```bash
g++ --version
```

Verifique o GLFW:

```bash
pkg-config --modversion glfw3
```

Verifique se os cabeçalhos necessários estão presentes:

```bash
ls /usr/include/GL/gl.h
ls /usr/include/GL/glu.h
ls /usr/include/GLFW/glfw3.h
```

#### Passo 4 — Compilar

Abra o terminal na pasta que contém `fase1_planeta.cpp` e execute:

```bash
g++ -std=c++17 -Wall -Wextra fase1_planeta.cpp -o fase1_planeta -lglfw -lGLU -lGL
```

#### Passo 5 — Executar

```bash
./fase1_planeta
```

O programa solicitará o raio do planeta e a posição do Sol. Exemplo:

```text
Raio do planeta (maior que zero): 2
Posicao do Sol (x y z, separados por espacos): 6 3 1
```

> Use ponto (`.`) como separador decimal no terminal.

### Windows 10/11 — MSYS2 com MinGW-w64

#### Passo 1 — Instalar o MSYS2

Baixe o instalador pelo [site oficial do MSYS2](https://www.msys2.org/). Após instalar, abra o terminal **MSYS2 UCRT64** pelo menu Iniciar.

#### Passo 2 — Atualizar o sistema

No terminal UCRT64, execute:

```bash
pacman -Syu
```

Se o MSYS2 solicitar que você feche o terminal, reabra o **UCRT64** e repita o comando até concluir a atualização.

#### Passo 3 — Instalar as dependências

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-pkgconf
```

#### Passo 4 — Verificar a instalação

Verifique o compilador:

```bash
g++ --version
```

Verifique o GLFW:

```bash
pkg-config --modversion glfw3
```

Verifique os cabeçalhos:

```bash
ls /ucrt64/include/GL/gl.h
ls /ucrt64/include/GL/glu.h
ls /ucrt64/include/GLFW/glfw3.h
```

#### Passo 5 — Compilar

Abra o terminal **MSYS2 UCRT64** na pasta do arquivo `fase1_planeta.cpp` e execute:

```bash
g++ -std=c++17 -Wall -Wextra fase1_planeta.cpp -o fase1_planeta.exe -lglfw3 -lglu32 -lopengl32 -lgdi32
```

#### Passo 6 — Executar

```bash
./fase1_planeta.exe
```

O programa solicitará o raio do planeta e a posição do Sol, como no Linux.

## 2. Controles

- **R:** alterna entre modo sólido e modo malha (*wireframe*).
- **ESC:** fecha a aplicação.

## 3. Implementação

- O planeta é uma esfera azul centrada em `(0, 0, 0)`, com raio informado na entrada.
- Uma esfera amarela marca a posição `(x, y, z)` do Sol, que também é usada para `GL_LIGHT0`.
- A câmera é enquadrada automaticamente usando `gluLookAt` e `gluPerspective`.
- O modo de renderização alterna entre `GL_FILL` e `GL_LINE` por meio de `glPolygonMode`.
- As esferas são desenhadas com `gluSphere` (GLU); não são necessárias texturas nem arquivos externos.

### Observações

A esfera do Sol é uma representação visual com raio fixado em 20% do raio do planeta. Se a posição fornecida colocar o Sol dentro do planeta, os objetos poderão se sobrepor.

O código utiliza a API de compatibilidade do OpenGL, como nos exemplos da disciplina, e não o perfil *core* moderno.
