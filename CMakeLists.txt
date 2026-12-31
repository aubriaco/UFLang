cmake_minimum_required(VERSION 3.16)
project(UFL LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>")

add_executable(ufi
    ufi/main.cpp
    ufi/CBuilder.cpp
    ufi/CTokenReader.cpp
    ufi/CTreeNode.cpp
    ufi/Functions.cpp
)
target_include_directories(ufi PRIVATE include)

if(WIN32)
    target_compile_definitions(ufi PRIVATE NOMINMAX)
    set(UFL_EXTENSIONS fileio net win32)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(ufi PRIVATE ${CMAKE_DL_LIBS})
    set(UFL_EXTENSIONS fileio)
endif()

foreach(extension IN LISTS UFL_EXTENSIONS)
    set(target "${extension}_uflib")
    add_library(${target} SHARED "${target}/main.cpp")
    target_include_directories(${target} PRIVATE include ufi)
    target_compile_definitions(${target} PRIVATE UFLLIB_EXPORTS)
    if(WIN32)
        target_sources(${target} PRIVATE "${target}/Exports.def")
        target_compile_definitions(${target} PRIVATE NOMINMAX)
    else()
        set_target_properties(${target} PROPERTIES CXX_VISIBILITY_PRESET hidden)
    endif()
    set_target_properties(${target} PROPERTIES
        PREFIX ""
        SUFFIX ".uflib"
        OUTPUT_NAME "${extension}"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/lib"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/lib"
    )
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/${target}/${extension}.ufdir"
            "$<TARGET_FILE_DIR:${target}>/${extension}.ufdir"
        VERBATIM
    )
endforeach()

if(WIN32)
    target_link_libraries(net_uflib PRIVATE ws2_32)
    target_link_libraries(win32_uflib PRIVATE user32)
endif()

include(CTest)
if(BUILD_TESTING AND TARGET fileio_uflib)
    add_subdirectory(tests)
endif()
