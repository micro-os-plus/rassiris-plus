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
  // The values where the carries and the signs change.
  constexpr std::uint32_t edge_values[]
      = { 0,      1,      2,      0x00FF, 0x3FFF, 0x4000, 0x7FFE, 0x7FFF,
          0x8000, 0x8001, 0xBFFF, 0xC000, 0xFF00, 0xFFFE, 0xFFFF, 0x1234 };

  void
  check_book_binary (mt::suite& ts)
  {
    // p. 110: 07F2 - 40FF, the example that defines the flags.
    ts.test ("Subtraction p. 110", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (0, 0x07F20000);
        put_half (cpu, data, 0x40FF);
        step (t, cpu, code (SBH2, 0, at (0)), "0101");
        expect_hex (t, reg (cpu, 0) >> 16, 0xC6F3, "left half of R0");
      });

    // p. 130: the operand is an unsigned halfword.
    ts.test ("ADL2 p. 130", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_half (cpu, data, 0xC658);
        cpu.storage.set_reg (0, 0x0BAF9D1D);
        step (t, cpu, code (ADL2, 0, at (0)), "0000");
        expect_hex (t, reg (cpu, 0), 0x0BB06375, "R0");
      });

    // p. 131: the 24-bit immediate operand is made with a base register.
    ts.test ("AD4I p. 131", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (0, 0x0D3B1AF7);
        cpu.storage.set_reg (9, 0x006D0000);
        step (t, cpu, code (AD4I, 0, { 0xC069, 9, -1, false }), "0000");
        expect_hex (t, reg (cpu, 0), 0x0DA8DB60, "R0");
      });

    // p. 133: the memory is incremented by the field Q.
    ts.test ("IC2 p. 133", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_half (cpu, data, 0x96BC);
        step (t, cpu, code (IC2, 11, at (0)), "0100");
        expect_hex (t, mem (cpu, 0, 2), 0x96C7, "memory at data + 0");
      });

    // p. 136: as for AD4I.
    ts.test ("SB4I p. 136", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (0, 0x7FA45B4F);
        cpu.storage.set_reg (9, 0x00B00000);
        step (t, cpu, code (SB4I, 0, { 0x41F2, 9, -1, false }), "0000");
        expect_hex (t, reg (cpu, 0), 0x7EF4195D, "R0");
      });

    // p. 138: a product of fractions; it is shifted left by one position.
    ts.test ("MP2 p. 138", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (0, 0x05240000);
        put_half (cpu, data, 0x0333);
        step (t, cpu, code (MP2, 0, at (0)), "000N");
        expect_hex (t, reg (cpu, 0), 0x0020E458, "R0");
      });

    // p. 140: the same operands as for MP2, without the shift.
    ts.test ("MPU2 p. 140", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (0, 0x05240000);
        put_half (cpu, data, 0x0333);
        step (t, cpu, code (MPU2, 0, at (0)), "0NNN");
        expect_hex (t, reg (cpu, 0), 0x0010722C, "R0");
      });

    // p. 145: B5 with B5, and 9B with DA, compared as unsigned bytes.
    ts.test ("CP1 p. 145", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 0xB5DA0000 });
        cpu.storage.set_reg (0, 0xB5000000);
        step (t, cpu, code (CP1, 0, at (0)), "1NN0");
        cpu.storage.set_reg (0, 0x9B000000);
        step (t, cpu, code (CP1, 0, at (1)), "0NN1");
      });

    // p. 148, example 1: the additions and the increments, in the order of
    // the book, each using the results of the previous ones.
    ts.test ("Example 1 p. 148", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { data + 8, 0, 1, 2, 0xFFFF0000 }); // A1 A2 A3 A4 A5
        step (t, cpu, code (LD4, 0, at (4)), "10NN");
        step (t, cpu, code (AD4I, 0, lit (6)), "0000");
        expect_hex (t, reg (cpu, 0), 6, "R0");
        step (t, cpu, code (ADH2, 0, at (16)), "0100");
        expect_hex (t, reg (cpu, 0), 0xFFFF0006, "R0");
        step (t, cpu, code (AD4, 0, indirect (at (0))), "0100");
        expect_hex (t, reg (cpu, 0), 0xFFFF0007, "R0");
        step (t, cpu, code (ADH2, 0, at (10)), "1001");
        expect_hex (t, reg (cpu, 0), 7, "R0");
        step (t, cpu, code (ADL2, 0, at (16)), "0000");
        expect_hex (t, reg (cpu, 0), 0x00010006, "R0");
        step (t, cpu, code (LD4I, 10, at (8)), "NNNN");
        step (t, cpu, code (AD4, 0, { 4, 10, -1, false }), "0000");
        expect_hex (t, reg (cpu, 0), 0x00010008, "R0");
        step (t, cpu, code (ADH2, 0, lit (8, 10)), "1001");
        expect_hex (t, reg (cpu, 0), 8, "R0");
        step (t, cpu, code (AD4, 10, lit (0)), "0000");
        expect_hex (t, reg (cpu, 10), data + 16, "R10");
        step (t, cpu, code (IC4, 4, at (0)), "0000");
        expect_hex (t, mem (cpu, 0, 4), data + 12, "memory at data + 0");
        step (t, cpu, code (IC2, 7, at (4)), "0000");
        expect_hex (t, mem (cpu, 4, 4), 0x00070000, "memory at data + 4");
        cpu.storage.set_reg (0, data + 16);
        step (t, cpu, code (IC2, 1, { 0, 0, -1, true }), "1001");
        expect_hex (t, mem (cpu, 16, 2), 0, "memory at data + 16");
        step (t, cpu, code (IC2, 15, { 0, 10, -1, false }), "0000");
        expect_hex (t, mem (cpu, 16, 2), 0x000F, "memory at data + 16");
      });

    // p. 149: 7000 + 4000 overflows, and "if mask DB is 0 the last
    // instruction causes a program exception trap". P stays at the instruction
    // (p. 259). That the result is stored is an assumption (A3).
    ts.test ("Overflow trap p. 149", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_half (cpu, data, 0x4000);
        step (t, cpu, code (LD2I, 4, lit (0x7000)), "NNNN");
        step (t, cpu, code (ADH2, 4, at (0)), "0010");
        expect_hex (t, reg (cpu, 4) >> 16, 0xB000, "left half of R4");

        cpu.masks.binary = false;
        cpu.storage.set_reg (4, 0x70000000);
        cpu.set_p (program);
        const auto result = cpu.step ();
        t.expect (result.stop == felix::Stop::trap) << "stop: trap";
        t.expect (result.trap == felix::Trap::binary_overflow)
            << "trap: binary overflow";
        expect_hex (t, cpu.p (), program, "P");
        expect_hex (t, reg (cpu, 4) >> 16, 0xB000, "left half of R4");
      });

    // p. 149 and 150, examples 2 and 3: the subtractions and the comparisons.
    ts.test ("Examples 2 and 3 p. 149", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 4, 4 });
        step (t, cpu, code (LD4, 1, at (0)), "00NN");
        step (t, cpu, code (SB4, 1, at (4)), "1000");
        step (t, cpu, code (SB4I, 1, lit (4)), "0101");
        expect_hex (t, reg (cpu, 1), 0xFFFFFFFC, "R1");
        step (t, cpu, code (LD4I, 0, lit (5, 1)), "NNNN");
        expect_hex (t, reg (cpu, 0), 1, "R0");
        step (t, cpu, code (SBH2, 0, lit (2)), "0101");
        expect_hex (t, reg (cpu, 0), 0xFFFF0001, "R0");

        cpu = machine ();
        put (cpu, data,
             { 0x1FFFF, 0xFFFFFFFF, 0xFFFFFFFF, 1,
               0x04F0700F }); // A1.. A2 A3 A4
        step (t, cpu, code (LD8, 0, at (0)), "00NN");
        expect_hex (t, reg (cpu, 0), 0x0001FFFF, "R0");
        expect_hex (t, reg (cpu, 1), 0xFFFFFFFF, "R1");
        step (t, cpu, code (CP4, 0, at (12)), "0000");
        step (t, cpu, code (CP4, 0, at (8)), "0001");
        step (t, cpu, code (CP2, 0, at (14)), "1000");
        step (t, cpu, code (CP2, 0, at (12)), "0000");
        step (t, cpu, code (CP2, 0, at (8)), "0001");
        step (t, cpu, code (CP1, 0, at (12)), "1NN0");
        step (t, cpu, code (CP1, 0, at (8)), "0NN1");
        step (t, cpu, code (CP1, 1, lit (1)), "0NN0");
        step (t, cpu, code (CP1I, 1, lit (0xFF)), "1NN0");
        step (t, cpu, code (CP1I, 1, lit (100)), "0NN0");
        step (t, cpu, code (LD4, 3, at (16)), "00NN");
        // The book prints `CP2,0 2` with 0101. That compares 0001 with FFFF
        // and gives 0001; the instruction that gives 0101 with these
        // registers is `CP2,3 14`, and R3 was loaded just before for no
        // other reason.
        step (t, cpu, code (CP2, 0, lit (2)), "0001");
        step (t, cpu, code (CP2, 3, lit (14)), "0101");
      });
  }

  void
  check_binary_rules (mt::suite& ts)
  {
    // The flags of every pair of values, against the mathematical definition:
    // S is the sign of the true result, D says that it does not fit in 16
    // bits, and C is the carry, or the borrow, of the unsigned operands.
    ts.test ("Halfword flags", [] (mt::test_case& t)
      {
        for (std::uint32_t x : edge_values)
          {
            for (std::uint32_t y : edge_values)
              {
                const int sx = static_cast<std::int16_t> (x),
                          sy = static_cast<std::int16_t> (y);
                auto flags = [] (int exact, bool carry)
                  {
                    const bool fits = exact >= -32768 && exact <= 32767;
                    return ((exact & 0xFFFF) == 0 ? 8u : 0u)
                           | (exact < 0 ? 4u : 0u) | (fits ? 0u : 2u)
                           | (carry ? 1u : 0u);
                  };
                Cpu cpu = machine ();
                put_half (cpu, data, y);
                cpu.storage.set_reg (0, x << 16 | 0x5A5A);
                run_one (t, cpu, code (ADH2, 0, at (0)));
                expect_hex (t, reg (cpu, 0), (x + y) << 16 | 0x5A5A, "R0");
                expect_hex (t, cpu.flags (), flags (sx + sy, x + y > 0xFFFF),
                            "Z S D C");

                cpu.storage.set_reg (0, x << 16 | 0x5A5A);
                run_one (t, cpu, code (CP2, 0, at (0)));
                expect_hex (t, cpu.flags (), flags (sx - sy, x < y),
                            "Z S D C");
                expect_hex (t, reg (cpu, 0), x << 16 | 0x5A5A, "R0");
                run_one (t, cpu, code (SBH2, 0, at (0)));
                expect_hex (t, reg (cpu, 0), (x - y) << 16 | 0x5A5A, "R0");
                expect_hex (t, cpu.flags (), flags (sx - sy, x < y),
                            "Z S D C");

                run_one (t, cpu, code (LDC2, 0, at (0)));
                expect_hex (t, cpu.flags (), flags (-sy, y != 0), "Z S D C");
              }
          }
      });

    // The carry must cross from the second register to the first one, and the
    // flags are those of 64 bits.
    ts.test ("Doublewords", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 0, 1, 0x7FFFFFFF, 0xFFFFFFFF, 0x80000000, 0 });
        step (t, cpu, code (LD8, 2, at (8)), "00NN");
        step (t, cpu, code (AD8, 2, at (0)),
              "0010"); // the carry crosses into R2
        expect_hex (t, reg (cpu, 2), 0x80000000, "R2");
        expect_hex (t, reg (cpu, 3), 0, "R3");
        step (t, cpu, code (SB8, 2, at (0)), "0110");
        expect_hex (t, reg (cpu, 2), 0x7FFFFFFF, "R2");
        expect_hex (t, reg (cpu, 3), 0xFFFFFFFF, "R3");
        step (t, cpu, code (CP8, 2, at (8)), "1000");
        step (t, cpu, code (CP8, 2, at (0)), "0000");
        step (t, cpu, code (LDC8, 2, at (0)), "0101");
        expect_hex (t, reg (cpu, 2), 0xFFFFFFFF, "R2");
        expect_hex (t, reg (cpu, 3), 0xFFFFFFFF, "R3");
        step (t, cpu, code (LDC8, 2, at (16)), "0011");
        expect_hex (t, reg (cpu, 2), 0x80000000, "R2");
      });

    // p. 130 and 135: with an odd register, AD8 and SB8 are word operations.
    ts.test ("Odd registers p. 130", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 5, 6, 0xFFFFFFFF, 0 });
        cpu.storage.set_reg (1, 5);
        cpu.storage.set_reg (2, 0x22);
        step (t, cpu, code (AD8, 1, at (8)), "0001");
        expect_hex (t, reg (cpu, 1), 4, "R1");
        step (t, cpu, code (SB8, 1, at (4)), "0101");
        expect_hex (t, reg (cpu, 1), 0xFFFFFFFE, "R1");
        expect_hex (t, reg (cpu, 2), 0x22, "R2");
      });

    // p. 132: an indexed increment has no value to add, so it changes only
    // the flags, and does not write in the memory.
    ts.test ("Indexed increment p. 132", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 0xFFFFFFFF });
        cpu.storage.set_reg (1, 0);
        static std::size_t writes;
        writes = 99;
        cpu.on_step = [] (const felix::StepRecord& record)
          { writes = record.writes.size (); };
        step (t, cpu, code (IC4, 0, at (0, 1)), "0100");
        expect_hex (t, writes, 0, "writes");
      });
  }

  void
  check_multiplication (mt::suite& ts)
  {
    // p. 137 to 139: only (-1) x (-1) overflows, and MPU2 sets only Z. The
    // products of all the pairs are compared with those of the fractions,
    // which a double holds exactly.
    ts.test ("Multiplication p. 137", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 0x80000000, 0xFFFFFFFF });
        cpu.storage.set_reg (0, 0x80000000);
        step (t, cpu, code (MP2, 0, at (0)), "001N"); // (-1) x (-1)
        cpu.storage.set_reg (0, 0x80000000);
        step (t, cpu, code (MP4, 0, at (0)), "001N");
        cpu.storage.set_reg (0, 0xFFFF0000);
        step (t, cpu, code (MPU2, 0, at (4)), "0NNN");
        expect_hex (t, reg (cpu, 0), 0xFFFE0001, "R0");
        cpu.storage.set_reg (0, 0x0000FFFF);
        step (t, cpu, code (MPU2, 0, at (4)), "1NNN");

        for (std::uint32_t x : edge_values)
          {
            for (std::uint32_t y : edge_values)
              {
                if (x == 0x8000 && y == 0x8000)
                  continue;
                const double exact = static_cast<std::int16_t> (x) / 32768.0
                                     * static_cast<std::int16_t> (y) / 32768.0;
                put_half (cpu, data, y);
                cpu.storage.set_reg (0, x << 16);
                run_one (t, cpu, code (MP2, 0, at (0)));
                t.expect (static_cast<std::int32_t> (reg (cpu, 0))
                              / 2147483648.0
                          == exact)
                    << "the exact product";
              }
          }
      });

    // p. 140 to 143: quotient x divisor + remainder = dividend, as fractions;
    // the remainder has the sign of the dividend. A quotient that does not
    // fit, and a division by zero, overflow.
    ts.test ("Division p. 140", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        const std::int32_t dividends[]
            = { 0, 1, -1, 1000, -1000, 0x12345678, -0x12345678, 0x3FFFFFFF };
        for (std::int32_t n : dividends)
          {
            for (std::int32_t d :
                 { 0x7FFF, -0x7FFF, -0x8000, 0x4000, 0x2001, 3, -3 })
              {
                const std::int64_t limit = std::int64_t{ d < 0 ? -d : d }
                                           << 16;
                put_half (cpu, data, static_cast<std::uint32_t> (d));
                cpu.storage.set_reg (0, static_cast<std::uint32_t> (n));
                run_one (t, cpu, code (DV2, 0, at (0)));
                const bool overflow
                    = (n < 0 ? -std::int64_t{ n } : n) >= limit;
                t.expect (((cpu.flags () & 2) != 0) == overflow)
                    << "D only when the quotient does not fit";
                if (overflow)
                  continue;
                const std::int64_t q
                    = static_cast<std::int16_t> (reg (cpu, 0) >> 16);
                std::int64_t rest = reg (cpu, 0) & 0xFFFF;
                if (n < 0 && rest != 0)
                  rest -= 0x10000; // its sign is the dividend's
                t.expect (2 * q * d + rest == n)
                    << "quotient x divisor + remainder = dividend";
                t.expect ((rest < 0 ? -rest : rest)
                          < 2 * std::int64_t{ d < 0 ? -d : d })
                    << "the remainder is below the divisor";
                expect_hex (t, cpu.flags () & 12u,
                            q == 0  ? 8u
                            : q < 0 ? 4u
                                    : 0u,
                            "Z and S");
              }
          }
        put_half (cpu, data, 0x4000); // a quotient of exactly 1 does not fit
        cpu.storage.set_reg (0, 0x40000000);
        step (t, cpu, code (DV2, 0, at (0)), "001N");
        put (cpu, data, { 0 }); // by zero
        cpu.storage.set_reg (0, 5);
        step (t, cpu, code (DV2, 0, at (0)), "001N");
        step (t, cpu, code (DVU2, 0, at (0)), "0N1N");
        step (t, cpu, code (DV4, 0, at (0)), "001N");
        expect_hex (t, reg (cpu, 0), 5, "R0");

        put_half (cpu, data, 10);
        cpu.storage.set_reg (0, 1975);
        step (t, cpu, code (DVU2, 0, at (0)), "0N0N");
        expect_hex (t, reg (cpu, 0), 197u << 16 | 5, "R0");
        cpu.storage.set_reg (0, 10u << 16);
        step (t, cpu, code (DVU2, 0, at (0)), "0N1N");

        cpu.masks.binary = false;
        t.expect (attempt (cpu, code (DVU2, 0, at (0))).trap
                  == felix::Trap::binary_overflow)
            << "trap: binary overflow";
      });
  }
} // namespace

static mt::static_suite ts_book_binary{ "Binary - examples of the book", tr,
                                        check_book_binary };
static mt::static_suite ts_binary_rules{ "Binary - rules", tr,
                                         check_binary_rules };
static mt::static_suite ts_multiplication{
  "Binary - multiplication and division", tr, check_multiplication
};

// ----------------------------------------------------------------------------
