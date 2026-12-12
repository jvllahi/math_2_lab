// This routines file provides ready-to-use utilities shared by the motion and
// viewing code. They can be reused for motion calculations and input
// checks while implementing the project.

#pragma once

#include "Matrix4x4.hpp"

namespace cube_project {

// Convert elapsed time to radians, wrapping after each period. Throws
// std::invalid_argument for non-finite inputs or a nonpositive period.
// For example, 10 seconds into an 8-second cycle gives a quarter turn (pi/2).
// Use the orbit period for the trajectory and the spin period for its rotation.
double cycleAngle(double seconds, double period);

// True when the near and far distances are finite and 0 < near < far.
bool validDepth(double nearDistance, double farDistance);

// True when all four components of a homogeneous vector are finite.
bool isFiniteVec4(const Vec4& vector);

} // namespace cube_project
