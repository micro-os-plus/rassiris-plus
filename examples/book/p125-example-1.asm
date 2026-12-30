* p. 125 and 126, example 1: loads and stores. In the last line but
* two, the address is A5+(R1) = A1-10+10 = A1. The book prints
* A1:000FFFFFF there, with a digit too many. L(10) is a word for LD4,
* but a halfword for LDH2.

         CSECT
         ORG         X'1000'
         LD4I,12     A1
         LD4,0       A1
         LDH2,0      A2
         LD4I,0      -1,0
         LDL2,0      A3+2
         LD2I,0      X'FF'
         LD4,1       12.4
         ST4,0       A4
         STH2,0      12.8
         STH2,0      8,12
         ST1,0       *12.16,1
         LD4,7       L(10)
         LDH2,7      L(10)
         ORG         X'1800'
A1       DATA,4,4    -1
A2       DATA,4,4    10
A3       DATA,4,4    X'BB'
A4       RES,4       1
A5       DATA,4,4    A1-10
         END
