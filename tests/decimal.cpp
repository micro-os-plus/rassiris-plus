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
#include <cstdlib>
#include <string>
#include <string_view>
#include <utility>

// ----------------------------------------------------------------------------

using namespace felix;
using namespace felix::tests;
using enum felix::Op;

namespace
{
  // The two zones, in the data area.
  constexpr std::uint32_t zone1 = data;
  constexpr std::uint32_t zone2 = data + 0x40;

  // A packed number, from the text of its value. The digits at the left that
  // do not fit are lost. The arithmetic of the simulator is not used.
  std::string
  packed (long long value, unsigned length, bool negative)
  {
    std::string digits = std::to_string (std::llabs (value));
    const std::size_t places = 2 * length - 1;
    if (digits.size () < places)
      digits.insert (0, places - digits.size (), '0');
    return digits.substr (digits.size () - places) + (negative ? "D" : "C");
  }

  std::string
  packed (long long value, unsigned length)
  {
    return packed (value, length, value < 0);
  }

  // Puts the first number, and the second one with its register R0, and
  // executes an instruction with a direct address.
  struct pair
  {
    Cpu cpu = machine ();

    pair (std::string_view first, std::string_view second)
    {
      cpu.masks.decimal = true;
      put_bytes (cpu, zone1, first);
      put_bytes (cpu, zone2, second);
      cpu.storage.set_reg (
          0,
          static_cast<std::uint32_t> (second.size () / 2 % 16) << 24 | zone2);
    }
  };

  void
  check_result (mt::test_case& t, Op op, std::string_view first,
                std::string_view second, std::string_view flags,
                std::string_view result,
                const location& sl = location::current ())
  {
    pair p{ first, second };
    p.cpu.set_flags (0b1111);
    const auto after = zone2 + static_cast<std::uint32_t> (second.size () / 2);
    put_bytes (p.cpu, after, "EE");
    step (
        t, p.cpu,
        code (op, static_cast<unsigned> (first.size () / 2 % 16), lit (zone1)),
        flags, sl);
    expect_bytes (t, p.cpu, zone1, first, sl);
    expect_bytes (t, p.cpu, zone2, result, sl);
    expect_bytes (t, p.cpu, after, "EE", sl);
  }

  void
  check_book (mt::suite& ts)
  {
    // p. 205: the figure.
    ts.test ("PACK p. 205", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_bytes (cpu, zone2, "F3F9F0F1C5");
        cpu.storage.set_reg (0, zone2);
        cpu.storage.set_reg (1, 5);
        step (t, cpu, code (PACK, 4, lit (zone1)), "000N");
        expect_bytes (t, cpu, zone1, "0039015C");
        expect_bytes (t, cpu, zone2, "F3F9F0F1C5");
      });

