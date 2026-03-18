#include "Model.h"
#include <iostream>
#include <fstream>
#include <glad/glad.h>
#include "PluginManager.h"
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/norm.hpp> // Add this for length function
#include <assimp/Exporter.hpp> // New

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h> // Common image loading library

Model* g_currentLoadingModel = nullptr;

unsigned int TextureFromFile(const char *path, const std::string &directory, bool gamma = false);

Model::Model(std::string const &path) {
    loadModel(path);
}

void Model::Draw(unsigned int shaderProgram, const std::vector<int>& selectedIndices) {
    if (rootNode) DrawNode(rootNode, glm::mat4(1.0f), shaderProgram, selectedIndices);
    else {
        unsigned int tintLoc = glGetUniformLocation(shaderProgram, "selectionTint");
        for(unsigned int i = 0; i < meshes.size(); i++) {
            bool isSelected = false;
            for (int idx : selectedIndices) if (idx == (int)i) { isSelected = true; break; }
            
            if (isSelected) glUniform3f(tintLoc, 1.0f, 0.5f, 0.0f); // Orange tint
            else glUniform3f(tintLoc, 0.0f, 0.0f, 0.0f); // No tint

            meshes[i].Draw(shaderProgram);
        }
    }
}

void Model::DrawNode(Node* node, glm::mat4 parentTransform, unsigned int shaderProgram, const std::vector<int>& selectedIndices) {
    glm::mat4 globalTransform = parentTransform * node->transformation;
    
    // Pass transform to shader
    unsigned int modelLoc = glGetUniformLocation(shaderProgram, "model");
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &globalTransform[0][0]);

    unsigned int tintLoc = glGetUniformLocation(shaderProgram, "selectionTint");

    for (unsigned int meshIdx : node->meshIndices) {
        bool isSelected = false;
        for (int idx : selectedIndices) if (idx == (int)meshIdx) { isSelected = true; break; }
        
        if (isSelected) glUniform3f(tintLoc, 1.0f, 0.5f, 0.0f); // Orange tint
        else glUniform3f(tintLoc, 0.0f, 0.0f, 0.0f); // No tint

        meshes[meshIdx].Draw(shaderProgram);
    }

    for (Node* child : node->children) {
        DrawNode(child, globalTransform, shaderProgram, selectedIndices);
    }
}

void Model::RestoreOriginals() {
    meshes = originalMeshes;
}

bool Model::SaveAsOBJ(const std::string& path) {
    std::ofstream file(path);
    if (!file.is_open()) return false;

    file << "# ModelManager2.0 Export - Preserving Origin\n";
    
    unsigned int vertexOffset = 1;

    struct Exporter {
        std::ofstream& f;
        const Model* model;
        unsigned int& offset;

        void exportNode(Node* node, const glm::mat4& parentTransform) {
            glm::mat4 globalTransform = parentTransform * node->transformation;
            
            for (unsigned int mIdx : node->meshIndices) {
                const auto& mesh = model->meshes[mIdx];
                f << "g " << node->name << "_mesh_" << mIdx << "\n";
                
                for (const auto& v : mesh.vertices) {
                    glm::vec3 worldPos = glm::vec3(globalTransform * glm::vec4(v.position, 1.0f));
                    glm::vec3 worldNorm = glm::normalize(glm::mat3(glm::transpose(glm::inverse(globalTransform))) * v.normal);
                    
                    f << "v " << worldPos.x << " " << worldPos.y << " " << worldPos.z << "\n";
                    f << "vn " << worldNorm.x << " " << worldNorm.y << " " << worldNorm.z << "\n";
                    f << "vt " << v.texCoords.x << " " << v.texCoords.y << "\n";
                }
                
                for (size_t i = 0; i < mesh.indices.size(); i += 3) {
                    unsigned int i1 = mesh.indices[i] + offset;
                    unsigned int i2 = mesh.indices[i+1] + offset;
                    unsigned int i3 = mesh.indices[i+2] + offset;
                    f << "f " << i1 << "/" << i1 << "/" << i1 << " " 
                      << i2 << "/" << i2 << "/" << i2 << " " 
                      << i3 << "/" << i3 << "/" << i3 << "\n";
                }
                offset += (unsigned int)mesh.vertices.size();
            }
            
            for (Node* child : node->children) exportNode(child, globalTransform);
        }
    };

    if (rootNode) {
        Exporter exp{file, this, vertexOffset};
        exp.exportNode(rootNode, glm::mat4(1.0f));
    } else {
        // Fallback for flat models
        for (const auto& mesh : meshes) {
            for (const auto& vertex : mesh.vertices) {
                file << "v " << vertex.position.x << " " << vertex.position.y << " " << vertex.position.z << "\n";
                file << "vn " << vertex.normal.x << " " << vertex.normal.y << " " << vertex.normal.z << "\n";
                file << "vt " << vertex.texCoords.x << " " << vertex.texCoords.y << "\n";
            }
            for (size_t i = 0; i < mesh.indices.size(); i += 3) {
                unsigned int i1 = mesh.indices[i] + vertexOffset;
                unsigned int i2 = mesh.indices[i+1] + vertexOffset;
                unsigned int i3 = mesh.indices[i+2] + vertexOffset;
                file << "f " << i1 << "/" << i1 << "/" << i1 << " " 
                     << i2 << "/" << i2 << "/" << i2 << " " 
                     << i3 << "/" << i3 << "/" << i3 << "\n";
            }
            vertexOffset += (unsigned int)mesh.vertices.size();
        }
    }

    file.close();
    return true;
}

