# Builds the Web Assembly modules and JavaScript bindings.

enable_language(CXX)

add_link_options(
    -sEXPORTED_RUNTIME_METHODS=ccall,HEAP8,HEAPF32
    -sSINGLE_FILE=1
    -sINITIAL_MEMORY=32MB
)

set(BINDINGS_DIR ${CMAKE_CURRENT_BINARY_DIR}/bindings)
set(BINDINGS ${BINDINGS_DIR}/libsignaletic-web-bindings)
set(BINDINGS_IDL
    ${CMAKE_CURRENT_SOURCE_DIR}/wasm/bindings/libsignaletic-web-bindings.idl
)
set(WORKLET_EXAMPLE_JS
    ${CMAKE_CURRENT_SOURCE_DIR}/../hosts/web/examples/oscillator/signaletic-oscillator-worklet.js
)

file(MAKE_DIRECTORY ${BINDINGS_DIR})

add_custom_command(
    OUTPUT ${BINDINGS}.cpp ${BINDINGS}.js
    COMMAND ${EMSCRIPTEN_ROOT_PATH}/tools/webidl_binder
        ${BINDINGS_IDL} ${BINDINGS}
    DEPENDS ${BINDINGS_IDL}
    COMMENT "Generating Web Assembly bindings"
    VERBATIM
)

add_library(web-bindings OBJECT
    wasm/bindings/src/libsignaletic-web-wrapper.cpp
    ${BINDINGS}.cpp
    ${BINDINGS}.js
)
# The wrapper includes the generated C++ file, which doesn't compile by itself.
set_source_files_properties(${BINDINGS}.cpp PROPERTIES HEADER_FILE_ONLY ON)
target_include_directories(web-bindings PRIVATE ${BINDINGS_DIR})
target_link_libraries(web-bindings PUBLIC signaletic)

function(add_web_module NAME)
    add_executable(${NAME})
    target_link_libraries(${NAME} PRIVATE web-bindings)
    target_link_options(${NAME} PRIVATE --no-entry)

    foreach(POST_JS ${BINDINGS}.js ${ARGN})
        target_link_options(${NAME} PRIVATE "SHELL:--post-js ${POST_JS}")
        set_property(TARGET ${NAME} APPEND PROPERTY LINK_DEPENDS ${POST_JS})
    endforeach()
endfunction()

add_web_module(libsignaletic)
add_web_module(libsignaletic-worklet)
add_web_module(wasm-oscillator-example ${WORKLET_EXAMPLE_JS})

foreach(WORKLET libsignaletic-worklet wasm-oscillator-example)
    target_link_options(${WORKLET} PRIVATE
        -sENVIRONMENT=shell
        -sWASM_ASYNC_COMPILATION=0
    )
endforeach()
