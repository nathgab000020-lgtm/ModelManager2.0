#include "MeshDecimator.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <unordered_map>
#include <set>
#include <meshoptimizer.h>

MeshDecimator::MeshDecimator() : currentVertexCount(0), currentFaceCount(0), reductionPercentage(0.0f) {
}

MeshDecimator::~MeshDecimator() {
}

Mesh* MeshDecimator::DecimateMesh(const Mesh* inputMesh, const DecimateSettings& settings) {
    currentVertexCount = inputMesh->vertices.size();
    currentFaceCount = inputMesh->indices.size() / 3;
    
    switch (settings.mode) {
        case DecimateMode::Collapse:
            return DecimateCollapse(inputMesh, settings);
        case DecimateMode::UnSubdivide:
            return DecimateUnSubdivide(inputMesh, settings.iterations);
        case DecimateMode::Planar:
            return DecimatePlanar(inputMesh, settings.angleLimit);
        case DecimateMode::Dissolve:
            return DecimateDissolve(inputMesh, settings.delimit);
        default:
            return nullptr;
    }
}

Mesh* MeshDecimator::DecimateCollapse(const Mesh* inputMesh, const DecimateSettings& settings) {
    if (settings.ratio <= 0.0f || settings.ratio >= 1.0f || inputMesh->vertices.empty() || inputMesh->indices.empty()) {
        return new Mesh(inputMesh->vertices, inputMesh->indices, inputMesh->textures);
    }
    if (settings.ratio < 0.1f) {
        std::cout << "Warning: Decimation ratio is less than 0.1. This may cause significant UV stretching and other artifacts." << std::endl;
    }


    std::vector<unsigned int> vertex_locks;
    if (settings.enableSymmetry) {
        std::unordered_map<int, int> symmetryMap;
        std::vector<bool> visited(inputMesh->vertices.size(), false);

        for (size_t i = 0; i < inputMesh->vertices.size(); ++i) {
            if (visited[i]) continue;

            glm::vec3 p1 = inputMesh->vertices[i].position;
            glm::vec3 p2_sym = p1;

            if (settings.symmetryAxis == 'x') p2_sym.x = -p2_sym.x;
            else if (settings.symmetryAxis == 'y') p2_sym.y = -p2_sym.y;
            else if (settings.symmetryAxis == 'z') p2_sym.z = -p2_sym.z;

            for (size_t j = i + 1; j < inputMesh->vertices.size(); ++j) {
                if (visited[j]) continue;

                glm::vec3 p2 = inputMesh->vertices[j].position;
                if (glm::distance(p2, p2_sym) < settings.symmetryTolerance) {
                    symmetryMap[i] = j;
                    symmetryMap[j] = i;
                    visited[i] = true;
                    visited[j] = true;
                    break;
                }
            }
        }
        
        std::cout << "Found " << symmetryMap.size() / 2 << " symmetrical pairs." << std::endl;

        // Lock symmetrical vertices
        vertex_locks.reserve(symmetryMap.size());
        for (auto const& [v1, v2] : symmetryMap) {
            vertex_locks.push_back(v1);
        }
    }

    // Attribute-aware simplification
    meshopt_VertexAttribute attributes[] = {
        { "position", offsetof(Vertex, position), sizeof(Vertex), meshopt_AttributeFormat_Float3 },
        { "normal", offsetof(Vertex, normal), sizeof(Vertex), meshopt_AttributeFormat_Float3 },
        { "texcoord", offsetof(Vertex, texCoords), sizeof(Vertex), meshopt_AttributeFormat_Float2 }
    };
    
    float attribute_weights[] = { 1.0f, 0.5f, 1.5f }; // position, normal, texcoord
    
    std::vector<unsigned int> destination_indices(inputMesh->indices.size());

    size_t result_index_count = meshopt_simplifyWithAttributes(
        destination_indices.data(),
        inputMesh->indices.data(),
        inputMesh->indices.size(),
        &inputMesh->vertices[0].position.x, // Pointer to the start of the vertex data
        inputMesh->vertices.size(),
        sizeof(Vertex), // Stride of the vertex struct
        attributes,
        sizeof(attributes) / sizeof(attributes[0]),
        attribute_weights, // Attribute weights
        target_index_count,
        target_error,
        0, // No special options
        vertex_locks.data(),
        vertex_locks.size()
    );
    
    destination_indices.resize(result_index_count);

    // Create new vertices based on simplified indices
    std::vector<Vertex> finalVertices;
    std::vector<unsigned int> finalIndices;
    std::unordered_map<unsigned int, unsigned int> vertexMap;

    for (size_t i = 0; i < result_index_count; ++i) {
        unsigned int oldIndex = destination_indices[i];
        if (vertexMap.find(oldIndex) == vertexMap.end()) {
            vertexMap[oldIndex] = finalVertices.size();
            finalVertices.push_back(inputMesh->vertices[oldIndex]);
        }
        finalIndices.push_back(vertexMap[oldIndex]);
    }
    
    reductionPercentage = (1.0f - static_cast<float>(finalIndices.size()) / static_cast<float>(inputMesh->indices.size())) * 100.0f;
    currentVertexCount = finalVertices.size();
    currentFaceCount = finalIndices.size() / 3;
    
    return new Mesh(finalVertices, finalIndices, inputMesh->textures);
}

