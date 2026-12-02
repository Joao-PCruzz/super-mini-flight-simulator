#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <unordered_map>
#include <cfloat>

struct Malha
{
    std::vector<GLfloat> vertices;
    std::vector<GLfloat> normais;
    std::vector<GLfloat> texels;
    GLuint textura;
};

struct Modelo
{
    std::vector<Malha> malhas;
};

Modelo carregarModelo(std::string arquivo)
{
    Modelo model;
    const struct aiScene *scene = aiImportFile(
    arquivo.c_str(),
    aiProcess_Triangulate |
    aiProcess_GenSmoothNormals |
    aiProcess_JoinIdenticalVertices
    );
    std::string prefix = "";
    const long long unsigned int idx_separator = arquivo.find_last_of("/\\");
    if (idx_separator != std::string::npos)
    {
        prefix = arquivo.substr(0, idx_separator + 1);
    }
    std::unordered_map<std::string, GLuint> cache_texturas;
    for (unsigned int i = 0; i < scene->mNumMeshes; i++)
    {
        Malha model_mesh;
        const struct aiMesh *mesh = scene->mMeshes[i];
        if (!scene)
        {
            std::cerr << "Erro ao carregar Modelo: " << aiGetErrorString() << '\n';
            return model;
        }
        const struct aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];
        if (aiGetMaterialTextureCount(material, aiTextureType_DIFFUSE) == 0)
        {
            continue;
        }
        aiString relative_path;
        material->GetTexture(aiTextureType_DIFFUSE, 0, &relative_path);
        auto it = cache_texturas.find(relative_path.C_Str());
        if (it != cache_texturas.end())
        {
            model_mesh.textura = it->second;
        }
        else
        {
            std::string full_path = prefix + relative_path.C_Str();
            std::cout << "textura: " << relative_path.C_Str() << '\n';
            model_mesh.textura = criarTextura(full_path.c_str());
            cache_texturas[relative_path.C_Str()] = model_mesh.textura;
        }
        for (unsigned int f = 0; f < mesh->mNumFaces; f++)
        {
            for (int k = 0; k < 3; k++)
            {
                unsigned int j = mesh->mFaces[f].mIndices[k];
                model_mesh.vertices.push_back(mesh->mVertices[j].x);
                model_mesh.vertices.push_back(mesh->mVertices[j].y);
                model_mesh.vertices.push_back(mesh->mVertices[j].z);
                model_mesh.normais.push_back(mesh->mNormals[j].x);
                model_mesh.normais.push_back(mesh->mNormals[j].y);
                model_mesh.normais.push_back(mesh->mNormals[j].z);
                model_mesh.texels.push_back(mesh->mTextureCoords[0][j].x);
                model_mesh.texels.push_back(mesh->mTextureCoords[0][j].y);
            }
        }
        model.malhas.push_back(model_mesh);
    }
    float min_x = FLT_MAX, min_y = FLT_MAX, min_z = FLT_MAX;
    float max_x = FLT_MIN, max_y = FLT_MIN, max_z = FLT_MIN;

    for (unsigned int i = 0; i < model.malhas.size(); i++)
    {
        const Malha& m = model.malhas[i];
        for (size_t i = 0; i + 2 < m.vertices.size(); i += 3)
        {
            min_x = std::min(min_x, m.vertices[i]);
            max_x = std::max(max_x, m.vertices[i]);
            min_y = std::min(min_y, m.vertices[i + 1]);
            max_y = std::max(max_y, m.vertices[i + 1]);
            min_z = std::min(min_z, m.vertices[i + 2]);
            max_z = std::max(max_z, m.vertices[i + 2]);
        }
    }

    float center_x = 0.5f * (min_x + max_x);
    float center_y = 0.5f * (min_y + max_y);
    float center_z = 0.5f * (min_z + max_z);
    float max_side = std::max({max_x - min_x, max_y - min_y, max_z - min_z});
    float norm_scale = (max_side > 0.0f) ? (1.0f / max_side) : 1.0f;

    for (unsigned int i = 0; i < model.malhas.size(); i++)
    {
        Malha& m = model.malhas[i];
        for (size_t i = 0; i + 2 < m.vertices.size(); i += 3)
        {
            m.vertices[i] = (m.vertices[i] - center_x) * norm_scale;
            m.vertices[i + 1] = (m.vertices[i + 1] - center_y) * norm_scale;
            m.vertices[i + 2] = (m.vertices[i + 2] - center_z) * norm_scale;
        }
    }
    aiReleaseImport(scene);
    return model;
}

void desenharModelo(Modelo model, Vetor3 position, Vetor3 foward, Vetor3 up, Vetor3 left, float scale)
{
    const GLfloat base_transformation[16] = {
        foward.coordinates[0], foward.coordinates[1], foward.coordinates[2], foward.coordinates[3], 
        left.coordinates[0], left.coordinates[1], left.coordinates[2], foward.coordinates[3], 
        up.coordinates[0], up.coordinates[1], up.coordinates[2], foward.coordinates[3], 
        0.0f, 0.0f, 0.0f, 1.0f  
    };
    glEnable(GL_TEXTURE_2D);
    glPushMatrix();
        glTranslatef(position.coordinates[0], position.coordinates[1], position.coordinates[2]);
        glMultMatrixf(base_transformation);
        //glTranslatef(0.05f, -0.002f, -0.1f);
        glRotatef(-65.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        glRotatef(-90.0f, 0.0f, 0.0f, 1.0f);
        glScalef(scale, scale, scale);
        for (unsigned int i = 0; i < model.malhas.size(); i++)
        {
            Malha &mesh = model.malhas[i];
            glBindTexture(GL_TEXTURE_2D, mesh.textura);
            glEnableClientState(GL_TEXTURE_COORD_ARRAY);
            glEnableClientState(GL_VERTEX_ARRAY);
            glEnableClientState(GL_NORMAL_ARRAY);
            glTexCoordPointer(2, GL_FLOAT, 0, mesh.texels.data());
            glVertexPointer(3, GL_FLOAT, 0, mesh.vertices.data());
            glNormalPointer(GL_FLOAT, 0, mesh.normais.data());
            glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(mesh.vertices.size() / 3));
        }
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_VERTEX_ARRAY);
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);
}