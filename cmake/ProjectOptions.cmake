# footbsim_configure_target(<target>)
#
# Applies the project-wide compile policy (defines, warnings, sanitizers, clang-tidy)
# to a target. Call it on EVERY first-party target, never on third-party ones.
include_guard(GLOBAL)

# --- Build defines -----------------------------------------------------------
# Every target gets exactly one define from each group. Code tests these with
# #ifdef, never NDEBUG / __GNUC__ / _MSC_VER / _WIN32 / __linux__.
#   build:    FBS_DEBUG | FBS_RELEASE (Release, RelWithDebInfo, MinSizeRel)
#   compiler: FBS_COMPILER_GCC   | FBS_COMPILER_CLANG   | FBS_COMPILER_MSVC
#   platform: FBS_PLATFORM_LINUX | FBS_PLATFORM_WINDOWS
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  set(_FOOTBSIM_COMPILER_DEFINE FBS_COMPILER_GCC)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  set(_FOOTBSIM_COMPILER_DEFINE FBS_COMPILER_CLANG)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  set(_FOOTBSIM_COMPILER_DEFINE FBS_COMPILER_MSVC)
else()
  message(FATAL_ERROR "Unsupported compiler '${CMAKE_CXX_COMPILER_ID}': use GCC, Clang or MSVC")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(_FOOTBSIM_PLATFORM_DEFINE FBS_PLATFORM_LINUX)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  set(_FOOTBSIM_PLATFORM_DEFINE FBS_PLATFORM_WINDOWS)
else()
  message(FATAL_ERROR "Unsupported platform '${CMAKE_SYSTEM_NAME}': use Linux or Windows")
endif()

set(_FOOTBSIM_GCC_CLANG_WARNINGS
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wconversion
    -Wsign-conversion
    -Wnon-virtual-dtor
    -Wold-style-cast
    -Wcast-align
    -Woverloaded-virtual
    -Wnull-dereference
    -Wdouble-promotion
    -Wformat=2
    -Wimplicit-fallthrough)

set(_FOOTBSIM_GCC_ONLY_WARNINGS
    -Wmisleading-indentation
    -Wduplicated-cond
    -Wduplicated-branches
    -Wlogical-op
    -Wuseless-cast)

set(_FOOTBSIM_MSVC_WARNINGS
    /W4
    /w14242 # conversion, possible loss of data
    /w14254 # larger bit field assigned to smaller
    /w14263 # member function does not override base virtual
    /w14265 # class has virtual functions but non-virtual destructor
    /w14287 # unsigned/negative constant mismatch
    /w14296 # expression is always true/false
    /w14311 # pointer truncation
    /w14545 /w14546 /w14547 /w14549 /w14555 # suspicious comma/operator usage
    /w14619 # unknown warning number in #pragma
    /w14640 # thread-unsafe static member initialization
    /w14826 # sign-extended conversion
    /w14905 /w14906 # string literal casts
    /w14928 # illegal copy-initialization
)

find_program(FOOTBSIM_CLANG_TIDY_EXE NAMES clang-tidy)

function(footbsim_configure_target target)
  target_compile_features(${target} PUBLIC cxx_std_23)

  # --- Defines -------------------------------------------------------------
  target_compile_definitions(
    ${target} PRIVATE $<IF:$<CONFIG:Debug>,FBS_DEBUG,FBS_RELEASE>
                      ${_FOOTBSIM_COMPILER_DEFINE} ${_FOOTBSIM_PLATFORM_DEFINE})

  # --- Warnings ------------------------------------------------------------
  if(MSVC)
    target_compile_options(${target} PRIVATE ${_FOOTBSIM_MSVC_WARNINGS} /permissive- /utf-8
                                             /Zc:__cplusplus /Zc:preprocessor)
    if(FOOTBSIM_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE ${_FOOTBSIM_GCC_CLANG_WARNINGS})
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
      target_compile_options(${target} PRIVATE ${_FOOTBSIM_GCC_ONLY_WARNINGS})
    endif()
    if(FOOTBSIM_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()

  # --- Sanitizers ----------------------------------------------------------
  if(FOOTBSIM_ENABLE_SANITIZERS)
    if(MSVC)
      target_compile_options(${target} PRIVATE /fsanitize=address)
    else()
      target_compile_options(${target} PRIVATE -fsanitize=address,undefined
                                               -fno-omit-frame-pointer)
      target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()
  endif()

  # --- clang-tidy ----------------------------------------------------------
  if(FOOTBSIM_ENABLE_CLANG_TIDY)
    if(NOT FOOTBSIM_CLANG_TIDY_EXE)
      message(FATAL_ERROR "FOOTBSIM_ENABLE_CLANG_TIDY is ON but clang-tidy was not found")
    endif()
    set_target_properties(${target} PROPERTIES CXX_CLANG_TIDY "${FOOTBSIM_CLANG_TIDY_EXE}")
  endif()
endfunction()