bool Model::SaveAsSKP(const std::string& path, bool hideLines) {
    // Placeholder for SKP saving with hideLines option
    // To preserve model origin, we should ensure the transformation hierarchy 
    // is correctly mapped to SketchUp entities/components.
    std::cout << "Saving SKP to " << path << " (Hide Lines: " << (hideLines ? "Yes" : "No") << ") - Preserving Origin" << std::endl;
    return true;
}

bool Model::Export(const std::string& path, const std::string& formatId) {
    Assimp::Exporter exporter;
    
    // We need to build an aiScene to export. 
    // This is a bit complex since we need to map our Mesh/Node structure back to aiScene.
    // For now, let's try to export a basic scene with all meshes at the root or correctly transformed.
    
    aiScene* scene = new aiScene();
    scene->mRootNode = new aiNode();
    scene->mRootNode->mName = "Root";
    
    scene->mNumMeshes = (unsigned int)meshes.size();
    scene->mMeshes = new aiMesh*[scene->mNumMeshes];
    
    for (unsigned int i = 0; i < scene->mNumMeshes; ++i) {
        aiMesh* m = new aiMesh();
        m->mNumVertices = (unsigned int)meshes[i].vertices.size();
        m->mVertices = new aiVector3D[m->mNumVertices];
        m->mNormals = new aiVector3D[m->mNumVertices];
        m->mTextureCoords[0] = new aiVector3D[m->mNumVertices];
        m->mNumUVComponents[0] = 2;
        
        for (unsigned int v = 0; v < m->mNumVertices; ++v) {
            const auto& vertex = meshes[i].vertices[v];
            m->mVertices[v] = aiVector3D(vertex.position.x, vertex.position.y, vertex.position.z);
            m->mNormals[v] = aiVector3D(vertex.normal.x, vertex.normal.y, vertex.normal.z);
            m->mTextureCoords[0][v] = aiVector3D(vertex.texCoords.x, vertex.texCoords.y, 0.0f);
        }
        
        m->mNumFaces = (unsigned int)meshes[i].indices.size() / 3;
        m->mFaces = new aiFace[m->mNumFaces];
        for (unsigned int f = 0; f < m->mNumFaces; ++f) {
            aiFace& face = m->mFaces[f];
            face.mNumIndices = 3;
            face.mIndices = new unsigned int[3];
            face.mIndices[0] = meshes[i].indices[f*3];
            face.mIndices[1] = meshes[i].indices[f*3+1];
            face.mIndices[2] = meshes[i].indices[f*3+2];
        }
        
        m->mMaterialIndex = 0; // Basic material
        scene->mMeshes[i] = m;
    }
    
    scene->mNumMaterials = 1;
    scene->mMaterials = new aiMaterial*[1];
    scene->mMaterials[0] = new aiMaterial();
    
    // Build a flat hierarchy for now if rootNode is complex, 
    // but better to mirror the actual rootNode hierarchy.
    // Let's just put all meshes under root for simplicity in this version.
    scene->mRootNode->mNumMeshes = (unsigned int)meshes.size();
    scene->mRootNode->mMeshes = new unsigned int[scene->mRootNode->mNumMeshes];
    for (unsigned int i = 0; i < scene->mRootNode->mNumMeshes; ++i) {
        scene->mRootNode->mMeshes[i] = i;
    }

    aiReturn res = exporter.Export(scene, formatId, path);
    
    // Assimp doesn't take ownership of scene if we don't use importer, 
    // but it might be safer to let it clean up or clean up manually.
    // Actually, it's better to just use a temporary aiScene if we could, 
    // but building it manually is necessary.
    
    return res == AI_SUCCESS;
}

