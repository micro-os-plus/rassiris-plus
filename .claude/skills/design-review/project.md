# Design Review — Felix C-256 Simulator Rules

The rules of the `design-review` skill that are specific to this
project. They extend `SKILL.md`, and take precedence where they differ.
Read `CLAUDE.md`, `.claude/project.md`, and `.github/skills/project.md`
first.

## Scope

In this order: `include/felix/cpu.h` (what a user meets first),
`storage.h`, `instruction.h`, `assumptions.h`, then `src/`, and then
`tools/` as an example of use. There is no umbrella header.

The questions of `SKILL.md` about the embedded targets (section 7), the
cross compiler, `<cmsis-plus/os-app-config.h>`, and the static
registration do not apply.

## Commands

The headers need no configuration:

```sh
node .github/skills/design-review/scripts/strip-comments.mjs \
  <scratch>/stripped
CXX=g++ node .github/skills/design-review/scripts/check-headers.mjs \
  <scratch>/headers -- -std=c++20 -Iinclude
```

For `clang-format`, see "Code" in `.claude/project.md`. `SKILL.md` asks
for builds with both GCC and Clang; build only with `g++`, which on macOS
is Apple clang, and say so in the report.

## Restrictions

Do not report these deliberate decisions, and do not propose to change
them:

- the upper case names of the operation codes and of the flags, which are
  those of the book;
- a program stops with `Stop::undocumented` where the book does not
  define the result, even if a plausible result is easy to guess;
- the registers are not a part of the memory: the operand addresses below
  64 are registers, and the instruction addresses below 64 are memory;
- the traps are results returned by `step()`, not C++ exceptions;
- the simulator favours clarity over speed.

## Newcomer Tasks

1. Load three instructions in the memory, run them, and print a register.
2. Print a trace of a program.
3. Find out why a program stopped, and at which address.
4. Run a program that adds the elements of a table, with an index
   register.
5. Make an addition that overflows, first with the trap enabled, then
   disabled, and read the flags.
6. Show the text of an instruction word.

## Common Mistakes

- Passing an address in words instead of bytes.
- Taking bit 0 for the least significant bit.
- Setting the mask to 1 to enable a trap (it disables it).
- Ignoring the result of `step()`.
- Loading a program below address 64 through `Storage::write()`, which
  writes the registers.
