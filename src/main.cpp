// Bibliotecas essenciais
#include <GL/gl.h>
#include <GL/glu.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <array>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "heightmap.h"

// Comando para compilar o código:
// make run ARGS="<raio_terra> <x_sol> <y_sol> <z_sol>"
// Se utilizar somente o make run os parâmetros serão o default (1.0, 0.0, 0.0, 5.0) 

// Struct que cria um vetor com 3 coordenadas e a flag de ponto ou vetor com operações básicas
struct Vetor3 {
    std::array<float, 4> coordinates;
    // Soma dois vetores
    Vetor3 operator+(const Vetor3& v) const { return {coordinates[0] + v.coordinates[0], coordinates[1] + v.coordinates[1], coordinates[2] + v.coordinates[2]}; }
    // Subtração de dois vetores
    Vetor3 operator-(const Vetor3& v) const { return {coordinates[0] - v.coordinates[0], coordinates[1] - v.coordinates[1], coordinates[2] - v.coordinates[2]}; }
    // Multiplica um vetor por um escalar
    Vetor3 operator*(float escalar) const { return {coordinates[0] * escalar, coordinates[1] * escalar, coordinates[2] * escalar}; } 
    // Calcula o tamanho real
    float tamanho() const { return std::sqrt(coordinates[0]*coordinates[0] + coordinates[1]*coordinates[1] + coordinates[2]*coordinates[2]); }
    // Aplica a normalização ao vetor
    Vetor3 normalizado() const {
        float tam = tamanho();
        if (tam == 0.0f) return {0.0f, 0.0f, 0.0f, 0.0f};
        return {coordinates[0]/tam, coordinates[1]/tam, coordinates[2]/tam, 0.0f};
    }
};

 // Operação de dot (produto escalar) entre vetores
float dot(const Vetor3& v, const Vetor3& w) { return (w.coordinates[0] * v.coordinates[0]) + (w.coordinates[1] * v.coordinates[1]) + (w.coordinates[2] * v.coordinates[2]); }

Vetor3 cross(const Vetor3& v, const Vetor3& w)
{
    Vetor3 u;
    u.coordinates[0] = v.coordinates[1] * w.coordinates[2] - w.coordinates[1] * v.coordinates[2];
    u.coordinates[1] = v.coordinates[2] * w.coordinates[0] - w.coordinates[2] * v.coordinates[0];
    u.coordinates[2] = v.coordinates[0] * w.coordinates[1] - w.coordinates[0] * v.coordinates[1];
    u.coordinates[3] = 0.0f;
    return u;
}

// Enum para os estados do avião
enum Estado_aviao {
    no_chao,
    subindo,
    no_ar,
    descendo
};

// Struct para representar o aviao, apoiando suas operações
struct Aviao {
    Vetor3 posicao;
    Vetor3 frente;
    Vetor3 cima;
    float velocidade = 0.0f;
    float altura_atual = 0.0f;
    Estado_aviao estado = no_chao;
    Vetor3 direita()
    {
        return cross(frente, cima);
    }
};
Aviao aviao;

// Variável global para capturar o modo de exibição das formas
bool modo_visual = false; 
// Variável para evitar o corte de planos
float plano_proximo = 0.1f; 

// Vértices das esferas de raio 1
std::vector<GLfloat> vertices_planeta;
std::vector<GLfloat> vertices_sol;

// Mapeamento dos vertices na textura
std::vector<GLfloat> texels;
// Texturas
GLuint textura_planeta, textura_sol, textura_lua;

// Heightmaps
MapaElevacao height_map_planeta;

// Normalmap
std::vector<GLfloat> normals;

// Estrelas: direções unitárias e cores de cada uma
std::vector<GLfloat> estrelas_posicoes;
std::vector<GLfloat> estrelas_cores;

// Carrega uma textura a partir de um arquivo de imagem
GLuint criarTextura(const char* caminho)
{
    int largura, altura, canais;
    // Carrega a imagem
    stbi_set_flip_vertically_on_load(true);
    unsigned char* imagem = stbi_load(caminho, &largura, &altura, &canais, 0);
    // Tratamento de erro em caso de não ser possível leitura
    if (imagem == nullptr)
    {
        std::cout << "Não foi possível carregar textura em " << caminho << '\n';
        return 0;
    }
    // Tratamento de erro em caso de numero de canais invalidos
    if (canais != 3 && canais != 4)
    {
        std::cout << "Formato de imagem não suportado\n";
        return 0;
    }
    // Define formato para RGB u RGBA dependendo do numero de canais da imagem
    GLenum formato = canais == 4 ? GL_RGBA : GL_RGB;
    // Textura
    GLuint textura;
    glGenTextures(1, &textura);
    glBindTexture(GL_TEXTURE_2D, textura);
    // Configurações da textura
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, formato, largura, altura, 0, formato, GL_UNSIGNED_BYTE, imagem);
    // Libera a imagem da memoria
    stbi_image_free(imagem);
    return textura;
}

