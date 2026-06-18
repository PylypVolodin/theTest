cmake_minimum_required(VERSION 3.10)
project(drone_flight_control)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find the unified MAVSDK package system-wide
find_package(MAVSDK REQUIRED)

# Ensure it points to main.cpp as shown in your error report
add_executable(drone_flight main.cpp)

# Link only against the unified monolithic library target
target_link_libraries(drone_flight PRIVATE
    MAVSDK::mavsdk
)
