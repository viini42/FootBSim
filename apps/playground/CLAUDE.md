# CLAUDE.md: apps/playground

These rules apply to `apps/playground/` on top of the root `CLAUDE.md`. Where they conflict,
this file wins for this folder.

## Ownership: the user writes the C++

- **The C++ code here (`*.hpp`, `*.cpp`, `pch.hpp`) belongs to the user.** They write it
  themselves to learn. **Never create, edit, reformat or refactor it unless the user explicitly
  asks for that specific change.** This includes "small" fixes and fixes needed to make a
  build or clang-tidy pass: report them, don't apply them.
- **Warn instead of fixing.** When you notice code here that breaks the root `CLAUDE.md`
  conventions (naming, namespaces, CMake target layout, PCH, error handling, missing tests, ...),
  tell the user what's wrong, where (`file:line`), and which rule it breaks. The user decides
  whether and how to change it.
- Explaining, reviewing and suggesting code in chat is fine. Writing it into the files is not,
  unless asked.

## Deliberate exceptions to the root conventions

The user decided these. Don't warn about them:

- **Global namespace is fine.** The playground is a client of `footbsim::lib`, so its own
  types (e.g. `BrazilianChamp`) don't need to be in `fbs`.
- **`using namespace` at file scope in `.cpp` files is allowed** (still never in headers, never
  `using namespace std`).
- **No tests and no `footbsim_playground_lib`** for now: just the `footbsim_playground`
  executable (`OUTPUT_NAME playground`).
- **Own include layout**: headers live in `include/` directly, not `include/fbs/<ns>/`.
- **Team tactics are drawn from a fresh random `Rng` on purpose**, so a season is not
  reproducible even with a championship seed.
- **The working directory is `apps/playground/`** (set in the IDE), so `teams/` and `web/` are
  relative paths.

## Goal

A desktop app that simulates whole seasons of the Brazilian Série A, B and C, game by game.
The user can browse the schedule, standings and statistics, and watch a match as if it were
live (a play-by-play feed).

Planned, not yet in scope: promotion/relegation between the leagues and several seasons in a
row.

## Architecture: C++ backend, web frontend, one process

- **saucer** (C++ webview library, system WebKitGTK on Linux) hosts the UI in a native window.
- **C++ owns all the data and logic.** It loads teams, runs the championships with
  `footbsim::lib` and keeps the state. The frontend never computes results. It only asks
  for data and shows it.
- **The bridge is a small API** of functions exposed to JS through saucer:
  - commands that change state (advance a round, simulate to the end, new season)
  - queries that return plain data (schedule, standings, match details, stats)

  They exchange plain structs, serialized as JSON. Keep saucer at the edge, in `main.cpp` or
  one bridge file, so the rest stays testable without a window.
- **"Live" matches are replays.** C++ simulates a match instantly (deterministic per seed) and
  keeps its full event log. The frontend plays the events back on a timer with speed controls.
  Don't stream events from C++ in real time.

## Frontend (`apps/playground/web/`)

- **TypeScript + vanilla HTML + CSS.** No UI framework, no bundler, no runtime npm
  dependencies. `typescript` is the only npm package (a dev dependency, pinned in
  `package.json` with a lockfile). Adding any other package needs the user's approval.
- `tsc` compiles `web/src/*.ts` to ES modules in `web/dist/`, using `"strict": true`.
- **The frontend build is a separate step, not part of CMake.** Run `npm run build` (or
  `npm run watch`) inside `web/`. The C++ app loads `web/dist/` from disk, so a UI change only
  needs a `tsc` rebuild and a page reload, never a C++ rebuild. CMake must not invoke npm/tsc.
- TS interfaces mirror the C++ API structs by hand. When a struct changes, update its interface
  in the same change.
- Generated output (`web/dist/`, `node_modules/`) is never committed.
- UI text is in Portuguese (pt-BR), like `fbs/messages.hpp`.

## Platform

Linux only for now. saucer 8.0.0 (pinned in `cmake/Dependencies.cmake`) needs GCC ≥ 14 /
Clang ≥ 20 and the pkg-config packages `gtk4`, `libadwaita-1`, `json-glib-1.0` and
`webkitgtk-6.0` (Fedora: `webkitgtk6.0-devel libadwaita-devel json-glib-devel`). The frontend
needs Node.js + npm.
Windows (WebView2) is out of scope until the user asks for it.