// Gera a malha da esfera como uma malha de triângulos
void criarEsfera (int latitude, int longitude, std::vector<GLfloat> &vertices_esfera) {
    texels.clear();
    texels.reserve((size_t)latitude * longitude * 6 * 2);
    vertices_esfera.clear();
    vertices_esfera.reserve((size_t)latitude * longitude * 6 * 3);

    // Calcula o vértice a partir da latitude e da longitude
    auto ponto = [&](int i, int j) {
        float u = (float)j / longitude;
        float v = (float)i / latitude;
        float lat = (float)M_PI * (-0.5f + (float)i / latitude); // -90° até 90°
        float lng = 2.0f * (float)M_PI * (float)j / longitude; // 0° até 360°
        vertices_esfera.push_back(cosf(lat) * cosf(lng));
        vertices_esfera.push_back(cosf(lat) * sinf(lng));
        vertices_esfera.push_back(sinf(lat));
        texels.push_back(u);
        texels.push_back(v);
    };

    for (int i = 0; i < latitude; i++) {
        for (int j = 0; j < longitude; j++) {
            // Cada "quadrado" entre doi aneis vira dois triângulos
            ponto(i, j); ponto(i+1, j); ponto(i, j+1);
            ponto(i+1, j); ponto(i+1, j+1); ponto(i, j+1);
        }
    }
}

void criarEsfera (int latitude, int longitude, const MapaElevacao& height_map, std::vector<GLfloat> &vertices_esfera) {
    texels.clear();
    texels.reserve((size_t)latitude * longitude * 6 * 2);
    vertices_esfera.clear();
    vertices_esfera.reserve((size_t)latitude * longitude * 6 * 3);

    // Calcula o vértice a partir da latitude e da longitude
    auto ponto = [&](int i, int j) {
        float u = (float)j / longitude;
        float v = (float)i / latitude;
        float lat = (float)M_PI * (-0.5f + (float)i / latitude); // -90° até 90°
        float lng = 2.0f * (float)M_PI * (float)j / longitude; // 0° até 360°
        float r = 1.0f + height_map.h(u, v);
        vertices_esfera.push_back(r * cosf(lat) * cosf(lng));
        vertices_esfera.push_back(r * cosf(lat) * sinf(lng));
        vertices_esfera.push_back(r * sinf(lat));
        texels.push_back(u);
        texels.push_back(v);
    };

    for (int i = 0; i < latitude; i++) {
        for (int j = 0; j < longitude; j++) {
            // Cada "quadrado" entre doi aneis vira dois triângulos
            ponto(i, j); ponto(i+1, j); ponto(i, j+1);
            ponto(i+1, j); ponto(i+1, j+1); ponto(i, j+1);
        }
    }
}

// Desenha a esfera inteira e uma só vez com vertex arrays
void desenharEsfera(float raio, GLuint textura, const std::vector<GLfloat> &vertices_esfera, const std::vector<GLfloat> &normals) {
    glEnable(GL_TEXTURE_2D);
    glPushMatrix();
        glScalef(raio, raio, raio); // Aumenta a esfera unitária até o raio pedido
        glBindTexture(GL_TEXTURE_2D, textura);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);
        glTexCoordPointer(2, GL_FLOAT, 0, texels.data());
        glVertexPointer(3, GL_FLOAT, 0, vertices_esfera.data());
        glNormalPointer(GL_FLOAT, 0, normals.data());
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(vertices_esfera.size() / 3));
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_VERTEX_ARRAY);
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);
}

// Intensidade da luz ambiente global (0 sem luz e 1 com muita luz)
float LUZ_AMBIENTE = 0.5f;

