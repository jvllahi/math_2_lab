#pragma once

#include "Motion.hpp"
#include "Pipeline.hpp"

#include <array>
#include <cstddef>
#include <vector>

namespace cube_project {

// Geometry in local coordinates. Each edge stores two indices into vertices.
// The supplied line renderer works with any mesh that follows this layout.
struct WireMesh {
    std::vector<Vec3> vertices;                     // List of vertex positions in local coordinates
    std::vector<std::array<std::size_t, 2>> edges;  // Each edge is defined by a pair of indices into the vertices array
};

// Supplied geometry factory: build the eight vertices and twelve edges of a
// cube of side length 2, centered at the local origin. Other factories can
// fill the same structure from their own geometry or read it from a file.
WireMesh makeCube();

// Evaluate the given motion and camera once for this time and viewport
// aspect (height / width), then transform the mesh. The result keeps the
// original vertex order so the renderer can reuse the edge indices.
std::vector<VertexStages> buildFrame(const WireMesh& mesh, 
                                    const Motion& motion,
                                    const Camera& camera, 
                                    double seconds, 
                                    double aspect);

} // namespace cube_project
