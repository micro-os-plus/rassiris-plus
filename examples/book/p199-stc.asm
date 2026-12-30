* p. 199: the illustration of STC. The flags are 1110, and the
* instruction selects 0101. The first instruction, which sets the
* flags, is that of p. 200.

         CSECT
         ORG         X'1000'
         LDC,14      *
         STC,5       A
         ORG         X'1800'
A        DATA        0
         END
