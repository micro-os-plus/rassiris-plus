* p. 127, example 3: the access to the fields of the general
* information zone (ZIG), with a base register. R15 has the address of
* the table of the segments, whose first word is the address of the
* zone. The contents of the zone are chosen; the book gives only the
* offsets.
*
* Initial value: R15 = 00001800

         CSECT
         ORG         X'1000'
         LD4,9       15.0
         LD1,0       9.18
         LD1,0       9.19
         LD4I,2      9.20
         ORG         X'1800'
TABS     DATA,4,4    X'00001840'       the address of the zone
         ORG         X'1840'
ZIG      RES,1       18
         DATA,1      X'04'             +18, the return code
         DATA,1      X'2A'             +19, the key
         DATA,4,4    X'F1F9F7F6'       +20, the date
         END
