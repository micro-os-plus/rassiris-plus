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
using enum felix::assembler::relocation_kind;

namespace
{
  void
  check_sections (mt::suite& ts)
  {
    // p. 77: B is local, and has a value in each section; A is global, and
    // its address is known, since the sections are in the same module.
    ts.test ("DEF and REF p. 77", [] (mt::test_case& t)
      {
        const auto object = assembler::assemble ("SDE CSECT\n"
                                                 " DEF A\n"
                                                 "A DATA,4,4 1\n"
                                                 "B EQU 7\n"
                                                 "ALFA LD4I,0 B\n"
                                                 "SRE CSECT\n"
                                                 " REF A\n"
                                                 "B EQU 100\n"
                                                 "BETA LD4I,0 B\n"
                                                 " LD4,1 A\n"
                                                 " END\n");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (object.modules.size (), 1u)) << "one module";
        t.expect (
            mt::eq (content (object), "00000001002A0007002A0064610A0000"))
            << "the content";
        t.expect (object.modules[0].relocations.empty ())
            << "no external reference";
      });

    // p. 86: the subprogram SPR uses the dummy section for the parameters of
    // its callers. The END after the dummy section is a misprint, because END
    // stops the assembly (p. 90). SPR is used without REF (assumption A12).
    ts.test ("USD p. 86, A12", [] (mt::test_case& t)
      {
        const auto object = assembler::assemble ("SFICT DSECT\n"
                                                 "C1 RES,4 1\n"
                                                 "C2 RES,4 1\n"
                                                 "C3 RES,4 1\n"
                                                 "SC1 RES,2 1\n"
                                                 "SC2 RES,2 1\n"
                                                 "SECT1 CSECT\n"
                                                 "PAR1 RES,4 4\n"
                                                 " LD4I,0 PAR1\n"
                                                 " BAL,8 SPR\n"
                                                 "SECT2 CSECT\n"
                                                 "PAR2 RES,4 4\n"
                                                 " LD4I,0 PAR2\n"
                                                 " BAL,8 SPR\n"
                                                 "SPR CSECT\n"
                                                 " USD,SFICT 10\n"
                                                 " LD4,10 0\n"
                                                 " LD4,0 C1\n"
                                                 " AD4,0 C3\n"
                                                 " BRU 0,8\n"
                                                 " END\n");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (content (object), "602A000068390030"
                                            "602A001868390030"
                                            "0A0A0000200A0000"
                                            "201E000808B80000"))
            << "the content";
      });

    // p. 71: one module for the sections P, one for the sections D, and one
    // for each section C; a dummy section can be anywhere.
    ts.test ("Modules p. 71", [] (mt::test_case& t)
      {
        const auto object = assembler::assemble ("A CSECT P\n DATA 1\n"
                                                 "F DSECT\nX RES 1\n"
                                                 "B CSECT\n DATA 2\n"
                                                 "C CSECT D\n DATA 3\n"
                                                 "D CSECT D\n DATA 4\n"
                                                 "E CSECT C\n DATA 5\n"
                                                 "G CSECT C\n DATA 6\n"
                                                 " END\n");
        t.expect (object.succeeded ()) << messages (object);
        t.require (mt::eq (object.modules.size (), 4u)) << "the modules";
        t.expect (mt::eq (content (object, 0), "0102")) << "P";
        // p. 72: the second section starts at a multiple of 8.
        t.expect (mt::eq (object.modules[0].text.size (), 9u)) << "P";
        t.expect (mt::eq (content (object, 1), "0304")) << "D";
        t.expect (mt::eq (content (object, 2), "05")) << "the first C";
        t.expect (mt::eq (content (object, 3), "06")) << "the second C";
        t.expect (mt::eq (object.modules[1].name, "C")) << "the name";
        const auto mixed
            = assembler::assemble (" CSECT\n CSECT D\n CSECT\n END\n");
        t.expect (mt::eq (messages (mixed), "3: the sections of the same type "
                                            "must be consecutive"))
            << "the order";
      });

    // p. 74: the definition of an external identifier cannot use one that is
    // defined later.
    ts.test ("DEF p. 74", [] (mt::test_case& t)
      {
        expect_error (t, " DEF I1\nI1 EQU A+4\nA DATA,4,4 13",
                      "the definition of I1, declared with DEF, has a forward "
                      "reference");
        expect_error (t, " DEF I1",
                      "the identifier I1, declared with DEF, is not defined");
        const auto object
            = assemble_lines (" DEF A,B\nA RES,4 20\nB RES 4\nC RES 1");
        t.expect (object.succeeded ()) << messages (object);
        for (const assembler::symbol& s : object.symbols)
          t.expect (mt::eq (s.external, s.name != "C")) << s.name;
      });

    // p. 70 and 73: the identifiers of a control section are local; those of
    // a dummy section are global, but need a base.
    ts.test ("Visibility p. 70", [] (mt::test_case& t)
      {
        expect_error (t, "A RES 1\nB CSECT\n LD1,0 A",
                      "the identifier A is not defined");
        expect_error (t, " LD1,0 A\nF DSECT\nA RES 1",
                      "the dummy section F has no base register; the "
                      "directive USD is missing");
        // p. 72: a new section cancels USD.
        expect_error (t,
                      " USD,F 9\n LD1,0 A\nB CSECT\n LD1,0 A\n"
                      "F DSECT\nA RES 1",
                      "the dummy section F has no base register; the "
                      "directive USD is missing");
        // p. 85: the base can be written in the instruction.
        expect_content (t, " LD1,0 9.A\nF DSECT\n RES 5\nA RES 1", "10180005");
        expect_error (t, "F DSECT\n DATA 1",
                      "a dummy section cannot generate content");
        expect_error (t, " USD,F 9", "there is no dummy section F");
        expect_error (t, "F CSECT\n USD,F 9", "there is no dummy section F");
        for (const char* text : { "A+1", "1+A" })
          expect_content (t,
                          std::string (" USD,F 9\n LD1,0 ") + text
                              + "\nF DSECT\n RES 5\nA RES 1",
                          "10180006");
      });
  }

  void
  check_relocations (mt::suite& ts)
  {
    // p. 82: for the second segment, whose entry in the segment table is at
    // 8, the constant is 70000008; the linkage editor adds the 8.
    ts.test ("SEGREF p. 82", [] (mt::test_case& t)
      {
        const auto object = assemble_lines (" SEGREF SEG1\n"
                                            " USING,SEG1 13\n"
                                            " LD4,13 SEG1\n"
                                            " DATA,4,4 SEG1");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (content (object), "7D0A000070000000"))
            << "without the displacement in the table";
        const auto& fields = object.modules[0].relocations;
        t.require (mt::eq (fields.size (), 2u)) << "the fields";
        for (const assembler::relocation& r : fields)
          {
            t.expect (mt::eq (r.name, "SEG1")) << "the segment";
            t.expect (r.kind == segment_name) << "the kind";
          }
        t.expect (mt::eq (fields[0].offset, 3u)) << "the last byte";
        t.expect (mt::eq (fields[0].bits, 16u)) << "the displacement";
        t.expect (mt::eq (fields[1].offset, 7u)) << "DATA";
        t.expect (mt::eq (fields[1].bits, 16u)) << "DATA";
        expect_error (t, " USING,SEG1 13",
                      "the segment SEG1 is not declared with SEGREF");
      });

    // p. 81 and 93: the current segment, and the address type RA, which the
    // loader completes.
    ts.test ("RA and % p. 93", [] (mt::test_case& t)
      {
        const auto object
            = assemble_lines ("A LD4,14 %\n DATA,4,4 RA'A',BA'A'");
        t.expect (mt::eq (content (object), "7E0A00000000000060000000"))
            << "the content";
        const auto& fields = object.modules[0].relocations;
        t.require (mt::eq (fields.size (), 2u)) << "the fields";
        t.expect (fields[0].kind == segment_table) << "%";
        t.expect (fields[1].kind == segment_address) << "RA";
        t.expect (mt::eq (fields[1].offset, 7u)) << "RA";
        expect_error (t, "F DSECT\nA RES 1\nB CSECT\n DATA,4,4 RA'A'",
                      "RA has no meaning for a dummy section");
        expect_error (t, " DATA,4,4 RA'5'", "RA needs an address");
        // The limit of a segment is 64 K.
        t.expect (assemble_lines (" RES 65535\n RES 1").succeeded ())
            << "64 K";
        expect_error (t, " RES 65537",
                      "the module is longer than 64 K, the limit of a "
                      "segment");
      });

    // p. 82 and 83: the segment of an entry point, the data segment
    // associated with a segment, and the number of an entry point.
    ts.test ("SG, SD, and SE p. 83", [] (mt::test_case& t)
      {
        const auto object = assemble_lines (" ENTREF E\n"
                                            " SEGREF S\n"
                                            " LD4,9 SG'E'\n"
                                            " DATA,4,4 SD'S'\n"
                                            " DATA,2 SE'E'");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (content (object), "790A0000700000000000"))
            << "the content";
        const auto& fields = object.modules[0].relocations;
        t.require (mt::eq (fields.size (), 3u)) << "the fields";
        t.expect (fields[0].kind == entry_segment) << "SG";
        t.expect (fields[1].kind == data_segment) << "SD";
        t.expect (fields[2].kind == entry_number) << "SE";
        t.expect (mt::eq (fields[2].offset, 9u)) << "SE";
        t.expect (mt::eq (fields[2].bits, 16u)) << "SE";
        expect_error (t, " DATA,4,4 SG'E'",
                      "the entry point E is not declared with ENTREF");
        expect_error (t, " DATA,4,4 SD'S'",
                      "the segment S is not declared with SEGREF");
      });

    // p. 75: a name defined in another assembly.
    ts.test ("REF p. 75", [] (mt::test_case& t)
      {
        const auto object = assemble_lines (" REF P1\n BAL,8 P1+4");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (content (object), "68390004")) << "the content";
        const auto& fields = object.modules[0].relocations;
        t.require (mt::eq (fields.size (), 1u)) << "the field";
        t.expect (fields[0].kind == external) << "the kind";
        t.expect (mt::eq (fields[0].name, "P1")) << "the name";

        // Without DEF, the name of another section is not the one declared.
        const auto hidden = assemble_lines ("A NOP\nS CSECT\n REF A\n BRU A");
        t.expect (mt::eq (hidden.modules[0].relocations.size (), 1u))
            << "not declared with DEF";

        // On 3 bytes in DATA, and on a halfword in GEN.
        const auto others
            = assemble_lines (" REF X\n DATA,3 X-2\n GEN,8,16 1,X");
        t.expect (mt::eq (content (others), "FFFFFE010000")) << "the content";
        const auto& parts = others.modules[0].relocations;
        t.require (mt::eq (parts.size (), 2u)) << "the fields";
        t.expect (mt::eq (parts[0].offset, 2u)) << "DATA";
        t.expect (mt::eq (parts[0].bits, 24u)) << "DATA";
        t.expect (!parts[0].negative) << "added";
        t.expect (mt::eq (parts[1].offset, 5u)) << "GEN";
        const auto subtracted = assemble_lines (" REF X\n DATA,4,4 5-X");
        t.require (mt::eq (subtracted.modules[0].relocations.size (), 1u))
            << "the field";
        t.expect (subtracted.modules[0].relocations[0].negative)
            << "subtracted";
        t.expect (mt::eq (parts[1].bits, 16u)) << "GEN";
      });

    // p. 90: the start address can also be an external reference.
    ts.test ("Start p. 90", [] (mt::test_case& t)
      {
        const auto start = [&] (const char* lines)
          {
            const auto object = assembler::assemble (lines);
            t.expect (object.succeeded ()) << lines << messages (object);
            t.require (object.start.has_value ()) << lines;
            return *object.start;
          };
        const auto local = start (" CSECT\n NOP\nA NOP\n END A+4\n");
        t.expect (mt::eq (local.value, 8)) << "an address";
        t.expect (mt::eq (local.module, 0)) << "an address";
        const auto other = start (" CSECT\n REF X\n NOP\n END X\n");
        t.expect (other.external) << "a reference";
        t.expect (mt::eq (other.name, "X")) << "a reference";
        const auto absolute = start (" CSECT\n NOP\n END 4096\n");
        t.expect (mt::eq (absolute.value, 4096)) << "a number";
        t.expect (mt::eq (absolute.module, -1)) << "a number";
        t.expect (!assemble_lines (" NOP").start.has_value ()) << "missing";
        const auto invalid
            = assembler::assemble ("F DSECT\nA RES 1\n CSECT\n END A\n");
        t.expect (!invalid.succeeded ()) << "in a dummy section";
        const auto based = assembler::assemble (" CSECT\nA NOP\n END BA'A'\n");
        t.expect (mt::eq (messages (based),
                          "3: the start must be an address of the program"))
            << "a constant BA";
        t.expect (mt::eq (messages (assembler::assemble (" END\n")),
                          "1: there are no sections"))
            << "no sections";
      });
  }
} // namespace

static mt::static_suite ts_sections{ "Assembler - sections", tr,
                                     check_sections };
static mt::static_suite ts_relocations{ "Assembler - relocations", tr,
                                        check_relocations };

// ----------------------------------------------------------------------------
