cmake_minimum_required(VERSION 3.21)

project(historical-reverbs-tests LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_compile_options(-Wall)

set(LIBSIGNALETIC_DIR ../../../../../../libsignaletic)
set(UNITY_DIR ${LIBSIGNALETIC_DIR}/tests/vendor/unity/src)

add_subdirectory(${LIBSIGNALETIC_DIR} libsignaletic)

enable_testing()

add_executable(run_reverb_tests test-historical-reverbs.c ${UNITY_DIR}/unity.c)
target_include_directories(run_reverb_tests PRIVATE ../include ${UNITY_DIR})
target_link_libraries(run_reverb_tests PRIVATE signaletic)
add_test(NAME historical_reverbs COMMAND run_reverb_tests)
