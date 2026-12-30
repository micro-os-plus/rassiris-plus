# The Felix C-256 Simulator: Sources, Difficulties, and Implementation

This document explains where the knowledge about the machine comes from,
what was difficult in obtaining it, how the machine works, and how the
simulator implements it.

The project is built in seven steps. The first three are done, and are
described here: the core of the processor, the assembler, and the
instructions on strings, on decimal numbers, for analysis, and for the
status. The next one, planned for the future, is step 4, the monitor
calls. Section 9 lists what is missing.

The work described here, and this document, were done by Claude, an AI
assistant, under the direction of the owner of the project. "The book" is
*Programarea în limbaje de asamblare ASSIRIS* (1976), and the page
numbers are the printed ones.

## 1. Summary

- The book describes the machine well enough to simulate it: the
  addressing, the effect of each instruction, and the condition flags are
  given as rules, tables, and worked examples.
- Of the 102 machine instructions, 83 are implemented. Each of them is
  executed by at least one test.
- The assembler covers the language of chapters 1 to 3: the constants, the
  literals, the directives, the sections, and all the mnemonics of annex 1
  except `BSG`. The macro-instructions, and the linking of several
  modules, are not implemented.
- The results printed in the book are reproduced, except for a few that
  contradict the rules of the book, and are considered misprints
  (section 4).
- 23 questions, 15 about the machine and eight about the assembler,
  are not settled by the book. The choices made are listed in section 5,
  and are named in `include/felix/assumptions.h`.
- 32 printed pages, 225 to 256, are missing from the scan. They contain
  the rest of the floating point, all the input/output instructions, and
  the beginning of chapter 4, on the macro-instructions.
- The simulator was compared only with the book. No real machine, original
  program listing, or other simulator was available, so an error made by
  the book and not contradicted elsewhere in it would also be in the
  simulator.

## 2. How the information was obtained

There are two files in this folder:

| File                                            | Used for              |
| ----------------------------------------------- | --------------------- |
| `Programarea-limbaje-asamblare-ASSIRIS_1976.txt` | searching            |
| `Programarea-limbaje-asamblare-ASSIRIS_1976.pdf` | all the actual facts |

The work was done in this order:

1. **Reading the recognised text**, to learn the structure of the book,
   and to find what each chapter defines.
2. **Reading the scan** for everything that is a table, a figure, a
   formula, or a bit pattern. The pages were rendered as images, and the
   dense tables were enlarged and read in strips.
3. **Collecting the operation codes** from annex 1 (p. 326). The result
   was checked by counting: the book says on p. 97 that 102 of the 128
   possible codes are used, and that 26 are free, and the collected table
   has exactly 102. `CSV` (2E) is the one additional entry: it uses a
   free code, and is handled by the monitor, not by the machine.
4. **Writing a prototype in Python**, to find out whether the rules, as
   understood, reproduce the printed examples. Of 98 printed results, 96
   agreed. The other two were examined in the scan, and both are misprints
   (section 4).
5. **Writing the simulator in C++**, with the examples as tests, and with
   more tests for the rules that no example covers.

The prototype was also used to compare two interpretations of the
indirect word. With an address of 16 bits, as drawn in figure 3.2, one
more example fails; with 24 bits it does not (assumption A1).

The prototype, and the other scripts used while the project was written,
are kept in `maintenance/scripts/making-of/`.

## 3. The difficulties

**The recognised text is unreliable where it matters most.** The
sentences are mostly readable, but the flag tables, the formulas, and the
bit patterns are damaged. For example, the rule for the flag `S` on p. 110
is recognised as `S = s@ D` in one line, and as `S=$© D` in another. A
wrong digit in a flag table looks as credible as the right one, so
nothing of this kind was taken from the text.

**The page numbers do not match.** Up to the printed page 224, the page
of the PDF is the printed page plus 1. After it, the printed pages 257 to
288 appear, and later they appear again, whilst 225 to 256 do not appear
at all. Both groups have 32 pages, which suggests that one section was
bound twice, in place of another. If so, this copy never had the missing
pages, and only another copy of the book can provide them.

