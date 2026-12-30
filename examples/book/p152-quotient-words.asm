* p. 152: only the quotient of two integers of 32 bits. The book
* prints DV4,0 OP2, which divides the dividend by itself; the comment
* on the same line, (R0,R1)/(OP1), and the program on p. 151 show that
* it must be OP1. The numbers are chosen: -123456789 / 1000 = -123456.

         CSECT
         ORG         X'1000'
         LD4,0       OP2
         LD2I,1      0
         SRA8,0      31
         DV4,0       OP1
         ST4,0       CIT
         ORG         X'1800'
OP1      DATA,4,4    X'000003E8'       the divisor, 1000
OP2      DATA,4,4    X'F8A432EB'       the dividend, -123456789
CIT      DATA,4,4    X'00000000'       the quotient
         END
