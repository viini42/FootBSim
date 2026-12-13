# FootbSim

A team-level football simulator: minute-by-minute matches driven by team stats, tactics
(formation, press intensity, tempo) and match context (home advantage, weather, referee,
travel), plus round-robin championships. A companion tool derives team stats from real
season totals (see `docs/team_stats_derivation.md`).

Built with C++23, CMake presets, GoogleTest, clang-format and clang-tidy. The rules are
enforced by the tools, so they work the same for people and for AI coding agents. `CLAUDE.md`
is the complete rulebook. Despite the name, it's plain Markdown for humans, and Claude Code
reads it automatically.

## Required tools

| Tool | Minimum version | Used for |
|---|---|---|
| CMake | 3.25 | configure, build and test through presets |
| Ninja | 1.10 | build generator used by every preset |
| GCC | 14 | C++23 compiler |
| Clang | 22 | C++23 compiler; the `clang-tidy` and `clang-asan` presets |
| MSVC (Visual Studio 2022) | 17.10 | C++23 compiler for the `msvc-*` presets |
| clang-format | 22 | formatting (`.clang-format` uses options introduced in 22) |
| clang-tidy | 22 | static analysis and naming convention (`.clang-tidy`) |
| git + `git clang-format` | 22 | version control; formats only the changed lines at commit time |
| Internet access | n/a | the first configure downloads GoogleTest 1.17.0 (CMake `FetchContent`) |
| Claude Code | n/a | **optional**, only if you want to use the skills in `.claude/` |

You need GCC or Clang (and MSVC for Windows builds), not all of them. clang-format and
clang-tidy should come from the same LLVM release.

## Quick start

```bash
cmake --list-presets                        # show the available presets
cmake --workflow --preset clang-debug       # configure + build + run the tests
./build/clang-debug/apps/team_creator/team_creator data/teams_a_2026.csv teams/   # write team YAML files
```

## Presets

The debug presets are the **development** presets.

| Preset | Purpose |
|---|---|
| `gcc-debug`, `clang-debug` | Development builds |
| `gcc-release`, `clang-release` | Release builds |
| `clang-tidy` | Debug build that runs clang-tidy; every finding is an error |
| `clang-asan` | Debug build with AddressSanitizer + UndefinedBehaviorSanitizer, on demand |
| `msvc-debug`, `msvc-release` | MSVC builds (Ninja + `cl`); run from a Visual Studio *Developer* shell |

Each preset has a configure, build, test and workflow preset with the same name:

```bash
cmake --workflow --preset gcc-debug                  # everything
cmake --build --preset gcc-debug                     # build only
ctest --preset gcc-debug                             # all tests
ctest --preset gcc-debug -R ChampionshipTest         # tests matching a regex
```

Output goes to `build/<preset>/`. Put personal presets in `CMakeUserPresets.json`, which git ignores.

## Targets

| Target | Kind | Output (under `build/<preset>/`) | Built when |
|---|---|---|---|
| `footbsim_lib` (alias `footbsim::lib`) | static library | `lib/footbsim/libfootbsim_lib.a` (`footbsim_lib.lib` on MSVC) | always |
| `footbsim_team_creator_lib` (alias `footbsim::team_creator_lib`) | static library | `apps/team_creator/libfootbsim_team_creator_lib.a` | `FOOTBSIM_BUILD_APP` (default: top-level build) |
| `footbsim_team_creator` | executable | `apps/team_creator/team_creator` | `FOOTBSIM_BUILD_APP` (default: top-level build) |
| `footbsim_lib_tests` | executable | `tests/footbsim/footbsim_lib_tests` | `FOOTBSIM_BUILD_TESTS` (default: top-level build) |
| `footbsim_team_creator_tests` | executable | `tests/team_creator/footbsim_team_creator_tests` | `FOOTBSIM_BUILD_TESTS` and `FOOTBSIM_BUILD_APP` |

A preset builds all of them. To build just one, pass `--target`:

```bash
cmake --build --preset clang-debug --target footbsim_lib
```

### `footbsim_lib`: the match simulation library

The match engine, match context, post-match updates, championships, and loading and saving
team stats as YAML. Its public headers are in `lib/footbsim/include/fbs/` and are exposed
through the target's `FILE_SET HEADERS`, so linking the target is enough to get the include path:

```cmake
target_link_libraries(my_target PRIVATE footbsim::lib)
```

```cpp
#include "fbs/championship.hpp"
#include "fbs/team_stats_yaml.hpp"

const std::expected<std::vector<fbs::TeamStats>, fbs::TeamYamlError> teams{
  fbs::LoadTeamStatsDirectory("teams/")
};
```

