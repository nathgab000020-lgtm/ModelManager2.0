#include "Picker.h"
#include <glad/glad.h>
#include "Shader.h"
#include <iostream>

Picker::Picker() : fbo(0), colorTexture(0), depthTexture(0), currentWidth(0), currentHeight(0) {}

Picker::~Picker() {
    if (fbo) glDeleteFramebuffers(1, &fbo);
    if (colorTexture) glDeleteTextures(1, &colorTexture);
    if (depthTexture) glDeleteTextures(1, &depthTexture);
}

void Picker::setupFBO(int width, int height) {
    if (width == currentWidth && height == currentHeight) return;
    
    if (fbo) glDeleteFramebuffers(1, &fbo);
    if (colorTexture) glDeleteTextures(1, &colorTexture);
    if (depthTexture) glDeleteTextures(1, &depthTexture);

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    glGenTextures(1, &colorTexture);
    glBindTexture(GL_TEXTURE_2D, colorTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTexture, 0);

    glGenTextures(1, &depthTexture);
    glBindTexture(GL_TEXTURE_2D, depthTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTexture, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "Error: Picking Framebuffer not complete!" << std::endl;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    currentWidth = width;
    currentHeight = height;
}

bool Picker::PickAtScreen(int x, int y, int width, int height, 
                        const glm::mat4& view, const glm::mat4& projection, 
                        const Model* model, HitInfo& hitInfo) {
    if (!model) return false;

    float nx = (2.0f * (float)x) / width - 1.0f;
    float ny = 1.0f - (2.0f * (float)y) / height;

    glm::mat4 invProjView = glm::inverse(projection * view);
    glm::vec4 nearPoint = invProjView * glm::vec4(nx, ny, -1.0f, 1.0f);
    glm::vec4 farPoint = invProjView * glm::vec4(nx, ny, 1.0f, 1.0f);
    glm::vec3 rayOrigin = glm::vec3(nearPoint) / nearPoint.w;
    glm::vec3 rayDir = glm::normalize(glm::vec3(farPoint) / farPoint.w - rayOrigin);

    unsigned int meshIdx;
    if (model->Raycast(rayOrigin, rayDir, hitInfo.hitPoint, meshIdx)) {
        hitInfo.meshIndex = meshIdx;
        hitInfo.distance = glm::distance(rayOrigin, hitInfo.hitPoint);
        return true;
    }
    return false;
}

std::vector<HitInfo> Picker::PickRect(int x0, int y0, int x1, int y1, 
                                    int width, int height, 
                                    const glm::mat4& view, const glm::mat4& projection, 
                                    const Model* model) {
    std::vector<HitInfo> hits;
    if (!model) return hits;

    float nx0 = (2.0f * (float)x0) / width - 1.0f;
    float ny0 = 1.0f - (2.0f * (float)y0) / height;
    float nx1 = (2.0f * (float)x1) / width - 1.0f;
    float ny1 = 1.0f - (2.0f * (float)y1) / height;

    float minX = std::min(nx0, nx1);
    float maxX = std::max(nx0, nx1);
    float minY = std::min(ny0, ny1);
    float maxY = std::max(ny0, ny1);

    glm::mat4 pv = projection * view;

    struct RectChecker {
        const Model* model;
        const glm::mat4& pv;
        float minX, maxX, minY, maxY;
        std::vector<HitInfo>& hits;

        void check(Node* node, const glm::mat4& parentTransform) {
            glm::mat4 globalTransform = parentTransform * node->transformation;
            glm::mat4 pvm = pv * globalTransform;

            for (unsigned int mIdx : node->meshIndices) {
                const auto& mesh = model->meshes[mIdx];
                bool anyIn = false;
                for (const auto& v : mesh.vertices) {
                    glm::vec4 projected = pvm * glm::vec4(v.position, 1.0f);
                    if (projected.w > 0) {
                        float px = projected.x / projected.w;
                        float py = projected.y / projected.w;
                        if (px >= minX && px <= maxX && py >= minY && py <= maxY) {
                            anyIn = true;
                            break;
                        }
                    }
                }
                if (anyIn) {
                    bool alreadyAdded = false;
                    for (const auto& h : hits) if (h.meshIndex == mIdx) { alreadyAdded = true; break; }
                    if (!alreadyAdded) {
                        HitInfo hi;
                        hi.meshIndex = mIdx;
                        hits.push_back(hi);
                    }
                }
            }
            for (Node* child : node->children) check(child, globalTransform);
        }
    };

    RectChecker checker{model, pv, minX, maxX, minY, maxY, hits};
    if (model->rootNode) checker.check(model->rootNode, glm::mat4(1.0f));

    return hits;
}

unsigned int Picker::PickColorID(int x, int y, int width, int height, 
                               const glm::mat4& view, const glm::mat4& projection, 
                               const Model* model) {
    if (!model) return 0xFFFFFFFF;

    setupFBO(width, height);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, width, height);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    static Shader* pickingShader = nullptr;
    if (!pickingShader) {
        pickingShader = new Shader("shaders/picking.vert", "shaders/picking.frag");
    }
    
    if (pickingShader->ID == 0) return 0xFFFFFFFF;

    pickingShader->use();
    pickingShader->setMat4("view", view);
    pickingShader->setMat4("projection", projection);

    for (size_t i = 0; i < model->meshes.size(); ++i) {
        pickingShader->setMat4("model", glm::mat4(1.0f));
        pickingShader->setInt("meshID", (int)i);
        model->meshes[i].Draw(pickingShader->ID);
    }

    unsigned char data[4];
    glReadPixels(x, height - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, data);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);

    if (data[0] == 0 && data[1] == 0 && data[2] == 0) return 0xFFFFFFFF;

    unsigned int id = (unsigned int)data[0] | ((unsigned int)data[1] << 8) | ((unsigned int)data[2] << 16);
    return id - 1;
}
