cmake_minimum_required(VERSION 3.16)
project(cmk VERSION 1.3.0 LANGUAGES CXX)

if (POLICY CMP0167)
    cmake_policy(SET CMP0167 NEW)
endif ()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
    add_compile_options(/utf-8 /W4)
    add_definitions(-D_WIN32_WINNT=0x0601)
elseif (CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-Wall -Wextra)
endif ()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/$<CONFIG>")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/$<CONFIG>")

# ---------------------------------------------------------------------------
# 依赖
#   stdx          : git submodule，提供 console / encoding / process / string / iner
#   CLI11         : 头文件库（<CLI/CLI.hpp> 或单头文件 <CLI11.hpp>）
#   nlohmann/json : 头文件库
#   spdlog + fmt  : 日志
# MSYS2 clang64 中以上三方库均有安装（CLI11/nlohmann/spdlog/fmt）。
# UTF-8 路径与文件读写由 stdx + 标准库实现，无 Boost 依赖。
# ---------------------------------------------------------------------------
option(STDX_BUILD_TESTS "Build stdx tests" OFF)
add_subdirectory(stdx)

find_path(CMK_CLI11_INCLUDE_DIR NAMES CLI/CLI.hpp CLI11.hpp)
find_path(CMK_NLOHMANN_JSON_INCLUDE_DIR NAMES nlohmann/json.hpp)
find_package(fmt CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(Threads REQUIRED)

if (NOT CMK_CLI11_INCLUDE_DIR OR NOT CMK_NLOHMANN_JSON_INCLUDE_DIR)
    message(FATAL_ERROR "CLI11 or nlohmann/json headers not found; install them from MSYS2 clang64")
endif ()

# ---------------------------------------------------------------------------
# 静态链接运行时：Windows 下产出不依赖 MSYS2 DLL 的单文件可执行程序
# ---------------------------------------------------------------------------
option(CMK_STATIC_RUNTIME "Static-link C/C++ runtime on Windows (no MSYS2 DLL dependency)" ON)

function(cmk_enable_static_runtime target)
    if (NOT WIN32 OR NOT CMK_STATIC_RUNTIME OR MSVC)
        return()
    endif ()
    if (NOT MINGW AND NOT CMAKE_CXX_COMPILER MATCHES "mingw" AND
        NOT CMAKE_CXX_COMPILER_TARGET MATCHES "mingw32")
        return()
    endif ()
    target_link_options(${target} PRIVATE -static -static-libgcc -static-libstdc++)
    find_library(CMK_WINPTHREAD_STATIC NAMES libwinpthread.a winpthread)
    if (CMK_WINPTHREAD_STATIC)
        target_link_libraries(${target} PRIVATE "${CMK_WINPTHREAD_STATIC}")
    endif ()
endfunction()

# ---------------------------------------------------------------------------
# 版本信息（configure 阶段注入 git 分支与短 commit）
# ---------------------------------------------------------------------------
set(CMK_GIT_BRANCH "unknown")
set(CMK_GIT_COMMIT "unknown")
find_package(Git QUIET)
if (GIT_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" rev-parse --abbrev-ref HEAD
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        OUTPUT_VARIABLE _cmk_branch
        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET RESULT_VARIABLE _cmk_rc
    )
    if (_cmk_rc EQUAL 0 AND _cmk_branch)
        set(CMK_GIT_BRANCH "${_cmk_branch}")
    endif ()
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" rev-parse --short=8 HEAD
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        OUTPUT_VARIABLE _cmk_commit
        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET RESULT_VARIABLE _cmk_rc
    )
    if (_cmk_rc EQUAL 0 AND _cmk_commit)
        set(CMK_GIT_COMMIT "${_cmk_commit}")
    endif ()
endif ()
configure_file(
    "${CMAKE_SOURCE_DIR}/cmake/cmkVersion.gen.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/cmkVersion.gen.h"
    @ONLY NEWLINE_STYLE LF
)
message(STATUS "[cmk] v${PROJECT_VERSION} (${CMK_GIT_BRANCH}@${CMK_GIT_COMMIT})")

# ---------------------------------------------------------------------------
# 主程序
# ---------------------------------------------------------------------------
set(CMK_INCLUDE_DIRS
    "${CMAKE_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
    "${CMK_CLI11_INCLUDE_DIR}"
    "${CMK_NLOHMANN_JSON_INCLUDE_DIR}"
)

# 不依赖内嵌资源的核心库，便于单元测试独立链接。
add_library(cmk_core STATIC
    src/config/Config.hpp
    src/config/Config.cpp
    src/env/Environment.hpp
    src/env/Environment.cpp
    src/actions/CMakeAction.hpp
    src/actions/CMakeAction.cpp
    src/actions/CleanAction.hpp
    src/actions/CleanAction.cpp
    src/util/Result.hpp
    src/util/Filesystem.hpp
    src/util/Filesystem.cpp
    src/util/Strings.hpp
    src/util/Strings.cpp
    src/util/BuildState.hpp
    src/util/BuildState.cpp
)
target_include_directories(cmk_core PUBLIC ${CMK_INCLUDE_DIRS})
target_link_libraries(cmk_core PUBLIC
    stdx
    fmt::fmt
    spdlog::spdlog_header_only
    Threads::Threads
)

add_executable(cmk
    src/main.cpp
    src/Application.hpp
    src/Application.cpp
    src/cli/CommandLine.hpp
    src/cli/CommandLine.cpp
    src/actions/ScaffoldAction.hpp
    src/actions/ScaffoldAction.cpp
    src/embedded/Resources.hpp
    src/embedded/Resources.cpp
)
target_link_libraries(cmk PRIVATE cmk_core)
if (WIN32)
    target_compile_definitions(cmk PRIVATE
        SPDLOG_UTF8_TO_WCHAR_CONSOLE
        SPDLOG_WCHAR_TO_UTF8_SUPPORT
    )
endif ()
cmk_enable_static_runtime(cmk)

# ---------------------------------------------------------------------------
# 二进制内嵌资源（stdx::iner）
# ---------------------------------------------------------------------------
stdx_embed_resources(cmk
    OUTPUT_NAME cmk_embedded_config
    BASE_DIR "${CMAKE_SOURCE_DIR}/.cmk"
    RESOURCES cmk_config.template
)
stdx_embed_resources(cmk
    OUTPUT_NAME cmk_embedded_format
    RESOURCES .clang-format
)
stdx_embed_resources(cmk
    OUTPUT_NAME cmk_embedded_template
    BASE_DIR "${CMAKE_SOURCE_DIR}/template"
    PREFIX "template"
    RESOURCES
        demo/CMakeLists.txt
        demo/main.cpp
        demo/.zed/settings.json
        demo/.cmk/cmk_config
        demo/.gitignore
)
stdx_embed_resource_directory(cmk "${CMAKE_SOURCE_DIR}/doc"
    OUTPUT_NAME cmk_embedded_doc
)

# ---------------------------------------------------------------------------
# 测试
# ---------------------------------------------------------------------------
option(CMK_BUILD_TESTS "Build cmk tests" ON)
if (CMK_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif ()
