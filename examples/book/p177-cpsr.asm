* p. 177 and 178: the example of CPSR. The strings have 3 equal
* characters, and the first string is less than the second one.

         CSECT
         ORG         X'1000'
         LD4I,0      ALFA
         LD4I,1      6
         CPSR,0      BETA
         ORG         X'1800'
ALFA     DATA,6      X'F3F3'
BETA     DATA,6      X'F3F3F3'
         END
