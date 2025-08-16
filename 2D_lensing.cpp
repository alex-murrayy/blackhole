#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <iostream>
#define _USE_MATH_DEFINES
#include <cmath>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
using namespace glm;
using namespace std;

double c = 299792458.0;
double G = 6.67430e-11;

// Forward declarations
struct Ray;
struct BlackHole;
void rk4Step(Ray& ray, double dλ, double rs);

// Mouse callback function declarations
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void cursorPosCallback(GLFWwindow* window, double xpos, double ypos);
void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);

// --- Structs --- //
struct Engine {
    GLFWwindow* window;
    int WIDTH = 800;
    int HEIGHT = 600;
    float width = 100000000000.0f; // Width of the viewport in meters
    float height = 75000000000.0f; // Height of the viewport in meters

    // Navigation state
    float offsetX = 0.0f, offsetY = 0.0f;
    float zoom = 1.0f;
    bool middleMousePressed = false;
    double lastMouseX = 0.0, lastMouseY = 0;

    Engine() {
        if (!glfwInit()) {
            cerr << "Failed to initialize GLFW" << endl;
            exit(EXIT_FAILURE);
        }
        window = glfwCreateWindow(WIDTH, HEIGHT, "Black Hole Simulation - Click to add light rays!", NULL, NULL);
        if (!window) {
            cerr << "Failed to create GLFW window" << endl;
            glfwTerminate();
            exit(EXIT_FAILURE);
        }
        glfwMakeContextCurrent(window);
        
        // Set up mouse callbacks
        glfwSetMouseButtonCallback(window, mouseButtonCallback);
        glfwSetCursorPosCallback(window, cursorPosCallback);
        glfwSetScrollCallback(window, scrollCallback);
        
        glewExperimental = GL_TRUE;
        if (glewInit() != GLEW_OK) {
            cerr << "Failed to initialize GLEW" << endl;
            glfwDestroyWindow(window);
            glfwTerminate();
            exit(EXIT_FAILURE);
        }
        glViewport(0, 0, WIDTH, HEIGHT);
        
        // Set background to black
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    }

    void run() {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        double left   = -width + offsetX;
        double right  =  width + offsetX;
        double bottom = -height + offsetY;
        double top    =  height + offsetY;
        glOrtho(left, right, bottom, top, -1.0, 1.0);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
    }
};

struct BlackHole {
    vec3 position;
    double mass;
    double radius;
    double r_s;

    BlackHole(vec3 pos, float m) : position(pos), mass(m) {r_s = 2.0 * G * mass / (c*c);}
    void draw() {
        glBegin(GL_TRIANGLE_FAN);
        glColor3f(1.0f, 0.0f, 0.0f);               // Red color for the black hole
        glVertex2f(0.0f, 0.0f);                    // Center
        for(int i = 0; i <= 100; i++) {
            float angle = 2.0f * M_PI * i / 100;
            float x = r_s * cos(angle); // Radius of 0.1
            float y = r_s * sin(angle);
            glVertex2f(x, y);
        }
        glEnd();
    }
};

struct Ray{
    // -- cartesian coords -- //
    double x;   double y;
    // -- polar coords -- //
    double r;   double phi;
    double dr;  double dphi;
    vector<vec2> trail; // trail of points
    double E, L;             // conserved quantities

    Ray(vec2 pos, vec2 dir) : x(pos.x), y(pos.y), r(sqrt(pos.x * pos.x + pos.y * pos.y)), phi(atan2(pos.y, pos.x)), dr(dir.x), dphi(dir.y) {
        // step 1) get polar coords (r, phi) :
        this->r = sqrt(x*x + y*y);
        this->phi = atan2(y, x);
        // step 2) seed velocities :
        dr = dir.x * cos(phi) + dir.y * sin(phi); // m/s
        dphi  = ( -dir.x * sin(phi) + dir.y * cos(phi) ) / r;
        // step 3) store conserved quantities
        L = r*r * dphi;
        // We'll calculate E later when SagA is available
        E = 0.0;
        // step 4) start trail :
        trail.push_back({x, y});
    }
    
