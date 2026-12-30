# The scripts used to write the project

These are the auxiliary scripts that Claude wrote and used while the
simulator and the assembler were written. The dialogue is in
`maintenance/docs/THE-MAKING-OF.md`.

They are kept **only as a record**. They are not part of the build, nobody
maintains them, and they do not follow the code style of the project. Except
for the prototype, the programs that read the scan, and `alterations.py`,
do not expect them to run again:

- many have absolute paths, of the project on the computer where it was
  written, and of a temporary folder that is not kept;
- those in `edits/`, and most of those in `doxygen/`, **change the files of
  the project**. Each was written for one state of the sources, and was run
  once.

## prototype

The first script: a simulator in Python, written before the one in C++, to
find out whether the rules of the book, as understood, give the printed
results.

- `felix.py`: the prototype
- `test.py`: the examples of the book; run it with `python3 test.py`, in this
  folder. Of the 98 printed results, 96 agree; the other two are misprints
- `felix-v16.py`: the prototype with an address of 16 bits in the indirect
  word, instead of 24, to compare the two interpretations (assumption A1). To
  use it, copy it over `felix.py` in another folder, together with `test.py`

## scan

Programs in Swift that render pages of the scan as images; they need macOS.

- `r.swift`: lists the pages, or renders each of the given pages to a file
- `sheet.swift`, `two.swift`: several pages side by side, in one image
- `crop.swift`: a page, or a part of it
- `strip.swift`: parts of several pages, one below the other, enlarged

## examples-steps-1-2, examples-step-3

The generation of the files in `examples/book/`, from a text transcribed by
hand from the book.

- `book.txt`: the transcribed examples, the input of the other scripts
- `gen.py`: encodes the examples as `.hex` files, independently of the
  assembler
- `toasm.py`: writes the same examples as `.asm` files
- `alter.py`: changes the expected results, to verify that
  `check-example.awk` detects the differences
- `check-example.awk`: an earlier version of that in `tests/`
- `cmp.awk`: compares the words of two `.hex` files
- `add.py`, `fix.py`: corrections of `book.txt`
- `run.sh`: all the steps, for step 3

## alterations

The scripts that change the sources on purpose, to verify that the tests
detect it.

- `mutate.py`: the first one, with a list of changes in `cpu.cpp`
- `mut.py`, `mut2.py`, `all.py`, `again.py`: changes selected by rules, in the
  sources of the assembler
- `mut3.py`: the same, for the instructions of step 3
- `alterations.py`: a copy of `tests/alterations.py`, which replaced all of
  them. **Use the one in `tests/`**; only the path of the project is different
  here

## edits

Changes of the sources, of the tests, and of the documents, each run once.

- `ed.py`: the function used by `e1.py` to `e5.py`, which add tests
- `lit.py`, `mv.py`: the listing of the literals in `assembler.cpp`
- `impl.py`, `docs3.py`: `IMPLEMENTATION.md` and other documents
- `readme.py`: the `README.md` of the project
- `r.mjs`: a trial of the `includeMicroTestPlus` option of the generator of
  the common files

## doxygen

The review of the comments.

- `check.doxyfile`: the strict configuration of Doxygen
- `members.py`, `members2.py`: add the comments of the data members
- `par.py`: corrections, and the paragraphs for the parameters and the results
- `strip.py`: verifies that only the comments were changed, by comparing the
  sources without them

## dialogue

- `insp.py`, `insp2.py`: show the structure of the record of the session
- `dialog.py`: writes `THE-MAKING-OF.md` from it

## What is missing

Many short commands and scripts were typed directly in the shell, and were
never saved in files. The small C++ programs used to probe the library are
also not included.
