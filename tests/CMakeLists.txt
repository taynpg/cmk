set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

function(cmk_add_unit_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE cmk_core)
    if (NOT MSVC)
        target_compile_options(${name} PRIVATE -UNDEBUG)
    endif ()
    add_test(NAME ${name} COMMAND ${name})
endfunction()

cmk_add_unit_test(test_config test_config.cpp)
cmk_add_unit_test(test_util test_util.cpp)

add_test(NAME test_cli_e2e
    COMMAND "${CMAKE_COMMAND}"
        "-DCMK_EXE=$<TARGET_FILE:cmk>"
        "-DCMAKE_EXE=${CMAKE_COMMAND}"
        "-DNINJA_EXE=${CMAKE_MAKE_PROGRAM}"
        "-DWORK_DIR=${CMAKE_BINARY_DIR}/e2e_work"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/run_e2e.cmake"
)
