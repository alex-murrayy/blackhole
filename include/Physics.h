#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <memory>
#include "Constants.h"
#include "BlackHole.h"

// ============================================================================
// OBJECT DATA STRUCTURE
// ============================================================================
// Represents a celestial object in the simulation with position, mass, and velocity
struct ObjectData {
    glm::vec4 posRadius;     // xyz = position, w = radius
    glm::vec4 color;         // rgb = color, a = unused
    float mass;              // Mass in kilograms
    glm::vec3 velocity;      // Velocity vector in m/s
    
    ObjectData(const glm::vec4& position, const glm::vec4& color, float mass)
        : posRadius(position), color(color), mass(mass), velocity(0.0f) {}
};

// ============================================================================
// PHYSICS SYSTEM - Gravitational Simulation
// ============================================================================
// Handles gravitational calculations and object movement in the simulation
class Physics {
public:
    // ============================================================================
    // CONSTRUCTOR
    // ============================================================================
    Physics();
    
    // ============================================================================
    // SIMULATION METHODS
    // ============================================================================
    void update(double deltaTime, bool gravityEnabled);
    void addObject(const ObjectData& object);
    void clearObjects();
    
    // ============================================================================
    // GETTERS
    // ============================================================================
    const std::vector<ObjectData>& getObjects() const { return m_objects; }
    std::vector<ObjectData>& getObjects() { return m_objects; }
    const BlackHole& getBlackHole() const { return m_blackHole; }
    
    // ============================================================================
    // SETTERS
    // ============================================================================
    void setGravityEnabled(bool enabled) { m_gravityEnabled = enabled; }
    bool isGravityEnabled() const { return m_gravityEnabled; }

private:
    // ============================================================================
    // PHYSICS CALCULATIONS
    // ============================================================================
    void calculateGravitationalForces();
    void updateObjectPositions(double deltaTime);
    void printVelocityInfo();
    
    // ============================================================================
    // SIMULATION STATE
    // ============================================================================
    std::vector<ObjectData> m_objects;        // All objects in the simulation
    BlackHole m_blackHole;                   // The central black hole
    bool m_gravityEnabled = false;           // Is gravity simulation active?
    int m_frameCount = 0;                    // Frame counter for periodic updates
}; 