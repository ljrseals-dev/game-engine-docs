#pragma once

#include "engine/core/math.hpp"

#include <cstdint>

namespace engine::physics::snow {

inline constexpr double ice_specific_heat_j_kg_k = 2100.0;
inline constexpr double latent_heat_fusion_j_kg = 334000.0;
inline constexpr double water_density_kg_m3 = 1000.0;
inline constexpr double water_surface_tension_n_m = 0.072;
inline constexpr double gravity_m_s2 = 9.81;
inline constexpr double ice_ior = 1.31;
inline constexpr double water_ior = 1.333;
inline constexpr double air_ior = 1.0;
inline constexpr double snow_albedo = 0.85;

struct SnowReservoir {
    double mass_kg{};
    double temperature_c{};
    double area_m2{1.0};
};

struct MeltResult {
    double energy_j{};
    double melted_mass_kg{};
    double remaining_mass_kg{};
    double resulting_temperature_c{};
};

struct WaterLedger {
    double input_m3{};
    double nodes_m3{};
    double drips_m3{};
    double trails_m3{};
    double evaporated_m3{};
};

struct DropletGraphParameters {
    double drainage_fraction{0.1};
    double trail_fraction{0.25};
    double evaporation_fraction{0.001};
    double drip_threshold_m3{1.0e-8};
};

struct DropletGraphResult {
    WaterLedger ledger{};
    std::uint32_t drip_events{};
};

struct LodParameters {
    double hero_radius_m{5.0};
    double scale{1.0};
};

struct LodResult {
    bool full_simulation{};
    double blend{};
};

struct Droplet {
    engine::core::Vec3 position_m{};
    engine::core::Vec3 velocity_m_s{};
    double volume_m3{};
};

struct MaterialTextureMetadata {
    bool contains_sun_lighting{};
    bool contains_direct_solar_term{};
    bool contains_view_dependent_lighting{};
};

struct FrameParameters {
    double fixed_dt_s{1.0 / 120.0};
    double hero_radius_m{5.0};
    double lod_scale{1.0};
    double shutter_seconds{1.0 / 48.0};
    bool static_camera{};
    bool conservation_debug{true};
    bool nan_trap{true};
};

struct FrameInput {
    double time_s{};
    engine::core::Vec3 camera_position_m{};
    bool particle_in_frustum{true};
    double air_temperature_c{};
    double heat_transfer_w_m2_k{10.0};
    engine::core::Vec3 wind_m_s{};
    engine::core::Vec3 snow_patch_position_m{};
};

struct FrameOutput {
    bool in_hero_zone{};
    double lod_blend{};
    double wetness{};
    double motion_blur_length_m{};
    std::uint32_t drip_events{};
    bool wind_active{};
    double full_simulation_area_m2{};
};

[[nodiscard]] MeltResult solve_melt(
    double snow_mass_kg, double snow_temperature_c,
    double air_temperature_c, double heat_transfer_w_m2_k,
    double area_m2, double dt_s);

[[nodiscard]] double melt_mass_to_volume(double mass_kg);

[[nodiscard]] DropletGraphResult solve_droplet_graph(
    const WaterLedger& previous, double new_input_m3,
    const DropletGraphParameters& parameters);

[[nodiscard]] engine::core::Vec3 solve_droplet_velocity(
    const engine::core::Vec3& velocity_m_s,
    const engine::core::Vec3& wind_m_s, double dt_s);

[[nodiscard]] LodResult solve_lod(
    double distance_m, const LodParameters& parameters,
    bool in_frustum);

[[nodiscard]] double solve_fresnel_normal(double n1, double n2);
[[nodiscard]] double solve_motion_blur_length(
    double speed_m_s, double shutter_seconds);

[[nodiscard]] bool ledger_is_conserved(
    const WaterLedger& ledger, double relative_tolerance = 1.0e-10) noexcept;

void validate_no_bake(const MaterialTextureMetadata& metadata);

[[nodiscard]] FrameOutput advance_frame(
    SnowReservoir& snow, WaterLedger& water, Droplet& droplet,
    const FrameInput& input, const FrameParameters& frame,
    const DropletGraphParameters& graph);

} // namespace engine::physics::snow
