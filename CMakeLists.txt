cmake_minimum_required(VERSION 3.21)
project(physics_processing LANGUAGES CXX)

option(BUILD_CHRONO_SIM "Build the headless Project Chrono simulation" ON)
option(PROFILE_FRAME_POINTERS "Retain frame pointers in project code" OFF)

add_library(stability STATIC src/estimator.cpp)
target_include_directories(stability PUBLIC include)
target_compile_features(stability PUBLIC cxx_std_17)

add_executable(generate_three_bumps apps/generate_three_bumps.cpp)
target_compile_features(generate_three_bumps PRIVATE cxx_std_17)

if(BUILD_CHRONO_SIM)
    find_package(Chrono CONFIG REQUIRED COMPONENTS Vehicle)
    add_executable(simulate_three_bumps apps/simulate_three_bumps.cpp)
    target_link_libraries(simulate_three_bumps PRIVATE stability ${CHRONO_TARGETS})

    set(CHRONO_DATA_PATH "${CHRONO_DATA_DIR}" CACHE PATH "Project Chrono data directory")
    set(CHRONO_VEHICLE_DATA_PATH "${CHRONO_VEHICLE_DATA_DIR}" CACHE PATH "Chrono Vehicle data directory")
    target_compile_definitions(simulate_three_bumps PRIVATE
        SIM_CHRONO_DATA_DIR="${CHRONO_DATA_PATH}"
        SIM_VEHICLE_DATA_DIR="${CHRONO_VEHICLE_DATA_PATH}"
    )
endif()

if(PROFILE_FRAME_POINTERS AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(stability PRIVATE -fno-omit-frame-pointer)
    if(TARGET simulate_three_bumps)
        target_compile_options(simulate_three_bumps PRIVATE -fno-omit-frame-pointer)
    endif()
endif()
