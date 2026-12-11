#pragma once

#include "Matrix4x4.hpp"

#include <functional>

namespace cube_project {

// A rigid motion supplies a world position and a local-to-world orientation
// for any elapsed time in seconds. Neither function depends on the mesh or camera.
struct Motion {
    std::function<Vec3(double)> centerAt;
    std::function<Quat(double)> orientationAt;
};

// Parameters for the supplied example motion. Change these or provide
// different functions in Motion to make the object move in another way.
struct OrbitSettings {
    double radius = 2.2;
    double orbitPeriod = 8.0;
    double spinPeriod = 3.0;
    Vec3 spinAxis{1, 2, 1};
};

// Supplied factory (Scene.cpp): connect the default trajectory and spin to Motion.
Motion makeOrbitMotion(OrbitSettings settings = {});

// TODO 1: Evaluate a circular trajectory in the world XZ plane. Start at
// (radius, 0, 0) and move toward +Z. One lap takes orbitPeriod seconds.
// Reject non-finite inputs, a negative radius, or a nonpositive period.
Vec3 orbitCenter(double radius, double orbitPeriod, double seconds);

// TODO 2: Use Lab 2's axis-angle constructor for one full turn per spinPeriod,
// starting at the identity. Reject a zero or non-finite axis, non-finite time,
// or a nonpositive or non-finite period.
Quat axisSpin(const Vec3& axis, double spinPeriod, double seconds);

// TODO 3: Evaluate both motion functions at seconds and use Lab 3 to return
// M = T * R * S with S = I. Reject a Motion with a missing function.
// The local origin maps to centerAt(seconds) independently of the spin.
Matrix4x4 movingObject(const Motion& motion, double seconds);

} // namespace cube_project
