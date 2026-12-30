import sys; sys.path.insert(0,'/private/tmp/claude-501/s/388069622071/scratchpad')
from ed import ed
import os; os.chdir('/Users/ilg/Work/rassiris')
ed('tests/assembler-constants.cpp',
('''expect_content (t, " DATA,4,4 FX'-1B1'", "C0000000");''','''expect_content (t, " DATA,4,4 FX'-1B1'", "C0000000");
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
          }'''),
('''expect_content (t, " DATA,4 D'137'", "0000137C");''','''expect_content (t, " DATA,4 D'137'", "0000137C");
        expect_error (t, " DATA,2 X':'", "a hexadecimal digit is expected");
        expect_content (t, " DATA,8 I'9223372036854775807'",
                        "7FFFFFFFFFFFFFFF");
        expect_error (t, " DATA,8 I'9223372036854775808'",
                      "the integer does not fit in a double word");'''),
('#include <string>\n','#include <string>\n#include <tuple>\n'))
ed('tests/assembler-directives.cpp',
('''expect_error (t, "1A EQU 1", "the label is not an identifier");''','''for (const char* label : { "0A", "1A", "9A", "ABCDEFGHI", "A-B" })
          expect_error (t, std::string (label) + " EQU 1",
                        "the label is not an identifier");
        expect_content (t, "ABCDEFGH EQU 5\\n DATA ABCDEFGH", "05");'''),
('''expect_error (t, "A DATA,3 BA'A'", "a constant BA needs DATA,4,4");''','''expect_error (t, "A DATA,3 BA'A'", "a constant BA needs DATA,4,4");
        expect_error (t, "A DATA,4 BA'A'", "a constant BA needs DATA,4,4");
        expect_error (t, "A DATA,8,4 BA'A'", "a constant BA needs DATA,4,4");'''),
('''expect_error (t, " RES,3 1", "the unit must be 1, 2, 4, or 8");''','''expect_error (t, " RES,3 1", "the unit must be 1, 2, 4, or 8");
        const auto bytes = assemble_lines (" RES, 5\\nA EQU *");
        t.expect (mt::eq (value_of (t, bytes, "A"), 5)) << "bytes";'''))
ed('tests/assembler-sections.cpp',
('''expect_error (t, " USD,F 9", "there is no dummy section F");''','''expect_error (t, " USD,F 9", "there is no dummy section F");
        expect_error (t, "F CSECT\\n USD,F 9", "there is no dummy section F");
        for (const char* text : { "A+1", "1+A" })
          expect_content (t,
                          std::string (" USD,F 9\\n LD1,0 ") + text
                              + "\\nF DSECT\\n RES 5\\nA RES 1",
                          "10180006");'''),
('''expect_error (t, " DATA,4,4 RA'5'", "RA needs an address");''','''expect_error (t, " DATA,4,4 RA'5'", "RA needs an address");
        // The limit of a segment is 64 K.
        t.expect (assemble_lines (" RES 65535\\n RES 1").succeeded ())
            << "64 K";
        expect_error (t, " RES 65537",
                      "the module is longer than 64 K, the limit of a "
                      "segment");'''),
('''t.expect (mt::eq (fields[0].name, "P1")) << "the name";''','''t.expect (mt::eq (fields[0].name, "P1")) << "the name";

        // Without DEF, the name of another section is not the one declared.
        const auto hidden
            = assemble_lines ("A NOP\\nS CSECT\\n REF A\\n BRU A");
        t.expect (mt::eq (hidden.modules[0].relocations.size (), 1u))
            << "not declared with DEF";'''))
ed('tests/assembler-source.cpp',
('''    // p. 94 and 95: TITLE, PAGE''','''    // All the lines of a statement are listed.
    ts.test ("Continued lines", [] (mt::test_case& t)
      {
        const std::string first = card (" DATA 1,", 72, "*");
        const std::string second = card ("", 22, "2");
        const auto object = assemble_lines (first + "\\n" + second);
        t.expect (object.listing.find ("00000 0102                  2  "
                                       + first
                                       + "\\n                            3  "
                                       + second + "\\n")
                  != std::string::npos)
            << object.listing;
      });

    // p. 94 and 95: TITLE, PAGE'''))
ed('tests/loader.cpp',
('''const auto last = assemble_lines (" NOP\\n NOP");''','''const auto last = assemble_lines (" NOP\\n NOP");
        // ZIG, from 1000, and the table have 108 bytes, in hexadecimal.
        t.expect (mt::eq (failure (last, { .segment = 0x1108 }), ""))
            << "just after the table";
        t.expect (mt::eq (failure (last, { .segment = 0xFF8 }), ""))
            << "just before the information zone";
        t.expect (mt::eq (failure (last, { .segment = 64 }), ""))
            << "just after the registers";'''))
