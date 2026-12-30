* p. 187: R0 = 0, 1, or 2, when (R1) is null, positive, or negative.
* Change R1 to try the other cases.
*
* Initial value: R1 = FFFFFFFB, -5

         CSECT
         ORG         X'1000'
         LD4I,0      0
         LD4,1       4*1               sets the flags
         BZ          ET                null, with R0 = 0
         LD4I,0      1                 does not change the flags
         BGZ         ET                positive, with R0 = 1
         LD4I,0      2                 negative
ET       EQU         *
         END
