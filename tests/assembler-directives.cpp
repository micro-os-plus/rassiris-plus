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

#include <string>

// ----------------------------------------------------------------------------

using namespace felix;
using namespace felix::tests;

namespace
{
  void
  check_data (mt::suite& ts)
  {
    // p. 55, example 1. The book misprints C'T,'X'E' for C'T',X'E'.
    ts.test ("DATA p. 55, bytes", [] (mt::test_case& t) {
        expect_content (t, " DATA ,,-1,X'0A',+4,C'T',X'E',",
                        "0000FF0A04E30E00");
      });

    ts.test ("DATA p. 55, three bytes", [] (mt::test_case& t)
      {
        expect_content (t, " DATA,3 C'A','ST',-1,-3",
                        "0000C100E2E3FFFFFFFFFFFD");
      });

    // p. 55, example 3: ALFA is at 9EC. The base register of BA is 14.
    ts.test ("DATA p. 55, addresses", [] (mt::test_case& t)
      {
        expect_content (t,
                        "B DATA,4,4 ALFA,BA'ALFA'\n"
                        " ORG X'9EC'\n"
                        "ALFA RES 1",
                        "000009EC600009EC");
      });

    // p. 220: the indirect address of a decimal operand has the length in the
    // first byte, and the address in the other three.
    ts.test ("DATA p. 220", [] (mt::test_case& t)
      {
        expect_content (t,
                        "ADI DATA,1,4 2\n"
                        " DATA,3 TAB\n"
                        " PACK,0 *ADI,7\n"
                        "TAB RES 5",
                        "02000008E7E60000");
      });

    ts.test ("DATA errors", [] (mt::test_case& t)
      {
        expect_error (t, " DATA,1,3 1", "the alignment must be 1, 2, 4, or 8");
        expect_error (t, " DATA,0 1", "the length must be from 1 to 256");
        expect_error (t, " DATA,1,1,1 1", "the format is DATA[,n[,m]]");
        expect_error (t, " DATA", "the values are missing");
        expect_error (t, "A DATA,2 A", "an address needs at least 3 bytes");
        expect_error (t, "A DATA,3 BA'A'", "a constant BA needs DATA,4,4");
        expect_error (t, "A DATA,4 BA'A'", "a constant BA needs DATA,4,4");
        expect_error (t, "A DATA,8,4 BA'A'", "a constant BA needs DATA,4,4");
      });

    // p. 57. The book prints S'13', which is 13 in base 16, but explains and
    // prints the number 13, 0D.
    ts.test ("GEN p. 57", [] (mt::test_case& t)
      {
        expect_content (t,
                        "Z1 EQU X'A'\n"
                        "Z2 EQU S'3'\n"
                        "X GEN,8,4,4,8 13,1,3,Z1+Z2",
                        "0D130D");
        expect_content (t, " GEN,1,31,32 1,X'7FFFFFFF',-1",
                        "FFFFFFFFFFFFFFFF");
        // p. 56: a missing value is 0.
        expect_content (t, " GEN,8,8,8 1,,3", "010003");
        expect_content (t, " GEN,8,8,8 1", "010000");
        expect_content (t, " GEN,3,5 -1,-2", "FE");
        expect_content (t, "A RES 4\nB GEN,32,8 BA'B',7", "6000000407");
        const auto cut = [&] (const char* lines)
          {
            t.expect (mt::eq (messages (assemble_lines (lines)),
                              "2: the value was cut to the width of the "
                              "field"))
                << lines;
          };
        cut (" GEN,4,4 16,0");
        cut (" GEN,4,4 -17,0");
        cut (" GEN,32 X'1FFFFFFFF'");
        t.expect (assemble_lines (" GEN,4,4 -16,15").messages.empty ())
            << "it fits";
        expect_error (t, "A GEN,32 A",
                      "a relocatable value needs a constant BA, or DATA");
        expect_error (t, " REF X\n GEN,8,8 X,0",
                      "an external value needs a field of at least 16 bits, "
                      "which ends with a byte");
        expect_error (t, " REF X\n GEN,4,16,4 0,X,0",
                      "an external value needs a field of at least 16 bits, "
                      "which ends with a byte");
        expect_error (t, " GEN,64,8 1",
                      "the total width must be a multiple of 8, at most 64");
        expect_error (t, " GEN,4 1",
                      "the total width must be a multiple of 8, at most 64");
        expect_error (t, " GEN,8 1,2",
                      "there are more expressions than fields");
        expect_error (t, " GEN 1", "GEN must have 1 to 8 fields");
        expect_content (t, " GEN,1,1,1,1,1,1,1,1 1,0,1,0,0,0,1,1", "A3");
        expect_error (t, " GEN,1,1,1,1,1,1,1,1,8 1",
                      "GEN must have 1 to 8 fields");
      });

    // p. 59 and 60: the three commands. In the last one, a comma is missing
    // in the book after AF(1)-*. BETA-* is F1, as in the printed result.
    ts.test ("COM p. 59 and 60", [] (mt::test_case& t)
      {
        expect_content (t,
                        "ALFA EQU 100\n"
                        "COM0 COM,1,7,16 1,X'6F',ALFA\n"
                        " COM0",
                        "EF0064");
        expect_content (t, "COM1 COM,8,8 X'FF',CF(2)-X'0A'\n COM1,47", "FF25");
        expect_content (t,
                        "B EQU 4\n"
                        "A EQU 1\n"
                        "COM2 COM,1,7,16,8 AFA(2),CF(2),AF(1)-*,AF(1+A)-A\n"
                        "ALFA COM2,33 BETA,*B\n"
                        " ORG X'F1'\n"
                        "BETA RES 1",
                        "A100F103");
      });

    // p. 59: the total is rounded to a multiple of 8. The book does not say
    // on which side the zeros are added.
    ts.test ("COM errors", [] (mt::test_case& t)
      {
        expect_error (t, " COM,8 1", "COM needs a label of 1 to 4 characters");
        expect_error (t, "ABCDE COM,8 1",
                      "COM needs a label of 1 to 4 characters");
        expect_error (t, "AB COM 1", "COM must have 1 to 16 fields");
        expect_error (t, "AB COM,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 1",
                      "COM must have 1 to 16 fields");
        expect_content (t,
                        "AB COM,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 "
                        "1,,1,,,,,1,1,,,,,,1,1\n AB",
                        "A183");
        expect_content (t, "AB COM,64 AF(1)\n AB -2", "FFFFFFFFFFFFFFFE");
        expect_error (t, "AB COM,64,8 1,2",
                      "the total width must be from 1 to 64 bits");
        expect_error (t, "AB COM,8 1\nAB COM,8 2",
                      "the command AB is already defined");
      });
  }

