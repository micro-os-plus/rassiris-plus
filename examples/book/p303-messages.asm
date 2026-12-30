* p. 303 and 304, example 3: prints the messages with the numbers in
* TAB. The macro-instruction PUT, which gives in R9 the address of the
* next record, is replaced with AD4I, and the buffer has all the 8
* lines. The other macros are left out. T is the table of the
* addresses of the messages, relative to T itself.

         CSECT
         ORG         X'1000'
ALFA     LD4,10      MASCA             prepare R10 for BDF
         LD2I,7      X'00C0'           the code of the line
         LD4I,9      B-134
CICLU    AD4I,9      134               instead of PUT
         LD4I,0      9.2               spaces in the record
         LD4I,1      132
         CYBR,0      X'40'
         STH2,7      9.0               the code
         LDC4,1      10*4              minus the counter
         LD1,0       SFTAB,1           the number of the message
         SRL4,0      23                multiplied by 2
         LDL2,0      T,0               the relative address
         AD4I,0      T                 the absolute address
         LD1,1       *0
         SRL4,1      24                the length
         LD4I,0      1,0               skip the length
         MVSR,0      9.2               the message
         BDF,10      CICLU             8 times
         ORG         X'1800'
TAB      DATA        4,1,3,4,2,6,3,8
SFTAB    EQU         *-1
MASCA    DATA,4,4    X'10000007'       the mask for BDF
Z        COM,16,16,16,16 AF(1)-T,AF(2)-T,AF(3)-T,AF(4)-T
T        EQU         *-2
         Z           M1,M2,M3,M4
         Z           M5,M6,M7,M8
M1       TEXTC       '001'
M2       TEXTC       '1975'
M3       TEXTC       'SIMBOL NEDEFINIT'
M4       TEXTC       'EROARE DE SINTAXA'
M5       TEXTC       '999'
M6       TEXTC       'LUNGIME 0'
M7       TEXTC       '100000'
M8       TEXTC       'SFIRSIT'
         ORG         X'2000'
B        RES         1072              the 8 lines
         END
