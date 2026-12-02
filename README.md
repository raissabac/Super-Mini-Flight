# Super Mini Flight — Simulador de Voo

Projeto da disciplina de **Computação Gráfica** (UFS), desenvolvido em **C++17** orientado a objetos com **OpenGL 2.1 (perfil de compatibilidade)**, **GLFW** e **GLU**.

O simulador coloca o usuário na perspectiva em primeira pessoa de um avião capaz de decolar, sobrevoar um planeta esférico em altitude constante (com controle de velocidade e direção) e aterrissar novamente sobre a superfície. A cena inclui relevo, iluminação, Sol, Lua, nuvens e efeitos atmosféricos. O ciclo de movimento do Sol começa desligado: nesse estado ele permanece nas coordenadas informadas; a tecla `T` liga ou desliga o ciclo.

---

## 1. Estrutura do Projeto

```text
Super-Mini-Flight/
├── Makefile             # Automação da compilação (Linux e Windows/MSYS2)
├── README.md            # Orientações de instalação, compilação e uso
├── assets/
│   ├── planeta_cor.ppm
│   ├── planeta_relevo.ppm
│   └── sol_cor.ppm
├── src/
│   ├── main.cpp             # Entradas, validação e início do programa
│   ├── Vec3.hpp             # Operações com vetores 3D
│   ├── Aviao.hpp/.cpp       # Estados e movimento do avião sobre o terreno
│   ├── Camera.hpp/.cpp      # Projeção e visão em primeira pessoa
│   ├── Planeta.hpp/.cpp     # Malha, textura de cor e amostragem do relevo
│   ├── MapaAltura.hpp/.cpp  # Leitura CPU e amostragem bilinear do heightmap
│   ├── Textura.hpp/.cpp     # Leitura PPM e criação de texturas OpenGL
│   ├── Cenario.hpp/.cpp     # Ciclo solar, iluminação, Lua, cúpula do céu e estrelas
│   ├── Nuvens.hpp/.cpp      # Nuvens procedurais em sprites com transparência
│   ├── Minimapa.hpp/.cpp    # Mapa e marcadores em sobreposição 2D
│   └── Simulador.hpp/.cpp   # Janela GLFW, controles e renderização
└── tools/
    ├── gerar_assets_planeta.py
    └── gerar_assets_teste.py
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
  g++ -std=c++17 -Wall -Wextra -Isrc src/main.cpp src/Aviao.cpp src/Camera.cpp src/Planeta.cpp src/MapaAltura.cpp src/Cenario.cpp src/Nuvens.cpp src/Minimapa.cpp src/Textura.cpp src/Simulador.cpp -o simulador -lglfw -lGLU -lGL
  ```
