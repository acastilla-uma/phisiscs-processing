#include "stability/estimator.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace stability {
namespace {

constexpr double pi = 3.14159265358979323846;
constexpr float gravity = 9.80665f;
constexpr float ltr_threshold = 0.80f;
constexpr float ttr_horizon_s = 3.0f;

}  // namespace

Estimator::Estimator(VehicleParameters vehicle) : vehicle_(vehicle) {
    const float half_track = vehicle.track_m * 0.5f;
    const float gravity_moment = vehicle.mass_kg * gravity * vehicle.cog_height_m;
    doback_radius_ = std::hypot(half_track, vehicle.cog_height_m);
    roll_natural_frequency_ = std::sqrt(std::max(
        10.0f, (vehicle.roll_stiffness_nm_rad - gravity_moment) / vehicle.roll_inertia_kg_m2));
    const float pivot_radius = std::hypot(vehicle.cog_height_m, half_track);
    gravity_deviation_limit_ = (pivot_radius - vehicle.cog_height_m) / vehicle.cog_height_m;
    attitude_gain_ = roll_natural_frequency_ / static_cast<float>(pi);
    const float track_to_wheelbase = vehicle.track_m / vehicle.wheelbase_m;
    pitch_correction_scale_ = track_to_wheelbase * track_to_wheelbase;
    roll_load_fraction_ = gravity_moment / vehicle.roll_stiffness_nm_rad;
    inverse_mg_track_ = 1.0f / (vehicle.mass_kg * gravity * vehicle.track_m);
}

float Estimator::update_doback(const ImuSample& imu) {
    constexpr float k1 = 1.15f;
    constexpr float k2 = 2.05f;
    constexpr float msi = 0.07f;
    constexpr float coefficient = 7.14f;

    roll_history_[roll_history_index_] = static_cast<double>(imu.gy_mdps / 1000.0f);
    roll_history_index_ = (roll_history_index_ + 1) % roll_history_.size();
    const double average_rate = std::accumulate(roll_history_.begin(), roll_history_.end(), 0.0)
                                / static_cast<double>(roll_history_.size());
    const float az = std::abs(imu.az_mg) < 1.0f
        ? (imu.az_mg >= 0.0f ? 1.0f : -1.0f) : imu.az_mg;
    const double angle = (std::atan(static_cast<double>(imu.ax_mg / az)) * 180.0) / pi;
    const double height = std::cos(((60.0f - std::abs(angle)) * pi) / 180.0) * doback_radius_;
    const double radius_squared = std::pow(doback_radius_, 2.0);
    const double denominator = radius_squared - std::pow(height, 2.0);
    const float track_mm = vehicle_.track_m * 1000.0f;
    const double critical_angle = denominator > 1e-6
        ? ((std::atan((0.5 * (track_mm / 1000.0)) / std::sqrt(denominator)) * 180.0) / pi)
        : 30.0;
    const double critical_rate = std::sqrt(
        (9.81 * (doback_radius_ - height)) / (0.5 * k2 * radius_squared));

    const double position_term = k1 * (std::abs(angle) / critical_angle);
    // The original expression is undefined when both rates vanish.
    const double velocity_term = average_rate == 0.0 ? 0.0
        : (k2 * std::pow((average_rate * msi) / critical_rate, 2.0))
              / (1.0 - (std::abs(angle) / (coefficient * critical_angle)));
    return std::clamp(static_cast<float>(1.0 - position_term - velocity_term), 0.0f, 1.0f);
}

