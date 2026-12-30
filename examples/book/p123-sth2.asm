* p. 123: the illustration of STH2.
*
* Initial value: R0 = B60B0000

         CSECT
         ORG         X'1000'
         STH2,0      A
         ORG         X'1800'
A        RES,2       1
         END
