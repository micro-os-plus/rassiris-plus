# RASSIRIS++: a simulator of the Felix C-256

A simulator, in C++20, of the **Felix C-256**, a Romanian mainframe of the
1970s, programmed in the assembly language **ASSIRIS**.

The simulator follows the book *Programarea în limbaje de asamblare
ASSIRIS* (1976). Where the book does not say what the machine does, the
simulated program stops with a message, instead of continuing with an
invented result.

## Status

The project is in an early stage, and is not yet ready for commercial use.

The core is complete: the memory, the registers, the addressing, the
traps, and 83 of the 102 machine instructions (loads and stores, binary
and decimal arithmetic, logic, shifts, branches, strings of characters,
analysis, and status).

The assembler accepts the instructions, the constants, and the directives
of the first three chapters of the book. It does not accept the
macro-instructions, and does not link several modules or segments; see
"What the assembler does not do".

These parts are also missing: the execution of the floating point, of the
input/output, and of the three privileged instructions, and the monitor
calls.

## Requirements

- a C++20 compiler, available as `g++` (on macOS, this is Apple clang);
- GNU `make`;

Optional

- [`xpm`](https://xpack.github.io/xpm/), only to install/update
  the test framework, µTest++.

The project was built and tested on macOS, with Apple clang 17, and on
Ubuntu 24.04 for arm64, with GCC 13.3.

## Get the sources

The project is hosted on GitHub, as
[micro-os-plus/rassiris-plus](https://github.com/micro-os-plus/rassiris-plus).
To clone it with `git` into a local folder, and enter this folder:

```sh
git clone https://github.com/micro-os-plus/rassiris-plus.git
cd rassiris-plus
```

To use another folder, add its path at the end of the `git clone` command.

All the commands in the next sections must be entered in the project
folder.

## Build

To build only the simulator, in the project folder:

```sh
make build/felix-hex build/assiris
```

To build everything, and run the tests:

```sh
make
make test
```

| Command         | Effect                                                 |
| --------------- | ------------------------------------------------------ |
| `make`          | builds the library, the tests, `assiris`, and `felix-hex` |
| `make test`     | runs the tests and the examples                        |
| `make examples` | runs only the examples, and compares their results     |
| `make check`    | the same as `make test`, with the address and undefined behaviour sanitizers |
| `make clean`    | removes the `build` folder                             |

The script `tests/alterations.py` verifies the tests themselves: it makes
deliberate mistakes in the sources, or in the expected results of the
examples, and shows those that nothing detects. It needs Python 3; its
first comment explains how to use it.

There are two programs: `assiris` assembles a source file, and `felix-hex`
executes the result.

## Assemble a program

`examples/sum.asm` adds the numbers from 5 down to 1:

```text
* Adds the numbers from 5 down to 1; the sum remains in R1.

         CSECT
         ORG         X'1000'
         LD4I,1      0                 R1 = 0, the sum
         LD4I,2      5                 R2 = 5, the number
LOOP     AD4,1       8                 R1 = R1 + R2; R2 is at address 8
         SB4I,2      1                 R2 = R2 - 1, sets the flag Z
         BNZ         LOOP              repeat while Z is 0
         END
```

Assemble it, with a listing, and run it:

```sh
build/assiris -l -a -o build/sum.hex examples/sum.asm
build/felix-hex build/sum.hex
```

The listing has the address, the content, the number of the line, and the
source:

```text
01008 011E0008              7  LOOP     AD4,1       8                 R1 = R1 + R2; R2 is at address 8
0100C 02260001              8           SB4I,2      1                 R2 = R2 - 1, sets the flag Z
01010 08341008              9           BNZ         LOOP              repeat while Z is 0
```

### Options of the assembler

```text
assiris [-l] [-a] [-b register] [-e identifier] [-o program.hex] source.asm
```

| Option           | Effect                                                 |
| ---------------- | ------------------------------------------------------ |
| `-o program.hex` | writes the program, loaded in the memory, for `felix-hex` |
| `-l`             | shows the listing                                      |
| `-a`             | absolute: the addresses in the source are those in the memory, and no base register is used |
| `-b register`    | the base register of the segment (default 14)          |
| `-e identifier`  | the execution ends when this address is reached (default: after the last instruction) |

The exit code is 0 for success, 1 when the source has errors or the
program cannot be loaded, and 2 when the command is not valid.

Without `-a`, the program is assembled as in the book: its addresses are
relative to the segment, and use the register 14 as a base. It is loaded
at the address 2000, with this address in `R14`, and the address of the
segment table in `R15`. With `-a`, the source must start with an `ORG`,
after the addresses of the registers.

### The source

A line has these zones, separated by blanks:

| Zone     | Usual column | Content                                            |
| -------- | ------------ | -------------------------------------------------- |
| label    | 1            | an identifier with 1 to 8 capital letters and digits |
| command  | 10           | the instruction or the directive, with its register after a comma |
| argument | 22           | the operand, without blanks                        |
| comment  | 40           | any text                                           |

- The label must start in the column 1; for the other zones, the columns
  are only a recommendation.
- A line with `*` in the column 1 is a comment.
- A `*` in the column 72 continues the statement on the next line, from
  the column 22. The columns 73 to 80 are ignored.
- With more than 15 blanks after the command, the argument is missing,
  and what follows is a comment.

An operand has the form `*Rb.D,Rx`: indirect addressing, the base
register, the displacement, and the index register. All the parts are
optional. A few examples:

| Statement              | Meaning                                              |
| ---------------------- | ---------------------------------------------------- |
| `LD4,1 A`              | load the word `A` in `R1`                            |
| `LD4,1 8`              | load `R2`, which is at the address 8, in `R1`        |
| `LD4,0 A,3`            | load the word at `A` + `R3` in `R0`                  |
| `LD4,1 L(10)`          | load a literal, stored by the assembler              |
| `LD4I,1 X'FF'`         | load the number itself                               |
| `BZ NEXT`              | jump if the result was 0                             |
| `A DATA,4,4 1,-2,B`    | words with numbers, and with the address of `B`      |
| `B RES,4 20`           | reserve 20 words                                     |
| `N EQU 5*4`            | give a value to an identifier                        |
| `T TEXT 'ABC'`         | characters, in EBCDIC                                |

The files `examples/book/*.asm` have many more.

The directives are `DATA`, `GEN`, `TEXT`, `TEXTC`, `COM`, `EQU`, `RES`,
`ORG`, `BOUND`, `CSECT`, `DSECT`, `DEF`, `REF`, `SEGREF`, `ENTREF`,
`USING`, `USD`, `GOTO`, `DO`, `FIN`, `END`, `TITLE`, `PAGE`, `SPACE`,
`LIST`, and `NLIST`. The source must have at least `CSECT` at the
beginning, and `END` at the end; the argument of `END` is the start
address.

### What the assembler does not do

- The macro-instructions (`OPEN`, `CALL`, and so on) are errors.
- `FETCHS` is an error, because there are no source libraries. `BSG` is an
  error, because the book does not give its operation code.
- Sections of several types (`CSECT D`, `CSECT C`), several segments, and
  external references are assembled, but `-o` refuses them, because there
  is no linkage editor.
- The listing has a format of this project; the book does not show one.

## Run a program

`felix-hex` executes a program written as hexadecimal words, by `assiris`
or by hand.

`examples/sum.hex` adds the numbers from 5 down to 1:

```text
@1000
012A0000    ; 1000        LD4I,1 0       R1 = 0, the sum
022A0005    ; 1004        LD4I,2 5       R2 = 5, the number
011E0008    ; 1008  LOOP  AD4,1  8       R1 = R1 + R2; R2 is at address 8
02260001    ; 100C        SB4I,2 1       R2 = R2 - 1, sets the flag Z
08341008    ; 1010        BCF,8  LOOP    repeat while Z is 0

;= R1=0000000F
```

Run it with:

```sh
build/felix-hex examples/sum.hex
```

The output is a trace, with one line for each instruction executed, and
then the final state; `R1` is 15, hexadecimal `F`:

```text
01000  LD4I,1 X'0000'           A=000000  ZSDC=0000  R1=00000000
01004  LD4I,2 X'0005'           A=000005  ZSDC=0000  R2=00000005
01008  AD4,1 X'0008'            A=000008  ZSDC=0000  R1=00000005
0100C  SB4I,2 X'0001'           A=000001  ZSDC=0000  R2=00000004
01010  BCF,8 X'1008'            A=001008  ZSDC=0000  -> 01008
...
17 instructions, reached the end
P=01014 ZSDC=1000
R0 =00000000  R1 =0000000F  R2 =00000000  R3 =00000000
...
```

A line of the trace has, in this order:

- the address of the instruction, and its text;
- `A`, the calculated address, or the operand of an immediate
  instruction;
- the flags after the instruction: zero, sign, overflow, and carry;
- the registers and the memory that were written. `R3[0:2]` means 2 bytes
  of `R3`, starting with the byte 0. A string is shown up to 32 bytes;
- `->` and an address, after a jump, or `STOP` and the reason.

### Options

```text
felix-hex [-q] [-m steps] program.hex
```

| Option     | Effect                                                      |
| ---------- | ----------------------------------------------------------- |
| `-q`       | shows only the final state, without the trace               |
| `-m steps` | stops after this number of instructions (default 1,000,000) |

The exit code is 0 when the program reaches its end, 1 when it stops
before, and 2 when the command or the file is not valid.

### The format of the program

All the numbers are hexadecimal. The items are separated by spaces or by
new lines, and a comment starts with `;`.

| Item          | Meaning                                                      |
| ------------- | ------------------------------------------------------------ |
| `@1000`       | store the next words from this address (default 1000)        |
| `012A0000`    | a word of 4 bytes, an instruction or data                    |
| `P=1000`      | where to start (default: the address of the first word)      |
| `END=1020`    | stop when this address is reached (default: after the last word) |
| `DB=1`        | disable the trap for the binary overflow                     |
| `DD=1`        | disable the trap for the decimal overflow                    |
| `DS=1`, `DI=1` | the masks for the floating point, not used yet              |

The addresses below 40 are the registers, with `R0` at 0, `R1` at 4, and
so on, so a program file can also set their initial values. The data
should be placed before the instructions, with `P=` to give the start:

```text
@8    00000005      ; R2 = 5
@1000 012A0000 011E0008
P=1000
```

### Why a program stops

| Message                                     | Meaning                                    |
| ------------------------------------------- | ------------------------------------------ |
| `reached the end`                           | normal end                                 |
| `step limit`                                | the limit of `-m`; possibly an endless loop |
| `binary overflow`, `decimal overflow`, `undefined operation code`, `more than 5 levels of indirect addressing` | the machine itself would trap |
| `... is not implemented in this version`    | an instruction planned for later           |
| `the book does not define ...`              | the behaviour of the machine is not known  |

`P` then remains at the instruction that caused the stop.

## The examples of the book

The folder `examples/book/` has 107 examples of the book, from the printed
pages 51, 101 to 220, and 302 to 324. The name of each file starts with
the page:

```sh
build/felix-hex examples/book/p187-sign-to-number.hex
```

The first comment of a file gives the page, what is not in the book (such
as the initial values, when the book does not print them), and the
misprints. The expected results are also comments, ignored by `felix-hex`
and compared by `make examples`:

| Notation              | Meaning                                              |
| --------------------- | ---------------------------------------------------- |
| `\| 01NN R0=FFFFFFFF` | after this instruction, the flags `Z S D C`, with `N` for unchanged, and what was written |
| `;` spaces `\|` ...   | the continuation of the previous result, when the line is too long |
| `;= R1=0000000F`      | a register at the end of the program                 |
| `;= 01800=80000064`   | a place in the memory at the end; it must have been written with this address and length |
| `;= STOP message`     | the program stops with this message                  |

A `.` in a value after `;=` is a digit that is not compared.

Each example also has its source in ASSIRIS, with the extension `.asm`.
`make examples` assembles it, and compares the words with those of the
`.hex` file, which were made without the assembler. The initial values of
the registers are only in the `.hex` file; in the source, they are
comments.

The programs of the last chapter of the book use macro-instructions, for
the files. Some of them are included without these; the first comment says
what was left out. The other examples need parts that are not implemented
yet: the monitor calls, the macro-instructions, and the floating point.

## Encode an instruction

An instruction is a word of 32 bits. Bit 0 is the **most** significant
one:

```text
 0   1..3   4..7   8   9..15   16..31
 I    B      Q     X     F       D
```

- `I`: indirect addressing;
- `B`: the base register minus 8, or 0 for none;
- `Q`: the working register, a mask, or a count; if `X` is 1, the index
  register;
- `F`: the operation code, listed in `include/felix/instruction.h`;
- `D`: the displacement, or the immediate operand.

For example, `LD4I,2 5` has the code `2A` and the register 2, so the word
is `022A0005`.

## Use the library

The simulator is also a library, `build/libfelix.a`, with the headers in
`include/felix/`:

```c++
#include "felix/cpu.h"

#include <iostream>

int
main ()
{
  felix::Cpu cpu;

  cpu.storage.write (0x1000, 4, 0x012A0007); // LD4I,1 7
  cpu.storage.write (0x1004, 4, 0x01210001); // SLL4,1 1
  cpu.set_p (0x1000);

  cpu.on_step = [] (const felix::StepRecord& record)
    { std::cout << to_string (record) << "\n"; };

  const auto run = cpu.run (0x1008);
  if (!run.reached_end)
    std::cout << "stopped: " << run.last.message << "\n";

  std::cout << "R1 = " << cpu.storage.reg (1) << "\n";
}
```

If this is saved as `example.cpp`, compile and run it with:

```sh
g++ -std=c++20 -Iinclude example.cpp build/libfelix.a -o example
./example
```

It prints the trace of the two instructions, and `R1 = 14`.

The assembler is in the same library:

```c++
#include "felix/assembler.h"
#include "felix/loader.h"

#include <iostream>

int
main ()
{
  const auto object
      = felix::assembler::assemble (" CSECT\n"
                                    " LD4,1 L(5)\n"
                                    " AD4,1 L(3)\n"
                                    " END\n");
  std::cout << object.listing;

  felix::Cpu cpu;
  const auto program = felix::load (object, cpu);
  if (program.message.empty ())
    cpu.run (program.end);
  std::cout << cpu.storage.reg (1) << "\n";
}
```

## More information

- [IMPLEMENTATION.md](maintenance/docs/IMPLEMENTATION.md): how the machine
  and the simulator work, the evidence from the book, the assumptions, and
  what is missing;
- [assumptions.h](include/felix/assumptions.h): the choices that the book
  does not settle.

## Licence

The code is released under the terms of the
[MIT License](https://opensource.org/licenses/mit), with all rights reserved to
[Liviu Ionescu](https://github.com/ilg-ul).
