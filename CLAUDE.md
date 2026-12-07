# CLAUDE.md

Rules for working in this repository. They are **mandatory**. When a rule conflicts
with a habit or a default, the rule wins. `.clang-format` handles formatting and
`.clang-tidy` handles naming and lint, so fix the code, never the config.

## Ask first: never do these on your own

1. **Never adopt anything unasked.** Don't add a technology, library, service, API, CI system,
   editor/IDE config, tool, CMake `option()`, preset, or any other feature or config knob unless
   the user asked for it. If you think one would help, **propose it and explain why**, then
   wait for approval before creating anything.
2. **Never push, or force-push, without asking.** `.claude/settings.json` prompts the user
   for every `git push`.
3. **Never silence a diagnostic without asking.** That covers compiler flags (`-Wno-*`,
   `/wd*`), `#pragma warning` / `#pragma GCC|clang diagnostic`, `// NOLINT*` comments, and
   disabling or relaxing clang-tidy checks or thresholds. Fix the cause. If you think
   silencing is justified, explain why and wait for approval. The checks already disabled in
   `.clang-tidy` and `tests/.clang-tidy` are approved.
4. **Never reformat, rename or restyle code you didn't change**, even if it breaks these
   rules. Mention the violation to the user instead.
5. **Any misunderstanding or ambiguity in a request or in these rules: ask the user.**
   Don't guess.

## Project at a glance

- **Language:** C++23 (`CMAKE_CXX_STANDARD 23`, no compiler extensions).
- **Build:** CMake ≥ 3.25 + Ninja, driven **only** through `CMakePresets.json`.
- **Compilers:** GCC and Clang on Linux, MSVC on Windows.
- **Tests:** GoogleTest + GoogleMock, fetched by CMake `FetchContent` (`cmake/Dependencies.cmake`).
- **Libraries:** yaml-cpp (team files), fetched the same way.
- **Project name:** `FootbSim`. It's used for the CMake project, the targets (`footbsim_*`)
  and the options (`FOOTBSIM_*`).
- **Prefix:** `fbs`, an abbreviation of the project name (≤ 4 chars). It's used as the root
  namespace and the include folder, and in upper case (`FBS_`) for every C++ macro and
  define (`FBS_ASSERT`, `FBS_DEBUG`, `FBS_PLATFORM_LINUX`). `/rename-project` sets both.

```
lib/footbsim/                  match simulation library (footbsim_lib, alias footbsim::lib)
  include/fbs/                 public headers (*.hpp), namespace fbs
  include/fbs/<sub>/           headers of sub-namespace fbs::<sub> (e.g. fbs::ui)
  include/fbs/core/            core utilities, e.g. assert.hpp (FBS_ASSERT)
  src/                         implementation (*.cpp), same sub-folders as include/ + src/pch.hpp
apps/                          one folder per executable, listed in apps/CMakeLists.txt
apps/team_creator/             CSV season totals -> one YAML team file per team
  include/fbs/tc/              headers of the testable app library (footbsim_team_creator_lib)
  src/                         its implementation + src/pch.hpp
  main.cpp, pch.hpp            the executable (footbsim_team_creator, binary team_creator)
tests/                         GoogleTest sources, one folder (and executable) per tested target
  footbsim/                    footbsim_lib_tests + pch.hpp
  team_creator/                footbsim_team_creator_tests + pch.hpp
cmake/                         ProjectOptions (warnings/sanitizers/tidy), Dependencies
data/                          season-total CSV inputs for team_creator
docs/                          design notes (e.g. team_stats_derivation.md)
.claude/skills/                new-class, new-test, verify, commit, add-dependency, rename-project
```

- **Each app has its own sub-namespace**, kept short: `apps/<app>/include/fbs/<ns>/` holds
  `fbs::<ns>` (team_creator uses `fbs::tc`). An app puts everything but `main.cpp` in a static
  `footbsim_<app>_lib` so it can be tested, and links `footbsim::lib` for the shared types.
- Team stats travel between targets as YAML files (one per team) written and read by
  `fbs::SaveTeamStats` / `fbs::LoadTeamStats` (`fbs/team_stats_yaml.hpp`).

## Commands

Always use presets. Never run a bare `cmake ..` or build in-source.
**The debug presets are the development presets.**

| Task | Command |
|---|---|
| Configure + build + test (dev) | `cmake --workflow --preset clang-debug` (or `gcc-debug`) |
| Build only | `cmake --build --preset clang-debug` |
| Test only | `ctest --preset clang-debug` |
| One test | `ctest --preset clang-debug -R PostMatchTest.WinRaisesFormAndMorale` |
| clang-tidy (fails on any finding) | `cmake --workflow --preset clang-tidy` |
| Release build | `cmake --workflow --preset gcc-release` |
| ASan + UBSan (only on request) | `cmake --workflow --preset clang-asan` |
| Windows (VS Developer prompt) | `cmake --workflow --preset msvc-debug` |

