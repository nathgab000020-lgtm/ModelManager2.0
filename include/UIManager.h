#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include <imgui.h>
#include <string>
#include <vector>
#include <set>
#include "Model.h"
#include "Camera.h"

enum class RenderMode {
    Solid,
    SolidWithWireframe,
    Wireframe,
    Material
};

enum class ConstraintDisplayMode {
    DisplayAll,
    DisplayConstraints,
    HideNonOptimized
};

enum class SmoothLevel {
    Low,
    Medium,
    Strong,
    Custom
};

struct AppState {
    Model* currentModel = nullptr;
    RenderMode renderMode = RenderMode::Solid;
    bool showNormals = false;
    std::string statusMessage = "Ready";



    // --- OpenGL Display Modes ---
    ConstraintDisplayMode constraintMode = ConstraintDisplayMode::DisplayAll;
    SmoothLevel smoothLevel = SmoothLevel::Medium;
    float customSmoothAngle = 30.0f;
    bool enableTexturing = true;
    bool enableVertexColors = true;
    bool doubleSidedDisplay = false;
    bool showSelectedFaces = true;
    bool semiTransparentHidden = true;
    bool singleSpotLighting = false;

    // --- Colors and Lights ---
    glm::vec4 backgroundColor = glm::vec4(0.9f, 0.9f, 0.9f, 1.0f);
    glm::vec4 selectedFacesColor = glm::vec4(1.0f, 0.5f, 0.0f, 0.5f);
    glm::vec4 wireframeColor = glm::vec4(0.4f, 0.4f, 0.4f, 1.0f);
    glm::vec4 lightsColor = glm::vec4(0.8f, 0.8f, 0.8f, 1.0f);

    // --- Decimation Settings ---
    float decimationRatio = 0.5f;  // 0.0-1.0, where 1.0 means no decimation
    bool useDecimation = false;
    int decimateMode = 0;  // 0=Collapse, 1=UnSubdivide, 2=Planar, 3=Dissolve

    // --- Textures ---
    bool useLowResTextures = false;
    int maxTextureSize = 512;
    bool applyPerspectiveCorrection = true;
    bool useSmoothedTextures = true;
    std::vector<std::string> textureDirectories;

    // --- Navigation & View ---
    bool isFullScreen = false;
    bool useSmallIcons = false;

    // Camera (Turntable orbit controller)
    Camera camera;
    double lastMouseX, lastMouseY;
    bool isOrbiting = false;
    bool isPanning = false;
    bool isDollying = false;
    bool shiftPressed = false;
    bool ctrlPressed = false;
    bool altPressed = false;
    glm::mat4 projection;
    
    float clipStart = 0.01f;
    float clipEnd = 10000.0f;
    bool showAxis = true;
    bool zUp = true; // Z-up coordinate system for turntable

    // Selection
    std::vector<int> selectedMeshIndices;
    std::vector<Node*> selectedNodeIndices;
    bool selectInstances = true; 
    bool isMarqueeSelecting = false;
    double marqueeStartX, marqueeStartY;
    double marqueeEndX, marqueeEndY;

    void ZoomExtents() {
        if (!currentModel) return;
        float size = currentModel->GetSize();
        glm::vec3 center = currentModel->GetCenter();
        camera.pivot = center;
        camera.distance = size * 1.5f;
        if (camera.distance < 0.1f) camera.distance = 5.0f;
    }

    void FrameSelection() {
        if (!currentModel || selectedMeshIndices.empty()) {
            ZoomExtents();
            return;
        }
        glm::vec3 minB, maxB;
        currentModel->GetSelectionBounds(selectedMeshIndices, minB, maxB);
        glm::vec3 center = (minB + maxB) * 0.5f;
        float size = glm::length(maxB - minB);
        camera.pivot = center;
        camera.distance = size * 1.5f;
        if (camera.distance < 0.1f) camera.distance = 2.0f;
    }
};

class UIManager {
public:
    UIManager();
    ~UIManager();

    void Render(AppState& state);
    void SetLightTheme();

private:
    void MainMenuBar(AppState& state);
    void Toolbar(AppState& state);
    void Sidebar(AppState& state);
    void SceneTreePanel(AppState& state);
    void DrawNodeTree(Node* node, AppState& state);

    void StatusBar(AppState& state);
    void ModelInfoWindow(AppState& state);
    void DecimationPanel(AppState& state);
    void DecimationLeftPanel(AppState& state);
    void DecimationBelowMenubar(AppState& state);
    
    void OpenFileDialog(AppState& state);
    void SaveFileDialog(AppState& state);
    
    // Decimation helper functions
    void ApplyDecimationPreview(AppState& state);
    void ApplyDecimation(AppState& state, bool triangulate);
    void ResetDecimation(AppState& state);
    void DisplayMeshInfo(AppState& state);

    
};

#endif