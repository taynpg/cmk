# 端到端测试：直接调用构建好的 cmk 可执行文件，覆盖全部主要子命令。
if (NOT DEFINED CMK_EXE OR NOT DEFINED CMAKE_EXE OR NOT DEFINED WORK_DIR)
    message(FATAL_ERROR "CMK_EXE / CMAKE_EXE / WORK_DIR must be set")
endif ()

function(cmk_run expect_code work_dir)
    execute_process(
        COMMAND ${CMK_EXE} ${ARGN}
        WORKING_DIRECTORY "${work_dir}"
        RESULT_VARIABLE rc
        OUTPUT_VARIABLE out
        ERROR_VARIABLE err
    )
    if (NOT rc EQUAL expect_code)
        message(FATAL_ERROR
            "cmk ${ARGN}: expected exit ${expect_code}, got ${rc}\nstdout:\n${out}\nstderr:\n${err}")
    endif ()
    set(CMK_LAST_OUTPUT "${out}" PARENT_SCOPE)
    set(CMK_LAST_ERROR "${err}" PARENT_SCOPE)
endfunction()

get_filename_component(NINJA_DIR "${NINJA_EXE}" DIRECTORY)
string(REPLACE "\\" "/" CMAKE_FWD "${CMAKE_EXE}")
string(REPLACE "\\" "/" NINJA_FWD "${NINJA_EXE}")
string(REPLACE "\\" "/" NINJA_DIR_FWD "${NINJA_DIR}")

file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")

# --version / --help
cmk_run(0 "${WORK_DIR}" --version)
if (NOT CMK_LAST_OUTPUT MATCHES "cmk v")
    message(FATAL_ERROR "--version output unexpected: ${CMK_LAST_OUTPUT}")
endif ()
cmk_run(0 "${WORK_DIR}" --help)

# detail 主题（含与子命令同名的 topic）
cmk_run(0 "${WORK_DIR}" detail all)
if (NOT CMK_LAST_OUTPUT MATCHES "# commands" OR NOT CMK_LAST_OUTPUT MATCHES "# config")
    message(FATAL_ERROR "detail all missing embedded docs")
endif ()
cmk_run(0 "${WORK_DIR}" detail commands)
if (NOT CMK_LAST_OUTPUT MATCHES "### new")
    message(FATAL_ERROR "detail commands missing content")
endif ()
cmk_run(1 "${WORK_DIR}" detail unknown_topic)

# new：模板生成 + 防覆盖 + UTF-8 工程名
cmk_run(0 "${WORK_DIR}" new demo)
if (NOT EXISTS "${WORK_DIR}/demo/CMakeLists.txt" OR NOT EXISTS "${WORK_DIR}/demo/.cmk/cmk_config")
    message(FATAL_ERROR "new demo did not create expected files")
endif ()
file(READ "${WORK_DIR}/demo/CMakeLists.txt" demo_cmake)
if (NOT demo_cmake MATCHES "project\\(demo\\)")
    message(FATAL_ERROR "new demo did not replace __PROJECT_NAME__: ${demo_cmake}")
endif ()
cmk_run(1 "${WORK_DIR}" new demo)
cmk_run(0 "${WORK_DIR}" new 中文Demo)
file(READ "${WORK_DIR}/中文Demo/CMakeLists.txt" utf8_cmake)
if (NOT utf8_cmake MATCHES "project\\(中文Demo\\)")
    message(FATAL_ERROR "UTF-8 project name failed: ${utf8_cmake}")
endif ()

set(DEMO "${WORK_DIR}/demo")

# config auto / check format / check gitignore
# new 模板已带 .cmk/cmk_config，因此无 -f 时拒绝覆盖，带 -f 后覆盖成功
cmk_run(1 "${DEMO}" config auto)
cmk_run(0 "${DEMO}" config auto -f)
cmk_run(0 "${DEMO}" check format)
cmk_run(1 "${DEMO}" check format)
cmk_run(0 "${DEMO}" check format -f)
cmk_run(0 "${DEMO}" check gitignore)
if (NOT EXISTS "${DEMO}/.clang-format" OR NOT EXISTS "${DEMO}/.gitignore")
    message(FATAL_ERROR "check format/gitignore did not create files")
endif ()

# 写入适配当前工具链的测试配置（不依赖 Visual Studio）
file(WRITE "${DEMO}/.cmk/cmk_config" "{
    \"version\": 1,
    \"cmake.bin\": \"${CMAKE_FWD}\",
    \"cmake.compiler.vs\": { \"cmake.compiler.vs.enabled\": false },
    \"cmake.compiler.env\": \"${NINJA_DIR_FWD}\",
    \"cmake.compiler.envKeyValue\": {},
    \"cmake.compiler.c\": \"\",
    \"cmake.compiler.cxx\": \"\",
    \"configuration\": {
        \"Debug\": {
            \"build.directory\": \"build\",
            \"cmake.prefix.append\": \"\",
            \"cmake.options\": [\"-Wno-dev\", \"-DCMAKE_BUILD_TYPE=Debug\", \"-DCMAKE_MAKE_PROGRAM=${NINJA_FWD}\"]
        }
    }
}
")

# config / build / 无参数重放
cmk_run(0 "${DEMO}" config -t Debug)
if (NOT EXISTS "${DEMO}/build/CMakeCache.txt" OR NOT EXISTS "${DEMO}/.cmk/cmk_temp")
    message(FATAL_ERROR "config did not produce CMakeCache.txt or cmk_temp")
endif ()
cmk_run(0 "${DEMO}" build -t Debug)
if (NOT EXISTS "${DEMO}/build/demo.exe" AND NOT EXISTS "${DEMO}/build/demo")
    message(FATAL_ERROR "build did not produce demo executable")
endif ()
cmk_run(0 "${DEMO}")
cmk_run(1 "${DEMO}" config -t NoSuchType)

# clean
cmk_run(0 "${DEMO}" clean build -t Debug)
if (EXISTS "${DEMO}/build")
    message(FATAL_ERROR "clean build did not remove build directory")
endif ()
cmk_run(1 "${DEMO}" clean build)
cmk_run(0 "${DEMO}" clean temp)
if (EXISTS "${DEMO}/.cmk/cmk_temp")
    message(FATAL_ERROR "clean temp did not remove cmk_temp")
endif ()
cmk_run(0 "${DEMO}" clean cache)
cmk_run(0 "${DEMO}" clean all)

message(STATUS "test_cli_e2e OK")
