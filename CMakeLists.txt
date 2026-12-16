cmake_minimum_required(VERSION 3.20)

project(CodexNaturalis LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(MSVC)
    cmake_policy(SET CMP0091 NEW)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    add_compile_options(/W4 /utf-8 /permissive-)
else()
    add_compile_options(-Wall -Wextra)
endif()

if(WIN32)
    enable_language(RC)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
foreach(configuration Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${configuration}" upper)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${upper} "${CMAKE_BINARY_DIR}/bin")
endforeach()

add_executable(codex
    codex/skeleton/src/control.cpp
    codex/skeleton/src/lan.cpp
    codex/skeleton/src/library.cpp
    codex/skeleton/src/main.cpp
    codex/skeleton/src/model.cpp
    codex/skeleton/src/recommend.cpp
    codex/skeleton/src/record.cpp
    codex/skeleton/src/types.cpp
    codex/skeleton/src/view.cpp
)
target_include_directories(codex PRIVATE codex/skeleton/include)
if(WIN32)
    target_link_libraries(codex PRIVATE ws2_32)
endif()

if(WIN32)
    add_executable(codex-desktop WIN32
        codex/desktop/desktop.cpp
        codex/desktop/match_process.cpp
        codex/desktop/table_art.cpp
        codex/desktop/artwork.rc
    )
    target_include_directories(codex-desktop PRIVATE
        codex/skeleton/include
        codex/desktop
        codex
    )
    target_compile_definitions(codex-desktop PRIVATE UNICODE _UNICODE)
    target_link_libraries(codex-desktop PRIVATE user32 gdi32 gdiplus shlwapi)
    if(MINGW)
        target_link_options(codex-desktop PRIVATE -municode)
    endif()
endif()
