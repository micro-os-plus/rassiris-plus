* p. 321 and 322, example 13: tests if a zone has only spaces; if not,
* R0 has the address after the first other character, and R1 the
* length that remains. The first two sequences, which prepare the zone
* with and without such a character, at the place 200, and R7, which
* shows the way followed, are not in the book.

         CSECT
         ORG         X'1000'
START    LD4I,0      SPATIU
         LD4I,1      256
         CYBR,0      X'40'             spaces
         BAL,8       TEST
         LD1I,0      C'*'
         ST1,0       SPATIU+200
         BAL,8       TEST
         BRU         FIN
TEST     LD4I,0      SPATIU            the address of the zone
         LD4I,1      256               its length
         TRTR,0      COMAN
         BCF,8       ET1               a character that is not a space
         AD4I,7      1                 only spaces
         BRU         0,8
ET1      AD4I,7      16                not only spaces
         BRU         0,8
FIN      EQU         *
         ORG         X'1800'
SPATIU   RES         256               the zone
COMAN    DATA,4,4    X'080EFF40'
         END
