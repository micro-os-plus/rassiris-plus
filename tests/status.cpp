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
  check_status (mt::suite& ts)
  {
    // p. 195 and 196: the figure, where the masks become 0010.
    ts.test ("LDTM p. 195", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.masks = {};
        put (cpu, data, { 0x60000000 });
        step (t, cpu, code (LDTM, 3, at (0)), "NNNN");
        expect_hex (t, cpu.masks.bits (), 2, "the masks");
        t.expect (cpu.masks.decimal && !cpu.masks.binary
                  && !cpu.masks.float_over && !cpu.masks.float_under)
            << "only DD";
      });

    // p. 198: the figure.
    ts.test ("STTM p. 198", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.masks.set_bits (0b1011);
        step (t, cpu, code (STTM, 0b1101, at (0)), "NNNN");
        expect_hex (t, mem (cpu, 0, 1), 0b1001'0000, "A");
      });

    // p. 199: the figure.
    ts.test ("STC p. 199", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.set_flags (0b1110);
        step (t, cpu, code (STC, 0b0101, at (0)), "NNNN");
        expect_hex (t, mem (cpu, 0, 1), 0b0000'0100, "A");
      });

    // p. 200: `LDC,N *` sets the flags selected by N, because the right half
    // of the first byte of the instruction is N itself.
    ts.test ("LDC from itself p. 200", [] (mt::test_case& t)
      {
        for (unsigned n = 0; n < 16; ++n)
          {
            Cpu cpu = machine ();
            cpu.set_flags (0b0110);
            run_one (t, cpu, code (LDC, n, lit (program)));
            expect_hex (t, cpu.flags (), 0b0110 | n, "the flags");
          }
      });

    // All the masks, with all the values, in the formulas of p. 195 to 199:
    // only the selected bits are copied, and the other half of the byte does
    // not change.
    ts.test ("Formulas", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        const unsigned state = 0b0101;
        for (unsigned q = 0; q < 16; ++q)
          for (unsigned v = 0; v < 16; ++v)
            {
              const unsigned loaded = (v & q) | (state & (15 - q));
              const unsigned stored = (state & q) | (v & (15 - q));
              cpu.masks.set_bits (state);
              cpu.set_flags (state);
              put_bytes (cpu, data, v < 10 ? "00" : "FF");
              cpu.storage.write (data, 1, v << 4 | 0x9);
              run_one (t, cpu, code (LDTM, q, at (0)));
              expect_hex (t, cpu.masks.bits (), loaded, "LDTM");
              cpu.masks.set_bits (state);
              run_one (t, cpu, code (STTM, q, at (0)));
              expect_hex (t, mem (cpu, 0, 1), stored << 4 | 0x9, "STTM");

              cpu.storage.write (data, 1, 0x60 | v);
              run_one (t, cpu, code (LDC, q, at (0)));
              expect_hex (t, cpu.flags (), loaded, "LDC");
              cpu.set_flags (state);
              run_one (t, cpu, code (STC, q, at (0)));
              expect_hex (t, mem (cpu, 0, 1), 0x60 | stored, "STC");
            }
      });

    // p. 195 to 199: an indexed instruction has no effect. The operand can be
    // in a register.
    ts.test ("Indexed, and in a register", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 0xFFFFFFFF });
        cpu.masks.set_bits (0);
        for (Op op : { LDTM, LDC, STTM, STC })
          step (t, cpu, code (op, 0, at (0, 3)), "0000");
        expect_hex (t, cpu.masks.bits (), 0, "the masks");
        expect_hex (t, mem (cpu, 0, 4), 0xFFFFFFFF, "A");

        cpu.storage.set_reg (0, 0x00000005);
        step (t, cpu, code (LDC, 7, lit (3)), "N101");
        step (t, cpu, code (STC, 15, lit (4)), "NNNN");
        expect_hex (t, reg (cpu, 1), 0x05000000, "R1");
      });

    // p. 197: the address of the next instruction; under EXU, that of the one
    // after EXU.
    ts.test ("STPA p. 197", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 0xFFFFFFFF });
        step (t, cpu, code (STPA, 0, at (0)), "NNNN");
        expect_hex (t, mem (cpu, 0, 4), program + 4, "A");

        put (cpu, 0x2000, { code (STPA, 0, lit (12)) });
        run_one (t, cpu, code (EXU, 0, lit (0x2000)));
        expect_hex (t, reg (cpu, 3), program + 4, "R3");
      });
  }
} // namespace

static mt::static_suite ts_status{ "Status - p. 192", tr, check_status };

// ----------------------------------------------------------------------------
