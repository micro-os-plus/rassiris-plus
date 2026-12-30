* p. 113: the illustration of LDH2.
*
* Initial value: R0 = 00000000

         CSECT
         ORG         X'1000'
         LDH2,0      A
         ORG         X'1800'
A        DATA,2,2    X'E265'
         END
