#include "../include/Camera.h"
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp> // glm::pi
#include <algorithm>
#include <cmath>
#include <iostream>

Camera::Camera() { reset(); }

void Camera::reset() {
    m_target = glm::vec3(0.0f); // Y will be set each frame from GridRenderer
    m_minRadius = computeFitRadius() * 0.1f; // Allow zooming in much closer (10% of fit radius)
    m_radius    = computeFitRadius() * 1.2f; // Start at normal fit radius
    m_maxRadius = std::max(computeFitRadius() * 20.0f, m_minRadius + 1.0f); // Limit zoom out

    m_yaw   = 0.0f;
    m_pitch = 0.6f; // ~34°
    m_isOrbiting = m_isZooming = false;
}

glm::vec3 Camera::position() const {
    const float eps = 1e-3f;
    const float pi  = glm::pi<float>();
    const float th  = std::clamp(m_pitch, eps, pi - eps);

    const float sinTh = std::sin(th);
    const float cosTh = std::cos(th);
    const float sinAz = std::sin(m_yaw);
    const float cosAz = std::cos(m_yaw);

    glm::vec3 offset(
        m_radius * sinTh * cosAz,
        m_radius * cosTh,
        m_radius * sinTh * sinAz
    );
    return m_target + offset;
}

void Camera::update() {
    m_minRadius = computeFitRadius() * 0.1f; // Allow zooming in much closer (10% of fit radius)
    m_maxRadius = std::max(computeFitRadius() * 20.0f, m_minRadius + 1.0f); // Limit zoom out
    if (m_radius < m_minRadius) m_radius = m_minRadius;
    if (m_radius > m_maxRadius) m_radius = m_maxRadius;

    if (std::abs(m_yaw) > 1000.0f)
        m_yaw = std::fmod(m_yaw, 2.0f * glm::pi<float>());
}

void Camera::processMouseButton(int button, int action, int /*mods*/, GLFWwindow* window) {
    if (action == GLFW_PRESS) {
        glfwGetCursorPos(window, &m_lastX, &m_lastY);
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS)  m_isOrbiting = true;
        if (action == GLFW_RELEASE) m_isOrbiting = false;
    }
}

void Camera::processMouseMove(double x, double y) {
    const float dx = float(x - m_lastX);
    const float dy = float(y - m_lastY);

    if (m_isOrbiting) orbitByPixels(dx, dy);

    m_lastX = x;
    m_lastY = y;
}

void Camera::processScroll(double /*xoffset*/, double yoffset) {
    m_isZooming = true;
    zoomBySteps(float(yoffset));
    m_isZooming = false;
}

void Camera::processKey(int key, int /*scancode*/, int action, int /*mods*/) {
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_R) reset();
        if (key == GLFW_KEY_G) {
            m_gravityEnabled = !m_gravityEnabled;
            std::cout << "Gravity: " << (m_gravityEnabled ? "ON" : "OFF") << "\n";
        }
    }
}

glm::mat4 Camera::getViewMatrix() const {
    const glm::vec3 eye = position();
    const glm::vec3 center = m_target;

    glm::vec3 worldUp(0,1,0);
    glm::vec3 forward = glm::normalize(center - eye);
    glm::vec3 right   = glm::normalize(glm::cross(forward, worldUp));
    if (!std::isfinite(right.x + right.y + right.z) || (right.x*right.x+right.y*right.y+right.z*right.z) < 1e-8f) {
        worldUp = glm::vec3(0,0,1);
        right   = glm::normalize(glm::cross(forward, worldUp));
    }
    glm::vec3 up = glm::normalize(glm::cross(right, forward));
    return glm::lookAt(eye, center, up);
}

glm::mat4 Camera::getProjectionMatrix() const {
    int w = Constants::WINDOW_WIDTH, h = Constants::WINDOW_HEIGHT;
    if (GLFWwindow* win = glfwGetCurrentContext()) {
        int fbw = 0, fbh = 0;
        glfwGetFramebufferSize(win, &fbw, &fbh);
        if (fbw > 0 && fbh > 0) { w = fbw; h = fbh; }
    }
    const float aspect = (h > 0) ? float(w) / float(h) : 1.0f;

    const float zNear = std::max(1e-3f, Constants::PROJECTION_NEAR);
    const float extent = float(Constants::GRID_SIZE) * Constants::GRID_SPACING;
    const float zFar   = std::max(Constants::PROJECTION_FAR, extent * 20.0f);
    return glm::perspective(glm::radians(Constants::CAMERA_FOV), aspect, zNear, zFar);
}

// ---------------------------
// helpers
// ---------------------------
void Camera::orbitByPixels(float dx, float dy) {
    const float pi = glm::pi<float>();
    m_yaw   += dx * m_orbitSpeed;
    m_pitch -= dy * m_orbitSpeed;

    if (m_yaw >  pi) m_yaw -= 2.0f * pi;
    if (m_yaw < -pi) m_yaw += 2.0f * pi;

    const float eps = 1e-3f;
    m_pitch = std::clamp(m_pitch, eps, pi - eps);
}

void Camera::zoomBySteps(float steps) {
    const float k = 0.10f * m_zoomSpeed;
    m_radius *= std::exp(-k * steps);
    if (m_radius < m_minRadius) m_radius = m_minRadius;
    if (m_radius > m_maxRadius) m_radius = m_maxRadius;
}

float Camera::computeFitRadius() const {
    const float E = float(Constants::GRID_SIZE) * Constants::GRID_SPACING;
    const float verticalPad = E * 0.05f;
    const float R = std::sqrt(2.0f) * E + verticalPad;

    int w = Constants::WINDOW_WIDTH, h = Constants::WINDOW_HEIGHT;
    if (GLFWwindow* win = glfwGetCurrentContext()) {
        int fbw = 0, fbh = 0;
        glfwGetFramebufferSize(win, &fbw, &fbh);
        if (fbw > 0 && fbh > 0) { w = fbw; h = fbh; }
    }
    const float aspect = (h > 0) ? float(w) / float(h) : 1.0f;

    const float fovY = glm::radians(Constants::CAMERA_FOV);
    const float halfY = 0.5f * fovY;
    const float halfX = 2.0f * std::atan(std::tan(halfY) * aspect) * 0.5f;

    const float dY = R / std::max(std::sin(halfY), 1e-6f);
    const float dX = R / std::max(std::sin(halfX), 1e-6f);
    const float d  = std::max(dX, dY);
    return d * 1.05f; // margin
}
