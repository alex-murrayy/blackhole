#include "../include/Physics.h"
#include <iostream>
#include <cmath>

// ============================================================================
// CONSTRUCTOR
// ============================================================================
Physics::Physics() : m_blackHole(glm::vec3(0.0f, 0.0f, 0.0f), Constants::SAGITTARIUS_A_MASS) {
    
    // Add default objects to the simulation (scaled to match camera view)
    addObject(ObjectData(
        glm::vec4(5e5f, 0.0f, 0.0f, Constants::STAR_RADIUS),  // Yellow star
        glm::vec4(1.0f, 1.0f, 0.0f, 1.0f), 
        Constants::SOLAR_MASS
    ));
    
    addObject(ObjectData(
        glm::vec4(0.0f, 0.0f, 5e5f, Constants::STAR_RADIUS),  // Red star
        glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), 
        Constants::SOLAR_MASS
    ));
    
    addObject(ObjectData(
        glm::vec4(0.0f, 0.0f, 0.0f, static_cast<float>(m_blackHole.getSchwarzschildRadius())),  // Black hole
        glm::vec4(0.0f, 0.0f, 0.0f, 1.0f), 
        static_cast<float>(Constants::SAGITTARIUS_A_MASS)
    ));
}

// ============================================================================
// SIMULATION UPDATE
// ============================================================================
void Physics::update(double deltaTime, bool gravityEnabled) {
    m_gravityEnabled = gravityEnabled;
    m_frameCount++;
    
    if (m_gravityEnabled) {
        calculateGravitationalForces();
        updateObjectPositions(deltaTime);
        printVelocityInfo();
    }
}

// ============================================================================
// GRAVITATIONAL FORCE CALCULATION
// ============================================================================
void Physics::calculateGravitationalForces() {
    for (auto& obj : m_objects) {
        for (auto& obj2 : m_objects) {
            if (&obj == &obj2) continue; // Skip self-interaction
            
            glm::vec3 pos1 = glm::vec3(obj.posRadius);
            glm::vec3 pos2 = glm::vec3(obj2.posRadius);
            
            float dx = pos2.x - pos1.x;
            float dy = pos2.y - pos1.y;
            float dz = pos2.z - pos1.z;
            float distance = sqrt(dx * dx + dy * dy + dz * dz);
            
            if (distance > 0) {
                // Calculate gravitational force
                glm::vec3 direction = glm::normalize(glm::vec3(dx, dy, dz));
                double forceMagnitude = (Constants::GRAVITATIONAL_CONSTANT * obj.mass * obj2.mass) / (distance * distance);
                
                // Calculate acceleration
                double acceleration = forceMagnitude / obj.mass;
                glm::vec3 accelerationVector = direction * static_cast<float>(acceleration);
                
                // Update velocity (deltaTime will be applied in updateObjectPositions)
                obj.velocity += accelerationVector;
            }
        }
    }
}

// ============================================================================
// OBJECT POSITION UPDATE
// ============================================================================
void Physics::updateObjectPositions(double deltaTime) {
    for (auto& obj : m_objects) {
        // Update position based on velocity
        obj.posRadius.x += obj.velocity.x * static_cast<float>(deltaTime);
        obj.posRadius.y += obj.velocity.y * static_cast<float>(deltaTime);
        obj.posRadius.z += obj.velocity.z * static_cast<float>(deltaTime);
    }
}

// ============================================================================
// VELOCITY INFORMATION PRINTING
// ============================================================================
void Physics::printVelocityInfo() {
    // Only print velocity occasionally to reduce spam
    if (m_frameCount % Constants::VELOCITY_PRINT_INTERVAL == 0) {
        for (const auto& obj : m_objects) {
            std::cout << "velocity: " << obj.velocity.x << ", " 
                     << obj.velocity.y << ", " << obj.velocity.z << std::endl;
        }
    }
}

// ============================================================================
// OBJECT MANAGEMENT
// ============================================================================
void Physics::addObject(const ObjectData& object) {
    m_objects.push_back(object);
}

void Physics::clearObjects() {
    m_objects.clear();
} 