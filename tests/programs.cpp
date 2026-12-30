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

#include <algorithm>
#include <utility>

// ----------------------------------------------------------------------------

using namespace felix;
using namespace felix::tests;
using enum felix::Op;

namespace
{
  // The tables for the programs that find the maximum: mixed, all negative,
  // increasing, and decreasing.
  constexpr std::int16_t tables[][10]
      = { { 3, -7, 300, 12, 299, -300, 0, 1, 2, 3 },
          { -5, -4, -9, -8, -30000, -4, -6, -7, -100, -5 },
          { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 },
          { 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 } };

  void
  put_table (Cpu& cpu, const std::int16_t (&table)[10])
  {
    for (std::uint32_t i = 0; i < 10; ++i)
      put_half (cpu, data + 2 * i, static_cast<std::uint16_t> (table[i]));
  }

  void
  check_arithmetic_programs (mt::suite& ts)
  {
    // p. 150: the products of signed integers, with the shift that removes
    // the unused bit of the fractional product.
    ts.test ("Multiply integers p. 150", [] (mt::test_case& t)
      {
        const std::int32_t values[][2]
            = { { 123, -45 }, { -9999, 9999 }, { -7, -8 }, { 0, -5 } };
        for (const auto& [x, y] : values)
          {
            Cpu cpu = machine ({ code (LDH2, 0, at (2)), code (MP2, 0, at (0)),
                                 code (SH4, 0, lit (0x601)) });
            put_half (cpu, data, static_cast<std::uint32_t> (y));
            put_half (cpu, data + 2, static_cast<std::uint32_t> (x));
            run_all (t, cpu, 3);
            expect_hex (t, reg (cpu, 0), static_cast<std::uint32_t> (x * y),
                        "R0");

            const std::int64_t wide_x = x * 77777, wide_y = y * 1234;
            cpu = machine ({ code (LD4, 0, at (4)), code (MP4, 0, at (0)),
                             code (SH8, 0, lit (0x601)),
                             code (ST8, 0, at (8)) });
            put (cpu, data,
                 { static_cast<std::uint32_t> (wide_y),
                   static_cast<std::uint32_t> (wide_x) });
            run_all (t, cpu, 4);
            expect_hex (t, mem (cpu, 8, 8),
                        static_cast<std::uint64_t> (wide_x * wide_y),
                        "memory at data + 8");
          }
      });

    // p. 151: the quotient and the remainder of halfwords. The remainder of
    // this program is computed with DVU2, so it is correct only for a dividend
    // that is not negative; the quotient is checked with all the signs.
    ts.test ("Divide halfwords p. 151", [] (mt::test_case& t)
      {
        for (const auto& [x, y] :
             { std::pair{ 1234, 100 }, { 9999, 7 }, { 5, 9999 }, { 0, 3 } })
          {
            Cpu cpu = machine (
                { code (LDH2, 0, at (2)), code (SH4, 0, lit (0x610)),
                  code (ST4, 0, lit (4)), code (SH4, 0, lit (0x201)),
                  code (DV2, 0, at (0)), code (STH2, 0, at (4)),
                  code (DVU2, 1, at (0)), code (LDH2, 0, lit (6)),
                  code (STH2, 0, at (6)) });
            cpu.masks.binary = false;
            put_half (cpu, data, static_cast<std::uint32_t> (y));
            put_half (cpu, data + 2, static_cast<std::uint32_t> (x));
            run_all (t, cpu, 9);
            expect_hex (t, mem (cpu, 4, 2), static_cast<std::uint32_t> (x / y),
                        "memory at data + 4");
            expect_hex (t, mem (cpu, 6, 2), static_cast<std::uint32_t> (x % y),
                        "memory at data + 6");
          }
        for (const auto& [x, y] :
             { std::pair{ -1234, 100 }, { 1234, -100 }, { -1234, -100 } })
          {
            Cpu cpu = machine (
                { code (LDH2, 0, at (2)), code (SH4, 0, lit (0x610)),
                  code (SH4, 0, lit (0x201)), code (DV2, 0, at (0)),
                  code (STH2, 0, at (4)) });
            cpu.masks.binary = false;
            put_half (cpu, data, static_cast<std::uint32_t> (y));
            put_half (cpu, data + 2, static_cast<std::uint32_t> (x));
            run_all (t, cpu, 5);
            expect_hex (t, mem (cpu, 4, 2),
                        static_cast<std::uint32_t> (x / y) & 0xFFFF,
                        "memory at data + 4");
          }
      });

    // p. 151 and 152: the complete program, with the reconstruction of the
    // sign of the remainder.
    ts.test ("Divide words p. 151", [] (mt::test_case& t)
      {
        const std::int32_t values[][2]
            = { { 123456789, 1000 },  { -123456789, 1000 },
                { 123456789, -1000 }, { -123456789, -1000 },
                { -1000, 10 },        { 7, 123456 },
                { -7, 123456 },       { 0, 5 },
                { 2147483647, 2 } };
        for (const auto& [x, y] : values)
          {
            Cpu cpu = machine (
                { code (LD4, 0, at (4)), code (LD2I, 1, lit (0)),
                  code (SH8, 0, lit (0x61F)), code (DV4, 0, at (0)),
                  code (ST4, 0, at (8)), code (LD4, 0, lit (4)),
                  code (BCT, 8, lit (program + 40)), code (LD4, 0, at (4)),
                  code (SH4, 0, lit (0x101)), code (SH8, 0, lit (0x401)),
                  code (ST4, 1, at (12)) });
            cpu.masks.binary = false;
            put (cpu, data,
                 { static_cast<std::uint32_t> (y),
                   static_cast<std::uint32_t> (x) });
            run_all (t, cpu, 11);
            expect_hex (t, mem (cpu, 8, 4), static_cast<std::uint32_t> (x / y),
                        "memory at data + 8");
            expect_hex (t, mem (cpu, 12, 4),
                        static_cast<std::uint32_t> (x % y),
                        "memory at data + 12");
          }
      });

    // p. 154: the next multiple of 8.
    ts.test ("Round up to 8 p. 154", [] (mt::test_case& t)
      {
        Cpu cpu = machine ({ code (LD4, 0, at (0)), code (AD4I, 0, lit (7)),
                             code (EX4, 0, at (4)) });
        put (cpu, data, { 0x12345, 0xFFFFFFF8 });
        run_all (t, cpu, 3);
        expect_hex (t, reg (cpu, 0), 0x12348, "R0");
      });

    // p. 160: a multiplication by 10 with shifts.
    ts.test ("Times ten p. 160", [] (mt::test_case& t)
      {
        Cpu cpu = machine ({ code (LD4, 1, lit (0)), code (SH4, 0, lit (3)),
                             code (SH4, 1, lit (1)), code (AD4, 1, lit (0)) });
        cpu.storage.set_reg (0, 1975);
        run_all (t, cpu, 4);
        expect_hex (t, reg (cpu, 1), 19750, "R1");
      });

    // p. 162: the remainder of a division by 8.
    ts.test ("Remainder by 8 p. 162", [] (mt::test_case& t)
      {
        // The book prints SRL2,0 12. The remainder occupies 3 bits of 16, so
        // the shift must be 13; with 12 the next bit comes along.
        for (std::uint32_t x : { 0u, 5u, 1975u, 80007u })
          {
            Cpu cpu = machine (
                { code (SH4, 0, lit (0x503)), code (SH2, 0, lit (0x40D)) });
            cpu.storage.set_reg (0, x);
            run_all (t, cpu, 2);
            expect_hex (t, reg (cpu, 0) >> 16, x % 8, "left half of R0");
          }
      });
  }