    void initializeE(double rs) {
        double f = 1.0 - rs/r;  
        double dt_dλ = sqrt( (dr*dr)/(f*f) + (r*r*dphi*dphi)/f );
        E = f * dt_dλ;
    }
    void draw(const std::vector<Ray>& rays) {
        // draw current ray positions as bright points
        glPointSize(4.0f);
        glColor3f(1.0f, 1.0f, 0.0f); // Bright yellow for current positions
        glBegin(GL_POINTS);
          for (const auto& ray : rays) {
              glVertex2f(ray.x, ray.y);
          }
        glEnd();
    
        // turn on blending for the trails
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glLineWidth(2.0f); // Thicker lines
    
        // draw each trail with fading alpha
        for (const auto& ray : rays) {
            size_t N = ray.trail.size();
            if (N < 2) continue;
    
            glBegin(GL_LINE_STRIP);
            for (size_t i = 0; i < N; ++i) {
                // older points (i=0) get alpha≈0, newer get alpha≈1
                float alpha = float(i) / float(N - 1);
                glColor4f(1.0f, 1.0f, 1.0f, std::max(alpha, 0.1f)); // Brighter trails
                glVertex2f(ray.trail[i].x, ray.trail[i].y);
            }
            glEnd();
        }
    
        glDisable(GL_BLEND);
    }
    void step(double dλ, double rs) {
        // 1) integrate (r,φ,dr,dφ)
        if(r <= rs) return; // stop if inside the event horizon
        rk4Step(*this, dλ, rs);

        // 2) convert back to cartesian x,y
        x = r * cos(phi);
        y = r * sin(phi);

        // 3) record the trail
        trail.push_back({ float(x), float(y) });
    }
};

// Global variables
Engine engine;
BlackHole SagA(vec3(0.0f, 0.0f, 0.0f), 8.54e36); // Sagittarius A black hole
vector<Ray> rays;

// Mouse callback functions
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_MIDDLE) {
        if (action == GLFW_PRESS) {
            engine.middleMousePressed = true;
            glfwGetCursorPos(window, &engine.lastMouseX, &engine.lastMouseY);
        } else if (action == GLFW_RELEASE) {
            engine.middleMousePressed = false;
        }
    }
    
    // Left click to add light rays
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double mouseX, mouseY;
        glfwGetCursorPos(window, &mouseX, &mouseY);
        
        // Convert screen coordinates to world coordinates
        double worldX = (mouseX / engine.WIDTH) * 2.0 * engine.width - engine.width + engine.offsetX;
        double worldY = (mouseY / engine.HEIGHT) * 2.0 * engine.height - engine.height + engine.offsetY;
        
        // Add multiple rays from the clicked position
        for (int i = 0; i < 5; i++) {
            double angle = (2.0 * M_PI * i) / 5.0;
            vec2 direction(cos(angle), sin(angle));
            rays.push_back(Ray(vec2(worldX, worldY), direction * float(c)));
        }
    }
}

void cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    if (engine.middleMousePressed) {
        double deltaX = xpos - engine.lastMouseX;
        double deltaY = ypos - engine.lastMouseY;
        
        engine.offsetX -= deltaX * engine.width / engine.WIDTH * 0.01;
        engine.offsetY += deltaY * engine.height / engine.HEIGHT * 0.01;
        
        engine.lastMouseX = xpos;
        engine.lastMouseY = ypos;
    }
}

void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    engine.zoom *= (yoffset > 0) ? 1.1 : 0.9;
    engine.zoom = std::max(0.1f, std::min(10.0f, engine.zoom));
    
    engine.width = 100000000000.0f / engine.zoom;
    engine.height = 75000000000.0f / engine.zoom;
}

