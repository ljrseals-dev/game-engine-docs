#include "engine/physics/snow.hpp"

#include <cmath>
#include <cstdint>
#include <iostream>

int main() {
    using namespace engine::physics::snow;

    SnowReservoir snow{1.0, 0.0, 1.0};
    WaterLedger water{};
    Droplet droplet{{0.0F, 0.0F, 0.0F}, {}, 0.0};
    FrameParameters frame;
    frame.fixed_dt_s = 1.0 / 120.0;
    frame.hero_radius_m = 5.0;
    frame.lod_scale = 1.0;
    frame.shutter_seconds = 1.0 / 48.0;

    const DropletGraphParameters graph{0.12, 0.35, 0.0005, 1.0e-8};
    std::uint64_t total_drips = 0;
    constexpr std::uint32_t render_frames = 240;
    constexpr std::uint32_t substeps_per_frame = 5;

    for (std::uint32_t frame_index = 0; frame_index < render_frames; ++frame_index) {
        for (std::uint32_t substep = 0; substep < substeps_per_frame; ++substep) {
            FrameInput input;
            input.time_s = (static_cast<double>(frame_index) +
                static_cast<double>(substep) / substeps_per_frame) / 24.0;
            input.camera_position_m = {0.0F, 0.0F, 0.0F};
            input.particle_in_frustum = true;
            input.air_temperature_c = 15.0;
            input.heat_transfer_w_m2_k = 25.0;
            input.wind_m_s = {0.4F, 0.0F, 0.0F};
            input.snow_patch_position_m = {0.0F, 0.0F, 0.0F};

            const FrameOutput output =
                advance_frame(snow, water, droplet, input, frame, graph);
            total_drips += output.drip_events;
            const double full_area_cap =
                3.14159265358979323846 * frame.hero_radius_m * frame.hero_radius_m;
            if (!ledger_is_conserved(water) ||
                !std::isfinite(output.wetness) ||
                output.full_simulation_area_m2 > full_area_cap + 1.0e-9) {
                std::cerr << "SNOW_SCENE_FAIL frame=" << frame_index << '\n';
                return 1;
            }
        }
    }

    if (water.input_m3 <= 0.0) {
        std::cerr << "SNOW_SCENE_FAIL: no melt water was produced\n";
        return 1;
    }

    std::cout << "SNOW_SCENE_PASS render_frames=" << render_frames
              << " physics_steps=" << render_frames * substeps_per_frame
              << " remaining_snow_kg=" << snow.mass_kg
              << " water_input_m3=" << water.input_m3
              << " water_accounted_m3="
              << water.nodes_m3 + water.drips_m3 +
                     water.trails_m3 + water.evaporated_m3
              << " drip_events=" << total_drips
              << " backend=simulation-only\n";
    return 0;
}
