# Third-party dependencies, fetched with FetchContent.
# Rules:
#   * Pin every dependency to an exact release (tag archive URL + SHA256).
#   * Mark them SYSTEM so their headers never trigger our warnings/clang-tidy.
#   * Never call footbsim_configure_target() on third-party targets.
#   * Guard each dependency with the existing option of the target that uses it
#     (FOOTBSIM_BUILD_TESTS, FOOTBSIM_BUILD_APP); library dependencies are unguarded.
include_guard(GLOBAL)
include(FetchContent)

# --- yaml-cpp (footbsim_lib: team YAML files) ----------------------------------
set(YAML_CPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(YAML_CPP_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(YAML_CPP_BUILD_CONTRIB OFF CACHE BOOL "" FORCE)
set(YAML_CPP_INSTALL OFF CACHE BOOL "" FORCE)
set(YAML_CPP_FORMAT_SOURCE OFF CACHE BOOL "" FORCE)
set(YAML_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
  yaml-cpp
  URL https://github.com/jbeder/yaml-cpp/archive/refs/tags/yaml-cpp-0.9.0.tar.gz
  URL_HASH SHA256=25cb043240f828a8c51beb830569634bc7ac603978e0f69d6b63558dadefd49a
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  SYSTEM)
FetchContent_MakeAvailable(yaml-cpp)

# --- GoogleTest (tests only) -------------------------------------------------
if(FOOTBSIM_BUILD_TESTS)
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE) # match MSVC runtime of our targets
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  set(BUILD_GMOCK ON CACHE BOOL "" FORCE)

  FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
    URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SYSTEM)
  FetchContent_MakeAvailable(googletest)

  include(GoogleTest)
endif()

# --- saucer (apps/playground: webview UI) -------------------------------------
# saucer fetches its own dependencies (glaze, coco, rebind, ...) through CPM, pinned by its
# own release to fixed versions. On Linux it needs the system packages gtk4, libadwaita-1,
# json-glib-1.0 and webkitgtk-6.0 (pkg-config).
if(FOOTBSIM_BUILD_APP)
  set(saucer_examples OFF CACHE BOOL "" FORCE)
  set(saucer_tests OFF CACHE BOOL "" FORCE)
  set(saucer_static ON CACHE BOOL "" FORCE)

  FetchContent_Declare(
    saucer
    URL https://github.com/saucer/saucer/archive/refs/tags/v8.0.0.tar.gz
    URL_HASH SHA256=a377cecae5f6cc6a3e05aeadc683a17e1ffe1eaabd2f75a3a391ef5acda2db1e
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SYSTEM)
  FetchContent_MakeAvailable(saucer)
endif()
