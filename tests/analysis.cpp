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

// ----------------------------------------------------------------------------

using namespace felix;
using namespace felix::tests;
using enum felix::Op;

namespace
{
  // The word at the address 2000 is analysed, so its fields are not those of
  // the instruction executed.
  constexpr std::uint32_t target = 0x2000;

  void
  check_analysis (mt::suite& ts)
  {
    // p. 168: the address, and the working register, as a number in the
    // flags, and multiplied by 4 in the second register.
    ts.test ("ANALN p. 168", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, target, { code (LD4, 13, at (0x24)) });
        cpu.storage.set_reg (2, 0xFFFFFFFF);
        cpu.storage.set_reg (3, 0xFFFFFFFF);
        step (t, cpu, code (ANALN, 2, lit (target)), "1101");
        expect_hex (t, reg (cpu, 2), data + 0x24, "R2");
        expect_hex (t, reg (cpu, 3), 13 * 4, "R3");
        expect_hex (t, reg (cpu, 13), 0, "the instruction is not executed");
      });

    // All the 16 registers (figure 3.45).
    ts.test ("Registers p. 167", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        for (unsigned r = 0; r < 16; ++r)
          {
            put (cpu, target, { code (ST1, r, lit (0x50)) });
            run_one (t, cpu, code (ANALN, 4, lit (target)));
            expect_hex (t, cpu.flags (), r, "the flags");
            expect_hex (t, reg (cpu, 5), 4 * r, "R5");
          }
      });

    // An indexed instruction works with the register 0. The address passes
    // through the indirect words, and has 18 bits; only that of LD4I, AD4I,
    // and SB4I has 24.
    ts.test ("Addresses", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 0x05ABCDEF });
        cpu.storage.set_reg (7, 0x11);
        for (Op op : { LD4, LD4I, AD4I, SB4I, LD2I, LD1I, SH4, CP1I })
          {
            put (cpu, target, { code (op, 0, indirect (at (0, 7))) });
            step (t, cpu, code (ANALN, 0, lit (target)), "0000");
            const bool word = op == LD4I || op == AD4I || op == SB4I;
            expect_hex (t, reg (cpu, 0),
                        word ? 0xABCDEF + 0x11 : (0xABCDEF + 0x11) & 0x3FFFF,
                        "R0");
            expect_hex (t, reg (cpu, 1), 0, "R1");
          }
      });

    // p. 169: the length of the operand is also given. With a direct address
    // the register is 0; with an indirect one, the length is in the last
    // indirect word.
    ts.test ("ANALD p. 169", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, target, { code (ZAD, 10, at (0x30)) });
        cpu.storage.set_reg (4, 0xFFFFFFFF);
        cpu.storage.set_reg (5, 0xFFFFFFFF);
        step (t, cpu, code (ANALD, 4, lit (target)), "0000");
        expect_hex (t, reg (cpu, 4), 0x0A000000 | (data + 0x30), "R4");
        expect_hex (t, reg (cpu, 5), 0, "R5");

        put (cpu, data, { 0x80000000 | (data + 4), 0x07003000 });
        put (cpu, target, { code (UNPK, 6, indirect (at (0))) });
        step (t, cpu, code (ANALD, 4, lit (target)), "0110");
        expect_hex (t, reg (cpu, 4), 0x07003000, "R4");
        expect_hex (t, reg (cpu, 5), 6 * 4, "R5");

        cpu.storage.set_reg (8, 0x100);
        put (cpu, target, { code (LDDA, 0, indirect (at (0, 8))) });
        step (t, cpu, code (ANALD, 4, lit (target)), "0000");
        expect_hex (t, reg (cpu, 4), 0x07003100, "R4");
      });

    // p. 167 and 168: the instruction is in the memory, even below 64, and an
    // odd register receives only its address.
    ts.test ("Special cases", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (5, code (LD4, 1, lit (0x111)));
        const std::uint32_t word = code (LD4, 9, lit (0x222));
        for (unsigned i = 0; i < 4; ++i)
          cpu.storage.memory ()[20 + i]
              = static_cast<std::uint8_t> (word >> (24 - 8 * i));
        step (t, cpu, code (ANALN, 0, lit (20)), "1001");
        expect_hex (t, reg (cpu, 0), 0x222, "R0");

        for (Op op : { ANALN, ANALD })
          {
            cpu.storage.set_reg (3, 0);
            cpu.storage.set_reg (4, 0x44444444);
            step (t, cpu, code (op, 3, lit (target + 4)), "NNNN");
            expect_hex (t, reg (cpu, 3), target + 4, "R3");
            expect_hex (t, reg (cpu, 4), 0x44444444, "R4");
          }
        // Only 18 bits of the address, as with an even register.
        put (cpu, data, { 0x00FC0000 | target });
        step (t, cpu, code (ANALN, 3, indirect (at (0))), "NNNN");
        expect_hex (t, reg (cpu, 3), target, "R3");
      });

    ts.test ("Stops", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 0x80000000 | data }); // an endless indirect address
        put (cpu, target, { code (LD4, 0, indirect (at (0))) });
        t.expect (attempt (cpu, code (ANALN, 0, lit (target))).trap
                  == felix::Trap::indirect_levels)
            << "more than 5 levels";

        for (std::uint32_t word :
             { code (LD4, 0, at (0)), code (SHD, 0, lit (1)), 0u,
               code (ZAD, 0, at (0, 3)) })
          {
            put (cpu, target, { word });
            expect_undocumented (t, cpu, code (ANALD, 0, lit (target)),
                                 "ANALD");
          }
        for (std::uint32_t word :
             { code (ZAD, 0, at (0)), code (SHD, 0, lit (1)), 0u,
               code (CSV, 0, lit (1)) })
          {
            put (cpu, target, { word });
            expect_undocumented (t, cpu, code (ANALN, 0, lit (target)),
                                 "ANALN");
          }
      });
  }
} // namespace

static mt::static_suite ts_analysis{ "Analysis of instructions - p. 167", tr,
                                     check_analysis };

// ----------------------------------------------------------------------------
