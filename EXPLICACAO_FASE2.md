# Guia Completo da Fase 2 (`fase2.cpp`) — Super Mini Flight

Este documento explica em detalhes tudo o que foi implementado em [`fase2.cpp`](fase2.cpp), como ele se conecta com o que você fez em [`fase1.cpp`](fase1.cpp) e o passo a passo completo para compilar, executar e testar o simulador.

---

## 1. Como a `fase2.cpp` se junta com a `fase1.cpp`?

### Relação entre os arquivos
A primeira coisa importante é entender a organização do projeto: **`fase2.cpp` não importa nem linka com `fase1.cpp`**. Cada arquivo tem sua própria função `main()` e gera um executável independente (`./fase1` e `./fase2`), ambos gerenciados pelo [`Makefile`](Makefile).

Na prática, a Fase 2 foi construída **copiando toda a base da `fase1.cpp` e evoluindo em cima dela**:

- **O que foi aproveitado diretamente da sua `fase1.cpp`:**
  - As mesmas bibliotecas: OpenGL 2.1 (perfil de compatibilidade), GLU (`GLUquadric` / `gluSphere`) e GLFW.
  - Entrada de dados no terminal: raio do planeta (`raioPlaneta`) e posição do Sol (`posicaoSol`), com as mesmas validações e o mesmo aviso de sobreposição.
  - Planeta azul centrado na origem `(0, 0, 0)` desenhado com `gluSphere(esfera, raioPlaneta, 40, 28)`.
  - Sol amarelo com raio `0.20 * raioPlaneta`, usado como posição da fonte de luz `GL_LIGHT0` (definida **depois** do `gluLookAt` e **antes** das translações) e desenhado com `GL_LIGHTING` desativado temporariamente para ficar sempre brilhante.
  - Configuração de iluminação e OpenGL em `iniciar()` **idêntica** à Fase 1 (`GL_DEPTH_TEST`, `GL_SMOOTH`, `GL_LIGHTING`, `GL_LIGHT0`, `GL_COLOR_MATERIAL`, luz ambiente `{0.12, 0.12, 0.12}` e difusa `{1.0, 0.97, 0.85}`).
  - Controles básicos preservados: tecla `R` (alternar sólido/malha) e `ESC` (fechar).

- **O que mudou ou foi adicionado na evolução para a `fase2.cpp`:**

| Aspecto | `fase1.cpp` | `fase2.cpp` |
| :--- | :--- | :--- |
| **Câmera** | Externa e fixa, olhando para o ponto médio entre o planeta e o Sol (`centroX/Y/Z`, `olhoX/Y/Z`). | **Primeira pessoa (visão do piloto)**, acompanhando a posição e orientação do avião sobre o planeta em tempo real. |
| **Loop principal** | Estático (`desenhar` → `SwapBuffers` → `PollEvents`). | **Loop baseado em tempo (`deltaTempo`)**, atualizando controles contínuos e física do avião a cada frame. |
| **Movimentação** | Não existe avião nem movimento. | Avião com **máquina de estados** (`NoSolo`, `Decolando`, `Voando`, `Aterrissando`) que contorna a esfera do planeta. |
| **Céu / Fundo** | Fixo em azul bem escuro (espaço) no `iniciar()`. | **Dinâmico (`atualizarCeu`)**: alterna suavemente entre dia, crepúsculo e noite conforme a posição do avião em relação ao Sol. |
| **Elementos da cena** | Planeta e Sol. | Planeta, Sol, **Lua** (oposta ao Sol) e **5 nuvens** em coordenadas esféricas. |
| **Controles** | `R`, `ESC`. | `R`, `ESC`, **`ESPAÇO`** (decolar), **`ENTER`** (aterrissar), **`↑`/`↓`** (velocidade), **`←`/`→`** (girar). |

---

## 2. Tudo o que foi feito na `fase2.cpp` (Explicação Detalhada)

### 2.1. Variáveis Globais e Sistema de Referência do Avião (linhas 15–55)

Na Fase 1 você precisava apenas das esferas e da câmera fixa. Na Fase 2, o avião precisa saber **onde está**, **para onde está apontando** e **qual é a direção "para cima" naquele ponto da esfera**.

