---
name: add-dependency
description: Add a third-party C++ library to the build through CMake FetchContent, pinned by release and SHA256, isolated from the project's warnings and clang-tidy. Use when the user asks to add, use, or integrate an external library (fmt, spdlog, nlohmann_json, CLI11, Eigen, etc.).
argument-hint: "<library> [version]"
---

# Add dependency

1. **Check the standard library first.** C++23 already has `std::format`/`std::print`,
   `std::expected`, `std::span`, ranges and more. Push back if the library duplicates them.
2. **Pick the version:** the latest stable release tag (or the one the user named). Confirm it
   supports GCC, Clang and MSVC. Read its `LICENSE` file, since the GitHub API often reports
   `NOASSERTION`, and tell the user if it's copyleft.
3. **Pin it** in `cmake/Dependencies.cmake`, inside the `if()` of the **existing** option of
   the target that uses it (`FOOTBSIM_BUILD_TESTS` for tests, `FOOTBSIM_BUILD_APP` for the apps
   in `apps/`). A dependency of the library (`lib/footbsim/`) goes outside any `if()`. Never
   add a new option for it.
   ```cmake
   FetchContent_Declare(
     <name>
     URL https://github.com/<org>/<repo>/archive/refs/tags/<tag>.tar.gz
     URL_HASH SHA256=<hash>
     DOWNLOAD_EXTRACT_TIMESTAMP TRUE
     SYSTEM)
   FetchContent_MakeAvailable(<name>)
   ```
   - Get the hash by downloading the exact archive:
     `curl -sL <url> | sha256sum`. Never invent a hash.
   - Prefer the release archive over `GIT_REPOSITORY`, since it's faster and reproducible.
   - Set the library's own options (tests/examples/install OFF) with
     `set(<OPT> OFF CACHE BOOL "" FORCE)` **before** `FetchContent_MakeAvailable`.
   - Check the library's `CMakeLists.txt` for the exact option names; they differ per library.
4. **Link** with the library's namespaced target (`fmt::fmt`, `nlohmann_json::nlohmann_json`)
   via `target_link_libraries`: `PRIVATE` unless its types appear in our public headers.
   Never call `footbsim_configure_target()` on the dependency.
5. **Verify** with the `verify` skill. Make sure the library's headers produce no warnings or
   tidy findings (that's what `SYSTEM` is for).
6. **Document** it: add the library, version and licence to the "Dependencies" section of `README.md`.
