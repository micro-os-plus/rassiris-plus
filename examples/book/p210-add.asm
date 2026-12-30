* p. 210: the illustration of ADD. The LDDA is not in the book.

         CSECT
         ORG         X'1000'
         LDDA,0,4    ZONA2
         ADD,0,3     ZONA1
         ORG         X'1800'
ZONA2    DATA,4,4    X'0976813C'       the second zone
ZONA1    DATA,3      X'50425C'         the first zone
         END
