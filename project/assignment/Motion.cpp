#include "Motion.hpp"
#include "Helpers.hpp"

#include <stdexcept>

namespace cube_project {

Vec3 OrbitMotion::centerAt(double /*seconds*/) const {
    // Use the radius and orbit period from settings_.
    // The supplied cycleAngle() can convert time to the orbit angle.
    throw std::logic_error("TODO 1: Compute the position on the circular trajectory.");
}

Quat OrbitMotion::orientationAt(double /*seconds*/) const {
    // Use the spin axis and spin period from settings_.
    // Reuse cycleAngle() with the spin period.
    throw std::logic_error("TODO 2: Build the axis-angle quaternion for the spin.");
}

Matrix4x4 movingObject(const Motion&, double) {
    throw std::logic_error("TODO 3: Build the model matrix from the motion.");
}

} // namespace cube_project