Put personal presets in `CMakeUserPresets.json`, which git ignores. Build output goes to `build/<preset>/`.

## Namespaces

- The root namespace is the prefix: `fbs`. Every first-party symbol lives inside it.
- Sub-namespaces group modules (`fbs::ui`, `fbs::io`). The folders mirror them:
  `fbs::ui::Window` → `lib/footbsim/include/fbs/ui/window.hpp` + `lib/footbsim/src/ui/window.cpp` +
  `tests/footbsim/ui/window_test.cpp`. App code follows the same pattern under `apps/<app>/` and
  `tests/<app>/`.
- Use `fbs::detail` for internals that have to sit in headers.
- In headers, write nested namespaces as `namespace fbs::ui { ... } // namespace fbs::ui`.
- In `.cpp` files, never reopen a project namespace. Define with qualified names instead
  (see "Source files").

## Naming convention (enforced by clang-tidy `readability-identifier-naming`)

| Entity | Style | Example |
|---|---|---|
| Files | `snake_case` | `names_registry.hpp` |
| Classes, structs, enums, type aliases, template params | `PascalCase` | `NamesRegistry` |
| Functions (free and member, static or not) | `PascalCase` | `CreateEntry` |
| Parameters (const or not) | `camelCase` | `isUppercase` |
| Local variables (const or not), lambdas | `snake_case` | `treat_case` |
| Public data members (struct fields) | `snake_case` | `is_uppercase` |
| Private/protected data members | `m_snake_case` | `m_name` |
| Static non-const data members | `s_snake_case` | `s_count` |
| Global non-const variables | `g_snake_case` | `g_state` |
| Constants (global, static, `constexpr`), enumerators, macros | `SCREAMING_CASE` | `MAX_SIZE` |
| Namespaces, concepts | `snake_case` | `my_reg`, `hashable` |

Notes:
- clang-tidy can't check file names. Keep them `snake_case` by hand, with tests named `<file>_test.cpp`.
- `SCREAMING_CASE` constants and enumerators can collide with macros from system headers
  (`OVERFLOW`, `DOMAIN`, `ERROR`, `INT64_MAX`, `MIN`/`MAX`, ...). Pick a more specific name
  (`INTEGER_OVERFLOW`, `MAX_VALUE`). Never `#undef` a system macro.
- CMake targets are `footbsim_<name>` with the alias `footbsim::<name>`.
- GoogleTest names are `PascalCase`: suite `<Unit>Test`, test = behaviour as a sentence,
  e.g. `PostMatchTest.WinRaisesFormAndMorale`.
- Some names are fixed by a library (e.g. `begin`/`end` for range-for, overriding `what()`).
  If clang-tidy flags one, **ask the user** before adding any `NOLINT`.

## Formatting

- `.clang-format` is the only authority: 2-space indent, 100 columns, braces on their own
  line (classes, functions, namespaces, control statements, `else`/`catch`, lambdas),
  namespace contents indented, `T* p`.
- **Formatting runs only at commit time, and only on changed lines**, through
  `git clang-format --staged` in the `commit` skill. Don't reformat whole files, and don't
  reformat code you didn't change (that keeps diffs small).
- Still write code in the house style so the commit-time formatting has little to do.
- Includes are regrouped by clang-format. Put the file's own header first, followed by a blank line.
- Never add `// clang-format off` unless you also write a comment explaining why.

## C++ coding rules

Rules marked **[tidy]** are enforced by `clang-tidy`. The rest are on you.

### Types
- `struct` is plain data: all members public, no invariants. `class` has invariants or private state.
- Always `enum class` **[tidy]**.
- Fixed-width integers (`std::int64_t`) when size matters. No C-style casts **[tidy]** and no
  implicit narrowing (`-Wconversion` is an error).
- Avoid `friend`.

### Ownership and pointers
- No `new` / `malloc` / `delete` / `free` **[tidy]**. Owners are `std::unique_ptr`. Use
  `std::shared_ptr` only for truly shared ownership.
- Raw `T*` only as a non-owning, nullable observer. `T&` when it's always present.
  `std::optional<T>` for optional values.
- Rule of zero. If you define one special member, define or `= delete` all five **[tidy]**.

### Functions
- At most **4 parameters** (functions and constructors **[tidy]**, lambdas too, unchecked).
  Group more into a `struct` declared right next to the function.
