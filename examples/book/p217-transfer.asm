* p. 217: the transfer of a zone with decimal instructions. It is
* correct only when the zone has a packed decimal number. The number
* is chosen.

         CSECT
         ORG         X'1000'
         LDDA,0,10   REC
         ZAD,0,10    EMI
         ORG         X'1800'
EMI      DATA,10     D'1234567890123456789'  the source
REC      RES         10                the destination
         END
