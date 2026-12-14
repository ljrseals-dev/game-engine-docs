#include "engine/physics/snow.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace engine::physics::snow {
namespace {
constexpr double epsilon = 1.0e-12;
constexpr double pi = 3.14159265358979323846;

[[nodiscard]] bool finite_vec3(const engine::core::Vec3& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

[[nodiscard]] double length(const engine::core::Vec3& v) noexcept {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

[[nodiscard]] engine::core::Vec3 add(
    const engine::core::Vec3& a, const engine::core::Vec3& b) noexcept {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

[[nodiscard]] engine::core::Vec3 scale(
    const engine::core::Vec3& v, double s) noexcept {
    return {static_cast<float>(v.x * s),
            static_cast<float>(v.y * s),
            static_cast<float>(v.z * s)};
}
} // namespace

MeltResult solve_melt(
    double snow_mass_kg, double snow_temperature_c,
    double air_temperature_c, double heat_transfer_w_m2_k,
    double area_m2, double dt_s) {
    if (!std::isfinite(snow_mass_kg) || snow_mass_kg < 0.0 ||
        !std::isfinite(snow_temperature_c) || snow_temperature_c > 0.0 ||
        !std::isfinite(air_temperature_c) ||
        !std::isfinite(heat_transfer_w_m2_k) || heat_transfer_w_m2_k < 0.0 ||
        !std::isfinite(area_m2) || area_m2 <= 0.0 ||
        !std::isfinite(dt_s) || dt_s < 0.0) {
        throw std::invalid_argument("Invalid snow melt input");
    }
    if (snow_mass_kg <= epsilon || dt_s <= 0.0 ||
        heat_transfer_w_m2_k <= 0.0 ||
        air_temperature_c <= snow_temperature_c) {
        return {0.0, 0.0, snow_mass_kg, snow_temperature_c};
    }

    const double heat_capacity_j_k =
        snow_mass_kg * ice_specific_heat_j_kg_k;
    const double conductance_w_k = heat_transfer_w_m2_k * area_m2;
    if (air_temperature_c <= 0.0) {
        const double decay = std::exp(
            -conductance_w_k * dt_s / heat_capacity_j_k);
        const double new_temperature = air_temperature_c +
            (snow_temperature_c - air_temperature_c) * decay;
        const double absorbed_energy = heat_capacity_j_k *
            (new_temperature - snow_temperature_c);
        return {std::max(0.0, absorbed_energy), 0.0,
                snow_mass_kg, std::min(0.0, new_temperature)};
    }

    const double time_to_melting_point =
        snow_temperature_c < 0.0
            ? heat_capacity_j_k / conductance_w_k *
                std::log((air_temperature_c - snow_temperature_c) /
                         air_temperature_c)
            : 0.0;

    if (dt_s <= time_to_melting_point) {
        const double decay = std::exp(
            -conductance_w_k * dt_s / heat_capacity_j_k);
        const double new_temperature = air_temperature_c +
            (snow_temperature_c - air_temperature_c) * decay;
        const double absorbed_energy = heat_capacity_j_k *
            (new_temperature - snow_temperature_c);
        return {std::max(0.0, absorbed_energy), 0.0,
                snow_mass_kg, std::min(0.0, new_temperature)};
    }

    const double sensible_energy = heat_capacity_j_k *
        std::max(0.0, -snow_temperature_c);
    const double latent_energy_available = conductance_w_k *
        air_temperature_c * (dt_s - time_to_melting_point);
    const double melt_mass = std::min(
        snow_mass_kg, latent_energy_available / latent_heat_fusion_j_kg);
    const double absorbed_energy = sensible_energy +
        melt_mass * latent_heat_fusion_j_kg;
    return {absorbed_energy, melt_mass,
            snow_mass_kg - melt_mass, 0.0};
}

