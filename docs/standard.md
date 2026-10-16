# Standards

## Project toolchain
Language: C++23
Compiler: GCC/Clang (Linux) and MSVC (Windows)
Build: CMake with following presets
  - gcc-debug: Debug build with GCC compiler (Linux only)
  - gcc-release: Optimized build with GCC compiler (Linux only)
  - clang-debug: Debug build with Clang compiler (Linux only)
  - clang-release: Optimized build with Clang compiler (Linux only)
  - msvc-debug: Debug build with Microsoft CL compiler (Windows only)
  - msvc-release: Optimized build with Microsoft CL compiler (Windows only)
Tests: Google Test
Formatter: clang-format
Linter: clang-tidy (set CMAKE_CXX_CLANG_TIDY to ON on cmake preset)

## Definition of Done

A task is only done when every item below is true. Run them in this order.
If any step fails, fix it and restart from step 1. 
If it cannot be fixed, stop and report what failed — never claim the task is done.

1. **Formatted**: `git clang-format` was run on every changed chunk in `.cpp`/`.hpp` file. Do not touch in what already exists, even if it breaks standards.
2. **Builds without warnings** (warnings are errors):
```sh
cmake --preset <preset_name> && cmake --build --preset <preset_name>
```
3. **Linter pass**:
```sh
clang-tidy <file> -- -std=c++23
```
4. **Tests pass**:
```sh
ctest --preset <preset_name>
```
5. **Tests cover the change**: new behavior has a test in `tests/test_<file>.cpp`; a bug fix has a test that would have failed before the fix.
6. **Standard respected**: changed code follows the naming and code styling rules in this file. Existing code you did not touch is not reformatted or renamed.
7. **Committed atomically**: one concern per commit, correct prefix, and every commit builds on its own (check with step 2 if you split a change).
8. **Reported**: the final message lists what changed, which commands were run and their result, and anything left undone.

Before merging to `main`, also run steps 2–4 with any release preset.
Rules for the AI: never push or merge main, never force-push.

In Linux environment, use gcc debug presets to develop and run clang release presets before merging.
In Windows, use MSVC in both flows.

## Commands

* Only configure:
  `cmake --preset <preset_name>`
* Build:
  `cmake --build --preset <preset_name>` # To build all targets
  `cmake --build --preset <preset_name> --target <target_name>` # To build single target
* Tests:
  `ctest --preset <preset_name>`
* Format:
  `clang-format -i <file>` # format full file
  `clang-format -lines=<start:end> -i <file>` # format lines interval (useful for commit chunks)
* Static analysis:
  `clang-tidy <file> -- -std=c++23`

## Naming conventions

### Cmake language
- CMake Filenames: PascalCase.{cmake,txt}
- CMake target: PascalCase

### C++ language
- C++ Filenames: snake_case.{cpp,hpp}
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
- Static member attribute: s_snake_case
- Template parameters: PascalCase
- Concepts: snake_case


