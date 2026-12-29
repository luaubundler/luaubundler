
cmake_minimum_required(VERSION 3.20)

project(LuauBundler LANGUAGES CXX)

cmake_policy(SET CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY
    "MultiThreadedDLL"
)

include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git 
    GIT_TAG v3.12.0 
)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG docking
)

FetchContent_MakeAvailable(nlohmann_json)

FetchContent_GetProperties(imgui)
if(NOT imgui_POPULATED)
    FetchContent_Populate(imgui)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


set(LUAU_BUILD_CLI OFF CACHE BOOL "" FORCE)
set(LUAU_BUILD_TESTS OFF CACHE BOOL "" FORCE)


add_subdirectory(sources/luau EXCLUDE_FROM_ALL)


add_executable(LuauBundler WIN32
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
    src/main.cpp
    src/resources/icon.rc
 "src/ast/analyser.cpp" "src/module/path.cpp" "src/module/module.cpp" "src/bundler/bundler.cpp" "src/runtime/runtime.cpp" "src/macros/macros.cpp" "src/macros/implementations/identifiers/debug.cpp" "src/macros/implementations/identifiers/module_name.cpp" "src/macros/implementations/identifiers/source.cpp" "src/macros/implementations/identifiers/version.cpp" "src/macros/implementations/identifiers/build_date.cpp" "src/macros/implementations/identifiers/module_count.cpp" "src/macros/implementations/functions/read_file.cpp" "src/macros/implementations/functions/load_json.cpp" "src/macros/implementations/functions/list_dir.cpp" "src/macros/implementations/functions/import_all.cpp" "src/macros/implementations/functions/metadata.cpp" "src/macros/implementations/directives/debug_guard.cpp" "src/macros/implementations/directives/debug_guard_end.cpp" "src/macros/implementations/identifiers/time.cpp" "src/ui/ui.cpp" "src/external/tempr/tempr.h" "src/external/tempr/wrapper.cpp")

target_compile_definitions(LuauBundler PRIVATE
    $<$<CONFIG:Debug>:_ITERATOR_DEBUG_LEVEL=0>
)
add_library(Tempr STATIC IMPORTED)
set_target_properties(Tempr PROPERTIES 
    IMPORTED_LOCATION_RELEASE
    "${CMAKE_SOURCE_DIR}/src/external/tempr/target/release/tempr.lib"

    IMPORTED_LOCATION_DEBUG
    "${CMAKE_SOURCE_DIR}/src/external/tempr/target/debug/tempr.lib"
)

target_include_directories(LuauBundler PRIVATE
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${CMAKE_SOURCE_DIR}/src/external/Tempr
)

target_link_libraries(LuauBundler
    PRIVATE
        Luau.Ast
        nlohmann_json::nlohmann_json
        Tempr

        ws2_32
        ntdll
        userenv
        synchronization
        d3d11
)