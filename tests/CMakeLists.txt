add_executable(fileio_fixture fileio_fixture.cpp)

add_test(NAME fileio
    COMMAND "${CMAKE_COMMAND}"
        "-DUFI=$<TARGET_FILE:ufi>"
        "-DFIXTURE=$<TARGET_FILE:fileio_fixture>"
        "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/fileio-test"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/fileio.cmake"
)
