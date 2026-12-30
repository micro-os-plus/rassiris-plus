* p. 125: the illustration of STS2. Only the bits selected by the mask
* in R1 are stored.
*
* Initial value: R0 = 36DE0000
* Initial value: R1 = 97630000, the mask

         CSECT
         ORG         X'1000'
         STS2,0      A
         ORG         X'1800'
A        DATA,2,2    X'AE2D'
         END
