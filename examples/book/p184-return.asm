* p. 184: the return from a subprogram called with BAL, with an index
* and with an indirect address. The book gives only the two
* instructions BRU.

         CSECT
         ORG         X'1000'
SUB1     LD4I,1      1
         BRU         0,9               return, with an index
SUB2     LD4I,2      2
         BRU         *4*9              return, with an indirect
*                                      address
MAIN     BAL,9       SUB1
         BAL,9       SUB2
         END         MAIN
