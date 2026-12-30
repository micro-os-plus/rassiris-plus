* p. 199, example 1: LDC and STC set the bits 4 and 7 of X to 1,
* without changing the others.

         CSECT
         ORG         X'1000'
         LDC,9       MASCA
         STC,9       X
         ORG         X'1800'
X        DATA        0
MASCA    DATA        X'0F'
         END