Each team is one YAML file holding every `TeamStats` field. All fields are required, and other
keys are ignored:

```yaml
name: São Paulo
tla: SPA
city: São Paulo
state: SP
region: Southeast
attack: 44.96
defense: 56.25
midfield: 52.96
discipline: 42.44
aggression: 49.31
form: 0
stamina: 100
morale: 50
```

`LoadTeamStats(path)` reads one file and `LoadTeamStatsDirectory(dir)` reads every `*.yaml`
in a folder, ordered by file name. Both return a `TeamYamlError` instead of throwing.
`SaveTeamStats(stats, path)` writes the same format.

Another CMake project can pull FootbSim in with `add_subdirectory` or `FetchContent`. In that
case FootbSim is not the top-level project, so the apps and tests are skipped and only
`footbsim::lib` is built. There are no install rules, so `find_package` is not supported.

### `team_creator`: season totals to team files

Derives team stats (attack, defense, midfield, discipline, aggression) from real season totals
and writes one YAML file per team. The method is described in `docs/team_stats_derivation.md`.
Its code lives in `apps/team_creator/` (namespace `fbs::tc`).

```bash
team_creator <input.csv> <output_dir>
```

- `<input.csv>`: one header row, then one row per team with season totals. See
  `data/teams_a_2026.csv` for the columns, which are matched by header name. Rows that share
  a `league_offset` form one division and are ranked only against each other.
- `<output_dir>` is created if it's missing. Each team goes to `<snake_case_name>.yaml`
  (`São Paulo` -> `sao_paulo.yaml`), and existing files are overwritten. Stats are rounded to
  two decimal places.
- A summary table goes to stderr.

```bash
./build/clang-debug/apps/team_creator/team_creator data/teams_a_2026.csv teams/serie_a/
```

Run it without arguments to print the full description of the input columns.

### The unit tests

There is one GoogleTest + GoogleMock executable per tested target: `footbsim_lib_tests`
(`tests/footbsim/`) and `footbsim_team_creator_tests` (`tests/team_creator/`). Each test case
is registered with CTest, so the usual way to run them is through the preset
(`ctest --preset clang-debug`, `-R <regex>` to filter). A binary can also be run directly,
which is handy in a debugger:

```bash
./build/clang-debug/tests/footbsim/footbsim_lib_tests --gtest_filter='ChampionshipTest.*'
```

## Project layout

```
lib/footbsim/          match simulation library (target footbsim_lib)
  include/fbs/         public headers (namespace fbs); core/ has assert.hpp (FBS_ASSERT)
  src/                 sources, mirroring include/, + pch.hpp
apps/                  one folder per executable, listed in apps/CMakeLists.txt
  team_creator/        CSV -> YAML team files: include/fbs/tc/ + src/ (footbsim_team_creator_lib),
                       main.cpp + pch.hpp (footbsim_team_creator)
tests/                 GoogleTest sources, one folder per tested target, each with its pch.hpp
  footbsim/            footbsim_lib_tests
  team_creator/        footbsim_team_creator_tests
cmake/                 ProjectOptions.cmake (defines, warnings, sanitizers, clang-tidy),
                       Dependencies.cmake (FetchContent)
data/                  season-total CSV inputs for team_creator
docs/                  design notes
.clang-format          formatting rules
.clang-tidy            static analysis + naming convention (tests/.clang-tidy relaxes a few checks)
CLAUDE.md              the full rulebook
.claude/               optional Claude Code skills and permissions
```

## The rules in short

The full list is in `CLAUDE.md`. These are the ones you'll notice first:

- **Naming** (enforced by clang-tidy): types and functions `PascalCase`, parameters
  `camelCase`, locals and struct fields `snake_case`, members `m_`, static members `s_`,
  globals `g_`, constants/enumerators/macros `SCREAMING_CASE`, namespaces `snake_case`,
  files `snake_case`.
- **Formatting**: only `.clang-format` decides. It runs at commit time and only on the
  lines you changed.
- **STL headers are never included in source files.** Each target lists them in its own
  `pch.hpp` (precompiled header). A public header's STL dependencies must be in the PCH of
  every target that includes it.
- **Errors**: `std::expected<T, E>` for recoverable errors. Constructors that can't establish
  their invariant throw. Exceptions are caught only at boundaries (`main`, thread entry
  points, UI event handlers). `FBS_ASSERT(cond, "fmt {}", arg)` is for programmer errors and
  is compiled out of release builds.
- **Build defines**: every target gets one of `FBS_DEBUG`/`FBS_RELEASE`, one of
  `FBS_COMPILER_GCC`/`CLANG`/`MSVC`, and one of `FBS_PLATFORM_LINUX`/`WINDOWS`. Never test
  `NDEBUG`, `_MSC_VER`, `_WIN32`, etc.
