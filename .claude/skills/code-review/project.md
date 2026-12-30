# Code Review — Felix C-256 Simulator Rules

The rules of the `code-review` skill that are specific to this project.
They extend `SKILL.md`, and take precedence where they differ. Read
`CLAUDE.md`, `.claude/project.md`, and `.github/skills/project.md` first.

## Scope

The default scope is `include/`, `src/`, `tests/`, `tools/`, and the
`Makefile`. Do not review
`maintenance/docs/Programarea-limbaje-asamblare-ASSIRIS_1976.txt`,
`tests/deprecated/`, `xpacks/`, and `build/`.

If the files in scope are not yet committed, say so in the header of the
report, and review them as they are.

## Checks That Differ

- The include folder is `include/felix/`, not `include/cmsis-plus/`.
- The upper case names of the operation codes and of the flags are
  deliberate.
- The constraints of the embedded targets (no heap, no exceptions, no
  RTTI), the interrupt handlers, and the inline assembly do not apply.
- Check the layout with `clang-format` (see "Code" in
  `.claude/project.md`).
- "Code" in `.claude/project.md` lists the known deviations of step 1
  (`#pragma once`, and the licence headers). Report each of them once, as a
  single item, not for every file.

## Fidelity to the Machine

This is the most important part of a review here. For each instruction in
scope, open the page of the **scan** (not the recognised text), and check:

- the operand sizes, the alignment, and which part of the register
  remains unchanged;
- each flag: set, cleared, or unchanged, in every row of the table of the
  book, and whether the overflow traps;
- the special cases: an odd register, the indexed form, an address below
  64, and the end of the memory;
- that a behaviour that the book does not describe ends with
  `Stop::undocumented`, or is named in `assumptions.h`, and is not
  silently invented;
- that a page cited in a comment says what the comment claims.

Give the printed page as the evidence of such a finding.

## Correctness of the Simulation

- No signed overflow, no shift by the width of the type or more, and no
  narrowing without a mask.
- The flags are computed from the operands of the simulated width, not
  from the wider host type.
- An instruction that stops leaves `P` unchanged.
- The expected values of the tests come from the book or from an
  independent formula, not from the simulator.
