// GLFW <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Model.h"
#include "Shader.h"
#include "UIManager.h"
#include "PluginManager.h"
#include "Picker.h"
#include <functional>



void error_callback(int error, const char* description) {
    std::cerr << "Error: " << description << std::endl;
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (ImGui::GetCurrentContext()) ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);
    AppState* state = (AppState*)glfwGetWindowUserPointer(window);
    if (!state || ImGui::GetIO().WantCaptureMouse) return;

    static double clickStartTime = 0;
    static double clickStartX, clickStartY;
    static double lastClickTime = 0;
    static int lastButton = -1;

    if (button == GLFW_MOUSE_BUTTON_MIDDLE) {
        if (action == GLFW_PRESS) {
            glfwGetCursorPos(window, &state->lastMouseX, &state->lastMouseY);
            if (state->shiftPressed) {
                state->isPanning = true;
            } else if (state->ctrlPressed) {
                state->isDollying = true;
            } else {
                state->isOrbiting = true;
            }
        } else if (action == GLFW_RELEASE) {
            state->isOrbiting = false;
            state->isPanning = false;
            state->isDollying = false;
        }
    } else if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            // ... marquee selection ...
            clickStartTime = glfwGetTime();
            glfwGetCursorPos(window, &clickStartX, &clickStartY);
            state->lastMouseX = clickStartX;
            state->lastMouseY = clickStartY;
            
            if (state->ctrlPressed) { // Marquee select remains ctrl+LMB
                state->isMarqueeSelecting = true;
                state->marqueeStartX = clickStartX;
                state->marqueeStartY = clickStartY;
                state->marqueeEndX = clickStartX;
                state->marqueeEndY = clickStartY;
            }
        } else if (action == GLFW_RELEASE) {
            // ... marquee release ...
            double releaseX, releaseY;
            glfwGetCursorPos(window, &releaseX, &releaseY);
            
            if (state->isMarqueeSelecting) {
                // ... marquee selection logic ...
                int width, height;
                glfwGetWindowSize(window, &width, &height);
                auto hits = Picker::PickRect((int)state->marqueeStartX, (int)state->marqueeStartY, 
                                            (int)state->marqueeEndX, (int)state->marqueeEndY, 
                                            width, height, state->camera.GetViewMatrix(), state->projection, state->currentModel);
                
                if (!state->shiftPressed) state->selectedMeshIndices.clear();
                for (auto& h : hits) {
                    bool found = false;
                    for (int idx : state->selectedMeshIndices) if (idx == (int)h.meshIndex) { found = true; break; }
                    if (!found) state->selectedMeshIndices.push_back((int)h.meshIndex);
                }
                state->isMarqueeSelecting = false;
            } else {
                // Single Click Selection
                if (glfwGetTime() - clickStartTime < 0.2 && glm::distance(glm::vec2(clickStartX, clickStartY), glm::vec2(releaseX, releaseY)) < 5.0) {
                    // ... single click pick logic ...
                    int width, height;
                    glfwGetWindowSize(window, &width, &height);

                    HitInfo hit;
                    bool picked = false;
                    if (Picker::PickAtScreen((int)releaseX, (int)releaseY, width, height, state->camera.GetViewMatrix(), state->projection, state->currentModel, hit)) {
                        picked = true;
                    }

                    if (picked) {
                        // Simple selection - just select the clicked mesh
                        if (state->shiftPressed) {
                            // Multi-selection with Shift
                            auto it = std::find(state->selectedMeshIndices.begin(), state->selectedMeshIndices.end(), hit.meshIndex);
                            if (it != state->selectedMeshIndices.end()) {
                                state->selectedMeshIndices.erase(it);
                            } else {
                                state->selectedMeshIndices.push_back(hit.meshIndex);
                            }
                        } else {
                            // Single selection
                            state->selectedMeshIndices.clear();
                            state->selectedMeshIndices.push_back(hit.meshIndex);
                        }
                    } else if (!state->shiftPressed) {
                        state->selectedMeshIndices.clear();
                    }
                }
            }
        }
    }
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    if (ImGui::GetCurrentContext()) ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);
    AppState* state = (AppState*)glfwGetWindowUserPointer(window);
    if (!state || ImGui::GetIO().WantCaptureMouse) return;

    // Turntable scroll: vertical dolly zoom
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);

    // Vertical dolly zoom - turntable style
    state->camera.Dolly((float)yoffset);
}

