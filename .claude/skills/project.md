# Project Facts for the Skills — Felix C-256 Simulator (rassiris)

This file is owned by the project, and it is never regenerated.

The skills in `.github/skills/` read the facts of the project from
`.github/skills/project-defaults.md` (generated) and from this file. Some
of the defaults are for a JavaScript package, so every heading is given
below, and **replaces** the default of the same heading, although the
defaults file says that it extends it.

Read `CLAUDE.md` and `.claude/project.md` first, in particular "The
generated files" and "The source of truth".

A skill folder may also have its own `project.md`, for the rules of that
skill only; it takes precedence over this file.

## Tests

- After any change of the code: `make test`.
- After a change in `src/` or in `include/`, and before a commit, also
  `make check` (the address and undefined behaviour sanitizers).
- The build must have no warnings.
- There are no `xpm` test actions, no QEMU tests, and no boards.

## Probes

The probes are C++ programs, not ES modules; there is no `npm run compile`
and no `dist/` folder. The library compiles alone, with `g++`. Write the
probes in the scratchpad folder, and link them with the sources:

```sh
g++ -std=c++20 -g -Wall -Wextra -fsanitize=address,undefined \
  -Iinclude <scratch>/probe.cpp src/*.cpp -o <scratch>/probe
```

For a question about a sequence of machine instructions, `felix-hex` is
usually enough: write the words in a file, and read the trace (the format
is described at the beginning of `tools/felix-hex.cpp`):

```sh
make && build/felix-hex <scratch>/probe.hex
```

A probe shows what the simulator does, not what the machine did; the
evidence for the latter is a page of the book.

## Generated Files

- `build/`, by `make`; `xpacks/`, by `xpm install`; `node_modules/`, by
  `npm install`. In `xpacks/`, µTest++
  (`@micro-os-plus/micro-test-plus/`) is also included in the Git
  repository; do not edit it, and do not review it.
- The files with a `DO NOT EDIT!` comment (`CLAUDE.md`,
  `.github/copilot-instructions.md`, and in `.claude/skills/` the files
  `README.md`, `review-common.md`, `project-defaults.md`, and most
  `SKILL.md`; also the files in `maintenance/scripts/`, and most of those
  in `maintenance/config/`) are generated from the `npm-packages-helper`
  templates. Do not edit them, and do not report as problems the examples
  that name other projects; correct them with a rule in a `project.md`
  file.
- `npm run generate-top-commons` generates them again, with the
  configuration in `maintenance/config/top-templates.json`. The user
  maintains this configuration; run the generator only when the user
  asks for it.
- The `.github/skills` folder is a link to `.claude/skills`.

## Files Not to Commit

- `build/`, `node_modules/`, `.DS_Store`, and `xpacks/`, except
  `xpacks/@micro-os-plus/micro-test-plus/`, which must be committed. After
  an update of µTest++ with `xpm install`, commit its files together with
  the new version in `package.json`.

The book (`maintenance/docs/Programarea-limbaje-asamblare-ASSIRIS_1976.txt`
and the PDF with the same name) is part of the project, by the decision of
the user; commit it like the other files, but do not modify it.

## Review Documents

- None yet; the review reports are written to `maintenance/docs/`.

## Breaking Changes

- Nothing was released, so there are no users and no breaking changes.
  Do not use the **[breaking]** tag, and do not propose to preserve the
  previous features as deprecated.

## Documentation Updates

- The project has no website and no Doxygen configuration.
- Update by hand, in the same change: `.claude/project.md`, when the
  layout, the build, or the status of a step changes; the comments in
  `include/felix/assumptions.h`, and `maintenance/docs/IMPLEMENTATION.md`,
  when a rule of the machine is added or interpreted differently.

## Paths

- The paths are relative to the repository root.
- The book is cited by the printed page (`p. 149`) or by the figure
  (`fig. 3.44`).
