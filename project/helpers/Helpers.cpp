#include "Helpers.hpp"

#include <cmath>
#include <stdexcept>

namespace cube_project {

double cycleAngle(double seconds, double period) {
    if (!std::isfinite(seconds) || !std::isfinite(period) || period <= 0) {
        throw std::invalid_argument("Expected a finite time and a positive period.");
    }

    // Drop completed turns, then convert the fraction of a turn to radians.
    return 2 * Pi * (std::fmod(seconds, period) / period);
}

bool validDepth(double nearDistance, double farDistance) {
    return std::isfinite(nearDistance) && std::isfinite(farDistance) &&
           0 < nearDistance && nearDistance < farDistance;
}

bool isFiniteVec4(const Vec4& vector) {
    return std::isfinite(vector[0]) && std::isfinite(vector[1]) &&
           std::isfinite(vector[2]) && std::isfinite(vector[3]);
}

} // namespace cube_project
