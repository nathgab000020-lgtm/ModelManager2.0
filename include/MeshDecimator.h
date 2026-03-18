#ifndef MESH_DECIMATOR_H
#define MESH_DECIMATOR_H

#include "Mesh.h"
#include <vector>

enum class DecimateMode {
    Collapse,
    UnSubdivide,
    Planar,
    Dissolve
};

struct DecimateSettings {
    DecimateMode mode = DecimateMode::Collapse;
    float ratio = 0.5f;        // For Collapse mode (0.0-1.0)
    int iterations = 1;        // For UnSubdivide mode
    float angleLimit = 5.0f;   // For Planar mode (degrees)
    bool delimit = false;      // For Dissolve mode

    // Symmetry settings for Collapse mode
    bool enableSymmetry = false;
    char symmetryAxis = 'x'; // 'x', 'y', or 'z'
    float symmetryTolerance = 0.01f;
};

class MeshDecimator {
public:
    MeshDecimator();
    ~MeshDecimator();
    
    Mesh* DecimateMesh(const Mesh* inputMesh, const DecimateSettings& settings);
    
    // Individual decimation methods
    Mesh* DecimateCollapse(const Mesh* inputMesh, const DecimateSettings& settings);
    Mesh* DecimateUnSubdivide(const Mesh* inputMesh, int iterations);
    Mesh* DecimatePlanar(const Mesh* inputMesh, float angleLimit);
    Mesh* DecimateDissolve(const Mesh* inputMesh, bool delimit);
    
    // Statistics
    float CalculateMeshComplexity(const Mesh* mesh) const;
    int GetVertexCount() const { return currentVertexCount; }
    int GetFaceCount() const { return currentFaceCount; }
    float GetReductionPercentage() const { return reductionPercentage; }

private:
    int currentVertexCount;
    int currentFaceCount;
    float reductionPercentage;
    
    // Helper functions for collapse decimation
    struct Edge {
        int v1, v2;
        float cost;
        glm::vec3 collapsePosition;
        bool isValid;
    };
    
    std::vector<Edge> edges;
    
    void BuildEdgeList(const Mesh* mesh);
    float CalculateEdgeCollapseCost(const Mesh* mesh, int edgeIndex);
    glm::vec3 CalculateOptimalCollapsePosition(const Mesh* mesh, int edgeIndex);
    void PerformEdgeCollapse(Mesh* mesh, int edgeIndex);
    void UpdateEdgeCosts(Mesh* mesh, int vertexIndex);
    
    // Helper functions for other decimation methods
    bool ShouldMergeFaces(const Mesh* mesh, int face1, int face2, float angleLimit) const;
    void MergeFaces(Mesh* mesh, int face1, int face2);
    bool IsEdgeFlippable(const Mesh* mesh, int edgeIndex) const;
    void FlipEdge(Mesh* mesh, int edgeIndex);
    
    // Utility functions
    float CalculateTriangleArea(const glm::vec3& v1, const glm::vec3& v2, const glm::vec3& v3) const;
    glm::vec3 CalculateTriangleNormal(const glm::vec3& v1, const glm::vec3& v2, const glm::vec3& v3) const;
    float CalculateAngleBetweenNormals(const glm::vec3& n1, const glm::vec3& n2) const;
};

#endif // MESH_DECIMATOR_H