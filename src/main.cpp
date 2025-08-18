#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../include/Constants.h"
#include "../include/Camera.h"
#include "../include/Physics.h"
#include "../include/GridRenderer.h"
#include "../include/Engine.h"

// Globals
Camera       camera;
Physics      physics;
GridRenderer gridRenderer;
Engine       engine;

static void setupCameraCallbacks(GLFWwindow* window) {
    glfwSetWindowUserPointer(window, &camera);

    glfwSetMouseButtonCallback(window, [](GLFWwindow* win, int button, int action, int mods) {
        ((Camera*)glfwGetWindowUserPointer(win))->processMouseButton(button, action, mods, win);
    });

    glfwSetCursorPosCallback(window, [](GLFWwindow* win, double x, double y) {
        ((Camera*)glfwGetWindowUserPointer(win))->processMouseMove(x, y);
    });

    glfwSetScrollCallback(window, [](GLFWwindow* win, double xoff, double yoff) {
        (void)win;
        ((Camera*)glfwGetWindowUserPointer(win))->processScroll(xoff, yoff);
    });

    glfwSetKeyCallback(window, [](GLFWwindow* win, int key, int sc, int act, int mods) {
        (void)sc; (void)mods;
        ((Camera*)glfwGetWindowUserPointer(win))->processKey(key, sc, act, mods);
    });
}

int main() {
    std::cout << "Starting Black Hole Simulation...\n";

    if (!engine.initialize())       return EXIT_FAILURE;
    if (!gridRenderer.initialize()) return EXIT_FAILURE;

    // Place a black hole at the origin (XZ), mass from constants
    gridRenderer.setBlackHole(glm::vec3(0.0f, 0.0f, 0.0f), Constants::SAGITTARIUS_A_MASS);

    setupCameraCallbacks(engine.getWindow());

    // Simple frame timer
    double lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(engine.getWindow())) {
        glfwPollEvents();

        // dt
        const double now = glfwGetTime();
        const double dt  = now - lastTime;
        lastTime = now;

        // Update physics (if you want it)
        physics.update(dt, camera.isGravityEnabled());

        // Clear
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // (Re)build grid — fine while iterating
        gridRenderer.generateGrid(physics.getObjects());

        // **SYNC CAMERA PIVOT WITH WARPED GRID CENTER**
        // This makes orbit perfectly centered from any view.
        camera.setTargetY(gridRenderer.getSuggestedPivotY());

        // Clamp zoom to keep full grid in frame; tidy angles, etc.
        camera.update();

        // View-projection
        const glm::mat4 V  = camera.getViewMatrix();
        const glm::mat4 P  = camera.getProjectionMatrix();
        const glm::mat4 VP = P * V;

        // Draw grid
        gridRenderer.drawGrid(VP);

        glfwSwapBuffers(engine.getWindow());
    }

    std::cout << "Shutting down...\n";
    return EXIT_SUCCESS;
}
