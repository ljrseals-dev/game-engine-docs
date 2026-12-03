#pragma once

// Phase 4 will implement Render Graph, PBR, CSM, etc.
// Header present so the module graph is complete and compiles.

namespace engine::renderer {

class Renderer {
public:
    Renderer() = default;
    void begin_frame() {}
    void end_frame() {}
};

} // namespace engine::renderer
