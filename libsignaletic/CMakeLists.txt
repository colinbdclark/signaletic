cmake_minimum_required(VERSION 3.21)

project(libsignaletic
    DESCRIPTION "A very portable music signal processing library."
    LANGUAGES C
)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(PROJECT_IS_TOP_LEVEL)
    get_property(IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    if(NOT CMAKE_BUILD_TYPE AND NOT IS_MULTI_CONFIG)
        set(CMAKE_BUILD_TYPE Debug CACHE STRING "The build type." FORCE)
    endif()

    if(MSVC)
        add_compile_options(/W2)
    else()
        add_compile_options(-Wall)
    endif()
endif()

add_library(signaletic STATIC
    vendor/tlsf/tlsf.c
    src/libsignaletic.c
    src/libsignaletic-design.c
    src/libsignaletic-json.c
    src/libsignaletic-vocabulary.c
)

target_include_directories(signaletic PUBLIC include vendor/tlsf)

if(NOT MSVC)
    target_link_libraries(signaletic PUBLIC m)
endif()

if(NOT PROJECT_IS_TOP_LEVEL)
    return()
endif()

if(EMSCRIPTEN)
    include(wasm/wasm.cmake)
endif()

# Examples
add_executable(libsignaletic-console-example examples/console/src/print-sine.c)
target_link_libraries(libsignaletic-console-example PRIVATE signaletic)

# Tests
enable_testing()

set(UNITY_DIR tests/vendor/unity/src)

add_library(unity STATIC ${UNITY_DIR}/unity.c)
target_include_directories(unity PUBLIC ${UNITY_DIR})

# Not named run_tests, which conflicts with a target that CMake adds for Visual
# Studio.
add_executable(run_library_tests
    tests/util/buffer-test-utils.c
    tests/util/oversampling-test-utils.c
    tests/test-libsignaletic.c
)
target_include_directories(run_library_tests PRIVATE tests/util/include)
set_target_properties(run_library_tests PROPERTIES OUTPUT_NAME run_tests)
target_link_libraries(run_library_tests PRIVATE signaletic unity)
add_test(NAME all_tests COMMAND run_library_tests)

add_executable(run_json_tests tests/test-libsignaletic-json.c)
target_link_libraries(run_json_tests PRIVATE signaletic unity)
add_test(NAME json_tests COMMAND run_json_tests)

# The oversampling table generator, vocabulary printer, unit tests, and the
# native on-device test runner.
#
# Excluded on Windows because:
# 1. the generator tests use C99 complex arithmetic not supported by MSVC
# 2. the generator tests compare tables exactly, which depends on the
# platform's math library.
# 3. the runner times blocks with clock(), which has 1 ms resolution on Windows.
if(NOT EMSCRIPTEN AND NOT WIN32)
    add_executable(generate-oversampling-tables
        tools/src/generate-oversampling-tables.c
    )
    target_link_libraries(generate-oversampling-tables PRIVATE signaletic)

    add_executable(print-vocabulary tools/src/print-vocabulary.c)
    target_link_libraries(print-vocabulary PRIVATE signaletic)

    # Compile Unity with double support.
    add_library(unity-double STATIC ${UNITY_DIR}/unity.c)
    target_include_directories(unity-double PUBLIC ${UNITY_DIR})
    target_compile_definitions(unity-double PUBLIC UNITY_INCLUDE_DOUBLE)

    add_executable(run_design_tests tests/test-libsignaletic-design.c)
    target_link_libraries(run_design_tests PRIVATE signaletic unity-double)
    add_test(NAME design_tests COMMAND run_design_tests)

    add_executable(run_on_device_oversampling_tests
        tests/util/oversampling-test-utils.c
        tests/on-device/test-oversampling-on-device.c
        tests/on-device/native/main.c
    )
    target_include_directories(run_on_device_oversampling_tests PRIVATE
        tests/util/include
        tests/on-device/include
    )
    target_link_libraries(run_on_device_oversampling_tests PRIVATE
        signaletic
        unity
    )
    add_test(NAME on_device_oversampling_tests
        COMMAND run_on_device_oversampling_tests
    )
endif()
