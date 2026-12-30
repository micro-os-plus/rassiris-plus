/*
 * This file is part of the Felix C-256 simulator project.
 * Copyright (c) 2026 Liviu Ionescu. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose is hereby granted, under the terms of the MIT license.
 *
 * If a copy of the license was not distributed with this file, it can be
 * obtained from https://opensource.org/licenses/mit.
 */

// ----------------------------------------------------------------------------

#include "assembler-support.h"

#include "felix/loader.h"

#include <string>

// ----------------------------------------------------------------------------

using namespace felix;
using namespace felix::tests;

namespace
{
  // Loads a program that cannot be loaded, and gets the message.
  std::string
  failure (const assembler::object& object, const placement& where = {})
  {
    Cpu cpu;
    return load (object, cpu, where).message;
  }

  void
  check_loader (mt::suite& ts)
  {
    // p. 80 to 82: when the program starts, R14 has the address of the
    // segment, and R15 that of the segment table, whose first entry is the
    // general information zone. `LD4,14 %` loads R14 again from the table.
    // The addresses used here are chosen by this project.
    ts.test ("Registers and segment table p. 81", [] (mt::test_case& t)
      {
        const auto object = assembler::assemble (" CSECT\n"
                                                 "A DATA,4,4 5,RA'A'+4\n"
                                                 "START LD4I,14 0\n"
                                                 " LD4,14 %\n"
                                                 " LD4,0 A\n"
                                                 " LD4,1 A+4\n"
                                                 " END START\n");
        t.require (object.succeeded ()) << messages (object);
        Cpu cpu;
        const loaded_program program = load (object, cpu);
        t.require (mt::eq (program.message, "")) << "loaded";
        expect_hex (t, program.segment, 0x2000, "the segment");
        expect_hex (t, program.table, 0x1100, "the table, after ZIG");
        expect_hex (t, program.start, 0x2008, "the start");
        expect_hex (t, program.end, 0x2018, "the end");
        expect_hex (t, cpu.p (), 0x2008, "P");
        expect_hex (t, cpu.storage.reg (14), 0x2000, "R14");
        expect_hex (t, cpu.storage.reg (15), 0x1100, "R15");
        expect_hex (t, cpu.storage.read (0x1100, 4), 0x1000, "ZIG");
        expect_hex (t, cpu.storage.read (0x1104, 4), 0x2000, "the entry");

        const auto run = cpu.run (program.end, 100);
        t.expect (run.reached_end) << run.last.message;
        expect_hex (t, cpu.storage.reg (14), 0x2000, "R14, from the table");
        expect_hex (t, cpu.storage.reg (0), 5, "A");
        expect_hex (t, cpu.storage.reg (1), 0x2004, "RA'A'+4");
      });

    // p. 91: a program works at any address, without another assembly.
    ts.test ("Another address p. 91", [] (mt::test_case& t)
      {
        const auto object = assemble_lines ("I EQU 2\n"
                                            "START LD4I,I 5\n"
                                            " LD4I,1 0\n"
                                            "LOOP AD4,1 4*I\n"
                                            " SB4I,I 1\n"
                                            " BNZ LOOP\n"
                                            " ST4,1 SUM\n"
                                            " BRU LAST\n"
                                            "SUM RES,4 1\n"
                                            "LAST LD4,3 SUM");
        for (const std::uint32_t segment : { 0x2000u, 0x3558u, 0x10000u })
          {
            Cpu cpu;
            const loaded_program program
                = load (object, cpu, { .segment = segment });
            t.require (mt::eq (program.message, "")) << "loaded";
            t.expect (cpu.run (program.end, 100).reached_end)
                << "the program reaches its end";
            expect_hex (t, cpu.storage.reg (3), 15, "5+4+3+2+1");
            expect_hex (t, cpu.storage.read (segment + 0x1C, 4), 15, "SUM");
          }
      });

    // p. 93: the loader adds the address of the segment to a constant RA, on
    // 24 bits; the first byte, here a code, is not changed.
    ts.test ("RA p. 93", [] (mt::test_case& t)
      {
        const auto object = assemble_lines (" NOP\n"
                                            "A RES X'FC'\n"
                                            "B DATA,1 X'5A'\n"
                                            " DATA,3 RA'B'\n"
                                            " DATA,3 RA'B'-1");
        Cpu cpu;
        const loaded_program program
            = load (object, cpu, { .segment = 0xFF80 });
        t.require (mt::eq (program.message, "")) << "loaded";
        // B is at 100, so its address is FF80 + 100 = 10080.
        expect_hex (t, cpu.storage.read (0x10080, 4), 0x5A010080, "RA'B'");
        expect_hex (t, cpu.storage.read (0x10084, 4), 0x01007F00, "RA'B'-1");
      });

    // An absolute program is loaded at its own addresses.
    ts.test ("Absolute", [] (mt::test_case& t)
      {
        const auto object
            = assemble_lines (" ORG X'1000'\nA LD4,0 A", { .absolute = true });
        Cpu cpu;
        const loaded_program program = load (object, cpu);
        t.require (mt::eq (program.message, "")) << "loaded";
        expect_hex (t, program.start, 0x1000, "the start");
        expect_hex (t, cpu.storage.read (0x1000, 4), 0x000A1000, "the word");
        t.expect (
            mt::eq (failure (assemble_lines (" NOP", { .absolute = true })),
                    "a program with absolute addresses must start after the "
                    "addresses of the registers, with ORG"))
            << "over the registers";
      });

    ts.test ("Failures", [] (mt::test_case& t)
      {
        t.expect (mt::eq (failure (assemble_lines (" LD5")),
                          "the program has errors"))
            << "errors";
        t.expect (mt::eq (failure (assemble_lines (" NOP\n CSECT D")),
                          "only a program with a single module, of type P, "
                          "can be loaded in this version"))
            << "two modules";
        t.expect (mt::eq (failure (assemble_lines (" REF X\n BRU X")),
                          "the external reference X needs a linkage editor"))
            << "an external reference";
        t.expect (mt::eq (failure (assemble_lines (" DATA 1")),
                          "the program has no instructions"))
            << "no instructions";
        const auto program = assemble_lines (" NOP");
        t.expect (mt::eq (failure (program, { .segment = 0x2004 }),
                          "the addresses must be multiples of 8, after the "
                          "registers"))
            << "not a double word";
        t.expect (mt::eq (failure (program, { .segment = 0x1100 }),
                          "the segment overlaps the segment table"))
            << "over the table";
        t.expect (mt::eq (failure (program, { .segment = 56 }),
                          "the addresses must be multiples of 8, after the "
                          "registers"))
            << "over the registers";
        const auto last = assemble_lines (" NOP\n NOP");
        // ZIG, from 1000, and the table have 108 bytes, in hexadecimal.
        t.expect (mt::eq (failure (last, { .segment = 0x1108 }), ""))
            << "just after the table";
        t.expect (mt::eq (failure (last, { .segment = 0xFF8 }), ""))
            << "just before the information zone";
        t.expect (mt::eq (failure (last, { .segment = 64 }), ""))
            << "just after the registers";
        t.expect (mt::eq (failure (last, { .segment = memory_size - 8 }), ""))
            << "up to the end of the memory";
        t.expect (mt::eq (failure (program, { .segment = memory_size }),
                          "the program does not fit in the memory"))
            << "after the memory";
      });
  }
} // namespace

static mt::static_suite ts_loader{ "Loader", tr, check_loader };

// ----------------------------------------------------------------------------
