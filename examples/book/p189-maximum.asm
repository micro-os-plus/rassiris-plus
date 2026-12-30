* p. 189 and 190, example 1: the largest of the 10 signed halfwords of
* a table, in the left half of R0. The values of the table are chosen.

         CSECT
         ORG         X'1000'
         LD4I,9      0                 the index in the table
A1       LDH2,0      TAB,9
A2       AD4I,9      2                 the next element
         CP4,9       CON20             the end of the table?
         BZ          FIN
         CP2,0       TAB,9
         BGEZ        A2                keep the old element
         BRU         A1                keep the new element
FIN      EQU         *
         ORG         X'1800'
TAB      DATA,2,2    X'0003',X'FFF9',X'012C',X'000C',X'012B'  the table
         DATA,2,2    X'FED4',X'0000',X'0001',X'0002',X'0003'
CON20    DATA,4,4    20
         END
