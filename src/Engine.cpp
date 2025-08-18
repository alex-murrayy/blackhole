#include "../include/Engine.h"
#include <fstream>
#include <sstream>
#include <iostream>

Engine::Engine() {
    m_width = Constants::WINDOW_WIDTH;
    m_height = Constants::WINDOW_HEIGHT;
    m_computeWidth = Constants::COMPUTE_WIDTH;
    m_computeHeight = Constants::COMPUTE_HEIGHT;
    m_viewportWidth = Constants::DEFAULT_VIEWPORT_WIDTH;
    m_viewportHeight = Constants::DEFAULT_VIEWPORT_HEIGHT;
}

Engine::~Engine() { cleanup(); }

bool Engine::initialize() {
    if (!glfwInit()) { std::cerr << "GLFW init failed\n"; return false; }

    // Context hints
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_DEPTH_BITS, 24); // ensure depth buffer

    m_window = glfwCreateWindow(m_width, m_height, "Black Hole Simulation", nullptr, nullptr);
    if (!m_window) {
        std::cerr << "Failed to create GLFW window\n";
        const char* err=nullptr; glfwGetError(&err);
        if (err) std::cerr << "GLFW Error: " << err << "\n";
        glfwTerminate(); return false;
    }
    glfwMakeContextCurrent(m_window);

    // GLEW
    glewExperimental = GL_TRUE;
    GLenum glewErr = glewInit();
    if (glewErr != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW: "
                  << (const char*)glewGetErrorString(glewErr) << "\n";
        glfwTerminate(); return false;
    }
    glGetError(); // clear benign error

    // Viewport + resize
    int fbw=0, fbh=0; glfwGetFramebufferSize(m_window, &fbw, &fbh);
    glViewport(0, 0, fbw, fbh);
    glfwSetFramebufferSizeCallback(m_window, [](GLFWwindow*, int w, int h){ glViewport(0,0,w,h); });

    glClearColor(0.06f, 0.06f, 0.08f, 1.0f);
    glEnable(GL_DEPTH_TEST);

    std::cout << "OpenGL " << glGetString(GL_VERSION) << "\n";

    // Fullscreen quad program/VAO (kept for later, not used by grid)
    m_shaderProgram = createShaderProgram();
    m_computeProgram = 0;

    // UBOs (kept as-is)
    glGenBuffers(1, &m_cameraUBO);
    glBindBuffer(GL_UNIFORM_BUFFER, m_cameraUBO);
    glBufferData(GL_UNIFORM_BUFFER, 128, nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 1, m_cameraUBO);

    glGenBuffers(1, &m_diskUBO);
    glBindBuffer(GL_UNIFORM_BUFFER, m_diskUBO);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(float) * 4, nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 2, m_diskUBO);

    glGenBuffers(1, &m_objectsUBO);
    glBindBuffer(GL_UNIFORM_BUFFER, m_objectsUBO);
    GLsizeiptr objUBOSize = sizeof(int) + 3 * sizeof(float)
        + Constants::MAX_OBJECTS * (sizeof(glm::vec4) + sizeof(glm::vec4))
        + Constants::MAX_OBJECTS * sizeof(float);
    glBufferData(GL_UNIFORM_BUFFER, objUBOSize, nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 3, m_objectsUBO);

    auto quadResult = createQuadVAO();
    m_quadVAO = quadResult[0];
    m_texture = quadResult[1];

    return true;
}

void Engine::render() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(m_shaderProgram);
    glBindVertexArray(m_quadVAO);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glUniform1i(glGetUniformLocation(m_shaderProgram, "screenTexture"), 0);
    glDisable(GL_DEPTH_TEST);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glEnable(GL_DEPTH_TEST);
}

void Engine::drawFullScreenQuad() { render(); }

// Minimal pass-through screen shader
GLuint Engine::createShaderProgram() {
    const char* vsrc = R"(
        #version 330 core
        layout (location = 0) in vec2 aPos;
        layout (location = 1) in vec2 aTexCoord;
        out vec2 TexCoord;
        void main(){ gl_Position = vec4(aPos, 0.0, 1.0); TexCoord = aTexCoord; }
    )";
    const char* fsrc = R"(
        #version 330 core
        in vec2 TexCoord; out vec4 FragColor;
        uniform sampler2D screenTexture;
        void main(){ FragColor = texture(screenTexture, TexCoord); }
    )";

    auto C=[&](const char* s, GLenum t){ GLuint sh=glCreateShader(t);
        glShaderSource(sh,1,&s,nullptr); glCompileShader(sh); return sh; };

    GLuint vs=C(vsrc,GL_VERTEX_SHADER), fs=C(fsrc,GL_FRAGMENT_SHADER);
    GLuint prog=glCreateProgram(); glAttachShader(prog,vs); glAttachShader(prog,fs);
    glLinkProgram(prog); glDeleteShader(vs); glDeleteShader(fs);
    return prog;
}

GLuint Engine::createShaderProgram(const char* v, const char* f) {
    // File-loading variant (kept if you need it later)
    auto loadShader = [](const char* path, GLenum type)->GLuint{
        std::ifstream in(path);
        if (!in.is_open()) { std::cerr << "Failed to open shader: " << path << "\n"; exit(EXIT_FAILURE); }
        std::stringstream ss; ss << in.rdbuf(); std::string srcStr = ss.str();
        const char* src = srcStr.c_str();
        GLuint sh = glCreateShader(type);
        glShaderSource(sh,1,&src,nullptr); glCompileShader(sh);
        GLint ok=0; glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
        if(!ok){ GLint len=0; glGetShaderiv(sh, GL_INFO_LOG_LENGTH, &len);
            std::vector<char> log(len); glGetShaderInfoLog(sh,len,nullptr,log.data());
            std::cerr << "Shader compile error ("<<path<<"):\n" << log.data() << "\n"; exit(EXIT_FAILURE); }
        return sh;
    };
    GLuint vs = loadShader(v, GL_VERTEX_SHADER);
    GLuint fs = loadShader(f, GL_FRAGMENT_SHADER);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs); glAttachShader(prog, fs); glLinkProgram(prog);
    GLint ok=0; glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if(!ok){ GLint len=0; glGetProgramiv(prog, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(len); glGetProgramInfoLog(prog,len,nullptr,log.data());
        std::cerr << "Shader link error:\n" << log.data() << "\n"; exit(EXIT_FAILURE); }
    glDeleteShader(vs); glDeleteShader(fs); return prog;
}

