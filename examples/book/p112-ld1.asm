* p. 112: the illustration of LD1. In the book the drawings of the
* register before and after the instruction are exchanged.
*
* Initial value: R0 = 00000000

         CSECT
         ORG         X'1000'
         LD1,0       A
         ORG         X'1800'
A        DATA,1      X'B6'
         END
