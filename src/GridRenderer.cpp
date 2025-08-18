#include "../include/GridRenderer.h"
#include <iostream>
#include <algorithm>   // std::max
#include <cmath>       // std::sqrt
#include <glm/gtc/type_ptr.hpp>
#include <glm/glm.hpp>

// -------------------------------------------------------------
// Inline shaders — macOS 4.1 core compatible
// -------------------------------------------------------------
static const char* kGridVert = R"GLSL(
#version 410 core
layout(location=0) in vec3 aPos;    // world XZ grid points (Y=0)

uniform mat4  viewProj;
uniform vec3  uBHPos;               // black hole position (world)
uniform float uRS;                  // Schwarzschild radius (world units)
uniform float uWarpScale;           // scale for the warp strength
uniform float uWarpOffset;          // vertical offset after warp
uniform float uWarpClampY;          // clamp for Y displacement

// pass world-space position (after warp) to the fragment
out vec3 vWorld;

void main() {
    // Distance in XZ plane to BH center
    vec2 dxz = aPos.xz - uBHPos.xz;
    float dist = length(dxz);

    // GR-like "well" shape (safe near/inside r_s)
    float warp = 0.0;
    if (uRS > 0.0) {
        if (dist > uRS) {
            warp = 2.0 * sqrt(max(0.0, uRS * (dist - uRS)));
        } else {
            // inside horizon — keep continuous and finite
            warp = 2.0 * sqrt(uRS * uRS);
        }
    }

    float y = clamp(uWarpScale * warp - uWarpOffset, -uWarpClampY, uWarpClampY);

    vec3 world = vec3(aPos.x, y, aPos.z);
    vWorld = world;
    gl_Position = viewProj * vec4(world, 1.0);
}
)GLSL";

static const char* kGridFrag = R"GLSL(
#version 410 core
in vec3 vWorld;
out vec4 FragColor;

// Styling
uniform float uSpacing;       // grid spacing (world units)
uniform int   uMajorEvery;    // every N cells is "major"
uniform vec4  uColorMinor;    // minor line color (RGBA)
uniform vec4  uColorMajor;    // major line color (RGBA)
uniform vec4  uColorAxis;     // X/Z axes color (RGBA)

// Distance fade (prevents far aliasing)
uniform vec2  uGridOriginXZ;  // usually (0,0)
uniform float uFadeStart;     // start fading at this radius
uniform float uFadeEnd;       // fully faded at this radius

// Return distance to nearest multiple of step (symmetric)
float nearMultiple(float x, float step) {
    float m = mod(abs(x), step);
    return min(m, step - m);
}

void main() {
    // Axis highlight (X==0 or Z==0 in world)
    float axis = (abs(vWorld.x) < 1e-5 || abs(vWorld.z) < 1e-5) ? 1.0 : 0.0;

    // Major tick detection via world multiples
    float major = 0.0;
    if (uSpacing > 0.0 && uMajorEvery > 0) {
        float stepMajor = float(uMajorEvery) * uSpacing;
        float nx = nearMultiple(vWorld.x, stepMajor);
        float nz = nearMultiple(vWorld.z, stepMajor);
        if (nx < 1e-4 || nz < 1e-4) major = 1.0;
    }

    vec4 color = uColorMinor;
    if (major > 0.5) color = uColorMajor;
    if (axis  > 0.5) color = uColorAxis;

    // Distance-based fade (grid looks great at any zoom/angle)
    float d = length(vWorld.xz - uGridOriginXZ);
    float fade = 1.0;
    if (uFadeEnd > uFadeStart) {
        fade = 1.0 - smoothstep(uFadeStart, uFadeEnd, d);
    }
    color.a *= fade;

    if (color.a <= 0.01) discard;
    FragColor = color;
}
)GLSL";

// -------------------------------------------------------------
// Impl
// -------------------------------------------------------------
GridRenderer::GridRenderer() {}
GridRenderer::~GridRenderer() { cleanup(); }

bool GridRenderer::initialize() {
    if (m_initialized) return true;

    // Build program from inline strings (no path issues)
    m_shaderProgram = createShaderProgram(nullptr, nullptr);
    if (!m_shaderProgram) {
        std::cerr << "[Grid] Failed to create shader program\n";
        return false;
    }

    if (m_vao == 0) glGenVertexArrays(1, &m_vao);
    if (m_vbo == 0) glGenBuffers(1, &m_vbo);
    if (m_ebo == 0) glGenBuffers(1, &m_ebo);

    m_initialized = true;
    return true;
}

void GridRenderer::cleanup() {
    if (m_vao) { glDeleteVertexArrays(1, &m_vao); m_vao = 0; }
    if (m_vbo) { glDeleteBuffers(1, &m_vbo); m_vbo = 0; }
    if (m_ebo) { glDeleteBuffers(1, &m_ebo); m_ebo = 0; }
    if (m_shaderProgram) { glDeleteProgram(m_shaderProgram); m_shaderProgram = 0; }
    m_indices.clear();
}

