* p. 318, example 11: replaces with CAR2 the characters of IDENT up to
* the first one equal to CAR1, and counts them. The book prints an
* asterisk outside of the apostrophes of IDENT; the length 8 is that
* without it. The macro-instructions are left out.

         CSECT
         ORG         X'1000'
START    LD1,2       CAR2              the replacement
         LD1,3       CAR1              the character searched for
         LD4I,0      IDENT             the address of the string
         LD4I,1      8                 its length
         BAL,8       TRTR
         BRU         FIN
TRTR     ST1,2       CYBR+3            changes the instruction CYBR
         ST1,3       PARAM+3           and the parameters
         TRTR,0      PARAM
         LDH2,2      6                 the number of the characters
         STH2,2      TALLY
CYBR     CYBR,0      0
         BRU         0,8
FIN      EQU         *
         ORG         X'1800'
CAR1     DATA        'A'               the character searched for
CAR2     DATA        C'1'              the replacement
TALLY    RES,2       1                 the counter
LINIE    DATA,2      X'C0'             the code of the line
IDENT    TEXT        '3BBA*A12'        the string
         RES         2
PARAM    DATA,4,4    X'0800FF00'
         END
