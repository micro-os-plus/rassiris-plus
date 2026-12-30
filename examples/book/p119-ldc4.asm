* p. 119: the illustration of LDC4, the two's complement of a word.
* The flags are from fig. 3.13, for a result greater than 0.

         CSECT
         ORG         X'1000'
         LDC4,0      A
         ORG         X'1800'
A        DATA,4,4    X'CD6D0230'
         END
