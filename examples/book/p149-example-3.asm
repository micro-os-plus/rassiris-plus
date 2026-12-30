* p. 149 and 150, example 3: comparisons. For the last instruction the
* book prints 0101. It compares 0001 with FFFF, which gives 0001;
* `CP2,3 14` would give 0101, and would use R3, which is loaded just
* before. Both are shown.

         CSECT
         ORG         X'1000'
         LD8,0       A1
         CP4,0       A3
         CP4,0       A2
         CP2,0       A3+2
         CP2,0       A3
         CP2,0       A2
         CP1,0       A3
         CP1,0       A2
         CP1,1       1
         CP1I,1      X'FF'
         CP1I,1      100
         LD4,3       A4
         CP2,0       2
* not in the book:
         CP2,3       14
         ORG         X'1800'
A1       DATA,4,8    X'0001FFFF'
A2       DATA,4,4    -1
A3       DATA,4,4    1
A4       DATA,4,4    X'04F0700F'
         END