void cursor_position_callback(GLFWwindow* window, double xpos, double ypos) {
    if (ImGui::GetCurrentContext()) ImGui_ImplGlfw_CursorPosCallback(window, xpos, ypos);
    AppState* state = (AppState*)glfwGetWindowUserPointer(window);
    if (!state) return;

    if (state->isMarqueeSelecting) {
        state->marqueeEndX = xpos;
        state->marqueeEndY = ypos;
        return;
    }

    float xoffset = (float)(xpos - state->lastMouseX);
    float yoffset = (float)(state->lastMouseY - ypos);
    state->lastMouseX = xpos;
    state->lastMouseY = ypos;

    int width, height;
    glfwGetWindowSize(window, &width, &height);

    if (state->isOrbiting) {
        state->camera.Orbit(xoffset, yoffset);
    } else if (state->isPanning) {
        state->camera.Pan(xoffset, yoffset, width, height);
    } else if (state->isDollying) {
        // Vertical dolly zoom - turntable style
        state->camera.Dolly(yoffset * 0.1f);
    }
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (ImGui::GetCurrentContext()) ImGui_ImplGlfw_KeyCallback(window, key, scancode, action, mods);
    AppState* state = (AppState*)glfwGetWindowUserPointer(window);
    if (!state || ImGui::GetIO().WantCaptureKeyboard) return;
    
    bool isPress = (action == GLFW_PRESS || action == GLFW_REPEAT);

    if (key == GLFW_KEY_LEFT_SHIFT || key == GLFW_KEY_RIGHT_SHIFT) state->shiftPressed = isPress;
    if (key == GLFW_KEY_LEFT_CONTROL || key == GLFW_KEY_RIGHT_CONTROL) state->ctrlPressed = isPress;
    if (key == GLFW_KEY_LEFT_ALT || key == GLFW_KEY_RIGHT_ALT) state->altPressed = isPress;

    if (action == GLFW_PRESS) {
        switch (key) {
            case GLFW_KEY_A:
                if (state->ctrlPressed) {
                    state->selectedMeshIndices.clear();
                    if (state->currentModel) {
                        for (int i = 0; i < (int)state->currentModel->meshes.size(); ++i) {
                            state->selectedMeshIndices.push_back(i);
                        }
                    }
                }
                break;
            case GLFW_KEY_ESCAPE:
                state->selectedMeshIndices.clear();
                break;
            case GLFW_KEY_F: 
                state->FrameSelection();
                break;
            case GLFW_KEY_G:
                state->showAxis = !state->showAxis;
                break;
            case GLFW_KEY_TAB: state->isFullScreen = !state->isFullScreen; break;
            case GLFW_KEY_KP_0: state->ZoomExtents(); break;
            case GLFW_KEY_KP_DECIMAL: state->FrameSelection(); break;
        }
    }
}

void char_callback(GLFWwindow* window, unsigned int codepoint) {
    ImGui_ImplGlfw_CharCallback(window, codepoint);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    // Update viewport when window is resized
    glViewport(0, 0, width, height);
    
    // Also update ImGui's display size to prevent black areas
    if (ImGui::GetCurrentContext()) {
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2((float)width, (float)height);
    }
}

struct AxisGizmo {
    unsigned int VAO, VBO;
    unsigned int sphereVAO, sphereVBO, sphereEBO;
    int sphereIndexCount;