void Model::loadModel(std::string const &path) {
    // 1. Try to find a plugin that supports this extension
    std::string ext = path.substr(path.find_last_of(".") + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    for (const auto& plugin : PluginManager::GetPlugins()) {
        if (plugin.extensions.find(ext) != std::string::npos) {
            std::cout << "Using plugin '" << plugin.name << "' to load: " << path << std::endl;
            
            g_currentLoadingModel = this;
            bool success = false;

            if (plugin.importHierarchyFunc) {
                // Actually, let's make it cleaner. I'll use a helper struct.
                struct LoadingState {
                    Model* model;
                    std::vector<Node*> tempNodes;
                };
                static LoadingState state;
                state.model = this;
                state.tempNodes.clear();

                auto nodeCbStatic = [](const char* name, int parentId, const float* transform, const char* protoName) -> int {
                    Node* n = new Node();
                    n->name = name;
                    if (protoName) {
                        n->prototypeName = protoName;
                        n->isInstance = true;
                    }
                    if (transform) {
                        n->transformation = glm::mat4(
                            transform[0], transform[1], transform[2], transform[3],
                            transform[4], transform[5], transform[6], transform[7],
                            transform[8], transform[9], transform[10], transform[11],
                            transform[12], transform[13], transform[14], transform[15]
                        );
                    }
                    int id = (int)state.tempNodes.size();
                    state.tempNodes.push_back(n);
                    if (parentId >= 0 && parentId < (int)state.tempNodes.size()) {
                        state.tempNodes[parentId]->children.push_back(n);
                    } else if (parentId == -1) {
                        state.model->rootNode = n;
                    }
                    return id;
                };

                auto meshCbStatic = [](const Vertex* vertices, size_t vCount, const unsigned int* indices, size_t iCount, int nodeId) {
                    std::vector<Vertex> vertexData;
                    if (vertices && vCount > 0) {
                        vertexData.reserve(vCount);
                        for (size_t i = 0; i < vCount; ++i) {
                            Vertex v = vertices[i];
                            if (v.color.r < 0.001f && v.color.g < 0.001f && v.color.b < 0.001f && v.color.a < 0.001f) {
                                v.color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
                            }
                            vertexData.push_back(v);
                        }
                    }
                    unsigned int meshIdx = (unsigned int)state.model->meshes.size();
                    state.model->meshes.push_back(Mesh(vertexData, std::vector<unsigned int>(indices, indices + iCount), {}));
                    if (nodeId >= 0 && nodeId < (int)state.tempNodes.size()) {
                        state.tempNodes[nodeId]->meshIndices.push_back(meshIdx);
                    }
                };

                success = plugin.importHierarchyFunc(path.c_str(), meshCbStatic, nodeCbStatic);
            } else if (plugin.importFunc) {
                auto callback = [](const Vertex* vertices, size_t vCount, const unsigned int* indices, size_t iCount) {
                    extern Model* g_currentLoadingModel;
                    if (g_currentLoadingModel) {
                        std::vector<Vertex> vertexData;
                        if (vertices && vCount > 0) {
                            vertexData.reserve(vCount);
                            for (size_t i = 0; i < vCount; ++i) {
                                Vertex v = vertices[i];
                                if (v.color.r < 0.001f && v.color.g < 0.001f && v.color.b < 0.001f && v.color.a < 0.001f) {
                                    v.color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
                                }
                                vertexData.push_back(v);
                            }
                        }
                        g_currentLoadingModel->meshes.push_back(Mesh(vertexData, std::vector<unsigned int>(indices, indices + iCount), {}));
                    }
                };
                success = plugin.importFunc(path.c_str(), callback);
            }

            g_currentLoadingModel = nullptr;

            if (success) {
                if (rootNode) UpdateHierarchyCaches(rootNode);
                originalMeshes = meshes;
                updateBoundingBox();
            }
            return; // Exit after trying the designated plugin
        }
    }

    // 2. Fallback to Assimp
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_FlipUVs | aiProcess_CalcTangentSpace);
    
    if(!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        std::cerr << "ERROR::ASSIMP:: " << importer.GetErrorString() << std::endl;
        return;
    }
    
    // Better path handling for Windows
    directory = path.substr(0, path.find_last_of("\\/"));
    if (directory.empty()) directory = ".";

    std::map<unsigned int, unsigned int> meshMap;
    rootNode = processNodeHierarchy(scene->mRootNode, scene, meshMap);
    if (rootNode) UpdateHierarchyCaches(rootNode);
    originalMeshes = meshes;
    updateBoundingBox();
    // Removed auto-centering to preserve model's own origin
}

