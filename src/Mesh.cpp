#include "Mesh.h"
#include <glad/glad.h>
#include <string>

Mesh::Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<Texture> textures) {
    this->vertices = vertices;
    this->indices = indices;
    this->textures = textures;
    
    for(const auto& v : vertices) {
        minB = glm::min(minB, v.position);
        maxB = glm::max(maxB, v.position);
    }
    
    setupMesh();
}

Mesh::~Mesh() {
    if (VAO) glDeleteVertexArrays(1, &VAO);
    if (VBO) glDeleteBuffers(1, &VBO);
    if (EBO) glDeleteBuffers(1, &EBO);
}

Mesh::Mesh(const Mesh& other) : 
    vertices(other.vertices), 
    indices(other.indices), 
    textures(other.textures),
    minB(other.minB), maxB(other.maxB) 
{
    setupMesh(); // Create new OpenGL resources for the copy
}

Mesh& Mesh::operator=(const Mesh& other) {
    if (this != &other) {
        if (VAO) glDeleteVertexArrays(1, &VAO);
        if (VBO) glDeleteBuffers(1, &VBO);
        if (EBO) glDeleteBuffers(1, &EBO);

        vertices = other.vertices;
        indices = other.indices;
        textures = other.textures;
        minB = other.minB;
        maxB = other.maxB;

        setupMesh(); // Create new OpenGL resources for the copy
    }
    return *this;
}

Mesh::Mesh(Mesh&& other) noexcept : 
    vertices(std::move(other.vertices)), 
    indices(std::move(other.indices)), 
    textures(std::move(other.textures)),
    VAO(other.VAO), VBO(other.VBO), EBO(other.EBO),
    minB(other.minB), maxB(other.maxB) 
{
    other.VAO = other.VBO = other.EBO = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
    if (this != &other) {
        if (VAO) glDeleteVertexArrays(1, &VAO);
        if (VBO) glDeleteBuffers(1, &VBO);
        if (EBO) glDeleteBuffers(1, &EBO);

        vertices = std::move(other.vertices);
        indices = std::move(other.indices);
        textures = std::move(other.textures);
        VAO = other.VAO;
        VBO = other.VBO;
        EBO = other.EBO;
        minB = other.minB;
        maxB = other.maxB;

        other.VAO = other.VBO = other.EBO = 0;
    }
    return *this;
}

void Mesh::setupMesh() {
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

    // vertex positions
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    // vertex normals
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    // vertex texture coords
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoords));
    // vertex tangent
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, tangent));
    // vertex bitangent
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, bitangent));
    // vertex color
    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, color));

    glBindVertexArray(0);
}

void Mesh::Draw(unsigned int shaderProgram) const {
    // bind appropriate textures
    unsigned int diffuseNr = 1;
    bool hasDiffuse = false;
    
    for (unsigned int i = 0; i < textures.size(); i++) {
        glActiveTexture(GL_TEXTURE0 + i); 
        std::string name = textures[i].type;
        
        if (name == "texture_diffuse") {
            glUniform1i(glGetUniformLocation(shaderProgram, "material.diffuse"), i);
            glBindTexture(GL_TEXTURE_2D, textures[i].id);
            hasDiffuse = true;
        }
    }
    
    glUniform1i(glGetUniformLocation(shaderProgram, "material.hasDiffuse"), hasDiffuse ? 1 : 0);
    glUniform1f(glGetUniformLocation(shaderProgram, "material.shininess"), 32.0f);

    // draw mesh
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, static_cast<unsigned int>(indices.size()), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    glActiveTexture(GL_TEXTURE0);
}