- No default arguments **[tidy]**.
- At most **4 nesting levels** inside a function body **[tidy]**. Extract a function
  instead of going deeper.
- `[[nodiscard]]` on functions whose result must be checked, `noexcept` when they can't throw,
  `const` member functions whenever possible, `explicit` single-argument constructors,
  `override` (not `virtual`) on overrides.

### Parameter passing
| Case | Pass as |
|---|---|
| Cheap: built-ins, enums, views (`std::string_view`, `std::span`), small trivially copyable structs | by value |
| Read-only | `const T&` |
| Sink (the function keeps a copy) | by value, then `std::move` it into place |
| Move-only types (`std::unique_ptr`) | by value |
| Out-parameters | avoid. Return a value, or a struct of values |
| `T&&` | only when the caller must visibly give up ownership. Always `std::move` it **[tidy]** |
| Forwarding reference (`template <typename T> void F(T&& v)`) | always `std::forward<T>(v)` **[tidy]** |

- Don't modify a by-value parameter, except to move from it.

### Locals and initialisation
- Every local is `const` unless it's modified **[tidy]**. Variables holding a lambda are not `const`.
- Use brace initialisation: `const std::int64_t count{ 0 };`. Use parentheses only when
  braces would pick an `std::initializer_list` constructor (`std::vector<int> v(3, 0);`).
- Use `auto` only when the type is already on the right-hand side
  (`auto p{ std::make_unique<Foo>() }`), for iterators, for lambdas, and for structured
  bindings. Spell the type everywhere else.

### Errors
- Recoverable errors: return `std::expected<T, E>`, with `E` an `enum class`.
- A constructor that can't establish its invariant **throws**. Don't add static `Create`
  factories to avoid this.
- Catch exceptions only at boundaries: `main`, thread entry points, UI event handlers.
  Boundary handlers must not throw themselves.
- Programmer errors and broken invariants: `FBS_ASSERT(cond, "fmt {}", arg)` from
  `fbs/core/assert.hpp`. It's compiled out unless `FBS_DEBUG` is defined, so never put
  side effects in the condition or the arguments.

### Headers
- `#pragma once`. Include order is handled by clang-format.
- Include a header only when a forward declaration isn't enough. Forward-declare project types
  only, never standard or third-party types.
- If a forward-declared type is held in a `std::unique_ptr`, define the destructor in the `.cpp`.
- No function bodies in headers, except templates, `constexpr`, `= default` / `= delete`, and
  header-only utilities.
- Namespace-scope constants in headers are `inline constexpr`.
- One class/struct per header, plus types that only exist to serve it. An `enum class` used by
  more than one header gets its own header.
- **STL headers live only in precompiled headers.** Never write `#include <vector>` (or any
  other standard header) in a `.hpp`/`.cpp`. Every target (library or executable) has its own
  `pch.hpp`, registered with `target_precompile_headers(<target> PRIVATE <path>/pch.hpp)`: a
  library's in its `src/` folder, an executable's next to its `main.cpp`, a test executable's
  in its `tests/<target>/` folder.
  - When code needs a new STL header, add it, sorted, to the `pch.hpp` of **every target that
    compiles that code**. For a public `fbs/` header, that means the owning library **and**
    every target that includes it (app libraries, executables, tests, ...).
  - A new target must get its own `pch.hpp`. Never share one target's PCH with another, and
    never disable PCH (`CMAKE_DISABLE_PRECOMPILE_HEADERS`). The build depends on it.
  - Third-party headers (`<gtest/gtest.h>`, ...) are not STL. Include them in the source files.

### Source files
- Define members with qualified names (`void fbs::ui::Window::Run()`) instead of reopening the
  namespace. That saves one indentation level.
- File-local helpers go in an anonymous namespace, not `static` **[tidy]**.
- `using namespace` only inside function bodies, and never `using namespace std`
  (`std::literals` and `std::chrono_literals` are allowed).

### Comments
- Code should explain itself. Comment only non-obvious algorithms and the reason behind
  surprising code.
- Give functions that are hard to use correctly a Doxygen `/** */` comment on the header declaration.

### General
- Modern C++23: prefer `std::expected`, `std::print`/`std::format`, ranges/views, `constexpr`,
  concepts over SFINAE, `std::span`, structured bindings, designated initialisers.
- Portability: code must compile warning-free on GCC, Clang **and MSVC**. Use the
  `FBS_*` build defines (see "CMake rules") for compiler/platform-specific code, never
  `__GNUC__`, `_MSC_VER`, `_WIN32`, `__linux__` or `NDEBUG`. Keep OS APIs in a dedicated
  `fbs::platform` module.
