# Standards

## Project toolchain
Language: C++23
Compiler: GCC/Clang (Linux) and MSVC (Windows)
Minimum versions: GCC 14, Clang 18, MSVC 19.37 (Visual Studio 2022 17.7), CMake 3.25 (needed for `<print>`, `std::expected` and `SYSTEM` dependencies)
Build: CMake with following presets (configure, build and test presets share the same name)
  - gcc-debug: Debug build with GCC compiler (Linux only)
  - gcc-release: Optimized build with GCC compiler (Linux only)
  - clang-debug: Debug build with Clang compiler (Linux only)
  - clang-release: Optimized build with Clang compiler (Linux only)
  - msvc-debug: Debug build with Microsoft CL compiler (Windows only)
  - msvc-release: Optimized build with Microsoft CL compiler (Windows only)
Tests: Google Test
Formatter: clang-format (rules in `.clang-format` at the project root)
Linter: clang-tidy (Linux-only) (rules in `.clang-tidy` at the project root; the naming conventions below are enforced by `readability-identifier-naming`).
The gcc-debug preset must set `"CMAKE_EXPORT_COMPILE_COMMANDS": "ON"` and `"CMAKE_CXX_CLANG_TIDY": "clang-tidy"`, so the build also runs the linter.

## Project layout

The headers should be located at "include/<proj>" directory.
And the "include directory" to source target should point to this directory.

```
<root>/
  CMakeLists.txt        # global declarations, includes and configuration
  CMakePresets.json
  .clang-format
  .clang-tidy
  cmake/
    CompilationOptions.cmake
  include/<proj>
    core/foo.hpp        # headers grouped by architecture (core, ui, domain, utils, ...)
  src/
    foo.cpp             # all sources together, no sub folders
    CMakeLists.txt      # build of sources
  tests/
    test_foo.cpp        # all tests together, no sub folders
    CMakeLists.txt      # build of test files
```

## Definition of Done

A task is only done when every item below is true. Run them in this order.
If any step fails, fix it and restart from step 1.
If it cannot be fixed, stop and report what failed — never claim the task is done.

1. **Formatted**: `git clang-format` was run on every changed chunk in `.cpp`/`.hpp` files. Do not touch what already exists, even if it breaks the standards.
2. **Builds without warnings** (warnings are errors):
```sh
cmake --preset <preset_name> && cmake --build --preset <preset_name>
```
3. **Linter passes**: it runs during step 2 through `CMAKE_CXX_CLANG_TIDY`. To check a single file:
```sh
clang-tidy -p <build_dir> <file>
```
4. **Tests pass**:
```sh
ctest --preset <preset_name>
```
5. **Tests cover the change**: new behavior has a test in `tests/test_<file>.cpp`; a bug fix has a test that would have failed before the fix.
6. **Standard respected**: changed code follows the naming and code styling rules in this file. Existing code you did not touch is not reformatted or renamed.
7. **Committed atomically**: one concern per commit, correct prefix, and every commit builds on its own (check with step 2 if you split a change).
8. **Reported**: the final message lists what changed, which commands were run and their result, and anything left undone.

Presets per flow:
- Linux: develop with `gcc-debug`; before merging to `main`, also run steps 2–4 with `clang-release`.
- Windows: develop with `msvc-debug`; before merging to `main`, also run steps 2–4 with `msvc-release`.



Rules for the AI: never push or merge `main`, never force-push.

## Commands

```sh
# Configure only
cmake --preset <preset_name>

# Build all targets
cmake --build --preset <preset_name>

# Build a single target
cmake --build --preset <preset_name> --target <target_name>

# Tests
ctest --preset <preset_name>

# Format a full file
clang-format -i <file>

# Format a line interval (useful for commit chunks)
clang-format --lines=<start>:<end> -i <file>

# Format only the changed chunks
git clang-format

# Static analysis of a single file (<build_dir> holds compile_commands.json)
clang-tidy -p <build_dir> <file>
```

## Naming conventions

