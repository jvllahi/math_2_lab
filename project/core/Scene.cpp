#include "Scene.hpp"

namespace cube_project {

WireMesh makeCube() {
    return {
        {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
         {-1, -1,  1}, {1, -1,  1}, {1, 1,  1}, {-1, 1,  1}},
        {{0, 1}, {1, 2}, {2, 3}, {3, 0},
         {4, 5}, {5, 6}, {6, 7}, {7, 4},
         {0, 4}, {1, 5}, {2, 6}, {3, 7}}
    };
}

Motion makeOrbitMotion(OrbitSettings settings) {
    return {
        [radius = settings.radius, period = settings.orbitPeriod](double seconds) {
            return orbitCenter(radius, period, seconds);
        },
        [axis = settings.spinAxis, period = settings.spinPeriod](double seconds) {
            return axisSpin(axis, period, seconds);
        }
    };
}

std::vector<VertexStages> buildFrame(const WireMesh& mesh, const Motion& motion,
                                     const Camera& camera, double seconds, double aspect) {
    const Transforms transforms{
        movingObject(motion, seconds),
        viewMatrix(camera),
        perspectiveMatrix(makeFrustum(camera, aspect))
    };
    std::vector<VertexStages> frame;
    frame.reserve(mesh.vertices.size());
    for (const Vec3& vertex : mesh.vertices) {
        frame.push_back(transformVertex(vertex, transforms));
    }
    return frame;
}

} // namespace cube_project
