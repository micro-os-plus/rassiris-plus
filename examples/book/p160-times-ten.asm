* p. 160: R1 = 10 x (R0), without a multiplication. The number is
* chosen: 1975.
*
* Initial value: R0 = 000007B7, 1975

         CSECT
         ORG         X'1000'
         LD4,1       0
         SLL4,0      3                 8 x N
         SLL4,1      1                 2 x N
         AD4,1       0                 10 x N
         END
