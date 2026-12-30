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

#include <string>

// ----------------------------------------------------------------------------

using namespace felix;
using namespace felix::tests;
using enum felix::Op;

namespace
{
  void
  check_simulator (mt::suite& ts)
  {
    // The stops that are not overflows: a free code, an instruction that is
    // not implemented, and what the book does not define. P stays at the
    // instruction. The comparisons set D, but never trap (p. 145).
    ts.test ("Stops", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        t.expect (attempt (cpu, 0x00000000).trap
                  == felix::Trap::undefined_code)
            << "trap: undefined code";
        expect_hex (t, cpu.p (), program, "P");
        t.expect (attempt (cpu, code (RD, 0, at (0))).stop
                  == felix::Stop::not_implemented)
            << "stop: RD is not implemented";
        for (felix::Op op : { WT, LPS, LPK }) // privileged, p. 192 and 201
          expect_undocumented (t, cpu, code (op, 0, at (0)), "privileged");
        t.expect (attempt (cpu, code (CSV, 0, at (0))).stop
                  == felix::Stop::not_implemented)
            << "stop: CSV is not implemented";
        for (felix::Op op : { MP4, DV4, CP8, SH8 })
          t.expect (attempt (cpu, code (op, 1, at (0))).stop
                    == felix::Stop::undocumented)
              << "stop: odd register";
        t.expect (attempt (cpu, code (SH8, 0, lit (0x801))).stop
                  == felix::Stop::undocumented)
            << "stop: normalised doubleword";
        t.expect (attempt (cpu, code (SH4, 0, lit (0x301))).stop
                  == felix::Stop::undocumented)
            << "stop: circular numeric shift";

        cpu.masks.binary = false; // comparisons set D but never trap
        cpu.storage.set_reg (0, 0x7FFFFFFF);
        put (cpu, data, { 0xFFFFFFFF });
        t.expect (attempt (cpu, code (CP4, 0, at (0))).completed ())
            << "completed";
        expect_hex (t, cpu.flags () & 2, 2, "D");
      });

    // An endless program ends at the limit of steps, without an error.
    ts.test ("Step limit", [] (mt::test_case& t)
      {
        Cpu cpu = machine ({ code (BRU, 0, lit (program)) });
        const auto run = cpu.run (0x3000, 50);
        t.expect (!run.reached_end) << "the program stops before its end";
        t.expect (run.last.completed ()) << "run.last.completed()";
        expect_hex (t, run.steps, 50, "run.steps");
      });

    // The text of the trace: a register, a memory byte, a jump, and a stop.
    ts.test ("Trace", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        std::string line;
        cpu.on_step = [&] (const felix::StepRecord& record)
          { line = to_string (record); };
        put (cpu, data, { 100 });
        run_one (t, cpu, code (LD4, 2, at (0)));
        t.expect (line
                  == "01000  LD4,2 14.X'0000'         A=001400  ZSDC=0000  "
                     "R2=00000064")
            << "a register";
        run_one (t, cpu, code (ST1, 2, at (5)));
        t.expect (line.ends_with ("  01405=00")) << "a memory byte";
        run_one (t, cpu, code (BRU, 0, lit (0x2000)));
        t.expect (line.ends_with ("  -> 02000")) << "a jump";
        // The bytes of a string are shown together, in the order of the
        // memory, and a long string is cut after 32 bytes.
        cpu.storage.set_reg (2, data + 1);
        cpu.storage.set_reg (3, 3);
        run_one (t, cpu, code (CYBR, 2, lit (0xF1)));
        t.expect (line.ends_with ("  01401=F1F1F1  R2=00001404  R3=00000000"))
            << "a string to the right";
        cpu.storage.set_reg (2, data + 3);
        cpu.storage.set_reg (3, 3);
        run_one (t, cpu, code (MVSL, 2, at (0x12)));
        t.expect (line.ends_with ("  01410=F1F1F1  R2=00001400  R3=0000140F"))
            << "a string to the left";
        cpu.storage.set_reg (2, data);
        cpu.storage.set_reg (3, 33);
        run_one (t, cpu, code (CYBR, 2, lit (0)));
        t.expect (line.find ("  01400=" + std::string (64, '0') + "...  R2")
                  != std::string::npos)
            << "a long string";
        // With a direct address, a decimal instruction shows the length.
        cpu.storage.set_reg (14, data);
        run_one (t, cpu, code (LDDA, 0, at (4)));
        t.expect (line.find ("LDDA,0,16 14.X'0004'") != std::string::npos)
            << "a decimal length";
        attempt (cpu, 0);
        t.expect (line.ends_with ("  STOP: undefined operation code"))
            << "a stop";
      });
  }
} // namespace

static mt::static_suite ts_simulator{ "Simulator - stops, limits, and trace",
                                      tr, check_simulator };

// ----------------------------------------------------------------------------
