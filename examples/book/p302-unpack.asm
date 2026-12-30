* p. 302 and 303, example 2: the subroutine that prints a zone of the
* memory in hexadecimal, 66 bytes in a line. The macro-instruction PUT
* is replaced with 4 instructions, which copy the line to LISTA; the
* other macros are left out. The book has the table without the digit
* 0. The line must be at an address that is not a multiple of 4:
* otherwise 2 free bytes precede SFLIN, and a line has 67 bytes of the
* zone. BLANC restores the registers of REG8, so its direct call would
* return to the address that was in R8 before STM,8; the first LD4I,8
* corrects this.

         CSECT
         ORG         X'1000'
START    LD4I,3      ZONA
         LD4I,4      SFZONA
         LD4I,8      CALL              not in the book
         STM,8       REG8
         BAL,8       BLANC             spaces in the line
CALL     BAL,6       UNPK1             print the zone
         LD4,12      LISTA+52          the end of the first 30 bytes
         LD4,13      LISTA+56
         LD4,14      LISTA+296         the end of the zone
         LD4,15      LISTA+300         and the rest of the line
         BRU         FIN
IMPR     STM,8       REG8              keep R0 to R8
         LD4I,0      LINIE+2           instead of PUT
         LD4I,1      132
         MVSR,0      *URM
         ST4,1       URM
BLANC    LD4I,0      LINIE+2
         LD4I,1      132
         CYBR,0      X'40'
         LDM,8       REG8
         BRU         0,8
UNPK1    LD4I,11     LINIE+2           the address of the destination
UNPK     LD4I,1      0
         LD1,1       *4*3              2 digits
         SLC4,1      4
         LD1,0       TABEL,1           the first digit
         ST1,0       11.
         SRL4,1      28
         LD1,0       TABEL,1           the second digit
         ST1,0       11.1
         LD4I,11     11.2
         AD4I,3      1
         CP4,3       4*4               the end of the zone?
         BLZ         TEST
         BAL,8       IMPR
         BRU         0,6
TEST     CP4,11      SFLIN             the end of the line?
         BLZ         UNPK
         BAL,8       IMPR
         BRU         UNPK1
FIN      EQU         *
         ORG         X'1800'
         RES         2
LINIE    DATA,2,2    X'00C0'           the line
         RES         132
SFLIN    DATA,4,4    *                 the address of the end of the
*                                      line
TABEL    TEXT        '0123456789ABCDEF'
ZONA     DATA,30     X'F00FFF50'
         DATA,120    X'012A6FBA49'
SFZONA   EQU         *
         RES         2
REG8     RES,4       9
URM      DATA,4,4    LISTA             the place of the next line
         ORG         X'2000'
LISTA    RES         396               the printed lines
         END