  void
  check_other_programs (mt::suite& ts)
  {
    // p. 165 and 166, example 1: set a bit counted from the left, and clear a
    // bit counted from the right, for the 32 positions.
    ts.test ("Set and clear a bit p. 165", [] (mt::test_case& t)
      {
        for (std::uint32_t n = 0; n < 32; ++n)
          {
            Cpu cpu = machine (
                { code (LD4I, 0, lit (1)), code (SH4, 0, lit (0x501, 1)),
                  code (MG4, 0, at (0)), code (ST4, 0, at (0)),
                  code (LD4, 0, at (4)), code (SH4, 0, lit (0x501, 1)),
                  code (EX2, 0, at (8)), code (SH4, 0, lit (0x101, 1)),
                  code (ST4, 0, at (4)) });
            put (cpu, data, { 0x00FF1234, 0x00FF1234, 0x7FFF0000 });
            cpu.storage.set_reg (1, n);
            run_all (t, cpu, 9);
            expect_hex (t, mem (cpu, 0, 4), 0x00FF1234u | 0x80000000u >> n,
                        "memory at data + 0"); // counted from the left
            expect_hex (t, mem (cpu, 4, 4), 0x00FF1234u & ~(1u << n),
                        "memory at data + 4"); // counted from the right
          }
      });

    // p. 166 and 167, example 2: a table of relative addresses.
    ts.test ("Relative addresses p. 166", [] (mt::test_case& t)
      {
        Cpu cpu = machine ({ code (LD4, 1, at (0)), code (SH4, 1, lit (1)),
                             code (LDL2, 0, at (4, 1)), code (AD4I, 0, at (4)),
                             code (ST4, 0, { 0, 10, -1, false }),
                             code (ST4, 0, { 4 * 10, 0, -1, true }) });
        put (cpu, data, { 2, 0x00100020, 0x00300040 });
        cpu.storage.set_reg (10, data + 0x40);
        run_all (t, cpu, 6);
        expect_hex (t, mem (cpu, 0x40, 4), data + 4 + 0x30,
                    "memory at data + 0x40");
      });

    // p. 187: 0, 1, or 2 for a null, positive, or negative value, with
    // branches, and then with a shift.
    ts.test ("Sign to number p. 187", [] (mt::test_case& t)
      {
        for (const auto& [value, want] :
             { std::pair{ 0u, 0u }, { 5u, 1u }, { 0x80000001u, 2u } })
          {
            Cpu cpu = machine (
                { code (LD4I, 0, lit (0)), code (LD4, 1, lit (4 * 1)),
                  code (BCT, 8, lit (program + 24)), code (LD4I, 0, lit (1)),
                  code (BCF, 12, lit (program + 24)),
                  code (LD4I, 0, lit (2)) });
            cpu.storage.set_reg (1, value);
            run_all (t, cpu, 6);
            expect_hex (t, reg (cpu, 0), want, "R0");

            cpu = machine ({ code (LD4, 0, lit (4 * 1)),
                             code (BCT, 8, lit (program + 16)),
                             code (SH4, 1, lit (0x41F)),
                             code (LD4I, 0, lit (1, 1)) });
            cpu.storage.set_reg (1, value);
            run_all (t, cpu, 4);
            expect_hex (t, reg (cpu, 0), want, "R0");
          }
      });

    // p. 189 and 190, example 1: the maximum of a table.
    ts.test ("Maximum p. 189", [] (mt::test_case& t)
      {
        for (const auto& table : tables)
          {
            const auto want = static_cast<std::uint16_t> (
                *std::max_element (table, table + 10));
            Cpu cpu = machine (
                { code (LD4I, 9, lit (0)), code (LDH2, 0, at (0, 9)),
                  code (AD4I, 9, lit (2)), code (CP4, 9, at (20)),
                  code (BCT, 8, lit (program + 32)), code (CP2, 0, at (0, 9)),
                  code (BCF, 4, lit (program + 8)),
                  code (BRU, 0, lit (program + 4)) });
            put_table (cpu, table);
            put (cpu, data + 20, { 20 });
            run_all (t, cpu, 8);
            expect_hex (t, reg (cpu, 0) >> 16, want, "left half of R0");
          }
      });

    // p. 190: the same, with an index that increases from -20 to 0.
    ts.test ("Maximum, negative index p. 190", [] (mt::test_case& t)
      {
        for (const auto& table : tables)
          {
            const auto want = static_cast<std::uint16_t> (
                *std::max_element (table, table + 10));
            Cpu cpu = machine (
                { code (LD4, 9, at (24)), code (LDH2, 0, at (20, 9)),
                  code (IC4, 2, lit (9 * 4)),
                  code (BCF, 4, lit (program + 28)), code (CP2, 0, at (20, 9)),
                  code (BCF, 4, lit (program + 8)),
                  code (BRU, 0, lit (program + 4)) });
            put_table (cpu, table);
            put (cpu, data + 24, { static_cast<std::uint32_t> (-20) });
            run_all (t, cpu, 7);
            expect_hex (t, reg (cpu, 0) >> 16, want, "left half of R0");
          }
      });

    // p. 191, example 2: the bits of a word in the reverse order, in a loop
    // closed by BDF, and then by an increment.
    ts.test ("Reverse the bits p. 191", [] (mt::test_case& t)
      {
        auto reversed = [] (std::uint32_t x)
          {
            std::uint32_t y = 0;
            for (int i = 0; i < 32; ++i)
              y |= (x >> i & 1) << (31 - i);
            return y;
          };
        for (std::uint32_t x : { 0x12345678u, 1u, 0xFFFFFFFEu })
          {
            Cpu cpu = machine (
                { code (LD4, 2, at (0)), code (SH4, 0, lit (0x101)),
                  code (SH8, 0, lit (0x401)), code (SH4, 0, lit (0x001)),
                  code (BDF, 2, lit (program + 4)) });
            put (cpu, data, { 0x1000001F });
            cpu.storage.set_reg (0, x);
            run_all (t, cpu, 5);
            expect_hex (t, reg (cpu, 1), reversed (x), "R1");

            cpu = machine (
                { code (LD2I, 2, lit (0xFFE0)), code (SH4, 0, lit (0x101)),
                  code (SH8, 0, lit (0x401)), code (SH4, 0, lit (0x001)),
                  code (IC2, 1, lit (4 * 2)),
                  code (BCF, 8, lit (program + 4)) });
            cpu.storage.set_reg (0, x);
            run_all (t, cpu, 6);
            expect_hex (t, reg (cpu, 1), reversed (x), "R1");
          }
      });

    // p. 191 and 192, example 3: a program that changes the code of one of its
    // instructions, NOP into BRU, so that a sequence runs only once.
    ts.test ("Altered instruction p. 192", [] (mt::test_case& t)
      {
        Cpu cpu = machine (
            { code (BCT, 0, lit (program + 12)), code (IC4, 1, at (0)),
              code (IC2, 3, lit (program)), code (LD4I, 5, lit (0)) });
        for (int pass = 0; pass < 3; ++pass)
          {
            cpu.set_p (program);
            run_all (t, cpu, 4);
          }
        expect_hex (t, mem (cpu, 0, 4), 1, "memory at data + 0");
        expect_hex (t, cpu.storage.fetch (program),
                    code (BRU, 0, lit (program + 12)),
                    "the instruction in memory");

        cpu = machine ({ code (BCF, 0, lit (program + 8)),
                         code (IC4, 1, at (0)),
                         code (IC2, 1, lit (program)) });
        for (int pass = 0; pass < 2; ++pass)
          {
            cpu.set_p (program);
            run_all (t, cpu, 3);
          }
        expect_hex (t, mem (cpu, 0, 4), 1, "memory at data + 0");
      });
  }
} // namespace

static mt::static_suite ts_arithmetic_programs{ "Programs - arithmetic", tr,
                                                check_arithmetic_programs };
static mt::static_suite ts_other_programs{
  "Programs - bits, tables, and loops", tr, check_other_programs
};

// ----------------------------------------------------------------------------
