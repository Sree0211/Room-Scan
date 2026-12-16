cmake_minimum_required(VERSION 3.31)
project(RoomScan VERSION 0.1.0 LANGUAGES CXX)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

include(CTest)
include(cmake/Dependencies.cmake)

# Function that sets common compiler configs
function(rs_configure_target target)
    target_compile_features(${target} PRIVATE cxx_std_17)
    set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(${target} PRIVATE 
            /W4
            /permissive-
        )
    else()
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic    
        )
    endif()
endfunction()

# Calibration lib
add_library(rs_calib
    libs/calib/CalibHandler.cpp
)

target_include_directories(rs_calib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/calib
)

# Camera model lib
add_library(rs_camera
    libs/camera/CameraModel.cpp
)

target_include_directories(rs_camera PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/camera
)

# Dataset I/O library
add_library(rs_io
    libs/io/DatasetV1.cpp
    libs/io/SerialProtocol.cpp
    libs/io/SerialPort.cpp
    libs/io/ClockSync.cpp
)

target_include_directories(rs_io PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/core
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/io
)

# Core library
add_library(rs_core 
    libs/core/Pose3d.h 
    libs/geometry/Geometry.cpp
)

# Executables
add_executable(rs_calibrate apps/rs_calibrate/main.cpp)
add_executable(rs_record apps/rs_record/main.cpp)
add_executable(rs_scan apps/rs_scan/main.cpp)

foreach(target IN ITEMS
    rs_calib
    rs_camera
    rs_io
    rs_calibrate
    rs_record
    rs_scan 
    rs_core
)
    rs_configure_target(${target})
    target_link_libraries(${target} PUBLIC ${OpenCV_LIBS})
endforeach()

target_link_libraries(rs_calibrate PRIVATE
    rs_calib
)

target_link_libraries(rs_scan PRIVATE
    rs_camera
)

target_link_libraries(rs_core PUBLIC 
    Eigen3::Eigen)

target_link_libraries(rs_record PRIVATE
    rs_io 
    rs_core
    Threads::Threads 
)

# Tests
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()