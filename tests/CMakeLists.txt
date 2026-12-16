find_package(GTest)
if(NOT GTest_FOUND)
    message(STATUS "GoogleTest not found, skipping tests")
    return()
endif()

add_executable(unit_tests
    meminfo_test.cpp
    policy_test.cpp
    psi_test.cpp
    size_test.cpp
    hog_test.cpp
    stats_test.cpp
    vmstat_test.cpp
)
target_link_libraries(unit_tests PRIVATE unfreeze_bench unfreeze_control GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(unit_tests)
