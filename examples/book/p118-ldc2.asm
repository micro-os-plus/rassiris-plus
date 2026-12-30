* p. 118: the illustration of LDC2, the two's complement of a
* halfword.

         CSECT
         ORG         X'1000'
         LDC2,0      A
         ORG         X'1800'
A        DATA,2,2    X'1BC8'
         END