Mesh* MeshDecimator::DecimateUnSubdivide(const Mesh* inputMesh, int iterations) {
    if (iterations <= 0 || inputMesh->vertices.empty() || inputMesh->indices.empty()) {
        return new Mesh(inputMesh->vertices, inputMesh->indices, inputMesh->textures);
    }

    std::cout << "Running Un-Subdivide..." << std::endl;

    std::vector<Vertex> currentVertices = inputMesh->vertices;
    std::vector<unsigned int> currentIndices = inputMesh->indices;

    for (int iter = 0; iter < iterations; ++iter) {
        std::vector<unsigned int> simplified_indices(currentIndices.size());
        size_t new_index_count = meshopt_simplify_sloppy(simplified_indices.data(), currentIndices.data(), currentIndices.size(), &currentVertices[0].position.x, currentVertices.size(), sizeof(Vertex), currentIndices.size() / 2, 1e-2f);
        simplified_indices.resize(new_index_count);

        // Rebuild the mesh with the new indices
        std::vector<Vertex> nextVertices;
        std::vector<unsigned int> nextIndices;
        std::unordered_map<unsigned int, unsigned int> vertexMap;

        for (unsigned int index : simplified_indices) {
            if (vertexMap.find(index) == vertexMap.end()) {
                vertexMap[index] = nextVertices.size();
                nextVertices.push_back(currentVertices[index]);
            }
            nextIndices.push_back(vertexMap[index]);
        }
        currentVertices = nextVertices;
        currentIndices = nextIndices;
    }

    reductionPercentage = (1.0f - static_cast<float>(currentIndices.size()) / static_cast<float>(inputMesh->indices.size())) * 100.0f;
    currentVertexCount = currentVertices.size();
    currentFaceCount = currentIndices.size() / 3;

    return new Mesh(currentVertices, currentIndices, inputMesh->textures);
}

Mesh* MeshDecimator::DecimatePlanar(const Mesh* inputMesh, float angleLimit) {
    if (angleLimit <= 0.0f || inputMesh->vertices.empty() || inputMesh->indices.empty()) {
        return new Mesh(inputMesh->vertices, inputMesh->indices, inputMesh->textures);
    }

    std::cout << "Running Planar decimation..." << std::endl;

    std::vector<unsigned int> simplified_indices(inputMesh->indices.size());
    size_t new_index_count = meshopt_simplify_sloppy(simplified_indices.data(), inputMesh->indices.data(), inputMesh->indices.size(), &inputMesh->vertices[0].position.x, inputMesh->vertices.size(), sizeof(Vertex), inputMesh->indices.size(), angleLimit);
    simplified_indices.resize(new_index_count);

    std::vector<Vertex> finalVertices;
    std::vector<unsigned int> finalIndices;
    std::unordered_map<unsigned int, unsigned int> vertexMap;

    for (unsigned int index : simplified_indices) {
        if (vertexMap.find(index) == vertexMap.end()) {
            vertexMap[index] = finalVertices.size();
            finalVertices.push_back(inputMesh->vertices[index]);
        }
        finalIndices.push_back(vertexMap[index]);
    }

    reductionPercentage = (1.0f - static_cast<float>(finalIndices.size()) / static_cast<float>(inputMesh->indices.size())) * 100.0f;
    currentVertexCount = finalVertices.size();
    currentFaceCount = finalIndices.size() / 3;

    return new Mesh(finalVertices, finalIndices, inputMesh->textures);
}

