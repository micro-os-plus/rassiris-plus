* p. 151 and 152: the quotient and the remainder of two integers of 32
* bits. The remainder has the sign of the dividend, which the last
* instructions put in its place, unless it is 0. The numbers are
* chosen: -123456789 = -123456 x 1000 + (-789).

         CSECT
         ORG         X'1000'
         LD4,0       OP2
         LD2I,1      0
         SRA8,0      31
         DV4,0       OP1
         ST4,0       CIT
         LD4,0       4                 (R0) = (R1)
         BZ          ST4               the remainder is 0
         LD4,0       OP2
         SLC4,0      1                 the sign in the bit 31
         SRL8,0      1                 the sign in the remainder
ST4      ST4,1       REST
         ORG         X'1800'
OP1      DATA,4,4    X'000003E8'       the divisor, 1000
OP2      DATA,4,4    X'F8A432EB'       the dividend, -123456789
CIT      DATA,4,4    X'00000000'       the quotient
REST     DATA,4,4    X'00000000'       the remainder
         END
