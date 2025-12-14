cmake_minimum_required(VERSION 3.16)
project(luaguard VERSION 1.0.0 LANGUAGES C CXX)

# C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build as shared library
set(BUILD_SHARED_LIBS ON)

# Output name without lib prefix on Linux
set(CMAKE_SHARED_LIBRARY_PREFIX "")

# Platform detection
if(UNIX AND NOT APPLE)
    set(LINUX TRUE)
endif()

# Architecture detection (GMod uses 64-bit on x86-64 branch)
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(ARCH_64BIT TRUE)
    set(ARCH_SUFFIX "64")
else()
    set(ARCH_64BIT FALSE)
    set(ARCH_SUFFIX "")
endif()

# Source files
set(SOURCES
    src/main.cpp
)

# Create the shared library
add_library(${PROJECT_NAME} SHARED ${SOURCES})

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include/GarrysMod/Lua
)

# Platform-specific settings
if(LINUX)
    # Linux-specific flags
    target_compile_options(${PROJECT_NAME} PRIVATE
        -fPIC
        -fvisibility=hidden
        -Wall
        -Wextra
    )
    
    target_link_options(${PROJECT_NAME} PRIVATE
        -Wl,--no-undefined
    )
    
    # Link against dl for dlopen/dlsym
    target_link_libraries(${PROJECT_NAME} PRIVATE dl)
    
    # Output name: gmsv_luaguard_linux64.dll (yes, .dll even on Linux for GMod)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OUTPUT_NAME "gmsv_luaguard_linux${ARCH_SUFFIX}"
        SUFFIX ".dll"
    )
elseif(WIN32)
    # Windows-specific settings
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OUTPUT_NAME "gmsv_luaguard_win${ARCH_SUFFIX}"
        SUFFIX ".dll"
    )
endif()

# Strip symbols in release builds
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    if(LINUX)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND strip --strip-all $<TARGET_FILE:${PROJECT_NAME}>
            COMMENT "Stripping debug symbols..."
        )
    endif()
endif()
