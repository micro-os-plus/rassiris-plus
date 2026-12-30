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

#include <cstdio>
#include <iterator>
#include <string>

// ----------------------------------------------------------------------------

using namespace felix;
using namespace felix::tests;

namespace
{
  void
  check_addresses (mt::suite& ts)
  {
    // Table 3.1, p. 103: the fields that are missing are 0. For BRU and NOP
    // the table says that the register is not written.
    ts.test ("Missing fields p. 103", [] (mt::test_case& t)
      {
        expect_content (t, " LD4,3 13.", "530A0000");
        expect_content (t, " LD4,3 13.0", "530A0000");
        expect_content (t, " LD4,0 10.,", "208A0000");
        expect_content (t, " LD4,0 10.0,0", "208A0000");
        expect_content (t, " LD4,0 ,8", "088A0000");
        expect_content (t, " LD4,0 0,8", "088A0000");
        expect_content (t, " LD4, ,", "008A0000");
        expect_content (t, " LD4 5", "000A0005");
        expect_content (t, " BRU 8", "00380008");
        expect_content (t, " NOP", "00350000");
      });

    // p. 104: the fields can be expressions.
    ts.test ("Expressions p. 104", [] (mt::test_case& t)
      {
        expect_content (t, "R4 EQU 4\nR5 EQU 20\n LD1,R4 R5+1", "04180015");
        expect_content (t, " LD1,4 21", "04180015");
      });

    // p. 107, figures 3.9 and 3.10: the address of D is 4C.
    ts.test ("LD4,0 *9.D,7 p. 107", [] (mt::test_case& t)
      { expect_content (t, "D EQU X'4C'\n LD4,0 *9.D,7", "978A004C"); });

    // p. 92: the base registers chosen by the assembler. The dummy section
    // follows the instruction that uses it.
    ts.test ("Base registers p. 92", [] (mt::test_case& t)
      {
        expect_content (t,
                        "A RES,4 1\n"
                        "B EQU 10\n"
                        " LD4,0 A\n"
                        " LD4I,1 B\n"
                        " LD4,10 8\n"
                        " USD,SFIC 9\n"
                        " LD4,3 C\n"
                        "SFIC DSECT\n"
                        "C RES,4 1",
                        "600A0000"
                        "012A000A"
                        "0A0A0008"
                        "130A0000");
      });

    // p. 92: another base register can be requested, or none.
    ts.test ("Options of the base", [] (mt::test_case& t)
      {
        const std::string lines = " ORG 256\nA LD4,0 A";
        t.expect (mt::eq (content (assemble_lines (lines)), "600A0100"))
            << "the default, 14";
        t.expect (mt::eq (content (assemble_lines (lines, { .base = 12 })),
                          "400A0100"))
            << "12";
        t.expect (
            mt::eq (content (assemble_lines (lines, { .absolute = true })),
                    "000A0100"))
            << "absolute";
      });

    // p. 93: BA'A' has the base and the displacement of A.
    ts.test ("BA and RA p. 93", [] (mt::test_case& t)
      {
        expect_content (t, " ORG 8\nA LD4,0 BA'A'\n LD4,0 A",
                        "600A0008600A0008");
        expect_error (t, "A LD4,0 RA'A'",
                      "a constant RA does not fit in the displacement");
      });

    // p. 314: LD4I,0 -1 loads 0000FFFF, so the displacement has 16 bits.
    ts.test ("Negative displacement p. 314", [] (mt::test_case& t)
      {
        expect_content (t, " LD4I,0 -1", "002AFFFF");
        expect_content (t, " LD4I,0 65535", "002AFFFF");
        expect_content (t, " LD4I,0 -32768", "002A8000");
        expect_error (t, " LD4I,0 -32769",
                      "the displacement does not fit in 16 bits");
        expect_error (t, " LD4I,0 65536",
                      "the displacement does not fit in 16 bits");
      });

    // p. 42: a literal has the length of the operand; the table starts with
    // the first double word after the module, and has each value once.
    ts.test ("Literals p. 42", [] (mt::test_case& t)
      {
        expect_content (t,
                        " LD4,0 L(10)\n"
                        " LDH2,0 L(10)\n"
                        " AD4,0 L(X'A')\n"
                        " LD8,0 L(10)\n"
                        " LD1,0 L('A')",
                        "600A0018"
                        "6009001C"
                        "601E0018"
                        "600B0020"
                        "60180028"
                        "0000000A"
                        "000A"
                        "000000000000000A"
                        "C1");
        expect_error (t, "A EQU L(1)", "a literal is not allowed here");
        expect_error (t, " LD4,0 L(A)\nA RES 1",
                      "the value of a literal must be absolute");
        expect_error (t, "A DSECT\n LD4,0 L(1)",
                      "a dummy section cannot have literals");
      });

    // p. 42 and 43: for an operand without a fixed length, the literal has
    // the length of the constant; 3 bytes become 4, and 5 to 7 become 8. The
    // assumption A9: the value is at the left. A long one is repeated.
    ts.test ("Literals of any length p. 42, A9", [] (mt::test_case& t)
      {
        const auto table = [&] (const char* literal, const char* expected)
          {
            const auto object
                = assemble_lines (std::string (" MVSL,1 L(") + literal
                                  + ")\n MVSL,1 L(" + literal + ")");
            t.expect (object.succeeded ()) << messages (object);
            t.expect (mt::eq (content (object).substr (16), expected))
                << literal;
          };
        table ("X'A1'", "A1");
        table ("X'A1B2'", "A1B2");
        table ("X'A1B2C3'", "A1B2C300");
        table ("X'A1B2C3D4'", "A1B2C3D4");
        table ("X'A1B2C3D4E5'", "A1B2C3D4E5000000");
        table ("X'A1B2C3D4E5F6'", "A1B2C3D4E5F60000");
        table ("X'A1B2C3D4E5F607'", "A1B2C3D4E5F60700");
        table ("X'A1B2C3D4E5F60718'", "A1B2C3D4E5F60718");
        table ("X'A1B2C3D4E5F6071829'",
               "A1B2C3D4E5F6071829A1B2C3D4E5F6071829");
        expect_error (t, " MVSL,1 L(5)",
                      "the book does not define the length of this literal");
        const auto cut = assemble_lines (" LDH2,0 L(X'12345')");
        t.expect (
            mt::eq (messages (cut), "2: the value of the literal was cut"))
            << "a warning";
        // The text of the program follows the table, if it is longer.
        t.expect (mt::eq (cut.modules[0].text.size (), 16u))
            << "a multiple of 8";
      });
  }

