* p. 217: the same transfer, with MVSR. The bytes are chosen; they can
* have any values.

         CSECT
         ORG         X'1000'
         LD4I,0      EMI               the address
         LD4I,1      10                the length
         MVSR,0      REC
         ORG         X'1800'
EMI      TEXT        'ABCDEFGHIJ'      the source
REC      RES         10                the destination
         END
