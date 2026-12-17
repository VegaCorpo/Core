cmake_minimum_required(VERSION 3.14)

project(orbital_core VERSION 0.1.2)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
set(CMAKE_CXX_STANDARD 26 CACHE STRING "C++ standard")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CPM_USE_LOCAL_PACKAGES ON)

include(cmake/CPM.cmake)
CPMUsePackageLock(package-lock.cmake)
CPMGetPackage(Common)
CPMGetPackage(Boost)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release")
endif()

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    if (MSVC)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Zi /Od")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /DEBUG")
    else()
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g3 -O0")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -g3 -O0")
    endif()
endif()

if (CMAKE_BUILD_TYPE STREQUAL "Asan")
    if (MSVC)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Zi /Od")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /DEBUG")
    else()
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g3 -O0 -fsanitize=address")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -g3 -O0 -fsanitize=address")
    endif()
endif()


add_executable(orbital-engine
    src/main.cpp
    src/core.cpp
    src/Catalog/CatalogEdit.cpp
    src/Catalog/CatalogSync.cpp
    src/PhysicsSync/PhysicsSync.cpp
    src/RenderSync/RenderSync.cpp
    src/UISync/UISync.cpp
    src/ModuleManager/ModuleManager.cpp
    src/Timing/TickPacer.cpp
    src/Timing/SimulationClock.cpp
    src/Timing/SimulationControl.cpp
    src/Interpolation/SnapshotInterpolator.cpp
)

target_link_libraries(orbital-engine PRIVATE Common Boost::dll)

target_include_directories(orbital-engine PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/
    ${Common_SOURCE_DIR}/include
)

if(WIN32)
    target_compile_definitions(orbital-engine PRIVATE NOGDI NOUSER WIN32_LEAN_AND_MEAN)

    set(PROJECT_DIR ${CMAKE_SOURCE_DIR})
    set(BUILD_DIR ${CMAKE_BINARY_DIR})
    set(CORE_DIR "${BUILD_DIR}/core/${CMAKE_BUILD_TYPE}")

    set(TARGET_DIR "${PROJECT_DIR}")

    add_custom_command(TARGET orbital-engine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CORE_DIR}/orbital-engine.exe
        ${TARGET_DIR}/orbital-engine.exe
    )
endif()
