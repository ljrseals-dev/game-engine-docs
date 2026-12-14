#include "engine/physics/environment_solvers.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace engine::physics::environment {
namespace {
void require_finite_nonnegative(double value, const char* label) {
    if (!std::isfinite(value) || value < 0.0) throw std::invalid_argument(label);
}
bool balanced(double input, double a, double b, double c, double d,
              double tolerance) noexcept {
    const double values[]{input, a, b, c, d, tolerance};
    for (double v : values) if (!std::isfinite(v) || v < 0.0) return false;
    const double sum = a + b + c + d;
    return std::abs(input - sum) <= tolerance * std::max(1.0, input);
}
} // namespace

double volcanic_radial_heat_w_m2(double power, double radius, double distance) {
    require_finite_nonnegative(power, "source power must be finite and nonnegative");
    if (!std::isfinite(radius) || radius <= 0.0) throw std::invalid_argument("kernel radius must be positive");
    require_finite_nonnegative(distance, "distance must be finite and nonnegative");
    const double x = distance / radius;
    return power / (1.0 + x * x);
}

double volcanic_shimmer_offset_px(double gradient, double path, double scale) {
    if (!std::isfinite(gradient) || !std::isfinite(path) || path < 0.0 ||
        !std::isfinite(scale) || scale < 0.0) throw std::invalid_argument("invalid shimmer input");
    return std::abs(gradient) * path * scale;
}

bool volcanic_energy_conserved(const VolcanicState& s, double tol) noexcept {
    return balanced(s.heat_input_j, s.stored_heat_j, s.radiated_heat_j,
                    s.conducted_heat_j, 0.0, tol);
}

double swamp_tate_detach_mass_kg(double contact_radius, double gamma) {
    if (!std::isfinite(contact_radius) || contact_radius <= 0.0 ||
        !std::isfinite(gamma) || gamma <= 0.0) throw std::invalid_argument("invalid Tate-law input");
    return 2.0 * 3.14159265358979323846 * contact_radius * gamma / gravity_m_s2;
}

double swamp_stokes_rise_velocity_m_s(double radius, double liquid_density,
                                      double gas_density, double viscosity) {
    if (!std::isfinite(radius) || radius <= 0.0 ||
        !std::isfinite(liquid_density) || liquid_density <= 0.0 ||
        !std::isfinite(gas_density) || gas_density < 0.0 ||
        liquid_density <= gas_density || !std::isfinite(viscosity) || viscosity <= 0.0)
        throw std::invalid_argument("invalid Stokes-rise input");
    return 2.0 * (liquid_density - gas_density) * gravity_m_s2 *
           radius * radius / (9.0 * viscosity);
}

bool swamp_gas_conserved(const SwampState& s, double tol) noexcept {
    return balanced(s.gas_input_m3, s.attached_bubbles_m3,
                    s.rising_bubbles_m3, s.escaped_gas_m3, 0.0, tol);
}

double crystal_fresnel_normal(double n1, double n2) {
    if (!std::isfinite(n1) || !std::isfinite(n2) || n1 <= 0.0 || n2 <= 0.0)
        throw std::invalid_argument("refractive indices must be positive");
    const double r = (n1 - n2) / (n1 + n2);
    return r * r;
}

double crystal_birefringent_deviation_rad(double incident, double no, double ne) {
    if (!std::isfinite(incident) || std::abs(incident) >= 1.5707963267948966 ||
        !std::isfinite(no) || !std::isfinite(ne) || no <= 0.0 || ne <= 0.0)
        throw std::invalid_argument("invalid birefringence input");
    if (std::abs(no - ne) <= 1.0e-14) return 0.0;
    const double s = std::clamp((no / ne) * std::sin(incident), -1.0, 1.0);
    return std::asin(s) - incident;
}

bool crystal_mass_conserved(const CrystalState& s, double tol) noexcept {
    return balanced(s.mineral_input_kg, s.deposited_kg,
                    s.dissolved_or_remaining_kg, 0.0, 0.0, tol);
}

double tundra_clausius_clapeyron_pressure_pa(double undercooling) {
    require_finite_nonnegative(undercooling, "undercooling must be nonnegative");
    constexpr double rho_ice_kg_m3 = 917.0;
    return rho_ice_kg_m3 * latent_heat_fusion_j_kg *
           undercooling / water_melting_point_k;
}

double tundra_ice_fraction(double temperature_c, double band) {
    if (!std::isfinite(temperature_c) || !std::isfinite(band) || band <= 0.0)
        throw std::invalid_argument("invalid refreeze input");
    return std::clamp(-temperature_c / band, 0.0, 1.0);
}

bool tundra_water_conserved(const TundraState& s, double tol) noexcept {
    return balanced(s.water_input_kg, s.liquid_kg, s.ice_kg,
                    s.runoff_kg, s.evaporated_kg, tol);
}

double lod_blend(double distance, double radius, double scale) {
    require_finite_nonnegative(distance, "distance must be nonnegative");
    if (!std::isfinite(radius) || radius <= 0.0 ||
        !std::isfinite(scale) || scale <= 0.0) throw std::invalid_argument("invalid LOD radius");
    return std::clamp((radius * scale - distance) / (radius * scale), 0.0, 1.0);
}

double motion_blur_length_m(double speed, double shutter_angle, double fps) {
    require_finite_nonnegative(speed, "speed must be nonnegative");
    if (!std::isfinite(shutter_angle) || shutter_angle < 0.0 || shutter_angle > 360.0 ||
        !std::isfinite(fps) || fps <= 0.0) throw std::invalid_argument("invalid shutter input");
    return speed * (shutter_angle / 360.0) / fps;
}

bool texture_is_unbaked(bool sun, bool view_dependent) noexcept {
    return !sun && !view_dependent;
}
} // namespace engine::physics::environment
