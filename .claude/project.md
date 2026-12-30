# Project Rules — Felix C-256 Simulator (rassiris)

This file is owned by the project, and is never regenerated.

`CLAUDE.md` imports this file. Put here only the rules for this
project; the rules common to all projects are in `CLAUDE.md`. Where a
rule here contradicts `CLAUDE.md`, the rule here applies.

## The generated files

`CLAUDE.md`, `.github/copilot-instructions.md`, and most of the skills are
generated from the `npm-packages-helper` templates, which serve many
projects. Each of them has a `DO NOT EDIT!` comment; do not edit them, and
correct them with a rule in this file, or in a `project.md` file of the
skills. When reading them:

- "RASSIRIS" is this project, the Felix C-256 simulator;
- the GitHub repository of this project is `micro-os-plus/rassiris-plus`;
- the examples with `cmsis-plus`, and the statements about the RTOS, the
  embedded targets, the website, and the `xpm` test actions, do not apply;
  the `project.md` files say what applies instead.

## Project overview

The project is a simulator, in C++20, of the **Felix C-256**, a Romanian
mainframe of the 1970s (of the CII IRIS 50 family), able to assemble and
run programs written in its assembly language, **ASSIRIS**. It is a
program for the desktop, not for embedded targets.

It is built in steps; each one ends when the examples of the book for
it produce the printed results:

| Step | Content                                                | Status  |
| ---- | ------------------------------------------------------ | ------- |
| 1    | core: storage, addressing, traps, binary, logic, shift, and branch instructions, and a trace | done    |
| 2    | the ASSIRIS assembler, without the macro-instructions and without linking | done    |
| 3    | string, decimal, analysis, and status instructions, without the privileged ones | done    |
| 4    | monitor calls, with files for the peripherals          | planned |
| 5    | the file macro-instructions                            | planned |
| 6    | floating point (partly missing from the book)          | planned |
| 7    | an interactive debugger                                | planned |

## The source of truth

The only description of the machine is the book on ASSIRIS from 1976, in
`maintenance/docs/`:

- `Programarea-limbaje-asamblare-ASSIRIS_1976.pdf`: the scan. **The scan
  is the authority**;
- `Programarea-limbaje-asamblare-ASSIRIS_1976.txt`: the text recognised
  from it. Use it to search, but do not take a table, a formula, or a bit
  pattern from it; the recognition damaged most of them. Check them in the
  scan.

Rules:

- Do not modify these two files.
- Cite the **printed** page number (`p. 149`), not that of the PDF. Up to
  the printed page 224, the PDF page is the printed page plus 1.
- The printed pages 225 to 256 are missing from both files (the rest of
  the floating point, the input/output instructions, and the beginning
  of chapter 4), and the pages 257 to 288 are present twice.
- **Never invent the behaviour of the machine.** When the book is silent,
  ambiguous, or contradicts itself, either stop the simulated program
  with `Stop::undocumented`, or, when a choice is unavoidable, name the
  choice in `include/felix/assumptions.h`, with its evidence.
- The book has mistakes. When the simulator and a printed result
  disagree, check the scan first. If the printed value is wrong, keep
  the test, with the correct value, and say in a comment what is printed
  and why it is wrong. Never change the simulator only to match one
  printed value that contradicts the rules of the book.
- Do not complete the book with facts about similar machines (IRIS 50,
  Sigma 7, IBM 360) without telling the user, and naming the source.

## Facts that are easy to get wrong

- Bit 0 is the **most** significant bit, and the memory is big-endian.
- The flags are always written in the order `Z S D C`. In the tables of
  the book, and in the tests, `N` means unchanged.
- After a subtraction or a comparison, `C` is the borrow, the opposite of
  the carry.
- A mask bit equal to 0 **enables** the overflow trap.
- An operand address below 64 is a register byte; the address of a
  branch, or of the target of `EXU`, is always in memory.
- An indexed instruction uses the field `Q` for the index register, so
  its working register, mask, or count is 0.
- After a trap, `P` remains at the instruction that caused it (p. 259).
- `S'...'` is hexadecimal, like `X'...'` (p. 37), not a signed decimal.
- The sign of a constant `I`, `FX`, `FS`, or `FL` is inside the
  apostrophes, before the digits; that of `D` is before or after them.
- The identifiers are local to a section, except for those of a dummy
  section, and for the names of the control sections (p. 70 to 77).

## Repository layout

