* p. 127, example 4: a subprogram with two entries. UNU sets the bits
* 0, 1, and 15 of the halfword ALFA, and ZERO clears them; the other
* bits do not change. The calls and the return are not in the book.
* ALFA is initially 4A5A here, and not 0, to show the unchanged bits.

         CSECT
         ORG         X'1000'
UNU      LD2I,0      -1
         BRU         A
ZERO     LD2I,0      0
A        LD2I,1      X'C001'
         STS2,0      ALFA
         BRU         0,9               return
MAIN     BAL,9       UNU
         BAL,9       ZERO
         ORG         X'1800'
ALFA     DATA,2,2    X'4A5A'
         END         MAIN