  void
  check_counter (mt::suite& ts)
  {
    // p. 62: the value cannot be changed, except by the same value.
    ts.test ("EQU p. 62", [] (mt::test_case& t)
      {
        expect_error (t, "R2 EQU 8\nA EQU X'FF'\nA EQU 36\nI EQU A+R2",
                      "the identifier A is already defined");
        const auto object = assemble_lines ("R2 EQU 8\nA EQU 36\nA EQU X'24'\n"
                                            "I EQU A+R2");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (value_of (t, object, "I"), 44)) << "I";
        expect_error (t, "A NOP\nA EQU 0",
                      "the identifier A is already defined");
        expect_error (t, "A EQU 0\n ORG 0\nA NOP",
                      "the identifier A is already defined");
        expect_error (t, " EQU 5", "EQU needs a label");
        // The values defined later can depend on each other.
        const auto chain = assemble_lines ("A EQU B+1\nB EQU C+1\nC EQU D-C1\n"
                                           "C1 RES 5\nD RES 1");
        t.expect (chain.succeeded ()) << messages (chain);
        t.expect (mt::eq (value_of (t, chain, "A"), 7)) << "D-C1+2";
        // In a dummy section, the value is a halfword.
        expect_content (t, "F DSECT\nA EQU 65535\nB EQU -32768", "");
        expect_error (t, "F DSECT\nA EQU 65536",
                      "in a dummy section, the value must fit in a halfword");
        expect_error (t, "F DSECT\nA EQU -32769",
                      "in a dummy section, the value must fit in a halfword");
        expect_error (t, " REF X\nA EQU X",
                      "EQU cannot have external references");

        expect_error (t, "A EQU B", "the identifier B is not defined");
        expect_error (t, "A EQU B\nB EQU A",
                      "the identifier B is not defined");
      });

