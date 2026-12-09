find_package(GTest CONFIG REQUIRED)

add_executable(RoomScanTests 
    test_serialProtocol.cpp 
    test_dataset.cpp)

target_compile_definitions(RoomScanTests PRIVATE
    RS_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}")

target_compile_features(RoomScanTests PRIVATE cxx_std_17)

target_link_libraries(RoomScanTests PRIVATE 
    rs_io
    GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(RoomScanTests)