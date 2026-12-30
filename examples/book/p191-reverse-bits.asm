* p. 191, example 2: the bits of R0, in the reverse order, in R1. The
* first digit of MASCA is the decrement, the second one the mask for
* the flags, and the rest the counter. The value of R0 is chosen.
*
* Initial value: R0 = 12345678

         CSECT
         ORG         X'1000'
         LD4,2       MASCA
CICLU    SLC4,0      1
         SRL8,0      1                 a bit from R0 to R1
         SLL4,0      1
         BDF,2       CICLU             32 times
         ORG         X'1800'
MASCA    DATA,4,4    X'1000001F'
         END