// Função para iluminar a cena (ativar o shading)
void iluminar() {
    glShadeModel(GL_SMOOTH); // Interpola cor entre vértices
    glEnable(GL_LIGHTING); 
    glEnable(GL_LIGHT0); 
    glEnable(GL_NORMALIZE); // Renormaliza as normais

    // A cor do material passa a ser definida pela iluminação
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    // Luz do sol
    GLfloat luz_ambiente[] = {0.0f, 0.0f, 0.0f, 1.0f};
    GLfloat luz_difusa[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glLightfv(GL_LIGHT0, GL_AMBIENT, luz_ambiente);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, luz_difusa);

    
    // Configura a luz ambiente, para evitar que tudo fique preto
    GLfloat ambiente_global[] = {LUZ_AMBIENTE, LUZ_AMBIENTE, LUZ_AMBIENTE, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambiente_global);
}

// Número aleatório entre 0 e 1
float aleatorio01() {
    return (float)rand() / (float)RAND_MAX;
}

// Gera as estrelas como direções aleatórias uniformes sobre uma esfera unitária
void criarEstrelas(int quantidade) {
    srand(42); // Semente fixa, pois o céu é sempre o mesmo
    estrelas_posicoes.clear();
    estrelas_cores.clear();
    for (int i = 0; i < quantidade; i++) {
        // Z uniforme em [-1, 1] evitando aglomerações
        float z = 2.0f * aleatorio01() - 1.0f;
        float phi = 2.0f * (float)M_PI * aleatorio01();
        float r = sqrtf(1.0f - z * z);
        estrelas_posicoes.push_back(r * cosf(phi));
        estrelas_posicoes.push_back(r * sinf(phi));
        estrelas_posicoes.push_back(z);
        // Brilhos variados
        float brilho = 0.4f + 0.6f * aleatorio01();
        estrelas_cores.push_back(brilho);
        estrelas_cores.push_back(brilho);
        estrelas_cores.push_back(brilho);
    }
}

// Desenha as estrelas como pontos, sempre centradas na câmera
void desenharEstrelas (const Vetor3& camera, float raio_estrelas) {
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    // Não escreve profundidade, tudo o que for desenhado depois cobre
    glDepthMask(GL_FALSE);
    glPushMatrix();
        glTranslatef(camera.coordinates[0], camera.coordinates[1], camera.coordinates[2]);
        glScalef(raio_estrelas, raio_estrelas, raio_estrelas);
        glPointSize(2.0f);
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_COLOR_ARRAY);
        glVertexPointer(3, GL_FLOAT, 0, estrelas_posicoes.data());
        glColorPointer(3, GL_FLOAT, 0, estrelas_cores.data());
        glDrawArrays(GL_POINTS, 0, (GLsizei)(estrelas_posicoes.size() / 3));
        glDisableClientState(GL_COLOR_ARRAY);
        glDisableClientState(GL_VERTEX_ARRAY);
    glPopMatrix();
    glDepthMask(GL_TRUE);
    glEnable(GL_LIGHTING);
}

void atualizarFisica(Aviao& aviao, float dt, float raio_planeta) {
    // Grandezas proporcionais ao tamanho planeta
    float altura_subida = raio_planeta / 2.0f;
    float taxa_vertical = raio_planeta * 0.1f;
    float velocidade_subida = raio_planeta * 0.1f;
    float velocidade_maxima = (float)M_PI * (raio_planeta + altura_subida) / 10.0f;
    float velocidade_minima = 0.1f * velocidade_maxima;
    float altura_minima = plano_proximo * 2.0f;

    if (aviao.estado == subindo) {
        aviao.velocidade = velocidade_subida;
        // Realiza a subida do avião em relação a taxa
        aviao.altura_atual += taxa_vertical * dt;

        if(aviao.altura_atual >= altura_subida) {
            aviao.altura_atual = altura_subida;
            aviao.estado = no_ar;
        }
    }

    else if (aviao.estado == no_ar) {
        // Condicionais para evitar bugs no avião
        aviao.velocidade = std::min(aviao.velocidade, velocidade_maxima);
        aviao.velocidade = std::max(velocidade_minima, aviao.velocidade);
    } 

    else if (aviao.estado == descendo) {
        // Calcula a desaceleração exata
        float distancia_descida =  std::max(aviao.altura_atual - altura_minima, 0.001f);
        float tempo_descida = distancia_descida / taxa_vertical;
        float desaceleracao = aviao.velocidade / tempo_descida;

        aviao.velocidade -= desaceleracao * dt;
        aviao.altura_atual -= taxa_vertical * dt;

        // Condicionais para evitar bugs no avião
        if(aviao.velocidade <= 0.0f) aviao.velocidade = 0.0f;
        if(aviao.altura_atual <= altura_minima) {
            aviao.altura_atual = altura_minima;
            aviao.estado = no_chao;
            aviao.velocidade = 0.0f;
        }
    } 

    else if (aviao.estado == no_chao) {
        aviao.velocidade = 0.0f;
    }
   
    // Altera a posição do avião ao longo do tempo
    aviao.posicao = aviao.posicao + (aviao.frente * aviao.velocidade * dt);

    // Renormalizando as coordenadas
    Vetor3 p = aviao.posicao.normalizado();
    float lat = asin(p.coordinates[2]);
    float lng = atan2(p.coordinates[1], p.coordinates[0]);
    if (lng < 0.0f)
    {
        lng += 2.0f * (float)M_PI;
    }
    float v = (lat / M_PI) + 0.5f;
    float u = (lng / (2 * M_PI));
    float altitude_desejada = raio_planeta * (1.0f + height_map_planeta.fh(u, v)) + aviao.altura_atual;
    aviao.posicao = aviao.posicao.normalizado() * altitude_desejada;
    aviao.cima = aviao.posicao.normalizado();
    aviao.frente = ( (aviao.frente - aviao.cima * dot(aviao.frente, aviao.cima)).normalizado() );
}

