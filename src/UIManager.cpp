#include "UIManager.h"
#include "MeshDecimator.h"
#include <nfd.h>
#include <iostream>
#include "PluginManager.h"
#include "MeshDecimator.h"

UIManager::UIManager() {
    NFD_Init();
    SetLightTheme();
}

UIManager::~UIManager() {
    NFD_Quit();
}

void UIManager::Render(AppState& state) {
    MainMenuBar(state);
    Toolbar(state);

    // Left Panel
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x, viewport->Pos.y + 60));
    ImGui::SetNextWindowSize(ImVec2(300, viewport->Size.y - 60));
    ImGui::Begin("LeftPanel", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar);

    if (ImGui::CollapsingHeader("Decimation")) {
        DecimationPanel(state);
    }

    if (ImGui::CollapsingHeader("Scene Tree")) {
        SceneTreePanel(state);
    }

    ImGui::End();

    ModelInfoWindow(state);
    StatusBar(state);
}

void UIManager::SceneTreePanel(AppState& state) {
    if (state.currentModel && state.currentModel->rootNode) {
        DrawNodeTree(state.currentModel->rootNode, state);
    }
}

void UIManager::DrawNodeTree(Node* node, AppState& state) {
    static Node* selected_node = nullptr;

    ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick;
    if (selected_node == node) {
        node_flags |= ImGuiTreeNodeFlags_Selected;
    }

    bool node_open = ImGui::TreeNodeEx(node->name.c_str(), node_flags);
    if (ImGui::IsItemClicked()) {
        selected_node = node;
    }

    if (node_open) {
        for (Node* child : node->children) {
            DrawNodeTree(child, state);
        }
        ImGui::TreePop();
    }
}

void UIManager::SetLightTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsLight();
    style.WindowRounding = 2.0f;
    style.FrameRounding = 2.0f;
    style.ScrollbarRounding = 0;
    style.Colors[ImGuiCol_Header] = ImVec4(0.80f, 0.85f, 0.90f, 0.70f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.70f, 0.80f, 0.95f, 0.80f);
}

void UIManager::MainMenuBar(AppState& state) {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Open", "Ctrl+O")) {
                OpenFileDialog(state);
            }
            if (ImGui::MenuItem("Save As", "Ctrl+S")) {
                SaveFileDialog(state);
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Exit", "Alt+F4")) {
                // Exit functionality removed for testing
            }
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }
}

void UIManager::Toolbar(AppState& state) {
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x, viewport->Pos.y + 20));
    ImGui::SetNextWindowSize(ImVec2(viewport->Size.x, 40));
    ImGui::Begin("Toolbar", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar);

    // File Operations
    if (ImGui::Button("Open")) {
        OpenFileDialog(state);
    }
    ImGui::SameLine();
    if (ImGui::Button("Save As")) {
        SaveFileDialog(state);
    }

    ImGui::SameLine();
    ImGui::Separator();
    ImGui::SameLine();

    // Viewport Rendering
    ImGui::Text("Render Mode:");
    ImGui::SameLine();
    if (ImGui::RadioButton("Solid", state.renderMode == RenderMode::Solid)) {
        state.renderMode = RenderMode::Solid;
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Wireframe", state.renderMode == RenderMode::Wireframe)) {
        state.renderMode = RenderMode::Wireframe;
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Solid+Wire", state.renderMode == RenderMode::SolidWithWireframe)) {
        state.renderMode = RenderMode::SolidWithWireframe;
    }

    ImGui::SameLine();
    ImGui::Separator();
    ImGui::SameLine();

    // Camera Controls
    if (ImGui::Button("Zoom Extents")) {
        state.ZoomExtents();
    }
    ImGui::SameLine();
    if (ImGui::Button("Frame Selection")) {
        state.FrameSelection();
    }

    ImGui::End();
}



void UIManager::ModelInfoWindow(AppState& state) {
    // ModelInfoWindow implementation
}

void UIManager::DecimationPanel(AppState& state) {
    if (!state.currentModel) {
        ImGui::Text("Load a model to use decimation tools.");
        return;
    }

    ImGui::Text("Decimation Mode:");
    ImGui::RadioButton("Collapse", &state.decimateMode, 0);
    ImGui::SameLine();
    ImGui::RadioButton("Un-Subdivide", &state.decimateMode, 1);
    ImGui::SameLine();
    ImGui::RadioButton("Planar", &state.decimateMode, 2);

    ImGui::SliderFloat("Ratio", &state.decimationRatio, 0.0f, 1.0f);

    if (ImGui::Button("Apply Decimation")) {
        ApplyDecimation(state, true);
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset")) {
        ResetDecimation(state);
    }

    ImGui::Separator();
    DisplayMeshInfo(state);
}

