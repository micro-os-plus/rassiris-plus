* p. 191: the same, without a branch with decrement.
*
* Initial value: R0 = 12345678

         CSECT
         ORG         X'1000'
         LD2I,2      -32               the counter
CICLU    SLC4,0      1
         SRL8,0      1                 a bit from R0 to R1
         SLL4,0      1
         IC2,1       4*2
         BNZ         CICLU             32 times
         END