void geodesicRHS(const Ray& ray, double rhs[4], double rs) {
    double r    = ray.r;
    double dr   = ray.dr;
    double dphi = ray.dphi;
    double E    = ray.E;

    double f = 1.0 - rs/r;

    // dr/dλ = dr
    rhs[0] = dr;
    // dφ/dλ = dphi
    rhs[1] = dphi;

    // d²r/dλ² from Schwarzschild null geodesic:
    double dt_dλ = E / f;
    rhs[2] = 
        - (rs/(2*r*r)) * f * (dt_dλ*dt_dλ)
        + (rs/(2*r*r*f)) * (dr*dr)
        + (r - rs) * (dphi*dphi);

    // d²φ/dλ² = -2*(dr * dphi) / r
    rhs[3] = -2.0 * dr * dphi / r;
}
void addState(const double a[4], const double b[4], double factor, double out[4]) {
    for (int i = 0; i < 4; i++)
        out[i] = a[i] + b[i] * factor;
}
void rk4Step(Ray& ray, double dλ, double rs) {
    double y0[4] = { ray.r, ray.phi, ray.dr, ray.dphi };
    double k1[4], k2[4], k3[4], k4[4], temp[4];

    geodesicRHS(ray, k1, rs);
    addState(y0, k1, dλ/2.0, temp);
    Ray r2 = ray; r2.r=temp[0]; r2.phi=temp[1]; r2.dr=temp[2]; r2.dphi=temp[3];
    geodesicRHS(r2, k2, rs);

    addState(y0, k2, dλ/2.0, temp);
    Ray r3 = ray; r3.r=temp[0]; r3.phi=temp[1]; r3.dr=temp[2]; r3.dphi=temp[3];
    geodesicRHS(r3, k3, rs);

    addState(y0, k3, dλ, temp);
    Ray r4 = ray; r4.r=temp[0]; r4.phi=temp[1]; r4.dr=temp[2]; r4.dphi=temp[3];
    geodesicRHS(r4, k4, rs);

    ray.r    += (dλ/6.0)*(k1[0] + 2*k2[0] + 2*k3[0] + k4[0]);
    ray.phi  += (dλ/6.0)*(k1[1] + 2*k2[1] + 2*k3[1] + k4[1]);
    ray.dr   += (dλ/6.0)*(k1[2] + 2*k2[2] + 2*k3[2] + k4[2]);
    ray.dphi += (dλ/6.0)*(k1[3] + 2*k2[3] + 2*k3[3] + k4[3]);
}


int main () {
    cout << "Black Hole Simulation Starting..." << endl;
    cout << "Black hole radius: " << SagA.r_s << " meters" << endl;
    cout << "Click to add more light rays!" << endl;
    
    // Add more initial light rays with better positioning
    for (int i = 0; i < 40; i++) {
        double angle = (2.0 * M_PI * i) / 40.0;
        double radius = 1e11; // Closer to the black hole
        vec2 startPos(radius * cos(angle), radius * sin(angle));
        vec2 direction(-cos(angle), -sin(angle)); // Point towards the black hole
        rays.push_back(Ray(startPos, direction * float(c)));
    }
    
    // Add some rays from different directions
    for (int i = 0; i < 10; i++) {
        double angle = (2.0 * M_PI * i) / 10.0;
        double radius = 3e11; // Further out
        vec2 startPos(radius * cos(angle), radius * sin(angle));
        vec2 direction(-cos(angle), -sin(angle));
        rays.push_back(Ray(startPos, direction * float(c)));
    }
    
    // Initialize E values for all rays
    for (auto& ray : rays) {
        ray.initializeE(SagA.r_s);
    }
    
    cout << "Created " << rays.size() << " light rays" << endl;
    
    int frameCount = 0;
    while(!glfwWindowShouldClose(engine.window)) {
        engine.run();
        SagA.draw();

        // Add new rays periodically to keep the effect visible
        frameCount++;
        if (frameCount % 300 == 0) { // Every 300 frames (about 5 seconds)
            double angle = (2.0 * M_PI * (frameCount / 300)) / 20.0;
            double radius = 2e11;
            vec2 startPos(radius * cos(angle), radius * sin(angle));
            vec2 direction(-cos(angle), -sin(angle));
            rays.push_back(Ray(startPos, direction * float(c)));
            rays.back().initializeE(SagA.r_s);
            
            // Keep only the last 100 rays to prevent performance issues
            if (rays.size() > 100) {
                rays.erase(rays.begin());
            }
        }

        for (auto& ray : rays) {
            ray.step(1.0f, SagA.r_s);
            ray.draw(rays);
        }

        glfwSwapBuffers(engine.window);
        glfwPollEvents();
    }

    return 0;
}
