* p. 133: the illustration of IC2, with an increment of 11.

         CSECT
         ORG         X'1000'
         IC2,11      A
         ORG         X'1800'
A        DATA,2,2    X'96BC'
         END
