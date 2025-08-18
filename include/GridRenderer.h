#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include "Constants.h"
#include "Physics.h"

class GridRenderer {
public:
    GridRenderer();
    ~GridRenderer();

    bool initialize();
    void generateGrid(const std::vector<ObjectData>& objects);
    void drawGrid(const glm::mat4& viewProjection);
    void cleanup();

    // Black hole parameters for warping
    void setBlackHole(const glm::vec3& position, double mass);

    // Styling / warp knobs
    void setStyle(int majorEvery, float warpScale, float warpClampY);

    // NEW: CPU-side helper — returns the grid’s warped height at the grid center
    // (i.e., suggested camera pivot Y so the orbit stays perfectly centered)
    float getSuggestedPivotY() const;

private:
    GLuint createShaderProgram(const char* vertexPath, const char* fragmentPath);

    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    GLuint m_shaderProgram = 0;

    std::vector<unsigned int> m_indices;
    bool m_initialized = false;

    // Style/state
    int   m_majorEvery = 5;
    float m_warpScale  = 0.10f;
    float m_warpClampY = 3e4f;   // large clamp by default

    // Black hole world parameters (for warping)
    glm::vec3 m_bhPos {0.0f, 0.0f, 0.0f};
    float     m_bh_r_s = 0.0f;   // Schwarzschild radius (world units)
};
