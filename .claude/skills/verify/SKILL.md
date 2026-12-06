---
name: verify
description: Run the project's definition-of-done checks (Clang and GCC debug builds with warnings as errors, unit tests, clang-tidy including naming) and fix any failures. Use after any code change, before committing, or when the user asks to build, check, lint or validate the project.
argument-hint: "[asan] [release]"
---

# Verify

Run the checks in order and stop at the first failure to fix it. This skill doesn't format
code. Formatting happens only at commit time (see the `commit` skill).

1. **Clang debug build + tests.** `cmake --workflow --preset clang-debug`
2. **GCC debug build + tests.** `cmake --workflow --preset gcc-debug`. GCC catches
   different warnings (`-Wuseless-cast`, `-Wduplicated-branches`, ...).
3. **clang-tidy.** `cmake --workflow --preset clang-tidy`. Any finding fails the build,
   naming violations included.

Only when the user asks (`$ARGUMENTS` contains `asan` / `release`, or they request it):

- **Sanitizers.** `cmake --workflow --preset clang-asan`
- **Release.** `cmake --workflow --preset gcc-release`

## Fixing failures

- **Compiler warnings:** fix the root cause (types, casts, shadowing).
- **clang-tidy:** apply the suggested fix if it's correct. For `readability-identifier-naming`,
  rename the symbol everywhere (header, source, tests) to match the table in CLAUDE.md.
  For `readability-function-size`, extract a function or group parameters into a struct.
- **Never silence a diagnostic without asking:** no `-Wno-*`, `/wd*`, `#pragma` diagnostics,
  `// NOLINT*`, or disabling/relaxing checks. If you think a finding is a false positive,
  stop, explain it to the user, and wait for their decision.
- **Only fix code you changed.** If a finding is in code you didn't touch, report it and
  don't edit it.
- **Test failures:** decide whether the test or the code is wrong. Don't weaken an assertion
  just to make it pass.
- **Windows/MSVC:** these presets can't run on Linux. Review the change for MSVC pitfalls
  (missing `<cstdint>`/`<algorithm>` includes, `/W4` conversion warnings, POSIX-only APIs)
  and state that MSVC was not verified locally.

## Report

Give a short table of the steps run with pass/fail, and a summary of anything you fixed.
If a step was skipped or couldn't run, say so.
