* p. 217 and 218: the sum of two zoned numbers with 2 digits, as a
* zoned number with 3 digits. The book prints ADD;0,2. The numbers are
* chosen.

         CSECT
         ORG         X'1000'
         LD4I,0      OP1
         LD4I,1      2
         PACK,0,2    MAN1
         LD4I,0      OP2
         PACK,0,2    MAN2
         LDDA,0,2    MAN2
         ADD,0,2     MAN1
         LD4I,0      FIN
         LD4I,1      3
         UNPK,0,2    MAN2
         ORG         X'1800'
OP1      TEXT        '25'              the first operand
OP2      TEXT        '87'              the second operand
FIN      RES         3                 the result
MAN1     RES         2                 the packed operands
MAN2     RES         2
         END
