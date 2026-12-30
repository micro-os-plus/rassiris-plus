# Doxygen Review — Felix C-256 Simulator Rules

The rules of the `doxygen-review` skill that are specific to this
project. They extend `SKILL.md`, and take precedence where they differ.

## Scope

`include/`, `src/`, and `tools/`. The comments inside the functions are
plain `//` comments, and an enumerator has only a short description, on one
line; all the other entities, including the files, have both a `@brief` and
a `@details`.

## The Automatic Checks

- There is no Doxygen configuration in the project. If `doxygen` is
  installed, run the checks 1.1 and 1.2 of `SKILL.md` from the root of the
  project, with a complete configuration in the scratchpad: `INPUT = include
  src tools`, `RECURSIVE`, `EXTRACT_PRIVATE`, `EXTRACT_STATIC`, and
  `EXTRACT_ANON_NSPACES` set to `YES`, and the `WARN_` options of 1.1.
  Otherwise skip them, and say so in the report.
- Compile the sources also with `g++ -Wdocumentation`, on macOS.
- The style check (1.3) needs the npm package `glob`, installed by
  `npm install`. If the check fails with `ERR_MODULE_NOT_FOUND`, ask
  before installing the packages, or check the style by reading, and say
  so in the report.
- Run `clang-format` as described under "Code" in `.claude/project.md`.

## Content

- Keep the page or the figure of the book in the comment of each rule of
  the machine; a comment without its source cannot be verified.
- Check each such comment against the scan, not against
  `maintenance/docs/Programarea-limbaje-asamblare-ASSIRIS_1976.txt`.
- Keep the instruction names and the flag names as in the book.
- Say explicitly when a behaviour is an assumption, and refer to its name
  in `include/felix/assumptions.h`.
