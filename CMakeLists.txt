# This file configures the build for FPWeaponAdjust SKSE plugin

cmake_minimum_required(VERSION 3.21)

# Set project name and version
project(FPWeaponAdjust VERSION 1.1.0 LANGUAGES CXX)

# Source files
set(SOURCES
    src/main.cpp
    src/Hooks.cpp
    src/Settings.cpp
    src/WeaponAdjust.cpp
    src/Menu.cpp
)

set(HEADERS
    src/PCH.h
    src/Hooks.h
    src/Settings.h
    src/WeaponAdjust.h
    src/Menu.h
    src/SKSEMenuFramework.h
)

# Output to Compile folder
set(OUTPUT_FOLDER "${CMAKE_SOURCE_DIR}/Compile")

# Find dependencies
find_package(CommonLibSSE CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

# Create shared library (DLL) - don't use add_commonlibsse_plugin since main.cpp has its own boilerplate
add_library(${PROJECT_NAME} SHARED ${SOURCES} ${HEADERS})
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)

# Link CommonLibSSE and other libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    CommonLibSSE::CommonLibSSE
    nlohmann_json::nlohmann_json
    spdlog::spdlog
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# MSVC-specific compiler flags
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
        /permissive-
        /Zc:preprocessor
        /W4
        /WX-
        /wd4100  # unreferenced formal parameter
        /wd4189  # local variable is initialized but not referenced
    )
    # Silence codecvt deprecation warning
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
    )
endif()

# Copy DLL to output folder after build
if(DEFINED OUTPUT_FOLDER)
    set(DLL_FOLDER "${OUTPUT_FOLDER}/SKSE/Plugins")

    message(STATUS "SKSE plugin output folder: ${DLL_FOLDER}")

    add_custom_command(
        TARGET "${PROJECT_NAME}"
        POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${DLL_FOLDER}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:${PROJECT_NAME}>" "${DLL_FOLDER}/$<TARGET_FILE_NAME:${PROJECT_NAME}>"
        VERBATIM
    )

    # Copy PDB file for Debug builds
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_custom_command(
            TARGET "${PROJECT_NAME}"
            POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_PDB_FILE:${PROJECT_NAME}>" "${DLL_FOLDER}/$<TARGET_PDB_FILE_NAME:${PROJECT_NAME}>"
            VERBATIM
        )
    endif()
endif()
