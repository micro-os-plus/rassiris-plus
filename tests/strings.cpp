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
  // The parameters of TRTL and TRTR (figure 3.51).
  struct test_word
  {
    bool m1 = false;
    bool m4 = false;
    bool e = false;
    bool f = false;
    bool g = false;
    bool h = false;
    unsigned mask = 0xFF;
    unsigned criterion = 0;

    std::uint32_t
    word () const
    {
      return (m1 ? 0x08000000u : 0) | (m4 ? 0x01000000u : 0)
             | (e ? 0x00080000u : 0) | (f ? 0x00040000u : 0)
             | (g ? 0x00020000u : 0) | (h ? 0x00010000u : 0) | mask << 8
             | criterion;
    }
  };

  void
  check_moves (mt::suite& ts)
  {
    // p. 172: the example, with a string of 4 characters.
    ts.test ("MVSR p. 172", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_bytes (cpu, 0x5800, "C1C2C3C4C5C6");
        put_bytes (cpu, 0x5900, "F1F2F3F4F5F6");
        cpu.storage.set_reg (0, 0x00005800);
        cpu.storage.set_reg (1, 4);
        step (t, cpu, code (MVSR, 0, lit (0x5900)), "NNNN");
        expect_bytes (t, cpu, 0x5900, "C1C2C3C4F5F6");
        expect_bytes (t, cpu, 0x5800, "C1C2C3C4C5C6");
        expect_hex (t, reg (cpu, 0), 0x5804, "R0");
        expect_hex (t, reg (cpu, 1), 0x5904, "R1");
      });

    // p. 171: the addresses are those of the right ends. The bits 0 to 13 of
    // R are ignored, and are 0 at the end (figure 3.46).
    ts.test ("MVSL p. 171", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_bytes (cpu, 0x5800, "0102030405");
        cpu.storage.set_reg (6, 0xFFFC5803);
        cpu.storage.set_reg (7, 3);
        step (t, cpu, code (MVSL, 6, lit (0x5904)), "NNNN");
        expect_bytes (t, cpu, 0x5900, "000002030400");
        expect_hex (t, reg (cpu, 6), 0x5800, "R6");
        expect_hex (t, reg (cpu, 7), 0x5901, "R7");
      });

    // The strings that overlap: the direction decides whether the string is
    // moved, or its beginning is repeated.
    ts.test ("Overlapping strings", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        auto move = [&] (Op op, std::uint32_t from, std::uint32_t to)
          {
            put_bytes (cpu, 0x5800, "0102030405060708");
            cpu.storage.set_reg (0, from);
            cpu.storage.set_reg (1, 4);
            run_one (t, cpu, code (op, 0, lit (to)));
          };
        move (MVSR, 0x5800, 0x5801);
        expect_bytes (t, cpu, 0x5800, "0101010101060708");
        move (MVSR, 0x5800, 0x5802);
        expect_bytes (t, cpu, 0x5800, "0102010201020708");
        move (MVSL, 0x5803, 0x5804);
        expect_bytes (t, cpu, 0x5800, "0101020304060708");
        move (MVSR, 0x5802, 0x5800);
        expect_bytes (t, cpu, 0x5800, "0304050605060708");
      });

    // p. 174: the example; the operand is the last byte of the address.
    ts.test ("CYBR p. 174", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_bytes (cpu, data, "F1F2F3F4F5F6F7F8");
        run_one (t, cpu, code (LD4I, 2, at (0)));
        run_one (t, cpu, code (LD4I, 3, lit (5)));
        step (t, cpu, code (CYBR, 2, lit (0x40)), "NNNN");
        expect_bytes (t, cpu, data, "4040404040F6F7F8");
        expect_hex (t, reg (cpu, 2), data + 5, "R2");
        expect_hex (t, reg (cpu, 3), 0, "R3");
      });

    // p. 173: to the left; the other bits of the address have no effect.
    ts.test ("CYBL p. 173", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_bytes (cpu, data, "F1F2F3F4F5");
        cpu.storage.set_reg (4, 0xFFFC0000 | (data + 3));
        cpu.storage.set_reg (5, 2);
        step (t, cpu, code (CYBL, 4, lit (0x125C)), "NNNN");
        expect_bytes (t, cpu, data, "F1F25C5CF5");
        expect_hex (t, reg (cpu, 4), data + 1, "R4");
        expect_hex (t, reg (cpu, 5), 0, "R5");
      });

    // p. 170: the longest string. An indexed instruction uses R0 and R1.
    ts.test ("Longest string", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (0, 0x10000);
        cpu.storage.set_reg (1, 65535);
        cpu.storage.set_reg (9, 0xC0);
        cpu.storage.write (0x1FFFF, 1, 0x77);
        run_one (t, cpu, code (CYBR, 0, lit (1, 9)));
        expect_bytes (t, cpu, 0x1FFFE, "C177");
        expect_bytes (t, cpu, 0x10000, "C1");
        expect_hex (t, reg (cpu, 0), 0x1FFFF, "R0");
      });
  }

  void
  check_limits (mt::suite& ts)
  {
    // p. 169 and 170: a null length, or an address below 64, for any of the
    // strings, has no effect.
    ts.test ("No effect", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_bytes (cpu, data, "F1F2F3");
        auto attempt_with = [&] (Op op, std::uint32_t from,
                                 std::uint32_t length, std::uint32_t to)
          {
            cpu.storage.set_reg (2, from);
            cpu.storage.set_reg (3, length);
            step (t, cpu, code (op, 2, lit (to)), "NNNN");
            expect_hex (t, reg (cpu, 2), from, "R2");
            expect_hex (t, reg (cpu, 3), length, "R3");
          };
        for (Op op : { MVSL, MVSR, CYBL, CYBR })
          attempt_with (op, 0xABCD0000 | data, 0, data + 1);
        for (Op op : { MVSL, MVSR, CPSL, CPSR })
          {
            attempt_with (op, 63, 2, data);
            attempt_with (op, data, 2, 63);
          }
        for (Op op : { CYBL, CYBR })
          attempt_with (op, 60, 2, 0x40);
        expect_bytes (t, cpu, data, "F1F2F3");
        expect_hex (t, reg (cpu, 15), 0, "R15");

        put (cpu, data + 8, { 0x08000000 });
        cpu.storage.set_reg (0, 40);
        cpu.storage.set_reg (1, 5);
        step (t, cpu, code (TRTR, 0, at (8)), "NNNN");
        expect_hex (t, reg (cpu, 1), 5, "R1");
      });

    // p. 169: an address below 64 during the execution. Below the beginning
    // of the memory, and after its end, the registers follow.
    ts.test ("Stop in the middle", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (2, 0x3FFFF);
        cpu.storage.set_reg (3, 3);
        step (t, cpu, code (MVSR, 2, lit (0x2000)), "NNNN");
        expect_hex (t, reg (cpu, 2), 0x3FFFF, "R2");
        expect_hex (t, reg (cpu, 3), 0x00010002, "R3");

        put_bytes (cpu, 64, "A0A1A2A3");
        cpu.storage.set_reg (2, 0xFF000042); // 66
        cpu.storage.set_reg (3, 5);
        step (t, cpu, code (MVSL, 2, at (4)), "NNNN");
        expect_bytes (t, cpu, data, "0000A0A1A2");
        expect_hex (t, reg (cpu, 2), 0xFF000042, "R2");
        expect_hex (t, reg (cpu, 3), 0x00030002, "R3");

        cpu.storage.set_reg (2, 0x3FFFE);
        cpu.storage.set_reg (3, 7);
        cpu.storage.set_reg (0, 0x12345678);
        step (t, cpu, code (CYBR, 2, lit (0xEE)), "NNNN");
        expect_bytes (t, cpu, 0x3FFFE, "EEEE");
        expect_hex (t, reg (cpu, 0), 0x12345678, "R0");
        expect_hex (t, reg (cpu, 3), 0x00020005, "R3");

        // The comparison leaves the flags of the last two characters.
        put_bytes (cpu, data, "A0A1A2");
        cpu.storage.set_reg (2, data + 2);
        cpu.storage.set_reg (3, 9);
        cpu.set_flags (0b0111);
        step (t, cpu, code (CPSL, 2, lit (66)), "1NN0");
        expect_hex (t, reg (cpu, 2), data + 2, "R2");
        expect_hex (t, reg (cpu, 3), 0x00030006, "R3");
      });

    ts.test ("Undocumented", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put (cpu, data, { 0x08000000 });
        for (unsigned r = 0; r < 4; ++r)
          cpu.storage.set_reg (r, data + 1);
        for (Op op : { MVSL, MVSR, CYBL, CYBR, CPSL, CPSR })
          expect_undocumented (t, cpu, code (op, 3, at (0)), "odd register");
        expect_undocumented (t, cpu, code (TRTR, 1, at (0)), "register 1");
        expect_undocumented (t, cpu, code (TRTL, 0, lit (60)),
                             "parameters in a register");
        cpu.storage.set_reg (1, 0x00010001);
        for (Op op : { MVSL, MVSR, CYBL, CYBR, CPSL, CPSR, TRTL, TRTR })
          expect_undocumented (t, cpu, code (op, 0, at (0)),
                               "left half of the length");
        cpu.storage.set_reg (1, 0);
        for (Op op : { CPSL, CPSR, TRTL, TRTR })
          expect_undocumented (t, cpu, code (op, 0, at (0)), "null length");
      });
  }

  void
  check_comparisons (mt::suite& ts)
  {
    // p. 177 and 178: the example.
    ts.test ("CPSR p. 177", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_bytes (cpu, data,
                   "00000000F3F3"
                   "000000F3F3F3");
        run_one (t, cpu, code (LD4I, 0, at (0)));
        run_one (t, cpu, code (LD4I, 1, lit (6)));
        step (t, cpu, code (CPSR, 0, at (6)), "0NN1");
        expect_hex (t, reg (cpu, 0), data + 6, "R0");
        expect_hex (t, reg (cpu, 1), 3, "R1");
      });

    // The first difference decides, from the right for CPSL. The characters
    // have no sign. Figure 3.49 has the three results.
    ts.test ("Directions and results p. 175", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_bytes (cpu, data,
                   "80017F55"
                   "7F018055");
        auto compare
            = [&] (Op op, unsigned first, unsigned second, unsigned length,
                   std::string_view flags, unsigned equal)
          {
            const unsigned end = op == CPSL ? length - 1 : 0;
            cpu.storage.set_reg (2, 0xFFFC0000 | (data + first + end));
            cpu.storage.set_reg (3, length);
            cpu.set_flags (0b0110);
            step (t, cpu, code (op, 2, at (second + end)), flags);
            expect_hex (t, reg (cpu, 2),
                        op == CPSL ? data + first - 1 : data + first + length,
                        "R2");
            expect_hex (t, reg (cpu, 3), equal, "R3");
          };
        compare (CPSR, 0, 4, 4, "0110", 0);
        compare (CPSL, 0, 4, 4, "0111", 1);
        compare (CPSR, 4, 0, 4, "0111", 0);
        compare (CPSL, 4, 0, 4, "0110", 1);
        compare (CPSR, 0, 0, 4, "1110", 4);
        compare (CPSL, 4, 4, 1, "1110", 1);
      });

    // The length has 16 bits, and the end of the memory is followed by the
    // registers, which stop the comparison (p. 169).
    ts.test ("Lengths of a comparison", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (2, 0x10000);
        cpu.storage.set_reg (3, 0xFFFF);
        step (t, cpu, code (CPSR, 2, lit (0x8000)), "1NN0");
        expect_hex (t, reg (cpu, 2), 0x1FFFF, "R2");
        expect_hex (t, reg (cpu, 3), 0xFFFF, "R3");

        cpu.storage.set_reg (2, 0x3FFFF);
        cpu.storage.set_reg (3, 3);
        step (t, cpu, code (CPSR, 2, lit (0x8000)), "1NN0");
        expect_hex (t, reg (cpu, 2), 0x3FFFF, "R2");
        expect_hex (t, reg (cpu, 3), 0x00010002, "R3");
      });
  }

  void
  check_translations (mt::suite& ts)
  {
    // The stop conditions, from the comparisons of the table 3.3, written as
    // such, and not as the formula of p. 180. The parameters E = 0 and F = 0
    // give the number of characters before the one that stops (table 3.7).
    ts.test ("Conditions, table 3.3", [] (mt::test_case& t)
      {
        const auto expected = [] (const test_word& p, unsigned x, unsigned y)
          {
            if (!p.g)
              return p.m1 ? (p.m4 ? x <= y : x == y) : (p.m4 ? x < y : false);
            return p.m1 ? (p.m4 ? x > y : x != y) : (p.m4 ? x >= y : true);
          };
        Cpu cpu = machine ();
        put_bytes (cpu, data + 4, "10203000");
        for (unsigned bits = 0; bits < 8; ++bits)
          for (unsigned criterion : { 0x1Fu, 0x20u, 0x21u })
            {
              test_word p;
              p.m1 = bits & 4;
              p.m4 = bits & 2;
              p.g = bits & 1;
              p.criterion = criterion;
              put (cpu, data, { p.word () });
              cpu.storage.set_reg (0, data + 5);
              cpu.storage.set_reg (1, 2);
              run_one (t, cpu, code (TRTR, 0, at (0)));
              const bool first = expected (p, 0x20, criterion);
              const bool second = expected (p, 0x30, criterion);
              expect_hex (t, reg (cpu, 1), first ? 0 : second ? 1 : 2, "R1");
              const unsigned last = first ? 0x20 : 0x30;
              expect_hex (t, cpu.flags (),
                          (last == criterion ? 8u : 0u) | (first ? 2u : 0u)
                              | (last < criterion ? 1u : 0u),
                          "the flags");
            }
      });

    // The registers at the end (tables 3.4 to 3.7), for a stop at each
    // character, and for none, in both directions. D is 0 when the stop is at
    // the last one (p. 180).
    ts.test ("Registers, tables 3.4 to 3.7", [] (mt::test_case& t)
      {
        constexpr unsigned l = 5;
        for (Op op : { TRTL, TRTR })
          for (unsigned bits = 0; bits < 4; ++bits)
            for (unsigned n = 1; n <= l + 1; ++n) // l + 1 is for no stop
              {
                Cpu cpu = machine ();
                test_word p;
                p.m1 = true;
                p.criterion = 0x99;
                p.e = bits & 2;
                p.f = bits & 1;
                put (cpu, data, { p.word () });
                const std::uint32_t origin = 0x2000;
                const int sign = op == TRTL ? -1 : 1;
                const auto place = [&] (unsigned i)
                  {
                    return origin
                           + static_cast<std::uint32_t> (
                               sign * static_cast<int> (i));
                  };
                if (n <= l)
                  cpu.storage.write (place (n - 1), 1, 0x99);
                cpu.storage.set_reg (0, 0xFF000000 | origin);
                cpu.storage.set_reg (1, l);
                step (t, cpu, code (op, 0, at (0)),
                      n > l   ? "0N01"
                      : n < l ? "1N10"
                              : "1N00");
                const unsigned done = n > l ? l : p.f ? n : n - 1;
                expect_hex (t, reg (cpu, 0), p.e ? place (done) : origin,
                            "R0");
                expect_hex (t, reg (cpu, 1), p.e ? l - done : done, "R1");
              }
      });

    // p. 181: the character is replaced with that from the table. The test is
    // done before or after the translation (H), and the last character is
    // translated only when F is 1.
    ts.test ("Translation p. 181", [] (mt::test_case& t)
      {
        for (Op op : { TRTL, TRTR })
          for (unsigned bits = 0; bits < 4; ++bits)
            {
              Cpu cpu = machine ();
              // The table adds 1 to each character.
              for (unsigned c = 0; c < 256; ++c)
                cpu.storage.write (0x3000 + c, 1, c + 1);
              put_bytes (cpu, 0x2000, "0102030405");
              test_word p;
              p.m1 = true;
              p.f = bits & 2;
              p.h = bits & 1;
              p.criterion = 3;
              put (cpu, data, { p.word () });
              const bool left = op == TRTL;
              cpu.storage.set_reg (0, left ? 0x2004 : 0x2000);
              cpu.storage.set_reg (1, 5);
              cpu.storage.set_reg (3, 0xFFFC3000);
              step (t, cpu, code (op, 3, at (0)), "1N10");
              // It stops at 03, or at the character that becomes 03, which is
              // 02; F = 1 also translates it.
              const unsigned found = p.h ? 2 : 3;
              std::string text;
              for (unsigned c = 1; c <= 5; ++c)
                {
                  const bool before = left ? c > found : c < found;
                  text += "0";
                  text += static_cast<char> (
                      '0' + c + (before || (c == found && p.f) ? 1 : 0));
                }
              expect_bytes (t, cpu, 0x2000, text);
            }
      });

    // The mask selects the bits that are compared (p. 179).
    ts.test ("Mask p. 179", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        test_word p;
        p.m1 = true;
        p.mask = 0x0F;
        p.criterion = 0xF5;
        put (cpu, data, { p.word () });
        put_bytes (cpu, data + 4, "F0C1D535");
        cpu.storage.set_reg (0, data + 4);
        cpu.storage.set_reg (1, 4);
        step (t, cpu, code (TRTR, 0, at (0)), "1N10");
        expect_hex (t, reg (cpu, 1), 2, "R1");
      });

    // p. 169: an address below 64, of the string or of the table, ends the
    // instruction.
    ts.test ("Stop in the middle", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        test_word p; // no stop by the test
        p.criterion = 0x20;
        put (cpu, data, { p.word () });
        put_bytes (cpu, 64, "1020");
        cpu.storage.set_reg (0, 65);
        cpu.storage.set_reg (1, 4);
        cpu.set_flags (0b0010);
        step (t, cpu, code (TRTL, 0, at (0)), "0N01");
        expect_hex (t, reg (cpu, 0), 65, "R0");
        expect_hex (t, reg (cpu, 1), 0x00020002, "R1");

        // The table begins at 0, so only the characters from 40 are valid.
        put_bytes (cpu, 0x2000, "44400000");
        put_bytes (cpu, 0x44, "E4");
        cpu.storage.set_reg (0, 0x2000);
        cpu.storage.set_reg (1, 4);
        cpu.storage.set_reg (5, 0);
        step (t, cpu, code (TRTR, 5, at (0)), "0N00");
        expect_bytes (t, cpu, 0x2000, "E4100000");
        expect_hex (t, reg (cpu, 1), 0x00020002, "R1");
      });

    // The same limits. The addresses have 18 bits: that of the parameters and
    // that of the table can also pass over the end of the memory.
    ts.test ("Limits", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        test_word p; // no stop by the test
        put (cpu, data, { p.word (), 0x00040010 });
        cpu.storage.set_reg (0, 0xFFFD0000);
        cpu.storage.set_reg (1, 0xFFFF);
        cpu.set_flags (0b0010);
        step (t, cpu, code (TRTR, 0, at (0)), "1N00");
        expect_hex (t, reg (cpu, 0), 0x10000, "R0");
        expect_hex (t, reg (cpu, 1), 0xFFFF, "R1");

        cpu.storage.set_reg (0, 0x3FFFF);
        cpu.storage.set_reg (1, 3);
        cpu.set_flags (0b0010);
        step (t, cpu, code (TRTR, 0, at (0)), "1N00");
        expect_hex (t, reg (cpu, 0), 0x3FFFF, "R0");
        expect_hex (t, reg (cpu, 1), 0x00010002, "R1");

        // Nothing is done when the first address is that of a register.
        put_bytes (cpu, 0x2000, "20");
        cpu.storage.set_reg (0, 0x2000);
        cpu.storage.set_reg (1, 1);
        cpu.storage.set_reg (5, 0x3FFF0);
        cpu.set_flags (0b0110);
        step (t, cpu, code (TRTR, 5, at (0)), "NNNN");
        expect_bytes (t, cpu, 0x2000, "20");
        expect_hex (t, reg (cpu, 1), 1, "R1");

        expect_undocumented (t, cpu, code (TRTR, 0, indirect (at (4))),
                             "the parameters in the registers");
      });
  }
} // namespace

static mt::static_suite ts_moves{ "Strings - moves and copies, p. 170", tr,
                                  check_moves };
static mt::static_suite ts_string_limits{ "Strings - limits, p. 169", tr,
                                          check_limits };
static mt::static_suite ts_string_comparisons{ "Strings - comparisons, p. 175",
                                               tr, check_comparisons };
static mt::static_suite ts_translations{
  "Strings - translation and test, p. 178", tr, check_translations
};

// ----------------------------------------------------------------------------
