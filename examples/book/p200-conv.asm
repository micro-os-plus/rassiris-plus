* p. 200 and 201, example 2: the subroutine CONV converts a zoned
* decimal number to a binary halfword, in the left half of R0. R1 has
* the length, and R6 the address. The book has two mistakes, kept
* here. IC2,1 increments R6 before the first character is read, so R6
* must have the address minus 1. BCT,15, which should return only for
* the sign F, returns for all the signs that remain, so a negative
* number is never complemented, and -257 becomes 257. The calls and
* the numbers are not in the book.

         CSECT
         ORG         X'1000'
MAIN     LD4I,1      4
         LD4I,6      LIT1-1
         BAL,8       CONV
         STH2,0      BIN1
         LD4I,1      3
         LD4I,6      LIT2-1
         BAL,8       CONV
         STH2,0      BIN2              it should be FEFF
         BRU         FIN
CONV     LD4I,2      0
         LD2I,0      0
CICL     IC2,1       R6+2              the address of the character
         LDC,15      *R6               keep the digit
         STC,15      R2+3              in R2
         MPU2,0      L(10)
         LD2I,0      *R2,0             add the digit
         SB4I,1      1                 the end of the number?
         BGZ         CICL
         LD1,1       *R6               examine the sign
         SRL2,1      4
         LDC,15      R1                the sign in Z, S, D, C
         BCF,1       *R8               the signs A, C, E: +
         BCT,15      *R8               the sign F: +
         LDC2,0      R0                a negative number, complement
*                                      it
         BRU         0,8
FIN      EQU         *
R0       EQU         0*4
R1       EQU         1*4
R2       EQU         2*4
R6       EQU         6*4
R8       EQU         4*8
         ORG         X'1800'
LIT1     DATA,4      X'F0F2F5C7'       257
LIT2     DATA,3      X'F2F5D7'         -257
         DATA        0
BIN1     RES,2       1
BIN2     RES,2       1
         END         MAIN