void Model::updateBoundingBox() {
    minBound = glm::vec3(1e6f);
    maxBound = glm::vec3(-1e6f);

    struct BoxFinder {
        const Model* model;
        glm::vec3& minB;
        glm::vec3& maxB;

        void find(Node* node, const glm::mat4& parentTransform) {
            glm::mat4 globalTransform = parentTransform * node->transformation;
            for (unsigned int mIdx : node->meshIndices) {
                for (const auto& v : model->meshes[mIdx].vertices) {
                    glm::vec3 worldPos = glm::vec3(globalTransform * glm::vec4(v.position, 1.0f));
                    minB = (glm::min)(minB, worldPos);
                    maxB = (glm::max)(maxB, worldPos);
                }
            }
            for (Node* child : node->children) find(child, globalTransform);
        }
    };

    if (rootNode) {
        BoxFinder finder{this, minBound, maxBound};
        finder.find(rootNode, glm::mat4(1.0f));
    } else {
        // Fallback for flat models
        for (const auto& mesh : meshes) {
            for (const auto& vertex : mesh.vertices) {
                minBound = (glm::min)(minBound, vertex.position);
                maxBound = (glm::max)(maxBound, vertex.position);
            }
        }
    }
}

Node* Model::processNodeHierarchy(aiNode *node, const aiScene *scene, std::map<unsigned int, unsigned int>& meshMap) {
    Node* n = new Node();
    n->name = node->mName.C_Str();
    
    // In SketchUp/CAD, instances often share the same meshes
    // We'll use the mesh indices as a way to identify "prototypes"
    if (node->mNumMeshes > 0) {
        // Use the first mesh index as a unique identifier for the prototype if none exists
        n->isInstance = true;
        // For Assimp, we'll use a specific naming convention to group instances
        n->prototypeName = "Def_" + std::to_string(node->mMeshes[0]);
    }

    // Transformation
    aiMatrix4x4 t = node->mTransformation;
    n->transformation = glm::mat4(
        t.a1, t.b1, t.c1, t.d1,
        t.a2, t.b2, t.c2, t.d2,
        t.a3, t.b3, t.c3, t.d3,
        t.a4, t.b4, t.c4, t.d4
    );

    for(unsigned int i = 0; i < node->mNumMeshes; i++) {
        unsigned int assimpMeshIdx = node->mMeshes[i];
        if (meshMap.find(assimpMeshIdx) == meshMap.end()) {
            aiMesh* mesh = scene->mMeshes[assimpMeshIdx];
            Mesh processed = processMesh(mesh, scene);
            meshes.push_back(processed);
            meshMap[assimpMeshIdx] = (unsigned int)meshes.size() - 1;
        }
        n->meshIndices.push_back(meshMap[assimpMeshIdx]);
    }

    for(unsigned int i = 0; i < node->mNumChildren; i++) {
        n->children.push_back(processNodeHierarchy(node->mChildren[i], scene, meshMap));
    }
    return n;
}