**The scan could not be displayed directly.** The usual tools for
converting a PDF to images were not installed, so small programs based on
the PDF library of macOS were written to extract the pages and the
enlarged strips. They are not part of the project.

**Some rules are spread over distant pages.** The address recorded by a
trap, for example, is on p. 259, more than 100 pages after the
description of the overflow. The fact that the target of `EXU` is always
in memory, even below 64, is in the description of that instruction
(p. 183), not in that of the addressing.

**Special cases are listed without their reason.** `LDS2` and `STS2` have
separate rules for an odd register. They all follow from one rule: the
mask is in the register `R | 1`, so an odd register is its own mask. The
simulator implements only this rule.

**The book is a programming manual, not a hardware reference.** It does
not describe the vectors of the traps, does not give the complete status
word, and refers to other manuals for the details. This does not affect
the core, but it limits the steps that follow.

**Three mistakes were made, and corrected, during the work:**

- The width of 24 bits for the indirect address was at first presented as
  a fact. It is an interpretation, and it is now recorded as such (A1).
- In the first version of the checks, a flag printed as `N` (unchanged)
  was accepted without being compared. Some instructions cleared flags
  that they should have kept, and this was not noticed until the tables
  were read again in the scan. The tests now compare all the four flags,
  always.
- The figure of p. 172, with the string `A B C D`, was first read as two
  bytes, in hexadecimal; it shows 4 characters. The simulator was right,
  but the test had a length and results that are not in the book. This was
  noticed when the example was written as a program.

## 4. The mistakes of the book

The mistakes that concern the machine come first, and those that concern
the assembly language follow. A printed value was considered wrong only
when it contradicts a rule that the book states, and that its other
examples confirm. The tests use the corrected values, and their comments
say what is printed.

| Page     | Printed                       | Correct          | Reason                                                                   |
| -------- | ----------------------------- | ---------------- | ------------------------------------------------------------------------ |
| 112      | the drawing of `LD1`: the register before and after | exchanged | the text and the other examples of `LD1`                       |
| 126      | the first `LAS` leaves `A1:8000064` | `80000064` | a word has 8 digits                                                    |
| 126      | `ST1,0 *12.16,1` leaves `A1:000FFFFFF` | `00FFFFFF` | a word has 8 digits; one byte is cleared                            |
| 126      | `LDC2,2 4*2` gives `0064`     | `8000`           | the complement of 8000 is 8000; the printed flags, 0011, agree with this |
| 135      | the drawing of `SBH2`: 67AC - 3F9E = `288E` | `280E` | the subtraction                                                    |
| 141      | the overflow condition of `DV2` | the reverse    | the quotient is too large when the dividend is the larger one; the sentence for `DVU2`, p. 144, is right |
| 146      | the drawing of `CP2`: the flags 0001 | 0011   | 34F5 - 8B17 = 43486 does not fit in a halfword, and p. 145 says that `D` is set |
| 149      | `LD4I,5 R5X2`                 | `LD4I,5 X2`      | `X2` is the label defined in the example                                 |
| 149, 150 | `CP2,0 2` gives `0101`        | `0001`           | `CP2,3 14` gives 0101, and `R3` is loaded just before, without being used |
| 152      | `DV4,0 OP2`                   | `DV4,0 OP1`      | the comment of the same line says that it divides by `OP1`               |
| 159      | figure 3.34, the flags after a logical shift: `S` = 0 for a result < 0, and 1 for > 0 | the labels exchanged | `S` is the bit 0 of the result, as in the examples and in all the other flag tables |
| 162      | `SRL2,0 12`                   | `SRL2,0 13`      | a remainder of 3 bits, in a halfword of 16                               |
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

For the assembly language:

