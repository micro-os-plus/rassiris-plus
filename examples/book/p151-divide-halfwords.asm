* p. 151: the quotient and the remainder of two integers of 16 bits.
* The remainder is calculated with DVU2, so it is correct only when
* the dividend is not negative; the book does not mention this. The
* numbers are chosen: 1234 = 12 x 100 + 34.

         CSECT
         ORG         X'1000'
         LDH2,0      OP2
         SRA4,0      16
         ST4,0       4                 (R1) = (R0)
         SLA4,0      1
         DV2,0       OP1
         STH2,0      CIT
         DVU2,1      OP1
         LDH2,0      6                 the remainder
         STH2,0      RES
         ORG         X'1800'
OP1      DATA,2,2    X'0064'           the divisor, 100
OP2      DATA,2,2    X'04D2'           the dividend, 1234
CIT      DATA,2,2    X'0000'           the quotient
RES      DATA,2,2    X'0000'           the remainder
         END
