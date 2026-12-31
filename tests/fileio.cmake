file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
execute_process(COMMAND "${FIXTURE}"
    WORKING_DIRECTORY "${WORK}"
    RESULT_VARIABLE fixture_status
)
if(NOT fixture_status STREQUAL "0")
    message(FATAL_ERROR "Could not create binary test fixture.")
endif()

execute_process(COMMAND "${UFI}" "${SOURCE}/fileio.ufl"
    WORKING_DIRECTORY "${WORK}"
    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE errors
)
string(REPLACE "\r\n" "\n" output "${output}")
set(expected "0\ndistinct\nHello\n17\n Linux!\ntail\nEOF\nHello\nalpha\nbeta\n-12345\n12.500000\n")
if(NOT status STREQUAL "0" OR NOT output STREQUAL expected)
    message(FATAL_ERROR "File I/O regression: status=${status}\nOutput:\n${output}\nErrors:\n${errors}")
endif()
file(READ "${WORK}/sample.txt" written)
if(NOT written STREQUAL "Hello Linux!\ntail")
    message(FATAL_ERROR "Unexpected written file content.")
endif()
file(SHA256 "${WORK}/fixture.bin" original)
file(SHA256 "${WORK}/copy.bin" copy)
if(NOT original STREQUAL copy)
    message(FATAL_ERROR "Embedded NUL/binary data did not round-trip.")
endif()

function(expect_error name script diagnostic)
    file(WRITE "${WORK}/${name}.ufl" "${script}")
    execute_process(COMMAND "${UFI}" "${WORK}/${name}.ufl"
        WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE status
        OUTPUT_VARIABLE output ERROR_VARIABLE errors
    )
    if(NOT status STREQUAL "1" OR NOT "${output}${errors}" MATCHES "${diagnostic}")
        message(FATAL_ERROR "${name}: expected clean failure, got ${status}:\n${output}\n${errors}")
    endif()
endfunction()
expect_error(invalid_handle "@lib:fileio;file_close 123;" "invalid or closed file handle")
expect_error(closed_handle "@lib:fileio;def fp (file_open \"sample.txt\" \"rb\");file_close fp;file_close fp;" "invalid or closed file handle")
expect_error(wrong_type "@lib:fileio;file_open 123 \"rb\";" "missing or invalid argument")
expect_error(missing_argument "@lib:fileio;file_readStr;" "missing or invalid argument")
expect_error(negative_length "@lib:fileio;def fp (file_open \"sample.txt\" \"rb\");file_readStr fp -1;" "size cannot be negative")
expect_error(incomplete_read "@lib:fileio;def fp (file_open \"sample.txt\" \"rb\");file_readStr fp 100;file_readInt fp;" "incomplete numeric read")
expect_error(void_expression "@lib:fileio;def fp (file_open \"sample.txt\" \"rb\");def v (file_close fp);" "Function did not return a value")
expect_error(missing_library "@lib:no_such_extension;" "Failed to find library")
expect_error(wrong_mode "@lib:fileio;def fp (file_open \"sample.txt\" \"rb\");file_writeStr fp \"test\";" "file write failed")