- **Windows (MSYS2 UCRT64):**
  ```bash
  g++ -std=c++17 -Wall -Wextra -Isrc src/main.cpp src/Aviao.cpp src/Camera.cpp src/Planeta.cpp src/MapaAltura.cpp src/Cenario.cpp src/Nuvens.cpp src/Minimapa.cpp src/Textura.cpp src/Simulador.cpp -o simulador.exe -lglfw3 -lglu32 -lopengl32 -lgdi32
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
| **`T`** | Liga/desliga o ciclo de movimento do Sol e da Lua | A qualquer momento |
| **`-`** | Reduz pela metade a velocidade do ciclo (mínimo `0,25×`) | A qualquer momento |
| **`+`** | Duplica a velocidade do ciclo (máximo `16×`) | A qualquer momento |
| **`M`** | Mostra/oculta o minimapa no canto inferior esquerdo | A qualquer momento |
| **`ESC`** | Fecha o simulador | A qualquer momento |

---

## 6. Texturas e mapa de relevo

Os três arquivos atuais são imagens PPM P6 RGB de 8 bits, com 1024×512 pixels:

- `assets/planeta_cor.ppm`: cor do planeta, mapeada em longitude e latitude.
- `assets/planeta_relevo.ppm`: canal vermelho usado como altura; o valor normalizado desloca cada vértice radialmente. O mapa é lido e amostrado na CPU.
- `assets/sol_cor.ppm`: imagem de cor do Sol.

O carregador aceita P6 e P3, mas rejeita `maxval` acima de 255. Para substituir uma imagem, mantenha o nome do arquivo correspondente e use uma imagem equiretangular 2:1 em PPM P6 de 8 bits. Exemplo com ImageMagick:

```bash
magick entrada.jpg -resize 2048x1024! -depth 8 ppm:assets/planeta_cor.ppm
```

Repita o comando com o nome desejado (`planeta_relevo.ppm` ou `sol_cor.ppm`). Para planeta e relevo, recomenda-se até 2048×1024 para cor e aproximadamente 1024×512 para relevo. Texturas maiores que `GL_MAX_TEXTURE_SIZE` da placa são recusadas com aviso. Se uma imagem estiver ausente, inválida ou grande demais, o simulador continua: planeta azul sem textura de cor, planeta liso sem heightmap ou Sol amarelo sem textura.

O script `python tools/gerar_assets_teste.py` recria os três assets de teste; ele usa apenas a biblioteca padrão do Python e sobrescreve os arquivos dentro de `assets/`.

## 7. Resumo da Implementação

- **Planeta e cenário (`Planeta` / `Cenario`):**
  - O planeta fica na origem e usa uma malha própria de latitude/longitude, com textura de cor e relevo radial consultado pelo `MapaAltura`. Sem os arquivos, usa cor azul ou superfície lisa como fallback.
  - O Sol começa nas coordenadas informadas, tem raio `0,20 * R` e coincide com a posição da fonte `GL_LIGHT0`. Com `T`, ele gira em torno de um eixo perpendicular à posição inicial; a Lua fica na mesma distância radial, deriva de fase e inclina sua órbita em 7°.
  - A iluminação difusa do Sol e o ambiente variam com a elevação solar vista pelo avião. `GL_LIGHT1` fornece luar posicional; a Lua recebe a luz solar com um ambiente reduzido para mostrar suas fases. O disco solar usa `GL_MODULATE` para mudar de cor perto do horizonte.
  - Uma cúpula de 32 × 16 segmentos calcula cores por vértice para criar o gradiente do céu e o brilho alaranjado do crepúsculo. A névoa `GL_EXP2` usa a cor do horizonte; o céu, os astros e as estrelas são desenhados sem névoa.
  - Há `NUM_ESTRELAS` pontos gerados uma vez com semente fixa. Eles ficam a `FATOR_RAIO_ESTRELAS * raioCena`, giram com o ciclo solar e seu brilho diminui no dia e durante o crepúsculo.
- **Nuvens (`Nuvens`):**
  - São 40 aglomerados gerados com semente fixa, cada um com 6 a 10 puffs maiores, parcialmente sobrepostos e com orientação variada. A textura RGBA de 64 × 64 e o alfa-base moderado suavizam as bordas e a sobreposição.
  - Os puffs são billboards orientados pelos vetores da câmera, ordenados do mais distante para o mais próximo e misturados com `GL_BLEND`. A camada deriva em torno do eixo Y; sua altitude deixa folga para o relevo e para o avião.
  - A cor é calculada por puff com base na direção local do Sol, com tons noturnos, de dia, de crepúsculo e do luar. As nuvens continuam sujeitas à névoa.
- **Voo sobre o planeta (`Aviao` / `Vec3`):**
  - Máquina de quatro estados: `NoSolo` → `Decolando` → `Voando` → `Aterrissando` → `NoSolo`.
  - A altura de cruzeiro é `0,20 * R`; as velocidades e a aceleração também são proporcionais ao raio do planeta.
  - A posição acompanha a curvatura e o terreno pela fórmula `up * (R + alturaDoTerreno + alturaAtual)`. Durante o movimento, `front` é re-ortogonalizado com Gram-Schmidt.
  - As curvas usam a **Fórmula de Rotação de Rodrigues** em torno do vetor `up` local.
- **Câmera e loop principal (`Camera` / `Simulador`):**
  - A câmera em primeira pessoa usa `gluLookAt`, fica ligeiramente acima do avião e olha inclinada para baixo, mantendo o horizonte alinhado ao vetor `up`.
  - O campo de visão parte de `FOV_BASE` e abre até `FOV_EXTRA` graus adicionais com a aceleração, usando suavização `FATOR_SUAVIZACAO_FOV`; `FRACAO_CRUZEIRO_INICIAL` mantém o FOV original na velocidade de cruzeiro inicial.
  - O título da janela é atualizado quatro vezes por segundo com estado, altura sobre o terreno, velocidade, FPS, elevação do Sol e fração iluminada da Lua. O FPS pode ficar limitado pela sincronização vertical ativada por `glfwSwapInterval(1)`.
  - `M` alterna o minimapa: textura equiretangular do planeta (ou grade cinza quando a textura falha), linha do terminador e marcadores do avião, Sol e Lua. O desenho usa uma projeção ortográfica 2D e restaura o estado do OpenGL.
  - O loop processa eventos, limita `deltaTempo` a `0,1 s`, atualiza avião e ciclo e desenha cúpula, estrelas, astros, planeta, nuvens e minimapa nessa ordem. Callbacks do GLFW acessam o simulador por `glfwSetWindowUserPointer`.
  - O projeto usa OpenGL 2.1 no pipeline fixo, vertex arrays do cliente para a malha e GLU para as esferas do cenário; as dependências gráficas são GLFW, OpenGL e GLU.
- **Entrada e recursos (`main` / `Textura` / `MapaAltura`):**
  - O raio e a posição do Sol podem ser digitados no terminal ou passados como argumentos; valores inválidos são rejeitados com mensagem de uso.
  - As imagens PPM alimentam as texturas do planeta e do Sol. O mapa de altura permanece na CPU, usa interpolação bilinear e fornece o relevo tanto à malha quanto ao piloto automático.
