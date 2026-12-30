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
  check_logic (mt::suite& ts)
  {
    // p. 154: the intersection of the left halves.
    ts.test ("EX2 p. 154", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (0, 0xB52D0000);
        put_half (cpu, data, 0x8B78);
        step (t, cpu, code (EX2, 0, at (0)), "01NN");
        expect_hex (t, reg (cpu, 0), 0x81280000, "R0");
      });

    // p. 155: the union of the left halves.
    ts.test ("MG2 p. 155", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (0, 0x58A70000);
        put_half (cpu, data, 0x3649);
        step (t, cpu, code (MG2, 0, at (0)), "00NN");
        expect_hex (t, reg (cpu, 0), 0x7EEF0000, "R0");
      });

    // p. 156: the exclusive or of the left halves.
    ts.test ("EO2 p. 156", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (0, 0x943D0000);
        put_half (cpu, data, 0xB609);
        step (t, cpu, code (EO2, 0, at (0)), "00NN");
        expect_hex (t, reg (cpu, 0), 0x22340000, "R0");
      });

    // The word forms, and the right half that EX2 must not change.
    ts.test ("Words, and the right half", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 0xFF00FF00 });
        cpu.storage.set_reg (0, 0x0FF00FF0);
        step (t, cpu, code (EX4, 0, at (0)), "00NN");
        expect_hex (t, reg (cpu, 0), 0x0F000F00, "R0");
        step (t, cpu, code (MG4, 0, at (0)), "01NN");
        expect_hex (t, reg (cpu, 0), 0xFF00FF00, "R0");
        step (t, cpu, code (EO4, 0, at (0)), "10NN");
        cpu.storage.set_reg (
            0, 0xFFFF1234); // the halfword forms keep the right half
        step (t, cpu, code (EX2, 0, at (2)), "01NN");
        expect_hex (t, reg (cpu, 0), 0xFF001234, "R0");
      });
  }

  void
  check_shifts (mt::suite& ts)
  {
    // p. 159, SLL2,7 5.
    ts.test ("SLL2 p. 159", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (7, 0x1E710000);
        step (t, cpu, code (SH2, 7, lit (0x005)), "01NN");
        expect_hex (t, reg (cpu, 7), 0xCE200000, "R7");
      });

    // p. 160, SRL4,0 3.
    ts.test ("SRL4 p. 160", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (0, 0xD8F8B147);
        step (t, cpu, code (SH4, 0, lit (0x403)), "00NN");
        expect_hex (t, reg (cpu, 0), 0x1B1F1628, "R0");
      });

    // p. 161, SLC2,0 4.
    ts.test ("SLC2 p. 161", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (0, 0x96080000);
        step (t, cpu, code (SH2, 0, lit (0x104)), "00NN");
        expect_hex (t, reg (cpu, 0), 0x60890000, "R0");
      });

    // p. 163, SLA2,3 4: the sign bit does not move.
    ts.test ("SLA2 p. 163", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (3, 0x02DB0000);
        step (t, cpu, code (SH2, 3, lit (0x204)), "000N");
        expect_hex (t, reg (cpu, 3), 0x2DB00000, "R3");
      });

    // p. 164, SRA4,5 7: the sign is propagated.
    ts.test ("SRA4 p. 164", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (5, 0x861963CC);
        step (t, cpu, code (SH4, 5, lit (0x607)), "01NN");
        expect_hex (t, reg (cpu, 5), 0xFF0C32C7, "R5");
      });

    // The doubleword shifts in all the directions, the halfword shifts that
    // must not change the right half, and the counts larger than the operand.
    // A numeric left shift sets D when a lost bit differs from the sign, even
    // if the later ones do not.
    ts.test ("Rules", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        auto shifted = [&] (felix::Op op, std::uint32_t left,
                            std::uint32_t right, std::uint32_t how)
          {
            cpu.storage.set_reg (2, left);
            cpu.storage.set_reg (3, right);
            run_one (t, cpu, code (op, 2, lit (how)));
            return std::uint64_t{ reg (cpu, 2) } << 32 | reg (cpu, 3);
          };
        expect_hex (t, shifted (SH8, 0x12345678, 0x9ABCDEF0, 0x004),
                    0x23456789ABCDEF00, "SLL8 4");
        expect_hex (t, shifted (SH8, 0x12345678, 0x9ABCDEF0, 0x404),
                    0x0123456789ABCDEF, "SRL8 4");
        expect_hex (t, shifted (SH8, 0x12345678, 0x9ABCDEF0, 0x108),
                    0x3456789ABCDEF012, "SLC8 8");
        expect_hex (t, shifted (SH8, 0x12345678, 0x9ABCDEF0, 0x508),
                    0xF0123456789ABCDE, "SRC8 8");
        expect_hex (t, shifted (SH8, 0x82345678, 0x9ABCDEF0, 0x608),
                    0xFF823456789ABCDE, "SRA8 8");
        expect_hex (t, shifted (SH2, 0x12345678, 0, 0x104) >> 32, 0x23415678,
                    "SLC2 4 keeps the right half"); // right half kept
        expect_hex (t, shifted (SH2, 0x12345678, 0, 0x514) >> 32, 0x41235678,
                    "SRC2 20 is 4 modulo 16"); // 20 = 4 modulo 16
        expect_hex (t, shifted (SH4, 0x12345678, 0, 0x03F) >> 32, 0,
                    "SLL4 63");
        expect_hex (t, shifted (SH4, 0x80000000, 0, 0x63F) >> 32, 0xFFFFFFFF,
                    "SRA4 63");
        expect_hex (t, shifted (SH4, 0x12345678, 0, 0x100) >> 32, 0x12345678,
                    "SLC4 0");

        cpu.storage.set_reg (1, 0xC0000000);
        step (t, cpu, code (SH4, 1, lit (0x201)),
              "010N"); // the lost bit equals the sign
        expect_hex (t, reg (cpu, 1), 0x80000000, "R1");
        step (t, cpu, code (SH4, 1, lit (0x201)), "011N"); // now it does not
        cpu.storage.set_reg (1, 0x40000001);
        step (t, cpu, code (SH4, 1, lit (0x201)), "001N");
        expect_hex (t, reg (cpu, 1), 2, "R1");
        cpu.storage.set_reg (1, 0x40000000);
        step (t, cpu, code (SH4, 1, lit (0x202)),
              "101N"); // lost by the first of two steps
        expect_hex (t, shifted (SH2, 0x80000000, 0, 0x614) >> 32, 0xFFFF0000,
                    "count above the width");
        expect_hex (t, shifted (SH2, 0x7FFF0000, 0, 0x414) >> 32, 0,
                    "SRL2 20");
      });
  }

  void
  check_normalisation (mt::suite& ts)
  {
    // p. 165, SN2,0 3: one shift is enough, and the 2 that were not used are
    // stored in the left half of the next register.
    ts.test ("SN2 p. 165", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (0, 0xD9B50000);
        cpu.storage.set_reg (1, 0);
        step (t, cpu, code (SH2, 0, lit (0x803)), "01N0");
        expect_hex (t, reg (cpu, 0), 0xB36A0000, "R0");
        expect_hex (t, reg (cpu, 1) >> 16, 2, "left half of R1");
      });

    // p. 164 and 165: C is set when the count is too small; zero cannot be
    // normalised, but does not set C; with an odd register the count is not
    // stored.
    ts.test ("Rules p. 164", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (2, 0x00001000);
        cpu.storage.set_reg (3, 0xAAAABBBB);
        step (t, cpu, code (SH4, 2, lit (0x81F)), "00N0");
        expect_hex (t, reg (cpu, 2), 0x40000000, "R2");
        expect_hex (t, reg (cpu, 3), 0x000DBBBB, "R3"); // 31 - 18
        cpu.storage.set_reg (2, 0x00001000);
        step (t, cpu, code (SH4, 2, lit (0x805)), "00N1"); // count too small
        expect_hex (t, reg (cpu, 2), 0x00020000, "R2");
        expect_hex (t, reg (cpu, 3), 0x0000BBBB, "R3");
        cpu.storage.set_reg (2, 0);
        step (t, cpu, code (SH4, 2, lit (0x805)), "10N0");
        cpu.storage.set_reg (3, 0xFFFFFFFF);
        cpu.storage.set_reg (4, 0x44);
        step (t, cpu, code (SH4, 3, lit (0x83F)), "01N0");
        expect_hex (t, reg (cpu, 3), 0x80000000, "R3");
        expect_hex (t, reg (cpu, 4), 0x44,
                    "R4"); // odd R: the count is not stored
      });
  }
} // namespace

static mt::static_suite ts_logic{ "Logic and shifts - logic", tr,
                                  check_logic };
static mt::static_suite ts_shifts{ "Logic and shifts - shifts", tr,
                                   check_shifts };
static mt::static_suite ts_normalisation{ "Logic and shifts - normalisation",
                                          tr, check_normalisation };

// ----------------------------------------------------------------------------
