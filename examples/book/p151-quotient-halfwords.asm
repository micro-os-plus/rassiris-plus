* p. 151: only the quotient of two integers of 16 bits. The numbers
* are chosen: -1234 / 100 = -12.

         CSECT
         ORG         X'1000'
         LDH2,0      OP2
         SRA4,0      16
         SLA4,0      1
         DV2,0       OP1
         STH2,0      CIT
         ORG         X'1800'
OP1      DATA,2,2    X'0064'           the divisor, 100
OP2      DATA,2,2    X'FB2E'           the dividend, -1234
CIT      DATA,2,2    X'0000'           the quotient
         END
