#!/usr/bin/env python3
#
# This file is part of the Felix C-256 simulator project.
# Copyright (c) 2026 Liviu Ionescu. All rights reserved.
#
# Permission to use, copy, modify, and/or distribute this software for any
# purpose is hereby granted, under the terms of the MIT license.
#
# If a copy of the license was not distributed with this file, it can be
# obtained from https://opensource.org/licenses/mit.

"""Verifies that the tests detect deliberate mistakes.

  tests/alterations.py code [-j JOBS] [-l FIRST-LAST] FILE...
  tests/alterations.py results

"code" changes one operator, constant, or condition of the given sources
at a time, for example `<` to `<=`, builds the project, and runs the tests
and, if these pass, the examples. It works in temporary copies, and does
not change the project. A change that nothing detects is displayed; either a
test is missing, or the change has no effect, which must be decided by
reading the code. It takes a few seconds for each change.

"results" changes the expected results in the comments of the examples, one
digit or flag at a time, and shows those that `check-example.awk` accepts.
It needs the programs built by `make`.

The exit code is 0 if all the changes are detected, 1 if some are not, and 2
if the unchanged project does not build, or does not pass its tests.
"""

import argparse
import collections
import concurrent.futures
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

# This is a copy of tests/alterations.py; only this path is different.
PROJECT = pathlib.Path(__file__).resolve().parents[4]

# What a copy of the project needs.
CONTENT = ("Makefile", "examples", "include", "src", "tests", "tools", "xpacks")

# The programs and the library, built again after each change.
PRODUCTS = ("libfelix.a", "felix-tests", "felix-hex", "assiris")

# The changes: a pattern, and its replacement. The binary operators have
# spaces around them, which distinguishes them from the declarations.
CHANGES = [
    (r" == ", " != "),
    (r" != ", " == "),
    (r" < ", " <= "),
    (r" > ", " >= "),
    (r" >= ", " > "),
    (r" <= ", " < "),
    (r" \+ ", " - "),
    (r" - ", " + "),
    (r" \* ", " + "),
    (r" / ", " % "),
    (r" % ", " / "),
    (r" && ", " || "),
    (r" \|\| ", " && "),
    (r" & ", " | "),
    (r" \| ", " & "),
    (r" \^ ", " & "),
    (r" >> ", " << "),
    (r"(?<=[( ])!(?=[a-z(])", ""),
    (r"~", ""),
    (r"\btrue\b", "false"),
    (r"\bfalse\b", "true"),
    (r"\b0\b", "1"),
    (r"\b1\b", "2"),
    (r"\b10\b", "11"),
    (r"\b15\b", "7"),
    (r"\b16\b", "15"),
    (r"\b24\b", "23"),
    (r"\b31\b", "15"),
    (r"\b0xC\b", "0xF"),
    (r"\b0xD\b", "0xB"),
    (r"\baddress_mask\b", "0xFFFFFF"),
    (r"\bcontinue;", ";"),
    (r"\bbreak;", ";"),
]

# The places without code: comments, texts, characters, and directives.
NO_CODE = re.compile(
    r"/\*.*?\*/|//[^\n]*|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])+'"
    r"|^#[^\n]*", re.DOTALL | re.MULTILINE)

Change = collections.namedtuple("Change", "file start end old new line text")


def find_changes(file, lines):
    """Finds the possible changes of a source, in the given lines."""
    source = (PROJECT / file).read_text()
    excluded = [m.span() for m in NO_CODE.finditer(source)]
    text = source.split("\n")
    changes = []
    for pattern, new in CHANGES:
        for match in re.finditer(pattern, source):
            if any(a <= match.start() < b for a, b in excluded):
                continue
            line = source.count("\n", 0, match.start()) + 1
            if lines and not lines[0] <= line <= lines[1]:
                continue
            changes.append(Change(file, *match.span(), match[0], new, line,
                                  text[line - 1].strip()))
    return changes


def passes(command, folder, seconds):
    """Runs a command; an endless loop is a failure too."""
    try:
        return subprocess.run(command, cwd=folder, timeout=seconds,
                              stdout=subprocess.DEVNULL,
                              stderr=subprocess.DEVNULL).returncode == 0
    except subprocess.TimeoutExpired:
        return False


def build(folder):
    """Builds a copy, without the warnings that the changes may cause."""
    return passes(["make", "-s", "CXXFLAGS=-O1 -w"], folder, 1800)


def verify(folder):
    """Runs the tests and the examples of a copy."""
    return (passes(["build/felix-tests"], folder, 60)
            and passes(["make", "-s", "CXXFLAGS=-O1 -w", "examples"], folder,
                       300))


def try_changes(folder, changes):
    """Applies the changes to one copy, one by one.

    Returns the number of those that do not compile, and a list with those
    that were not detected.
    """
    invalid, undetected = 0, []
    for change in changes:
        path = folder / change.file
        source = path.read_text()
        path.write_text(source[:change.start] + change.new
                        + source[change.end:])
        # The time stamps are not enough: make may compare them in seconds.
        products = [pathlib.Path(change.file).stem + ".o", *PRODUCTS]
        if change.file.startswith("tools/"):
            products[0] = "tools/" + products[0]

        def forget():
            for name in products:
                (folder / "build" / name).unlink(missing_ok=True)

        forget()
        if not build(folder):
            invalid += 1
        elif verify(folder):
            undetected.append(change)
            print(f"{change.file}:{change.line}: '{change.old.strip()}' -> "
                  f"'{change.new.strip()}': {change.text}", flush=True)
        path.write_text(source)
        forget()
    return invalid, undetected


