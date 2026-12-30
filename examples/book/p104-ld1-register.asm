* p. 104: the address 21 is the second byte of R5, better written as
* 4*5+1. The book gives no values; those below are chosen.
*
* Initial value: R4 = 00000000
* Initial value: R5 = A1B2C3D4

         CSECT
         ORG         X'1000'
         LD1,4       21
         LD1,4       4*5+1
         END