  void
  check_mnemonics (mt::suite& ts)
  {
    // p. 329 and 330: the code of the shift, in the bits 20 to 23, and the
    // mask of the branch are written by the assembler.
    ts.test ("Extended mnemonics p. 329", [] (mt::test_case& t)
      {
        struct
        {
          const char* statement;
          const char* word;
        } const table[]{
          { "SLL2,1 3", "01200003" }, { "SLC2,1 3", "01200103" },
          { "SLA2,1 3", "01200203" }, { "SRL2,1 3", "01200403" },
          { "SRC2,1 3", "01200503" }, { "SRA2,1 3", "01200603" },
          { "SN2,1 3", "01200803" },  { "SLL4,1 3", "01210003" },
          { "SLC4,1 3", "01210103" }, { "SLA4,1 3", "01210203" },
          { "SRL4,1 3", "01210403" }, { "SRC4,1 3", "01210503" },
          { "SRA4,1 3", "01210603" }, { "SN4,1 3", "01210803" },
          { "SLL8,2 3", "026B0003" }, { "SLC8,2 3", "026B0103" },
          { "SLA8,2 3", "026B0203" }, { "SRL8,2 3", "026B0403" },
          { "SRC8,2 3", "026B0503" }, { "SRA8,2 3", "026B0603" },
          { "BZ 8", "08350008" },     { "BNZ 8", "08340008" },
          { "BGZ 8", "0C340008" },    { "BGEZ 8", "04340008" },
          { "BLZ 8", "04350008" },    { "BLEZ 8", "0C350008" },
          { "BOV 8", "02350008" },    { "BNOV 8", "02340008" },
          { "BC 8", "01350008" },     { "BNC 8", "01340008" },
          { "NOP 8", "00350008" },    { "SLL4,0 1,5", "05A10001" },
          { "BZ *12", "8835000C" },
        };
        for (const auto& [statement, word] : table)
          expect_content (t, std::string (" ") + statement, word);
        expect_error (t, " BZ 8,1", "BZ cannot be indexed");
        expect_error (t, " SLL4,1 *8", "SLL4 cannot have an indirect address");
        expect_error (t, " SLL4,1 64", "the count must be from 0 to 63");
      });

    // Annex 1, p. 326 to 329: the mnemonics, the codes, and the formats. The
    // address is 14.4, and the register, or the length, is 2.
    ts.test ("Codes p. 326", [] (mt::test_case& t)
      {
        struct code
        {
          std::string name;
          std::string digits;
        };
        const code ordinary[]{
          { "AD4", "1E" },   { "AD4I", "27" }, { "AD8", "1F" },
          { "ADF4", "6C" },  { "ADF8", "7C" }, { "ADH2", "1D" },
          { "ADL2", "1C" },  { "AIO", "56" },  { "ANALD", "3D" },
          { "ANALN", "3C" }, { "BAL", "39" },  { "BCF", "34" },
          { "BCT", "35" },   { "BDF", "36" },  { "BDT", "37" },
          { "CP1", "10" },   { "CP1I", "24" }, { "CP2", "11" },
          { "CP4", "12" },   { "CP8", "13" },  { "CPSL", "4C" },
          { "CPSR", "4D" },  { "CYBL", "4A" }, { "CYBR", "4B" },
          { "DV2", "32" },   { "DV4", "68" },  { "DVF4", "6F" },
          { "DVF8", "7F" },  { "DVU2", "33" }, { "EO2", "0D" },
          { "EO4", "0E" },   { "EX2", "01" },  { "EX4", "02" },
          { "HIO", "53" },   { "IC2", "46" },  { "IC4", "47" },
          { "LAS", "0C" },   { "LD1", "18" },  { "LD1I", "28" },
          { "LD2I", "29" },  { "LD4", "0A" },  { "LD4I", "2A" },
          { "LD8", "0B" },   { "LDC", "43" },  { "LDC2", "19" },
          { "LDC4", "1A" },  { "LDC8", "1B" }, { "LDH2", "09" },
          { "LDL2", "08" },  { "LDM", "2C" },  { "LDS2", "45" },
          { "LDTM", "41" },  { "LPK", "5D" },  { "LPS", "5E" },
          { "MG2", "05" },   { "MG4", "06" },  { "MP2", "30" },
          { "MP4", "69" },   { "MPF4", "6E" }, { "MPF8", "7E" },
          { "MPU2", "31" },  { "MVSL", "48" }, { "MVSR", "49" },
          { "NF4", "22" },   { "RD", "50" },   { "SB4", "16" },
          { "SB4I", "26" },  { "SB8", "17" },  { "SBF4", "6D" },
          { "SBF8", "7D" },  { "SBH2", "15" }, { "SH2", "20" },
          { "SH4", "21" },   { "SH8", "6B" },  { "SIO", "52" },
          { "ST1", "58" },   { "ST4", "5A" },  { "ST8", "5B" },
          { "STC", "42" },   { "STH2", "59" }, { "STM", "2D" },
          { "STS2", "44" },  { "STTM", "40" }, { "TDV", "55" },
          { "TIO", "54" },   { "TRTL", "4E" }, { "TRTR", "4F" },
          { "WD", "51" },
        };
        const code without_register[]{
          { "BRU", "38" },
          { "EXU", "3A" },
          { "STPA", "5C" },
        };
        const code decimal[]{
          { "ADD", "61" },  { "CPD", "63" }, { "DVD", "65" },
          { "LDDA", "2B" }, { "MPD", "64" }, { "PACK", "66" },
          { "SBD", "62" },  { "SHD", "5F" }, { "UNPK", "67" },
          { "ZAD", "60" },
        };
        for (const auto& [name, digits] : ordinary)
          expect_content (t, " " + name + ",2 14.4", "62" + digits + "0004");
        for (const auto& [name, digits] : without_register)
          expect_content (t, " " + name + " 14.4", "60" + digits + "0004");
        for (const auto& [name, digits] : decimal)
          expect_content (t, " " + name + ",0,2 14.4", "62" + digits + "0004");
        expect_content (t, " WT", "00570000");

        // The other code is CSV, which is not in the annex.
        t.expect (mt::eq (std::size (ordinary) + std::size (without_register)
                              + std::size (decimal) + 2,
                          op_table ().size ()))
            << "all the codes";
      });

    // p. 105: the word of CSV is exp1, the code 2E, and exp2.
    ts.test ("CSV p. 105", [] (mt::test_case& t)
      {
        expect_content (t, " CSV X'21',X'1234'", "212E1234");
        expect_content (t, " CSV 5", "052E0000");
        expect_error (t, " CSV,1 5", "the format is CSV exp1[,exp2]");
        expect_error (t, " CSV", "the format is CSV exp1[,exp2]");
        expect_error (t, " CSV 256",
                      "the first argument must be from 0 to 255");
      });

    // p. 203 and 220: with a direct address, a decimal instruction has its
    // length, where 16 is written as 0, instead of the register.
    ts.test ("Decimal formats p. 203", [] (mt::test_case& t)
      {
        const std::uint32_t pack = static_cast<unsigned> (Op::PACK) << 16;
        const auto word = [&] (std::uint32_t rest)
          {
            char text[9];
            std::snprintf (text, sizeof (text), "%08X", pack | rest);
            return std::string{ text };
          };
        expect_content (t, " PACK,0,5 9.8", word (0x15000008));
        expect_content (t, " PACK,0,16 8", word (0x00000008));
        expect_content (t, " PACK,0 *8,7", word (0x87800008));
        expect_error (t, " PACK,0 8", "the length of the operand is missing");
        expect_error (t, " PACK,1,5 8",
                      "with a direct address, the register must be 0");
        expect_error (t, " PACK,0,17 8", "the length must be from 1 to 16");
        expect_error (
            t, " PACK,0,5 8,1",
            "a decimal instruction with a direct address has no index");

        // SHD has no length (p. 209 and 219); its argument is not an address,
        // and the register is R0 when the address is direct (p. 208).
        expect_content (t, " SHD,0 1", "005F0001");
        expect_content (t, " SHD,3 *8", "835F0008");
        expect_content (t, " SHD,0,2 1", "025F0001"); // annex 1
        expect_error (t, " SHD,3 1",
                      "with a direct address, the register must be 0");
        expect_error (
            t, " SHD,0 1,2",
            "a decimal instruction with a direct address has no index");
      });

    // p. 109: the index uses the field of the register.
    ts.test ("Invalid fields", [] (mt::test_case& t)
      {
        expect_error (t, " LD4,1 8,2",
                      "an indexed instruction must have the register 0");
        expect_error (t, " LD4,16 8",
                      "the register or the mask must be from 0 to 15");
        expect_error (t, " LD4,1,2 8", "too many parameters after LD4");
        expect_error (t, " BRU,1 8", "too many parameters after BRU");
        expect_error (t, " LD4,0 8,1,2", "too many arguments");
        expect_error (t, " LD4,0 7.8",
                      "the base register must be from 8 to 15");
        expect_error (t, " LD4,0 8,16",
                      "the index register must be from 0 to 15");
        expect_error (t, " WT 5", "WT has no parameters");
        expect_error (t, " LD5,0 8", "unknown command: LD5");
        expect_error (t, " BSG 8",
                      "the book does not give the operation code of BSG");
        expect_error (t, " OPEN X",
                      "the macro-instruction OPEN is not implemented in this "
                      "version");
      });

    // The assumption A7: an instruction starts on a word, and so does its
    // label; the bytes before it are not generated.
    ts.test ("Alignment, A7", [] (mt::test_case& t)
      {
        const auto object = assemble_lines (" DATA,1 1\nA NOP\nB EQU *");
        t.expect (mt::eq (value_of (t, object, "A"), 4)) << "the label";
        t.expect (mt::eq (value_of (t, object, "B"), 8)) << "after it";
        t.expect (mt::eq (content (object), "0100350000")) << "the content";
      });
  }
} // namespace

static mt::static_suite ts_addresses{ "Assembler - addresses", tr,
                                      check_addresses };
static mt::static_suite ts_mnemonics{ "Assembler - mnemonics", tr,
                                      check_mnemonics };

// ----------------------------------------------------------------------------
