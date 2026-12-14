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
    const double x = static_cast<double>(v.x);
    const double y = static_cast<double>(v.y);
    const double z = static_cast<double>(v.z);
    return std::sqrt(x * x + y * y + z * z);
}

[[nodiscard]] engine::core::Vec3 add(
    const engine::core::Vec3& a, const engine::core::Vec3& b) noexcept {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

[[nodiscard]] engine::core::Vec3 scale(
    const engine::core::Vec3& v, double s) noexcept {
    return {static_cast<float>(static_cast<double>(v.x) * s),
            static_cast<float>(static_cast<double>(v.y) * s),
            static_cast<float>(static_cast<double>(v.z) * s)};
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

double melt_mass_to_volume(double mass_kg) {
    if (!std::isfinite(mass_kg) || mass_kg < 0.0) {
        throw std::invalid_argument("Melt mass must be finite and nonnegative");
    }
    return mass_kg / water_density_kg_m3;
}

DropletGraphResult solve_droplet_graph(
    const WaterLedger& previous, double new_input_m3,
    const DropletGraphParameters& p) {
    const double values[] = {previous.input_m3, previous.nodes_m3,
        previous.drips_m3, previous.trails_m3, previous.evaporated_m3,
        new_input_m3, p.drainage_fraction, p.trail_fraction,
        p.evaporation_fraction, p.drip_threshold_m3};
    for (double value : values) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument("Non-finite droplet graph input");
        }
    }
    if (previous.input_m3 < 0.0 || previous.nodes_m3 < 0.0 ||
        previous.drips_m3 < 0.0 || previous.trails_m3 < 0.0 ||
        previous.evaporated_m3 < 0.0 || new_input_m3 < 0.0 ||
        p.drainage_fraction < 0.0 || p.drainage_fraction > 1.0 ||
        p.trail_fraction < 0.0 || p.trail_fraction > 1.0 ||
        p.evaporation_fraction < 0.0 || p.evaporation_fraction > 1.0 ||
        p.drip_threshold_m3 <= 0.0 ||
        !ledger_is_conserved(previous)) {
        throw std::invalid_argument("Invalid or unbalanced droplet graph state");
    }

    WaterLedger out = previous;
    out.input_m3 += new_input_m3;
    out.nodes_m3 += new_input_m3;

    const double evaporated = out.nodes_m3 * p.evaporation_fraction;
    out.nodes_m3 -= evaporated;
    out.evaporated_m3 += evaporated;

    const double drained = out.nodes_m3 * p.drainage_fraction;
    out.nodes_m3 -= drained;
    const double trail = drained * p.trail_fraction;
    const double drip = drained - trail;
    out.trails_m3 += trail;
    out.drips_m3 += drip;

    const auto event_count = static_cast<std::uint32_t>(
        std::min(4294967295.0, std::floor(drip / p.drip_threshold_m3)));
    if (!ledger_is_conserved(out)) {
        throw std::runtime_error("Droplet graph violated water conservation");
    }
    return {out, event_count};
}

engine::core::Vec3 solve_droplet_velocity(
    const engine::core::Vec3& velocity, const engine::core::Vec3& wind,
    double dt_s) {
    if (!finite_vec3(velocity) || !finite_vec3(wind) ||
        !std::isfinite(dt_s) || dt_s < 0.0) {
        throw std::invalid_argument("Invalid droplet motion input");
    }
    constexpr double drag_per_second = 0.35;
    const engine::core::Vec3 acceleration{
        static_cast<float>(drag_per_second *
            (static_cast<double>(wind.x) - velocity.x)),
        static_cast<float>(drag_per_second *
            (static_cast<double>(wind.y) - velocity.y)),
        static_cast<float>(-gravity_m_s2 + drag_per_second *
            (static_cast<double>(wind.z) - velocity.z))};
    return add(velocity, scale(acceleration, dt_s));
}

LodResult solve_lod(
    double distance_m, const LodParameters& p, bool in_frustum) {
    if (!std::isfinite(distance_m) || distance_m < 0.0 ||
        !std::isfinite(p.hero_radius_m) || p.hero_radius_m <= 0.0 ||
        !std::isfinite(p.scale) || p.scale <= 0.0) {
        throw std::invalid_argument("Invalid snow LOD input");
    }
    const double radius = p.hero_radius_m * p.scale;
    const double blend = std::clamp((radius - distance_m) / radius, 0.0, 1.0);
    return {in_frustum && distance_m <= p.hero_radius_m, blend};
}

double solve_fresnel_normal(double n1, double n2) {
    if (!std::isfinite(n1) || !std::isfinite(n2) || n1 <= 0.0 || n2 <= 0.0) {
        throw std::invalid_argument("Refractive indices must be finite and positive");
    }
    const double ratio = (n1 - n2) / (n1 + n2);
    return ratio * ratio;
}

double solve_motion_blur_length(double speed_m_s, double shutter_seconds) {
    if (!std::isfinite(speed_m_s) || speed_m_s < 0.0 ||
        !std::isfinite(shutter_seconds) || shutter_seconds < 0.0) {
        throw std::invalid_argument("Invalid motion blur input");
    }
    return speed_m_s * shutter_seconds;
}