| Page     | Printed                                   | Correct          | Reason                                                      |
| -------- | ----------------------------------------- | ---------------- | ----------------------------------------------------------- |
| 51       | figure 1.6, line 7: `SD1,0`               | `LD1,0`          | there is no `SD1`; the comment of the line says that a character is loaded |
| 55       | `C'T,'X'E'`                               | `C'T',X'E'`      | the printed result has the two bytes E3 and 0E              |
| 57       | `GEN,8,4,4,8 S'13',1,3,Z1+Z2`             | `13` for `S'13'` | `S` is hexadecimal (p. 37), and the text explains the number 13, `0D` |
| 58       | `TEXTC` accepts 256 characters            | 255              | the length must fit in one byte                             |
| 60       | `COM2`: `AF(1)-*` and then `AF(1+A)-A`    | a comma between them | there are four fields, and four expressions             |
| 62, 90   | `EQU` cannot change a value, but `I EQU I+1` does | both, with a limit | assumption A8                                     |
| 86       | `END` after the section `SFICT`           | no `END`         | `END` stops the assembly (p. 90), and the program continues |
| 331      | annex 2: the character `\|` at both 4F and 5A | `!` at 5A      | one character cannot have two codes; assumption A13 |

In addition, the program on p. 151 that divides with `DV2` computes the
remainder with `DVU2`, which is correct only when the dividend is not
negative. The book does not mention this limit.

## 5. The assumptions

The rule of the project is not to invent the behaviour of the machine.
Where the book says nothing, the simulated program stops, with the
result `Stop::undocumented`. In the core, this happens for:

- `MP4`, `DV4`, `CP8`, and `SH8` with an odd register;
- `SH8` with normalisation;
- a shift that is both circular and numeric;
- a chain of `EXU` that does not end;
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

In the following cases a choice could not be avoided:

| Name | Choice                                                                    | Evidence                                                                                                                                                     | Confidence |
| ---- | ------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------ | ---------- |
| A1   | the address in an indirect word has 24 bits                               | figure 3.2 draws 16, but `BRU *4*R` returns to an address of 18 bits (p. 184), and `PACK,0 *ADI,7` (p. 220) needs a longer address too                       | high that 16 is wrong; 18 or 24 is open |
| A2   | an overflow of a numeric left shift, or of an increment, traps            | the general rule of the mask `DB` (p. 109, 110); it is not repeated for these instructions                                                                   | medium     |
| A3   | an overflow stores the result and the flags, and then traps               | p. 128 says that the sign is then given only by `S`, and p. 148 prints both the result and the flags of such an addition; for a division the book says only that the result is incorrect, so the registers are left unchanged | high for the addition, low for the division |
| A4   | a chain of more than 1024 `EXU` is considered endless                     | a limit of the simulator, not of the machine                                                                                                                 | not applicable |
| A5   | `LD8`, `LDC8`, `AD8`, and `SB8` with an odd register align the address to 4 | the book says that they become word operations (p. 114, 130), but not how the address is aligned                                                            | medium     |

The choices for the instructions of step 3:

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

| Name | Choice                                                              | Evidence                                                                                                   | Confidence |
| ---- | ------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------- | ---------- |
| A6   | `FX`, `FS`, and `FL` are rounded to nearest                         | none; the examples of the book are exact                                                                   | low        |
| A7   | an instruction is aligned to a word, and its label too              | the program of p. 310 needs it, and p. 59 mentions the absence of the alignment as a particularity of `COM` | high       |
| A8   | `EQU` can change a value only inside `DO`/`FIN`                     | the example of p. 90 needs it, and p. 62 forbids it elsewhere                                              | medium     |
| A9   | a literal of 3, 5, 6, or 7 bytes is at the left of its zone         | the address of a literal is that of its first byte (p. 43), and the string instructions start there        | medium     |
| A10  | the division in expressions ignores the remainder                   | p. 45 says only that the result is an integer                                                              | medium     |
| A11  | without an expression in `END`, the program starts with its first instruction | none                                                                                             | low        |
| A12  | the name of a control section can be used without `REF` in the other sections of its module | the example of p. 86 needs it, and p. 74 says that the name is declared implicitly   | high       |
| A13  | the character code 5A is `!`                                        | annex 2 prints `\|` at both 4F and 5A; the value is that of the EBCDIC of IBM, not of the book             | medium     |