### CMake language
- CMake filenames: PascalCase.cmake (except the mandatory `CMakeLists.txt` and `CMakePresets.json`)
- CMake targets: PascalCase

### C++ language
- C++ filenames: snake_case.{cpp,hpp}
- Classes and structs: PascalCase
- Enums: PascalCase
- Parameters: camelCase
- Local variables: snake_case
- Global variables: g_snake_case
- Lambdas: snake_case
- Global functions: PascalCase
- Class and struct methods: PascalCase
- Class fields: m_snake_case
- Struct fields: snake_case
- Enumerators: SCREAMING_CASE
- Global constants: SCREAMING_CASE
- Compile time constants: SCREAMING_CASE
- Const local variables: snake_case
- Const parameters: camelCase
- Namespaces: snake_case
- Macros: SCREAMING_CASE
- Type aliases (`using`): PascalCase
- Static non-const attribute: s_snake_case
- Static constants: SCREAMING_CASE (const or constexpr)
- Template parameters: PascalCase
- Concepts: snake_case


Example:
```cpp
// include/<proj>/core/names_registry.hpp
#pragma once

#include <string>
#include <string_view>

extern bool g_state;

constexpr std::string_view PLACEHOLDER{ "PLACEHOLDER" };

using Number = int;

int CountWords(const std::string& str);

// The Name struct and the Type enum live in this header because they are directly related to the NamesRegistry class
namespace my_reg
{
  struct Name
  {
    std::string name;
    bool is_uppercase;
  };

  enum class Type
  {
    CHILD,
    PARENT,
    OTHER
  };

  class NamesRegistry
  {
  public:
    static Name CreateEntry(const std::string& name, bool isUppercase);

    NamesRegistry();

    void PrintEntry() const;

  private:
    Name m_name;
    Type m_type;
  };
}

// src/names_registry.cpp
#include "core/names_registry.hpp" // the "include directory" in cmake should point to ${CMAKE_SOURCE_DIR}/include/<proj>

#include <cctype>
#include <print>
#include <utility>

my_reg::NamesRegistry::NamesRegistry() : m_name{}, m_type{ Type::OTHER }
{
}

void my_reg::NamesRegistry::PrintEntry() const
{
  std::println("TYPE: {}", std::to_underlying(m_type));
  std::println("NAME: {}", m_name.name);
}

my_reg::Name my_reg::NamesRegistry::CreateEntry(const std::string& name, bool isUppercase)
{
  my_reg::Name n{};
  n.name = name;
  auto treat_case = [](const std::string& in) -> std::string
  {
    std::string out{ in };
    for (char& c : out)
    {
      c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return out;
  };
  if (!isUppercase)
  {
    n.name = treat_case(n.name);
  }
  n.is_uppercase = true;

  return n;
}

// src/main.cpp
#include "core/names_registry.hpp" // the "include directory" in cmake should point to ${CMAKE_SOURCE_DIR}/include/<proj>

#include <print>
#include <string_view>

namespace
{
  constexpr std::string_view PROJ_VERSION{ "1.0" };
}

int main()
{
  using namespace my_reg;
  const Name name = NamesRegistry::CreateEntry("thats my name", false);
  const NamesRegistry registry{};

  std::println("{} {}", PROJ_VERSION, name.name);
  registry.PrintEntry();
}

```

## Versioning

### Branch namings

Use snake_case convention with the title of the task/feature and prefix. `fix_` for fixing branches, `dev_` for feature, `ref_` refactors, `infra_` for build system or project structure changes, the same for `test_`, `ui_` and `doc_`.

Branches should be created for long tasks.

### Commit messages

- fix: for bug fixes, regressions, leaks, warnings and behavior corrections
- dev: for feature work, behavior changes and new capabilities
- infra: for build system, dependency, tooling and project structure changes
- test: for test-only changes
- ref: for refactors that primarily reorganize code without changing the intended behavior
- ui: for user interface-focused changes
- doc: for documentation updates
- wip: only for emergency commits, not for stable history on shared branches. This kind never satisfies the DoD

