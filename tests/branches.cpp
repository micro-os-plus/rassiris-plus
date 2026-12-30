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
  void
  check_branches (mt::suite& ts)
  {
    // p. 185 and 186: every mask with every combination of flags. An indexed
    // instruction has the mask 0, so BCF always jumps, and BCT never.
    ts.test ("BCF and BCT p. 185", [] (mt::test_case& t)
      {
        for (unsigned flags = 0; flags < 16; ++flags)
          {
            for (unsigned mask = 0; mask < 16; ++mask)
              {
                Cpu cpu = machine ();
                cpu.set_flags (flags);
                step (t, cpu, code (BCT, mask, lit (0x2000)), "NNNN");
                expect_hex (t, cpu.p (), (flags & mask) ? 0x2000 : program + 4,
                            "P");
                step (t, cpu, code (BCF, mask, lit (0x2000)), "NNNN");
                expect_hex (t, cpu.p (), (flags & mask) ? program + 4 : 0x2000,
                            "P");
              }
            Cpu cpu = machine (); // indexed: the mask is 0
            cpu.set_flags (flags);
            cpu.storage.set_reg (15, 0x10);
            step (t, cpu, code (BCF, 0, lit (0x2000, 15)), "NNNN");
            expect_hex (t, cpu.p (), 0x2010, "P");
            step (t, cpu, code (BCT, 0, lit (0x2000, 15)), "NNNN");
            expect_hex (t, cpu.p (), program + 4, "P");
          }
      });

    // p. 188 and 189: the count is decremented only when the condition of the
    // flags is met, and is stored even when it becomes negative, without a
    // jump.
    ts.test ("BDF and BDT p. 188", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        auto go = [&] (felix::Op op, std::uint32_t word, unsigned flags)
          {
            cpu.storage.set_reg (1, word);
            cpu.set_flags (flags);
            step (t, cpu, code (op, 1, lit (0x2000)), "NNNN");
            return cpu.p () == 0x2000;
          };
        t.expect (go (BDT, 0x28000002, 8)) << "condition met";
        expect_hex (t, reg (cpu, 1), 0x28000000, "R1");
        t.expect (!go (BDT, 0x28000001, 8))
            << "no jump below zero, but the count is stored";
        expect_hex (t, reg (cpu, 1), 0x28FFFFFF, "R1");
        t.expect (!go (BDT, 0x28000002, 4))
            << "condition not met: count unchanged";
        expect_hex (t, reg (cpu, 1), 0x28000002, "R1");
        t.expect (go (BDF, 0x28000002, 4)) << "condition met";
        t.expect (!go (BDF, 0x28000002, 8)) << "condition not met";
        expect_hex (t, reg (cpu, 1), 0x28000002, "R1");
      });

    // p. 184: the return address has 18 bits, the last bit of the target is
    // ignored, and (p. 183) a target below 64 is in memory, not in a register.
    ts.test ("BAL p. 184", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (3, 0xFFFFFFFF);
        step (t, cpu, code (BAL, 3, lit (0x2001)), "NNNN");
        expect_hex (t, reg (cpu, 3), program + 4, "R3");
        expect_hex (t, cpu.p (), 0x2000, "P");
        // A target below 64 is memory, not a register.
        cpu.storage.set_reg (4, code (LD4I, 5, lit (1)));
        step (t, cpu, code (BRU, 0, lit (16)), "NNNN");
        t.expect (cpu.step ().trap == felix::Trap::undefined_code)
            << "the memory there is empty";
      });

    // p. 184 and 185: a chain returns after the first EXU, and an executed
    // branch does jump. The book does not say what an endless chain does.
    ts.test ("EXU p. 184", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data,
             { code (LD4I, 5, lit (0x55)), code (EXU, 0, at (0)),
               code (BRU, 0, lit (0x2000)), code (BAL, 6, lit (0x2000)),
               code (EXU, 0, at (16)) });
        step (t, cpu, code (EXU, 0, at (0)), "NNNN");
        expect_hex (t, reg (cpu, 5), 0x55, "R5");
        expect_hex (t, cpu.p (), program + 4, "P");
        cpu.storage.set_reg (5, 0);
        step (t, cpu, code (EXU, 0, at (4)),
              "NNNN"); // a chain returns after the first EXU
        expect_hex (t, reg (cpu, 5), 0x55, "R5");
        expect_hex (t, cpu.p (), program + 4, "P");
        step (t, cpu, code (EXU, 0, at (8)),
              "NNNN"); // an executed branch does branch
        expect_hex (t, cpu.p (), 0x2000, "P");
        step (t, cpu, code (EXU, 0, at (12)), "NNNN");
        expect_hex (t, reg (cpu, 6), program + 4, "R6");
        t.expect (attempt (cpu, code (EXU, 0, at (16))).stop
                  == felix::Stop::undocumented)
            << "stop: undocumented";
        cpu.storage.set_reg (
            7, code (LD4I, 5, lit (1))); // the target is memory, not R7
        t.expect (attempt (cpu, code (EXU, 0, lit (4 * 7))).trap
                  == felix::Trap::undefined_code)
            << "the target is in memory, not in R7";
      });
  }
} // namespace

static mt::static_suite ts_branches{ "Branches", tr, check_branches };

// ----------------------------------------------------------------------------
