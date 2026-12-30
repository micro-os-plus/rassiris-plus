* p. 113: the illustration of LD4.
*
* Initial value: R0 = 00000000

         CSECT
         ORG         X'1000'
         LD4,0       A
         ORG         X'1800'
A        DATA,4,4    X'0B6F01DB'
         END