If a better source is found, `assumptions.h` is the first file to review.
A1, A2, A4, and A5 are constants there; the others are only described,
since they are part of the structure of the code.

## 6. How the machine works

### 6.1 Storage

The memory has 256 KB, with addresses of 18 bits. The bytes are in
big-endian order, and bit 0 is the **most** significant one. There are 16
general registers of 32 bits.

The registers are also visible as memory: an operand address below 64 is
a byte of the registers, with `Rn` at the address `4n`. This is why
`AD4,2 4` adds the register `R1` to `R2`; there are no separate
instructions for operations between registers. It applies only to the
operands. The address of an instruction, including the target of a branch
or of `EXU`, is always in memory.

An address that is not a multiple of the size of the operand is rounded
down (p. 101); it is not an error.

### 6.2 The instruction word

```text
 0   1..3   4..7   8   9..15   16..31
 I    B      Q     X     F       D
```

| Field | Meaning                                                             |
| ----- | ------------------------------------------------------------------- |
| `I`   | indirect addressing                                                 |
| `B`   | the base register: 0 for none, otherwise the register `B + 8`       |
| `Q`   | the working register, a mask, or a count                            |
| `X`   | indexed: `Q` is then the **index** register                         |
| `F`   | the operation code                                                  |
| `D`   | the displacement                                                    |

For example, `LD4,0 *9.X'4C',7` is `978A004C` (p. 107): the address is
indirect, the base is `R9` (1), the index is `R7`, and the code of `LD4` is
0A.

Since `Q` cannot have two meanings, an indexed instruction always works
with the register 0, the mask 0, or the count 0.

### 6.3 The calculated address

1. The displacement is added to the base register, if any.
2. If `I` is set, the word at this address replaces it. The word has its
   own indirect bit and its own base. Up to 5 levels are allowed; the
   sixth traps.
3. The index register is added last.

An ordinary instruction uses the low 18 bits. An immediate instruction,
such as `LD4I`, uses the calculated address itself as the operand, with
24 bits. The shifts use it as the description of the shift.

### 6.4 The flags and the traps

The four flags are always written in the order `Z S D C`: zero, sign,
overflow, and carry. Three details are easily missed:

- after a subtraction or a comparison, `C` is the **borrow**, the
  opposite of the carry;
- `S` is the true sign of the result. After an overflow it differs from
  the sign bit of the register;
- many instructions change only some of the flags; the book prints `N`
  for the others.

An overflow traps when its mask is **0**. After a trap, the program
counter remains at the instruction that caused it (p. 259).

### 6.5 Fractions

The signed multiplication and division work with fractions: the binary
point follows the sign bit. The product of two integers is therefore
twice as large as expected, and the programs of the book correct it with
a shift (p. 150). Only the product (-1) x (-1) overflows.

### 6.6 Strings of characters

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

The simulator is a library in C++20, `libfelix.a`, with no dependencies.
It neither prints nor exits; the programs that use it decide what to
show.

| File                          | Content                                          |
| ----------------------------- | ------------------------------------------------ |
| `include/felix/storage.h`     | `Storage`: the memory and the registers          |
| `include/felix/instruction.h` | `Instruction`: the fields; the operation codes   |
| `include/felix/cpu.h`         | `Cpu`: the status and the execution              |
| `include/felix/assumptions.h` | the choices of section 5                         |
| `include/felix/assembler.h`   | `assemble()`: from the source text to an object  |
| `include/felix/loader.h`      | `load()`: from an object to the memory           |
| `src/cpu.cpp`                 | the steps, the addressing, and the other instructions |
| `src/cpu-strings.cpp`         | the instructions on strings                      |
| `src/cpu-decimal.cpp`         | the decimal instructions                         |
| `src/trace.cpp`               | the text of one executed step                    |
| `src/source-text.*`           | the lines, the zones, and the continuations      |
| `src/constants.*`             | the constants and their representations           |
| `src/ebcdic.*`                | the character codes of annex 2                   |
| `tools/assiris.cpp`           | assembles a source file                          |
| `tools/felix-hex.cpp`         | runs a program written as hexadecimal words      |