- **Limits** (enforced by clang-tidy): at most 4 parameters, at most 4 nesting levels in a
  function body, no default arguments.
- **Warnings are errors**, and nothing is silenced (`-Wno-*`, `#pragma`, `NOLINT`, disabled
  checks) without the team agreeing.

## Everyday workflow

### Adding a class

For `fbs::ui::Window`:

1. `lib/footbsim/include/fbs/ui/window.hpp`: declarations only, in `namespace fbs::ui { ... }`.
2. `lib/footbsim/src/ui/window.cpp`: definitions with qualified names
   (`void fbs::ui::Window::Show()`), without reopening the namespace.
3. `tests/footbsim/ui/window_test.cpp`: tests in an anonymous namespace.
4. Register the files: add the `.cpp` and the header to `lib/footbsim/CMakeLists.txt`
   (`target_sources` + `FILE_SET HEADERS`), and the test to `tests/footbsim/CMakeLists.txt`.
5. Add any STL headers the code uses to `lib/footbsim/src/pch.hpp`, and the header's ones to
   the `pch.hpp` of every target that includes it (`tests/footbsim/pch.hpp`, the apps, ...).

App code works the same way under `apps/<app>/` (namespace `fbs::<ns>`) and `tests/<app>/`.

`.claude/skills/new-class/templates/` has starter files for the header, source and test.

### Writing tests

GoogleTest and GoogleMock are available in every test executable. Name suites `<Unit>Test` and
tests as sentences (`WinRaisesFormAndMorale`). Cover the happy path, every error path and the
edge cases. `FBS_ASSERT` violations are tested with death tests in a `<Unit>DeathTest` suite
guarded by `#ifdef FBS_DEBUG`.

### Verifying a change

A change is done when all three pass:

```bash
cmake --workflow --preset clang-debug
cmake --workflow --preset gcc-debug
cmake --workflow --preset clang-tidy
```

Before releases, or for memory-related work, also run `clang-asan` and `gcc-release`.
On Windows, use `msvc-debug`.

### Committing

```bash
git add <files>
git clang-format --staged          # formats only the staged changed lines (exit 1 = it changed something)
git add <files>                    # re-stage anything it reformatted
git commit
```

In a brand-new repository (no commit yet), `git clang-format` fails with `bad revision 'HEAD'`.
For that first commit, run `clang-format -i` on the staged C++ files instead, since all their
lines are new.

Commit messages follow [Conventional Commits 1.0.0](https://www.conventionalcommits.org/en/v1.0.0/):
`feat(championship): add head-to-head tiebreaker`, `fix(ui): ...`, `refactor: ...`. Mark breaking
changes with `!` or a `BREAKING CHANGE:` footer. One logical change per commit.

### Adding a dependency

Add a `FetchContent_Declare` to `cmake/Dependencies.cmake`, pinned to a release archive with its
`URL_HASH SHA256` (`curl -sL <url> | sha256sum`) and marked `SYSTEM`. Put it inside the `if()` of
the target that uses it (`FOOTBSIM_BUILD_TESTS`, `FOOTBSIM_BUILD_APP`), or outside any `if()`
for a library dependency. Then link its target with `target_link_libraries` and record it in
the table below.

## Using Claude Code (optional)

Claude Code loads `CLAUDE.md` automatically and uses the skills in `.claude/skills/`:

| Skill | What it does |
|---|---|
| `/new-class <[sub::]Name>` | Creates the header, source and test, registers them in CMake, updates the PCHs |
| `/new-test <target>` | Writes tests for existing code: happy, error and edge cases |
| `/verify [asan] [release]` | Runs the three checks above and fixes what fails |
| `/commit` | Formats the changed lines, writes a Conventional Commit (only when you ask) |
| `/add-dependency <lib>` | Adds a pinned FetchContent dependency |
| `/rename-project <Name> <prefix>` | Replaces the placeholders (only when you ask) |

`.claude/settings.json` lets Claude run the build, test and read-only git commands without
asking, and asks before every `git push`.

## Dependencies

| Library | Version | Licence | Used by |
|---|---|---|---|
| GoogleTest / GoogleMock | 1.17.0 | BSD-3-Clause | tests |
| yaml-cpp | 0.9.0 | MIT | `footbsim_lib` (team YAML files) |
| saucer | 8.0.0 | MIT | `footbsim_playground` (webview UI; pulls glaze and other deps via CPM, needs WebKitGTK 6.0, libadwaita, json-glib) |