    // p. 64, both examples: the last one has a negative number of units.
    ts.test ("RES p. 64", [] (mt::test_case& t)
      {
        const auto first
            = assemble_lines (" ORG 1201\nZINT RES,4 20\nX EQU *");
        t.expect (mt::eq (value_of (t, first, "ZINT"), 1204)) << "ZINT";
        t.expect (mt::eq (value_of (t, first, "X"), 1284)) << "the counter";
        const auto second = assemble_lines (" ORG 200\n"
                                            "Z1 RES,2 +8\n"
                                            "X EQU *\n"
                                            "Z2 RES,4 -10\n"
                                            "Y EQU *");
        t.expect (second.succeeded ()) << messages (second);
        t.expect (mt::eq (value_of (t, second, "Z1"), 200)) << "Z1";
        t.expect (mt::eq (value_of (t, second, "X"), 216)) << "after Z1";
        t.expect (mt::eq (value_of (t, second, "Z2"), 216)) << "Z2";
        t.expect (mt::eq (value_of (t, second, "Y"), 176)) << "after Z2";
        expect_error (t, " RES,3 1", "the unit must be 1, 2, 4, or 8");
        const auto bytes = assemble_lines (" RES, 5\nA EQU *");
        t.expect (mt::eq (value_of (t, bytes, "A"), 5)) << "bytes";
        expect_error (t, " RES -1",
                      "the location counter would be out of range");
        expect_error (t, " RES", "the number of units is missing");
      });