void UIManager::ApplyDecimation(AppState& state, bool triangulate) {
    if (state.currentModel) {
        // First, check if we have a backup. If not, create one.
        if (state.currentModel->originalMeshes.empty()) {
            state.currentModel->originalMeshes = state.currentModel->meshes;
        }

        MeshDecimator decimator;
        DecimateSettings settings;
        settings.ratio = state.decimationRatio;
        
        if (state.decimateMode == 0) settings.mode = DecimateMode::Collapse;
        else if (state.decimateMode == 1) settings.mode = DecimateMode::UnSubdivide;
        else if (state.decimateMode == 2) settings.mode = DecimateMode::Planar;
        else if (state.decimateMode == 3) settings.mode = DecimateMode::Dissolve;

        // If no meshes are selected, decimate all meshes. Otherwise, decimate only selected.
        std::vector<int> targetIndices = state.selectedMeshIndices;
        if (targetIndices.empty()) {
            for (int i = 0; i < state.currentModel->meshes.size(); ++i) {
                targetIndices.push_back(i);
            }
        }

        int totalFacesBefore = 0;
        int totalFacesAfter = 0;

        for (int idx : targetIndices) {
            if (idx >= 0 && idx < state.currentModel->meshes.size()) {
                std::cout << "Decimating mesh " << idx << std::endl;
                Mesh* originalMesh = &state.currentModel->meshes[idx];
                totalFacesBefore += originalMesh->indices.size() / 3;
                
                std::cout << "Calling DecimateMesh..." << std::endl;
                Mesh* decimatedMesh = decimator.DecimateMesh(originalMesh, settings);
                std::cout << "DecimateMesh returned." << std::endl;

                if (decimatedMesh) {
                    std::cout << "Decimated mesh is valid. Replacing original mesh." << std::endl;
                    totalFacesAfter += decimatedMesh->indices.size() / 3;
                    state.currentModel->meshes[idx] = *decimatedMesh;
                    delete decimatedMesh;
                    std::cout << "Mesh replaced and decimated mesh deleted." << std::endl;
                } else {
                    std::cout << "Decimated mesh is null." << std::endl;
                }
            }
        }

        state.statusMessage = "Decimation applied. Faces reduced from " + std::to_string(totalFacesBefore) + " to " + std::to_string(totalFacesAfter);
    }
}

void UIManager::ResetDecimation(AppState& state) {
    if (state.currentModel) {
        // Restore from original meshes
        if (!state.currentModel->originalMeshes.empty()) {
            state.currentModel->meshes = state.currentModel->originalMeshes;
            state.statusMessage = "Decimation reset to original.";
        } else {
            state.statusMessage = "No original mesh data available to reset.";
        }
    }
}

void UIManager::DisplayMeshInfo(AppState& state) {
    if (state.currentModel) {
        int faceCount = 0;
        int vertexCount = 0;
        
        std::vector<int> targetIndices = state.selectedMeshIndices;
        if (targetIndices.empty()) {
            for (int i = 0; i < state.currentModel->meshes.size(); ++i) {
                targetIndices.push_back(i);
            }
        }

        for (int idx : targetIndices) {
            if (idx >= 0 && idx < state.currentModel->meshes.size()) {
                faceCount += state.currentModel->meshes[idx].indices.size() / 3;
                vertexCount += state.currentModel->meshes[idx].vertices.size();
            }
        }
        
        if (state.selectedMeshIndices.empty()) {
            ImGui::Text("Total Faces: %d", faceCount);
            ImGui::Text("Total Vertices: %d", vertexCount);
        } else {
            ImGui::Text("Selected Faces: %d", faceCount);
            ImGui::Text("Selected Vertices: %d", vertexCount);
        }
        ImGui::Separator();
    }
}

void UIManager::StatusBar(AppState& state) {
    // StatusBar implementation
}

void UIManager::OpenFileDialog(AppState& state) {
    nfdchar_t *outPath = NULL;
    nfdfilteritem_t filterItem[1] = { { "3D Model", "fbx,obj,gltf,dae,skp" } };
    nfdresult_t result = NFD_OpenDialog(&outPath, filterItem, 1, NULL);
    
    if (result == NFD_OKAY) {
        if (state.currentModel) delete state.currentModel;
        state.currentModel = new Model(outPath);
        state.statusMessage = "Loaded: " + std::string(outPath);
        NFD_FreePath(outPath);
    }
}

void UIManager::SaveFileDialog(AppState& state) {
    if (!state.currentModel) return;
    
    nfdchar_t *outPath = NULL;
    nfdfilteritem_t filterItem[5] = { 
        { "Wavefront OBJ", "obj" },
        { "SketchUp Model", "skp" },
        { "FBX Model", "fbx" },
        { "GLTF Model", "gltf" },
        { "Collada DAE", "dae" }
    };
    nfdresult_t result = NFD_SaveDialog(&outPath, filterItem, 5, NULL, "optimized_model");
    
    if (result == NFD_OKAY) {
        state.currentModel->SaveAsOBJ(outPath);
        state.statusMessage = "Saved: " + std::string(outPath);
        NFD_FreePath(outPath);
    }
}