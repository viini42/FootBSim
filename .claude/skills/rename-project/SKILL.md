---
name: rename-project
description: Rename the project name (MyProject / myproject / MYPROJECT) and the prefix (tmpl / TMPL) across CMake, sources, presets, docs and Claude config. Use once, right after creating a repository from this template, or when the user asks to rename the project or its prefix.
argument-hint: "<ProjectName> <prefix>  (e.g. SimpleCad scad)"
disable-model-invocation: true
---

# Rename project

`$ARGUMENTS` holds the new project name and the prefix, e.g. `SimpleCad scad`.

## Names

Read the **current** names from `CLAUDE.md` → "Project at a glance" (**Project name** and
**Prefix**). In a fresh template they are `MyProject` and `tmpl`. The examples below use those
template values. Each name appears in several forms:

| Form | Template value | Used for | Example result |
|---|---|---|---|
| Project name as given | `MyProject` | CMake `project()` name, README title | `SimpleCad` |
| Project name, lower case | `myproject` | targets (`myproject_lib`, alias `myproject::lib`, `myproject_<app>`), executables, `myproject_configure_target()` | `simplecad` |
| Project name, upper case | `MYPROJECT` | CMake options and variables (`MYPROJECT_BUILD_TESTS`); not C++ macros | `SIMPLECAD` |
| Prefix | `tmpl` | root namespace, include folders `lib/<lib>/include/tmpl/` and `apps/<app>/include/tmpl/`, `"tmpl/..."` includes | `scad` |
| Prefix, upper case | `TMPL` | every C++ macro and define (`TMPL_ASSERT`, `TMPL_DEBUG`, `TMPL_PLATFORM_LINUX`), `.clang-tidy` `'^TMPL_'` | `SCAD` |

## Prefix rules

- 1–4 characters, `lower_case` letters only (digits allowed after the first letter), and an
  abbreviation of the project name (`SimpleCad` → `scad`).
- It must not be a C++ keyword or clash with a common namespace (`std`, `boost`, `fmt`, `gsl`,
  `cv`, `qt`, ...).
- If the user gave no prefix, propose one that follows these rules and wait for confirmation.

## Steps

1. Read the current names, validate the new ones, show the user the full table (current →
   new, all five forms), and **wait for confirmation** before changing anything.
2. List what will be touched (`git grep` also needs files to be at least staged; in a repo
   without commits, use `grep -rnI --exclude-dir=build --exclude-dir=.git`):
   `git grep -n -I -e <OldName> -e <oldname> -e <OLDNAME> -e <OLDPREFIX> -w -e <oldprefix>`.
3. Move every include folder (`lib/*/include/<oldprefix>` and `apps/*/include/<oldprefix>`):
   `git mv <dir>/include/<oldprefix> <dir>/include/<prefix>` (or `mv` if untracked).
4. **First time only** (the current names are the template values): delete the block between
   `<!-- template-only:begin -->` and `<!-- template-only:end -->` in `README.md`, markers
   included. It explains how to rename the template and is meaningless afterwards.
5. Replace in every text file of the project, **except** `build/`, `.git/` and this skill's
   folder (`.claude/skills/rename-project/`, which must keep the template values as examples).
   Use case-sensitive replacements in this order:
   - `<OLDNAME>` → upper case name (substring: `MYPROJECT_BUILD_TESTS` → `SIMPLECAD_BUILD_TESTS`)
   - `<OldName>` → name as given
   - `<oldname>` → lower case name (substring: `myproject_core` → `simplecad_core`)
   - `<OLDPREFIX>` → prefix in upper case (substring: `TMPL_ASSERT` → `SCAD_ASSERT`)
   - `<oldprefix>` → prefix, **whole word only** (`tmpl::`, `tmpl/` and `tmpl` match;
     `tmplx` doesn't)

   The `/new-class` templates (`*.in`) have no project names, only `@...@` placeholders. Leave
   them as they are.
6. Delete `build/`, since cached targets reference the old names.
7. Run the `verify` skill.
8. Check that `grep -rIn -i -e <oldname> -w -e <oldprefix> --exclude-dir=build --exclude-dir=.git --exclude-dir=rename-project .`
   returns nothing.
9. Report the changes. Lines whose length changed (e.g. backslash-aligned macros) get
   re-formatted at commit time. Remind the user that `LICENSE` and the README "Licence"
   section still carry the template's licence and copyright holder, and that they choose
   whether to keep them. Don't change either one unasked. Suggest `/commit` with
   `chore: rename template to <ProjectName> with prefix <prefix>`.