void GridRenderer::setBlackHole(const glm::vec3& position, double mass) {
    m_bhPos = position;
    // r_s = 2GM / c^2 (cast to float for shader)
    const double rs =
        2.0 * Constants::GRAVITATIONAL_CONSTANT * mass
        / (Constants::SPEED_OF_LIGHT * Constants::SPEED_OF_LIGHT);
    m_bh_r_s = static_cast<float>(rs);
}

void GridRenderer::setStyle(int majorEvery, float warpScale, float warpClampY) {
    if (majorEvery > 0) m_majorEvery = majorEvery;
    m_warpScale  = warpScale;
    m_warpClampY = warpClampY;
}

void GridRenderer::generateGrid(const std::vector<ObjectData>& /*objects*/) {
    if (!m_initialized && !initialize()) return;

    std::vector<glm::vec3> vertices;
    std::vector<GLuint>    indices;

    const int   gridSize    = Constants::GRID_SIZE;
    const float spacing     = Constants::GRID_SPACING;

    const int vertexGridSize = 2 * gridSize + 1;
    vertices.reserve(vertexGridSize * vertexGridSize);

    // Flat grid; warping is done in the vertex shader
    for (int z = -gridSize; z <= gridSize; ++z) {
        for (int x = -gridSize; x <= gridSize; ++x) {
            vertices.emplace_back(x * spacing, 0.0f, z * spacing);
        }
    }

    // Indices for lines
    // Horizontal lines
    for (int z = 0; z < vertexGridSize; ++z) {
        for (int x = 0; x < vertexGridSize - 1; ++x) {
            int i = z * vertexGridSize + x;
            indices.push_back(i);
            indices.push_back(i + 1);
        }
    }
    // Vertical lines
    for (int x = 0; x < vertexGridSize; ++x) {
        for (int z = 0; z < vertexGridSize - 1; ++z) {
            int i = z * vertexGridSize + x;
            indices.push_back(i);
            indices.push_back(i + vertexGridSize);
        }
    }

    glBindVertexArray(m_vao);

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 vertices.size() * sizeof(glm::vec3),
                 vertices.data(),
                 GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 indices.size() * sizeof(GLuint),
                 indices.data(),
                 GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);

    glBindVertexArray(0);

    m_indices = std::move(indices);
}

void GridRenderer::drawGrid(const glm::mat4& viewProjection) {
    if (!m_initialized || m_indices.empty()) return;

    glUseProgram(m_shaderProgram);

    // View-projection
    GLint loc = glGetUniformLocation(m_shaderProgram, "viewProj");
    if (loc != -1) glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(viewProjection));

    // Black hole uniforms
    if ((loc = glGetUniformLocation(m_shaderProgram, "uBHPos")) != -1)
        glUniform3fv(loc, 1, glm::value_ptr(m_bhPos));
    if ((loc = glGetUniformLocation(m_shaderProgram, "uRS")) != -1)
        glUniform1f(loc, m_bh_r_s);
    if ((loc = glGetUniformLocation(m_shaderProgram, "uWarpScale")) != -1)
        glUniform1f(loc, m_warpScale);

    // --- Center the grid vertically using the warp range midpoint ---
    const float E = Constants::GRID_SIZE * Constants::GRID_SPACING; // grid half-extent
    const glm::vec2 bh(m_bhPos.x, m_bhPos.z);

    // Distance from BH to the rectangle [-E, +E] x [-E, +E] (0 if inside)
    glm::vec2 q = glm::abs(bh) - glm::vec2(E);
    q = glm::max(q, glm::vec2(0.0f));
    const float dMin = glm::length(q);

    // Farthest corner distance
    const glm::vec2 c1(-E,-E), c2(-E,+E), c3(+E,-E), c4(+E,+E);
    float dMax = glm::length(bh - c1);
    dMax = std::max(dMax, glm::length(bh - c2));
    dMax = std::max(dMax, glm::length(bh - c3));
    dMax = std::max(dMax, glm::length(bh - c4));

    auto warpFn = [&](float d)->float {
        if (m_bh_r_s <= 0.0f) return 0.0f;
        if (d > m_bh_r_s)     return 2.0f * std::sqrt(std::max(0.0f, m_bh_r_s * (d - m_bh_r_s)));
        else                  return 2.0f * std::sqrt(m_bh_r_s * m_bh_r_s);
    };

    // Midpoint of warp across the grid footprint — centers the whole surface
    const float warpMid    = 0.5f * (warpFn(dMin) + warpFn(dMax));
    const float autoOffset = m_warpScale * warpMid;

    if ((loc = glGetUniformLocation(m_shaderProgram, "uWarpOffset")) != -1)
        glUniform1f(loc, autoOffset);

    if ((loc = glGetUniformLocation(m_shaderProgram, "uWarpClampY")) != -1)
        glUniform1f(loc, m_warpClampY);

    // Style uniforms
    if ((loc = glGetUniformLocation(m_shaderProgram, "uSpacing")) != -1)
        glUniform1f(loc, Constants::GRID_SPACING);
    if ((loc = glGetUniformLocation(m_shaderProgram, "uMajorEvery")) != -1)
        glUniform1i(loc, m_majorEvery);

    // Colors
    if ((loc = glGetUniformLocation(m_shaderProgram, "uColorMinor")) != -1)
        glUniform4f(loc, 0.70f, 0.75f, 0.80f, 0.40f);
    if ((loc = glGetUniformLocation(m_shaderProgram, "uColorMajor")) != -1)
        glUniform4f(loc, 0.92f, 0.95f, 0.98f, 0.80f);
    if ((loc = glGetUniformLocation(m_shaderProgram, "uColorAxis")) != -1)
        glUniform4f(loc, 1.00f, 0.90f, 0.40f, 0.95f);

    // Distance fade
    const float extent    = Constants::GRID_SIZE * Constants::GRID_SPACING;
    const float fadeStart = extent * 0.55f;
    const float fadeEnd   = extent * 0.95f;
    if ((loc = glGetUniformLocation(m_shaderProgram, "uGridOriginXZ")) != -1)
        glUniform2f(loc, 0.0f, 0.0f);
    if ((loc = glGetUniformLocation(m_shaderProgram, "uFadeStart")) != -1)
        glUniform1f(loc, fadeStart);
    if ((loc = glGetUniformLocation(m_shaderProgram, "uFadeEnd")) != -1)
        glUniform1f(loc, fadeEnd);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    glLineWidth(1.0f); // portable; >1 ignored on many core drivers
    glDrawElements(GL_LINES, (GLsizei)m_indices.size(), GL_UNSIGNED_INT, 0);

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glBindVertexArray(0);
    glUseProgram(0);
}