Indicators Estimator::update(const ImuSample& imu) {
    const float si = update_doback(imu);
    const float dt = imu.dt_us * 1e-6f;
    constexpr float deg_to_rad = static_cast<float>(pi / 180.0);

    const float acc_bandwidth_dt = 3.0f * roll_natural_frequency_ * dt;
    const float gyro_bandwidth_dt = 7.0f * roll_natural_frequency_ * dt;
    const float acc_gain = acc_bandwidth_dt / (1.0f + acc_bandwidth_dt);
    const float gyro_gain = gyro_bandwidth_dt / (1.0f + gyro_bandwidth_dt);

    ax_ += acc_gain * ((imu.ax_mg * 0.001f) * gravity - ax_);
    ay_ += acc_gain * ((imu.ay_mg * 0.001f) * gravity - ay_);
    az_ += acc_gain * ((imu.az_mg * 0.001f) * gravity - az_);

    const float previous_roll_rate = roll_rate_;
    const float previous_pitch_rate = pitch_rate_;
    roll_rate_ += gyro_gain * ((imu.gy_mdps * 0.001f) * deg_to_rad - roll_rate_);
    pitch_rate_ += gyro_gain * ((imu.gx_mdps * 0.001f) * deg_to_rad - pitch_rate_);
    yaw_rate_ += gyro_gain * ((imu.gz_mdps * 0.001f) * deg_to_rad - yaw_rate_);

    const float acc_norm = std::sqrt(ax_ * ax_ + ay_ * ay_ + az_ * az_);
    float roll_correction = 0.0f;
    float pitch_correction = 0.0f;
    if (acc_norm > 1e-3f) {
        const float deviation = std::abs(acc_norm - gravity) / gravity;
        const float gain = deviation < gravity_deviation_limit_
            ? attitude_gain_ * (1.0f - deviation / gravity_deviation_limit_) : 0.0f;
        const float lateral_acc = -ax_ / acc_norm;
        const float longitudinal_acc = ay_ / acc_norm;
        const float vertical_acc = az_ / acc_norm;

        const float lateral_gravity = 2.0f * (q0_ * q1_ + q2_ * q3_);
        const float longitudinal_gravity = 2.0f * (q0_ * q2_ - q1_ * q3_);
        const float vertical_gravity = q0_ * q0_ - q1_ * q1_ - q2_ * q2_ + q3_ * q3_;
        roll_correction = (lateral_acc * vertical_gravity - vertical_acc * lateral_gravity) * gain;
        pitch_correction = (longitudinal_acc * vertical_gravity - vertical_acc * longitudinal_gravity)
                           * gain * pitch_correction_scale_;
    }

    const float roll_gyro = roll_rate_ + roll_correction;
    const float pitch_gyro = pitch_rate_ + pitch_correction;
    const float half_dt = 0.5f * dt;
    const float q0 = q0_, q1 = q1_, q2 = q2_, q3 = q3_;
    q0_ += (-q1 * roll_gyro - q2 * pitch_gyro - q3 * yaw_rate_) * half_dt;
    q1_ += (q0 * roll_gyro + q2 * yaw_rate_ - q3 * pitch_gyro) * half_dt;
    q2_ += (q0 * pitch_gyro - q1 * yaw_rate_ + q3 * roll_gyro) * half_dt;
    q3_ += (q0 * yaw_rate_ + q1 * pitch_gyro - q2 * roll_gyro) * half_dt;
    const float inverse_qnorm = 1.0f / std::sqrt(q0_ * q0_ + q1_ * q1_ + q2_ * q2_ + q3_ * q3_);
    q0_ *= inverse_qnorm;
    q1_ *= inverse_qnorm;
    q2_ *= inverse_qnorm;
    q3_ *= inverse_qnorm;

    const float roll = std::atan2(2.0f * (q0_ * q1_ + q2_ * q3_),
                                  1.0f - 2.0f * (q1_ * q1_ + q2_ * q2_));
    const float load_roll = std::atan2(-ax_, az_);
    const float effective_roll = (1.0f - roll_load_fraction_) * roll + roll_load_fraction_ * load_roll;

    const float roll_derivative = dt > 1e-6f ? (roll_rate_ - previous_roll_rate) / dt : 0.0f;
    const float pitch_derivative = dt > 1e-6f ? (pitch_rate_ - previous_pitch_rate) / dt : 0.0f;
    roll_acceleration_ += acc_gain * (roll_derivative - roll_acceleration_);
    pitch_acceleration_ += acc_gain * (pitch_derivative - pitch_acceleration_);

    const float vertical_force_per_mass = std::max(az_, 0.25f * gravity);
    const float vertical_force = vehicle_.mass_kg * vertical_force_per_mass;
    const float zmp_x = -vehicle_.cog_height_m * (ay_ / vertical_force_per_mass)
                        - (vehicle_.pitch_inertia_kg_m2 * pitch_acceleration_) / vertical_force;
    const float zmp_y = -vehicle_.cog_height_m * (-ax_ / vertical_force_per_mass)
                        + (vehicle_.roll_inertia_kg_m2 * roll_acceleration_) / vertical_force;

    const float stiffness = vehicle_.roll_stiffness_nm_rad;
    const float damping = vehicle_.roll_damping_nm_s_rad;
    const float ltr = 2.0f * (stiffness * effective_roll + damping * roll_rate_) * inverse_mg_track_;
    float ttr = ttr_horizon_s;
    if (std::abs(ltr) >= ltr_threshold) {
        ttr = 0.02f;
    } else if (std::abs(roll_rate_) > 0.02f && effective_roll * roll_rate_ > 0.0f) {
        const float target_ltr = effective_roll > 0.0f ? ltr_threshold : -ltr_threshold;
        const float remaining_moment = (target_ltr / (2.0f * inverse_mg_track_))
                                       - stiffness * effective_roll - damping * roll_rate_;
        const float candidate = remaining_moment / (stiffness * roll_rate_);
        if (candidate > 0.0f && candidate < ttr_horizon_s) {
            ttr = candidate;
        }
    }

    return {si, ltr, zmp_x, zmp_y, ttr};
}

}  // namespace stability
