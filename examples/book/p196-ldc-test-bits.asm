* p. 196, example 1: tests the bits 5 and 7 of the byte X. Its value
* is chosen, with the bit 5 equal to 0, and the bit 7 equal to 1. The
* values loaded in R0, which show the way followed, are not in the
* book.

         CSECT
         ORG         X'1000'
         LDC,5       X
         BCT,4       E4
         BCT,1       E1
         LD4I,0      0                 both are 0
         BRU         FIN
E4       LD4I,0      4                 the bit 5 is 1
         BRU         FIN
E1       LD4I,0      1                 the bit 7 is 1
FIN      EQU         *
         ORG         X'1800'
X        DATA        1
         END
