p='README.md'; s=open(p).read()
def r(a,b):
    global s
    assert s.count(a)==1,(a[:60],s.count(a)); s=s.replace(a,b)
i=s.index("There is **no assembler yet**"); j=s.index("## Requirements")
s=s[:i]+'''The assembler accepts the instructions, the constants, and the directives
of the first three chapters of the book. It does not accept the
macro-instructions, and does not link several modules or segments; see
"What the assembler does not do".

These parts are also missing: the execution of the string, decimal, and
floating point instructions, the input/output, and the monitor calls.

'''+s[j:]
r('''```sh
make build/felix-hex
```''','''```sh
make build/felix-hex build/assiris
```''')
i=s.index("| Command      | Effect"); j=s.index("## Run a program")
s=s[:i]+'''| Command         | Effect                                                 |
| --------------- | ------------------------------------------------------ |
| `make`          | builds the library, the tests, `assiris`, and `felix-hex` |
| `make test`     | runs the tests and the examples                        |
| `make examples` | runs only the examples, and compares their results     |
| `make check`    | the same as `make test`, with the address and undefined behaviour sanitizers |
| `make clean`    | removes the `build` folder                             |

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

'''+s[j:]
r('''The other examples of the book need parts that are not implemented yet:
the assembler, the monitor calls, and the string, decimal, analysis,
status, and floating point instructions.
''','''Each example also has its source in ASSIRIS, with the extension `.asm`.
`make examples` assembles it, and compares the words with those of the
`.hex` file, which were made without the assembler. The initial values of
the registers are only in the `.hex` file; in the source, they are
comments.

The other examples of the book need parts that are not implemented yet:
the monitor calls, and the string, decimal, analysis, status, and floating
point instructions.
''')
r("has 72 examples of the book, from the printed\npages 101 to 192","has 73 examples of the book, from the printed\npages 51 and 101 to 192")
r("## Run a program\n","## Run a program\n\n`felix-hex` executes a program written as hexadecimal words, by `assiris`\nor by hand.\n")
r("Run it with:\n","Run it with:\n")
r('''## Use the library
''','''## Use the library
''')
r('''It prints the trace of the two instructions, and `R1 = 14`.
''','''It prints the trace of the two instructions, and `R1 = 14`.

The assembler is in the same library:

```c++
#include "felix/assembler.h"
#include "felix/loader.h"

#include <iostream>

int
main ()
{
  const auto object
      = felix::assembler::assemble (" CSECT\\n"
                                    " LD4,1 L(5)\\n"
                                    " MP2,0 L(3)\\n"
                                    " END\\n");
  std::cout << object.listing;

  felix::Cpu cpu;
  const auto program = felix::load (object, cpu);
  if (program.message.empty ())
    cpu.run (program.end);
  std::cout << cpu.storage.reg (1) << "\\n";
}
```
''')
open(p,'w').write(s)
