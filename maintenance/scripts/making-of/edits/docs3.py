import re
def edit(p,L):
    s=open(p).read()
    for a,b in L:
        assert s.count(a)==1,(p,s.count(a),a[:70]); s=s.replace(a,b)
    open(p,'w').write(s)
edit('maintenance/docs/IMPLEMENTATION.md',[
("""simulator implements it. It describes step 1 of the project: the
processor core, without an assembler, input/output, or a monitor.
""","""simulator implements it. It describes the steps 1 to 3 of the project: the
processor, without the floating point and the input/output, and the
assembler. There is no monitor yet.
"""),
("- Of the 102 machine instructions, 58 are implemented.","- Of the 102 machine instructions, 83 are implemented."),
("""- 13 questions, five about the machine and eight about the assembler,
""","""- 23 questions, 15 about the machine and eight about the assembler,
"""),
("**Two mistakes were made, and corrected, during the work:**","**Three mistakes were made, and corrected, during the work:**"),
("""  were read again in the scan. The tests now compare all the four flags,
  always.
""","""  were read again in the scan. The tests now compare all the four flags,
  always.
- The figure of p. 172, with the string `A B C D`, was first read as two
  bytes, in hexadecimal; it shows 4 characters. The simulator was right,
  but the test had a length and results that are not in the book. This was
  noticed when the example was written as a program.
"""),
("""| 162      | `SRL2,0 12`                   | `SRL2,0 13`      | a remainder of 3 bits, in a halfword of 16                               |
""","""| 162      | `SRL2,0 12`                   | `SRL2,0 13`      | a remainder of 3 bits, in a halfword of 16                               |
| 178      | after `TRTL` and `TRTR`, "the general register R+1" | `R1` | the string is always in `R0` and `R1` (p. 179)                       |
| 200      | `CONV`: `R6` has the address of the number | the address minus 1 | `IC2,1 R6+2` increments it before the first character is read      |
| 201      | `CONV`: `BCT,15 *R8`, "sign: F (+)" | unclear          | it branches for the signs B and D too, so a negative number is never complemented |
| 205      | the drawing of `UNPK`: the digit before the last one is `F0` | `F9` | the packed number is 0341799                               |
| 218      | `ADD;0,2`                     | `ADD,0,2`        | a misprint                                                               |
| 303      | example 2: `TABEL` starts with 1 | with 0        | the table is indexed with the digits from 0 to F                         |
| 302      | example 2: `STM,8 REG8`, and then `BAL,8 BLANC` | `R8` loaded before `STM` | `BLANC` restores `R8` from `REG8`, so it would return to an older address |
| 308      | `LD4I,2 2` before `CPSR,0`    | `LD4I,1 2`       | the length must be in `R1`                                               |
| 318      | `IDENT TEXT *'3BBA*A12'`      | without the first asterisk | the program uses the length 8                                  |
| 321      | `LD41,1 1`                    | `LD4I,1 1`       | a misprint                                                               |
| 322      | the comment `M2=4`            | unclear          | the parameters have M1, and the word `X'080EFF40'` has M4 = 0            |
| 323      | `COMAN`: `X'0805FF0B'`        | `X'0804FF0B'`    | 0B is the code of STOP before the translation, but the bit H asks for the test after it |
| 324      | `TRAD`: 31 characters in the first line, and 33 in the last one | 32 in each | with a `$` added before the 3, and one removed at the end, all the codes have an odd number of bits 1 |
"""),
("""result `Stop::undocumented`. This happens for:
""","""result `Stop::undocumented`. In the core, this happens for:
"""),
("""- a chain of `EXU` that does not end.

""","""- a chain of `EXU` that does not end;
- `LPS`, `LPK`, and `WT`, which are privileged, and need parts of the status
  that the book does not describe.

For the strings, the analysis, and the decimal numbers, it happens for:

- a string, `PACK`, or `UNPK` with an odd register (the book says that the
  result cannot be predicted);
- a string whose length has a left half that is not 0;
- the comparison, or the test, of an empty string;
- `TRTL` and `TRTR` with the register 1, or with the parameters below 64;
- `ANALN` and `ANALD` of an undefined code; `ANALN` of a decimal
  instruction, and `ANALD` of another one, or of `SHD`;
- a decimal instruction with a direct address and an index;
- a digit or a sign that is not valid;
- a decimal number that passes over the end of the memory;
- `MPD` with one zero less than required before the multiplicand, when the
  product still fits;
- `SHD` of a number in the registers, or that removes all the digits of a
  number that is not 0, since it is not clear if `Z` is then 1.

"""),
("""The choices of the assembler:

""","""The choices for the instructions of step 3:

| Name | Choice                                                              | Evidence                                                                                                   | Confidence |
| ---- | ------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------- | ---------- |
| A14  | after a whole string, without a stop by the test, `TRTL` and `TRTR` leave `Z` and `C` from the last character | the programs of p. 321 and 322 test `Z` in this case; figure 3.52 leaves the places blank | high |
| A15  | an address below 64 in the middle of a string leaves the registers as during the execution | figures 3.46 to 3.50 show this state, but not that it remains                    | medium     |
| A16  | `PACK` ignores the zones, except for the sign                        | the program of p. 51, which simulates it                                                                   | medium     |
| A17  | the loss of zeros at the left is not a decimal overflow              | the text of p. 205, and the programs of p. 218 and 219                                                     | high       |
| A18  | a crossed zero in the tables of the decimal flags means "any value", so `S` is also the sign of a null result, except for `ADD`, `SBD`, and `CPD` | the tables have both forms of the zero; on p. 212 and 213 the sign exists also for a null result | medium |
| A19  | the decimal operands are read before the result is written           | the program of p. 220 packs numbers over themselves                                                        | high       |
| A20  | a decimal instruction with a zone below 64 leaves the flags unchanged | the book says only that it stops (p. 203, 206)                                                            | medium     |
| A21  | `LDDA` clears the bits that it does not load                         | `ANALD` does it (p. 169)                                                                                   | medium     |
| A22  | `ANALN` and `ANALD` with an odd register leave the flags unchanged   | the book gives only the registers (p. 168)                                                                 | low        |
| A23  | the signs of the results are always C and D                          | p. 202; the program of p. 51 keeps the sign F                                                              | medium     |

The choices of the assembler:

"""),
("A1, A2, A4, and A5 are constants there; A3 is only described, since it is\npart of the structure of the code. The choices of the assembler are also\nonly described.",
 "A1, A2, A4, and A5 are constants there; the others are only described,\nsince they are part of the structure of the code."),
("""## 7. How the simulator is implemented
""","""### 6.6 Strings of characters

A pair of registers defines a string: the address in `R`, and the length
in the right half of `R+1`. The instructions exist in pairs: the one that
ends with `L` goes to the left, from the address of the last character, and
the one that ends with `R` goes to the right.

At the end, the registers are ready for the string that follows. After
`MVSR` the two registers have the addresses after the source and after the
destination, so the length must be loaded again for the next transfer.
After `CPSR`, `R` advances with the whole length, even if a difference was
found earlier, and `R+1` has the number of equal characters.

`TRTL` and `TRTR` can replace each character with the one from a table, and
can stop at a character that is equal to, or less than, a given one. The
word of parameters chooses what is compared, whether the condition is
reversed, whether the last character is included, and what the registers
contain at the end.

### 6.7 Decimal numbers

A packed number has two digits in a byte, and the sign in the last half of
a byte: `0341799C` is +341799. A zoned number has one digit in a byte:
`F1F2D3` is -123. A packed number has at most 16 bytes, so 31 digits.

A decimal instruction has two operands in the memory. The second one is
defined by a register, with the length in the bits 4 to 7, and the address
in the bits 14 to 31; `LDDA` prepares it. The length of the first one is
in the field `Q`, in the place of the register, and therefore the second
one is always described by `R0`. When the address is indirect, the length
is in the last indirect word, and `Q` is again a register.

The digits that do not fit are lost, and this is an overflow, with its own
mask, `DD`. `MPD` and `DVD` are the exceptions: they verify the lengths
first, and in the case of an overflow they do not change the operand.

## 7. How the simulator is implemented
"""),
("""| `src/trace.cpp`               | the text of one executed step                    |
""","""| `src/cpu.cpp`                 | the steps, the addressing, and the other instructions |
| `src/cpu-strings.cpp`         | the instructions on strings                      |
| `src/cpu-decimal.cpp`         | the decimal instructions                         |
| `src/trace.cpp`               | the text of one executed step                    |
"""),
("""**The trace.** When""","""**Strings.** The characters are processed one by one, in the direction of
the instruction, so the strings that overlap need no special code. An address is always cut to 18 bits, and tested for
the registers before each character.

**Decimal numbers.** A number is converted to an unsigned integer of 128
bits and a separate sign, which holds the 31 digits and the sum of two such
numbers. For a product, the number of digits is verified before the
multiplication, so it always fits. The sign is separate because the machine
distinguishes -0 from +0.

**The trace.** When"""),
("""collects them, so the instructions contain no code for the trace.
""","""collects them, so the instructions contain no code for the trace. The
bytes of a string are shown as one value, of at most 32 bytes.
"""),
("""The 73 files `examples/book/*.hex` are the examples of the book that the
core can execute""","""The 107 files `examples/book/*.hex` are the examples of the book that the
simulator can execute"""),
("""the instruction `PACK`.

""","""the instruction `PACK`.

The programs of the last chapter use macro-instructions for the files. Parts
of seven of them were included without these, or with a few instructions in
their place; the comments say what was left out. They proved useful: the
program of p. 321 is the evidence for the assumption A14, and the mistake of
p. 302 was found only when the program was executed.

"""),
("| `make examples`                                 | 74 programs (73 of the book, and `sum.hex`), 74 sources, 0 failed |",
 "| `make examples`                                 | 108 programs (107 of the book, and `sum.hex`), 108 sources, 0 failed |"),
("| 0 of 58                         |","| 0 of 83                         |"),
("| `make test`                                     | 142 test cases, 7062 checks, 0 failed |","| `make test`                                     | @TESTS@, 0 failed |"),
("""| deliberate faults detected in the core          | 37 of 37                          |
| altered results of the examples detected        | 405 of 406                        |
""","""| deliberate faults detected in the core          | 37 of 37                          |
| altered places of step 3 detected               | @MUT@                    |
| altered results of the examples detected        | 627 of 636                        |
"""),
("""before `LD4I`, so "unchanged" and "1" are the same result. This check was
made before the example of p. 51 was added.
""","""before `LD4I`, so "unchanged" and "1" are the same result. The other 8,
in the examples of step 3, have the same explanation. The example of p. 51
was not checked in this way.
"""),
("""The one that
was not detected is not an error: on p. 125""","""The one that
was not detected in the first examples is not an error: on p. 125"""),
("| 3    | string, decimal, analysis, and status instructions | the complete status word is not described                                   |\n",
 "| 3    | the privileged instructions `LPS`, `LPK`, and `WT` | the complete status word is not described                                   |\n"),
("""The longer programs of the book cannot be executed yet, because they use
macro-instructions, for the files and for the end of the program.
""","""The longer programs of the book cannot be executed completely yet, because
they use macro-instructions, for the files and for the end of the program.
"""),
("""The code of the core does not yet follow all the style rules""","""The code of step 1 does not yet follow all the style rules"""),
("""Doxygen comments. The assembler and the loader follow them,""","""Doxygen comments. The assembler, the loader, and the instructions on
strings and on decimal numbers follow them,"""),
])
edit('README.md',[
("""registers, the addressing, the traps, and 58 of the 102 machine
instructions (loads and stores, binary arithmetic, logic, shifts, and
branches).
""","""registers, the addressing, the traps, and 83 of the 102 machine
instructions (loads and stores, binary and decimal arithmetic, logic,
shifts, branches, strings of characters, analysis, and status).
"""),
("""These parts are also missing: the execution of the string, decimal, and
floating point instructions, the input/output, and the monitor calls.
""","""These parts are also missing: the execution of the floating point, of the
input/output, and of the three privileged instructions, and the monitor
calls.
"""),
("""  of `R3`, starting with the byte 0;
""","""  of `R3`, starting with the byte 0. A string is shown up to 32 bytes;
"""),
("""| `DB=1`        | disable the trap for the binary overflow                     |
""","""| `DB=1`        | disable the trap for the binary overflow                     |
| `DD=1`        | disable the trap for the decimal overflow                    |
| `DS=1`, `DI=1` | the masks for the floating point, not used yet              |
"""),
("| `binary overflow`, `undefined operation code`,","| `binary overflow`, `decimal overflow`, `undefined operation code`,"),
("""The folder `examples/book/` has 73 examples of the book, from the printed
pages 51 and 101 to 192. The""","""The folder `examples/book/` has 107 examples of the book, from the printed
pages 51, 101 to 220, and 302 to 324. The"""),
("""| `;= R1=0000000F`      | a register""","""| `;` spaces `\\|` ...   | the continuation of the previous result, when the line is too long |
| `;= R1=0000000F`      | a register"""),
("""The other examples of the book need parts that are not implemented yet:
the monitor calls, and the string, decimal, analysis, status, and floating
point instructions.
""","""The programs of the last chapter of the book use macro-instructions, for
the files. Some of them are included without these; the first comment says
what was left out. The other examples need parts that are not implemented
yet: the monitor calls, the macro-instructions, and the floating point.
"""),
])
edit('.claude/project.md',[
("| 3    | string, decimal, analysis, and status instructions     | planned |","| 3    | string, decimal, analysis, and status instructions, without the privileged ones | done    |"),
("""- `src/` - the definitions, compiled into `libfelix.a`; the headers in this
  folder (`constants.h`, `ebcdic.h`, and `source-text.h`) are private
""","""- `src/` - the definitions, compiled into `libfelix.a`; `cpu-strings.cpp`
  and `cpu-decimal.cpp` have the instructions on strings and on decimal
  numbers, and `cpu.cpp` the others; the headers in this folder
  (`constants.h`, `cpu-support.h`, `ebcdic.h`, and `source-text.h`) are
  private
"""),
])
