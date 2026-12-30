s=open('book.txt').read()
new='''=== p051-simulate-pack
p. 51, fig. 1.6: the source program of the programming form, a subroutine
that does the same as PACK,0 *8. The comments of the form are cut off in
the scan. Its line 7 prints SD1,0, but the comment says that it loads a
character: it is LD1,0. The call, the number, and its place are chosen.
---
.reg 1 00000005 the length of the zoned number
.reg 2 04001800 the length of the result, and the address of the number
.reg 3 00001808 the address of the result
.at 1800
data ZONED F1F2F3F4F5 DATA,1 C'12345'
.at 1808
data RESULT FFFFFFFF DATA,4,4 -1

.at 1000
MAIN   BAL,8  SPPACK
       BRU    LAST
SPPACK ST8,2  4*10       R10 and R11 = R2 and R3
       SRL4,2 24         the length of the result
       BNZ    LENGTH
       LD4I,2 16         0 means 16
LENGTH SB4I,1 1
       LD1,0  10.0,1     the last character
       ST1,0  1          the same, in the next byte of R0
CICLU1 SLC2,0 4          the digits in their places
CICLU2 SB4I,2 1
       BLZ    *32        return, with the address in R8
       ST1,0  11.0,2     store two digits
       LD1I,0 0
       SB4I,1 1
       BLZ    CICLU2     no more digits: store zeros
       LD1,0  10.0,1
       SRL2,0 4          remove the zone
       LD1I,0 X'F0'
       SB4I,1 1
       BLZ    CICLU1     no more digits: the last is 0
       LD1,0  10.0,1
       BRU    CICLU1
LAST   NOP    0
;= RESULT=0012345F

'''
i=s.index('=== '); s=s[:i]+new+s[i:]; open('book.txt','w').write(s)
