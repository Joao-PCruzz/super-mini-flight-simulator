# Super Mini Flight Simulator

Simulador de voo em primeira pessoa sobre um planeta esférico, feito em **C++ com OpenGL (modo clássico) e GLFW**.
O projeto foi desenvolvido na disciplina de **Computação Gráfica (COMP0431 T01)** da Universidade Federal de Sergipe (UFS),
sob orientação da Profa. Dra. Beatriz Trinchão Andrade de Carvalho.

![Simulador em funcionamento](docs/captura.png)

## O que o projeto faz

O projeto foi construído em fases, e cada uma acrescentou novos recursos:

| Fase | Recursos |
|------|----------|
| **1. Planeta** | Esferas (planeta e Sol) geradas por coordenadas esféricas; raio do planeta e posição do Sol informados na execução; alternância entre modo sólido e malha. |
| **2. Avião** | Câmera em primeira pessoa no avião; decolagem, pouso, aceleração, frenagem e curvas; movimento sobre a esfera com integração de Euler semi-implícita. Todas as grandezas são proporcionais ao raio, então funciona para qualquer tamanho de planeta. |
| **3. Upgrade do planeta** | Iluminação (luz do Sol, luz ambiente global); mapa de altura (*heightmap*) que deforma a malha do planeta; texturas de cor no planeta e no Sol; piloto automático que mantém o avião a uma altura constante do solo (com suavização gaussiana do relevo). |
| **4. Extras** | Lua texturizada que orbita o planeta e tem fases (iluminada pelo Sol); céu estrelado; modelo 3D de cabine (*cockpit*) texturizado em primeira pessoa carregado via Assimp. |

## Requisitos

