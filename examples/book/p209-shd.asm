* p. 209: the illustration of SHD, with 4 digits to the right. The
* LDDA is not in the book.

         CSECT
         ORG         X'1000'
         LDDA,0,4    ZONA2
         SHD,0       X'404'
         ORG         X'1800'
ZONA2    DATA,4,4    X'9492213C'
         END
