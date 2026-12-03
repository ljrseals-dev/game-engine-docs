#pragma once

// ============================================================================
// Thin RHI interface – Phase 3 will flesh out Vulkan / D3D12 / Metal backends.
// This header only declares the public types so later modules can compile.
// ============================================================================

#include <cstdint>
#include <cstddef>

namespace engine::rhi {

enum class Backend : std::uint8_t {
    Vulkan,
    D3D12,
    Metal,
    WebGPU,
    Null
};

struct DeviceDesc {
    Backend backend = Backend::Null;
    bool    enable_validation = false;
};

struct Device;
struct Swapchain;
struct Buffer;
struct Texture;
struct PipelineState;
struct DescriptorSet;
struct CommandBuffer;

// Opaque handle style – real implementations live in Phase 3
using DeviceHandle      = Device*;
using SwapchainHandle   = Swapchain*;
using BufferHandle      = Buffer*;
using TextureHandle     = Texture*;
using PipelineHandle    = PipelineState*;
using DescriptorHandle  = DescriptorSet*;
using CommandBufferHandle = CommandBuffer*;

} // namespace engine::rhi
