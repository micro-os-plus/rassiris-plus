* p. 146: the illustration of CP4. The first number is the larger one,
* both with and without a sign, so S = 0 and C = 0.
*
* Initial value: R0 = CDBED813

         CSECT
         ORG         X'1000'
         CP4,0       A
         ORG         X'1800'
A        DATA,4,4    X'8DE573D0'
         END
