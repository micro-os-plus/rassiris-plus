* p. 190, the observations 1 and 2: the program on p. 189 for numbers
* without a sign, with BCF,1 instead of BGEZ; and with LD4I,9 9.2
* instead of AD4I,9 2. With the same table, the largest number is now
* FFF9, which is -7 with a sign.

         CSECT
         ORG         X'1000'
         LD4I,9      0                 the index in the table
A1       LDH2,0      TAB,9
A2       LD4I,9      9.2               the next element
         CP4,9       CON20             the end of the table?
         BZ          FIN
         CP2,0       TAB,9
         BCF,1       A2                keep the old element
         BRU         A1                keep the new element
FIN      EQU         *
         ORG         X'1800'
TAB      DATA,2,2    X'0003',X'FFF9',X'012C',X'000C',X'012B'  the table
         DATA,2,2    X'FED4',X'0000',X'0001',X'0002',X'0003'
CON20    DATA,4,4    20
         END
