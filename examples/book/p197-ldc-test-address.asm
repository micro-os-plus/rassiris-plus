* p. 197, example 2: branches to M8, M4, or M2 if the address in R0 is
* a multiple of 8, 4, or 2. The address is chosen, a multiple of 4.
* The values loaded in R1, which show the way followed, are not in the
* book.
*
* Initial value: R0 = 00001804, the address

         CSECT
         ORG         X'1000'
         LDC,7       3                 the last 3 bits of R0
         BCF,7       M8
         BCF,3       M4
         BCF,1       M2
         LD4I,1      1                 an odd address
         BRU         FIN
M8       LD4I,1      8
         BRU         FIN
M4       LD4I,1      4
         BRU         FIN
M2       LD4I,1      2
FIN      EQU         *
         END
