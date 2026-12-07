cmake_minimum_required(VERSION 3.25)

project(
  FootbSim
  VERSION 0.1.0
  DESCRIPTION "Team-level football match and championship simulator"
  LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Global settings
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(PROJECT_SOURCE_DIR STREQUAL PROJECT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not allowed. Use a preset: cmake --preset <name>")
endif()

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(FOOTBSIM_BUILD_TESTS "Build unit tests" ${PROJECT_IS_TOP_LEVEL})
option(FOOTBSIM_BUILD_APP "Build the executables in apps/" ${PROJECT_IS_TOP_LEVEL})
option(FOOTBSIM_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)
option(FOOTBSIM_ENABLE_CLANG_TIDY "Run clang-tidy while compiling project targets" OFF)
option(FOOTBSIM_ENABLE_SANITIZERS "Enable AddressSanitizer + UndefinedBehaviorSanitizer" OFF)

include(ProjectOptions)
include(Dependencies)

# ---------------------------------------------------------------------------
# Targets
# ---------------------------------------------------------------------------
add_subdirectory(lib/footbsim)

if(FOOTBSIM_BUILD_APP)
  add_subdirectory(apps)
endif()

if(FOOTBSIM_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
