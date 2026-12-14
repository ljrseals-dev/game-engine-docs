#include "engine/physics/snow.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace engine::physics::snow;

static void test_conservation() {
    WaterLedger ledger{};
    const DropletGraphParameters parameters{0.15, 0.30, 0.002, 1.0e-8};
    for (int i = 0; i < 10000; ++i) {
        const double input = (i % 7 == 0) ? 1.0e-6 : 0.0;
        ledger = solve_droplet_graph(ledger, input, parameters).ledger;
        assert(ledger_is_conserved(ledger));
    }
    assert(ledger.input_m3 > 0.0);
}

static void test_lod_continuity() {
    const LodParameters parameters{5.0, 1.0};
    constexpr double epsilon = 1.0e-8;
    const auto inside = solve_lod(5.0 - epsilon, parameters, true);
    const auto outside = solve_lod(5.0 + epsilon, parameters, true);
    assert(inside.blend >= 0.0 && inside.blend <= 1.0);
    assert(outside.blend >= 0.0 && outside.blend <= 1.0);
    assert(std::abs(inside.blend - outside.blend) < 1.0e-7);
    assert(inside.blend >= outside.blend);
}

static double measured_melt_time_for_depth(double depth_m) {
    constexpr double snow_density_kg_m3 = 300.0;
    constexpr double heat_transfer_w_m2_k = 10.0;
    constexpr double air_temperature_c = 10.0;
    const double initial_mass = snow_density_kg_m3 * depth_m;
    double low = 0.0;
    double high = initial_mass * latent_heat_fusion_j_kg /
                  (heat_transfer_w_m2_k * air_temperature_c) * 2.0;
    for (int iteration = 0; iteration < 80; ++iteration) {
        const double middle = (low + high) * 0.5;
        const MeltResult result = solve_melt(
            initial_mass, 0.0, air_temperature_c,
            heat_transfer_w_m2_k, 1.0, middle);
        if (result.remaining_mass_kg <= 1.0e-12) {
            high = middle;
        } else {
            low = middle;
        }
    }
    return high;
}

static void test_subzero_air_does_not_melt() {
    const MeltResult result = solve_melt(
        10.0, -10.0, -2.0, 15.0, 1.0, 3600.0);
    assert(result.melted_mass_kg == 0.0);
    assert(result.remaining_mass_kg == 10.0);
    assert(result.resulting_temperature_c < 0.0);
    assert(result.resulting_temperature_c > -10.0);
}

static void test_melt_scaling() {
    const double t1 = measured_melt_time_for_depth(0.1);
    const double t2 = measured_melt_time_for_depth(0.2);
    const double t4 = measured_melt_time_for_depth(0.4);
    assert(std::abs(t2 / t1 - 2.0) < 1.0e-9);
    assert(std::abs(t4 / t1 - 4.0) < 1.0e-9);
}

static void test_fresnel_limit() {
    assert(solve_fresnel_normal(1.333, 1.333) == 0.0);
    assert(solve_fresnel_normal(1.0, 1.333) > 0.0);
}

static void test_debug_static() {
    SnowReservoir snow{100.0, -10.0, 1.0};
    WaterLedger water{};
    Droplet droplet{};
    FrameParameters frame;
    frame.fixed_dt_s = 1.0 / 24.0;
    frame.static_camera = true;
    frame.conservation_debug = true;
    frame.nan_trap = true;
    const DropletGraphParameters graph{0.1, 0.2, 0.001, 1.0e-8};
    const FrameInput base{0.0, {0.0F, 0.0F, 0.0F}, true, 0.0, 10.0,
                          {4.0F, 2.0F, 1.0F}};
    for (int frame_index = 0; frame_index < 10000; ++frame_index) {
        FrameInput input = base;
        input.time_s = static_cast<double>(frame_index) / 24.0;
        input.air_temperature_c = -10.0 +
            25.0 * static_cast<double>(frame_index) / 9999.0;
        const auto output = advance_frame(
            snow, water, droplet, input, frame, graph);
        assert(!output.wind_active);
        assert(std::isfinite(output.wetness));
        assert(std::isfinite(output.motion_blur_length_m));
        assert(ledger_is_conserved(water));
    }
}

static void test_no_bake() {
    validate_no_bake({false, false, false});
    bool rejected = false;
    try {
        validate_no_bake({true, false, false});
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    assert(rejected);
}

static void test_area_cap() {
    SnowReservoir snow{10.0, 0.0, 1000.0};
    WaterLedger water{};
    Droplet droplet{};
    FrameParameters frame;
    frame.hero_radius_m = 5.0;
    FrameInput input{0.0, {0.0F, 0.0F, 0.0F}, true, 5.0, 10.0, {}};
    const auto result = advance_frame(
        snow, water, droplet, input, frame, {});
    const double cap = 3.14159265358979323846 * 25.0;
    assert(result.full_simulation_area_m2 <= cap + 1.0e-12);
}

static void test_invalid_inputs() {
    bool rejected = false;
    try {
        (void)solve_melt(1.0, 2.0, 5.0, 10.0, 1.0, 1.0);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
}

int main() {
    test_conservation();
    test_lod_continuity();
    test_melt_scaling();
    test_subzero_air_does_not_melt();
    test_fresnel_limit();
    test_debug_static();
    test_no_bake();
    test_area_cap();
    test_invalid_inputs();
    std::cout << "PASS: test_conservation\n"
              << "PASS: test_lod_continuity\n"
              << "PASS: test_melt_scaling\n"
              << "PASS: test_fresnel_limit\n"
              << "PASS: test_debug_static (10000 frames)\n"
              << "PASS: test_no_bake\n"
              << "PASS: test_area_cap\n"
              << "PASS: test_invalid_inputs\n"
              << "ALL SNOW TESTS PASSED\n";
}
