#include "Motion.hpp"

#include <stdexcept>

namespace cube_project {

Vec3 orbitCenter(double, double, double) {
    throw std::logic_error("TODO 1: Compute the position on the circular trajectory.");
}

Quat axisSpin(const Vec3&, double, double) {
    throw std::logic_error("TODO 2: Build the axis-angle quaternion for the spin.");
}

Matrix4x4 movingObject(const Motion&, double) {
    throw std::logic_error("TODO 3: Build the model matrix from the motion.");
}

} // namespace cube_project
