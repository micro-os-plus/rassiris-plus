from ed import ed
ed('tests/loader.cpp',('''t.expect (mt::eq (failure (program, { .segment = memory_size - 8 }), "")) << "at the end of the memory";''','''const auto last = assemble_lines (" NOP\\n NOP");
        t.expect (mt::eq (failure (last, { .segment = memory_size - 8 }), ""))
            << "up to the end of the memory";'''))
ed('tests/assembler-constants.cpp',('''expect_content (t, " DATA,2,2 -320", "FEC0");''','''expect_content (t, " DATA,2,2 -320", "FEC0");
        expect_content (t, " DATA,2,2 -256", "FF00");'''))
ed('tests/assembler-instructions.cpp',('''expect_content (t, " LD4I,0 -1", "002AFFFF");''','''expect_content (t, " LD4I,0 -1", "002AFFFF");
        expect_content (t, " LD4I,0 65535", "002AFFFF");
        expect_content (t, " LD4I,0 -32768", "002A8000");'''),('''expect_error (t, " CSV,1 5", "the format is CSV exp1[,exp2]");''','''expect_error (t, " CSV,1 5", "the format is CSV exp1[,exp2]");
        expect_error (t, " CSV", "the format is CSV exp1[,exp2]");'''))
ed('tests/assembler-sections.cpp',('''t.expect (mt::eq (fields[0].bits, 16u)) << "the displacement";''','''t.expect (mt::eq (fields[0].bits, 16u)) << "the displacement";
        t.expect (mt::eq (fields[1].offset, 7u)) << "DATA";
        t.expect (mt::eq (fields[1].bits, 16u)) << "DATA";'''),('''t.expect (mt::eq (parts[1].offset, 5u)) << "GEN";''','''t.expect (mt::eq (parts[1].offset, 5u)) << "GEN";
        const auto subtracted = assemble_lines (" REF X\\n DATA,4,4 5-X");
        t.require (mt::eq (subtracted.modules[0].relocations.size (), 1u))
            << "the field";
        t.expect (subtracted.modules[0].relocations[0].negative)
            << "subtracted";'''))
ed('tests/assembler-source.cpp',('"B EQU 5\\n"','"B EQU X\'12345\'\\n"'),('''"      00000005              3  B EQU 5\\n"''','''"      00012345              3  B EQU X'12345'\\n"'''))
ed('tests/assembler-directives.cpp',('''expect_content (t, " DO -1\\n DATA 1\\n FIN\\n DATA 2", "02");''','''expect_content (t, " DO -1\\n DATA 1\\n FIN\\n DATA 2", "02");
        // With an external reference, the label is 0, and the sequence is
        // skipped. This version also reports an error.
        const auto unknown = assemble_lines (
            " REF X\\n DATA 7\\nI DO X\\n DATA 1\\n FIN\\n DATA I");
        t.expect (mt::eq (content (unknown), "0700")) << "no repetition";
        t.expect (mt::eq (messages (unknown),
                          "4: the number of repetitions must be absolute"))
            << "the error";'''))
