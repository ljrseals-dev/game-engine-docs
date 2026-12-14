#include "engine/physics/environment_solvers.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>

using namespace engine::physics::environment;

static void test_environment_conservation() {
    assert(volcanic_energy_conserved({100.0, 20.0, 50.0, 30.0}));
    assert(swamp_gas_conserved({1.0, 0.2, 0.3, 0.5}));
    assert(crystal_mass_conserved({10.0, 4.0, 6.0}));
    assert(tundra_water_conserved({10.0, 2.0, 5.0, 2.0, 1.0}));
    assert(!volcanic_energy_conserved({100.0, 20.0, 50.0, 20.0}));
    assert(!swamp_gas_conserved({1.0, 0.2, 0.2, 0.2}));
    assert(!crystal_mass_conserved({1.0, 0.2, 0.2}));
    assert(!tundra_water_conserved({1.0, 0.2, 0.2, 0.2, 0.2}));
}

static void test_volcanic_kernel() {
    const double q0 = volcanic_radial_heat_w_m2(1000.0, 2.0, 0.0);
    const double q2 = volcanic_radial_heat_w_m2(1000.0, 2.0, 2.0);
    assert(q0 == 1000.0);
    assert(std::abs(q2 - 500.0) < 1.0e-12);
    assert(volcanic_shimmer_offset_px(0.001, 2.0, 100.0) > 0.0);
}

static void test_swamp_solvers() {
    const double detach = swamp_tate_detach_mass_kg(0.001);
    assert(detach > 0.0);
    const double slow = swamp_stokes_rise_velocity_m_s(0.0005, 1000.0, 1.2, 0.001);
    const double fast = swamp_stokes_rise_velocity_m_s(0.001, 1000.0, 1.2, 0.001);
    assert(slow > 0.0 && std::abs(fast / slow - 4.0) < 1.0e-12);
}

static void test_crystal_optics() {
    assert(crystal_fresnel_normal(1.5, 1.5) == 0.0);
    assert(crystal_fresnel_normal(1.0, 1.5) > 0.0);
    assert(crystal_birefringent_deviation_rad(0.4, 1.5, 1.5) == 0.0);
    assert(std::abs(crystal_birefringent_deviation_rad(0.4, 1.5, 1.6)) > 0.0);
}

static void test_tundra_phase_change() {
    assert(tundra_clausius_clapeyron_pressure_pa(0.0) == 0.0);
    const double p1 = tundra_clausius_clapeyron_pressure_pa(1.0);
    const double p2 = tundra_clausius_clapeyron_pressure_pa(2.0);
    assert(p1 > 0.0 && std::abs(p2 / p1 - 2.0) < 1.0e-12);
    assert(tundra_ice_fraction(0.0, 2.0) == 0.0);
    assert(tundra_ice_fraction(-2.0, 2.0) == 1.0);
}

static void test_video_lod_and_no_bake() {
    const double epsilon = 1.0e-8;
    const double left = lod_blend(5.0 - epsilon, 5.0, 1.0);
    const double right = lod_blend(5.0 + epsilon, 5.0, 1.0);
    assert(std::abs(left - right) < 1.0e-7);
    assert(lod_blend(0.0, 5.0, 1.0) == 1.0);
    assert(lod_blend(5.0, 5.0, 1.0) == 0.0);
    assert(texture_is_unbaked(false, false));
    assert(!texture_is_unbaked(true, false));
    assert(!texture_is_unbaked(false, true));
    const double blur = motion_blur_length_m(12.0, 180.0, 24.0);
    assert(std::abs(blur - 0.25) < 1.0e-12);
}

static void test_debug_static_10000_frames() {
    double temperature = -20.0;
    double accumulated_pressure = 0.0;
    for (int frame = 0; frame < 10000; ++frame) {
        temperature += 20.0 / 9999.0;
        const double ice = tundra_ice_fraction(temperature, 2.0);
        const double pressure = tundra_clausius_clapeyron_pressure_pa(
            std::max(0.0, -temperature));
        const double shimmer = volcanic_shimmer_offset_px(0.0, 1.0, 100.0);
        accumulated_pressure += pressure;
        assert(std::isfinite(ice));
        assert(std::isfinite(pressure));
        assert(std::isfinite(shimmer));
    }
    assert(std::isfinite(accumulated_pressure));
}

int main() {
    test_environment_conservation();
    test_volcanic_kernel();
    test_swamp_solvers();
    test_crystal_optics();
    test_tundra_phase_change();
    test_video_lod_and_no_bake();
    test_debug_static_10000_frames();
    std::cout << "PASS: test_environment_conservation\n"
              << "PASS: test_volcanic_kernel\n"
              << "PASS: test_swamp_solvers\n"
              << "PASS: test_crystal_optics\n"
              << "PASS: test_tundra_phase_change\n"
              << "PASS: test_video_lod_and_no_bake\n"
              << "PASS: test_debug_static_10000_frames\n"
              << "ALL ENVIRONMENT TESTS PASSED\n";
}
