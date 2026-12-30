* p. 145: the two illustrations of CP1.
*
* Initial value: R0 = B5000000
* Initial value: R1 = 9B000000

         CSECT
         ORG         X'1000'
         CP1,0       A
         CP1,1       B
         ORG         X'1800'
A        DATA,1      X'B5'
B        DATA,1      X'DA'
         END
