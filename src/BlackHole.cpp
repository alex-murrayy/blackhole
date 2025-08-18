#include "../include/BlackHole.h"
#include <cmath>

BlackHole::BlackHole(const glm::vec3& position, double mass)
    : m_position(position), m_mass(mass) {
    // r_s = 2GM / c^2
    m_schwarzschildRadius =
        2.0 * Constants::GRAVITATIONAL_CONSTANT * mass
        / (Constants::SPEED_OF_LIGHT * Constants::SPEED_OF_LIGHT);
}

bool BlackHole::intercepts(const glm::vec3& point) const {
    const double dx = double(point.x) - double(m_position.x);
    const double dy = double(point.y) - double(m_position.y);
    const double dz = double(point.z) - double(m_position.z);
    const double dist2 = dx*dx + dy*dy + dz*dz;
    return dist2 < m_schwarzschildRadius * m_schwarzschildRadius;
}
