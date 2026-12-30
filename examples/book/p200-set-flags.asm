* p. 199 and 200: the same, with the field Q of the instruction LDC
* used as the mask. The last instruction sets all the flags.

         CSECT
         ORG         X'1000'
         LDC,9       *
         STC,9       X
         LDC,15      *
         ORG         X'1800'
X        DATA        0
         END
