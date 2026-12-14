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
    constexpr std::uint32_t frames = 240;

    for (std::uint32_t i = 0; i < frames; ++i) {
        FrameInput input;
        input.time_s = static_cast<double>(i) / 24.0;
        input.camera_position_m = {0.0F, 0.0F, 0.0F};
        input.particle_in_frustum = true;
        input.air_temperature_c = 4.0;
        input.heat_transfer_w_m2_k = 12.0;
        input.wind_m_s = {0.4F, 0.0F, 0.0F};

        const FrameOutput output =
            advance_frame(snow, water, droplet, input, frame, graph);
        total_drips += output.drip_events;
        if (!ledger_is_conserved(water) ||
            !std::isfinite(output.wetness) ||
            output.full_simulation_area_m2 >
                3.14159265358979323846 * 25.0 + 1.0e-9) {
            std::cerr << "SNOW_SCENE_FAIL frame=" << i << '\n';
            return 1;
        }
    }

    if (water.input_m3 <= 0.0) {
        std::cerr << "SNOW_SCENE_FAIL: no melt water was produced\\n";
        return 1;
    }

    std::cout << "SNOW_SCENE_PASS frames=" << frames
              << " remaining_snow_kg=" << snow.mass_kg
              << " water_input_m3=" << water.input_m3
              << " water_accounted_m3="
              << water.nodes_m3 + water.drips_m3 +
                     water.trails_m3 + water.evaporated_m3
              << " drip_events=" << total_drips
              << " backend=simulation-only\n";
    return 0;
}
