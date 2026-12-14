#pragma once

#include <cmath>

namespace engine::physics::environment {

inline constexpr double gravity_m_s2 = 9.81;
inline constexpr double water_density_kg_m3 = 1000.0;
inline constexpr double water_surface_tension_n_m = 0.072;
inline constexpr double latent_heat_fusion_j_kg = 334000.0;
inline constexpr double water_melting_point_k = 273.15;

struct VolcanicState {
    double heat_input_j{};
    double stored_heat_j{};
    double radiated_heat_j{};
    double conducted_heat_j{};
};
struct SwampState {
    double gas_input_m3{};
    double attached_bubbles_m3{};
    double rising_bubbles_m3{};
    double escaped_gas_m3{};
};
struct CrystalState {
    double mineral_input_kg{};
    double deposited_kg{};
    double dissolved_or_remaining_kg{};
};
struct TundraState {
    double water_input_kg{};
    double liquid_kg{};
    double ice_kg{};
    double runoff_kg{};
    double evaporated_kg{};
};

[[nodiscard]] double volcanic_radial_heat_w_m2(
    double source_power_w, double radius_m, double distance_m);
[[nodiscard]] double volcanic_shimmer_offset_px(
    double refractive_gradient_per_m, double path_length_m,
    double pixel_scale_px_per_rad);
[[nodiscard]] bool volcanic_energy_conserved(
    const VolcanicState& state, double relative_tolerance = 1.0e-10) noexcept;

[[nodiscard]] double swamp_tate_detach_mass_kg(
    double contact_radius_m, double surface_tension_n_m = water_surface_tension_n_m);
[[nodiscard]] double swamp_stokes_rise_velocity_m_s(
    double bubble_radius_m, double liquid_density_kg_m3,
    double gas_density_kg_m3, double dynamic_viscosity_pa_s);
[[nodiscard]] bool swamp_gas_conserved(
    const SwampState& state, double relative_tolerance = 1.0e-10) noexcept;

[[nodiscard]] double crystal_fresnel_normal(
    double incident_ior, double transmitted_ior);
[[nodiscard]] double crystal_birefringent_deviation_rad(
    double incident_angle_rad, double ordinary_ior, double extraordinary_ior);
[[nodiscard]] bool crystal_mass_conserved(
    const CrystalState& state, double relative_tolerance = 1.0e-10) noexcept;

[[nodiscard]] double tundra_clausius_clapeyron_pressure_pa(
    double undercooling_k);
[[nodiscard]] double tundra_ice_fraction(double temperature_c,
                                         double refreeze_band_k);
[[nodiscard]] bool tundra_water_conserved(
    const TundraState& state, double relative_tolerance = 1.0e-10) noexcept;

[[nodiscard]] double lod_blend(double distance_m, double hero_radius_m,
                               double lod_scale);
[[nodiscard]] double motion_blur_length_m(double speed_m_s,
                                          double shutter_angle_deg,
                                          double frame_rate_hz);
[[nodiscard]] bool texture_is_unbaked(bool contains_sun_term,
                                       bool contains_view_dependent_term) noexcept;

} // namespace engine::physics::environment
