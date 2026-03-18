#ifndef MODEL_H
#define MODEL_H

#include <vector>
#include <string>
#include <map>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include "Mesh.h"

struct Node {
    std::string name;
    std::vector<unsigned int> meshIndices;
    std::vector<Node*> children;
    glm::mat4 transformation = glm::mat4(1.0f);
    bool isInstance = false;
    std::string prototypeName;
    
    // Cache for performance
    std::vector<int> cachedSubtreeMeshIndices;

    ~Node() {
        for (auto child : children) delete child;
    }
};

class Model {
public:
    std::vector<Mesh> meshes;
    std::vector<Mesh> originalMeshes; 
    std::string directory;
    std::vector<Texture> textures_loaded;
    Node* rootNode = nullptr;

    Model(std::string const &path);
    ~Model() { delete rootNode; }
    void Draw(unsigned int shaderProgram, const std::vector<int>& selectedIndices = {});
    void DrawNode(Node* node, glm::mat4 transform, unsigned int shaderProgram, const std::vector<int>& selectedIndices = {});
    void RestoreOriginals();
    bool SaveAsOBJ(const std::string& path);
    bool SaveAsSKP(const std::string& path, bool hideLines);
    bool Export(const std::string& path, const std::string& formatId); // New: Assimp export

    glm::vec3 GetMin() const { return minBound; }
    glm::vec3 GetMax() const { return maxBound; }
    glm::vec3 GetCenter() const { return (minBound + maxBound) * 0.5f; }
    float GetSize() const { return glm::length(maxBound - minBound); }

    // Selection Bounds
    void GetSelectionBounds(const std::vector<int>& selectedIndices, glm::vec3& minB, glm::vec3& maxB) const;

    // Raycast against all meshes in the model (handles hierarchy)
    bool Raycast(const glm::vec3& origin, const glm::vec3& direction, glm::vec3& hitPoint, unsigned int& meshIndex) const;
    bool RaycastNode(Node* node, const glm::mat4& parentTransform, const glm::vec3& origin, const glm::vec3& direction, float& minT, glm::vec3& hitPoint, unsigned int& meshIndex) const;

    // Hierarchy management
    void GetMeshIndicesInSubtree(Node* node, std::vector<int>& outIndices) const;
    void UpdateHierarchyCaches(Node* node); // Pre-calculate subtree mesh indices


private:
    glm::vec3 minBound = glm::vec3(1e6f);
    glm::vec3 maxBound = glm::vec3(-1e6f);
    void updateBoundingBox();
    void loadModel(std::string const &path);
    Node* processNodeHierarchy(aiNode *node, const aiScene *scene, std::map<unsigned int, unsigned int>& meshMap);
    Mesh processMesh(aiMesh *mesh, const aiScene *scene);
    std::vector<Texture> loadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName);
};

#endif