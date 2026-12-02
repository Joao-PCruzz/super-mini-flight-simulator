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
