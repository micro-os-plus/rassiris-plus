import sys; sys.path.insert(0,'/private/tmp/claude-501/s/388069622071/scratchpad')
from ed import ed
ed('tests/assembler-constants.cpp',('''expect_content (t, " DATA,3 D'1376-'", "01376D");''','''expect_content (t, " DATA,3 D'1376-'", "01376D");
        expect_content (t, " DATA,3 D'-1376'", "01376D");'''))
p='.claude/project.md'; s=open(p).read()
a='''- The sign of a constant `I`, `FX`, `FS`, or `FL` is inside the
  apostrophes; the sign of `D` is after the digits.
'''
assert a in s
s=s.replace(a,'''- The sign of a constant `I`, `FX`, `FS`, or `FL` is inside the
  apostrophes, before the digits; that of `D` is before or after them.
'''); open(p,'w').write(s)