**Storage.** `read()` and `write()` are for the operands: they round the
address down, and select the registers when it is below 64. `fetch()` is
for the instructions, and always reads the memory. With this separation,
no instruction needs special code for an operand in a register.

**One step.** `Cpu::step()` fetches the word at `P`, advances `P`, looks
up the operation code, calculates the address, and executes the
instruction. `EXU` is a loop in this function: it replaces the current
instruction with its target, and does not change `P`, so a chain returns
after the first `EXU`, as p. 185 requires. If the step does not complete,
`P` is restored.

**The result of a step.** A `StepResult` distinguishes three reasons to
stop: the machine would trap (`trap`), the instruction exists but is not
implemented (`not_implemented`), and the book does not define the
behaviour (`undocumented`). A program therefore never continues with a
result that the simulator is known not to support.

**Arithmetic.** All the additions, subtractions, and comparisons, for 16,
32, and 64 bits, use one function, `add_with_carry()`. A subtraction adds
the complement, with an initial carry. The flags follow p. 110: `D` is
set when the carry into the sign bit differs from the carry out of it,
and `S` is the sign bit corrected with `D`.

**Overflow of the host.** In C++ a signed overflow is an undefined
behaviour. The values of the machine are unsigned, and the signed
products and quotients are calculated in 64 bits, where they fit.

**Division.** Because both operands are fractions, the signed quotient is
the dividend divided by twice the divisor. The overflow is tested before
dividing, so the host never divides by zero. The remainder has the sign
of the dividend.

**Shifts.** The calculated address contains the normalisation, direction,
numeric, and circular bits, and a count of up to 63. The numeric left
shifts and the normalisation advance one bit at a time, because the
overflow depends on every bit that is lost.

**Strings.** The characters are processed one by one, in the direction of
the instruction, so the strings that overlap need no special code. An
address is always cut to 18 bits, and tested for the registers before each
character.

**Decimal numbers.** A number is converted to an unsigned integer of 128
bits and a separate sign, which holds the 31 digits and the sum of two such
numbers. For a product, the number of digits is verified before the
multiplication, so it always fits. The sign is separate because the machine
distinguishes -0 from +0.

**The trace.** When `Cpu::on_step` is set, it receives a record of each
step, with the registers and the memory that were written. The storage
collects them, so the instructions contain no code for the trace. The
bytes of a string are shown as one value, of at most 32 bytes.

### 7.1 An example

This program calculates 10 x 7 by shifts and an addition, and then causes
an overflow:

```text
@1000
012A0007    ; LD4I,1 7       R1 = 7
022A0007    ; LD4I,2 7       R2 = 7
02210002    ; SLL4,2 2       R2 = 28
021E0004    ; AD4,2 4        R2 = 35, the operand at address 4 is R1
02210001    ; SLL4,2 1       R2 = 70
03297FFF    ; LD2I,3 X'7FFF'
031D000C    ; ADH2,3 12      7FFF + 7FFF overflows
```

`build/felix-hex` prints:

```text
01000  LD4I,1 X'0007'           A=000007  ZSDC=0000  R1=00000007
01004  LD4I,2 X'0007'           A=000007  ZSDC=0000  R2=00000007
01008  SH4,2 X'0002'            A=000002  ZSDC=0000  R2=0000001C
0100C  AD4,2 X'0004'            A=000004  ZSDC=0000  R2=00000023
01010  SH4,2 X'0001'            A=000001  ZSDC=0000  R2=00000046
01014  LD2I,3 X'7FFF'           A=007FFF  ZSDC=0000  R3[0:2]=7FFF
01018  ADH2,3 X'000C'           A=00000C  ZSDC=0010  R3[0:2]=FFFE  STOP: binary overflow

6 instructions, stopped: binary overflow
P=01018 ZSDC=0010
```

