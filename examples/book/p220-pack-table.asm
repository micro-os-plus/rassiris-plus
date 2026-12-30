* p. 219 and 220: packs the elements of a table, zoned numbers with 2
* digits, each one over itself, from the last one to the first one.
* ADI has the length and the address of the table, so PACK is indirect
* and indexed. The elements are chosen.

         CSECT
         ORG         X'1000'
         LD4,7       MSK               for BDF, and the index
RET      LD4I,0      TAB,7             the address of the element
         LD4I,1      2                 its length
         PACK,0      *ADI,7
         BDF,7       RET
         ORG         X'1800'
TAB      TEXT        '0001020304050607'
         TEXT        '0809101112131415'
         TEXT        '1617181920212223'
         TEXT        '2425262728293031'
         TEXT        '3233343536373839'
         TEXT        '4041424344454647'
         TEXT        '4849505152535455'
         TEXT        '5657585960616263'
         TEXT        '6465666768697071'
         TEXT        '7273747576777879'
         TEXT        '8081828384858687'
         TEXT        '8889909192939495'
         TEXT        '9697989900010203'
         TEXT        '0405060708091011'
         TEXT        '1213141516171819'
         TEXT        '2021222324252627'
ADI      DATA,1,4    2                 the length of an element
         DATA,3      TAB               the address of the table
MSK      DATA,4      X'200000FE'
         END
