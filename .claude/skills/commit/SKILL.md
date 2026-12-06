---
name: commit
description: Create a git commit whose message follows Conventional Commits 1.0.0, after verifying the build and formatting only the changed lines with git clang-format. Use when the user asks to commit, save work to git, or write a commit message.
argument-hint: "[optional hint about the change or scope]"
disable-model-invocation: true
---

# Commit

Only run this when the user asked for a commit. The message format follows
<https://www.conventionalcommits.org/en/v1.0.0/>.

## Steps

1. **Inspect** the changes: `git status`, `git diff`, `git diff --staged`, `git log --oneline -10`.

2. **Guard rails.** Stop and tell the user if any of these hold:
   - Something that must never be committed would be included: `build/`,
     `CMakeUserPresets.json`, `.env*`, keys, credentials, large binaries.
   - The changes mix unrelated work. Propose several commits, one logical change each.

3. **Verify** with the `verify` skill. Never commit a red build, and never use `--no-verify`.

4. **Stage** explicit paths: `git add <paths>` (don't blindly use `git add -A`).

5. **Format only the changed lines** with `git clang-format`, which uses `.clang-format`:
   ```bash
   git clang-format --staged --extensions cpp,hpp,h,cc,cxx,ipp
   ```
   - This formats only the lines that differ between the index and `HEAD`. Untouched code
     stays as it is.
   - **First commit of a repository** (`git rev-parse --verify -q HEAD` fails): `git clang-format`
     has nothing to compare against and stops with `bad revision 'HEAD'`. Every staged line is
     new, so format the staged C++ files whole:
     ```bash
     git diff --cached --name-only --diff-filter=ACMR -z -- '*.cpp' '*.hpp' '*.h' '*.cc' '*.cxx' '*.ipp' \
       | xargs -0 -r clang-format -i
     ```
   - Exit status 1 with a `changed files:` list means it reformatted something, which is not
     an error. Exit status 0 with `clang-format did not modify any files` means clean.
   - If it reports changed files, re-stage them (`git add <those files>`) and run
     `git clang-format --staged --diff` until it reports nothing to change.
   - If it refuses because a file also has *unstaged* changes, ask the user whether to stage
     those changes or leave them out of this commit. Don't stash or discard them yourself.
   - If `git clang-format` isn't installed, stop and tell the user (on Fedora:
     `sudo dnf install git-clang-format`).
   - If formatting changed anything, rebuild (`cmake --build --preset clang-debug`)
     before committing.

6. **Write the message** (spec rules below).

7. **Commit** with a heredoc so the formatting is kept exactly:
   ```bash
   git commit -F - <<'MSG'
   feat(championship): add head-to-head tiebreaker

   Teams level on points, wins, goal difference and goals scored are now
   ranked by their results against each other before falling back to name.
   MSG
   ```
   Add any attribution trailer your environment requires as a footer.

8. **Confirm** with `git log -1 --stat` and report the hash and summary. **Never push or
   force-push without asking.** Settings prompt the user for every `git push`.

## Conventional Commits 1.0.0: the rules

Structure:
```
<type>[optional scope][optional !]: <description>

[optional body]

[optional footer(s)]
```

1. The message **must** start with a type (a noun such as `feat` or `fix`), then an optional
   scope, an optional `!`, and a required colon followed by a space.
2. Use `feat` when the commit adds a new feature (correlates with a **MINOR** SemVer bump).
3. Use `fix` when the commit fixes a bug (correlates with a **PATCH** bump).
4. A scope **may** follow the type. It's a noun in parentheses describing a section of the
   codebase: `fix(parser):`.
5. A short **description** must come right after the `: `. It summarises the change.
6. A longer **body** may follow. It starts one blank line after the description.
7. The body is free-form and may have any number of newline-separated paragraphs.
8. One or more **footers** may follow one blank line after the body. Each footer is a word
   token, then `: ` or ` #`, then a value (git trailer convention), e.g. `Reviewed-by: Z` or
   `Refs: #123`.
9. Footer tokens use `-` instead of spaces (`Acked-by`). The one exception is
   `BREAKING CHANGE`, which may also be used as a token.
10. A footer value may contain spaces and newlines. It ends where the next valid
    `token: ` / `token #` pair starts.
11. **Breaking changes** must be marked in the type/scope prefix with `!`, or as a footer,
    or both.
12. As a footer, it is `BREAKING CHANGE: <description>`, in uppercase.
13. With `!`, the `BREAKING CHANGE:` footer may be omitted and the description explains
    the breakage: `feat(api)!: remove deprecated divide overload`.
14. Types other than `feat` and `fix` are allowed. The spec mentions `build`, `chore`, `ci`,
    `docs`, `style`, `refactor`, `perf`, `test`.
15. A breaking change can be part of a commit of any type, and it correlates with a
    **MAJOR** bump.
16. Tools must treat everything as case-insensitive, except `BREAKING CHANGE`, which must be
    uppercase. `BREAKING-CHANGE` is a synonym for `BREAKING CHANGE` as a footer token.

Type meanings in this repo (from the spec's list):

| Type | Use for |
|---|---|
| `feat` | new behaviour visible to users of the code |
| `fix` | a bug fix |
| `refactor` | code change that neither fixes a bug nor adds a feature |
| `perf` | performance improvement (backed by a measurement) |
| `test` | adding or fixing tests only |
| `docs` | documentation only (including `CLAUDE.md`, skills) |
| `build` | CMake, presets, dependencies, compiler flags |
| `style` | formatting / whitespace only, no code meaning change |
| `chore` | anything else that touches neither src nor tests |

Good scopes are the module or class touched (`championship`, `match_engine`, `cmake`, `deps`). Leave the
scope out if the change spans the whole repository.

Examples:
```
fix(championship): give the bye to a different team each round
```
```
feat(ui)!: replace Window::Show() with Window::Open()

BREAKING CHANGE: Window::Show() was removed; call Window::Open() instead.
Refs: #42
```
