* p. 114: the illustration of LDL2. The left half of the register is
* set to 0, so the flag S is always 0.
*
* Initial value: R0 = 00000000

         CSECT
         ORG         X'1000'
         LDL2,0      A
         ORG         X'1800'
A        DATA,2,2    X'CF23'
         END
