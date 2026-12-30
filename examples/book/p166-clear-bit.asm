* p. 166: clear the bit of X whose number is in R1. The bits are
* counted here from the right. The values are chosen.
*
* Initial value: R1 = 00000004, the number of the bit

         CSECT
         ORG         X'1000'
         LD4,0       X
         SRC4,0      1,1               the bit in the position 0
         EX2,0       L(X'7FFF')
         SLC4,0      1,1               the bits in their places
         ST4,0       X
         ORG         X'1800'
X        DATA,4,4    X'00FF1234'       X
         END