### Recommended format:
```
<prefix>: short imperative summary

Any additional note should be written here
In multiline style
Can use markdown syntax
```

### Guidelines:

- Keep the summary short and specific. Prefer the changed behavior over generic wording.
- Use one commit for one concern. Do not mix infra: and fix: changes in the same commit unless one is required for the other.
- Prefer lowercase summaries, matching the existing project history.
- Write subjects as statements of the change, not as ticket notes or long explanations.
- Use the body of the commit message for long explanations.
- If a change fixes a bug caused by an earlier refactor or feature, use fix: instead of preserving the older prefix.

Practical rule of thumb:
- choose fix: when correcting behavior
- choose dev: when adding behavior
- choose infra: when changing how the project is built, organized or tooled
- choose ref: when reshaping code without intending a behavior change

### Commit level

Always atomic commits that can build successfully when needed to checkout (the only exception are the "wip" commits).
Each commit does one small thing.

For big changes, create branches and commit them gradually.

## Code styling

- Use anonymous namespaces in cpp files for utility/auxiliary functions instead of static functions
- `using namespace` only in function bodies, and never `using namespace std` (the exceptions are `std::literals` and `std::chrono_literals`). Use it to minimize line lengths.
- Braces can be hidden in single line statements, i.e. for same line.
- Braces should be used always for next-line statements.
- In cpp files, do not create namespaces bodies when they are declared in header files. Prefer the syntax `my_namespace::MyClass::MyFunction`. Doing this avoids creating an unnecessary indentation extra level (the only exception are for anon. namespaces in cpp file)
```cpp
// Example
// foo.hpp
namespace my_ns
{
  class MyClass
  {
  public:
    void MyFunction();
  };
}

// In cpp, write as this, to avoid namespace extra indentation level
void my_ns::MyClass::MyFunction()
{
  // stuff
}
```
- Maximum of 4 levels of indentation. If a deeper level is needed, refactor to another function (this rule should be follow even for anonymous namespaces)..
```cpp
// Example
// src/foo.cpp
#include "core/foo.hpp" // declares void DoAction(const std::string& msg); the "include directory" in cmake should point to ${CMAKE_SOURCE_DIR}/include/<proj>

#include <print>
#include <string>

void DoAction(const std::string& msg)
{ // 1st level
  if (!msg.empty())
  { // 2nd level
    for (const char ch : msg)
    { // 3rd level
      std::println("{}", ch); // 4th level
      // do not indent beyond this
      // if needed another level
      // call a function.
      // Ex.
      // Don't use this
      // if (ch == ' ')
      //   std::println("-");
      // In this case, call a function
      // PrintSpaceAsDash(ch);
    }
  }
}
```
- Maximum of 4 function parameters, more than that should use structs (the same for constructors or lambdas), these struct can be declared on the same header as function is declared. Having too many parameters can make a function difficult to read, test, and use correctly.
- Never use default values for parameters. Helps the readability of the function
- No `new` or `delete` call (neither `malloc` or `free`), use smart pointers for dynamic memory allocation.
- Use `struct` to plain data, all public, no invariants; `class` has invariants or private state
- Always enum classes
- File pairing (foo.hpp/foo.cpp), however, in different folders (include and src)
- The files relative to include/ could follow project architecture (core, ui, domain, utils, etc) and files at src/ should be all together. The include must be written as relative path (`core/foo.hpp` instead of `foo.hpp`)
- File names should be unique across the whole project, because `src/` and `tests/` have no sub folders
- Prefer constructor with braces {} (if needed, call the parenthesis way, like in `std::vector`)
- Error handling: use `std::expected` for recoverable errors and exceptions only for constructors (avoid pattern of static `Create` function to construct objects). For programmer errors or invariant failures, use assertion (custom assert that checks the condition, prints the message and calls a breakpoint instruction).
- Never put side effects inside an assertion: it is removed in release builds.
```cpp
// include/<proj>/core/assert.hpp
#pragma once

#include <cstdio>
#include <cstdlib>
#include <format>
#include <print>
#include <source_location>
#include <string>
#include <utility>

#ifndef PROJ_BREAKPOINT
  #if defined(PROJ_PLATFORM_WINDOWS)
    #define PROJ_BREAKPOINT() __debugbreak()
  #elif defined(PROJ_PLATFORM_LINUX)
    #include <csignal>
    #define PROJ_BREAKPOINT() static_cast<void>(std::raise(SIGTRAP))
  #else
    #error "Unsupported platform"
  #endif
#endif

namespace proj
{
  template <typename... Args>
  void Assert(std::source_location loc, bool condition, std::format_string<Args...> str, Args&&... args)
  {
    if (condition) return;

    const std::string msg = std::format(str, std::forward<Args>(args)...);
    std::println(stderr, "Assertion failed at {}:{} {}", loc.file_name(), loc.line(), msg);
    PROJ_BREAKPOINT();
  }

  inline void Assert(std::source_location loc, bool condition)
  {
    Assert(loc, condition, "no message");
  }
}

#ifndef PROJ_ASSERT
  #if defined(PROJ_RELEASE)
    #define PROJ_ASSERT(...)
  #else
    #define PROJ_ASSERT(cond, ...) \
      ::proj::Assert(std::source_location::current(), (cond) __VA_OPT__(, ) __VA_ARGS__)
  #endif
#endif

// Usage
// PROJ_ASSERT(index < size);
// PROJ_ASSERT(index < size, "index {} out of range", index);
```
- Raw pointers are allowed only as non-owning, nullable observers (T*). Use T& when the object is always present. Owning pointers are always std::unique_ptr (or std::shared_ptr when ownership is truly shared). For optional values, use std::optional.
- Const first: only do not use const when needed (not use const in lambda declarations, eg. `auto my_lambda = [] { /* do stuff */ }`)
- Const reference first: only copy arguments when strictly needed:
  * Primitive and views: pass by value
  * Read-only: const reference
  * Sink: pass by value and std::move
  * Move-only (like `std::unique_ptr`): pass by value
  * Out parameter: T& (but avoid, prefer return values)
