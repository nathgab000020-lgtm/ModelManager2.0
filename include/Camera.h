#ifndef CAMERA_H
#define CAMERA_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>

class Camera {
public:
    // SET THIS to your model's center position (e.g., center of its bounding box)
    glm::vec3 pivot = glm::vec3(0.0f);
    
    float yaw = -45.0f;
    float pitch = 30.0f;
    float distance = 10.0f;
    float fov = 45.0f;
    bool zUp = true;

    float orbitSensitivity = 0.25f;
    bool isOrthographic = false;

    Camera() {}

    // Function to "focus" the camera on a specific model
    void FocusOnModel(glm::vec3 modelCenter, float modelRadius) {
        pivot = modelCenter; // Now orbiting happens around the model
        distance = modelRadius * 2.5f; // Auto-set distance to fit model in view
    }

    glm::vec3 GetPosition() const {
        float radYaw = glm::radians(yaw);
        float radPitch = glm::radians(pitch);
        
        glm::vec3 offset;
        if (zUp) {
            // Z-Up (Blender style)
            offset.x = distance * cos(radPitch) * cos(radYaw);
            offset.y = distance * cos(radPitch) * sin(radYaw);
            offset.z = distance * sin(radPitch);
        } else {
            // Y-Up
            offset.x = distance * cos(radPitch) * sin(radYaw);
            offset.y = distance * sin(radPitch);
            offset.z = distance * cos(radPitch) * cos(radYaw);
        }
        // Offset the rotation by the pivot (the model center)
        return pivot + offset;
    }

    glm::mat4 GetViewMatrix() const {
        glm::vec3 worldUp = zUp ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
        return glm::lookAt(GetPosition(), pivot, worldUp);
    }

    void Orbit(float deltaX, float deltaY) {
        yaw -= deltaX * orbitSensitivity;  // Inverted horizontal control
        pitch -= deltaY * orbitSensitivity;
        pitch = std::max(-89.9f, std::min(89.9f, pitch));
    }

    void Dolly(float delta) {
        if (delta > 0) distance *= 0.9f;
        else if (delta < 0) distance *= 1.1f;
        distance = std::max(0.01f, distance);
    }

    // Pan the target point
    void Pan(float deltaX, float deltaY, int width, int height) {
        float aspect = (float)width / (float)height;
        float vHeight;
        if (isOrthographic) {
            vHeight = distance;
        } else {
            vHeight = 2.0f * distance * tan(glm::radians(fov) * 0.5f);
        }
        float vWidth = vHeight * aspect;

        glm::vec3 pos = GetPosition();
        glm::vec3 forward = glm::normalize(pivot - pos);
        glm::vec3 worldUp = zUp ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
        glm::vec3 right = glm::normalize(glm::cross(forward, worldUp));
        glm::vec3 up = glm::normalize(glm::cross(right, forward));

        glm::vec3 translation = (right * (-deltaX / (float)width) * vWidth) + 
                                 (up * (-deltaY / (float)height) * vHeight);  // Inverted vertical control
        pivot += translation;
    }
};

#endif