1. **Posição e vetores locais do avião:**
   - `(aviaoX, aviaoY, aviaoZ)`: posição 3D atual do avião no mundo.
   - `up = (upX, upY, upZ)`: vetor unitário **radial**, apontando do centro do planeta `(0, 0, 0)` para fora. Representa o "para cima" local do avião.
   - `front = (frontX, frontY, frontZ)`: vetor unitário **tangente** à superfície do planeta (sempre perpendicular a `up`). Representa a direção do nariz do avião.

2. **Parâmetros proporcionais ao `raioPlaneta`:**
   Em vez de usar valores fixos, quase todas as medidas de voo são calculadas como porcentagens de `raioPlaneta` dentro de `inicializacaoAviao()`. Isso garante que o voo funcione com a mesma sensação de escala, tanto se o usuário digitar raio `1` quanto raio `50`:
   - `alturaVoo = 0.20 * raioPlaneta` (altitude de cruzeiro)
   - `altitudeNuvem = 0.08 * raioPlaneta` (nuvens ficam entre o chão e a altitude de cruzeiro)
   - `velocidadeVertical = alturaVoo / 3.0` (decolagem e aterrissagem duram cerca de **3 segundos**)
   - `velocidadeInicial = 0.13 * raioPlaneta`
   - `velocidadeMinima = 0.03 * raioPlaneta`
   - `velocidadeMaxima = 0.40 * raioPlaneta`
   - `aceleracao = 0.10 * raioPlaneta`
   - `velocidadeRotacao = 1.0` rad/s (~57,3° por segundo)

3. **Lua e coordenada homogênea `w` do Sol:**
   - Foram adicionados `raioLua = 0.15f * raioPlaneta` e `posicaoLua[3]`.
   - Há também um comentário didático (linhas 20–30) explicando o 4º componente `w` de `posicaoSol[4] = {x, y, z, 1.0f}`: no OpenGL legado, `w = 0` cria luz direcional (no infinito), enquanto `w = 1` cria uma fonte de luz pontual exatamente na coordenada `(x, y, z)`.

---

### 2.2. Inicialização do Avião — `inicializacaoAviao()` (linhas 57–83)

Chamada logo depois que o usuário digita `raioPlaneta`:
- Coloca o avião no **polo norte** do planeta: `(0, raioPlaneta, 0)` com `alturaAtual = 0.0` e estado `EstadoVoo::NoSolo`.
- Define a orientação inicial:
  - `up = (0, 1, 0)` (apontando para +Y, para fora do polo norte).
  - `front = (0, 0, -1)` (apontando para -Z, tangente ao polo norte).
- Imprime no terminal um bloco formatado (`- DADOS DE VOO -`) mostrando os valores iniciais calculados.

---

### 2.3. Máquina de Estados do Voo (`EstadoVoo`)

O comportamento do avião é controlado por uma máquina de 4 estados:

```mermaid
stateDiagram-v2
    [*] --> NoSolo : inicializacaoAviao()
    NoSolo --> Decolando : Tecla ESPAÇO
    Decolando --> Voando : alturaAtual >= alturaVoo
    Voando --> Aterrissando : Tecla ENTER
    Aterrissando --> NoSolo : alturaAtual <= 0.0
```

- **`NoSolo`**: avião parado na superfície do planeta (`velocidadeAtual = 0`, `alturaAtual = 0`). Só responde à tecla `ESPAÇO`.
- **`Decolando`**: sobe verticalmente na direção `up` até atingir `alturaVoo`. Ao chegar, recebe `velocidadeAtual = velocidadeInicial` e passa automaticamente para `Voando`.
- **`Voando`**: voa continuamente ao redor do planeta na altitude `alturaVoo`. É o **único estado** em que as setas (`↑`, `↓`, `←`, `→`) funcionam. Responde à tecla `ENTER` para iniciar o pouso.
- **`Aterrissando`**: diminui a altitude e desacelera progressivamente **enquanto ainda se move para frente** (simulando uma descida em rampa). Ao tocar o solo (`alturaAtual <= 0.0`), zera a velocidade e volta para `NoSolo`.

---

### 2.4. Controles: Eventos Discretos vs. Contínuos

A Fase 2 separa os comandos em dois mecanismos do GLFW:

1. **Eventos discretos (um toque = uma ação) em `teclaPressionada()` (linhas 115–142):**
   Usa o callback `glfwSetKeyCallback` (só dispara quando `acao == GLFW_PRESS`):
   - `R`: alterna modo sólido / malha.
   - `ESC`: fecha a janela.
   - `ESPAÇO`: se `NoSolo`, muda para `Decolando`.
   - `ENTER`: se `Voando`, muda para `Aterrissando`.