void atualizarMovimento(Aviao& aviao, float dt, float raio_planeta, GLFWwindow *window)
{
    if (aviao.estado != no_ar)
    {
        return;
    }
    float aceleracao_centripeta = aviao.velocidade * 0.5f;
    float aceleracao = raio_planeta * 0.1f;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS && glfwGetKey(window, GLFW_KEY_LEFT) != GLFW_PRESS && aviao.velocidade != 0.0f)
    {
        Vetor3 direcao = aviao.direita();
        aviao.frente = (aviao.frente * aviao.velocidade + direcao * aceleracao_centripeta * dt).normalizado();
    }
    else if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS && glfwGetKey(window, GLFW_KEY_RIGHT) != GLFW_PRESS && aviao.velocidade != 0.0f)
    {
        Vetor3 direcao = aviao.direita() * -1.0f;
        aviao.frente = (aviao.frente * aviao.velocidade + direcao * aceleracao_centripeta * dt).normalizado();
    }

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS && glfwGetKey(window, GLFW_KEY_DOWN) != GLFW_PRESS)
    {
        aviao.velocidade += aceleracao * dt;
    }
    else if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS && glfwGetKey(window, GLFW_KEY_UP) != GLFW_PRESS)
    {
        aviao.velocidade -= aceleracao * dt;
    }
}

void desenhar(float raio_planeta, float raio_sol, float sol_x, float sol_y, float sol_z, 
                float raio_lua, float distancia_lua, float raio_estrelas, Aviao& aviao) {
    // Limpando os buffers essenciais para figuras 3D
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // Alterando para o ModelView para poder realizar operações de transformação
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Define onde a câmera (avião) está, para onde ela olha e onde é o seu "cima"
    Vetor3 alvo = aviao.posicao + aviao.frente - aviao.cima * 0.5f;
    gluLookAt(aviao.posicao.coordinates[0], aviao.posicao.coordinates[1], aviao.posicao.coordinates[2],
            alvo.coordinates[0], alvo.coordinates[1], alvo.coordinates[2],
            aviao.cima.coordinates[0], aviao.cima.coordinates[1], aviao.cima.coordinates[2]);

    // A posição da luz/sol deve vir depois da alteração da posição da câmera
    GLfloat posicao_luz[] = {sol_x, sol_y, sol_z, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, posicao_luz);

    // Desenhar as estrelas primeiro, para todo o resto cobri-las
    desenharEstrelas(aviao.posicao, raio_estrelas);

    // Desenhar o planeta
    glPushMatrix();
        glColor3ub(255, 255, 255);
        desenharEsfera(raio_planeta, textura_planeta, vertices_planeta, normals);
    glPopMatrix();

    // Desenhar sol
    glPushMatrix();
        glTranslatef(sol_x, sol_y, sol_z);
        // O so é a própria luz, por isso desenha sem luz e com cor cheia
        glDisable(GL_LIGHTING);
        glColor3ub(255, 255, 255);
        desenharEsfera(raio_sol, textura_sol, vertices_sol, vertices_sol);
        glEnable(GL_LIGHTING);
    glPopMatrix();

    // Desenhar lua, que orbita sobre o planeta em um plano inclinado
    float angulo = (float)glfwGetTime() * 0.1f; // 0.1 rad/s cerca de 63s por volta
    float inclinacao = 0.35f;
    float lua_x = distancia_lua * cosf(angulo);
    float lua_y = distancia_lua * sinf(angulo) * sinf(inclinacao);
    float lua_z = distancia_lua * sinf(angulo) * cosf(inclinacao);
    glPushMatrix();
        glTranslatef(lua_x, lua_y, lua_z);
        glColor3ub(255, 255, 255);
        // Reaproveita a malha do sol
        desenharEsfera(raio_lua, textura_lua, vertices_sol, vertices_sol);
    glPopMatrix();
}