- Use `T&&` only when the caller must give up ownership explicitly, and always `std::move` a `T&&` parameter. Forwarding references (`template <typename T> void F(T&& value)`) use `std::forward` instead.
- Avoid `friend` declarations.
- Input parameter should never be edited when passed by value (the exception is to move into place)
- `auto` keyword: use when the type already appears on the right-hand side (make_unique, casts), for iterators, lambdas and structured bindings; spell the type everywhere else.
- Headers:
    * use `#pragma once` and the include order is managed by clang-format.
    * only include headers when forward declaration is not possible to use
    * use forward declarations only on project entities (never on library classes/structs)
    * avoid writing implementation, even for get/set functions; exceptions are template, `constexpr`, `= default`ed and inline helpers of header-only utilities.
    * when a forward-declared type is held in a std::unique_ptr, the destructor must be defined in the .cpp
    * order of declarations
      - public constants
      - public type aliases and enums
      - public inner struct
      - public static methods
      - public constructors/destructor (and/or virtual dtor)
      - public deleted or defaulted copy/move
      - public member methods
      - public friend methods
      - protected section (same order as private)
      - private static methods
      - private member methods
      - private inner structs
      - private static attributes
      - private member attributes
    * one class/struct per file (except for inner directly related structs, enum and classes)
    * enum class should have its own header too if they are included in more than one file
- Comments and documentation: code should be self-explained, only comment complex algorithm. When a function is complex to understand/use, write a documentation in header declaration following doxygen standards (/** */)
- Tests: file should have `test_` prefix followed by the file name that is being tested, no inner folders and all tests project should exist at `$root/tests` directory; the test naming must follow `TEST(ClassName, MethodConditionExpected)` convention.

## Build system styling

- Maximum warning level for every compiler and "warning as error".
  * GCC:
