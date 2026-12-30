* p. 148, example 1: additions and increments. R14 is 0, so 14.A5 is
* A5.

         CSECT
         ORG         X'1000'
         LD4,0       A2
         AD4I,0      6
         ADH2,0      14.A5
         AD4,0       *A1
         ADH2,0      A3+2
         ADL2,0      A5
         LD4I,10     A3
         AD4,0       10.4
         ADH2,0      8,10
         AD4,10      0
         AD4I,0      A3
         IC4,4       A1
         IC2,7       A2
         IC2,1       *0
         IC2,15      10.0
         ORG         X'1800'
A1       DATA,4,4    A3
A2       DATA,4,4    0
A3       DATA,4,4    1
A4       DATA,4,4    2
A5       DATA,2,2    -1
         END
