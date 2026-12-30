* p. 150, example 4: the product of two signed integers of 16 bits.
* MP2 multiplies fractions, so its result is twice the product; the
* shift corrects it. The numbers are chosen: 123 x -45 = -5535.

         CSECT
         ORG         X'1000'
         LDH2,0      OP2
         MP2,0       OP1
         SRA4,0      1
         ST4,0       REZ
         ORG         X'1800'
OP1      DATA,2,2    X'FFD3'           the multiplier, -45
OP2      DATA,2,2    X'007B'           the multiplicand, 123
REZ      RES,4       1
         END
