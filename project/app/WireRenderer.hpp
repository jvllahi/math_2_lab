#pragma once

#include "Scene.hpp"

#include <memory>

namespace cube_project {

// A current OpenGL context must outlive the renderer. The caller sets the viewport.
class WireRenderer {
public:
    WireRenderer();
    ~WireRenderer();

    void draw(const WireMesh& mesh, const std::vector<VertexStages>& frame);

private:
    struct Resources;
    std::unique_ptr<Resources> resources_;
};

} // namespace cube_project
