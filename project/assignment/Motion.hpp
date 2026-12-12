#pragma once

#include "Matrix4x4.hpp"

namespace cube_project {

// A rigid motion supplies a world position and a local-to-world orientation
// for any elapsed time in seconds. A motion can define any path and rotation
// over time. Each method can be designed independently of the other.
struct Motion {
    virtual ~Motion() = default;
    virtual Vec3 centerAt(double seconds) const = 0;            // Return the world position of the object's center at the given time in seconds.
    virtual Quat orientationAt(double seconds) const = 0;       // Return the local-to-world orientation of the object at the given time in seconds.
};

// Parameters for the circular orbit and fixed-axis spin.
struct OrbitSettings {
    double radius = 2.2;                        // Radius of the circular orbit
    double orbitPeriod = 8.0;                   // Time in seconds for one complete orbit
    double spinPeriod = 3.0;                    // Time in seconds for one complete spin
    Vec3 spinAxis{1, 2, 1};                     // Axis around which the object spins
};

class OrbitMotion : public Motion {
public:
    explicit OrbitMotion(OrbitSettings settings = {}) : settings_(settings) {}

    // TODO 1: Evaluate a circular trajectory in the world XZ plane. Start at
    // (radius, 0, 0) and move toward +Z. One lap takes orbitPeriod seconds.
    // Reject non-finite inputs, a negative radius, or a nonpositive period.
    Vec3 centerAt(double seconds) const override;

    // TODO 2: Use Lab 2's axis-angle constructor for one full turn per spinPeriod,
    // starting at the identity. Reject a zero or non-finite axis, non-finite time,
    // or a nonpositive or non-finite period.
    Quat orientationAt(double seconds) const override;

private:
    OrbitSettings settings_;
};

// TODO 3: Call both motion methods at seconds and use Lab 3 to return
// M = T * R * S with S = I.
// The same transform works for any Motion. The local origin maps to
// centerAt(seconds) independently of the orientation.
Matrix4x4 movingObject(const Motion& motion, double seconds);

} // namespace cube_project
