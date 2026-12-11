#pragma once

#include "Matrix4x4.hpp"

#include <optional>

namespace cube_project {

// Viewing pipeline for any object. Model transforms come from Motion.hpp.
// Vec3 and Quat come from the lab geometry and rotation code. Lab 3's
// Matrix4x4 and Vec4 use Lab 1's matrix and vector products underneath.

// Camera pose in world coordinates, plus lens and clipping settings.
struct Camera {
    Vec3 eye{4, 3.2, 9.5};
    Vec3 target{};
    Vec3 up{0, 1, 0};
    double verticalFovRadians = Pi / 4;
    double nearDistance = 0.5;
    double farDistance = 30.0;
};

// Bounds on the near plane and positive distances along the viewing direction.
struct Frustum {
    double left, right, bottom, top, nearDistance, farDistance;
};

// Model takes local to world, view takes world to camera, and projection
// takes camera to clip space. The matrices act on column vectors.
struct Transforms {
    Matrix4x4 model, view, projection;
};

// Coordinates saved for the viewer's inspector. OpenGL receives clip, while
// ndc holds the student's perspective divide when the result is defined.
struct VertexStages {
    Vec4 local, world, view, clip;
    std::optional<Vec3> ndc;
};

// TODO 4: Build the world-to-camera matrix from eye, target and up.
// The eye maps to the origin and the target to the camera's negative Z axis.
Matrix4x4 viewMatrix(const Camera& camera);

// TODO 5: Find the centered near-plane bounds from vertical FOV, positive
// near/far distances, and viewport height divided by width in framebuffer pixels.
// Throw std::invalid_argument for an invalid angle, aspect ratio or depth range.
Frustum makeFrustum(const Camera& camera, double aspect);

// TODO 6: Build the OpenGL perspective matrix for all six frustum parameters,
// including off-center bounds. Near/far must map to NDC Z of -1/+1.
// Throw std::invalid_argument for invalid bounds or depth distances.
Matrix4x4 perspectiveMatrix(const Frustum& frustum);

// TODO 7: Divide clip x, y and z by w. Return no value for non-finite
// coordinates, a non-finite result, or |w| <= 1e-12.
std::optional<Vec3> toNdc(const Vec4& clip);

// TODO 8: Turn the local point into (x, y, z, 1), then apply M, V and P in
// order. Save all four homogeneous stages and call toNdc for the final stage.
VertexStages transformVertex(const Vec3& vertex, const Transforms& transforms);

} // namespace cube_project