// Função para redimensionar a tela em caso de alteração de tamanho
void redimensionar(GLFWwindow* window, int largura, int altura) {
    // Evita divisão por zero caso a janela seja minimizada
    if (altura == 0) altura = 1;
    // Atualiza a área de renderização do OpenGL para os novos pixels
    glViewport(0, 0, largura, altura);

    // Recalcula a projeção mantendo a proporção correta
    float aspect = (float)largura / (float)altura;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    float limite = 100000.0f;
    float *limite_ptr = reinterpret_cast<float *>(glfwGetWindowUserPointer(window));
    if (limite_ptr)
    {
        limite = *limite_ptr;
    }

    // Alteração da perspectiva de acordo com alguns detalhes dos sistema
    gluPerspective(60, aspect, plano_proximo, limite);
    glMatrixMode(GL_MODELVIEW);
}

// Função para capturar a tecla R e mudar a exibição das formas
void processarTeclado(GLFWwindow* window, int tecla, int scancode, int acao, int mods) {
    // Alterar o modo de visualização das eseferas entre sólido/malha
    if(tecla == GLFW_KEY_R && acao == GLFW_PRESS) {
        modo_visual = !modo_visual;
        if(modo_visual) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); // Modo malha
        } else {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // Modo solido
        }
    }

    // Decolar o avião a partir da tecla 'D'
    if(tecla == GLFW_KEY_D && acao == GLFW_PRESS) {
        if(aviao.estado == no_chao) {
            aviao.estado = subindo;
        }
    }

    // Aterrisar o avião a partir da tecla 'A'
    if(tecla == GLFW_KEY_A && acao == GLFW_PRESS) {
        if(aviao.estado == no_ar) {
            aviao.estado = descendo;
        }
    }
}