bool ledger_is_conserved(const WaterLedger& w, double tolerance) noexcept {
    const double values[] = {w.input_m3, w.nodes_m3, w.drips_m3,
        w.trails_m3, w.evaporated_m3, tolerance};
    for (double value : values) {
        if (!std::isfinite(value)) return false;
    }
    if (w.input_m3 < 0.0 || w.nodes_m3 < 0.0 || w.drips_m3 < 0.0 ||
        w.trails_m3 < 0.0 || w.evaporated_m3 < 0.0 || tolerance < 0.0) {
        return false;
    }
    const double accounted = w.nodes_m3 + w.drips_m3 +
        w.trails_m3 + w.evaporated_m3;
    return std::abs(w.input_m3 - accounted) <=
        tolerance * std::max(1.0, std::abs(w.input_m3));
}

void validate_no_bake(const MaterialTextureMetadata& metadata) {
    if (metadata.contains_sun_lighting || metadata.contains_direct_solar_term ||
        metadata.contains_view_dependent_lighting) {
        throw std::runtime_error("NO_BAKE violation: texture contains baked lighting");
    }
}

FrameOutput advance_frame(
    SnowReservoir& snow, WaterLedger& water, Droplet& droplet,
    const FrameInput& input, const FrameParameters& frame,
    const DropletGraphParameters& graph) {
    if (!std::isfinite(input.time_s) || !std::isfinite(frame.fixed_dt_s) ||
        frame.fixed_dt_s <= 0.0 || !std::isfinite(frame.hero_radius_m) ||
        frame.hero_radius_m <= 0.0 || !std::isfinite(frame.lod_scale) ||
        frame.lod_scale <= 0.0 || !std::isfinite(frame.shutter_seconds) ||
        frame.shutter_seconds < 0.0 || !finite_vec3(input.camera_position_m) ||
        !finite_vec3(input.snow_patch_position_m) ||
        !finite_vec3(droplet.position_m) || !finite_vec3(droplet.velocity_m_s) ||
        !std::isfinite(droplet.volume_m3) || droplet.volume_m3 < 0.0) {
        throw std::invalid_argument("Invalid snow frame state");
    }

    const double dx = static_cast<double>(input.snow_patch_position_m.x) -
        static_cast<double>(input.camera_position_m.x);
    const double dy = static_cast<double>(input.snow_patch_position_m.y) -
        static_cast<double>(input.camera_position_m.y);
    const double dz = static_cast<double>(input.snow_patch_position_m.z) -
        static_cast<double>(input.camera_position_m.z);
    const double distance_m = std::sqrt(dx * dx + dy * dy + dz * dz);
    const LodResult lod = solve_lod(
        distance_m, {frame.hero_radius_m, frame.lod_scale}, input.particle_in_frustum);
    const bool wind_active = !frame.static_camera;
    const auto wind = wind_active ? input.wind_m_s : engine::core::Vec3{};

    double full_area = 0.0;
    std::uint32_t drip_events = 0;
    if (lod.full_simulation) {
        full_area = std::min(
            snow.area_m2, pi * frame.hero_radius_m * frame.hero_radius_m);
        if (!std::isfinite(snow.mass_kg) || snow.mass_kg < 0.0 ||
            !std::isfinite(snow.temperature_c) || snow.temperature_c > 0.0 ||
            !std::isfinite(snow.area_m2) || snow.area_m2 <= 0.0 ||
            !std::isfinite(input.air_temperature_c) ||
            !std::isfinite(input.heat_transfer_w_m2_k)) {
            throw std::invalid_argument("Invalid snow reservoir or thermal input");
        }
        const MeltResult melt = solve_melt(
            snow.mass_kg, snow.temperature_c, input.air_temperature_c,
            input.heat_transfer_w_m2_k, full_area, frame.fixed_dt_s);
        snow.mass_kg = melt.remaining_mass_kg;
        snow.temperature_c = melt.resulting_temperature_c;
        const double volume = melt_mass_to_volume(melt.melted_mass_kg);
        const DropletGraphResult graph_result =
            solve_droplet_graph(water, volume, graph);
        water = graph_result.ledger;
        drip_events = graph_result.drip_events;
        droplet.volume_m3 += volume;

        if (droplet.volume_m3 > epsilon) {
            const auto velocity =
                solve_droplet_velocity(droplet.velocity_m_s, wind, frame.fixed_dt_s);
            droplet.velocity_m_s = velocity;
            droplet.position_m.x += static_cast<float>(
                static_cast<double>(velocity.x) * frame.fixed_dt_s);
            droplet.position_m.y += static_cast<float>(
                static_cast<double>(velocity.y) * frame.fixed_dt_s);
            droplet.position_m.z += static_cast<float>(
                static_cast<double>(velocity.z) * frame.fixed_dt_s);
        }
    }

    const double speed = length(droplet.velocity_m_s);
    const double blur = solve_motion_blur_length(speed, frame.shutter_seconds);
    const double wetness = std::clamp(droplet.volume_m3 / 1.0e-4, 0.0, 1.0);

    if (frame.conservation_debug && !ledger_is_conserved(water)) {
        throw std::runtime_error("Water conservation assertion failed");
    }
    if (frame.nan_trap &&
        (!std::isfinite(input.time_s) || !std::isfinite(snow.mass_kg) ||
         !std::isfinite(snow.temperature_c) || !std::isfinite(wetness) ||
         !std::isfinite(blur) || !finite_vec3(droplet.position_m) ||
         !finite_vec3(droplet.velocity_m_s))) {
        throw std::runtime_error("Non-finite snow simulation state");
    }
    return {lod.full_simulation, lod.blend, wetness, blur,
            drip_events, wind_active, full_area};
}

} // namespace engine::physics::snow