GLuint Engine::createComputeProgram(const char* path) {
    std::ifstream in(path);
    if(!in.is_open()) { std::cerr << "Failed to open compute shader: " << path << "\n"; exit(EXIT_FAILURE); }
    std::stringstream ss; ss << in.rdbuf(); std::string srcStr = ss.str();
    const char* src = srcStr.c_str();

    GLuint cs = glCreateShader(GL_COMPUTE_SHADER);
    glShaderSource(cs,1,&src,nullptr); glCompileShader(cs);
    GLint ok=0; glGetShaderiv(cs, GL_COMPILE_STATUS, &ok);
    if(!ok){ GLint len=0; glGetShaderiv(cs, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(len); glGetShaderInfoLog(cs,len,nullptr,log.data());
        std::cerr << "Compute shader compile error:\n" << log.data() << "\n";
        std::cerr << "Shader source:\n" << src << "\n"; exit(EXIT_FAILURE); }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, cs); glLinkProgram(prog);
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if(!ok){ GLint len=0; glGetProgramiv(prog, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(len); glGetProgramInfoLog(prog,len,nullptr,log.data());
        std::cerr << "Compute shader link error:\n" << log.data() << "\n"; exit(EXIT_FAILURE); }
    glDeleteShader(cs); return prog;
}

void Engine::uploadCameraUBO(const Camera& camera) {
    struct UBOData {
        glm::vec3 pos; float _pad0;
        glm::vec3 right; float _pad1;
        glm::vec3 up; float _pad2;
        glm::vec3 forward; float _pad3;
        float tanHalfFov; float aspect; bool moving; int _pad4;
    } data;

    glm::vec3 fwd = glm::normalize(camera.target() - camera.position());
    glm::vec3 up  = glm::vec3(0,1,0);
    glm::vec3 right = glm::normalize(glm::cross(fwd, up));
    up = glm::cross(right, fwd);

    data.pos = camera.position();
    data.right = right;
    data.up = up;
    data.forward = fwd;
    data.tanHalfFov = tan(glm::radians(Constants::CAMERA_FOV * 0.5f));
    data.aspect = float(m_width) / float(m_height);
    data.moving = camera.isMoving();

    glBindBuffer(GL_UNIFORM_BUFFER, m_cameraUBO);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(UBOData), &data);
}

void Engine::uploadObjectsUBO(const std::vector<ObjectData>& objects) {
    struct UBOData {
        int numObjects; float _pad0, _pad1, _pad2;
        glm::vec4 posRadius[Constants::MAX_OBJECTS];
        glm::vec4 color[Constants::MAX_OBJECTS];
        float mass[Constants::MAX_OBJECTS];
    } data{};

    size_t count = std::min(objects.size(), size_t(Constants::MAX_OBJECTS));
    data.numObjects = static_cast<int>(count);
    for (size_t i=0;i<count;++i) {
        data.posRadius[i] = objects[i].posRadius;
        data.color[i]     = objects[i].color;
        data.mass[i]      = objects[i].mass;
    }
    glBindBuffer(GL_UNIFORM_BUFFER, m_objectsUBO);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(data), &data);
}

void Engine::uploadDiskUBO() {
    float r1 = Constants::SAGITTARIUS_A_RADIUS * Constants::DISK_INNER_RADIUS_MULTIPLIER;
    float r2 = Constants::SAGITTARIUS_A_RADIUS * Constants::DISK_OUTER_RADIUS_MULTIPLIER;
    float num = Constants::DISK_RAY_COUNT;
    float thickness = Constants::DISK_THICKNESS;
    float diskData[4] = { r1, r2, num, thickness };
    glBindBuffer(GL_UNIFORM_BUFFER, m_diskUBO);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(diskData), diskData);
}

void Engine::dispatchCompute(const Camera& camera) {
    int cw = m_computeWidth, ch = m_computeHeight;
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, cw, ch, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    glUseProgram(m_computeProgram);
    uploadCameraUBO(camera);
    uploadDiskUBO();

    glUniform2i(glGetUniformLocation(m_computeProgram, "imageSize"), cw, ch);
    glBindImageTexture(0, m_texture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);

    GLuint gx = (GLuint)std::ceil(cw / 16.0f);
    GLuint gy = (GLuint)std::ceil(ch / 16.0f);
    glDispatchCompute(gx, gy, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
}

std::vector<GLuint> Engine::createQuadVAO() {
    float quadVertices[] = {
        -1.0f,  1.0f,  0.0f, 1.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
        -1.0f,  1.0f,  0.0f, 1.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f
    };

    GLuint VAO=0, VBO=0;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), (void*)(2*sizeof(float)));
    glEnableVertexAttribArray(1);

    GLuint texture=0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, m_computeWidth, m_computeHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    // Unbind to avoid leaking state
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    return {VAO, texture};
}

void Engine::cleanup() {
    if (m_window) { glfwDestroyWindow(m_window); m_window = nullptr; }
    glfwTerminate();
}
