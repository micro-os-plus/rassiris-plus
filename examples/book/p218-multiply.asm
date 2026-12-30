* p. 218: the product of two packed numbers with 3 digits, as a zoned
* number with 6 digits. The numbers are chosen.

         CSECT
         ORG         X'1000'
         LDDA,0,4    MAN
         ZAD,0,2     OP2
         MPD,0,2     OP1
         LD4I,0      FIN
         LD4I,1      6
         UNPK,0,4    MAN
         ORG         X'1800'
OP1      DATA,2      D'123'            the first operand
OP2      DATA,2      D'-45'            the second operand
FIN      RES         6                 the result
MAN      RES         4                 the packed result
         END
