* p. 126: a subprogram that saves R0 to R8 at its beginning, and
* restores them at its end. The call, the return, and the instruction
* that changes R1 are not in the book.
*
* Initial value: R0 = 00000A00
* Initial value: R1 = 00000A01
* Initial value: R8 = 00000A08

         CSECT
         ORG         X'1000'
SPRG     STM,8       REG08
         LD4I,1      0                 the body of the subprogram
         LDM,8       REG08
         BRU         0,9               return
MAIN     BAL,9       SPRG
         ORG         X'1800'
REG08    RES,4       9
         END         MAIN
