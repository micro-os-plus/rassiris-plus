* p. 136: the illustration of SB4I. The 24 bits of the operand,
* B041F2, are made here with a base register.
*
* Initial value: R0 = 7FA45B4F
* Initial value: R9 = 00B00000

         CSECT
         ORG         X'1000'
         SB4I,0      9.X'41F2'
         END
