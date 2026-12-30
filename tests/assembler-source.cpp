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
  // Adds blanks up to a column, counted from 1, and then a text.
  std::string
  card (std::string line, std::size_t column, std::string_view text)
  {
    line.resize (column - 1, ' ');
    return line += text;
  }

  void
  check_format (mt::suite& ts)
  {
    // p. 48 and 49: the zones are separated by blanks, and what follows the
    // argument is a comment.
    ts.test ("Zones p. 48", [] (mt::test_case& t)
      {
        const std::string dense = "A DATA 1 A COMMENT, 'NOT CLOSED";
        const std::string columns
            = card (card (card ("A", 10, "DATA"), 22, "1"), 40, "A COMMENT");
        expect_content (t, dense, "01");
        expect_content (t, columns, "01");
        expect_content (t, " DATA C' ',1", "4001");
        expect_content (t, "* A COMMENT\n\n    \n DATA 1", "01");
      });

    // p. 49: with more than 15 blanks after the command, the argument is
    // missing, and what follows is a comment.
    ts.test ("Missing argument p. 49", [] (mt::test_case& t)
      {
        expect_content (t, " NOP" + std::string (15, ' ') + "8", "00350008");
        expect_content (t, " NOP" + std::string (16, ' ') + "8", "00350000");
      });

    // p. 49 and 50: a character in the column 72 continues the line, from
    // the column 22; the columns 73 to 80 are not used. In a constant C, the
    // blanks at the end of the first line belong to the text.
    ts.test ("Continuation p. 50", [] (mt::test_case& t)
      {
        const std::string first = card (
            card (card ("A", 10, "DATA"), 22, "1,2,"), 72, "*00000010");
        expect_content (t, first + "\n" + card ("", 22, "3"), "010203");
        const std::string text
            = card (card (card ("A", 10, "TEXT"), 22, "'AB"), 72, "*");
        // The columns 25 to 71 have 47 blanks.
        std::string blanks;
        for (int i = 0; i < 47; ++i)
          blanks += "40";
        expect_content (t, text + "\n" + card ("", 22, "C'"),
                        "C1C2" + blanks + "C3");
        const std::string sequence
            = card (card (" DATA 1", 40, "COMMENT"), 73, "00000020");
        expect_content (t, sequence, "01");
      });

    // The lines can end with CR and LF. A letter with a diacritical mark,
    // which has two or three bytes in UTF-8, occupies one column, so that the
    // mark in the column 72 is found; here it continues the comment (p. 50).
    ts.test ("Characters of the source", [] (mt::test_case& t)
      {
        const auto object
            = assembler::assemble (" CSECT\r\n DATA 1\r\n END\r\n");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (content (object), "01")) << "CR and LF";
        for (const std::string letter : { "\u00EE", "\u0219", "\u2013" })
          {
            std::string line = card (card ("", 10, "DATA"), 22, "1,");
            line = card (line, 40, letter);
            line.resize (71 + letter.size () - 1, ' ');
            expect_content (t, line + "*\n" + card ("", 22, "2"), "0100");
          }
        expect_error (t, "\tDATA 1",
                      "a tab character; the columns need blanks");
        expect_error (t, card (" DATA 1", 81, "X"),
                      "the line is longer than 80 columns");
        t.expect (assemble_lines (card (" DATA 1", 80, "X")).succeeded ())
            << "80 columns";
      });

    ts.test ("Invalid continuations", [] (mt::test_case& t)
      {
        const auto last
            = assembler::assemble (" CSECT\n" + card (" DATA 1", 72, "*"));
        t.expect (mt::eq (last.messages.at (0).text,
                          "the continuation line is missing"))
            << "the last line";
        const auto early
            = assemble_lines (card (" DATA 1,", 72, "*") + "\n"
                              + card (card ("", 21, "9"), 22, "2"));
        t.expect (mt::eq (messages (early), "3: the columns 1 to 21 of a "
                                            "continuation are ignored"))
            << "a warning";
        t.expect (mt::eq (content (early), "0102")) << "the content";
      });

    // p. 90: END stops the assembly.
    ts.test ("CSECT and END", [] (mt::test_case& t)
      {
        const auto missing = assembler::assemble (" CSECT\n DATA 1\n");
        t.expect (!missing.succeeded ()) << "END is missing";
        t.expect (mt::eq (missing.messages.at (0).text,
                          "the directive END is missing"))
            << "END is missing";
        const auto first = assembler::assemble (" DATA 1\n END\n");
        t.expect (mt::eq (messages (first),
                          "1: the source must start with CSECT or DSECT"))
            << "CSECT is missing";
        const auto more
            = assembler::assemble (" CSECT\n DATA 1\n END\n DATA 2\n");
        t.expect (more.succeeded ()) << messages (more);
        t.expect (mt::eq (content (more), "01")) << "after END";
        t.expect (mt::eq (more.messages.size (), 1u)) << "a warning";
      });

    // The messages have the numbers of the lines, and all the errors are
    // reported once, although the source is read twice.
    ts.test ("Messages", [] (mt::test_case& t)
      {
        const auto object
            = assemble_lines ("A EQU X\n DATA 1\n LD9 5\nA NOP\n DATA,3 -");
        t.expect (mt::eq (messages (object),
                          "2: the identifier X is not defined; "
                          "4: unknown command: LD9; "
                          "6: an operand is missing in the expression"))
            << "the messages";
      });
  }

  void
  check_listing (mt::suite& ts)
  {
    // The format belongs to this project: the address, the content, the
    // number of the line, and the source. The table of literals is last.
    ts.test ("Format", [] (mt::test_case& t)
      {
        const auto object = assembler::assemble (" CSECT\n"
                                                 "A LD4,0 L(10)\n"
                                                 "B EQU X'12345'\n"
                                                 " DATA,4,4 1,2,3\n"
                                                 " LD5\n"
                                                 " END\n");
        t.expect (mt::eq (object.listing,
                          "00000                       1   CSECT\n"
                          "00000 600A0010              2  A LD4,0 L(10)\n"
                          "      00012345              3  B EQU X'12345'\n"
                          "00004 00000001 00000002     4   DATA,4,4 1,2,3\n"
                          "0000C 00000003\n"
                          "                            5   LD5\n"
                          "***** error: unknown command: LD5\n"
                          "                            6   END\n"
                          "00010 0000000A                 L(10)\n"))
            << "the listing";
      });

    // p. 95: SPACE leaves blank lines, and is listed too.
    ts.test ("SPACE p. 95", [] (mt::test_case& t)
      {
        const auto object = assemble_lines ("A NOP\n SPACE 2\nB NOP");
        t.expect (object.listing.find ("SPACE 2\n\n\n00004 ")
                  != std::string::npos)
            << object.listing;
        expect_error (t, " SPACE -1",
                      "the number of lines must be from 0 to 100");
      });

    // All the lines of a statement are listed.
    ts.test ("Continued lines", [] (mt::test_case& t)
      {
        const std::string first = card (" DATA 1,", 72, "*");
        const std::string second = card ("", 22, "2");
        const auto object = assemble_lines (first + "\n" + second);
        t.expect (object.listing.find (
                      "00000 0102                  2  " + first
                      + "\n                            3  " + second + "\n")
                  != std::string::npos)
            << object.listing;
      });

    // p. 94 and 95: TITLE, PAGE, SPACE, NLIST, and LIST.
    ts.test ("Paging p. 94", [] (mt::test_case& t)
      {
        const auto object = assembler::assemble (" CSECT\n"
                                                 " TITLE 'PROBA'\n"
                                                 " DATA 1\n"
                                                 " NLIST\n"
                                                 " DATA 2\n"
                                                 " LIST\n"
                                                 " PAGE\n"
                                                 " DATA 3\n"
                                                 " END\n");
        t.expect (object.succeeded ()) << messages (object);
        t.expect (mt::eq (content (object), "010203")) << "the content";
        const std::string& text = object.listing;
        t.expect (text.find ("DATA 2") == std::string::npos)
            << "NLIST suspends the listing";
        t.expect (text.find ("DATA 3") != std::string::npos)
            << "LIST resumes it";
        std::size_t titles = 0;
        for (std::size_t i = text.find ("\fPROBA\n"); i != std::string::npos;
             i = text.find ("\fPROBA\n", i + 1))
          ++titles;
        t.expect (mt::eq (titles, 2u)) << "the pages with the title";
        const std::string part (49, 'A');
        const auto title = [&] (std::size_t rest)
          {
            return card ("", 10, "TITLE       '") + part + "*\n"
                   + card ("", 22, std::string (rest, 'A')) + "'";
          };
        t.expect (assemble_lines (title (31)).succeeded ()) << "80 characters";
        expect_error (t, title (32), "the title is longer than 80 characters");
      });
  }
} // namespace

static mt::static_suite ts_format{ "Assembler - source format", tr,
                                   check_format };
static mt::static_suite ts_listing{ "Assembler - listing", tr, check_listing };

// ----------------------------------------------------------------------------
