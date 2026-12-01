#include <vector>
#include <cmath>
#include <omp.h>

// Função gaussiana para 1 dimensão
float gaussian1D(float s, float sigma)
{
    return exp(-(s * s) / (2 * sigma * sigma)) / (sqrt(2 * M_PI) * sigma);
}


// Função que gera kernel gaussiano para 1 dimensão
std::vector<float> gaussian1D_kernel(float sigma, float truncate = 4.0f)
{
    int radius = std::round(truncate * sigma);
    std::vector<float> kernel(2 * radius + 1);
    float total_weights = 0.0f;
    #pragma omp parallel for schedule(static) reduction(+:total_weights)
    for (int i = -radius; i <= radius; i++)
    {
        float weight = gaussian1D(i, sigma);
        kernel[i + radius] = weight;
        total_weights += weight;
    }
    #pragma omp parallel for schedule(static)
    for (long long unsigned int i = 0; i < kernel.size(); i++)
    {
        kernel[i] /= total_weights;
    }
    return kernel;
}

// função que converte unsigned char pra float
std::vector<float> uchar_to_float_v(unsigned char* image, int width, int height)
{
    int size = width * height;
    std::vector<float> float_image = std::vector<float>(size);
    #pragma omp parallel for schedule(static) 
    for (int k = 0; k < size; k++)
    {
        float_image[k] = (float) image[k];
    }
    return float_image;
}

// Função pra aplicar o filtro gaussiano no eixo x
std::vector<float> gaussian_filter_x(std::vector<float> &image, int width, int height, std::vector<float> &kernel)
{
    int size = width * height;
    std::vector<float> filtered_image = std::vector<float>(size);
    int radius = kernel.size() / 2;
    #pragma omp parallel for schedule(static) 
    for (int k = 0; k < size; k++)
    {
        float sum = 0.0f;
        for (int i = -radius; i <= radius; i++)
        {
            int x = ((k % width) + i) % width;
            while (x < 0)
            {
                x += width;
            }
            int y = k / width;
            sum += image[y * width + x] * kernel[i + radius];
        }
        filtered_image[k] = sum;
    }
    return filtered_image;
}

// Função pra aplicar o filtro gaussiano no eixo y
std::vector<float> gaussian_filter_y(std::vector<float> &image, int width, int height,  std::vector<float> &kernel)
{
    int size = width * height;
    std::vector<float> filtered_image = std::vector<float>(size);
    int radius = kernel.size() / 2;
    #pragma omp parallel for schedule(static) 
    for (int k = 0; k < size; k++)
    {
        float sum = 0.0f;
        for (int i = -radius; i <= radius; i++)
        {
            int y = std::clamp((k / width) + i, 0, height - 1);
            int x = k % width;
            sum += image[y * width + x] * kernel[i + radius];
        }
        filtered_image[k] = sum;
    }
    return filtered_image;
}

// Função que aplica o filtro gaussiano 2d por meio da aplicação de dois gaussianos 1d sucessivos
std::vector<float> gaussian_filter_2d(unsigned char *image, int width, int height, float sigma, float truncate = 4.0f)
{
    std::vector<float> gaussian_kernel = gaussian1D_kernel(sigma, truncate);
    std::vector<float> float_image = uchar_to_float_v(image, width, height);
    std::vector<float> filtered_image = gaussian_filter_x(float_image, width, height, gaussian_kernel);
    filtered_image = gaussian_filter_y(filtered_image, width, height, gaussian_kernel);
    return filtered_image;
}

// Mapa de altura para alterar a geometria da esfera
struct MapaElevacao {
    // imagem correspondente as alturas
    unsigned char* mapa = nullptr;
    //
    std::vector<float> mapa_suavizado;
    // dimensões da imagem
    int altura = 0;
    int largura = 0;
    // escala das alturas
    float escala = 0.0;
    // calcular altura do ponto na imagem fazendo interpolação
    float h(float u, float v) const
    {
        if (mapa == nullptr || largura <= 0 || altura <= 0) 
        {
            return 0.0f;
        }
        // Wrap horizontal e clamp vertical
        u = u - floor(u);
        v = std::clamp(v, 0.0f, 1.0f);
        float y = (altura - 1) * v;
        float x = (largura - 1) * u;
        int y0 = floor(y);
        int x0 = floor(x);
        int x1 = (x0 + 1) % largura;
        int y1 = std::min(y0 + 1, altura - 1);
        float fx0 = (float) mapa[y0 * largura + x0];
        float fx1 = (float) mapa[y0 * largura + x1];
        if (y1 != y0)
        {
            fx0 += ((y - y0) / (y1 - y0)) * ((float) mapa[y1 * largura + x0] - (float) mapa[y0 * largura + x0]);
            fx1 += ((y - y0) / (y1 - y0)) * ((float) mapa[y1 * largura + x1] - (float) mapa[y0 * largura + x1]);
        }
        float elevacao = fx0;
        if (x1 != x0)
        {
            elevacao += ((x - x0) / (x1 - x0)) * (fx1 - fx0);
        }
        float elevacao_normalizada = elevacao / UINT8_MAX;
        return elevacao_normalizada * escala;
    }
    float fh(float u, float v) const
    {
        if (mapa_suavizado.empty() || largura <= 0 || altura <= 0)
        {
            return 0.0f;
        }
        // Wrap horizontal e clamp vertical
        u = u - floor(u);
        v = std::clamp(v, 0.0f, 1.0f);
        float y = (altura - 1) * v;
        float x = (largura - 1) * u;
        int y0 = floor(y);
        int x0 = floor(x);
        int x1 = (x0 + 1) % largura;
        int y1 = std::min(y0 + 1, altura - 1);
        float fx0 = mapa_suavizado[y0 * largura + x0];
        float fx1 = mapa_suavizado[y0 * largura + x1];
        if (y1 != y0)
        {
            fx0 += ((y - y0) / (y1 - y0)) * (mapa_suavizado[y1 * largura + x0] - mapa_suavizado[y0 * largura + x0]);
            fx1 += ((y - y0) / (y1 - y0)) * (mapa_suavizado[y1 * largura + x1] - mapa_suavizado[y0 * largura + x1]);
        }
        float elevacao = fx0;
        if (x1 != x0)
        {
            elevacao += ((x - x0) / (x1 - x0)) * (fx1 - fx0);
        }
        float elevacao_normalizada = elevacao / UINT8_MAX;
        return elevacao_normalizada * escala;
    }
};

MapaElevacao criarMapaElevacao(const char* caminho, float escala, float sigma)
{
    MapaElevacao height_map;
    stbi_set_flip_vertically_on_load(true);
    int canais = 0;
    height_map.mapa = stbi_load(caminho, &height_map.largura, &height_map.altura, &canais, 1);
    height_map.escala = escala;
    if (height_map.mapa == nullptr || height_map.largura <= 0 || height_map.altura <= 0) 
    {
        std::cout << "Não foi possível carregar o heightmap em " << caminho << '\n';
        return height_map;
    }
    height_map.mapa_suavizado = gaussian_filter_2d(height_map.mapa, height_map.largura, height_map.altura, sigma);
    return height_map;
}