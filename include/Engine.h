#pragma once

#include <vector>
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "Constants.h"
#include "Camera.h"
#include "Physics.h"

// ============================================================================
// RENDERING ENGINE - OpenGL Graphics and Physics Engine
// ============================================================================
// This class manages all OpenGL resources, shaders, and rendering state
// It handles window management, shader programs, and the main rendering loop
class Engine {
public:
    // ============================================================================
    // CONSTRUCTOR/DESTRUCTOR
    // ============================================================================
    Engine();
    ~Engine();
    
    // ============================================================================
    // INITIALIZATION
    // ============================================================================
    bool initialize();
    void setupCallbacks();
    
    // ============================================================================
    // RENDERING METHODS
    // ============================================================================
    void render();
    void drawFullScreenQuad();
    
    // ============================================================================
    // SHADER MANAGEMENT
    // ============================================================================
    GLuint createShaderProgram();
    GLuint createShaderProgram(const char* vertexPath, const char* fragmentPath);
    GLuint createComputeProgram(const char* path);
    
    // ============================================================================
    // UNIFORM BUFFER MANAGEMENT
    // ============================================================================
    void uploadCameraUBO(const Camera& camera);
    void uploadObjectsUBO(const std::vector<ObjectData>& objects);
    void uploadDiskUBO();
    
    // ============================================================================
    // COMPUTE SHADER DISPATCH
    // ============================================================================
    void dispatchCompute(const Camera& camera);
    
    // ============================================================================
    // WINDOW MANAGEMENT
    // ============================================================================
    bool shouldClose() const { return glfwWindowShouldClose(m_window); }
    void swapBuffers() { glfwSwapBuffers(m_window); }
    void pollEvents() { glfwPollEvents(); }
    
    // ============================================================================
    // GETTERS
    // ============================================================================
    GLFWwindow* getWindow() const { return m_window; }
    int getWidth() const { return m_width; }
    int getHeight() const { return m_height; }
    float getViewportWidth() const { return m_viewportWidth; }
    float getViewportHeight() const { return m_viewportHeight; }
    
    // ============================================================================
    // SETTERS
    // ============================================================================
    void setViewportWidth(float width) { m_viewportWidth = width; }
    void setViewportHeight(float height) { m_viewportHeight = height; }

private:
    // ============================================================================
    // OPENGL RESOURCES
    // ============================================================================
    GLFWwindow* m_window = nullptr;           // GLFW window handle
    GLuint m_quadVAO = 0;                    // Vertex Array Object for full-screen quad
    GLuint m_texture = 0;                    // Texture for ray-tracing output
    GLuint m_shaderProgram = 0;              // Main shader program for rendering
    GLuint m_computeProgram = 0;             // Compute shader for physics (currently disabled)
    
    // ============================================================================
    // UNIFORM BUFFER OBJECTS (UBOs) - GPU Data Transfer
    // ============================================================================
    GLuint m_cameraUBO = 0;                  // Camera data sent to GPU
    GLuint m_diskUBO = 0;                    // Accretion disk data sent to GPU  
    GLuint m_objectsUBO = 0;                 // Object positions/masses sent to GPU
    
    // ============================================================================
    // WINDOW AND RENDERING DIMENSIONS
    // ============================================================================
    int m_width = Constants::WINDOW_WIDTH;           // Window width in pixels
    int m_height = Constants::WINDOW_HEIGHT;         // Window height in pixels
    int m_computeWidth = Constants::COMPUTE_WIDTH;   // Compute shader resolution width
    int m_computeHeight = Constants::COMPUTE_HEIGHT; // Compute shader resolution height
    
    // ============================================================================
    // WORLD SPACE VIEWPORT DIMENSIONS (CRITICAL FOR SCALING)
    // ============================================================================
    // These control how much of the 3D world is visible in the window
    // Smaller values = more zoomed in = larger objects on screen
    // Larger values = more zoomed out = smaller objects on screen
    float m_viewportWidth = Constants::DEFAULT_VIEWPORT_WIDTH;   // World space viewport width in meters
    float m_viewportHeight = Constants::DEFAULT_VIEWPORT_HEIGHT; // World space viewport height in meters
    
    // ============================================================================
    // HELPER METHODS
    // ============================================================================
    std::vector<GLuint> createQuadVAO();
    void cleanup();
}; 