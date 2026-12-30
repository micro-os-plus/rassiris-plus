* p. 140: the illustration of MPU2, with the operands used for MP2.
*
* Initial value: R0 = 05240000

         CSECT
         ORG         X'1000'
         MPU2,0      A
         ORG         X'1800'
A        DATA,2,2    X'0333'
         END
