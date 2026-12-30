# Consistency Check — Felix C-256 Simulator Rules

The rules of the `consistency-check` skill that are specific to this
project. They extend `SKILL.md`, and take precedence where they differ.

## Scope

The whole project, except the book
(`maintenance/docs/Programarea-limbaje-asamblare-ASSIRIS_1976.txt` and `.pdf`),
`tests/deprecated/`, `xpacks/`, `node_modules/`, and `build/`. The
`tests/package.json`, the platforms, the CMake files, the launchers, the
website, and the workflows mentioned by `SKILL.md` do not exist here;
their absence is not a problem.

The files with a `DO NOT EDIT!` comment are generated from templates that
serve many projects. Do not report their examples from other projects;
report only a statement that is wrong here and that no `project.md` file
corrects. A placeholder that remains in them (`<user-id>`, `<scope>`)
comes from `package.json`; report it once, there.

## Additional Checks

- **The operation codes**: the table in `src/instruction.cpp`, the
  enumeration in `include/felix/instruction.h`, and annex 1 of the book
  agree; an instruction marked `Support::core` is executed by
  `src/cpu.cpp` and by at least one test.
- **The status**: the table of the steps in `.claude/project.md` matches
  the instructions that are really implemented.
- **The assumptions**: each constant of `include/felix/assumptions.h` is
  used by the code, and `maintenance/docs/IMPLEMENTATION.md`, which
  lists the assumptions, agrees with it. A document that the code refers
  to exists.
- **The pages**: the pages of the book cited in the comments and in the
  tests are printed page numbers, and say what is claimed.
- **The build**: the targets described in `.claude/project.md` and in
  `.github/skills/project.md` exist in the `Makefile`, and the version of
  µTest++ in `package.json` matches the one in `xpacks/`.
- **The tools**: the options described in the comment of
  `tools/felix-hex.cpp` are those that it accepts.