```cmake
    -Wall                       # Enable most common warnings
    -Werror                     # Treat warning as error
    -Wextra                     # Enable extra warnings
    -Wpedantic                  # Issue all the warnings demanded by strict ISO C and ISO C++
    -Wconversion                # Warn for implicit conversions that may change the value
    -Wsign-conversion           # Warn for signed-to-unsigned conversion
    -Wfloat-equal               # Warn if floating-point values are compared for equality
    -Wshadow                    # Warn whenever a declaration shadows another one
    -Wsuggest-override          # Warn if a function could be marked override
    -Wold-style-cast            # Warn for C-style casts
    -Wnon-virtual-dtor          # Warn when a polymorphic class has a non-virtual destructor
    -Woverloaded-virtual        # Warn when a function hides a virtual function of a base class
    -Wnull-dereference          # Warn about paths that dereference a null pointer
    -Wduplicated-cond           # Warn about duplicated conditions in if-else chains
    -Wlogical-op                # Warn about suspicious uses of logical operators
    -Wuseless-cast              # Warn when casting to the same type
```
  * CLANG:
```cmake
    -Werror
    -Weverything
    -Wno-unsafe-buffer-usage
    -Wno-c++98-compat
    -Wno-c++98-compat-pedantic
    -Wno-c++20-compat
    -Wno-pre-c++20-compat-pedantic
    -Wno-exit-time-destructors
    -Wno-padded
    -Wno-switch-default
```
  * MSVC:
```cmake
    /WX                      # Treat warnings as errors
    /Wall                    # Set warning level max
    /external:anglebrackets  # Treat headers included with <> as external
    /external:W0             # Disable warnings from external headers (/Wall is noisy inside the STL)
    /permissive-             # Strict standard conformance
    /Zc:preprocessor         # Standard conforming preprocessor (needed for __VA_OPT__)
    /Zc:__cplusplus          # Report the real C++ standard in __cplusplus
    /utf-8                   # Source and execution character sets are UTF-8
    /wd4514                  # Unreferenced inline function has been removed
    /wd4711                  # The compiler performed inlining on the given function
    /wd4820                  # Bytes padding added after
    /wd4625                  # Copy constructor implicitly deleted
    /wd4626                  # Copy assignment operator implicitly deleted
    /wd5026                  # Move constructor operator implicitly deleted
    /wd5027                  # Move assignment operator implicitly deleted
    /wd5039                  # extern C function
    /wd4710                  # not inlined
    /wd4868                  # enforce left-to-right
    /wd5045                  # insert Spectre mitigation
```
- If a clang warning is reported coming from "Weverything" report to me to decide if enter to warning disabled list or the code should be edited to fix.
- The warning list should be declared to every compiler in the `cmake/CompilationOptions.cmake` and attached to an INTERFACE cmake target (CompilationOptions). The project targets should "link" to this CompilationOptions.
```cmake
target_link_libraries(<target> PRIVATE CompilationOptions)
```
- Third-party libraries are linked only to project targets (not to the CompilationOptions target), and their headers must be marked as SYSTEM so their warnings are not reported:
```cmake
FetchContent_Declare(googletest ... SYSTEM)
# or, for an already existing target
set_target_properties(<third_party_target> PROPERTIES SYSTEM ON)
```
- The `CompilationOptions.cmake` must define PROJ_PLATFORM_LINUX or PROJ_PLATFORM_WINDOWS
- The `CompilationOptions.cmake` must define PROJ_DEBUG or PROJ_RELEASE (don't test the NDEBUG in code), using generator expressions:
```cmake
target_compile_definitions(CompilationOptions INTERFACE
  $<$<CONFIG:Debug>:PROJ_DEBUG>
  $<$<NOT:$<CONFIG:Debug>>:PROJ_RELEASE>
)
```
- The "PROJ_" prefix (and the `proj` namespace) is a placeholder for some abbreviation of the project; you should ask for it when the project is being created.
- Dependency manager: use FetchContent directly in root CMakeLists.txt.