- **Compilador C++** com suporte a C++20 e OpenMP (`g++` 10 ou superior).
- **OpenGL**, **GLU**, **GLFW 3** e **Assimp** (*Open Asset Import Library*).
- A biblioteca [`stb_image`](https://github.com/nothings/stb) já está incluída em `src/`.

### Linux (Ubuntu/Debian)

```bash
sudo apt update
sudo apt install build-essential libglfw3-dev libglu1-mesa-dev libgl1-mesa-dev libassimp-dev
```

### Windows

Instale um ambiente MinGW-w64 com `g++`, GLFW e Assimp (por exemplo, via MSYS2):

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-assimp
```

O `Makefile` já seleciona automaticamente as bibliotecas do Windows (`-lglfw3 -lopengl32 -lglu32 -lgdi32 -lassimp`).

## Como compilar e executar

```bash
git clone https://github.com/Joao-PCruzz/super-mini-flight-simulator.git
cd super-mini-flight-simulator
make run
```

> **Execute sempre a partir da pasta raiz do projeto.** Os caminhos das texturas, modelos 3D e mapas de altura (`assets/...`) são relativos.

Outros comandos:

```bash
make                                            # apenas compila (gera bin/simulador)
make run ARGS="<raio> <sol_x> <sol_y> <sol_z>"  # executa com parâmetros
make clean                                      # remove a pasta bin/
```

### Parâmetros base

| Parâmetro | Descrição | Padrão |
|-----------|-----------|--------|
| `raio` | Raio do planeta | `1.0` |
| `sol_x`, `sol_y`, `sol_z` | Posição do centro do Sol | `0.0 0.0 5.0` |

Exemplo: `make run ARGS="2.0 0.0 0.0 12.0"`.

O programa recusa a execução (com uma mensagem no terminal) se:

- o raio do planeta não for positivo;
- o Sol estiver dentro do planeta ou encostando nele (considerando a altura máxima do relevo);
- a órbita da Lua colidir com o Sol.

Tudo é proporcional ao raio do planeta (Sol, Lua, relevo, cabine, velocidades e alturas de voo). Ao aumentar o raio, afaste também o Sol para respeitar as regras acima.

## Controles

| Tecla | Ação |
|-------|------|
| `D` | Decolar (com o avião no chão) |
| `A` | Aterrissar (com o avião no ar) |
| `↑` / `↓` | Acelerar / frear (em voo) |
| `←` / `→` | Virar para a esquerda / direita (em voo) |
| `R` | Alternar entre modo sólido e modo malha |
| Fechar a janela | Encerrar |

## Estrutura do repositório

```
.
├── Makefile
├── README.md
├── assets/
│   ├── bumpmaps/      # mapas de altura (relevo do planeta)
│   ├── models/        # modelo 3D da cabine (.obj, .mtl e texturas do cockpit)
│   └── textures/      # texturas de cor (planeta, Sol e Lua)
├── bin/               # executável gerado pelo make
└── src/
    ├── main.cpp       # física do avião, esferas, luz, Lua, estrelas e laço principal
    ├── Vetor3.h       # operações algébricas de vetores 3D
    ├── heightmap.h    # mapa de elevação e filtro gaussiano paralelizado com OpenMP
    ├── texture.h      # carregamento de texturas OpenGL via stb_image
    ├── model.h        # importação de malhas 3D e materiais via Assimp
    └── stb_image.h    # carregamento de imagens (biblioteca de terceiros)
```

## Detalhes de implementação

- **Esferas:** malha de 200 × 400 (latitude × longitude) gerada uma vez e desenhada com *vertex arrays* (`glDrawArrays`). A esfera lisa do Sol é reaproveitada pela Lua.
- **Relevo:** cada vértice do planeta tem seu raio acrescido do valor do mapa de altura, e as normais são recalculadas por triângulo para a iluminação.
- **Piloto automático:** a altitude do avião é `raio · (1 + relevo) + altura de voo`. O relevo usado pelo avião passa por um filtro gaussiano separável (paralelizado com OpenMP), evitando tremores na câmera.
- **Iluminação:** o Sol é um ponto de luz na posição informada (`GL_LIGHT0`) com luz ambiente global `0,5`; o próprio Sol é desenhado sem iluminação.
- **Lua:** raio de `0,3 · R` e órbita circular de raio `3 · R`, inclinada (≈ 20°) e com período de cerca de 63 s. A posição é função do tempo absoluto, independente da taxa de quadros.
- **Estrelas:** 500 pontos em direções uniformemente distribuídas na esfera, desenhados centrados na câmera e sem escrita no *depth buffer*.
- **Cabine (*Cockpit*):** modelo `.obj`/`.mtl` carregado com Assimp (com triangulação automática, geração de normais suaves e cache de texturas por sub-malha), normalizado, escalado proporcionalmente ao plano próximo e alinhado à orientação da câmera para receber a iluminação do Sol durante o voo.

## Relatório

O relatório do projeto, com a explicação detalhada de cada fase, está em: `docs/relatorio.pdf`.

## Créditos

- **Textura e mapa de altura do planeta (`rocks_ground_02`):** [Poly Haven](https://polyhaven.com/a/rocks_ground_02) — Licença CC0 1.0 (Domínio Público).
- **Textura do Sol (`2k_sun.jpg`):** [Solar System Scope](https://www.solarsystemscope.com/textures/) — Licença CC BY 4.0.
- **Textura da Lua (`lua_equiretangular.png`):** [Solar System Scope](https://www.solarsystemscope.com/textures/) (CC BY 4.0) / NASA SVS (Domínio Público).
- **Modelo 3D da cabine (`cockpit.obj`):** "Spacefighter Cockpit (Wasp Interdictor)", por Comrade1280 no [Sketchfab](https://sketchfab.com/3d-models/spacefighter-cockpit-wasp-interdictor-db4aa67fe1164ec088083d7dac2d273f) — Licença [CC BY 4.0].
- [`stb_image`](https://github.com/nothings/stb), de Sean Barrett (domínio público/MIT).
- [`Assimp`](https://github.com/assimp/assimp) (*Open Asset Import Library*).
- Referências: Marschner e Shirley, *Fundamentals of Computer Graphics*; *OpenGL Programming Guide* (Red Book); página [OpenGL Sphere](https://www.songho.ca/opengl/gl_sphere.html), de Song Ho Ahn.

## Integrantes

- João Pedro Cardoso Arruda
- João Pedro Costa Cruz