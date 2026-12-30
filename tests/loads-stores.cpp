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

#include "support.h"

#include <utility>

// ----------------------------------------------------------------------------

using namespace felix;
using namespace felix::tests;
using enum felix::Op;

namespace
{
  void
  check_book_loads (mt::suite& ts)
  {
    // p. 118: the two's complement of 1BC8.
    ts.test ("LDC2 p. 118", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_half (cpu, data, 0x1BC8);
        step (t, cpu, code (LDC2, 0, at (0)), "0101");
        expect_hex (t, reg (cpu, 0) >> 16, 0xE438, "left half of R0");
      });

    // p. 120 and 121: only the bits selected by the left half of R1 are
    // loaded.
    ts.test ("LDS2 p. 120", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_half (cpu, data, 0x9675);
        cpu.storage.set_reg (0, 0x27480000);
        cpu.storage.set_reg (1, 0x1D3D0000);
        step (t, cpu, code (LDS2, 0, at (0)), "00NN");
        expect_hex (t, reg (cpu, 0) >> 16, 0x3675, "left half of R0");
      });

    // p. 125, example 1: the loads and the stores, with their flags.
    ts.test ("Example 1 p. 125", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 0xFFFFFFFF, 10, 0xBB, 0 });
        step (t, cpu, code (LD4I, 12, at (0)), "NNNN");
        step (t, cpu, code (LD4, 0, at (0)), "01NN");
        step (t, cpu, code (LDH2, 0, at (4)), "10NN");
        expect_hex (t, reg (cpu, 0), 0x0000FFFF, "R0");
        step (t, cpu, code (LD4I, 0, lit (0xFFFF, 0)), "NNNN"); // LD4I,0 -1,0
        expect_hex (t, reg (cpu, 0), 0x0001FFFE, "R0");
        step (t, cpu, code (LDL2, 0, at (10)), "00NN");
        expect_hex (t, reg (cpu, 0), 0x000000BB, "R0");
        step (t, cpu, code (LD2I, 0, lit (0xFF)), "NNNN");
        expect_hex (t, reg (cpu, 0), 0x00FF00BB, "R0");
        step (t, cpu, code (LD4, 1, { 4, 12, -1, false }), "00NN");
        expect_hex (t, reg (cpu, 1), 10, "R1");
        step (t, cpu, code (ST4, 0, at (12)), "NNNN");
        expect_hex (t, mem (cpu, 12, 4), 0x00FF00BB, "memory at data + 12");
        step (t, cpu, code (STH2, 0, { 8, 12, -1, false }), "NNNN");
        expect_hex (t, mem (cpu, 8, 4), 0x00FF00BB, "memory at data + 8");
      });

    // p. 126, example 2: the marked and the selective instructions, and the
    // complement. "If mask DB is 0, the last instruction traps."
    ts.test ("Example 2 p. 126", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 100, 0xFFF00000, 100 });
        step (t, cpu, code (LAS, 2, at (0)), "00NN");
        expect_hex (t, reg (cpu, 2), 100, "R2");
        expect_hex (t, mem (cpu, 0, 4), 0x80000064, "memory at data + 0");
        step (t, cpu, code (LAS, 2, at (0)), "01NN");
        expect_hex (t, reg (cpu, 2), 0x80000064, "R2");
        step (t, cpu, code (LD2I, 0, lit (0x8003)), "NNNN");
        step (t, cpu, code (LD2I, 1, lit (0x7012)), "NNNN");
        step (t, cpu, code (LDS2, 0, at (4)), "01NN");
        expect_hex (t, reg (cpu, 0) >> 16, 0xF011, "left half of R0");
        step (t, cpu, code (LD2I, 1, lit (0xAFFF)), "NNNN");
        step (t, cpu, code (STS2, 0, at (6)), "NNNN");
        expect_hex (t, mem (cpu, 6, 2), 0xA011, "memory at data + 6");
        step (t, cpu, code (LDC4, 0, at (8)), "0101");
        expect_hex (t, reg (cpu, 0), 0xFFFFFF9C, "R0");
        step (t, cpu, code (LDC2, 0, at (8)), "1000");
        expect_hex (t, reg (cpu, 0), 0x0000FF9C, "R0");
        // The book prints R2:0064 here. The complement of 8000 is 8000, and
        // the printed flags 0011 agree with that, so 0064 is taken as a
        // misprint.
        step (t, cpu, code (LDC2, 2, lit (4 * 2)), "0011");
        expect_hex (t, reg (cpu, 2), 0x80000064, "R2");

        cpu.masks.binary = false;
        cpu.set_p (program);
        t.expect (cpu.step ().trap == felix::Trap::binary_overflow)
            << "trap: binary overflow";
      });

    // p. 127, example 4: a subroutine with two entries sets or clears bits 0,
    // 1, and 15 of a halfword, and leaves the others unchanged.
    ts.test ("Example 4 p. 127", [] (mt::test_case& t)
      {
        for (const std::uint32_t entry : { 0u, 2u })
          {
            Cpu cpu = machine (
                { code (LD2I, 0, lit (0xFFFF)),
                  code (BRU, 0, lit (program + 12)), code (LD2I, 0, lit (0)),
                  code (LD2I, 1, lit (0xC001)), code (STS2, 0, at (0)) });
            put_half (cpu, data, 0x4A5A);
            cpu.set_p (program + 4 * entry);
            run_all (t, cpu, 5);
            expect_hex (t, mem (cpu, 0, 2), entry == 0 ? 0xCA5B : 0x0A5A,
                        "memory at data + 0");
          }
      });
  }

  void
  check_load_rules (mt::suite& ts)
  {
    // p. 115 and 124: LDM and STM transfer R0 to R(Q), do nothing between
    // registers, transfer only R0 when indexed, and stop when the address
    // passes the end of the memory, and becomes a register address.
    ts.test ("LDM and STM p. 115", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        for (unsigned r = 0; r < 14; ++r)
          cpu.storage.set_reg (r, 0x100 + r);
        step (t, cpu, code (STM, 8, at (0)), "NNNN");
        for (std::uint32_t r = 0; r <= 8; ++r)
          expect_hex (t, mem (cpu, 4 * r, 4), 0x100 + r,
                      "a word stored by STM");
        expect_hex (t, mem (cpu, 36, 4), 0, "memory at data + 36");
        for (unsigned r = 0; r < 14; ++r)
          cpu.storage.set_reg (r, 0);
        step (t, cpu, code (LDM, 8, at (0)), "NNNN");
        for (unsigned r = 0; r <= 8; ++r)
          expect_hex (t, reg (cpu, r), 0x100 + r, "a register loaded by LDM");
        expect_hex (t, reg (cpu, 9), 0, "R9");

        step (t, cpu, code (LDM, 3, lit (16)),
              "NNNN"); // between registers: no effect
        expect_hex (t, reg (cpu, 0), 0x100, "R0");
        step (t, cpu, code (STM, 3, lit (16)), "NNNN");
        expect_hex (t, reg (cpu, 4), 0x104, "R4");

        cpu.storage.set_reg (3, 4); // indexed: only R0
        step (t, cpu, code (LDM, 0, at (0, 3)), "NNNN");
        expect_hex (t, reg (cpu, 0), 0x101, "R0");
        expect_hex (t, reg (cpu, 1), 0x101, "R1");
        step (t, cpu, code (STM, 0, at (0x20, 3)), "NNNN");
        expect_hex (t, mem (cpu, 0x24, 4), 0x101, "memory at data + 0x24");

        cpu.storage.set_reg (9, felix::memory_size
                                    - 4); // runs off the end of memory
        step (t, cpu, code (STM, 5, { 0, 9, -1, false }), "NNNN");
        expect_hex (t, cpu.storage.read (felix::memory_size - 4, 4), 0x101,
                    "the last word of the memory");
        expect_hex (t, reg (cpu, 0), 0x101, "R0");
        cpu.storage.set_reg (0, 7);
        step (t, cpu, code (LDM, 5, { 0, 9, -1, false }), "NNNN");
        expect_hex (t, reg (cpu, 0), 0x101, "R0");
        expect_hex (t, reg (cpu, 1), 0x101, "R1");
      });

    // p. 114 to 124: with an odd register the doubleword instructions work on
    // one word (ST8 stores it twice), and the selective ones use the register
    // as its own mask.
    ts.test ("Odd registers", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 5, 6, 0xFFFFFFFF, 0 });
        cpu.storage.set_reg (2, 0x22);
        step (t, cpu, code (LD8, 1, at (0)), "00NN");
        expect_hex (t, reg (cpu, 1), 5, "R1");
        expect_hex (t, reg (cpu, 2), 0x22, "R2");
        step (t, cpu, code (LDC8, 1, at (0)), "0101");
        expect_hex (t, reg (cpu, 1), 0xFFFFFFFB, "R1");
        expect_hex (t, reg (cpu, 2), 0x22, "R2");
        step (t, cpu, code (ST8, 1, at (16)), "NNNN");
        expect_hex (t, mem (cpu, 16, 8), 0xFFFFFFFBFFFFFFFB,
                    "memory at data + 16");
        // The sign must be that of the word, not that of a doubleword.
        put (cpu, data, { 0x80000000, 0 });
        step (t, cpu, code (LD8, 1, at (0)), "01NN");

        // LDS2: R := (A) and R. STS2: (A) := R or (A).
        cpu.storage.set_reg (1, 0xF0F01111);
        put (cpu, data, { 0xCCCC0F0F });
        step (t, cpu, code (LDS2, 1, at (0)), "01NN");
        expect_hex (t, reg (cpu, 1), 0xC0C01111, "R1");
        step (t, cpu, code (STS2, 1, at (2)), "NNNN");
        expect_hex (t, mem (cpu, 0, 4), 0xCCCCCFCF, "memory at data + 0");
      });

    // p. 121: LAS sets bit 0 of the word in memory, but not when the operand
    // is a register.
    ts.test ("LAS on a register p. 121", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (5, 9);
        step (t, cpu, code (LAS, 0, lit (4 * 5)), "00NN");
        expect_hex (t, reg (cpu, 0), 9, "R0");
        expect_hex (t, reg (cpu, 5), 9, "R5");
      });

    // The byte instructions change one byte of the register, or of the
    // memory, and leave the others unchanged.
    ts.test ("LD1, LD1I, and ST1", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 0x00805500 });
        cpu.storage.set_reg (1, 0x11223344);
        step (t, cpu, code (LD1, 1, at (1)), "01NN");
        expect_hex (t, reg (cpu, 1), 0x80223344, "R1");
        step (t, cpu, code (LD1I, 1, lit (0x1242)), "NNNN");
        expect_hex (t, reg (cpu, 1), 0x42223344, "R1");
        step (t, cpu, code (ST1, 1, at (3)), "NNNN");
        expect_hex (t, mem (cpu, 0, 4), 0x00805542, "memory at data + 0");
      });
  }
} // namespace

static mt::static_suite ts_book_loads{
  "Loads and stores - examples of the book", tr, check_book_loads
};
static mt::static_suite ts_load_rules{ "Loads and stores - rules", tr,
                                       check_load_rules };

// ----------------------------------------------------------------------------
