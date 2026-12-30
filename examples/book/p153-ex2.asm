* p. 153 and 154: the illustration of EX2.
*
* Initial value: R0 = B52D0000

         CSECT
         ORG         X'1000'
         EX2,0       A
         ORG         X'1800'
A        DATA,2,2    X'8B78'
         END
