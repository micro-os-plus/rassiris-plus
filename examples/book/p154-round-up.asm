* p. 154: the address in X, rounded up to a multiple of 8. The address
* is chosen.

         CSECT
         ORG         X'1000'
         LD4,0       X
         AD4I,0      7
         EX4,0       MASCA
         ORG         X'1800'
X        DATA,4,4    X'00012345'       the address
MASCA    DATA,4,4    X'FFFFFFF8'
         END
