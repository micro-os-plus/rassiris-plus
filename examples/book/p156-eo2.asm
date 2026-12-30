* p. 156: the illustration of EO2.
*
* Initial value: R0 = 943D0000

         CSECT
         ORG         X'1000'
         EO2,0       A
         ORG         X'1800'
A        DATA,2,2    X'B609'
         END