    // p. 66: the text must be generated at ascending addresses, but a zone
    // can be reserved over it.
    ts.test ("ORG p. 66", [] (mt::test_case& t)
      {
        expect_error (t, "A DATA,4,4 1\n ORG A\n LD4,14 %",
                      "the addresses of the generated text must be ascending");
        const auto object = assemble_lines ("INIT LD4,14 %\n"
                                            " BRU ALFA\n"
                                            "TAMPON ORG INIT\n"
                                            " RES 256\n"
                                            "ALFA LD4,0 *10.,");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (value_of (t, object, "TAMPON"), 0)) << "TAMPON";
        t.expect (mt::eq (value_of (t, object, "ALFA"), 256)) << "ALFA";
        t.expect (mt::eq (content (object), "7E0A000060380100A08A0000"))
            << "the content";
        expect_error (t, " REF X\n ORG X",
                      "the address must be absolute, or in the same module");
        expect_error (t, "A RES 1\n ORG BA'A'",
                      "the address must be absolute, or in the same module");
        expect_error (t, " DEF A\nA RES 1\n CSECT D\n REF A\n ORG A",
                      "the address must be absolute, or in the same module");
        expect_error (t, " ORG", "ORG needs an expression");
        expect_error (t, " TEXT 5", "a text between apostrophes is expected");
        expect_error (t, " ORG A\nA RES 1",
                      "the address uses an identifier defined later");
      });

    // p. 66 and 67: the next multiple.
    ts.test ("BOUND p. 66", [] (mt::test_case& t)
      {
        const auto object
            = assemble_lines (" RES 1\nA BOUND 8\nB BOUND 8\n RES 1\n"
                              "C BOUND 2");
        t.expect (mt::eq (value_of (t, object, "A"), 8)) << "A";
        t.expect (mt::eq (value_of (t, object, "B"), 8)) << "B";
        t.expect (mt::eq (value_of (t, object, "C"), 10)) << "C";
        expect_error (t, " BOUND 3", "the alignment must be 1, 2, 4, or 8");
      });
  }

  void
  check_expressions (mt::suite& ts)
  {
    // p. 43 to 46, and table 1.1: * is the multiplication, or the location
    // counter; the multiplication and the division come first.
    ts.test ("Operators p. 45", [] (mt::test_case& t)
      {
        const auto object = assemble_lines (" ORG 100\n"
                                            "A EQU 2+3*4\n"
                                            "B EQU 20/3\n"
                                            "C EQU -20/3\n"
                                            "D EQU *-A\n"
                                            "E EQU *-*\n"
                                            "F EQU 2*3*A-100/5/2\n"
                                            "G EQU C'A'+1");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (value_of (t, object, "A"), 14)) << "A";
        t.expect (mt::eq (value_of (t, object, "B"), 6)) << "B";
        // The assumption A10: the remainder is ignored.
        t.expect (mt::eq (value_of (t, object, "C"), -6)) << "C";
        t.expect (mt::eq (value_of (t, object, "D"), 86)) << "D";
        t.expect (mt::eq (value_of (t, object, "E"), 0)) << "E";
        t.expect (mt::eq (value_of (t, object, "F"), 74)) << "F";
        t.expect (mt::eq (value_of (t, object, "G"), 0xC2)) << "G";
      });

    ts.test ("Invalid expressions", [] (mt::test_case& t)
      {
        expect_error (t, "A EQU 1+",
                      "an operand is missing in the expression");
        expect_error (t, "A EQU 1+-2", "two consecutive operators");
        expect_error (t, "A EQU 1/0", "division by zero");
        expect_error (t, "A EQU *5",
                      "only + or - can follow the location counter");
        expect_error (t, "A EQU 1*",
                      "an operand is missing in the expression");
        expect_error (t, "A EQU (1+2)",
                      "the expressions cannot have parentheses");
        expect_error (t, "A EQU 1:2",
                      "the operator : is not defined in expressions");
        expect_error (t, "A RES 1\nB EQU A*2",
                      "only absolute values can be multiplied or divided");
        expect_error (t, "A EQU ABCDEFGHI",
                      "the identifier ABCDEFGHI is longer than 8 characters");
        for (const char* label : { "0A", "1A", "9A", "ABCDEFGHI", "A-B" })
          expect_error (t, std::string (label) + " EQU 1",
                        "the label is not an identifier");
        expect_content (t, "ABCDEFGH EQU 5\n DATA ABCDEFGH", "05");
      });

    // p. 46: the difference of two addresses is absolute; their sum has no
    // meaning.
    ts.test ("Addresses in expressions p. 46", [] (mt::test_case& t)
      {
        expect_content (t, "A RES 4\nB DATA,2 B-A", "0004");
        expect_error (t, "A RES 4\nB DATA,4,4 B+A",
                      "the relocatable terms of the expression are not in "
                      "pairs");
        // A constant BA can be changed only with an absolute value.
        expect_content (t, "A RES 4\nB DATA,4,4 BA'A'+4,4+BA'B',BA'B'-1",
                        "600000046000000860000003");
        for (const char* text : { "BA'A'+BA'A'", "4-BA'A'", "BA'A'-RA'A'" })
          expect_error (t, std::string ("A DATA,4,4 ") + text,
                        "an address constant can only be added to an "
                        "absolute value");
      });
  }

  void
  check_repetitions (mt::suite& ts)
  {
    // p. 88: the expression I+1 is 2, so the assembly continues with E2.
    ts.test ("GOTO p. 88", [] (mt::test_case& t)
      {
        const auto object = assemble_lines ("I EQU 1\n"
                                            " GOTO,I+1 E1,E2,E3,E4\n"
                                            " DATA 1\n"
                                            "E1 DATA 2\n"
                                            "E2 RES 4\n"
                                            "E3 DATA 3\n"
                                            "E4 DATA 4");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (value_of (t, object, "E2"), 0)) << "E2";
        t.expect (mt::eq (content (object), "0304")) << "the content";
        // p. 87: without a selector, the first label is used; with one that
        // has no label, the assembly continues with the next line.
        expect_content (t, " GOTO E1,E2\n DATA 1\nE1 DATA 2\nE2 DATA 3",
                        "0203");
        expect_content (t, " GOTO,0 E1\n DATA 1\nE1 DATA 2", "0102");
        expect_content (t, " GOTO,2 E1\n DATA 1\nE1 DATA 2", "0102");
        expect_error (t, " GOTO,1 E1", "the label E1 is not found after GOTO");
        expect_error (t, "E1 GOTO,1 E1",
                      "the label E1 is not found after GOTO");
      });

    // p. 89: the label of DO is the counter of the repetitions. A is at 0,
    // and is reserved after the sequence.
    ts.test ("DO p. 89", [] (mt::test_case& t)
      {
        const std::string by_hand
            = " AD4,2 A+2\n AD4,2 A+4\n AD4,2 A+6\n AD4,2 A+8\nA RES 9";
        expect_content (t, "I DO 4\n AD4,2 A+2*I\n FIN\nA RES 9",
                        "621E0012621E0014621E0016621E0018");
        expect_content (t, by_hand, "621E0012621E0014621E0016621E0018");
      });

    // p. 90: the numbers from 1 to 20. Here EQU changes the value of I
    // (assumption A8).
    ts.test ("DO p. 90, A8", [] (mt::test_case& t)
      {
        std::string expected;
        for (const char* digits :
             { "01", "02", "03", "04", "05", "06", "07", "08", "09", "0A",
               "0B", "0C", "0D", "0E", "0F", "10", "11", "12", "13", "14" })
          expected += std::string ("000000") + digits;
        expect_content (t, "I EQU 0\n DO 20\nI EQU I+1\n DATA,4,4 I\n FIN",
                        expected);
      });

    // p. 89 and 90: no repetition for 0 or a negative number, at most 127,
    // and three levels; GOTO can leave the sequence.
    ts.test ("DO rules p. 89", [] (mt::test_case& t)
      {
        expect_content (t, " DO 0\n DATA 1\n FIN\n DATA 2", "02");
        expect_content (t, " DO -1\n DATA 1\n FIN\n DATA 2", "02");
        // With an external reference, the label is 0, and the sequence is
        // skipped. This version also reports an error.
        const auto unknown = assemble_lines (
            " REF X\n DATA 7\nI DO X\n DATA 1\n FIN\n DATA I");
        t.expect (mt::eq (content (unknown), "0700")) << "no repetition";
        t.expect (mt::eq (messages (unknown),
                          "4: the number of repetitions must be absolute"))
            << "the error";
        expect_content (t,
                        "I DO 2\nJ DO 2\nK DO 2\n DATA I*16+J*4+K\n"
                        " FIN\n FIN\n FIN",
                        "1516191A2526292A");
        expect_content (t,
                        "I DO 5\n DATA I\n GOTO,I/3 OUT\n FIN\n"
                        "OUT DATA 9",
                        "01020309");
        expect_error (t, " DO 128\n FIN",
                      "the number of repetitions must be from -2147483648 to "
                      "127");
        expect_error (t,
                      " DO 1\n DO 1\n DO 1\n DO 1\n FIN\n FIN\n FIN\n"
                      " FIN",
                      "there are more than 3 levels of DO/FIN");
        expect_error (t, " DO 1", "the directive FIN is missing");
        expect_error (t, " FIN", "FIN without DO");
        expect_error (t, " DO 1\nA CSECT\n FIN",
                      "a section cannot start inside DO/FIN");
      });
  }
} // namespace

static mt::static_suite ts_data{ "Assembler - data", tr, check_data };
static mt::static_suite ts_counter{ "Assembler - location counter", tr,
                                    check_counter };
static mt::static_suite ts_expressions{ "Assembler - expressions", tr,
                                        check_expressions };
static mt::static_suite ts_repetitions{ "Assembler - repetitions", tr,
                                        check_repetitions };

// ----------------------------------------------------------------------------
