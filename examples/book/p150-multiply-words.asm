* p. 150: the product of two signed integers of 32 bits, on 64 bits.
* The numbers are chosen: 100000 x -30000 = -3000000000.

         CSECT
         ORG         X'1000'
         LD4,0       OP2
         MP4,0       OP1
         SRA8,0      1
         ST8,0       REZ
         ORG         X'1800'
OP1      DATA,4,4    X'FFFF8AD0'       the multiplier, -30000
OP2      DATA,4,4    X'000186A0'       the multiplicand, 100000
REZ      RES,8       1
         END
