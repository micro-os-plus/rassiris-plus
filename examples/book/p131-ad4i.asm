* p. 131: the illustration of AD4I. The 24 bits of the operand,
* 6DC069, are made here with a base register.
*
* Initial value: R0 = 0D3B1AF7
* Initial value: R9 = 006D0000

         CSECT
         ORG         X'1000'
         AD4I,0      9.X'C069'
         END
