* p. 174: the example of CYBR.

         CSECT
         ORG         X'1000'
         LD4I,2      ALFA
         LD4I,3      5
         CYBR,2      X'40'
         LD4,4       ALFA+4            5 is a space, 6 is not
         ORG         X'1800'
ALFA     TEXT        '12345678'
         END