Example:
```cpp
// names_registry.hpp
#pragma once

#include <string>

extern bool g_state;

constexpr auto PLACEHOLDER = "PLACEHOLDER";

using Number = int;

int CountWords(const std::string& str);

// Name and Type structs could live here in the same header because they are directly related to NamesRegistry class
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

// names_registry.cpp
#include "names_registry.hpp"

#include <cctype>

my_reg::NamesRegistry::NamesRegistry() : m_name{}, m_type{ Type::OTHER }
{
}

my_reg::NamesRegistry::PrintEntry() const
{
  std::println("TYPE: {}", m_type);
  std::println("NAME: {}", m_name);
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

// main.cpp
#include "names_registry.hpp"

#include <print>

#define PROJ_VERSION "1.0"

int main()
{
  using namespace my_reg;
  const Name name = NamesRegistry::CreateEntry("thats my name", false);

  std::println("{}", PROJ_VERSION);
  name.PrintEntry();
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
- Use the body part of commit message to long explanations.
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
- `using namespaces` only in function bodies, and never for `using namespace std` (exception are `std:;literal` and `std::chrono_literals`). Use to minimize line lengths.
- Braces can be hidden in single line statements, i.e. for same line and next line
- In cpp files, do not create namespaces blocks when they are declared in header files. Prefer the syntax `my_namespace::MyClass::MyFunction`. Doing this avoids creating an unnecessary indentation extra level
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
- Maximum of 4 levels of indentation. If a deeper level is needed, refactor to another function.
```cpp
// Example
#include <print>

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
      // if (c == ' ')
      //  std::println("-"); 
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
- File names should be unique across the whole project (avoid include clashes)
- Prefer constructor with braces {} (if needed, call the parenthesis way, like in `std::vector`)
- Error handling: use `std::expected` for recoverable errors and exceptions only for constructors or invariant failures. For programmer errors use assertion (custom assert that does check condition and calls some breakpoint instruction).
```cpp
// core/assert.hpp
#pragma once

#include <source_location>
#include <print>
#include <string>
#include <format>

#ifndef PROJ_BREAKPOINT
  #ifdef PROJ_PLATFORM_WINDOWS
    #define PROJ_BREAKPOINT __debugbreak()
  #elif PROJ_PLATFORM_LINUX
    #define PROJ_BREAKPOINT __asm__("int3")
  #else
    #error "Unsupported platform"
  #endif
#endif

template <typename... Args>
bool Assert(const std::source_location& loc,
              bool condition,
              std::format_string<Args...> str,
              Args&&... args)
{
  if (condition)
    return;

  std::string msg = std::format(str, std::forward<Args>(args)...);
  std::println("Assertion failed at {}:{} {}" , loc.file_name(), loc.line(), msg)
  PROJ_BREAKPOINT
}

#ifndef PROJ_ASSERT
  #if defined(PROJ_RELEASE)
    #define PROJ_ASSERT(...)
  #else
    #define PROJ_ASSERT(cond, ...) ::Assert(std::source_location::current(), cond, __VA_ARGS__)
  #endif
#endif

```
- Raw pointers are allowed only as non-owning, nullable observers (T*). Use T& when the object is always present. Owning pointers are always std::unique_ptr (or std::shared_ptr when ownership is truly shared). For optional values, use std::optional.
- Const first: only do not use const when needed (not use const in lambda declarations)
- Const reference first: only copy arguments when strictly needed:
  * Primitive and views: pass by value
  * Read-only: const reference
  * Sink: pass by value and std::move
  * Move-only: pass by value
  * Out parameter: T& (but avoid, prefer return values)
- Use `T&&` only when the caller must give up ownership explicitly. And always `std::move` a `T&&` parameter. Exception for `std::forward` or any template function
- Avoid `friend` declarations.
- Move-only types (like `std::unique_ptr`) are taken by value.
- Input parameter should never be edited when passed by value (the exception is to move into place)
- `auto` keyword: use when the type already appears on the right-hand side (make_unique, casts), for iterators, lambdas and structured bindings; spell the type everywhere else.
- Headers:
    * use `#pragma once` and the include order is managed by clang-format.
    * only include headers when forward declaration is not possible to use
    * use forward declarations only on project entities (never on library classes/structs)
    * avoid writing implementation, even for get/set functions; exceptions are template, `constexpr` and `= default`
    * when a forward-declared type is held in a std::unique_ptr, the destructor must be defined in the .cpp
    * order of declarations
      - class name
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

- Warning level maximum (-Wall, etc and /W4) and "warning as error".
  * GCC:
```cmake
    -Wall                       # Enable most common warnings
    -Werror                     # Treat warning as error
    -Wextra                     # Enable extra warnings
    -Wpedantic                  # Issue all the warnings demanded by strict ISO C and ISO C++
    -Wconversion                # Warn for implicit conversions that may change the value
    -Wsign-conversion           # Warn for signed-to-unsigned conversion
    -Wfloat-equal               # Warn if floating-point values are compared for equality
    -Wshadow                    # Warn whenever a local variable shadows another local variable
    -Wsuggest-override          # Warn if a function could be marked override
    -Wold-style-cast
    -Wnon-virtual-dtor
    -Woverloaded-virtual
    -Wnull-dereference
    -Wduplicated-cond
    -Wlogical-op
    -Wuseless-cast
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
    /permissive-             #
```
- If a clang warning is reported coming from "Weverything" report to me to decide if enter to warning disabled list or the code should be edited to fix.
- The warning list should be declared to every compiler in the `CompilationOptions.cmake` and attached to an INTERFACE cmake target (CompilationOptions). The project targets should "link" to this CompilationOptions.
```cmake
target_link_library(... PRIVATE CompilationOptions)
```
- Link third-party libraries with SYSTEM and only to project targets (not to the CompilationOptions target).
- The `CompilationOptions.cmake` must define a PROJ_PLATFORM_LINUX or PROJ_PLATFORM_WINDOWS
- The `CompilationOptions.cmake` must define a PROJ_DEBUG or PROJ_RELEASE
- The "PROJ_" prefix is a placeholder to some abbreviation of the project, you should ask for it when the project is being created.


