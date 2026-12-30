* p. 316 and 317, example 10: the subroutine BINDEC converts a binary
* halfword to 4 decimal digits, and replaces the zeros before the
* number with spaces. R1 has the number, and R2 the address after the
* 4 characters. The number is chosen, 407.

         CSECT
         ORG         X'1000'
MAIN     LDH2,1      NRLIN
         LD4I,2      LINIE+4           the address after the result
         BAL,3       BINDEC
         LD4,5       LINIE
         BRU         FIN
BINDEC   LD2I,4      X'F400'           F: 4 cycles; 40: a space
CICLU    SB4I,2      1
         SRL4,1      16
         DVU2,1      L(10)
         LD1I,0      '0',1             the digit, with the zone F
         ST1,0       0,2
         SLL2,4      1                 the end of the 4 cycles?
         BLZ         CICLU
BLANC    LDC,15      *R2               a zero before the number?
         BCT,15      *R3               no, return
         ST1,4       *R2               a space instead of it
         IC4,1       R2                the next character
         BRU         BLANC
FIN      EQU         *
R2       EQU         4*2
R3       EQU         4*3
         ORG         X'1800'
NRLIN    DATA,2,2    407
         DATA,2,2    0
LINIE    DATA,4,4    -1
         END         MAIN
