#pragma once

#include <array>
#include <cstddef>

namespace stability {

struct VehicleParameters {
    float mass_kg;
    float track_m;
    float wheelbase_m;
    float cog_height_m;
    float front_distance_ratio;
    float roll_inertia_kg_m2;
    float pitch_inertia_kg_m2;
    float roll_stiffness_nm_rad;
    float roll_damping_nm_s_rad;
};

inline constexpr VehicleParameters hmmwv_parameters{
    2573.14f, 1.8194f, 3.3779f, 0.7850f, 0.4834f,
    1078.52f, 2955.66f, 46000.0f, 3850.0f
};

// Doback axes. Acceleration is specific force, including +1000 mg on Z at rest.
struct ImuSample {
    float ax_mg;    // Right
    float ay_mg;    // Forward
    float az_mg;    // Up
    float gx_mdps;  // Pitch rate about the vehicle's left axis
    float gy_mdps;  // Roll rate about the vehicle's forward axis
    float gz_mdps;  // Yaw rate about the vehicle's up axis
    float dt_us;
};

struct Indicators {
    float si_doback;
    float ltr_lateral;
    float zmp_x_m;  // Forward
    float zmp_y_m;  // Left
    float ttr_s;
};

class Estimator {
public:
    // Vehicle parameters must describe a physical vehicle with positive dimensions,
    // mass, inertia and roll stiffness.
    explicit Estimator(VehicleParameters vehicle = hmmwv_parameters);

    // Feed finite samples in time order with a positive sampling interval.
    Indicators update(const ImuSample& imu);

private:
    float update_doback(const ImuSample& imu);

    VehicleParameters vehicle_;
    float doback_radius_;
    float roll_natural_frequency_;
    float gravity_deviation_limit_;
    float attitude_gain_;
    float pitch_correction_scale_;
    float roll_load_fraction_;
    float inverse_mg_track_;

    std::array<double, 10> roll_history_{};
    std::size_t roll_history_index_ = 0;
    float q0_ = 1.0f;
    float q1_ = 0.0f;
    float q2_ = 0.0f;
    float q3_ = 0.0f;
    float ax_ = 0.0f;
    float ay_ = 0.0f;
    float az_ = 9.80665f;
    float roll_rate_ = 0.0f;
    float pitch_rate_ = 0.0f;
    float yaw_rate_ = 0.0f;
    float roll_acceleration_ = 0.0f;
    float pitch_acceleration_ = 0.0f;
};

}  // namespace stability
