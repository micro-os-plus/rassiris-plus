* p. 120 and 121: the illustration of LDS2. Only the bits selected by
* the mask in R1 are loaded.
*
* Initial value: R0 = 27480000
* Initial value: R1 = 1D3D0000, the mask

         CSECT
         ORG         X'1000'
         LDS2,0      A
         ORG         X'1800'
A        DATA,2,2    X'9675'
         END
