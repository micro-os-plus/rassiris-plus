* p. 213: the illustration of DVD: -75080 / 132 = -568, and the
* remainder is -104. The LDDA is not in the book.

         CSECT
         ORG         X'1000'
         LDDA,0,5    ZONA2
         DVD,0,2     ZONA1
         ORG         X'1800'
ZONA2    DATA,5      X'75080D'         the dividend
ZONA1    DATA,2      X'132C'           the divisor
         END
