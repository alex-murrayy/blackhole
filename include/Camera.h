#pragma once
#include <glm/glm.hpp>
#include "Constants.h"

// Forward declare to avoid including GLFW in headers
struct GLFWwindow;

class Camera {
public:
    Camera();

    void update(); // clamps radius to keep grid in frame
    void processMouseMove(double x, double y);
    void processMouseButton(int button, int action, int mods, GLFWwindow* window);
    void processScroll(double xoffset, double yoffset);
    void processKey(int key, int scancode, int action, int mods);

    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix() const;

    glm::vec3 position() const;
    const glm::vec3& target() const { return m_target; }
    bool isMoving() const { return m_isOrbiting || m_isZooming; }
    bool isGravityEnabled() const { return m_gravityEnabled; }

    // NEW: allow main loop to keep pivot Y synced to warped grid
    void setTargetY(float y) { m_target.y = y; }

    void reset();

private:
    glm::vec3 m_target{0.0f, 0.0f, 0.0f};

    float m_radius    = Constants::DEFAULT_CAMERA_RADIUS;
    float m_minRadius = 1.0f;   // computed from fit
    float m_maxRadius = 1e9f;   // computed from fit

    float m_yaw   = 0.0f;   // around world +Y
    float m_pitch = 0.6f;   // (0, pi), clamped

    bool   m_isOrbiting = false;
    bool   m_isZooming  = false;
    bool   m_gravityEnabled = false;
    double m_lastX = 0.0, m_lastY = 0.0;

    float m_orbitSpeed = Constants::CAMERA_ORBIT_SPEED; // radians per pixel
    float m_zoomSpeed  = Constants::CAMERA_ZOOM_SPEED;  // wheel → scale

    void orbitByPixels(float dx, float dy);
    void zoomBySteps(float steps);
    float computeFitRadius() const; // keeps full grid in view
};
