* p. 319 to 321, example 12: the subroutine TESTNA puts an asterisk in
* the first column of a card, unless the columns 10 to 14 have a
* number, and the columns 16 to 20 only letters and spaces. The book
* prints LD41,1 for the second LD4I,1. The macro-instructions are left
* out: the 3 cards are in the memory. The last two are wrong, one for
* each condition.

         CSECT
         ORG         X'1000'
START    LD4I,0      CART1
         LD4I,1      20
         MVSR,0      CART
         BAL,8       TESTNA
         LD1,4       CART
         LD4I,0      CART2
         LD4I,1      20
         MVSR,0      CART
         BAL,8       TESTNA
         LD1,5       CART
         LD4I,0      CART3
         LD4I,1      20
         MVSR,0      CART
         BAL,8       TESTNA
         LD1,6       CART
         BRU         FIN
TESTNA   LD4I,0      NUM               copy the number
         LD4I,1      5
         MVSR,0      NUM1
         LD4I,0      NUM1              translate the digits
         LD4I,1      4
         LD4I,2      TABTRAD           the table
         TRTR,2      NUMERIC1
         BCF,8       EROARE
         LD4I,1      1                 translate the last digit
         TRTR,2      NUMERIC2
         BCF,8       EROARE
         LD4I,0      ALF               copy the name
         LD4I,1      5
         MVSR,0      ALF1
         LD4I,0      ALF1              translate the name
         LD4I,1      5
         TRTR,2      ALFABETI
         BCT,8       *32               return, the card is correct
EROARE   LD1I,0      C'*'              mark the card
         ST1,0       CART
         BRU         0,8
FIN      EQU         *
         ORG         X'1800'
CART1    TEXT        '         1234A ION A'
CART2    TEXT        '         12B45 POPA '  a letter in the number
CART3    TEXT        '         1234J P0PA '  a digit in the name
         ORG         X'1840'
CART     RES         9                 the card
NUM      RES         5                 the number
         RES         1                 the separator
ALF      RES         5                 the name
         RES         60
NUM1     RES         5                 the translated number
ALF1     RES         5                 the translated name
         ORG         X'18A0'
TABTRAD  DATA,64     0                 00-63
         DATA        X'02'             64: the space
         DATA,128    0                 65-192
         DATA,4      X'03030303'       193-196: ABCD
         DATA,5      X'0303030303'     197-201: EFGHI
         DATA,7      0                 202-208
         DATA,4      X'03030303'       209-212: JKLM
         DATA,5      X'0303030303'     213-217: NOPQR
         DATA,8      0                 218-225
         DATA,4      X'03030303'       226-229: STUV
         DATA,4      X'03030303'       230-233: WXYZ
         DATA,6      0                 234-239
         DATA,5      X'0505050505'     240-244: 01234
         DATA,5      X'0505050505'     245-249: 56789
         DATA,6      0                 250-255
NUMERIC1 DATA,4,4    X'080F0404'       tests the digits
NUMERIC2 DATA,4,4    X'080F0101'       tests the last digit
ALFABETI DATA,4,4    X'080F0202'       tests the letters
         END
