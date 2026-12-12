#include "Pipeline.hpp"
#include "Helpers.hpp"

#include <stdexcept>

namespace cube_project {

Matrix4x4 viewMatrix(const Camera&) {
    // TODO 4: Use the camera pose to express world coordinates in camera space.
    throw std::logic_error("TODO 4: Build the view matrix from the camera pose.");
}

Frustum makeFrustum(const Camera&, double) {
    // TODO 5: Compute the near-plane bounds from vertical FOV, aspect (H/W), and depth.
    throw std::logic_error("TODO 5: Build the viewing frustum.");
}

Matrix4x4 perspectiveMatrix(const Frustum&) {
    // TODO 6: Use all six frustum parameters, including asymmetrical bounds.
    throw std::logic_error("TODO 6: Build the OpenGL perspective matrix.");
}

std::optional<Vec3> toNdc(const Vec4&) {
    // TODO 7: Divide by w when allowed by the contract in Pipeline.hpp.
    throw std::logic_error("TODO 7: Compute NDC from homogeneous clip coordinates.");
}

VertexStages transformVertex(const Vec3&, const Transforms&) {
    // TODO 8: Save the coordinates at each stage, using Lab 1 products via Lab 3.
    throw std::logic_error("TODO 8: Transform a vertex from local coordinates through NDC.");
}

} // namespace cube_project