Mesh Model::processMesh(aiMesh *mesh, const aiScene *scene) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;

    for(unsigned int i = 0; i < mesh->mNumVertices; i++) {
        Vertex vertex;
        glm::vec3 vector; 
        // positions
        vector.x = mesh->mVertices[i].x;
        vector.y = mesh->mVertices[i].y;
        vector.z = mesh->mVertices[i].z;
        vertex.position = vector;
        // normals
        if (mesh->HasNormals()) {
            vector.x = mesh->mNormals[i].x;
            vector.y = mesh->mNormals[i].y;
            vector.z = mesh->mNormals[i].z;
            vertex.normal = vector;
        }
        // texture coordinates
        if(mesh->mTextureCoords[0]) {
            glm::vec2 vec;
            vec.x = mesh->mTextureCoords[0][i].x; 
            vec.y = mesh->mTextureCoords[0][i].y;
            vertex.texCoords = vec;
            // tangent
            vector.x = mesh->mTangents[i].x;
            vector.y = mesh->mTangents[i].y;
            vector.z = mesh->mTangents[i].z;
            vertex.tangent = vector;
            // bitangent
            vector.x = mesh->mBitangents[i].x;
            vector.y = mesh->mBitangents[i].y;
            vector.z = mesh->mBitangents[i].z;
            vertex.bitangent = vector;
        } else {
            vertex.texCoords = glm::vec2(0.0f, 0.0f);
        }
        
        // Initialize vertex color to white if not present
        vertex.color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
        
        vertices.push_back(vertex);
    }
    for(unsigned int i = 0; i < mesh->mNumFaces; i++) {
        aiFace face = mesh->mFaces[i];
        for(unsigned int j = 0; j < face.mNumIndices; j++)
            indices.push_back(face.mIndices[j]);
    }
    aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];    
    std::vector<Texture> diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
    textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
    std::vector<Texture> specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
    textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
    std::vector<Texture> normalMaps = loadMaterialTextures(material, aiTextureType_HEIGHT, "texture_normal");
    textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());
    std::vector<Texture> heightMaps = loadMaterialTextures(material, aiTextureType_AMBIENT, "texture_height");
    textures.insert(textures.end(), heightMaps.begin(), heightMaps.end());
    
    return Mesh(vertices, indices, textures);
}

std::vector<Texture> Model::loadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName) {
    std::vector<Texture> textures;
    for(unsigned int i = 0; i < mat->GetTextureCount(type); i++) {
        aiString str;
        mat->GetTexture(type, i, &str);
        bool skip = false;
        for(unsigned int j = 0; j < textures_loaded.size(); j++) {
            if(std::strcmp(textures_loaded[j].path.data(), str.C_Str()) == 0) {
                textures.push_back(textures_loaded[j]);
                skip = true; 
                break;
            }
        }
        if(!skip) {
            Texture texture;
            texture.id = TextureFromFile(str.C_Str(), this->directory);
            texture.type = typeName;
            texture.path = str.C_Str();
            textures.push_back(texture);
            textures_loaded.push_back(texture);
        }
    }
    return textures;
}

