* p. 211: the illustration of SBD. The LDDA is not in the book.

         CSECT
         ORG         X'1000'
         LDDA,0,4    ZONA2
         SBD,0,3     ZONA1
         ORG         X'1800'
ZONA2    DATA,4,4    X'0093012C'       the second zone
ZONA1    DATA,3      X'08294D'         the first zone
         END
