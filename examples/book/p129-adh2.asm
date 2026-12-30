* p. 129: the illustration of ADH2.
*
* Initial value: R0 = 2F6F0000

         CSECT
         ORG         X'1000'
         ADH2,0      A
         ORG         X'1800'
A        DATA,2,2    X'0D19'
         END