2. **Controles contínuos (segurar a tecla) em `proessamentoControles()` (linhas 170–207):**
   Chamada em todos os frames dentro do `while`, usando `glfwGetKey(...) == GLFW_PRESS` multiplicado por `deltaTempo` (para que a velocidade de giro e aceleração seja independente do FPS):
   - Ignora tudo se `estadoVoo != EstadoVoo::Voando`.
   - **`↑` (`GLFW_KEY_UP`)**: soma `aceleracao * deltaTempo` à `velocidadeAtual` (limitada a `velocidadeMaxima`).
   - **`↓` (`GLFW_KEY_DOWN`)**: subtrai `aceleracao * deltaTempo` (limitada a `velocidadeMinima`, para o avião nunca parar no ar).
   - **`←` / `→` (`GLFW_KEY_LEFT` / `GLFW_KEY_RIGHT`)**: calcula o ângulo de guinada (*yaw*) `angulo = ±velocidadeRotacao * deltaTempo` e rotaciona o vetor `front` em torno do eixo `up` usando a **Fórmula de Rotação de Rodrigues**:

   $$\vec{f}' = \vec{f}\cos\theta + (\vec{u} \times \vec{f})\sin\theta + \vec{u}(\vec{u} \cdot \vec{f})(1 - \cos\theta)$$

   No código:
   - `(produtoX, produtoY, produtoZ)` é o produto vetorial $\vec{u} \times \vec{f}$.
   - `produtoEscalar` é $\vec{u} \cdot \vec{f}$.
   - Por fim, o novo vetor `front` é normalizado (`novoFront / comprimento`) para evitar erro numérico acumulado.

---

### 2.5. Movimento Sobre a Esfera — `moverSobrePlaneta()` (linhas 209–237)

Esta é a parte geométrica mais interessante da Fase 2. Se você simplesmente somasse `aviao += front * velocidade * dt`, o avião sairia em linha reta pela tangente e se afastaria do planeta para o espaço.

Para manter o avião orbitando exatamente a curvatura esférica a uma altitude constante, `moverSobrePlaneta()` executa 4 passos:

1. **Deslocamento na tangente:**
   $$\vec{p}_{temp} = \vec{p}_{aviao} + \vec{f} \cdot (v \cdot \Delta t)$$
2. **Projeção de volta na direção radial (novo `up`):**
   Como o planeta está na origem `(0, 0, 0)`, normalizar $\vec{p}_{temp}$ dá exatamente a nova normal à superfície da esfera:
   $$\vec{u}_{novo} = \frac{\vec{p}_{temp}}{\|\vec{p}_{temp}\|}$$
3. **Correção exata da altitude:**
   $$\vec{p}_{aviao} = \vec{u}_{novo} \cdot (\text{raioPlaneta} + \text{alturaAtual})$$
   Isso impede qualquer desvio de altitude por erro de aproximação.
4. **Re-ortogonalização de `front` (Gram-Schmidt):**
   Como `up` girou seguindo a curva do planeta, o vetor `front` antigo deixou de ser perfeitamente perpendicular a `novoUp`. O código remove a componente radial e normaliza:
   $$\vec{f} \leftarrow \text{normalizar}\Big(\vec{f} - (\vec{f} \cdot \vec{u}_{novo})\,\vec{u}_{novo}\Big)$$
   E por fim atualiza `up = novoUp`.

Com isso, o avião descreve um **grande círculo (geodésica)** ao redor do planeta, sem precisar de ângulos de Euler (evitando *gimbal lock* nos polos!).

---

### 2.6. Física dos Estados — `atualizacaoAviao()` (linhas 239–276)

Aplica a lógica da máquina de estados em cada frame:
- **Em `Decolando`**: incrementa `alturaAtual += velocidadeVertical * deltaTempo`, reposiciona o avião ao longo de `up * (raioPlaneta + alturaAtual)` e, ao atingir `alturaVoo`, ativa `velocidadeInicial` e muda para `Voando`.
- **Em `Voando`**: chama `moverSobrePlaneta(deltaTempo)`.
- **Em `Aterrissando`**: decrementa `alturaAtual` e reduz `velocidadeAtual` (mínimo `0.0`). Enquanto `alturaAtual > 0`, ajusta a distância radial e ainda chama `moverSobrePlaneta(deltaTempo)` para o avião continuar avançando durante a descida. Ao chegar em `alturaAtual <= 0.0`, fixa o avião exatamente na superfície (`raioPlaneta`), zera velocidade/altura e volta para `NoSolo`.

