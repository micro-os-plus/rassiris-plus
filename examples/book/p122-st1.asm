* p. 122: the illustration of ST1.
*
* Initial value: R0 = 8E000000

         CSECT
         ORG         X'1000'
         ST1,0       A
         ORG         X'1800'
A        RES,1       1
         END
