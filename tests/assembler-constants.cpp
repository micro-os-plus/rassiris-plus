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

#include "assembler-support.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <tuple>

// ----------------------------------------------------------------------------

using namespace felix;
using namespace felix::tests;

namespace
{
  // The representation on 8 bytes of a value, computed with the arithmetic of
  // the host: a fraction from 1/16 to 1, multiplied by a power of 16, with
  // the excess 64 (p. 221); a negative one is the two's complement.
  std::uint64_t
  floating (double value)
  {
    double fraction = std::fabs (value);
    unsigned power = 64;
    for (; fraction >= 1; fraction /= 16)
      ++power;
    for (; fraction < 1.0 / 16; fraction *= 16)
      --power;
    const std::uint64_t magnitude
        = std::uint64_t{ power } << 56
          | static_cast<std::uint64_t> (std::ldexp (fraction, 56));
    return value < 0 ? 0 - magnitude : magnitude;
  }

  void
  check_integers (mt::suite& ts)
  {
    // p. 35: a value that is too long loses its left part.
    ts.test ("I p. 35", [] (mt::test_case& t)
      {
        const auto object = assemble_lines (" DATA,1,1 I'-320'");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (content (object), "C0")) << "the last byte";
        t.expect (
            mt::eq (messages (object), "2: the value was cut to the length"))
            << "a warning";
        expect_content (t, " DATA,2,2 I'-320'", "FEC0");
        expect_content (t, " DATA,2,2 -320", "FEC0");
        expect_content (t, " DATA,2,2 -256", "FF00");
      });

    // p. 36 and 37: the other bases. S has the complement of the value.
    ts.test ("O, X, and S p. 36", [] (mt::test_case& t)
      {
        expect_content (t, " DATA,2,2 O'777'", "01FF");
        expect_content (t, " DATA,2,2 X'1AF'", "01AF");
        expect_content (t, " DATA,2,2 -S'00FF'", "FF01");
        expect_content (t, " DATA,4,4 X'FFFFFFFF'", "FFFFFFFF");
        expect_content (t, " DATA,8,8 X'0123456789ABCDEF'",
                        "0123456789ABCDEF");
      });

    // p. 37: the digits, and the sign C or D; an even number of digits has a
    // zero before it.
    ts.test ("D p. 37", [] (mt::test_case& t)
      {
        expect_content (t, " DATA,3 D'1376-'", "01376D");
        expect_content (t, " DATA,3 D'-1376'", "01376D");
        expect_content (t, " DATA,2 D'137+'", "137C");
        expect_content (t, " DATA,4 D'137'", "0000137C");
        expect_error (t, " DATA,3 D'-1376-'", "a decimal digit is expected");
        expect_error (t, " DATA,2 X':'", "a hexadecimal digit is expected");
        expect_content (t, " DATA,8 I'9223372036854775807'",
                        "7FFFFFFFFFFFFFFF");
        expect_error (t, " DATA,8 I'9223372036854775808'",
                      "the integer does not fit in a double word");
      });

    // A value is cut when it is not the same as a signed number, and also as
    // one without a sign.
    ts.test ("Values that do not fit", [] (mt::test_case& t)
      {
        const auto cut
            = [&] (const char* value, const char* expected, bool warning)
          {
            const auto object
                = assemble_lines (std::string (" DATA,1 ") + value);
            t.expect (mt::eq (content (object), expected)) << value;
            t.expect (mt::eq (object.messages.size (), warning ? 1u : 0u))
                << value << messages (object);
          };
        cut ("255", "FF", false);
        cut ("256", "00", true);
        cut ("-128", "80", false);
        cut ("-129", "7F", true);
        cut ("-256", "00", true);
        cut ("-0", "00", false);
      });

