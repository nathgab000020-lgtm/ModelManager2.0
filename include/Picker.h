#ifndef PICKER_H
#define PICKER_H

#include <glm/glm.hpp>
#include <vector>
#include <map>
#include "Model.h"

struct HitInfo {
    unsigned int meshIndex;
    glm::vec3 hitPoint;
    float distance;
};

class Picker {
public:
    Picker();
    ~Picker();

    // Raycast-based picking
    static bool PickAtScreen(int x, int y, int width, int height, 
                            const glm::mat4& view, const glm::mat4& projection, 
                            const Model* model, HitInfo& hitInfo);

    static std::vector<HitInfo> PickRect(int x0, int y0, int x1, int y1, 
                                        int width, int height, 
                                        const glm::mat4& view, const glm::mat4& projection, 
                                        const Model* model);

    // GPU Color-ID picking (requires a render pass)
    void InitColorPicking(int width, int height);
    unsigned int PickColorID(int x, int y, int width, int height, 
                            const glm::mat4& view, const glm::mat4& projection, 
                            const Model* model);

private:
    unsigned int fbo;
    unsigned int colorTexture;
    unsigned int depthTexture;
    int currentWidth, currentHeight;

    void setupFBO(int width, int height);
};

#endif
