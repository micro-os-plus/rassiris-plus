* p. 107, fig. 3.9 and 3.10: the instruction word of an instruction
* with an indirect address, a base, and an index. The book gives the
* word, 978A004C, where D is 4C; the values are chosen. The indirect
* word is at (R9) + 4C = 184C, and the operand at 1860 + (R7).
*
* Initial value: R7 = 00000004
* Initial value: R9 = 00001800

         CSECT
         ORG         X'1000'
         LD4,0       *9.X'4C',7
         ORG         X'184C'
         DATA,4,4    X'00001860'       the address
         ORG         X'1864'
         DATA,4,4    X'12345678'       the operand
         END
