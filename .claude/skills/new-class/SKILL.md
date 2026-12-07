---
name: new-class
description: Create a new C++ class (header in <target>/include/<prefix>, source in <target>/src, GoogleTest file in tests/<target>) and register it in CMake, following the project's namespace, naming and coding rules. Use when the user asks to add, create or scaffold a class, struct, type or module.
argument-hint: "<[sub::]ClassName> [short description of its responsibility]"
---

# New class

Create a new class following CLAUDE.md. `$ARGUMENTS` holds the class name, optionally
qualified with a sub-namespace (`ui::Window`), and optionally what it is for. If the name or
responsibility is unclear, ask **one** question before writing files.

## Steps

1. **Pick the owning target** (`@root@`). Library code goes in `lib/footbsim/` (tests in
   `tests/footbsim/`). Code of an app goes in `apps/<app>/` (tests in `tests/<app>/`) and
   lives in the app's sub-namespace (`fbs::tc` for `apps/team_creator/`). If it isn't clear
   which one the class belongs to, ask.

2. **Derive the names.** The prefix is the root namespace from CLAUDE.md (currently `fbs`).
   - Class: `PascalCase` (e.g. `RingBuffer`). Reject or fix names that break the convention.
   - File stem: `snake_case` of the class (`RingBuffer` → `ring_buffer`).
   - Namespace: `fbs`, or `fbs::<sub>` when a sub-namespace was given (`lower_case`).
   - Folder (`@include_path@`): the namespace with `::` → `/`, e.g. `fbs` or `fbs/ui`.
     For a library sub-namespace, the source goes in `@root@/src/<sub>/` and the test in
     `tests/<target>/<sub>/`. App code keeps the app's flat `src/` and `tests/<app>/` folders.
   - Check that `@root@/include/@include_path@/<stem>.hpp` doesn't already exist.
   - If the sub-namespace is new, tell the user you are creating it.

3. **Create the files** from the templates in this skill's `templates/` folder
   (`class.hpp.in`, `class.cpp.in`, `class_test.cpp.in`; the `.in` suffix keeps formatters and
   compilers away from them). Write the results without `.in`. Replace `@ClassName@`, `@file_stem@`,
   `@namespace@` (e.g. `fbs::ui`) and `@include_path@` (e.g. `fbs/ui`).
   - Header-only (templates, trivial value types): skip the .cpp and add the header to the
     `FILE_SET` only.
   - Interfaces: a pure-virtual base with a `virtual ~X() = default;`, copy/move deleted or
     protected, and a gmock `Mock<ClassName>` in `tests/mocks/` if other code depends on it.

4. **Design checklist** (apply while you fill in the body; full rules in CLAUDE.md)
   - `class` only if it has invariants or private state. Plain data is a `struct` (all public).
   - Rule of zero by default. If you need a destructor, handle all five special members.
   - Single-argument constructors are `explicit`. A constructor that can't establish its
     invariant throws. No static `Create` factories.
   - Recoverable failures return `std::expected<T, <ClassName>Error>` (`enum class`).
     Broken invariants use `FBS_ASSERT`.
   - Data members are private and named `m_snake_case`. Brace-initialise them in-class
     (`{ 0 }`) unless every constructor sets them (e.g. from a validated argument).
   - At most 4 parameters per function or constructor, and no default arguments. Pass
     parameters as in the CLAUDE.md table.
   - Header: declarations only (no bodies except templates/`constexpr`/`= default`), forward
     declarations instead of includes where possible, and a `/** */` comment only on
     functions that are hard to use correctly (what it throws, surprising semantics). No `///`
     comments, and no comments that repeat the function name.
   - A plain-data type that other code can reuse (e.g. `Point`) goes in its own header, not
     next to the class.
   - `.cpp`: define members with qualified names (`@namespace@::@ClassName@::DoWork`), and
     never reopen the namespace. Helpers go in an anonymous namespace.
   - Write it in the `.clang-format` style. The file is formatted at commit time, not now.
   - **No STL `#include`s in the new files.** Add every STL header the class needs, sorted,
     to `@root@/src/pch.hpp`. Add the ones its header needs to the `pch.hpp` of every target
     that includes it (`tests/<target>/pch.hpp`, the apps' `src/pch.hpp` and `pch.hpp`, ...).

5. **Register in CMake**
   - `@root@/CMakeLists.txt`: add the .cpp to `PRIVATE` and the header to `FILE_SET HEADERS
     FILES` of the library target (`footbsim_lib` or `footbsim_<app>_lib`).
   - `tests/<target>/CMakeLists.txt`: add the test file to its `add_executable(...)`.
   - Keep both lists sorted alphabetically.

6. **Write real tests** with the `new-test` skill rules: at least one happy path, every
   error path, and the edge cases. Don't leave placeholder tests behind.

7. **Verify** with the `verify` skill. Fix all findings.

8. **Report** the files you created or changed and the verification results. Don't commit
   unless the user asks.
