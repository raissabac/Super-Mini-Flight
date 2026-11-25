# Super Mini Flight — Simulador de Voo

Projeto da disciplina de **Computação Gráfica** (UFS), desenvolvido em **C++17** orientado a objetos com **OpenGL 2.1 (perfil de compatibilidade)**, **GLFW** e **GLU**.

O simulador coloca o usuário na perspectiva em primeira pessoa de um avião capaz de decolar, sobrevoar um planeta esférico em altitude constante (com controle de velocidade e direção) e aterrissar novamente sobre a superfície, com iluminação solar, ciclo dinâmico de dia/noite, Lua e nuvens.

---

## 1. Estrutura do Projeto

```text
Super-Mini-Flight/
├── Makefile             # Automação da compilação (Linux e Windows/MSYS2)
├── README.md            # Orientações de instalação, compilação e uso
└── src/
    ├── main.cpp         # Leitura e validação das entradas e inicialização do simulador
    ├── Vec3.hpp         # Operações vetoriais 3D (norma, escalar, vetorial e rotação de Rodrigues)
    ├── Aviao.hpp/.cpp   # Máquina de estados de voo, movimento sobre a esfera e controles de voo
    ├── Camera.hpp/.cpp  # Projeção em perspectiva e câmera em 1ª pessoa (visão do piloto)
    ├── Planeta.hpp/.cpp # Geometria do planeta na origem (preparado para heightmap na Fase 3)
    ├── Cenario.hpp/.cpp # Sol, iluminação (GL_LIGHT0), Lua, nuvens e transição dia/noite do céu
    └── Simulador.hpp/.cpp # Janela GLFW, callbacks, loop baseado em tempo e renderização
```

---

## 2. Requisitos e Instalação de Dependências

### Linux — Fedora

```bash
sudo dnf install gcc-c++ make glfw-devel mesa-libGL-devel mesa-libGLU-devel
```

### Linux — Debian, Ubuntu e derivados

```bash
sudo apt update
sudo apt install build-essential make libglfw3-dev libgl1-mesa-dev libglu1-mesa-dev pkg-config
```

### Windows 10/11 — MSYS2 (UCRT64)

1. Instale o [MSYS2](https://www.msys2.org/) e abra o terminal **MSYS2 UCRT64**.
2. Atualize os pacotes:
   ```bash
   pacman -Syu
   ```
   *(Se o MSYS2 pedir para fechar o terminal, reabra o **UCRT64** e execute `pacman -Syu` novamente.)*
3. Instale as dependências:
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-pkgconf make
   ```

### Verificação rápida (opcional)

```bash
g++ --version
make --version
pkg-config --modversion glfw3
```

---

## 3. Compilação e Execução

Abra o terminal na pasta raiz do projeto (onde está o `Makefile`).

### Usando o `Makefile` (recomendado)

1. **Compilar:**
   ```bash
   make
   ```
   O `Makefile` compila todos os arquivos de `src/` com `-std=c++17 -Wall -Wextra -Isrc` e gera o executável `simulador` (ou `simulador.exe` no Windows).

2. **Executar:**
   - **Linux:**
     ```bash
     ./simulador
     ```
   - **Windows (MSYS2 UCRT64):**
     ```bash
     ./simulador.exe
     ```

3. **Limpar o executável (para recompilar do zero):**
   ```bash
   make clean
   ```

### Compilação manual (alternativa sem `make`)

- **Linux:**
  ```bash
  g++ -std=c++17 -Wall -Wextra -Isrc src/main.cpp src/Aviao.cpp src/Camera.cpp src/Planeta.cpp src/Cenario.cpp src/Simulador.cpp -o simulador -lglfw -lGLU -lGL
  ```
- **Windows (MSYS2 UCRT64):**
  ```bash
  g++ -std=c++17 -Wall -Wextra -Isrc src/main.cpp src/Aviao.cpp src/Camera.cpp src/Planeta.cpp src/Cenario.cpp src/Simulador.cpp -o simulador.exe -lglfw3 -lglu32 -lopengl32 -lgdi32
  ```

---

## 4. Entradas no Terminal

Ao iniciar `./simulador`, informe no terminal o **raio do planeta** (valor positivo) e as **coordenadas do Sol** (`x y z`):

```text
- Raio do planeta (maior que zero): 10
- Posicao do Sol (x y z, separados por espacos): 40 20 0
```

> - Use ponto (`.`) como separador decimal.
> - Se o Sol for posicionado muito próximo da origem (distância menor ou igual à soma dos raios do planeta e do Sol), o programa exibirá um aviso de possível sobreposição.
> - Após a inicialização, o terminal exibe os **dados iniciais de voo** e registra as mudanças de estado do avião em tempo real.

---

## 5. Controles

| Tecla | Ação | Quando atua |
| :--- | :--- | :--- |
| **`ESPAÇO`** | Decola o avião até a altitude de cruzeiro e inicia o voo | Quando `NoSolo` |
| **`ENTER`** | Inicia a descida até o solo e para o avião | Quando `Voando` |
| **`↑`** (Seta para cima) | Aumenta a velocidade do avião | Quando `Voando` |
| **`↓`** (Seta para baixo) | Diminui a velocidade do avião (até o limite mínimo) | Quando `Voando` |
| **`←`** (Seta esquerda) | Gira o avião para a esquerda (em torno do vetor `up`) | Quando `Voando` |
| **`→`** (Seta direita) | Gira o avião para a direita (em torno do vetor `up`) | Quando `Voando` |
| **`R`** | Alterna entre modo sólido (`GL_FILL`) e malha (*wireframe* / `GL_LINE`) | A qualquer momento |
| **`ESC`** | Fecha o simulador | A qualquer momento |

---

## 6. Resumo da Implementação

- **Planeta e iluminação (`Planeta` / `Cenario`):**
  - O planeta é uma esfera azul centrada em `(0, 0, 0)` com o raio informado na entrada.
  - O Sol é uma esfera amarela com raio igual a `20%` do raio do planeta, na mesma posição da fonte de luz `GL_LIGHT0`.
  - A Lua (raio `15%` do planeta) é posicionada no lado oposto ao Sol (`-posicaoSol`), e 5 nuvens em coordenadas esféricas (altitude `0.08 * R`) auxiliam na percepção de movimento e altura.
  - A cor de fundo do céu transita dinamicamente entre dia e noite conforme o produto escalar entre o vetor `up` do avião e a direção do Sol.
- **Voo sobre o planeta (`Aviao` / `Vec3`):**
  - Máquina de 4 estados: `NoSolo` → `Decolando` → `Voando` → `Aterrissando` → `NoSolo`.
  - Todas as velocidades e altitudes são proporcionais ao raio do planeta (`alturaVoo = 0.20 * R`).
  - O deslocamento mantém o avião sobre a curvatura esférica projetando a nova posição na direção radial (`R + alturaAtual`) e re-ortogonalizando o vetor `front` (Gram-Schmidt).
  - As curvas aplicam a **Fórmula de Rotação de Rodrigues** em torno do vetor `up` local.
- **Câmera e loop principal (`Camera` / `Simulador`):**
  - Câmera em primeira pessoa (`gluLookAt`) posicionada acima do avião e inclinada para baixo em relação à direção `front`, mantendo o horizonte alinhado ao vetor `up` local.
  - Loop principal baseado em `deltaTempo` (com teto de `0.1s` para evitar saltos ao arrastar a janela) e integração dos callbacks do GLFW com POO via `glfwSetWindowUserPointer`.
  - Utiliza OpenGL de compatibilidade (2.1) com `gluSphere`, sem dependências externas além de GLFW, OpenGL e GLU.
