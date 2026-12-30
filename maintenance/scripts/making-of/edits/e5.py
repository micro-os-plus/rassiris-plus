import sys; sys.path.insert(0,'/private/tmp/claude-501/s/388069622071/scratchpad')
from ed import ed
ed('include/felix/assumptions.h',('''// section SPR from two sections that have no REF.
''','''// section SPR from two sections that have no REF.

  // A13. The code 5A is the exclamation mark. Annex 2 (p. 331) prints the
  // vertical bar at both 4F and 5A. The value is not from the book, but from
  // the EBCDIC of IBM.
'''))
ed('tests/assembler-constants.cpp',('''expect_content (t, " TEXT 'D''A'", "C47DC1");''','''expect_content (t, " TEXT 'D''A'", "C47DC1");
        // The assumption A13: annex 2 prints | for 5A too.
        expect_content (t, " TEXT '|!'", "4F5A");'''))
p='maintenance/docs/IMPLEMENTATION.md'
s=open(p).read()
for a,b in (("- Twelve questions, five about the machine and seven about the assembler,","- 13 questions, five about the machine and eight about the assembler,"),
 ("one character cannot have two codes; that 5A is `!` comes from the EBCDIC of IBM, not from the book |","one character cannot have two codes; assumption A13 |")):
    assert s.count(a)==1,a; s=s.replace(a,b)
i=s.index("| A12  |"); j=s.index("\n",i)+1
s=s[:j]+"| A13  | the character code 5A is `!`                                        | annex 2 prints `\\|` at both 4F and 5A; the value is that of the EBCDIC of IBM, not of the book             | medium     |\n"+s[j:]
open(p,'w').write(s)