`SLL4` appears as `SH4`, since all the shifts of a word are one machine
instruction. In the last step, the sign bit of the result is 1, but `S`
is 0, because the true sum is positive. The program counter remains at
1018.

### 7.2 The assembler

**Two passes.** The source is processed twice, by the same code. The
first pass gives the identifiers their values; the second one generates
the content, and reports the errors. As both execute the same `GOTO` and
`DO`, they see the same statements. Between them, the `EQU` that refer to
identifiers defined later are solved, as long as at least one of them can
be.

**The values.** An expression does not have only a number as a result. A
value also records the module to which it is relative, and how many times,
the external references, the base register, for the constants `BA`, and
whether it uses an identifier defined later. The difference of two
addresses of the same module is therefore absolute, and a sum of two
addresses is an error, without special rules.

**The base registers.** An absolute value has no base; an address of a
control section uses the register 14, or the one from the option `-b`; an
address of a dummy section uses the register declared with `USD` (p. 92).

**The literals.** They are collected in the second pass, and placed at
the first double word after the module (p. 42). A literal of up to 8 bytes
that has the same content and alignment as another one is not repeated.

**`COM`.** The expressions are kept as text. When the command is used,
the functions `AF`, `CF`, and `AFA` are replaced with the fields of the
statement, and the result is evaluated as usual.

**The constants with a fraction.** The digits are converted with integers
of any length, to a quotient of two integers, and rounded once. The
floating point of the host is not used, so the result does not depend on
it.

**The object.** It has the modules, with their content, and the list of
the fields that are not final: the address of the segment, for the
constants `RA`; the segment table, for `%`; and the external references.
The book describes the purpose of these lists (p. 78 to 83), but not the
format of the object files, so the object exists only in the memory.

**The loader.** It accepts one module of type P. It places it at an
address, corrects the fields, and prepares what the book says that a
program finds when it starts: the address of its segment in `R14`, and
that of the segment table in `R15`. The first entry of the table is the
general information zone, which is empty for now.

## 8. How it is tested

```sh
make test       # build and run the tests and the examples
make examples   # only the examples
make check      # the same, with the address and UB sanitizers
```

The tests use µTest++. They are of four kinds:

- the examples and the programs of the book, with the printed registers
  and flags;
- the rules without an example, compared with an independent formula, for
  example the exact sum calculated in a wider type, for all the pairs of
  a set of limit values;
- the assembler: the generated words printed in the book, the codes of
  annex 1, typed from the scan and not taken from the program, the
  floating point constants compared with those calculated by the host, and
  the errors;
- the behaviour of the simulator: the stops, the limits, and the trace.

The expected values never come from the output of the simulator.

The 107 files `examples/book/*.hex` are the examples of the book that the
simulator can execute, as programs for `felix-hex`. They partly repeat the
first kind of tests, but they also pass through the encoded words, the
reader of the program files, and the trace. The expected results are in
their comments, and `tests/check-example.awk` compares them with the
trace. The words were encoded by a script, separate from the simulator,
which is not part of the project.

For each of them there is also a source in ASSIRIS, `*.asm`. The words
generated by the assembler are compared with those of the script by
`tests/compare-words.awk`. Two programs, written separately, therefore
agree on every word. They are not fully independent: the script takes the
operation codes from `instruction.h`, and most of the sources were
converted from the same text as the `.hex` files. One of them, on p. 51,
is a complete program printed in the book: a subroutine that simulates
the instruction `PACK`.