- `include/felix/` - the public headers: `storage.h` (the memory and the
  registers), `instruction.h` (the instruction word and the table of the
  operation codes), `cpu.h` (the status, the execution, and the trace),
  `assembler.h` (from the source text to an object), `loader.h` (from an
  object to the memory), and `assumptions.h` (the choices that the book
  does not settle)
- `src/` - the definitions, compiled into `libfelix.a`; `cpu-strings.cpp`
  and `cpu-decimal.cpp` have the instructions on strings and on decimal
  numbers, and `cpu.cpp` the others; the headers in this folder
  (`constants.h`, `cpu-support.h`, `ebcdic.h`, and `source-text.h`) are
  private
- `tests/` - the tests; see "Tests"
- `tools/assiris.cpp` - the command line of the assembler; it writes a file
  for `felix-hex`
- `tools/felix-hex.cpp` - runs a program written as hexadecimal words
- `examples/` - programs for `felix-hex`, and their sources (`.asm`);
  `README.md` shows `sum.hex` and `sum.asm`, so change them together
- `examples/book/` - the examples of the book, one file for each, named by
  the printed page (`p126-save-registers.hex`); the expected results are in
  their comments, in the notation described in `tests/check-example.awk`.
  Each has a source with the same name and the extension `.asm`; its words,
  assembled with `-a`, must be those of the `.hex` file
  (`tests/compare-words.awk`). Never write a `.hex` file with the assembler,
  since it verifies the assembler
- `README.md` - how to use the project; it is written by hand
- `maintenance/docs/` - the book, and the documents of the project;
  `IMPLEMENTATION.md` explains the sources, the assumptions, and the
  design
- `maintenance/config/` - `top-templates.json`, the configuration of the
  generator of the common files, maintained by the user; the other files
  are generated
- `maintenance/scripts/` - generated, except for `making-of/`
- `maintenance/scripts/making-of/` - the scripts used while the project was
  written, kept only as a record; do not maintain them, and do not run them
  on the project, since some of them edit it. The script to use for the
  alterations is `tests/alterations.py`
- `Makefile` - the build
- `package.json` - the dependencies and the maintenance scripts
- `xpacks/` - installed by `xpm`; do not edit. Only
  `xpacks/@micro-os-plus/micro-test-plus/` is included in the Git
  repository, so that the project can be built without `xpm`
  (`includeMicroTestPlus` in `top-templates.json`)
- `build/` - generated

## Build

The build uses `make` and `g++`; there is no CMake, no meson, and no
xcdl.

**Always compile with `g++`**, in the `Makefile`, in the probes, and in
any other command, never with `clang++` or `c++`. On macOS `g++` is Apple
clang; this is known and accepted, so do not install GCC, and name the
real compiler (`g++ --version`) when reporting results.

```sh
xpm install     # clang-format, and to update µTest++ (already included)
make            # the library, the tests, assiris, and felix-hex
make test       # build and run the tests and the examples
make examples   # run only the examples, and compare their results
make check      # the same, with the address and UB sanitizers
tests/alterations.py results            # do the examples detect wrong results?
tests/alterations.py code src/trace.cpp # do the tests detect wrong code?
```

The build must have no warnings (`-Wall -Wextra -Wpedantic -Wshadow
-Wconversion`).

`make` on macOS compares the time stamps in seconds: a script that
changes a source and builds in a loop must remove the object files
itself, or it runs the previous build.

The binary tools, such as `clang-format`, are in `xpacks/.bin/`, and the
JavaScript tools in `node_modules/.bin/`. The compiler is the `g++` of the
system, not the `clang` from `xpacks/.bin/`.

## Tests

After any change of the code, run `make test`; after a change in `src/` or
in `include/`, also `make check`.

The tests use **µTest++** (`@micro-os-plus/micro-test-plus`, included in
`xpacks/`). Follow `.github/skills/micro-test-plus-tests/SKILL.md`.

There is one file for each topic (`tests/binary.cpp`,
`tests/branches.cpp`, and so on); the shared helpers are in
`tests/support.h`, and those for the assembler in
`tests/assembler-support.h`. `tests/main.cpp` also fails when an implemented
instruction is not executed by any test.

- Every new instruction needs the examples of the book for it, and tests
  for the rules that the examples do not cover (the odd registers, the
  indexed form, the addresses below 64, the overflow, and the traps).
