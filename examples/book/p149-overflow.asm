* p. 149: an addition that sets the flag D. As the mask DB is 0, the
* last instruction causes a trap.

         CSECT
         ORG         X'1000'
         LD2I,4      X'7000'
         ADH2,4      L(X'4000')
         ORG         X'1800'
         END
