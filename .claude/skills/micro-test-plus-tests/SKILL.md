---
name: micro-test-plus-tests
description: 'Write new tests with the µTest++ framework (micro-test-plus) for the Felix C-256 simulator: one or more static suites per source file, the expected values taken from the ASSIRIS book, the page of the book cited in each test. Use when the user asks to add, write, or create a unit test, a test case, a test suite, or a regression test, to test an instruction of the simulated machine, or to comment the tests and verify the comments against the book and the code.'
argument-hint: 'What to test (an instruction, a page of the book, a rule, or a test file)'
---

# Tests with µTest++ — Felix C-256 Simulator

This skill is owned by the project; it is not generated. It was adapted
from the skill of the µOS++ IIIe Suite, and is based on the µTest++
User's Guide
(<https://micro-os-plus.github.io/micro-test-plus-xpack/docs/user/>).

Read first `.claude/project.md` ("The source of truth", "Facts that are
easy to get wrong", and "Tests").

## Before Starting

1. Read `tests/support.h`, and use its helpers. The files in
   `tests/deprecated/` are the tests before the migration to µTest++;
   they are not built, and are not a model.
2. Read, in this folder, `references/checks.md`, before writing the
   checks.
3. Open the pages of the **scan** that describe what is tested. The
   recognised text,
   `maintenance/docs/Programarea-limbaje-asamblare-ASSIRIS_1976.txt`, is
   only for searching.

µTest++ is installed by `xpm install` in
`xpacks/@micro-os-plus/micro-test-plus`. Do not edit it, and do not
install it in another way; if the folder is missing, ask the user.

## Where the Expected Values Come From

The purpose of the tests is to show that the simulator behaves like the
machine, and the only evidence is the book. In this order:

1. a printed result of the book (a worked example, a figure, or a flag
   table);
2. a rule stated by the book, applied by hand or with an independent
   formula, for example the true sum computed in a wider signed type;
3. nothing else. **Never copy the output of the simulator into a test**;
   such a test can only confirm the present behaviour.

When the simulator and a printed result disagree, follow "The source of
truth" in `.claude/project.md`, and tell the user.

A rule that comes from `include/felix/assumptions.h` is tested too, with
a comment that says that it is an assumption, not a fact of the book.

## Structure

- **No top suite.** Do not call `add_top_suite()`, and do not write test
  cases in `main()`.
- **Static suites.** Each test file defines its suites as
  `static mt::static_suite` objects, which register themselves with the
  runner. No list of suites is kept anywhere.
- **Several files.** Split the tests by the group of instructions or by
  the feature. The programs of the book that use many instructions go in
  a file of their own.

| Item           | Convention                                    | Example                    |
| -------------- | --------------------------------------------- | -------------------------- |
| file           | the topic, in lower case, with hyphens        | `tests/binary.cpp`         |
| suite name     | the topic, then `-` and the sub-topic, unique | `Binary - division`        |
| suite object   | `ts_` and the topic                           | `ts_division`              |
| suite function | `check_` and the topic                        | `check_division`           |
| test case name | the instruction or the scenario, and the page | `SRL4 p. 160`              |
| shared helpers | `tests/support.h` and `tests/support.cpp`     | `step()`                   |

A practical size is up to about ten test cases for a suite, and up to
about 400 lines for a file; beyond this, split by topic.

The suites run sorted by name, not in the order of the files, and must
not depend on each other.

## Files

This is a reduced example, compiled without warnings, and run, with
µTest++ 6.0.1; the real files have more helpers, such as `run_one()`,
`run_all()`, and `expect_hex()`. Each file also starts with the licence
header.

The shared header, `tests/support.h`:

```c++
#ifndef FELIX_TESTS_SUPPORT_H_
#define FELIX_TESTS_SUPPORT_H_

#include "felix/cpu.h"

#include <micro-os-plus/micro-test-plus.h>

namespace mt = micro_os_plus::micro_test_plus;

extern mt::runner tr;

namespace felix::tests
{
  inline constexpr std::uint32_t program = 0x1000;

  // Executes one word, and checks the flags, written as in the book.
  void
  step (mt::test_case& t, Cpu& cpu, std::uint32_t word, const char* flags,
        const mt::reflection::source_location& sl
        = mt::reflection::source_location::current ());
} // namespace felix::tests

#endif // FELIX_TESTS_SUPPORT_H_
```

The helper, in `tests/support.cpp`. It passes `sl` to the checks, so that
a failure is reported at the line of the caller:

```c++
void
step (mt::test_case& t, Cpu& cpu, std::uint32_t word, const char* flags,
      const mt::reflection::source_location& sl)
{
  std::string expected{ flags };
  const std::string before = flags_to_string (cpu.flags ());
  for (std::size_t i = 0; i < expected.size (); ++i)
    if (expected[i] == 'N')
      expected[i] = before[i];

  cpu.storage.write (program, 4, word);
  cpu.set_p (program);
  const StepResult result = cpu.step ();
  t.require (result.completed (), sl) << result.message;
  t.expect (mt::eq (flags_to_string (cpu.flags ()), expected), sl)
      << "ZSDC after " << to_string (Instruction::decode (word));
}
```

`tests/main.cpp`:

```c++
#include "support.h"

mt::runner tr;

int
main (int argc, char* argv[])
{
  tr.initialise (argc, argv);

  return tr.run_suites ();
}
```

A test file:

```c++
#include "support.h"

using namespace felix::tests;

namespace
{
  void
  check_logic (mt::suite& ts)
  {
    // p. 160, SRL4,0 3: the logical right shift fills with zeros, and does
    // not change D and C.
    ts.test ("SRL4 p. 160", [] (mt::test_case& t)
      {
        felix::Cpu cpu;
        cpu.storage.set_reg (0, 0xD8F8B147);
        step (t, cpu, 0x00210403, "00NN");
        t.expect (mt::eq (cpu.storage.reg (0), 0x1B1F1628U)) << "R0";
      });
  }
} // namespace

static mt::static_suite ts_logic{ "Logic - shifts", tr, check_logic };
```

## Writing the Test Cases

- One scenario for each test case, with its own `felix::Cpu`, since it
  may run alone (`--filter`).
- Make the checks on the parameter of the innermost test case.
- Use a comparator (`mt::eq (actual, expected)`), not `==`, so that a
  failure reports the values. Put the actual value first.
- The integers are reported in decimal; for the registers, the memory,
  and the addresses use `expect_hex()`, with the name of the register or
  of the address as the message.
- The message says what is checked (`"the exact product"`); it does not
  repeat the expression.
- Keep a loop with hundreds of checks in one test case; one test case for
  each combination makes the report unusable.
- `expect()` continues after a failure, `require()` stops the test case.
  Use `require()` for a step that must complete before the state is
  checked.
- For the same test with a few values, use `ts.test_each()`.
- Keep only `ts.test()` calls in the suite function; its code also runs
  for `--list-tests`.

### What to Cover for Each Instruction

- the examples of the book, with the value and the four flags;
- each row of its flag table, including the flags that remain unchanged:
  start once with these flags set, and once with them cleared;
- the part of the register that must not change;
- the odd register, when the instruction uses a pair;
- the indexed form, when it changes the meaning of `Q`;
- an operand address below 64, and an unaligned address;
- the overflow, with the mask `DB` equal to 0 (it traps, and `P` stays at
  the instruction) and to 1 (it does not);
- what the book does not define: `Stop::undocumented`.

## Comments

Put a comment before each test case, with the page of the book and the
rule that is tested, and what is not evident from the code. When the
printed result is wrong, say what is printed, and why it is wrong.

A wrong comment is worse than none. Before reporting the work, check that
the cited page says what the comment claims, that the values of the
comment are those of the code, and that the test reaches the case that it
describes. Say which statements could not be verified.

## Building and Running

A test file must be linked as an object file. **Do not put the tests in a
static library**: the linker drops the files that nothing refers to, and
their suites silently do not run. (The library of the simulator,
`libfelix.a`, is not affected.)

Every file, those of µTest++ included, must be compiled with
`-DMICRO_OS_PLUS_MICRO_TEST_PLUS_ENABLED`; without it the header is empty.
Compile with `g++`, and use `-isystem` for the headers of µTest++, so that
the warning options of the project apply only to its own code. The sources
are all the `.cpp` files in `src/` of the package.

```sh
make test
build/felix-tests --list-tests
build/felix-tests --reporter=human --verbose
build/felix-tests --filter='Logic*' --filter='SRL4*'
```

The first `--filter` selects the suites, the second one the test cases.
The exit code is 0 if all the checks passed, 1 if one failed or if there
are no suites, and 2 if nothing was selected.

Before reporting the work as done:

1. `--list-tests` shows all the new suites and test cases.
2. `make test` and `make check` pass, and the build has no warnings.
3. Each new suite also passes alone, with `--filter`.
4. The new tests can fail: change the rule in `src/`, in a copy of the
   project in the scratchpad folder, see the failure, and say which
   changes were not detected.
