* p. 149, example 2: subtractions. The operand of the last instruction
* is at (A2) + (R5) = A2 + 8 = A3 + 4. For LD4I,5 the book prints R5X2
* instead of X2.

         CSECT
         ORG         X'1000'
X1       LD4,1       A1
         SB4,1       L(4)
X2       SB4I,1      4
         LD4I,0      5,1
         SBH2,0      2
         LD4I,5      X2
         SB4I,5      X1
         LD4I,11     A1
         SBH2,0      *11.4,5
         ORG         X'1800'
A1       DATA,4,4    4
A2       DATA,4,4    *
A3       DATA,6      X'FFFF'
         END
