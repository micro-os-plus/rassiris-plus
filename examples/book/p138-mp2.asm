* p. 138: the illustration of MP2, the product of two fractions.
*
* Initial value: R0 = 05240000

         CSECT
         ORG         X'1000'
         MP2,0       A
         ORG         X'1800'
A        DATA,2,2    X'0333'
         END
