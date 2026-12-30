* p. 126, example 2: LAS, the selective instructions, and the
* complements. For the last instruction the book prints R2:0064, but
* the complement of 8000 is 8000, and the printed flags, 0011, agree
* with this. As the mask DB is 0, "the last instruction causes a trap"
* (p. 127).

         CSECT
         ORG         X'1000'
         LAS,2       A1
         LAS,2       A1
         LD2I,0      X'8003'
         LD2I,1      X'7012'
         LDS2,0      A2
         LD2I,1      X'AFFF'
         STS2,0      A3
         LDC4,0      A4
         LDC2,0      A4
         LDC2,2      4*2
         ORG         X'1800'
A1       DATA,4,4    100
A2       DATA,2,2    X'FFF0'
A3       DATA,2      0
A4       DATA,4,4    100
         END
