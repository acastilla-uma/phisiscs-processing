#include "stability/estimator.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <stdexcept>
#include <string>
#include <vector>

#include "chrono/core/ChDataPath.h"
#include "chrono/core/ChMatrix33.h"
#include "chrono/physics/ChSystem.h"
#include "chrono_models/vehicle/hmmwv/HMMWV.h"
#include "chrono_vehicle/ChVehicleDataPath.h"
#include "chrono_vehicle/terrain/RigidTerrain.h"

namespace {

using namespace chrono;
using namespace chrono::vehicle;
using chrono::vehicle::hmmwv::HMMWV_Full;
using Clock = std::chrono::steady_clock;

constexpr double step_s = 0.002;
constexpr double gravity = 9.80665;
constexpr double radians_to_degrees = 57.29577951308232;

double elapsed_us(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration<double, std::micro>(end - start).count();
}

void report_times(const char* stage, std::vector<double>& samples) {
    if (samples.empty()) {
        return;
    }
    double total = 0.0;
    for (const double sample : samples) {
        total += sample;
    }
    std::sort(samples.begin(), samples.end());
    const auto p95_index = static_cast<std::size_t>(std::ceil(0.95 * samples.size())) - 1;
    std::cout << stage << ": mean=" << total / samples.size() << " us"
              << ", p95=" << samples[p95_index] << " us"
              << ", max=" << samples.back() << " us\n";
}

struct Reference {
    double ltr;
    double cop_x_m;
    double cop_y_m;
    double total_vertical_n;
};

Reference reference_loads(HMMWV_Full& vehicle, RigidTerrain& terrain) {
    const auto vertical_force = [&](int axle, VehicleSide side) {
        return std::max(0.0, vehicle.GetVehicle().GetTire(axle, side)->ReportTireForce(&terrain).force.z());
    };

    const double front_left = vertical_force(0, VehicleSide::LEFT);
    const double front_right = vertical_force(0, VehicleSide::RIGHT);
    const double rear_left = vertical_force(1, VehicleSide::LEFT);
    const double rear_right = vertical_force(1, VehicleSide::RIGHT);
    const double left = front_left + rear_left;
    const double right = front_right + rear_right;
    const double total = left + right;
    if (total <= 50.0) {
        constexpr double unavailable = std::numeric_limits<double>::quiet_NaN();
        return {unavailable, unavailable, unavailable, total};
    }

    const auto& parameters = stability::hmmwv_parameters;
    const double front_distance = parameters.wheelbase_m * parameters.front_distance_ratio;
    const double rear_distance = parameters.wheelbase_m * (1.0 - parameters.front_distance_ratio);
    const double cop_x = ((front_left + front_right) * front_distance
                          - (rear_left + rear_right) * rear_distance) / total;
    const double cop_y = (left - right) / total * (0.5 * parameters.track_m);
    return {(right - left) / total, cop_x, cop_y, total};
}

stability::ImuSample read_imu(HMMWV_Full& vehicle, const ChVector3d& angular_velocity) {
    const auto linear_acceleration = vehicle.GetVehicle().GetPointAcceleration(ChVector3d(0, 0, 0));
    const auto proper_acceleration = vehicle.GetChassisBody()->TransformDirectionParentToLocal(
        linear_acceleration - vehicle.GetSystem()->GetGravitationalAcceleration());
    return {
        static_cast<float>(-proper_acceleration.y() / gravity * 1000.0),
        static_cast<float>(proper_acceleration.x() / gravity * 1000.0),
        static_cast<float>(proper_acceleration.z() / gravity * 1000.0),
        static_cast<float>(angular_velocity.y() * radians_to_degrees * 1000.0),
        static_cast<float>(angular_velocity.x() * radians_to_degrees * 1000.0),
        static_cast<float>(angular_velocity.z() * radians_to_degrees * 1000.0),
        static_cast<float>(step_s * 1e6)
    };
}

void configure_data_path(const char* path, void (*set_path)(const std::string&)) {
    if (*path == '\0') {
        return;
    }
    const auto directory = std::filesystem::path(path);
    if (!std::filesystem::is_directory(directory)) {
        throw std::runtime_error("Chrono data directory does not exist: " + directory.string());
    }
    set_path((directory / "").generic_string());
}

int run(const char* mesh_path, const char* csv_path) {
    if (!std::filesystem::is_regular_file(mesh_path)) {
        throw std::runtime_error(std::string("Missing terrain mesh: ") + mesh_path);
    }

    configure_data_path(SIM_CHRONO_DATA_DIR, SetChronoDataPath);
    configure_data_path(SIM_VEHICLE_DATA_DIR, SetVehicleDataPath);

    HMMWV_Full vehicle;
    vehicle.SetCollisionSystemType(ChCollisionSystem::Type::BULLET);
    vehicle.SetContactMethod(ChContactMethod::NSC);
    vehicle.SetChassisCollisionType(CollisionType::HULLS);
    vehicle.SetInitPosition(ChCoordsys<>(ChVector3d(0, 0, 0.50), QUNIT));
    vehicle.SetInitFwdVel(20.0 / 3.6);
    vehicle.SetEngineType(EngineModelType::SHAFTS);
    vehicle.SetTransmissionType(TransmissionModelType::AUTOMATIC_SIMPLE_CVT);
    vehicle.SetDriveType(DrivelineTypeWV::AWD);
    vehicle.UseTierodBodies(false);
    vehicle.SetSteeringType(SteeringTypeWV::PITMAN_ARM);
    vehicle.SetBrakeType(BrakeType::SHAFTS);
    vehicle.SetTireType(TireModelType::TMEASY);
    vehicle.SetTireStepSize(step_s);
    vehicle.Initialize();

    RigidTerrain terrain(vehicle.GetSystem());
    ChContactMaterialData contact;
    contact.mu = 0.92f;
    contact.cr = 0.05f;
    contact.Y = 2e7f;
    const auto material = contact.CreateMaterial(vehicle.GetSystem()->GetContactMethod());
    terrain.AddPatch(material, ChCoordsys<>(ChVector3d(0, 0, 0), QUNIT), mesh_path, true, 0.005, false);
    terrain.Initialize();

    std::ofstream csv;
    if (csv_path != nullptr) {
        csv.open(csv_path);
        if (!csv) {
            throw std::runtime_error(std::string("Could not open CSV: ") + csv_path);
        }
        csv.imbue(std::locale::classic());
        csv << std::setprecision(std::numeric_limits<double>::max_digits10)
            << "time_s,x_m,y_m,speed_mps,roll_reference_deg,"
               "ax_mg,ay_mg,az_mg,gx_mdps,gy_mdps,gz_mdps,dt_us,"
               "si_doback,ltr_imu,zmp_x_imu_m,zmp_y_imu_m,ttr_s,"
               "ltr_reference,cop_x_reference_m,cop_y_reference_m,total_vertical_n,"
               "imu_us,estimator_us,physics_us\n";
    }

    constexpr int maximum_steps = 22500;  // 45 simulated seconds
    std::vector<double> imu_times;
    std::vector<double> estimator_times;
    std::vector<double> physics_times;
    imu_times.reserve(maximum_steps);
    estimator_times.reserve(maximum_steps);
    physics_times.reserve(maximum_steps);

    stability::Estimator estimator;
    double rollover_time = -1.0;
    double furthest_x = 0.0;
    float min_si = 1.0f;
    float max_abs_ltr = 0.0f;
    float max_abs_zmp_x = 0.0f;
    float max_abs_zmp_y = 0.0f;
    float min_ttr = 3.0f;
    const char* stop_reason = "simulation time limit";
    const auto run_start = Clock::now();

    for (int step = 0; step < maximum_steps; ++step) {
        const double time = vehicle.GetSystem()->GetChTime();
        const auto position = vehicle.GetChassis()->GetPos();
        const double speed = vehicle.GetVehicle().GetSpeed();
        furthest_x = std::max(furthest_x, position.x());

        const auto imu_start = Clock::now();
        auto chassis = vehicle.GetChassisBody();
        const auto angular_velocity = chassis->TransformDirectionParentToLocal(chassis->GetAngVelParent());
        const auto imu = read_imu(vehicle, angular_velocity);
        const auto estimator_start = Clock::now();
        const auto indicators = estimator.update(imu);
        const auto estimator_end = Clock::now();
        min_si = std::min(min_si, indicators.si_doback);
        max_abs_ltr = std::max(max_abs_ltr, std::abs(indicators.ltr_lateral));
        max_abs_zmp_x = std::max(max_abs_zmp_x, std::abs(indicators.zmp_x_m));
        max_abs_zmp_y = std::max(max_abs_zmp_y, std::abs(indicators.zmp_y_m));
        min_ttr = std::min(min_ttr, indicators.ttr_s);

        const ChMatrix33<> rotation(chassis->GetRot());
        const double yaw = std::atan2(rotation(1, 0), rotation(0, 0));
        const double roll_deg = std::atan2(rotation(2, 1), rotation(2, 2)) * radians_to_degrees;
        if (rollover_time < 0.0 && std::abs(roll_deg) > 82.0) {
            rollover_time = time;
        }

        DriverInputs driver{};
        driver.m_steering = std::clamp(-0.18 * position.y() - 1.6 * yaw - 0.35 * angular_velocity.z(),
                                       -0.65, 0.65);
        driver.m_throttle = speed < 7.8 ? 0.55 : (speed < 8.6 ? 0.25 : 0.05);
        if (position.x() >= 165.0) {
            driver.m_throttle = 0.0;
            driver.m_braking = 0.65;
        }

        const auto reference = csv.is_open() ? reference_loads(vehicle, terrain) : Reference{};
        const auto physics_start = Clock::now();
        terrain.Synchronize(time);
        vehicle.Synchronize(time, driver, terrain);
        terrain.Advance(step_s);
        vehicle.Advance(step_s);
        const auto physics_end = Clock::now();

        imu_times.push_back(elapsed_us(imu_start, estimator_start));
        estimator_times.push_back(elapsed_us(estimator_start, estimator_end));
        physics_times.push_back(elapsed_us(physics_start, physics_end));
        if (csv.is_open()) {
            csv << time << ',' << position.x() << ',' << position.y() << ',' << speed << ',' << roll_deg << ','
                << imu.ax_mg << ',' << imu.ay_mg << ',' << imu.az_mg << ','
                << imu.gx_mdps << ',' << imu.gy_mdps << ',' << imu.gz_mdps << ',' << imu.dt_us << ','
                << indicators.si_doback << ',' << indicators.ltr_lateral << ','
                << indicators.zmp_x_m << ',' << indicators.zmp_y_m << ',' << indicators.ttr_s << ','
                << reference.ltr << ',' << reference.cop_x_m << ',' << reference.cop_y_m << ','
                << reference.total_vertical_n << ','
                << imu_times.back() << ',' << estimator_times.back() << ',' << physics_times.back() << '\n';
        }

        if (rollover_time >= 0.0 && time - rollover_time >= 1.5) {
            stop_reason = "1.5 simulated seconds after rollover";
            break;
        }
        if (position.x() >= 165.0 && speed < 0.2) {
            stop_reason = "vehicle stopped past the third bump";
            break;
        }
    }

    if (csv.is_open()) {
        csv.close();
        if (!csv) {
            throw std::runtime_error(std::string("Could not write CSV: ") + csv_path);
        }
    }

    const double wall_s = std::chrono::duration<double>(Clock::now() - run_start).count();
    std::cout << std::fixed << std::setprecision(3)
              << "Samples: " << estimator_times.size() << ", simulated: " << vehicle.GetSystem()->GetChTime()
              << " s, wall: " << wall_s << " s, furthest x: " << furthest_x << " m\n"
              << "Stop: " << stop_reason << '\n'
              << "Min SI: " << min_si << ", max |LTR|: " << max_abs_ltr
              << ", max |ZMP x|: " << max_abs_zmp_x << " m, max |ZMP y|: " << max_abs_zmp_y
              << " m, min TTR: " << min_ttr << " s\n";
    if (rollover_time >= 0.0) {
        std::cout << "Rollover detected at " << rollover_time << " simulated s\n";
    }
    report_times("IMU", imu_times);
    report_times("Stability estimator", estimator_times);
    report_times("Chrono physics", physics_times);
    return furthest_x < 116.0 ? 2 : 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: simulate_three_bumps TERRAIN.obj [OUTPUT.csv]\n";
        return 1;
    }
    try {
        return run(argv[1], argc == 3 ? argv[2] : nullptr);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
