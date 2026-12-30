* p. 130: the illustration of ADL2.
*
* Initial value: R0 = 0BAF9D1D

         CSECT
         ORG         X'1000'
         ADL2,0      A
         ORG         X'1800'
A        DATA,2,2    X'C658'
         END
