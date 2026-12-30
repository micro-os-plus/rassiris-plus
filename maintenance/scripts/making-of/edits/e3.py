import sys; sys.path.insert(0,'/private/tmp/claude-501/s/388069622071/scratchpad')
from ed import ed
ed('tests/assembler-directives.cpp',
('''expect_error (t, " GEN 1", "GEN must have 1 to 8 fields");''','''expect_error (t, " GEN 1", "GEN must have 1 to 8 fields");
        expect_content (t, " GEN,1,1,1,1,1,1,1,1 1,0,1,0,0,0,1,1", "A3");
        expect_error (t, " GEN,1,1,1,1,1,1,1,1,8 1",
                      "GEN must have 1 to 8 fields");'''),
('''expect_error (t, " EQU 5", "EQU needs a label");''','''expect_error (t, "A NOP\\nA EQU 0", "the identifier A is already defined");
        expect_error (t, "A EQU 0\\n ORG 0\\nA NOP",
                      "the identifier A is already defined");
        expect_error (t, " EQU 5", "EQU needs a label");'''))