---

### 2.7. Câmera em Primeira Pessoa e Projeção (`redimensionar()` e `desenhar()`)

1. **`prepararCamera()` (linhas 85–94) e `redimensionar()` (linhas 96–113):**
   - Na Fase 1, `redimensionar()` posicionava a câmera externa. Na Fase 2, ela configura apenas o `glViewport` e a matriz de projeção (`gluPerspective`) com FOV de `55°`:
     - `nearPlane = std::max(0.001, 0.01 * raioPlaneta)`: plano próximo bem curto para que o avião perto da superfície não corte o chão.
     - `farPlane = 20.0 * raioCena`: plano distante bem amplo para enxergar Sol e Lua ao longe.

2. **Visão do piloto em `desenhar()` (linhas 350–367):**
   - **Posição da câmera (`camera`)**: colocada ligeiramente acima da posição do avião (`alturaOlho = 0.02 * raioPlaneta`) na direção `up`:
     $$\text{camera} = \text{aviao} + \text{up} \cdot \text{alturaOlho}$$
   - **Direção do olhar (`visao`)**: aponta para frente, mas **inclinada para baixo** usando `inclinacao = 0.5` (~26,6° abaixo da linha do horizonte):
     $$\text{visao} = \text{normalizar}(\text{front} - 0.5 \cdot \text{up})$$
     Essa inclinação foi escolhida para que o piloto consiga ver simultaneamente o horizonte/céu e a superfície do planeta com as nuvens passando embaixo.
   - **Alvo (`alvo`)**: `camera + visao`.
   - **`gluLookAt(camera, alvo, up)`**: como o vetor *up* passado para `gluLookAt` é o `up` local do avião (e não o fixo `(0, 1, 0)` da Fase 1), o horizonte do planeta sempre fica nivelado na parte inferior da tela — mesmo quando você sobrevoa o polo sul.

---

### 2.8. Ciclo Dia / Noite Dinâmico — `atualizarCeu()` (linhas 278–304)

Chamada no início de `desenhar()`, **antes** de `glClear()`, para mudar a cor de fundo conforme o avião dá a volta no planeta:

1. Calcula a direção unitária do avião até o Sol:
   $$\vec{d}_{sol} = \text{normalizar}(\vec{p}_{sol} - \vec{p}_{aviao})$$
2. Calcula o produto escalar entre o "para cima" local do avião (`up`) e a direção do Sol:
   $$\text{nivelSol} = \vec{u} \cdot \vec{d}_{sol}$$
   - Positivo: Sol acima do horizonte (**dia**).
   - Negativo: Sol abaixo do horizonte (**noite**).
3. Mapeia `nivelSol` para um fator de transição suave `fatorDia` entre `0.0` e `1.0`:
   $$\text{fatorDia} = \text{clamp}\left(\frac{\text{nivelSol} + 0.15}{0.30},\; 0.0,\; 1.0\right)$$
   - `nivelSol <= -0.15` → noite total (`0.0`).
   - `-0.15 < nivelSol < +0.15` → amanhecer / entardecer gradual.
   - `nivelSol >= +0.15` → dia total (`1.0`).
4. Faz uma **interpolação linear (lerp)** entre:
   - Cor da noite: `(0.005, 0.008, 0.035)` (azul quase preto)
   - Cor do dia: `(0.12, 0.38, 0.75)` (azul celeste)
5. Aplica o resultado com `glClearColor(vermelho, verde, azul, 1.0f)`.

---

### 2.9. Novos Objetos na Cena: Lua e Nuvens

1. **Lua (linhas 394–399 e 430–432):**
   - Posicionada exatamente no lado oposto ao Sol: `posicaoLua = -posicaoSol`.
   - Raio `0.15 * raioPlaneta`, cor cinza-azulada `(0.75, 0.78, 0.85)`.
   - Desenhada no mesmo bloco de `glDisable(GL_LIGHTING)` do Sol para brilhar no céu noturno.

