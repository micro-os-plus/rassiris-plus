* p. 207: the illustration of ZAD. The LDDA is not in the book.

         CSECT
         ORG         X'1000'
         LDDA,0,4    ZONA2
         ZAD,0,3     ZONA1
         ORG         X'1800'
ZONA2    DATA,4,4    -1                the second zone
ZONA1    DATA,3      X'64395C'         the first zone
         END