    // p. 205: the figure. It prints F0 for the byte before the last one, but
    // the digit is 9, as in the packed number. The digit lost is 0, so it is
    // not an overflow.
    ts.test ("UNPK p. 205", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_bytes (cpu, zone1, "0341799C");
        cpu.storage.set_reg (0, zone2);
        cpu.storage.set_reg (1, 6);
        step (t, cpu, code (UNPK, 4, lit (zone1)), "000N");
        expect_bytes (t, cpu, zone2, "F3F4F1F7F9C9");
        expect_bytes (t, cpu, zone1, "0341799C");
      });

    // The figures of p. 207, 210, and 211.
    ts.test ("ZAD, ADD, and SBD", [] (mt::test_case& t)
      {
        check_result (t, ZAD, "64395C", "00000000", "000N", "0064395C");
        check_result (t, ADD, "50425C", "0976813C", "000N", "1027238C");
        check_result (t, SBD, "08294D", "0093012C", "000N", "0101306C");
      });

    // p. 209: 4 digits to the right.
    ts.test ("SHD p. 209", [] (mt::test_case& t)
      {
        pair p{ "", "9492213C" };
        step (t, p.cpu, code (SHD, 0, lit (0x404)), "000N");
        expect_bytes (t, p.cpu, zone2, "0000949C");
      });

    // p. 213: -75080 / 132 = -568, and the remainder is -104.
    ts.test ("DVD p. 213", [] (mt::test_case& t)
      { check_result (t, DVD, "132C", "000075080D", "010N", "00568D104D"); });

    // p. 214 and 215.
    ts.test ("LDDA p. 215", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.storage.set_reg (0, 0xFFFFFFFF);
        step (t, cpu, code (LDDA, 10, at (0x20)), "NNNN");
        expect_hex (t, reg (cpu, 0), 0x0A000000 | (data + 0x20), "R0");
      });
  }

  void
  check_addresses (mt::suite& ts)
  {
    // Tables 3.10 to 3.12: with an indirect address the length is in the last
    // indirect word, and the register is that of the instruction, or R0 when
    // it is indexed.
    ts.test ("Indirect addresses p. 204", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.masks.decimal = true;
        const std::uint32_t word = data + 0x80;
        put (cpu, word, { 0x80000000 | (word + 4), 0x03000000 | zone1 });

        step (t, cpu, code (LDDA, 5, indirect (lit (word))), "NNNN");
        expect_hex (t, reg (cpu, 5), 0x03000000 | zone1, "R5");
        cpu.storage.set_reg (7, 2);
        step (t, cpu, code (LDDA, 0, indirect (lit (word, 7))), "NNNN");
        expect_hex (t, reg (cpu, 0), 0x03000000 | (zone1 + 2), "R0");

        put_bytes (cpu, zone1, "12345C678D0C");
        cpu.storage.set_reg (5, 0x04000000 | zone2);
        run_one (t, cpu, code (ZAD, 5, indirect (lit (word))));
        expect_bytes (t, cpu, zone2, "0012345C");

        cpu.storage.set_reg (6, zone2);
        cpu.storage.set_reg (7, 5);
        run_one (t, cpu, code (UNPK, 6, indirect (lit (word))));
        expect_bytes (t, cpu, zone2, "F1F2F3F4C5");
        run_one (t, cpu, code (PACK, 6, indirect (lit (word))));
        expect_bytes (t, cpu, zone1, "12345C");

        // SHD: the word is the number of digits, and R6 the number.
        put (cpu, word, { 0x00000001 });
        cpu.storage.set_reg (6, 0x03000000 | zone1);
        run_one (t, cpu, code (SHD, 6, indirect (lit (word))));
        expect_bytes (t, cpu, zone1, "23450C");
        cpu.storage.set_reg (0, 0x03000000 | zone1);
        cpu.storage.set_reg (7, 0x401);
        run_one (t, cpu, code (SHD, 0, indirect (lit (word, 7))));
        expect_bytes (t, cpu, zone1, "00234C");
      });

    // The lengths have 4 bits, and the addresses 18; the bits between them
    // are ignored (figures 3.57 and 3.58).
    ts.test ("Fields of the registers", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        cpu.masks.decimal = true;
        const std::uint32_t word = data + 0x80;
        put (cpu, word, { 0x09FC0000 | zone1 });
        put_bytes (cpu, zone1, "12345678901234567C");
        cpu.storage.set_reg (5, 0x09FC0000 | zone2);
        step (t, cpu, code (ZAD, 5, indirect (lit (word))), "000N");
        expect_bytes (t, cpu, zone2, "12345678901234567C00");
        cpu.storage.set_reg (0, 0x09FC0000 | zone2);
        step (t, cpu, code (SHD, 0, lit (1)), "001N");
        expect_bytes (t, cpu, zone2, "23456789012345670C00");
        cpu.storage.set_reg (0, zone2 - 7); // The length 0 is 16.
        step (t, cpu, code (SHD, 0, lit (1)), "000N");
        expect_bytes (t, cpu, zone2 - 7, "0000000000000234567890123456700C");
        expect_bytes (t, cpu, zone2 - 8, "00");
      });

    // The first address that is not a register, and the bytes after a result.
    ts.test ("First address of the memory", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_bytes (cpu, 64, "123C");
        put_bytes (cpu, zone2, "0000EEEE");
        cpu.storage.set_reg (0, 0x02000000 | zone2);
        step (t, cpu, code (ZAD, 2, lit (64)), "000N");
        expect_bytes (t, cpu, zone2, "123CEEEE");
        cpu.storage.set_reg (0, zone2);
        cpu.storage.set_reg (1, 3);
        step (t, cpu, code (UNPK, 2, lit (64)), "000N");
        expect_bytes (t, cpu, zone2, "F1F2C3EE");
        put_bytes (cpu, 64, "0000EEEE");
        step (t, cpu, code (PACK, 2, lit (64)), "000N");
        expect_bytes (t, cpu, 64, "123CEEEE");
      });

    // p. 203: the length 16 is written as 0, and is 31 digits; a zoned number
    // can also have 31.
    ts.test ("Longest numbers p. 203", [] (mt::test_case& t)
      {
        const std::string one = "1234567890123456789012345678901C";
        const std::string nines = "9999999999999999999999999999999C";
        check_result (t, ZAD, one, std::string (32, '0'), "000N", one);
        check_result (t, ADD, "1C", nines, "001N",
                      std::string (31, '0') + "C");
        check_result (t, SBD, nines, one, "010N",
                      "8765432109876543210987654321098D");
        check_result (t, MPD, "9C", "0" + std::string (30, '1') + "C", "000N",
                      "0" + std::string (30, '9') + "C");
        // The quotient has at most 29 digits, and the second one has 30.
        check_result (t, DVD, "7C", "0234567890123456789012345678901C", "000N",
                      "33509698589065255573192239843C0C");
        check_result (t, DVD, "7C", one, "001N", one);

        Cpu cpu = machine ();
        std::string zoned;
        for (std::size_t i = 0; i < 30; ++i)
          zoned += std::string{ "F" } + one[i];
        zoned += "C1";
        put_bytes (cpu, zone2, zoned);
        cpu.storage.set_reg (0, zone2);
        cpu.storage.set_reg (1, 0xFFFFFFE0 | 31); // only the last 5 bits
        step (t, cpu, code (PACK, 0, lit (zone1)), "000N");
        expect_bytes (t, cpu, zone1, one);
        put_bytes (cpu, zone2, std::string (62, '0'));
        step (t, cpu, code (UNPK, 0, lit (zone1)), "000N");
        expect_bytes (t, cpu, zone2, zoned);
      });

    // p. 203, 206, and 209: an address below 64, or a null length of the
    // zoned number, has no effect.
    ts.test ("No effect", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_bytes (cpu, zone1, "123C");
        for (Op op : { PACK, UNPK, ZAD, ADD, SBD, CPD, MPD, DVD })
          {
            cpu.storage.set_reg (1, 2);
            cpu.storage.set_reg (0, 0x02000000 | 40);
            step (t, cpu, code (op, 2, lit (zone1)), "NNNN");
            cpu.storage.set_reg (0, 0x02000000 | zone1);
            step (t, cpu, code (op, 2, lit (40)), "NNNN");
          }
        cpu.storage.set_reg (1, 0xFFFFFFE0);
        for (Op op : { PACK, UNPK })
          step (t, cpu, code (op, 2, lit (zone1)), "NNNN");
        expect_bytes (t, cpu, zone1, "123C");
        expect_hex (t, reg (cpu, 10), 0, "R10");
      });

    ts.test ("Undocumented", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_bytes (cpu, zone1, "123C");
        cpu.storage.set_reg (0, 0x02000000 | zone1);
        cpu.storage.set_reg (1, 2);
        for (Op op : { LDDA, PACK, UNPK, ZAD, ADD, SBD, CPD, MPD, DVD, SHD })
          expect_undocumented (t, cpu, code (op, 0, lit (zone1, 9)),
                               "direct and indexed");
        put (cpu, 0x2000, { 0x02000000 | zone1 });
        for (Op op : { PACK, UNPK })
          {
            cpu.storage.set_reg (3, zone1);
            cpu.storage.set_reg (4, 2);
            expect_undocumented (t, cpu, code (op, 3, indirect (lit (0x2000))),
                                 "odd register");
          }
        cpu.storage.set_reg (0, 0x02000000 | 0x3FFFF);
        for (Op op : { PACK, UNPK, ZAD, ADD, SBD, CPD, MPD, DVD })
          expect_undocumented (t, cpu, code (op, 2, lit (zone1)),
                               "the end of the memory");
        expect_undocumented (t, cpu, code (SHD, 0, lit (1)),
                             "the end of the memory");
        cpu.storage.set_reg (0, 0x02000000 | 40);
        expect_undocumented (t, cpu, code (SHD, 0, lit (1)), "a register");

        // The last place in the memory is valid.
        cpu.storage.set_reg (0, 0x02000000 | 0x3FFFE);
        step (t, cpu, code (ZAD, 2, lit (zone1)), "000N");
        expect_bytes (t, cpu, 0x3FFFE, "123C");
      });

    // The wrong digits and signs, in each of the zones.
    ts.test ("Wrong numbers", [] (mt::test_case& t)
      {
        for (const char* wrong : { "A23C", "1A3C", "12FC", "1239", "1230" })
          {
            for (Op op : { UNPK, ZAD, ADD, SBD, CPD, MPD, DVD })
              {
                pair p{ wrong, "000000123C" };
                p.cpu.storage.set_reg (1, 3);
                expect_undocumented (t, p.cpu, code (op, 2, lit (zone1)),
                                     wrong);
              }
            for (Op op : { ADD, SBD, CPD, MPD, DVD })
              {
                pair p{ "1C", wrong };
                expect_undocumented (t, p.cpu, code (op, 1, lit (zone1)),
                                     wrong);
              }
            pair p{ "", wrong };
            expect_undocumented (t, p.cpu, code (SHD, 0, lit (1)), wrong);
          }
        for (const char* wrong : { "F1FAC1", "F1F2CA", "F1F292" })
          {
            pair p{ "0000", wrong };
            p.cpu.storage.set_reg (1, 3);
            expect_undocumented (t, p.cpu, code (PACK, 2, lit (zone1)), wrong);
          }
      });
  }

  void
  check_transfers (mt::suite& ts)
  {
    // Table 3.9: the signs. The result always has C or D. Only the zone of
    // the last byte is the sign.
    ts.test ("Signs p. 202", [] (mt::test_case& t)
      {
        const std::string signs = "ABCDEF";
        for (char sign : signs)
          {
            const bool minus = sign == 'B' || sign == 'D';
            const std::string number = std::string{ "012" } + sign;
            const std::string result = minus ? "012D" : "012C";
            const char* const flags = minus ? "010N" : "000N";
            check_result (t, ZAD, number, "FFFF", flags, result);

            pair p{ "FFFF", std::string{ "40F1" } + sign + "2" };
            p.cpu.storage.set_reg (1, 3);
            step (t, p.cpu, code (PACK, 2, lit (zone1)), flags);
            expect_bytes (t, p.cpu, zone1, result);

            pair s{ "", number };
            step (t, s.cpu, code (SHD, 0, lit (0)), flags);
            expect_bytes (t, s.cpu, zone2, result);

            pair u{ number, "FFFFFF" };
            u.cpu.storage.set_reg (1, 3);
            step (t, u.cpu, code (UNPK, 2, lit (zone1)), flags);
            expect_bytes (t, u.cpu, zone2, minus ? "F0F1D2" : "F0F1C2");
          }
      });

    // Figures 3.57, 3.58, and 3.60: a null number keeps its sign, in S too.
    // Only the loss of a digit that is not 0 is an overflow, and then Z is 0,
    // even if the digits that remain are.
    ts.test ("Lengths and overflow", [] (mt::test_case& t)
      {
        check_result (t, ZAD, "000D", "FFFFFF", "110N", "00000D");
        check_result (t, ZAD, "00123C", "FFFF", "000N", "123C");
        check_result (t, ZAD, "45123D", "FFFF", "011N", "123D");
        check_result (t, ZAD, "45000C", "FFFF", "001N", "000C");
        check_result (t, ZAD, "01000D", "FFFF", "011N", "000D");

        auto pack = [&] (std::string_view from, unsigned length,
                         std::string_view flags, std::string_view result)
          {
            pair p{ "", from };
            p.cpu.storage.set_reg (
                1, static_cast<std::uint32_t> (from.size () / 2));
            step (t, p.cpu, code (PACK, length, lit (zone1)), flags);
            expect_bytes (t, p.cpu, zone1, result);
          };
        pack ("F1F2F3F4D5", 2, "011N", "345D");
        pack ("F0F0F3F4D5", 2, "010N", "345D");
        pack ("C0", 1, "100N", "0C");
        pack ("F1F0D0", 1, "011N", "0D");

        auto unpack = [&] (std::string_view from, unsigned length,
                           std::string_view flags, std::string_view result)
          {
            pair p{ from, "" };
            p.cpu.storage.set_reg (1, length);
            step (t, p.cpu,
                  code (UNPK, static_cast<unsigned> (from.size () / 2),
                        lit (zone1)),
                  flags);
            expect_bytes (t, p.cpu, zone2, result);
          };
        unpack ("12345D", 3, "011N", "F3F4D5");
        unpack ("00345D", 3, "010N", "F3F4D5");
        unpack ("345C", 5, "000N", "F0F0F3F4C5");
        unpack ("100C", 2, "001N", "F0C0");
        unpack ("0D", 1, "110N", "D0");
      });

    // p. 208: all the shifts of some numbers, compared with the text of the
    // digits, moved.
    ts.test ("Shifts p. 208", [] (mt::test_case& t)
      {
        for (const std::string digits :
             { "0012340", "1000000", "0000001", "9876543", "0000000" })
          for (bool minus : { false, true })
            for (unsigned count = 0; count < 32; ++count)
              for (bool right : { false, true })
                {
                  const std::size_t n = std::min<std::size_t> (count, 7);
                  const std::string kept
                      = right ? digits.substr (0, 7 - n) : digits.substr (n);
                  const std::string lost
                      = right ? digits.substr (7 - n) : digits.substr (0, n);
                  const std::string zeros (n, '0');
                  const std::string sign = minus ? "D" : "C";
                  const bool null = digits == "0000000";
                  const bool kept_null
                      = kept.find_first_not_of ('0') == std::string::npos;
                  const bool overflow
                      = !right
                        && lost.find_first_not_of ('0') != std::string::npos;

                  // Only the bit 21, and the last 5, have a meaning.
                  const std::uint32_t shift = code (
                      SHD, 0, lit (0xFBE0 | (right ? 0x400 : 0) | count));
                  pair p{ "", digits + sign };
                  if (right && kept_null && !null)
                    {
                      expect_undocumented (t, p.cpu, shift,
                                           "all the digits lost");
                      continue;
                    }
                  step (t, p.cpu, shift,
                        std::string{ null ? "1" : "0" } + (minus ? "1" : "0")
                            + (overflow ? "1" : "0") + "N");
                  expect_bytes (t, p.cpu, zone2,
                                (right ? zeros + kept : kept + zeros) + sign);
                }
      });
  }

  void
  check_arithmetic (mt::suite& ts)
  {
    // The sums, the differences, the comparisons, the products, and the
    // quotients of some numbers, compared with the arithmetic of the host,
    // for all the lengths up to 4 and 3 bytes.
    ts.test ("Arithmetic", [] (mt::test_case& t)
      {
        const long long values[]
            = { 0,   1,    -1,  5,     -7,   9,    -10,   99,
                100, -123, 999, -1000, 4567, 9999, 12345, -99999 };
        auto fits = [] (long long value, unsigned length)
          {
            return std::to_string (std::llabs (value)).size ()
                   <= 2 * length - 1;
          };
        auto flags = [] (long long value, bool overflow)
          {
            return std::string{ value == 0 ? "1" : "0" }
                   + (value < 0 ? "1" : "0") + (overflow ? "1" : "0") + "N";
          };
        for (long long x : values)
          for (long long y : values)
            for (unsigned lx = 1; lx <= 3; ++lx)
              for (unsigned ly = 1; ly <= 4; ++ly)
                {
                  if (!fits (x, lx) || !fits (y, ly))
                    continue;
                  const std::string first = packed (x, lx);
                  const std::string second = packed (y, ly);
                  auto sum = [&] (Op op, long long value)
                    {
                      const std::string kept = packed (value, ly);
                      const bool null
                          = kept.find_first_not_of ('0') == kept.size () - 1;
                      check_result (t, op, first, second,
                                    flags (value, !fits (value, ly)),
                                    null ? packed (0, ly) : kept);
                    };
                  sum (ADD, y + x);
                  sum (SBD, y - x);
                  check_result (t, CPD, first, second, flags (y - x, false),
                                second);

                  // p. 213: the quotient and the remainder, or an overflow.
                  // The signs are given even to the null ones.
                  const std::string quotient
                      = x != 0 && ly > lx
                            ? packed (y / x, ly - lx, (x < 0) != (y < 0))
                            : "";
                  if (quotient.empty () || !fits (y / x, ly - lx))
                    check_result (t, DVD, first, second, "001N", second);
                  else
                    check_result (t, DVD, first, second,
                                  std::string{ y / x == 0 ? "1" : "0" }
                                      + ((x < 0) != (y < 0) ? "1" : "0")
                                      + "0N",
                                  quotient + packed (y % x, lx, y < 0));
                }
      });

    // The smallest product that does not fit.
    ts.test ("Product of 1000", [] (mt::test_case& t)
      {
        pair p{ "002C", "500C" };
        step (t, p.cpu, code (MPD, 2, lit (zone1)), "001N");
      });

    // p. 212: the product. With enough zeros before the multiplicand it is
    // stored; when it does not fit, nothing is.
    ts.test ("Products p. 212", [] (mt::test_case& t)
      {
        check_result (t, MPD, "012C", "0000123D", "010N", "0001476D");
        check_result (t, MPD, "999C", "0000999C", "000N", "0998001C");
        check_result (t, MPD, "099D", "0009999D", "000N", "0989901C");
        check_result (t, MPD, "00012C", "00012C", "000N", "00144C");
        check_result (t, MPD, "000D", "0000123C", "110N", "0000000D");
        check_result (t, MPD, "123D", "0000000D", "100N", "0000000C");
        check_result (t, MPD, "100C", "0001000C", "000N", "0100000C");
        check_result (t, MPD, "999C", "0099999C", "001N", "0099999C");
        check_result (t, MPD, "99999C", "999C", "001N", "999C");
        check_result (t, MPD, "9C", "9D", "001N", "9D");

        // There are not enough zeros, but the product fits.
        using texts = std::pair<std::string_view, std::string_view>;
        for (const auto& [first, second] :
             { texts{ "2C", "3C" }, texts{ "012C", "012C" },
               texts{ "123C", "0C" }, texts{ "300C", "0033333C" } })
          {
            pair p{ first, second };
            expect_undocumented (
                t, p.cpu,
                code (MPD, static_cast<unsigned> (first.size () / 2),
                      lit (zone1)),
                "not enough zeros");
          }
      });

    // The trap depends on the mask DD only, and the result is already stored;
    // MPD and DVD do not store it (p. 209). The sign of the null remainder is
    // plus, while S is that of the real result (p. 210).
    ts.test ("Decimal overflow trap", [] (mt::test_case& t)
      {
        auto overflow
            = [&] (Op op, std::string_view first, std::string_view second,
                   std::string_view flags, std::string_view result)
          {
            pair p{ first, second };
            p.cpu.masks.decimal = false;
            p.cpu.masks.binary = true;
            const StepResult r = attempt (
                p.cpu, code (op, static_cast<unsigned> (first.size () / 2),
                             lit (zone1)));
            t.expect (r.stop == Stop::trap && r.trap == Trap::decimal_overflow)
                << "the trap";
            t.expect (mt::eq (r.message, std::string{ "decimal overflow" }))
                << "the message";
            expect_hex (t, p.cpu.p (), program, "P");
            t.expect (mt::eq (flags_to_string (p.cpu.flags ()),
                              std::string{ flags }))
                << "ZSDC";
            expect_bytes (t, p.cpu, zone2, result);
          };
        overflow (ADD, "2C", "999C", "0010", "001C");
        overflow (ADD, "1D", "999D", "0110", "000C");
        overflow (SBD, "1C", "999D", "0110", "000C");
        overflow (ZAD, "01000D", "FF", "0110", "0D");
        overflow (MPD, "9C", "999C", "0010", "999C");
        overflow (DVD, "0C", "00999C", "0010", "00999C");

        // The mask DB has no effect, and no overflow means no trap.
        pair p{ "1C", "998C" };
        p.cpu.masks = {};
        step (t, p.cpu, code (ADD, 1, lit (zone1)), "0000");
        expect_bytes (t, p.cpu, zone2, "999C");
      });

    // p. 220: a number can be packed over itself, and an operand can be the
    // same as the other one.
    ts.test ("The same zone", [] (mt::test_case& t)
      {
        Cpu cpu = machine ();
        put_bytes (cpu, zone1, "F4F2");
        cpu.storage.set_reg (0, zone1);
        cpu.storage.set_reg (1, 2);
        step (t, cpu, code (PACK, 2, lit (zone1)), "000N");
        expect_bytes (t, cpu, zone1, "042C");
        step (t, cpu, code (UNPK, 2, lit (zone1)), "000N");
        expect_bytes (t, cpu, zone1, "F4C2");

        put_bytes (cpu, zone1, "042C");
        cpu.storage.set_reg (0, 0x02000000 | zone1);
        step (t, cpu, code (ADD, 2, lit (zone1)), "000N");
        expect_bytes (t, cpu, zone1, "084C");
        step (t, cpu, code (SBD, 2, lit (zone1)), "100N");
        expect_bytes (t, cpu, zone1, "000C");
      });
  }
} // namespace

static mt::static_suite ts_decimal_book{ "Decimal - examples of the book", tr,
                                         check_book };
static mt::static_suite ts_decimal_addresses{
  "Decimal - addresses and lengths, p. 203", tr, check_addresses
};
static mt::static_suite ts_decimal_transfers{
  "Decimal - transfers and shifts, p. 203", tr, check_transfers
};
static mt::static_suite ts_decimal_arithmetic{ "Decimal - arithmetic, p. 209",
                                               tr, check_arithmetic };

// ----------------------------------------------------------------------------
