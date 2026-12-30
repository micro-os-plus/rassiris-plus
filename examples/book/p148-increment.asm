* p. 148: how to increment a word by more than 15.

         CSECT
         ORG         X'1000'
         LD4,0       A3
         AD4I,0      X'BB'
         ST4,0       A3
         ORG         X'1800'
A3       DATA,4,4    1
         END
