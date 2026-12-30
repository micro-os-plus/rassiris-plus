* p. 190: the program on p. 189, with an index that grows from -20 to
* 0, so that no comparison is needed for the end of the table.

         CSECT
         ORG         X'1000'
         LD4,9       MIN20             the index in the table
A1       LDH2,0      TAB+10*2,9
A2       IC4,2       9*4               the next element
         BGEZ        FIN               the end of the table
         CP2,0       TAB+10*2,9
         BGEZ        A2                keep the old element
         BRU         A1                keep the new element
FIN      EQU         *
         ORG         X'1800'
TAB      DATA,2,2    X'0003',X'FFF9',X'012C',X'000C',X'012B'  the table
         DATA,2,2    X'FED4',X'0000',X'0001',X'0002',X'0003'
MIN20    DATA,4,4    -20
         END