def alter_code(files, jobs, lines):
    """Changes the sources; returns the exit code."""
    changes = []
    for file in files:
        name = pathlib.Path(file).resolve().relative_to(PROJECT).as_posix()
        if not name.startswith(("src/", "tools/")) or name[-4:] != ".cpp":
            sys.exit(f"{file}: only the .cpp files of src/ and tools/")
        changes += find_changes(name, lines)
    if not changes:
        sys.exit("there is nothing to change")
    jobs = min(jobs, len(changes))

    with tempfile.TemporaryDirectory(prefix="felix-alterations-") as scratch:
        first = pathlib.Path(scratch) / "0"
        first.mkdir()
        for name in CONTENT:
            if (PROJECT / name).is_dir():
                shutil.copytree(PROJECT / name, first / name, symlinks=True)
            else:
                shutil.copy(PROJECT / name, first / name)
        if not build(first) or not verify(first):
            print("the unchanged project does not pass its tests",
                  file=sys.stderr)
            return 2
        folders = [first]
        for i in range(1, jobs):
            folders.append(pathlib.Path(scratch) / str(i))
            shutil.copytree(first, folders[-1], symlinks=True)
        with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
            results = list(pool.map(
                try_changes, folders,
                [changes[i::jobs] for i in range(jobs)]))

    invalid = sum(r[0] for r in results)
    undetected = sum(len(r[1]) for r in results)
    valid = len(changes) - invalid
    print(f"{len(changes)} changes, {invalid} do not compile; "
          f"{valid - undetected} of {valid} detected")
    return 1 if undetected else 0


def alter_results():
    """Changes the expected results of the examples; returns the exit code."""
    count, undetected = 0, 0
    checker = PROJECT / "tests/check-example.awk"
    examples = sorted((PROJECT / "examples").glob("**/*.hex"))
    with tempfile.TemporaryDirectory(prefix="felix-alterations-") as scratch:
        altered = pathlib.Path(scratch) / "altered.hex"

        def accepted(lines, trace):
            altered.write_text("\n".join(lines))
            return subprocess.run(
                ["awk", "-f", str(checker), str(altered), "-"], input=trace,
                text=True, stdout=subprocess.DEVNULL).returncode == 0

        for example in examples:
            lines = example.read_text().split("\n")
            trace = subprocess.run(
                [str(PROJECT / "build/felix-hex"), str(example)],
                capture_output=True, text=True).stdout
            if not accepted(lines, trace):
                print(f"{example.name}: the unchanged example fails",
                      file=sys.stderr)
                return 2
            for i, line in enumerate(lines):
                if line.startswith(";= STOP"):
                    versions = [[""]]
                elif match := (re.match(r"(?:[0-9A-F]+ +; [0-9A-F]+ .*"
                                        r"|; +)\| ", line)
                               or re.match(r";= [^=]*=", line)):
                    versions = altered_lines(line, match.end())
                else:
                    continue
                for alternatives in versions:
                    count += 1
                    if all(accepted(lines[:i] + [text] + lines[i + 1:], trace)
                           for text in alternatives):
                        undetected += 1
                        print(f"{example.name}:{i + 1}: {alternatives[0]}")
    print(f"{count} altered results, {count - undetected} detected")
    return 1 if undetected else 0


def altered_lines(line, start):
    """Changes the first and the last digit after a position.

    Each element of the result is a list of alternatives, at least one of
    which must be refused: an `N`, for an unchanged flag, is the same as the
    value that the flag already had, but not as the other one.
    """
    # The numbers of the registers are not results.
    places = [m.start() for m in re.finditer(r"[0-9A-FN]", line)
              if m.start() >= start
              and not re.search(r"(^|[ ])R[0-9]*$", line[:m.start()])
              and not re.match(r"R[0-9]", line[m.start():])]
    versions = []
    for at in {places[0], places[-1]} if places else ():
        digits = "01" if line[at] == "N" else "0" if line[at] == "1" else "1"
        versions.append([line[:at] + d + line[at + 1:] for d in digits])
    return versions


def main():
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    code = commands.add_parser("code", help="change the sources")
    code.add_argument("files", nargs="+", metavar="FILE")
    code.add_argument("-j", "--jobs", type=int, metavar="JOBS",
                      default=max(1, (os.cpu_count() or 1) // 2),
                      help="the number of copies used in parallel")
    code.add_argument("-l", "--lines", metavar="FIRST-LAST",
                      help="change only these lines of the files")
    commands.add_parser("results", help="change the results of the examples")
    arguments = parser.parse_args()
    if arguments.command == "results":
        return alter_results()
    lines = None
    if arguments.lines:
        match = re.fullmatch(r"(\d+)-(\d+)", arguments.lines)
        if not match:
            parser.error("the lines must have the form FIRST-LAST")
        lines = int(match[1]), int(match[2])
    return alter_code(arguments.files, max(1, arguments.jobs), lines)


if __name__ == "__main__":
    sys.exit(main())