- When a new instruction makes other examples of the book executable, add
  them to `examples/book/` too; say in the first comment what is not in the
  book, and what is a misprint.
- The expected values come from the book, or from an independent formula,
  never from the output of the simulator.
- After adding a part of the simulator, run `tests/alterations.py code` for
  its sources (it needs Python 3, and minutes, not seconds), and add tests
  for the changes that are not detected, unless they have no effect.

## Code

The code follows the rules in this section and in the next ones ("Code
Style", "Includes Order", "Compiler Pragmas", and "Documentation"), and
those of the skills. Specific to this project:

- The code is in `namespace felix`, and the header guards have the form
  `FELIX_CPU_H_`.
- The simulated machine uses `std::uint32_t` and `std::uint64_t`, with
  explicit masks; a signed operation is done in a wider signed type, so
  that the overflow of the simulated machine is never an undefined
  behaviour of the host.
- The operation codes (`Op::LD4`) and the flags (`flag::Z`) keep the names
  of the book, in upper case; this is an exception to `snake_case`.
- The program runs on a desktop: the heap, the standard containers, and
  the exceptions are allowed.
- The library does not print and does not exit; it returns a
  `StepResult`, and the programs in `tools/` decide what to show.

The code of step 1 (`storage`, `instruction`, `cpu`, `trace`,
`assumptions.h`, and `felix-hex`) was written before these rules were
added, and does not yet follow all of them: it uses `#pragma once`, and it
has no licence headers. Its layout is already in the GNU format, and its
comments are in the Doxygen form. Use the rules for new files. Do not
convert an existing file as part of another change; the conversion is a
separate task.

The tests already follow the rules for the format and the licence
headers.

`clang-format` is in `xpacks/.bin/`, and its configuration in
`maintenance/config/.clang-format`. The `xpm` action covers `include/`,
`src/`, `tests/`, and `tools/`:

```sh
xpm run clang-format
```

## Code Style

- Follow the GNU format, as defined in `maintenance/config/.clang-format`.
- Use consistent naming conventions; for C and C++, the naming
  convention is snake_case, with the exception given under "Code".
- For C++, write nested namespaces on the same line (for example
  `namespace felix::tests`).

## Includes Order

- Project-specific headers.
- µOS++ headers (in the tests, those of µTest++).
- Third-party library headers.
- Standard library headers.
- Use alphabetical order within each group.
- Separate each group with a blank line.
- Enclose the whole group of includes between separator lines.

## Compiler Pragmas

When needed to silence warnings, use separate groups of pragmas for
each compiler.

Always use `__GNUC__` guards, and, if necessary, `__clang__` guards to apply
compiler-specific pragmas. Clang also defines `__GNUC__`, and warns about
the warning options it does not know, so the pragmas of the options known
only to Clang go in a `defined(__clang__)` branch, and those known only to
GCC in an `#elif defined(__GNUC__)` branch that follows it, not in a plain
`#else`, which would also apply to any other compiler. Comment each
condition with the compilers that it matches, as in the example.

```c++
#if defined(__GNUC__) // Both GCC and Clang, since Clang defines it too.
#pragma GCC diagnostic ignored "-Waggregate-return"
#endif // defined(__GNUC__)

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
#pragma clang diagnostic ignored "-Wc++98-compat-pedantic"
#elif defined(__GNUC__) // GCC only, since Clang is handled above.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#endif // defined(__clang__)
```

Enclose the whole group of pragmas between separator lines.

## Documentation

When a skill refers to the "Documentation" section of `CLAUDE.md`, it means
this one.

- Add comprehensive documentation comments accepted by Doxygen.
- Document all classes, member functions, data members, parameters, and
  return types.
- The declarations should be in the headers, the definitions in the `src`
  folder, and the inline definitions at the end of the header that
  declares them (or in a `*-inlines.h` header, when several headers share
  them).
- Add @details sections to all declarations and definitions.
- The @brief and @details sections are displayed sequentially, so ensure the
  @details section expands on the @brief without repeating it. The @brief
  should be a concise summary of the member's purpose, whilst the @details
  should provide a more in-depth explanation, including any relevant
  information about the implementation, usage, or edge cases.
- Document private and protected members as well.
- Keep the line length below 80 characters.
- If the code already includes documentation, review and possibly
  improve it.

## Git

The remote `origin` is the public GitHub repository
<https://github.com/micro-os-plus/rassiris-plus>, and the branch is
`master`.