    void Init() {
        // Lines for axes - slightly longer
        float vertices[] = {
            // Positions          // Colors
            0.0f, 0.0f, 0.0f,   1.0f, 0.0f, 0.0f, // X
            1.0f, 0.0f, 0.0f,   1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f,   0.0f, 1.0f, 0.0f, // Y
            0.0f, 1.0f, 0.0f,   0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f,   0.0f, 0.0f, 1.0f, // Z
            0.0f, 0.0f, 1.0f,   0.0f, 0.0f, 1.0f
        };
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        // Larger sphere for axis tips
        std::vector<float> sphereVerts;
        std::vector<unsigned int> sphereIndices;
        const int stackCount = 12, sectorCount = 12;
        const float radius = 0.12f; // Larger radius
        for (int i = 0; i <= stackCount; ++i) {
            float stackAngle = glm::pi<float>() / 2 - i * glm::pi<float>() / stackCount;
            float xy = radius * cosf(stackAngle);
            float z = radius * sinf(stackAngle);
            for (int j = 0; j <= sectorCount; ++j) {
                float sectorAngle = j * 2 * glm::pi<float>() / sectorCount;
                sphereVerts.push_back(xy * cosf(sectorAngle));
                sphereVerts.push_back(xy * sinf(sectorAngle));
                sphereVerts.push_back(z);
            }
        }
        for (int i = 0; i < stackCount; ++i) {
            int k1 = i * (sectorCount + 1), k2 = k1 + sectorCount + 1;
            for (int j = 0; j < sectorCount; ++j, ++k1, ++k2) {
                if (i != 0) { sphereIndices.push_back(k1); sphereIndices.push_back(k2); sphereIndices.push_back(k1 + 1); }
                if (i != (stackCount - 1)) { sphereIndices.push_back(k1 + 1); sphereIndices.push_back(k2); sphereIndices.push_back(k2 + 1); }
            }
        }
        sphereIndexCount = (int)sphereIndices.size();
        glGenVertexArrays(1, &sphereVAO);
        glGenBuffers(1, &sphereVBO);
        glGenBuffers(1, &sphereEBO);
        glBindVertexArray(sphereVAO);
        glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);
        glBufferData(GL_ARRAY_BUFFER, sphereVerts.size() * sizeof(float), sphereVerts.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sphereEBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sphereIndices.size() * sizeof(unsigned int), sphereIndices.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
    }

    void Draw(Shader& shader, const glm::mat4& view, const glm::mat4& projection, bool zUp) {
        shader.use();
        shader.setMat4("view", view);
        shader.setMat4("projection", projection);

        glm::mat4 model = glm::mat4(1.0f);
        if (zUp) {
            model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        }
        
        glLineWidth(4.0f); // Thicker lines
        glBindVertexArray(VAO);
        shader.setMat4("model", model);
        shader.setBool("useUniformColor", false); 
        glDrawArrays(GL_LINES, 0, 6);

        // Draw spheres at ends
        glBindVertexArray(sphereVAO);
        shader.setBool("useUniformColor", true);
        float mainPos = 1.0f;
        float negPos = 0.75f;
        
        // Positive Axes
        shader.setVec3("uColor", glm::vec3(1.0f, 0.0f, 0.0f)); 
        shader.setMat4("model", model * glm::translate(glm::mat4(1.0f), glm::vec3(mainPos, 0.0f, 0.0f)));
        glDrawElements(GL_TRIANGLES, sphereIndexCount, GL_UNSIGNED_INT, 0);
        
        shader.setVec3("uColor", glm::vec3(0.0f, 1.0f, 0.0f)); 
        shader.setMat4("model", model * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, mainPos, 0.0f)));
        glDrawElements(GL_TRIANGLES, sphereIndexCount, GL_UNSIGNED_INT, 0);
        
        shader.setVec3("uColor", glm::vec3(0.0f, 0.0f, 1.0f)); 
        shader.setMat4("model", model * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, mainPos)));
        glDrawElements(GL_TRIANGLES, sphereIndexCount, GL_UNSIGNED_INT, 0);
        
        // Negative Axes
        shader.setVec3("uColor", glm::vec3(0.6f, 0.6f, 0.6f));
        glm::mat4 smallScale = glm::scale(glm::mat4(1.0f), glm::vec3(0.65f));
        
        shader.setMat4("model", model * glm::translate(glm::mat4(1.0f), glm::vec3(-negPos, 0.0f, 0.0f)) * smallScale);
        glDrawElements(GL_TRIANGLES, sphereIndexCount, GL_UNSIGNED_INT, 0);
        
        shader.setMat4("model", model * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -negPos, 0.0f)) * smallScale);
        glDrawElements(GL_TRIANGLES, sphereIndexCount, GL_UNSIGNED_INT, 0);
        
        shader.setMat4("model", model * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -negPos)) * smallScale);
        glDrawElements(GL_TRIANGLES, sphereIndexCount, GL_UNSIGNED_INT, 0);
        
        glLineWidth(1.0f);
    }
};

