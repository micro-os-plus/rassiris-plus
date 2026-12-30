* p. 205: the illustration of PACK.

         CSECT
         ORG         X'1000'
         LD4I,0      ZONA2
         LD4I,1      5
         PACK,0,4    ZONA1
         ORG         X'1800'
ZONA1    DATA,4,4    -1                the packed number
ZONA2    DATA,5      X'F3F9F0F1C5'     the zoned number
         END
