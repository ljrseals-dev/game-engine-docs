#pragma once

// Phase 5 – glTF cooker, binary blobs, scene serialization
namespace engine::assets {

class AssetCompiler {
public:
    bool cook_gltf(const char* /*path*/) { return false; }
};

} // namespace engine::assets