GLuint GridRenderer::createShaderProgram(const char*, const char*) {
    auto compile = [](const char* src, GLenum type)->GLuint {
        GLuint sh = glCreateShader(type);
        glShaderSource(sh, 1, &src, nullptr);
        glCompileShader(sh);
        GLint ok = 0; glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[1024]; glGetShaderInfoLog(sh, 1024, nullptr, log);
            std::cerr << "[Grid] Shader compile error: " << log << "\n";
        }
        return sh;
    };

    GLuint vs = compile(kGridVert, GL_VERTEX_SHADER);
    GLuint fs = compile(kGridFrag, GL_FRAGMENT_SHADER);

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);

    GLint linked = 0; glGetProgramiv(prog, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[1024]; glGetProgramInfoLog(prog, 1024, nullptr, log);
        std::cerr << "[Grid] Program link error: " << log << "\n";
        glDeleteProgram(prog); prog = 0;
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

// -------------------------------------------------------------
// NEW: CPU helper to keep camera pivot on the warped grid center
// -------------------------------------------------------------
float GridRenderer::getSuggestedPivotY() const {
    const float E = Constants::GRID_SIZE * Constants::GRID_SPACING;
    const glm::vec2 bh(m_bhPos.x, m_bhPos.z);

    // Distance from BH to the rectangle [-E, +E] x [-E, +E] (0 if inside)
    glm::vec2 q = glm::abs(bh) - glm::vec2(E);
    q = glm::max(q, glm::vec2(0.0f));
    const float dMin = glm::length(q);

    // Farthest corner distance
    const glm::vec2 c1(-E,-E), c2(-E,+E), c3(+E,-E), c4(+E,+E);
    float dMax = glm::length(bh - c1);
    dMax = std::max(dMax, glm::length(bh - c2));
    dMax = std::max(dMax, glm::length(bh - c3));
    dMax = std::max(dMax, glm::length(bh - c4));

    auto warpFn = [&](float d)->float {
        if (m_bh_r_s <= 0.0f) return 0.0f;
        if (d > m_bh_r_s)     return 2.0f * std::sqrt(std::max(0.0f, m_bh_r_s * (d - m_bh_r_s)));
        else                  return 2.0f * std::sqrt(m_bh_r_s * m_bh_r_s);
    };

    // Same offset we push to the shader, so CPU view matches GPU warping
    const float warpMid    = 0.5f * (warpFn(dMin) + warpFn(dMax));
    const float autoOffset = m_warpScale * warpMid;

    // Height right at the grid center (XZ = 0,0)
    const float d0 = glm::length(bh);
    const float y0_unclamped = m_warpScale * warpFn(d0) - autoOffset;
    const float y0 = std::max(-m_warpClampY, std::min(m_warpClampY, y0_unclamped));
    return y0;
}