2. **Nuvens — `desenharNuvem(latitudeGraus, longitudeGraus, escala)` (linhas 306–341):**
   - Converte `(latitude, longitude)` em graus para radianos e calcula um ponto sobre a esfera:
     - `normal = (cos(lat) * cos(lon), sin(lat), cos(lat) * sin(lon))`
     - `tangente = (-sin(lon), 0, cos(lon))` (vetor horizontal paralelo à superfície)
   - Posiciona o centro da nuvem na altitude `0.08 * raioPlaneta` (abaixo da altitude de cruzeiro `0.20 * raioPlaneta`, então o avião voa **por cima** das nuvens).
   - Desenha **3 esferas brancas** `(0.95, 0.95, 1.0)` lado a lado ao longo do vetor `tangente`:
     - Meio: raio `raioBase` (`escala * raioPlaneta`)
     - Esquerda: deslocada `-tangente * raioBase`, raio `0.75 * raioBase`
     - Direita: deslocada `+tangente * raioBase`, raio `0.85 * raioBase`
   - Em `desenhar()` (linhas 378–382), são posicionadas 5 nuvens fixas pelo globo: `(70°, -30°)`, `(55°, 40°)`, `(20°, 90°)`, `(-15°, 150°)` e `(-45°, -70°)`.
   - Como ficam **antes** do `glDisable(GL_LIGHTING)`, as nuvens recebem a luz do Sol (ficam brancas de dia e escuras à noite).

---

### 2.10. O Novo Loop Principal Baseado em Tempo (linhas 476–492)

Na Fase 2, o loop principal mede o tempo decorrido desde o último frame com `glfwGetTime()`:

```cpp
double deltaTempo = currentTime - lastTime;
lastTime = currentTime;
deltaTempo = std::min(deltaTempo, 0.1);
```

O `std::min(deltaTempo, 0.1)` é uma proteção clássica contra travamentos/arrasto da janela: se você clicar e segurar a barra de título da janela por 2 segundos, sem essa trava o avião "teletransportaria" 2 segundos à frente de uma vez.

#### Fluxo completo de cada frame:

```mermaid
flowchart TD
    A["glfwPollEvents() — dispara teclaPressionada() para ESPAÇO, ENTER, R, ESC"] --> B["Calcula deltaTempo = min(now - lastTime, 0.1)"]
    B --> C["proessamentoControles() — lê ↑, ↓, ←, → se estado == Voando"]
    C --> D["atualizacaoAviao() — atualiza altitude, estado e moverSobrePlaneta()"]
    D --> E["desenhar()"]
    E --> E1["atualizarCeu() + glClear()"]
    E1 --> E2["Monta câmera 1ª pessoa (gluLookAt) e posiciona GL_LIGHT0"]
    E2 --> E3["Desenha planeta azul e 5 nuvens (com iluminação)"]
    E3 --> E4["Desliga luz, desenha Sol e Lua, religa luz"]
    E4 --> F["glfwSwapBuffers() — exibe o frame na tela"]
```

---

## 3. Passo a Passo: Como Compilar e Executar a Fase 2

### Passo 1 — Verificar dependências (caso ainda não tenha instalado)

- **Fedora** (seu sistema atual):
  ```bash
  sudo dnf install gcc-c++ glfw-devel mesa-libGL-devel mesa-libGLU-devel make
  ```
- **Ubuntu / Debian**:
  ```bash
  sudo apt update
  sudo apt install build-essential libglfw3-dev libgl1-mesa-dev libglu1-mesa-dev
  ```
- **Windows (MSYS2 UCRT64)**:
  ```bash
  pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-glfw make
  ```

### Passo 2 — Abrir o terminal na pasta do projeto

```bash
cd /home/raiz/GitHub/Super-Mini-Flight
```

### Passo 3 — Compilar

Você tem **duas opções**:

- **Opção A — Usando o `Makefile` (mais prático, compila `fase1` e `fase2`):**
  ```bash
  make fase2
  ```
  *(Ou apenas `make` para compilar ambas as fases, e `make clean` para apagar os executáveis antes de recompilar do zero.)*

- **Opção B — Compilando manualmente com `g++` (igual ao comando da Fase 1):**
  ```bash
  g++ -std=c++17 -Wall -Wextra fase2.cpp -o fase2 -lglfw -lGLU -lGL
  ```

### Passo 4 — Executar

```bash
./fase2
```

*(No Windows/MSYS2: `./fase2.exe`)*

### Passo 5 — Informar os dados no terminal

O programa vai pedir o raio do planeta e a posição do Sol. Um bom exemplo para testar tudo com clareza (dia, noite, nuvens, Sol e Lua visíveis):

