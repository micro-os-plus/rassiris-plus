* p. 101: a register as operand. The address 7 is the last byte of R1,
* and it is loaded in the first byte of the same register. The book
* gives no values; those below are chosen.
*
* Initial value: R1 = 11223344

         CSECT
         ORG         X'1000'
         LD1,1       7
         END