    // p. 35 to 37: the limits, and the values in expressions, on a word.
    ts.test ("Limits p. 36", [] (mt::test_case& t)
      {
        expect_content (
            t,
            long_statement ("DATA,128", "X'" + std::string (255, 'F') + "'"),
            "0" + std::string (255, 'F'));
        expect_error (
            t,
            long_statement ("DATA,128", "X'" + std::string (256, 'F') + "'"),
            "the constant must have 1 to 255 digits");
        expect_error (t, " DATA X''",
                      "the constant must have 1 to 255 digits");
        expect_content (t, " DATA,16 D'1234567890123456789012345678901'",
                        "1234567890123456789012345678901C");
        expect_error (t, " DATA,16 D'12345678901234567890123456789012'",
                      "a decimal constant must have 1 to 31 digits");
        const auto object = assemble_lines ("A EQU X'FFFFFFFF'\n"
                                            "B EQU D'2147483647'\n"
                                            "C EQU D'2147483648-'\n"
                                            "D EQU -S'5'");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (value_of (t, object, "A"), -1)) << "A";
        t.expect (mt::eq (value_of (t, object, "B"), INT32_MAX)) << "B";
        t.expect (mt::eq (value_of (t, object, "C"), INT32_MIN)) << "C";
        t.expect (mt::eq (value_of (t, object, "D"), -5)) << "D";
        expect_error (t, "A EQU D'2147483648'",
                      "the constant does not fit in a word");
        expect_error (t, "A EQU D'2147483649-'",
                      "the constant does not fit in a word");
        expect_error (t, "A EQU X'100000000'",
                      "the constant does not fit in a word");
      });

    // p. 45: the operands of an expression are numbers on a word, in two's
    // complement, so the least one is -2^31. The bits of a word are accepted
    // only without a sign.
    ts.test ("Negative limits p. 45", [] (mt::test_case& t)
      {
        const auto object = assemble_lines ("A EQU -2147483648\n"
                                            "B EQU I'-2147483648'\n"
                                            "C EQU -X'80000000'\n"
                                            "D EQU D'-2147483648'\n"
                                            "E EQU 4294967295");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (value_of (t, object, "A"), INT32_MIN)) << "A";
        t.expect (mt::eq (value_of (t, object, "B"), INT32_MIN)) << "B";
        t.expect (mt::eq (value_of (t, object, "C"), INT32_MIN)) << "C";
        t.expect (mt::eq (value_of (t, object, "D"), INT32_MIN)) << "D";
        t.expect (mt::eq (value_of (t, object, "E"), -1)) << "E";

        for (const char* value :
             { "-2147483649", "I'-2147483649'", "-4294967295", "-X'80000001'",
               "-X'FFFFFFFF'", "-O'37777777777'", "1+I'-3000000000'" })
          expect_error (t, std::string ("A EQU ") + value,
                        "the constant does not fit in a word");
      });

    // p. 37 and 45: a decimal constant has up to 31 digits, but in an
    // expression it must fit in a word. The first 10 digits of these ones are
    // the limits of a word, followed by other digits.
    ts.test ("Long decimal constants p. 37", [] (mt::test_case& t)
      {
        for (const char* value :
             { "D'-21474836480'", "D'21474836480-'", "D'21474836470'",
               "D'21474836480'", "D'-2147483649'", "D'-42949672960'",
               "D'-2147483648000000000000000000000'",
               "D'9999999999999999999999999999999'" })
          expect_error (t, std::string ("A EQU ") + value,
                        "the constant does not fit in a word");
        const auto object = assemble_lines ("A EQU D'-0000000002147483648'");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (value_of (t, object, "A"), INT32_MIN)) << "A";
      });

    ts.test ("Invalid integers", [] (mt::test_case& t)
      {
        expect_error (t, " DATA,2 O'8'", "an octal digit is expected");
        expect_error (t, " DATA,2 X'G'", "a hexadecimal digit is expected");
        expect_error (t, " DATA,2 I'1A'", "a decimal digit is expected");
        expect_error (t, " DATA,2 I''", "the constant has no digits");
        expect_error (t, " DATA,2 D'1A'", "a decimal digit is expected");
        expect_error (t, " DATA,2 Q'1'", "unknown type of constant: Q");
        expect_error (t, " DATA,2 X'1", "the closing apostrophe is missing");
        expect_error (t, " DATA,8 I'99999999999999999999'",
                      "the integer does not fit in a double word");
      });
  }

  void
  check_fractions (mt::suite& ts)
  {
    // p. 38 and 39: only the fractional part remains, and B is the number of
    // positions to the right.
    ts.test ("FX p. 38", [] (mt::test_case& t)
      {
        expect_content (t, " DATA,4,4 FX'2.75'", "60000000");
        expect_content (t, " DATA,4,4 FX'2.75B2'", "58000000");
        expect_content (t, " DATA,4,4 FX'4'", "00000000");
        expect_content (t, " DATA,4,4 FX'4B3'", "40000000");
        expect_error (t, " DATA,2,2 FX'1'",
                      "a constant FX or FS needs a word");
      });

    // p. 38 and 39: B moves the value to the right, and a negative one to
    // the left. The last bit is 2 to the power -31; what is after it is
    // rounded (assumption A6).
    ts.test ("FX scale factor p. 39", [] (mt::test_case& t)
      {
        expect_content (t, " DATA,4,4 FX'1B31'", "00000001");
        expect_content (t, " DATA,4,4 FX'3B32'", "00000002");
        expect_content (t, " DATA,4,4 FX'1B33'", "00000000");
        expect_content (t, " DATA,4,4 FX'3B33'", "00000001");
        expect_content (t, " DATA,4,4 FX'5B33'", "00000001");
        expect_content (t, " DATA,4,4 FX'0.25B-1'", "40000000");
        expect_content (t, " DATA,4,4 FX'-1B1'", "C0000000");
        // The integer part is lost, with a warning, except for -1, which has
        // a representation.
        for (const auto& [text, expected, warnings] :
             { std::tuple{ "FX'-1'", "80000000", 0u },
               std::tuple{ "FX'1'", "00000000", 1u },
               std::tuple{ "FX'0.75'", "60000000", 0u },
               std::tuple{ "FX'2.75'", "60000000", 1u } })
          {
            const auto object
                = assemble_lines (std::string (" DATA,4,4 ") + text);
            t.expect (mt::eq (content (object), expected)) << text;
            t.expect (mt::eq (object.messages.size (), warnings)) << text;
          }
        expect_error (t, " DATA,4,4 FX'1B'",
                      "one or two digits must follow B");
        expect_error (t, " DATA,4,4 FX'1E123'",
                      "one or two digits must follow E");
      });

    // Table 3.13, p. 222, and the example on p. 221.
    ts.test ("FS p. 221 and 222", [] (mt::test_case& t)
      {
        expect_content (t, " DATA,4,4 FS'512'", "43200000");
        expect_content (t, " DATA,4,4 FS'65280'", "44FF0000");
        expect_content (t, " DATA,4,4 FS'-65280'", "BB010000");
        expect_content (t, " DATA,4,4 FS'0.000732421875'", "3E300000");
        expect_content (t, " DATA,4,4 FS'-0.000732421875'", "C1D00000");
      });

    // The exact values are compared with those computed by the host.
    ts.test ("FL against the host", [] (mt::test_case& t)
      {
        for (const char* text :
             { "1", "0.5", "3.25", "1000", "1048576", "0.0009765625",
               "123456.78125", "255.99609375", "1E3", "125E-3" })
          for (const bool negative : { false, true })
            {
              const double value = std::strtod (text, nullptr);
              char expected[17];
              std::snprintf (expected, sizeof (expected), "%016llX",
                             static_cast<unsigned long long> (
                                 floating (negative ? -value : value)));
              expect_content (t,
                              std::string (" DATA,8,8 FL'")
                                  + (negative ? "-" : "") + text + "'",
                              expected);
            }
        expect_content (t, " DATA,8,8 FL'0'", "0000000000000000");
      });

    // The assumption A6: the rounding is to the nearest. In base 16,
    // 1/10 = 0.1999..., so its last digit becomes A.
    ts.test ("Rounding, A6", [] (mt::test_case& t)
      {
        expect_content (t, " DATA,4,4 FS'0.1'", "4019999A");
        expect_content (t, " DATA,8,8 FL'0.1'", "401999999999999A");
      });

    // p. 221: the characteristic has 7 bits, so the absolute values are from
    // 16 to the power -65 (5.4E-79) to 16 to the power 63 (7.2E75).
    ts.test ("Range p. 221", [] (mt::test_case& t)
      {
        for (const char* text : { "7E75", "1E60", "1E-60", "1E-78", "6E-79" })
          {
            const std::uint64_t value = floating (std::strtod (text, nullptr));
            char expected[9];
            std::snprintf (expected, sizeof (expected), "%08X",
                           static_cast<unsigned> ((value + 0x80000000) >> 32));
            expect_content (t, std::string (" DATA,4,4 FS'") + text + "'",
                            expected);
          }
        for (const char* text : { "8E75", "5E-79" })
          expect_error (
              t, std::string (" DATA,4,4 FS'") + text + "'",
              "the floating point constant is too large or too small");
      });

    ts.test ("Invalid fractions", [] (mt::test_case& t)
      {
        expect_error (t, " DATA,4,4 FL'1'",
                      "a constant FL needs a double word");
        expect_error (t, " DATA,4,4 FS'1E99'",
                      "the floating point constant is too large or too small");
        expect_error (t, " DATA,4,4 FS'.'", "the constant has no digits");
        expect_error (t, " DATA,8,4 FL'1'",
                      "this constant needs a length equal to the alignment");
        expect_error (t, "A EQU FS'1'",
                      "the book does not define the value of FX, FS, and FL "
                      "in expressions");
      });
  }

  void
  check_characters (mt::suite& ts)
  {
    // p. 40, and the codes of annex 2 (p. 331). Two apostrophes are one.
    ts.test ("C p. 40", [] (mt::test_case& t)
      {
        expect_content (t, " TEXT C'AIJRSZ09'", "C1C9D1D9E2E9F0F9");
        expect_content (t, " TEXT 'D''A'", "C47DC1");
        // The assumption A13: annex 2 prints | for 5A too.
        expect_content (t, " TEXT '|!'", "4F5A");
        expect_content (t, " TEXT ' .<(+&$*);-/,%>:#@=?'",
                        "404B4C4D4E505B5C5D5E60616B6C6E7A7B7C7E6F");
        expect_error (t, " TEXT 'a~'", "a character has no code in EBCDIC");
        expect_error (t, " TEXT ''", "a text must have 1 to 256 characters");
      });

    // p. 57 and 58: at the address 113, the text ends at 125; with its
    // length in the first byte, at 126.
    ts.test ("TEXT and TEXTC p. 58", [] (mt::test_case& t)
      {
        const std::string text = "D3C9D4C2C1D1E4D340D7D361F1";
        const auto plain
            = assemble_lines (" ORG 113\nH TEXT 'LIMBAJUL PL/1'\nA EQU *");
        t.expect (mt::eq (content (plain), text)) << "TEXT";
        t.expect (mt::eq (value_of (t, plain, "H"), 113)) << "the first byte";
        t.expect (mt::eq (value_of (t, plain, "A"), 126)) << "after TEXT";
        const auto counted
            = assemble_lines (" ORG 113\nH TEXTC 'LIMBAJUL PL/1'\nA EQU *");
        t.expect (mt::eq (content (counted), "0D" + text)) << "TEXTC";
        t.expect (mt::eq (value_of (t, counted, "A"), 127)) << "after TEXTC";
      });

    // The book allows 256 characters for TEXTC too (p. 58), but this length
    // does not fit in the first byte.
    ts.test ("The longest texts", [] (mt::test_case& t)
      {
        const auto lines = [] (const char* command, std::size_t length)
          {
            return long_statement (command,
                                   "'" + std::string (length, 'A') + "'");
          };
        const auto longest = assemble_lines (lines ("TEXT", 256));
        t.expect (longest.succeeded ()) << messages (longest);
        t.expect (mt::eq (content (longest).size (), 512u)) << "TEXT";
        const auto counted = assemble_lines (lines ("TEXTC", 255));
        t.expect (counted.succeeded ()) << messages (counted);
        t.expect (mt::eq (content (counted).substr (0, 4), "FFC1")) << "TEXTC";
        expect_error (t, lines ("TEXTC", 256),
                      "the length of the text does not fit in one byte");
        expect_error (t, lines ("TEXT", 257),
                      "a text must have 1 to 256 characters");
      });
  }
} // namespace

static mt::static_suite ts_integers{ "Assembler - integers", tr,
                                     check_integers };
static mt::static_suite ts_fractions{ "Assembler - fractions", tr,
                                      check_fractions };
static mt::static_suite ts_characters{ "Assembler - characters", tr,
                                       check_characters };

// ----------------------------------------------------------------------------
