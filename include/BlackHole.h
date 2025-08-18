#pragma once
#include <glm/glm.hpp>
#include "Constants.h"

class BlackHole {
public:
    BlackHole() = default;
    BlackHole(const glm::vec3& position, double mass);

    // Preferred getters
    const glm::vec3& position() const { return m_position; }
    double           mass()     const { return m_mass; }
    double           schwarzschildRadius() const { return m_schwarzschildRadius; }

    // Backwards-compatibility aliases (so existing code like Physics.cpp compiles)
    inline const glm::vec3& getPosition() const { return m_position; }
    inline double           getMass() const { return m_mass; }
    inline double           getSchwarzschildRadius() const { return m_schwarzschildRadius; }

    bool intercepts(const glm::vec3& point) const;

private:
    glm::vec3 m_position {0.0f, 0.0f, 0.0f};
    double    m_mass {0.0};
    double    m_schwarzschildRadius {0.0};
};