void iniciar(float limite_visao) {
    // Cor de limpeza: preto
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glEnable(GL_DEPTH_TEST); // Ativa o teste de profundidade dos Z-Buffers

    // Gera os heightmaps
    height_map_planeta = criarMapaElevacao("assets/bumpmaps/rocks_ground_02_height_1k.png", 0.2, 3.5f);

    // Gera as malhas das esferas
    criarEsfera(200, 400, height_map_planeta, vertices_planeta);
    for (long long unsigned int i = 0; i + 9 <= vertices_planeta.size(); i += 9)
    {
        // Produto vetorial entre os vetores do triangulo
        Vetor3 pa = {vertices_planeta[i], vertices_planeta[i + 1], vertices_planeta[i + 2], 1.0f};
        Vetor3 pb = {vertices_planeta[i + 3], vertices_planeta[i + 4], vertices_planeta[i + 5], 1.0f};
        Vetor3 pc = {vertices_planeta[i + 6], vertices_planeta[i + 7], vertices_planeta[i + 8], 1.0f};
        Vetor3 normal = cross(pb - pa, pc - pa).normalizado();
        // Garante que ele aponta pra fora do planeta
        if (dot(normal, pa) < 0.0f)
        {   
            normal = normal * -1.0f;
        }
        for (int k = 0; k < 3; k++) {
            normals.push_back(normal.coordinates[0]);
            normals.push_back(normal.coordinates[1]);
            normals.push_back(normal.coordinates[2]);
        }
    }
    criarEsfera(200, 400, vertices_sol);

    // Gera as texturas
    textura_planeta = criarTextura("assets/textures/rocks_ground_02_col_1k.png");
    textura_sol = criarTextura("assets/textures/2k_sun.jpg");
    textura_lua = criarTextura("assets/textures/lua_equiretangular.png");

    // Gera as estrelas
    criarEstrelas(500);

    // Liga o shading e a luz do sol
    iluminar();

    // Configura a projeção
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    gluPerspective(60.0, 1.0, plano_proximo, limite_visao);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char *argv[]) {
    // Variáveis da posição do sol e raio do planeta
    float raio_planeta = 1.0f, sol_x = 0.0f, sol_y = 0.0f, sol_z = 5.0f;
    if (argc >= 5)
    {
        raio_planeta = std::stof(argv[1]);
        sol_x = std::stof(argv[2]), sol_y = std::stof(argv[3]), sol_z = std::stof(argv[4]);
    }
    if (raio_planeta <= 0.0f)
    {
        std::cout << "O raio do planeta deve ser positivo\n";
        return 0;
    }
    if (sol_x * sol_x + sol_y * sol_y + sol_z * sol_z <= raio_planeta * raio_planeta)
    {
        std::cout << "Sol nao pode estar dentro do planeta\n";
        return 0; 
    }

    // Plano proximo proporcional ao raio
    plano_proximo = 0.02f * raio_planeta;
    // Raio do sol
    float raio_sol = 0.5f * raio_planeta;
    // Distancia do sol em relação a origem
    float distancia_sol = sqrtf(pow(sol_x, 2.0f) + pow(sol_y, 2.0f) + pow(sol_z, 2.0f));
    float raio_maximo_planeta = raio_planeta * 1.25f;

    if (distancia_sol <= raio_maximo_planeta + raio_sol) {
        std::cout << "Sol não pode encostar ou estar dentro do planeta\n";
        return 0;
    }
    // Lua: Tamanho e órbita proporcionais ao raio do planeta
    float raio_lua = 0.3f * raio_planeta;
    float distancia_lua = 3.0f * raio_planeta;
    //A órbita da lua não pode encostar no sol
    if (fabsf(distancia_sol - distancia_lua) <= raio_sol + raio_lua) {
        std::cout << "A órbita da lua colide com o sol\n";
        return 0;
    }

    // Distancia limite da visão da camera
    float limite_visao = raio_planeta * 1.5f + distancia_sol + raio_sol * 2.0f;
    float* limite_visao_ptr = &limite_visao;
    // As estrelas ficam um pouco antes do planto distante
    float raio_estrelas = 0.9f * limite_visao;

    //Incializando o GLFW
    if(!glfwInit()) return -1;

    // Criação da janela
    GLFWwindow* window = glfwCreateWindow(600, 600, "Super Mini Fligth Simulator - Fase 3", NULL, NULL);
    // Libera recursos se algo der errado na janela
    if(!window) {
        glfwTerminate();
        return -1;
    }
     // Associa janela criada ao contexto opengl a ser usado
    glfwMakeContextCurrent(window);
    // Registra o callback para detectar mudanças de tamanho da janela
    glfwSetWindowUserPointer(window, reinterpret_cast<float *>(limite_visao_ptr));
    glfwSetFramebufferSizeCallback(window, redimensionar);
    // Função global para processar os sinais do teclado, pois o GLFW permite apenas uma função de Callback
    glfwSetKeyCallback(window, processarTeclado);  
    
    iniciar(limite_visao);

    aviao.altura_atual = plano_proximo * 2.0f;
    aviao.posicao = {0.0f, raio_planeta * (1.0f + height_map_planeta.h(0.25f, 0.5f)) + aviao.altura_atual, 0.0f, 1.0};
    aviao.cima = aviao.posicao.normalizado();
    aviao.frente = {0.0f, 0.0f, -1.0f, 0.0f};
    float tempo_anterior = (float)glfwGetTime();
    // loop de execução
    while (!glfwWindowShouldClose(window)) {

        // Variáveis para auxiliar o movimento do avião
        float tempo_atual = (float)glfwGetTime();
        float dt = tempo_atual - tempo_anterior;
        tempo_anterior = tempo_atual;

        // Evita um salto do avião se a janela travar
        if(dt > 0.1f) dt = 0.1f;

        atualizarMovimento(aviao, dt, raio_planeta, window);

        // Atualizar física do avião para o seu movimento
        atualizarFisica(aviao, dt, raio_planeta);

		// Desenha as esferas na tela
        desenhar(raio_planeta, raio_sol, sol_x, sol_y, sol_z, raio_lua, distancia_lua, raio_estrelas, aviao);

        // Troca de buffers
        glfwSwapBuffers(window);
        // Processa eventos do loop
        glfwPollEvents();
    }
    
    // Termina todas as conexões e contextos criados pelo opengl
    glfwDestroyWindow(window);
    // Libera a memória do Heightmap após o loop
    if (height_map_planeta.mapa != nullptr) {
        stbi_image_free(height_map_planeta.mapa);
        height_map_planeta.mapa = nullptr;
    }
    glfwTerminate();
    return 0;
}