Mesh* MeshDecimator::DecimateDissolve(const Mesh* inputMesh, bool delimit) {
    if (inputMesh->vertices.empty()) {
        return new Mesh(inputMesh->vertices, inputMesh->indices, inputMesh->textures);
    }
    
    std::vector<Vertex> vertices = inputMesh->vertices;
    std::vector<unsigned int> indices = inputMesh->indices;
    
    // Simple dissolution: remove faces that are very small
    float areaThreshold = 0.001f; // Minimum area threshold
    
    std::vector<unsigned int> finalIndices;
    for (int i = 0; i < indices.size(); i += 3) {
        glm::vec3 v1 = vertices[indices[i]].position;
        glm::vec3 v2 = vertices[indices[i + 1]].position;
        glm::vec3 v3 = vertices[indices[i + 2]].position;
        
        float area = CalculateTriangleArea(v1, v2, v3);
        if (area > areaThreshold) {
            // Keep faces larger than threshold
            finalIndices.push_back(indices[i]);
            finalIndices.push_back(indices[i + 1]);
            finalIndices.push_back(indices[i + 2]);
        }
    }
    
    reductionPercentage = (1.0f - static_cast<float>(finalIndices.size()) / static_cast<float>(inputMesh->indices.size())) * 100.0f;
    currentVertexCount = vertices.size();
    currentFaceCount = finalIndices.size() / 3;
    
    return new Mesh(vertices, finalIndices, inputMesh->textures);
}

float MeshDecimator::CalculateMeshComplexity(const Mesh* mesh) const {
    if (!mesh || mesh->vertices.empty()) return 0.0f;
    
    // Simple complexity metric: vertices per unit volume
    glm::vec3 minBounds(1e6f), maxBounds(-1e6f);
    for (const auto& vertex : mesh->vertices) {
        minBounds = glm::min(minBounds, vertex.position);
        maxBounds = glm::max(maxBounds, vertex.position);
    }
    
    glm::vec3 dimensions = maxBounds - minBounds;
    float volume = dimensions.x * dimensions.y * dimensions.z;
    if (volume <= 0.0f) volume = 1.0f;
    
    return static_cast<float>(mesh->vertices.size()) / volume;
}

float MeshDecimator::CalculateTriangleArea(const glm::vec3& v1, const glm::vec3& v2, const glm::vec3& v3) const {
    glm::vec3 edge1 = v2 - v1;
    glm::vec3 edge2 = v3 - v1;
    glm::vec3 crossProduct = glm::cross(edge1, edge2);
    return 0.5f * glm::length(crossProduct);
}

glm::vec3 MeshDecimator::CalculateTriangleNormal(const glm::vec3& v1, const glm::vec3& v2, const glm::vec3& v3) const {
    glm::vec3 edge1 = v2 - v1;
    glm::vec3 edge2 = v3 - v1;
    return glm::normalize(glm::cross(edge1, edge2));
}

float MeshDecimator::CalculateAngleBetweenNormals(const glm::vec3& n1, const glm::vec3& n2) const {
    float dotProduct = glm::dot(n1, n2);
    dotProduct = glm::clamp(dotProduct, -1.0f, 1.0f);
    return acos(dotProduct);
}