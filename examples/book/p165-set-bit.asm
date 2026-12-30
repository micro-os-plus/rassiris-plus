* p. 165, example 1: set the bit of X whose number is in R1. The bits
* are counted from the left. The values are chosen.
*
* Initial value: R1 = 00000005, the number of the bit

         CSECT
         ORG         X'1000'
         LD4I,0      1
         SRC4,0      1,1               the bit in its place
         MG4,0       X
         ST4,0       X
         ORG         X'1800'
X        DATA,4,4    X'00FF1234'       X
         END
