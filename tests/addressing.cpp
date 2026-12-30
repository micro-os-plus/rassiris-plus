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
  check_words (mt::suite& ts)
  {
    // p. 107, fig. 3.10: the word printed for LD4,0 *9.D,7, where D is 4C.
    ts.test ("LD4 encoding p. 107", [] (mt::test_case& t)
      {
        const auto word = code (LD4, 0, { 0x4C, 9, 7, true });
        expect_hex (t, word, 0x978A004C, "word");
        t.expect (to_string (felix::Instruction::decode (word))
                  == "LD4,0 *9.X'004C',7")
            << "text of the instruction";
      });

    // p. 97: 102 of the 128 codes are used, and 26 are free. The supervisor
    // call uses one of the free codes.
    ts.test ("Number of codes p. 97", [] (mt::test_case& t)
      {
        int real = 0;
        for (const auto& info : felix::op_table ())
          real += info.support != felix::Support::monitor;
        expect_hex (t, static_cast<unsigned> (real), 102,
                    "operation codes of the book");
        int free = 0;
        for (unsigned c = 0; c < 128; ++c)
          free += !felix::find_op (c) || c == static_cast<unsigned> (CSV);
        expect_hex (t, static_cast<unsigned> (free), 26,
                    "free operation codes");
      });

    // Each single bit, and all of them, must survive a decoding followed by
    // an encoding; a field in the wrong place would lose or move one.
    ts.test ("Decode and encode", [] (mt::test_case& t)
      {
        for (std::uint32_t w = 1; w != 0; w <<= 1)
          expect_hex (t, felix::Instruction::decode (w).encode (), w,
                      "decoded and encoded again");
        expect_hex (t, felix::Instruction::decode (0xFFFFFFFF).encode (),
                    0xFFFFFFFF, "decoded and encoded again");
      });
  }

  void
  check_addresses (mt::suite& ts)
  {
    // p. 101: an operand address below 64 is a register byte. LD1,1 7 loads
    // byte 3 of R1 into byte 0 of R1.
    ts.test ("Register bytes p. 101", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (1, 0x11223344);
        step (t, cpu, code (LD1, 1, lit (7)), "00NN");
        expect_hex (t, reg (cpu, 1), 0x44223344, "R1");
      });

    // p. 99: at most 5 levels of indirect addressing. Five levels must load
    // the operand; the sixth must trap, and change nothing.
    ts.test ("Indirect levels p. 99", [] (mt::test_case& t)
      {
        auto chain = [] (int levels)
          {
            Cpu cpu = machine ();
            for (int k = 0; k < levels; ++k)
              {
                const std::uint32_t next
                    = data + 4 * static_cast<std::uint32_t> (k + 1);
                put (cpu, data + 4 * static_cast<std::uint32_t> (k),
                     { next | (k + 1 < levels ? 0x80000000 : 0) });
              }
            put (cpu, data + 4 * static_cast<std::uint32_t> (levels),
                 { 0x77 });
            return cpu;
          };
        Cpu five = chain (5);
        t.expect (
            attempt (five, code (LD4, 0, { 0, 14, -1, true })).completed ())
            << "completed";
        expect_hex (t, reg (five, 0), 0x77, "reg(five, 0)");
        Cpu six = chain (6);
        const auto result = attempt (six, code (LD4, 0, { 0, 14, -1, true }));
        t.expect (result.trap == felix::Trap::indirect_levels)
            << "trap: indirect levels";
        expect_hex (t, reg (six, 0), 0, "reg(six, 0)");
        expect_hex (t, six.p (), program, "six.p()");
      });

    // Fig. 3.4: an indirect word has its own base register, and the index is
    // added once, after the last level.
    ts.test ("Base in the indirect word, fig. 3.4", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (9, data + 0x40);
        cpu.storage.set_reg (3, 8);
        put (cpu, data, { 0x10000010 }); // B = 1 (R9), address 10: data + 50
        put (cpu, data + 0x58, { 0xABCD });
        t.expect (
            attempt (cpu, code (LD4, 0, { 0, 14, 3, true })).completed ())
            << "completed";
        expect_hex (t, reg (cpu, 0), 0xABCD, "R0");
      });

    // p. 100 and 101: an address that is not a multiple of the size of the
    // operand is truncated. Only 18 bits address the memory, but the immediate
    // instructions use 24 bits.
    ts.test ("Truncation p. 101", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 0x11223344, 0x55667788 });
        step (t, cpu, code (LD4, 0, at (3)), "00NN");
        expect_hex (t, reg (cpu, 0), 0x11223344, "R0");
        step (t, cpu, code (LDL2, 0, at (7)), "00NN");
        expect_hex (t, reg (cpu, 0), 0x7788, "R0");
        step (t, cpu, code (LD8, 2, at (7)), "00NN");
        expect_hex (t, reg (cpu, 3), 0x55667788, "R3");
        cpu.storage.set_reg (9, 0x00FC0000); // only 18 bits address memory...
        step (t, cpu, code (LD4, 0, { data, 9, -1, false }), "00NN");
        expect_hex (t, reg (cpu, 0), 0x11223344, "R0");
        step (t, cpu, code (LD4I, 0, { data, 9, -1, false }),
              "NNNN"); // ...but 24 are immediate
        expect_hex (t, reg (cpu, 0), 0x00FC0000 | data, "R0");
      });

    // p. 184: BRU 0,R and BRU *4*R are equivalent, so an indirect word must
    // be able to hold a return address above 64K. This is the evidence for
    // assumptions::indirect_address_bits.
    ts.test ("Indirect address above 64K p. 184", [] (mt::test_case& t)
      {
        for (const auto word : { code (BRU, 0, lit (0, 8)),
                                 code (BRU, 0, { 4 * 8, 0, -1, true }) })
          {
            Cpu cpu = machine ();
            cpu.storage.set_reg (8, 0x2A000);
            step (t, cpu, word, "NNNN");
            expect_hex (t, cpu.p (), 0x2A000, "P");
          }
      });
  }
} // namespace

static mt::static_suite ts_words{ "Addressing - instruction words", tr,
                                  check_words };
static mt::static_suite ts_addresses{ "Addressing - calculated address", tr,
                                      check_addresses };

// ----------------------------------------------------------------------------
