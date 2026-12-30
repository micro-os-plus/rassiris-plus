p='maintenance/docs/IMPLEMENTATION.md'; s=open(p).read()
def r(a,b):
    global s
    assert s.count(a)==1,(a[:70],s.count(a)); s=s.replace(a,b)
r('''- The results printed in the book are reproduced''','''- The assembler covers the language of chapters 1 to 3: the constants, the
  literals, the directives, the sections, and all the mnemonics of annex 1
  except `BSG`. The macro-instructions, and the linking of several
  modules, are not implemented.
- The results printed in the book are reproduced''')
r('''- Five questions are not settled by the book. The choices made are listed
  in section 5, and are named in `include/felix/assumptions.h`.''','''- Twelve questions, five about the machine and seven about the assembler,
  are not settled by the book. The choices made are listed in section 5,
  and are named in `include/felix/assumptions.h`.''')
r('''A printed value was considered wrong only when''','''The mistakes that concern the machine come first, and those that concern
the assembly language follow. A printed value was considered wrong only when''')
r('''In addition, the program on p. 151''','''For the assembly language:

| Page     | Printed                                   | Correct          | Reason                                                      |
| -------- | ----------------------------------------- | ---------------- | ----------------------------------------------------------- |
| 51       | figure 1.6, line 7: `SD1,0`               | `LD1,0`          | there is no `SD1`; the comment of the line says that a character is loaded |
| 55       | `C'T,'X'E'`                               | `C'T',X'E'`      | the printed result has the two bytes E3 and 0E              |
| 57       | `GEN,8,4,4,8 S'13',1,3,Z1+Z2`             | `13` for `S'13'` | `S` is hexadecimal (p. 37), and the text explains the number 13, `0D` |
| 58       | `TEXTC` accepts 256 characters            | 255              | the length must fit in one byte                             |
| 60       | `COM2`: `AF(1)-*` and then `AF(1+A)-A`    | a comma between them | there are four fields, and four expressions             |
| 62, 90   | `EQU` cannot change a value, but `I EQU I+1` does | both, with a limit | assumption A8                                     |
| 86       | `END` after the section `SFICT`           | no `END`         | `END` stops the assembly (p. 90), and the program continues |
| 331      | annex 2: the character `\\|` at both 4F and 5A | `!` at 5A      | one character cannot have two codes; that 5A is `!` comes from the EBCDIC of IBM, not from the book |

In addition, the program on p. 151''')
r('''| A5   | `LD8`, `LDC8`''','''| A5   | `LD8`, `LDC8`''')
i=s.index("If a better source is found, `assumptions.h`")
s=s[:i]+'''The choices of the assembler:

| Name | Choice                                                              | Evidence                                                                                                   | Confidence |
| ---- | ------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------- | ---------- |
| A6   | `FX`, `FS`, and `FL` are rounded to nearest                         | none; the examples of the book are exact                                                                   | low        |
| A7   | an instruction is aligned to a word, and its label too              | the program of p. 310 needs it, and p. 59 mentions the absence of the alignment as a particularity of `COM` | high       |
| A8   | `EQU` can change a value only inside `DO`/`FIN`                     | the example of p. 90 needs it, and p. 62 forbids it elsewhere                                              | medium     |
| A9   | a literal of 3, 5, 6, or 7 bytes is at the left of its zone         | the address of a literal is that of its first byte (p. 43), and the string instructions start there        | medium     |
| A10  | the division in expressions ignores the remainder                   | p. 45 says only that the result is an integer                                                              | medium     |
| A11  | without an expression in `END`, the program starts with its first instruction | none                                                                                             | low        |
| A12  | the name of a control section can be used without `REF` in the other sections of its module | the example of p. 86 needs it, and p. 74 says that the name is declared implicitly   | high       |

'''+s[i:]
r('''part of the structure of the code.
''','''part of the structure of the code. The choices of the assembler are also
only described.
''')
r('''| `src/trace.cpp`               | the text of one executed step                    |
| `tools/felix-hex.cpp`         | runs a program written as hexadecimal words      |
''','''| `include/felix/assembler.h`   | `assemble()`: from the source text to an object  |
| `include/felix/loader.h`      | `load()`: from an object to the memory           |
| `src/trace.cpp`               | the text of one executed step                    |
| `src/source-text.*`           | the lines, the zones, and the continuations      |
| `src/constants.*`             | the constants and their representations           |
| `src/ebcdic.*`                | the character codes of annex 2                   |
| `tools/assiris.cpp`           | assembles a source file                          |
| `tools/felix-hex.cpp`         | runs a program written as hexadecimal words      |
''')
i=s.index("## 8. How it is tested")
s=s[:i]+'''### 7.2 The assembler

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

'''+s[i:]
r('''The tests use µTest++. They are of three kinds:
''','''The tests use µTest++. They are of four kinds:
''')
r('''- the behaviour of the simulator: the stops, the limits, and the trace.
''','''- the assembler: the generated words printed in the book, the codes of
  annex 1, typed from the scan and not taken from the program, the
  floating point constants compared with those calculated by the host, and
  the errors;
- the behaviour of the simulator: the stops, the limits, and the trace.
''')
i=s.index("The 72 files in `examples/book/`"); j=s.index("The results on 30 December 2026")
s=s[:i]+'''The 73 files `examples/book/*.hex` are the examples of the book that the
core can execute, as programs for `felix-hex`. They partly repeat the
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

'''+s[j:]
i=s.index("| Verification                                    | Result"); j=s.index("## 9. What is missing")
s=s[:i]+'''| Verification                                    | Result                            |
| ----------------------------------------------- | --------------------------------- |
| `make test`                                     | @TESTS@ |
| `make examples`                                 | 74 programs (73 of the book, and `sum.hex`), 74 sources, 0 failed |
| `make check`                                    | the same, and no sanitizer errors |
| instructions implemented, but executed by no test | 0 of 58                         |
| deliberate faults detected in the core          | 37 of 37                          |
| altered results of the examples detected        | 405 of 406                        |
| altered places of the assembler and the loader detected | @FAULTS@          |

For the deliberate faults of the core, each of the 37 was introduced
alone in a copy of the simulator, such as an exchanged comparison or a
missing mask, and the tests were run again. The first run left some of
them undetected, and tests were added for these. The result shows that the
tests are sensitive to these 37 faults, not that no other fault can
escape. The script is not part of the project.

For the altered results, one digit or flag of the expected results was
changed at a time, to show that the comparison notices it. The one that
was not detected is not an error: on p. 125, the flag `Z` is already 1
before `LD4I`, so "unchanged" and "1" are the same result. This check was
made before the example of p. 51 was added.

For the assembler, a script changed one operator, one limit, or one
condition at a time, in all the places that it recognised. In the first
run, about a quarter of the changes were not detected; the tests added for
them found two defects, both corrected. Of those that remain, most change nothing, for
example a loop that also examines the terminating character of a text;
some are in the rare paths, such as the characters that are not in ASCII,
or the labels of the paging directives. They were examined, but not one by one with a
proof.

'''+s[j:]
r('''| 2    | the ASSIRIS assembler                              | none known for the language; the object file format is not described        |
''','''| 2    | the rest of the assembler: `FETCHS`, `BSG`, linking several modules and segments | the operation code of `BSG`, the format of the libraries, and that of the object files are not described |
''')
i=s.index("Until the assembler exists, the programs"); j=s.index("The code of the simulator does not yet follow")
s=s[:i]+'''The longer programs of the book cannot be executed yet, because they use
macro-instructions, for the files and for the end of the program.

'''+s[j:]
r('''The code of the simulator does not yet follow all the style rules of the
project: it uses `#pragma once`, and it has neither licence headers nor
Doxygen comments. The tests follow the rules
for the format and the licence headers.''','''The code of the core does not yet follow all the style rules of the
project: it uses `#pragma once`, and it has neither licence headers nor
Doxygen comments. The assembler and the loader follow them, and the tests
follow the rules for the format and the licence headers.''')
r("Most","Most") if False else None
open(p,'w').write(s)