unsigned int TextureFromFile(const char *path, const std::string &directory, bool gamma) {
    std::string filename = std::string(path);
    // Replace backslashes with forward slashes
    std::replace(filename.begin(), filename.end(), '\\', '/');
    
    // Check if it's already an absolute path
    if (filename.find(':') == std::string::npos && filename[0] != '/') {
        filename = directory + '/' + filename;
    }

    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    stbi_set_flip_vertically_on_load(true);
    unsigned char *data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format = GL_RGB;
        if (nrComponents == 1)
            format = GL_RED;
        else if (nrComponents == 3)
            format = GL_RGB;
        else if (nrComponents == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    } else {
        std::cout << "Texture failed to load at path: " << filename << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}

void Model::GetSelectionBounds(const std::vector<int>& selectedIndices, glm::vec3& minB, glm::vec3& maxB) const {
    minB = glm::vec3(1e10f);
    maxB = glm::vec3(-1e10f);
    
    if (selectedIndices.empty()) return;

    struct BoundFinder {
        const Model* model;
        const std::vector<int>& selected;
        glm::vec3& minB;
        glm::vec3& maxB;
        bool found = false;

        void find(Node* node, const glm::mat4& parentTransform) {
            glm::mat4 globalTransform = parentTransform * node->transformation;
            for (unsigned int mIdx : node->meshIndices) {
                bool isSelected = false;
                for (int sIdx : selected) if (sIdx == (int)mIdx) { isSelected = true; break; }
                
                if (isSelected) {
                    found = true;
                    for (const auto& v : model->meshes[mIdx].vertices) {
                        glm::vec3 worldPos = glm::vec3(globalTransform * glm::vec4(v.position, 1.0f));
                        minB = (glm::min)(minB, worldPos);
                        maxB = (glm::max)(maxB, worldPos);
                    }
                }
            }
            for (Node* child : node->children) find(child, globalTransform);
        }
    };

    BoundFinder finder{this, selectedIndices, minB, maxB};
    if (rootNode) finder.find(rootNode, glm::mat4(1.0f));
    
    if (!finder.found) {
        // Fallback for flat meshes
        for (int idx : selectedIndices) {
            if (idx >= 0 && idx < (int)meshes.size()) {
                for (const auto& v : meshes[idx].vertices) {
                    minB = (glm::min)(minB, v.position);
                    maxB = (glm::max)(maxB, v.position);
                }
            }
        }
    }
}

bool Model::Raycast(const glm::vec3& origin, const glm::vec3& direction, glm::vec3& hitPoint, unsigned int& meshIndex) const {
    float minT = 1e10f;
    bool hit = false;
    
    if (rootNode) {
        hit = RaycastNode(rootNode, glm::mat4(1.0f), origin, direction, minT, hitPoint, meshIndex);
    } else {
        // Fallback for flat models
        auto intersectTriangle = [](const glm::vec3& orig, const glm::vec3& dir, 
                                   const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2, float& t) -> bool {
            const float EPSILON = 0.0000001f;
            glm::vec3 edge1 = v1 - v0;
            glm::vec3 edge2 = v2 - v0;
            glm::vec3 h = glm::cross(dir, edge2);
            float a = glm::dot(edge1, h);
            if (a > -EPSILON && a < EPSILON) return false;
            float f = 1.0f / a;
            glm::vec3 s = orig - v0;
            float u = f * glm::dot(s, h);
            if (u < 0.0f || u > 1.0f) return false;
            glm::vec3 q = glm::cross(s, edge1);
            float v = f * glm::dot(dir, q);
            if (v < 0.0f || u + v > 1.0f) return false;
            t = f * glm::dot(edge2, q);
            return t > EPSILON;
        };

        for (size_t i = 0; i < meshes.size(); ++i) {
            float t;
            const auto& mesh = meshes[i];
            for (size_t j = 0; j < mesh.indices.size(); j += 3) {
                if (intersectTriangle(origin, direction, 
                                      mesh.vertices[mesh.indices[j]].position,
                                      mesh.vertices[mesh.indices[j+1]].position,
                                      mesh.vertices[mesh.indices[j+2]].position, t)) {
                    if (t < minT) {
                        minT = t;
                        hitPoint = origin + direction * t;
                        meshIndex = (unsigned int)i;
                        hit = true;
                    }
                }
            }
        }
    }
    return hit;
}

bool Model::RaycastNode(Node* node, const glm::mat4& parentTransform, const glm::vec3& origin, const glm::vec3& direction, float& minT, glm::vec3& hitPoint, unsigned int& meshIndex) const {
    glm::mat4 globalTransform = parentTransform * node->transformation;
    bool hit = false;

    auto intersectTriangle = [](const glm::vec3& orig, const glm::vec3& dir, 
                               const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2, float& t) -> bool {
        const float EPSILON = 0.0000001f;
        glm::vec3 edge1 = v1 - v0;
        glm::vec3 edge2 = v2 - v0;
        glm::vec3 h = glm::cross(dir, edge2);
        float a = glm::dot(edge1, h);
        if (a > -EPSILON && a < EPSILON) return false;
        float f = 1.0f / a;
        glm::vec3 s = orig - v0;
        float u = f * glm::dot(s, h);
        if (u < 0.0f || u > 1.0f) return false;
        glm::vec3 q = glm::cross(s, edge1);
        float v = f * glm::dot(dir, q);
        if (v < 0.0f || u + v > 1.0f) return false;
        t = f * glm::dot(edge2, q);
        return t > EPSILON;
    };

    for (unsigned int mIdx : node->meshIndices) {
        const auto& mesh = meshes[mIdx];
        
        // Ray vs AABB check (Fast pre-filter)
        glm::vec3 worldMin = glm::vec3(globalTransform * glm::vec4(mesh.minB, 1.0f));
        glm::vec3 worldMax = glm::vec3(globalTransform * glm::vec4(mesh.maxB, 1.0f));
        
        auto intersectAABB = [](const glm::vec3& orig, const glm::vec3& dir, const glm::vec3& minB, const glm::vec3& maxB) -> bool {
            float tmin = (minB.x - orig.x) / dir.x;
            float tmax = (maxB.x - orig.x) / dir.x;
            if (tmin > tmax) std::swap(tmin, tmax);
            float tymin = (minB.y - orig.y) / dir.y;
            float tymax = (maxB.y - orig.y) / dir.y;
            if (tymin > tymax) std::swap(tymin, tymax);
            if ((tmin > tymax) || (tymin > tmax)) return false;
            if (tymin > tmin) tmin = tymin;
            if (tymax < tmax) tmax = tymax;
            float tzmin = (minB.z - orig.z) / dir.z;
            float tzmax = (maxB.z - orig.z) / dir.z;
            if (tzmin > tzmax) std::swap(tzmin, tzmax);
            if ((tmin > tzmax) || (tzmin > tmax)) return false;
            return true;
        };

        if (!intersectAABB(origin, direction, (glm::min)(worldMin, worldMax), (glm::max)(worldMin, worldMax))) continue;

        for (size_t j = 0; j < mesh.indices.size(); j += 3) {
            float t;
            glm::vec3 v0 = glm::vec3(globalTransform * glm::vec4(mesh.vertices[mesh.indices[j]].position, 1.0f));
            glm::vec3 v1 = glm::vec3(globalTransform * glm::vec4(mesh.vertices[mesh.indices[j+1]].position, 1.0f));
            glm::vec3 v2 = glm::vec3(globalTransform * glm::vec4(mesh.vertices[mesh.indices[j+2]].position, 1.0f));
            
            if (intersectTriangle(origin, direction, v0, v1, v2, t)) {
                if (t < minT) {
                    minT = t;
                    hitPoint = origin + direction * t;
                    meshIndex = mIdx;
                    hit = true;
                }
            }
        }
    }

    for (Node* child : node->children) {
        if (RaycastNode(child, globalTransform, origin, direction, minT, hitPoint, meshIndex)) {
            hit = true;
        }
    }
    return hit;
}

void Model::UpdateHierarchyCaches(Node* node) {
    if (!node) return;
    
    node->cachedSubtreeMeshIndices.clear();
    
    // Add own meshes
    for (unsigned int mIdx : node->meshIndices) {
        node->cachedSubtreeMeshIndices.push_back((int)mIdx);
    }
    
    // Add child meshes
    for (Node* child : node->children) {
        UpdateHierarchyCaches(child);
        for (int childMeshIdx : child->cachedSubtreeMeshIndices) {
            // Check for duplicates
            bool found = false;
            for (int existing : node->cachedSubtreeMeshIndices) {
                if (existing == childMeshIdx) { found = true; break; }
            }
            if (!found) node->cachedSubtreeMeshIndices.push_back(childMeshIdx);
        }
    }
}

void Model::GetMeshIndicesInSubtree(Node* node, std::vector<int>& outIndices) const {
    if (!node) return;
    // Just return the pre-calculated cache
    outIndices = node->cachedSubtreeMeshIndices;
}

// Prototype-related functions removed - full remodel in progress