The programs of the last chapter use macro-instructions for the files. Parts
of seven of them were included without these, or with a few instructions in
their place; the comments say what was left out. They proved useful: the
program of p. 321 is the evidence for the assumption A14, and the mistake of
p. 302 was found only when the program was executed.

The results on 30 December 2026, the same on macOS, where `g++` is Apple
clang 17.0.0, and on Ubuntu 24.04 for arm64, with GCC 13.3:

| Verification                                    | Result                            |
| ----------------------------------------------- | --------------------------------- |
| `make test`                                     | 196 test cases, 44827 checks, 0 failed |
| `make examples`                                 | 108 programs (107 of the book, and `sum.hex`), 108 sources, 0 failed |
| `make check`                                    | the same, and no sanitizer errors |
| instructions implemented, but executed by no test | 0 of 83                         |
| deliberate faults detected in the core          | 37 of 37                          |
| altered places of step 3 detected               | 419 of 428                        |
| altered results of the examples detected        | 640 of 640                        |
| altered places of the assembler and the loader detected | 819 of 916                        |

For the deliberate faults of the core, each of the 37 was introduced
alone in a copy of the simulator, such as an exchanged comparison or a
missing mask, and the tests were run again. The first run left some of
them undetected, and tests were added for these. The result shows that the
tests are sensitive to these 37 faults, not that no other fault can
escape. The script of this first check is not part of the project.

The other checks of this kind are made by `tests/alterations.py`, or, for
the assembler, by an earlier version of it.

For the altered results, one digit or flag of the expected results is
changed at a time, to show that the comparison notices it. An "unchanged"
flag is replaced with both 0 and 1, since one of them is the value that it
already had.

For step 3, one operator, one constant, or one condition is changed at a
time. In the first run, 28 changes were not detected by the tests or by the
examples, and tests were added for those that have an effect: the decimal
numbers of 8 or more bytes, the zones that begin at 64, the strings that
stop after one character, and those longer than 32767. Of the 9 that
remain, 8 have no effect, for example an initial value that is always
replaced. The last one makes a buffer shorter by one byte, which only the
sanitizers can notice.

For the assembler, a script changed one operator, one limit, or one
condition at a time, in all the places that it recognised. In the first
run, about a quarter of the changes were not detected. Tests were added,
and two defects were found and corrected: a warning that was missing for
the wide fields of `GEN`, and a wrong line number in the messages about a
continuation line. Of the changes that remain undetected, most have no
effect, for example a loop that also examines the terminating character
of a text; some are in rare paths, such as the characters that are not in
ASCII. They were read, but it was not proved for each one that it has no
effect.

## 9. What is missing

The steps 1 to 3 are done, except for the parts of the steps 2 and 3 that
are listed below. The next step is 4, the monitor calls; it is planned for
the future, and it is not started. The steps 5 to 7 follow it.

| Step | Content                                            | Obstacles in the book                                                       |
| ---- | -------------------------------------------------- | --------------------------------------------------------------------------- |
| 2    | the rest of the assembler: `FETCHS`, `BSG`, linking several modules and segments | the operation code of `BSG`, the format of the libraries, and that of the object files are not described |
| 3    | the privileged instructions `LPS`, `LPK`, and `WT` | the complete status word is not described                                   |
| 4    | monitor calls, with files for the peripherals      | the beginning of chapter 4 is missing                                       |
| 5    | the file macro-instructions                        | none known                                                                  |
| 6    | floating point                                     | most of the section is on the missing pages                                 |
| 7    | an interactive debugger                            | none; it does not depend on the book                                        |

The input/output instructions (section 3.10) are entirely on the missing
pages. The plan avoids them: the programs use the peripherals through the
monitor, whose calls can be simulated with files.

The longer programs of the book cannot be executed completely yet, because
they use macro-instructions, for the files and for the end of the program.

The code of step 1 does not yet follow all the style rules of the
project: it uses `#pragma once`, and it has no licence headers. The other
sources follow them, and the tests follow the rules for the format and the
licence headers.