int main() {
    glfwSetErrorCallback(error_callback);
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE); // Make window resizable

    GLFWwindow* window = glfwCreateWindow(1280, 720, "ModelManager2.0 - 3D Optimization Tool", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    // Setup ImGui FIRST
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true); 
    ImGui_ImplOpenGL3_Init("#version 330");
    
    // Set initial display size for ImGui
    int windowWidth, windowHeight;
    glfwGetWindowSize(window, &windowWidth, &windowHeight);
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)windowWidth, (float)windowHeight);

    // App State and UI Manager (NOW safe because ImGui context exists)
    AppState appState;
    UIManager uiManager;

    appState.camera.zUp = true;

    // Load Plugins (Absolute path for reliability)
    std::string pluginDir = "d:\\SOFTWARES\\Coding\\ModelManager2.0\\build\\plugins\\Debug";
    std::cout << "DEBUG: Loading plugins from: " << pluginDir << std::endl;

    // HACK: Temporarily change CWD to allow plugin dependencies to be found
    char originalDir[MAX_PATH];
    GetCurrentDirectoryA(MAX_PATH, originalDir);
    SetCurrentDirectoryA(pluginDir.c_str());

    PluginManager::LoadPlugins(pluginDir);

    // Restore original CWD
    SetCurrentDirectoryA(originalDir);

    glfwSetWindowUserPointer(window, &appState);
    glfwSetKeyCallback(window, key_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetCharCallback(window, char_callback);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSwapInterval(1);

    // Load shaders
    Shader phongShader("shaders/phong.vert", "shaders/phong.frag");
    Shader axisShader("shaders/axis.vert", "shaders/axis.frag");

    if (phongShader.ID == 0) std::cerr << "CRITICAL: Failed to load phong shader!" << std::endl;
    if (axisShader.ID == 0) std::cerr << "CRITICAL: Failed to load axis shader!" << std::endl;
    else std::cout << "DEBUG: Axis shader loaded successfully, ID=" << axisShader.ID << std::endl;

    AxisGizmo axisGizmo;
    axisGizmo.Init();
    std::cout << "DEBUG: AxisGizmo initialized successfully" << std::endl;
    std::cout << "DEBUG: showAxis initial value: " << (appState.showAxis ? "true" : "false") << std::endl;

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glfwPollEvents();

        // Remove FPS keyboard navigation - turntable camera uses mouse only


        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();


        int width, height;
        glfwGetWindowSize(window, &width, &height);

        // Render UI

        uiManager.Render(appState);


        // Draw axis labels using ImGui - positioned in far lower right
        if (appState.showAxis) {
            ImGuiIO& io = ImGui::GetIO();
            float gizmoSize = 120.0f;
            float padding = 20.0f;
            float legendX = io.DisplaySize.x - gizmoSize - padding;
            float legendY = io.DisplaySize.y - gizmoSize - padding - 40.0f;
            
            ImGui::SetNextWindowPos(ImVec2(legendX, legendY), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(gizmoSize, gizmoSize), ImGuiCond_Always);
            ImGui::Begin("Axis Gizmo Bg", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoInputs);
            
            // Draw circular background like Axiom/Blender
            ImDrawList* drawList = ImGui::GetWindowDrawList();
            ImVec2 center = ImVec2(legendX + gizmoSize * 0.5f, legendY + gizmoSize * 0.5f);
            
            // Enable blending for the circle
            drawList->AddCircleFilled(center, gizmoSize * 0.45f, IM_COL32(60, 60, 60, 80), 32);
            drawList->AddCircle(center, gizmoSize * 0.45f, IM_COL32(200, 200, 200, 40), 32, 2.0f);
            
            // Draw X, Y, Z labels
            ImGui::SetWindowFontScale(1.2f);
            float offset = gizmoSize * 0.35f;
            
            // We need to project the 3D tips to 2D to place labels correctly
            // For now, let's just place them at fixed positions for a "static" legend look
            // or better yet, just match the Axiom look with colored letters.
            
            ImGui::SetCursorPos(ImVec2(gizmoSize * 0.5f + offset, gizmoSize * 0.5f - 10.0f));
            ImGui::TextColored(ImVec4(1, 0.3f, 0.3f, 1), "X");
            
            ImGui::SetCursorPos(ImVec2(gizmoSize * 0.5f - 5.0f, gizmoSize * 0.5f + offset - 15.0f));
            ImGui::TextColored(ImVec4(0.3f, 1, 0.3f, 1), "Y");
            
            ImGui::SetCursorPos(ImVec2(gizmoSize * 0.5f - 15.0f, gizmoSize * 0.5f - offset - 10.0f));
            ImGui::TextColored(ImVec4(0.3f, 0.3f, 1, 1), "Z");
            
            ImGui::SetWindowFontScale(1.0f);
            
            ImGui::End();
        }

        // Get framebuffer size and update viewport BEFORE clearing
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        
        // Disable scissor test before clearing the screen to ensure the entire window is cleared.
        glDisable(GL_SCISSOR_TEST);
        glClearColor(appState.backgroundColor.r, appState.backgroundColor.g, appState.backgroundColor.b, appState.backgroundColor.a);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);

        if (appState.doubleSidedDisplay) glDisable(GL_CULL_FACE);
        else glEnable(GL_CULL_FACE);

        // Calculate matrices once for both main scene and gizmo
        float aspect = (float)display_w / (float)display_h;
        
        if (appState.camera.isOrthographic) {
            float orthoSize = appState.camera.distance * 0.5f;
            appState.projection = glm::ortho(-orthoSize * aspect, orthoSize * aspect, -orthoSize, orthoSize, appState.clipStart, appState.clipEnd);
        } else {
            appState.projection = glm::perspective(glm::radians(appState.camera.fov), aspect, appState.clipStart, appState.clipEnd);
        }

        glm::mat4 view = appState.camera.GetViewMatrix();

        if (appState.currentModel) {
            phongShader.use();
            
            // Lighting preferences
            phongShader.setVec3("lightColor", glm::vec3(appState.lightsColor));
            phongShader.setBool("singleSpot", appState.singleSpotLighting);
            phongShader.setBool("useVertexColors", appState.enableVertexColors);
            phongShader.setBool("useTextures", appState.enableTexturing);
            phongShader.setVec4("selectionColor", appState.selectedFacesColor);
            
            // Viewport toggles
            phongShader.setBool("zUp", appState.zUp);
            phongShader.setInt("constraintMode", (int)appState.constraintMode);
             
             glm::mat4 model = glm::mat4(1.0f);

             phongShader.setMat4("view", view);
             phongShader.setMat4("model", model);
             phongShader.setMat4("projection", appState.projection);
             phongShader.setVec3("viewPos", appState.camera.GetPosition());
            
            // Set light properties
            phongShader.setVec3("dirLight.direction", glm::vec3(-0.5f, -1.0f, -0.5f));
            phongShader.setVec3("dirLight.ambient", glm::vec3(0.4f));
            phongShader.setVec3("dirLight.diffuse", glm::vec3(0.8f));
            phongShader.setVec3("dirLight.specular", glm::vec3(1.0f));

            // Render Pass 1: Solid / Material
            if (appState.renderMode == RenderMode::Solid || appState.renderMode == RenderMode::SolidWithWireframe || appState.renderMode == RenderMode::Material) {
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
                glEnable(GL_POLYGON_OFFSET_FILL);
                glPolygonOffset(1.0f, 1.0f);
                
                bool originalTexturing = appState.enableTexturing;
                if (appState.renderMode == RenderMode::Material) phongShader.setBool("useTextures", true);
                
                appState.currentModel->Draw(phongShader.ID, appState.selectedMeshIndices);
                
                if (appState.renderMode == RenderMode::Material) phongShader.setBool("useTextures", originalTexturing);
                glDisable(GL_POLYGON_OFFSET_FILL);
                
                // Draw outlines for selection
                if (!appState.selectedMeshIndices.empty()) {
                    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                    phongShader.setBool("useTextures", false);
                    unsigned int ambientLoc = glGetUniformLocation(phongShader.ID, "dirLight.ambient");
                    glUniform3f(ambientLoc, 1.0f, 1.0f, 0.0f); // Yellow
                    
                    appState.currentModel->Draw(phongShader.ID, appState.selectedMeshIndices);
                    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
                }
            }

            // Render Pass 2: Wireframe
            if (appState.renderMode == RenderMode::Wireframe || appState.renderMode == RenderMode::SolidWithWireframe) {
                glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                
                if (appState.renderMode == RenderMode::SolidWithWireframe) {
                    // Use a darker color or specific wireframe color for the overlay
                    phongShader.setVec3("dirLight.ambient", glm::vec3(0.1f)); 
                    phongShader.setVec3("dirLight.diffuse", glm::vec3(0.1f));
                }

                appState.currentModel->Draw(phongShader.ID);
                
                // Reset lighting if it was changed
                if (appState.renderMode == RenderMode::SolidWithWireframe) {
                    phongShader.setVec3("dirLight.ambient", glm::vec3(0.4f));
                    phongShader.setVec3("dirLight.diffuse", glm::vec3(0.8f));
                }
            }
            
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // Reset to default
        }

        // Draw Axis Gizmo - MOVED TO AFTER 3D RENDERING
        if (appState.showAxis) {
            glDisable(GL_DEPTH_TEST);
            glDisable(GL_SCISSOR_TEST); 
            glDisable(GL_CULL_FACE);    
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            
            ImGuiIO& io = ImGui::GetIO();
            float gizmoSizeScreen = 120.0f;
            float paddingScreen = 20.0f;
            float legendX = io.DisplaySize.x - gizmoSizeScreen - paddingScreen;
            float legendY = io.DisplaySize.y - gizmoSizeScreen - paddingScreen - 40.0f;
            
            int fbW, fbH;
            glfwGetFramebufferSize(window, &fbW, &fbH);
            float scaleX = (float)fbW / io.DisplaySize.x;
            float scaleY = (float)fbH / io.DisplaySize.y;
            
            int viewportX = (int)(legendX * scaleX);
            int viewportY = (int)((io.DisplaySize.y - (legendY + gizmoSizeScreen)) * scaleY); 
            int viewportW = (int)(gizmoSizeScreen * scaleX);
            int viewportH = (int)(gizmoSizeScreen * scaleY);
            
            GLint last_viewport[4]; glGetIntegerv(GL_VIEWPORT, last_viewport);
            glViewport(viewportX, viewportY, viewportW, viewportH);
            
            // Move camera back to see the gizmo at the origin. 
            glm::mat4 gizmoView = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -4.0f)) * glm::mat4(glm::mat3(view)); 
            glm::mat4 gizmoProj = glm::perspective(glm::radians(45.0f), 1.0f, 0.1f, 10.0f);
            
            if (appState.zUp) {
                // The rotation is now handled inside the AxisGizmo::Draw function
            }

            axisShader.use();
            axisGizmo.Draw(axisShader, gizmoView, gizmoProj, appState.zUp);
            
            glEnable(GL_DEPTH_TEST);
            glEnable(GL_SCISSOR_TEST);
            glEnable(GL_CULL_FACE);
            glViewport(last_viewport[0], last_viewport[1], (GLsizei)last_viewport[2], (GLsizei)last_viewport[3]); 
        }

        // Render ImGui LAST so it renders over everything
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    if (appState.currentModel) delete appState.currentModel;
    PluginManager::UnloadPlugins();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}