```text
- Raio do planeta (maior que zero): 10
- Posicao do Sol (x y z, separados por espacos): 40 20 0
```

> **Dica:** Assim que você digitar o raio, o programa já imprime o bloco `DADOS DE VOO` e só então pede a posição do Sol. Use ponto (`.`) se quiser números decimais.

### Passo 6 — Testar todos os recursos na janela OpenGL

Ao abrir a janela `"Simulador de voo - Fase 2"`, você estará **parado no polo norte do planeta** (estado `NoSolo`), olhando um pouco para baixo sobre a superfície curva azul:

1. Pressione **`ESPAÇO`** → o avião sobe verticalmente por 3 segundos (`NoSolo -> Decolando -> Voando`) e começa a voar para frente automaticamente.
2. Observe as **nuvens brancas** passando abaixo de você conforme você sobrevoa o planeta.
3. Segure **`←`** ou **`→`** → faça curvas para esquerda ou direita e veja a direção mudar no horizonte.
4. Segure **`↑`** para acelerar e **`↓`** para reduzir a velocidade.
5. Continue voando até cruzar para o outro lado do planeta → observe o **céu escurecer gradualmente** (transição dia → noite) e a **Lua cinza** aparecer no lado oposto ao Sol.
6. Pressione **`R`** → alterna entre modo sólido e modo malha (*wireframe*), permitindo ver a malha das esferas do planeta, nuvens, Sol e Lua.
7. Pressione **`ENTER`** → o avião desacelera e desce suavemente até tocar a superfície e parar (`Voando -> Aterrissando -> NoSolo`). Você pode pressionar `ESPAÇO` novamente para decolar de onde pousou!
8. Pressione **`ESC`** → fecha o simulador.

### Resumo dos Controles

| Tecla | Ação | Quando funciona |
| :--- | :--- | :--- |
| **`ESPAÇO`** | Inicia a decolagem | Apenas `NoSolo` |
| **`ENTER`** | Inicia a aterrissagem | Apenas `Voando` |
| **`↑`** | Aumenta a velocidade | Apenas `Voando` |
| **`↓`** | Diminui a velocidade | Apenas `Voando` |
| **`←`** | Rotaciona o avião para a esquerda | Apenas `Voando` |
| **`→`** | Rotaciona o avião para a direita | Apenas `Voando` |
| **`R`** | Alterna modo sólido / malha (*wireframe*) | Sempre |
| **`ESC`** | Encerra o programa | Sempre |

---

## 4. Observações e Detalhes Sutis no Código (Bom Saber!)

Se você for apresentar o código ao professor ou continuar o projeto para uma Fase 3, vale notar estes pontos em [`fase2.cpp`](fase2.cpp):

1. **Sem fuselagem/modelo 3D do avião:** como a visão é em primeira pessoa (câmera posicionada nos olhos do piloto), o avião em si não é desenhado na tela — você percebe o movimento pelo planeta, nuvens, horizonte, Sol e Lua.
2. **Nome da função com erro de digitação:** na linha 170 e na chamada da linha 487, a função se chama `proessamentoControles` (faltou a letra `c`). Ela compila e funciona perfeitamente, mas vale saber ao buscar no código.
3. **Variável `altitudeNuvem` duplicada:** ela existe como variável global (linha 46, inicializada na linha 60), mas dentro de `desenharNuvem()` (linha 318) existe outra variável local `const double altitudeNuvem = 0.08 * raioPlaneta` que acaba sombreando a global. Ambas têm o mesmo valor, então não causa bug.
4. **Nuvens marcadas como `// Rascunho`:** na linha 377 há um comentário `// Rascunho` com 5 chamadas manuais a `desenharNuvem(...)`, indicando que foram colocadas como protótipo para dar referência visual de movimento durante o voo.
5. **Log em tempo real no terminal:** todas as trocas de estado (`NoSolo -> Decolando`, `Decolando -> Voando`, `Voando -> Aterrissando`, `Aterrisando -> NoSolo`) são impressas no terminal, o que ajuda bastante a acompanhar o que está acontecendo durante uma demonstração.
6. **`README.md` desatualizado:** o [`README.md`](README.md) do repositório ainda documenta apenas a Fase 1 (e com o nome antigo `fase1_planeta.cpp`), enquanto o [`Makefile`](Makefile) já está atualizado para compilar `fase1` e `fase2`.
