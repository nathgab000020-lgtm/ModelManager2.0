#include <iostream>
#include <vector>
#include "include/MeshDecimator.h"
#include "include/Mesh.h"

int main() {
    std::cout << "Testing MeshDecimator..." << std::endl;
    
    // Create a simple test mesh (a cube)
    std::vector<Vertex> vertices = {
        // Front face
        {glm::vec3(-1.0f, -1.0f,  1.0f), glm::vec3(0.0f, 0.0f, 1.0f), glm::vec2(0.0f, 0.0f)},
        {glm::vec3( 1.0f, -1.0f,  1.0f), glm::vec3(0.0f, 0.0f, 1.0f), glm::vec2(1.0f, 0.0f)},
        {glm::vec3( 1.0f,  1.0f,  1.0f), glm::vec3(0.0f, 0.0f, 1.0f), glm::vec2(1.0f, 1.0f)},
        {glm::vec3(-1.0f,  1.0f,  1.0f), glm::vec3(0.0f, 0.0f, 1.0f), glm::vec2(0.0f, 1.0f)},
        
        // Back face
        {glm::vec3(-1.0f, -1.0f, -1.0f), glm::vec3(0.0f, 0.0f, -1.0f), glm::vec2(1.0f, 0.0f)},
        {glm::vec3( 1.0f, -1.0f, -1.0f), glm::vec3(0.0f, 0.0f, -1.0f), glm::vec2(0.0f, 0.0f)},
        {glm::vec3( 1.0f,  1.0f, -1.0f), glm::vec3(0.0f, 0.0f, -1.0f), glm::vec2(0.0f, 1.0f)},
        {glm::vec3(-1.0f,  1.0f, -1.0f), glm::vec3(0.0f, 0.0f, -1.0f), glm::vec2(1.0f, 1.0f)}
    };
    
    std::vector<unsigned int> indices = {
        // Front face
        0, 1, 2, 2, 3, 0,
        // Back face
        4, 7, 6, 6, 5, 4,
        // Left face
        4, 0, 3, 3, 7, 4,
        // Right face
        1, 5, 6, 6, 2, 1,
        // Top face
        3, 2, 6, 6, 7, 3,
        // Bottom face
        4, 5, 1, 1, 0, 4
    };
    
    std::vector<Texture> textures; // Empty for this test
    
    Mesh* testMesh = new Mesh(vertices, indices, textures);
    
    std::cout << "Original mesh: " << testMesh->vertices.size() << " vertices, " 
              << testMesh->indices.size() / 3 << " triangles" << std::endl;
    
    // Test decimation
    MeshDecimator decimator;
    
    // Test collapse mode
    std::cout << "\nTesting Collapse mode (50% ratio)..." << std::endl;
    DecimateSettings settings;
    settings.mode = DecimateMode::Collapse;
    settings.ratio = 0.5f;
    
    Mesh* decimatedMesh = decimator.DecimateMesh(testMesh, settings);
    
    if (decimatedMesh) {
        std::cout << "Decimated mesh: " << decimatedMesh->vertices.size() << " vertices, " 
                  << decimatedMesh->indices.size() / 3 << " triangles" << std::endl;
        std::cout << "Reduction: " << decimator.GetReductionPercentage() << "%" << std::endl;
        delete decimatedMesh;
    } else {
        std::cout << "Decimation failed!" << std::endl;
    }
    
    // Test other modes
    std::cout << "\nTesting Un-Subdivide mode (1 iteration)..." << std::endl;
    settings.mode = DecimateMode::UnSubdivide;
    settings.iterations = 1;
    
    decimatedMesh = decimator.DecimateMesh(testMesh, settings);
    
    if (decimatedMesh) {
        std::cout << "Decimated mesh: " << decimatedMesh->vertices.size() << " vertices, " 
                  << decimatedMesh->indices.size() / 3 << " triangles" << std::endl;
        delete decimatedMesh;
    } else {
        std::cout << "Decimation failed!" << std::endl;
    }
    
    delete testMesh;
    
    std::cout << "\nMeshDecimator test completed!" << std::endl;
    return 0;
}