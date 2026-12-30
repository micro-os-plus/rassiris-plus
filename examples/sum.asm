* Adds the numbers from 5 down to 1; the sum remains in R1.

         CSECT
         ORG         X'1000'
         LD4I,1      0                 R1 = 0, the sum
         LD4I,2      5                 R2 = 5, the number
LOOP     AD4,1       8                 R1 = R1 + R2; R2 is at address 8
         SB4I,2      1                 R2 = R2 - 1, sets the flag Z
         BNZ         LOOP              repeat while Z is 0
         END
