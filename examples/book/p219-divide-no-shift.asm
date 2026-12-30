* p. 219: the same, with 87 and 12, so that the quotient is not
* multiplied.

         CSECT
         ORG         X'1000'
         LD4I,0      OP1
         LD4I,1      2
         PACK,0,2    MAN1
         LD4I,0      OP2
         PACK,0,4    MAN2
         LDDA,0,4    MAN2
         DVD,0,2     MAN1
         LD4I,0      RES
         UNPK,0,2    MAN2+2
         LDDA,0,2    MAN2
         CPD,0,1     CINC
         BGEZ        CONT
         SHD,0       1                 10 times the quotient
CONT     LD4I,0      CIT
         UNPK,0,2    MAN2
         ORG         X'1800'
OP1      TEXT        '12'              the divisor
OP2      TEXT        '87'              the dividend
CIT      RES         2                 the quotient
RES      RES         2                 the remainder
MAN2     RES         4                 the division
MAN1     RES         2                 the packed divisor
CINC     DATA        D'5'
         END