- Warnings are errors (`FOOTBSIM_WARNINGS_AS_ERRORS=ON`). Fix the cause, never silence it
  (see "Ask first").
- No premature optimisation. Write clear code first and only optimise when a measurement shows
  it's needed.

## Testing rules

- Every public class or function has tests in `tests/<target>/<path>/<file>_test.cpp`
  (`tests/footbsim/...` for the library, `tests/<app>/...` for an app). New behaviour
  and bug fixes come with tests, and a bug fix starts with a test that fails.
- Name tests `TEST(<Unit>Test, <Behaviour>)`, or `TEST_F` with a fixture named `<Unit>Test`.
  Name the behaviour as a sentence: `DivideByZeroReportsError`.
- Arrange / Act / Assert, separated by blank lines. Prefer one behaviour per test.
- Use `ASSERT_*` when continuing makes no sense (e.g. before dereferencing an `expected`),
  `EXPECT_*` otherwise.
- Cover error paths and edge cases (limits, empty input, zero), not just the happy path.
- Tests must be deterministic: no sleeps, no real network, no real clock, no shared global state.
- Put test code in an anonymous namespace only (`namespace { ... }`), and qualify the code
  under test (`fbs::Championship`). Never reopen project namespaces in test files.
- Test code follows the same C++ rules (spelled types, brace init, `const` locals, ...).
- `FBS_ASSERT` failures are tested with death tests (`<Unit>DeathTest` suite, guarded by
  `#ifdef FBS_DEBUG`).
- STL headers needed by tests go in `tests/<target>/pch.hpp`, not in the test files.
- Register new test files in `tests/<target>/CMakeLists.txt`. `gtest_discover_tests` registers
  each test case with CTest.
- Tests that need files create them in their own folder under `testing::TempDir()` (named after
  the test) and remove it afterwards.

## CMake rules

- Every first-party target calls `footbsim_configure_target(<target>)`, which applies
  warnings, sanitizers and clang-tidy. Never call it on third-party targets.
- `footbsim_configure_target` gives every target exactly one define from each group. Test
  them with `#ifdef`:

  | Group | Defines |
  |---|---|
  | Build | `FBS_DEBUG` (Debug) · `FBS_RELEASE` (Release, RelWithDebInfo, MinSizeRel) |
  | Compiler | `FBS_COMPILER_GCC` · `FBS_COMPILER_CLANG` · `FBS_COMPILER_MSVC` |
  | Platform | `FBS_PLATFORM_LINUX` · `FBS_PLATFORM_WINDOWS` |

  Any other compiler or platform is a configure error. CMake still passes `NDEBUG` in release
  (the standard library uses it), but project code never tests `NDEBUG`.
- Every target declares its own precompiled header: `target_precompile_headers(<target> PRIVATE <path>/pch.hpp)`.
- Targets: `footbsim_lib` (alias `footbsim::lib`), and per app `footbsim_<app>_lib` (alias
  `footbsim::<app>_lib`) + `footbsim_<app>` (`OUTPUT_NAME <app>`). A new app gets a line in
  `apps/CMakeLists.txt` and its tests a line in `tests/CMakeLists.txt`, both inside
  `FOOTBSIM_BUILD_APP`.
- List sources explicitly with `target_sources`; don't glob. Public headers go in the
  `FILE_SET HEADERS`.
- Only use target-based commands (`target_link_libraries`, `target_compile_definitions`, ...).
  Never set global `CMAKE_CXX_FLAGS` or call `include_directories`/`link_libraries`.
- Dependencies go through `FetchContent` in `cmake/Dependencies.cmake`, pinned to a release
  archive + `URL_HASH SHA256`, marked `SYSTEM`. See the `add-dependency` skill.

## Git & commits

- Commit messages follow [Conventional Commits 1.0.0](https://www.conventionalcommits.org/en/v1.0.0/).
  The `commit` skill holds the full rules.
- One logical change per commit. Never commit build output, `CMakeUserPresets.json` or secrets.
  Never use `--no-verify`.
- Only commit when the user asks. Never push or force-push without asking (see "Ask first").

## Definition of done

A task is finished only when all of these pass (the `verify` skill runs them):

1. `cmake --workflow --preset clang-debug`: builds without warnings, tests pass
2. `cmake --workflow --preset gcc-debug`: builds without warnings, tests pass
3. `cmake --workflow --preset clang-tidy`: zero clang-tidy findings

The sanitizer and release presets are separate. Only run them when the user asks.
If you can't run a step (e.g. MSVC on Linux), say so explicitly. Never claim it passed.
