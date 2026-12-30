* p. 187: the same, with a shift instead of the second branch. Change
* R1 to try the other cases.
*
* Initial value: R1 = FFFFFFFB, -5

         CSECT
         ORG         X'1000'
         LD4,0       4*1
         BZ          ET                null, with R0 = 0
         SRL4,1      31                1 if negative, 0 if positive
         LD4I,0      1,1               R0 = (R1) + 1
ET       EQU         *
         END
