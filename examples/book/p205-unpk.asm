* p. 205: the illustration of UNPK. The book prints F0 for the digit
* before the last one of the result; it must be F9, since the packed
* number is 0341799.

         CSECT
         ORG         X'1000'
         LD4I,0      ZONA2
         LD4I,1      6
         UNPK,0,4    ZONA1
         ORG         X'1800'
ZONA1    DATA,4,4    X'0341799C'       the packed number
ZONA2    RES         6                 the zoned number
         END
