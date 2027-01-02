cmake_minimum_required(VERSION 3.21)

project(signaletic-host-tests LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_compile_options(-Wall)

add_subdirectory(../../../libsignaletic libsignaletic)

set(UNITY_DIR ../../../libsignaletic/tests/vendor/unity/src)
set(BLUEMCHEN_DIR ../examples/bluemchen)

add_library(signaletic-host STATIC
    ../src/signaletic-host.c
    ../src/signaletic-host-vocabulary.c
)
target_include_directories(signaletic-host PUBLIC ../include)
target_link_libraries(signaletic-host PUBLIC signaletic)

add_library(unity STATIC ${UNITY_DIR}/unity.c)
target_include_directories(unity PUBLIC ${UNITY_DIR})

enable_testing()

add_executable(run_host_tests test-signaletic-host.c)
target_link_libraries(run_host_tests PRIVATE signaletic-host unity)
add_test(NAME signaletic_host COMMAND run_host_tests)

add_executable(run_example_signals_tests
    test-example-signals.c
    ${BLUEMCHEN_DIR}/filter/src/bob-filter.c
    ${BLUEMCHEN_DIR}/looper/src/looper.c
)
target_link_libraries(run_example_signals_tests PRIVATE signaletic-host unity)
add_test(NAME example_signals COMMAND run_example_signals_tests)
