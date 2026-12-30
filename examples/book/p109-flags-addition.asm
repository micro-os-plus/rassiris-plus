* p. 109 and 110: the flags after the addition of 1000...0 and
* 1000...0. The carries r0 = 1 and r1 = 0 are different, so D = 1; the
* result is 0, Z = 1; S = 0 xor D = 1; and C = r0 = 1. The overflow is
* masked (DB=1), to reach the end.
*
* The trap for the binary overflow is disabled.

         CSECT
         ORG         X'1000'
         LD2I,0      X'8000'
         ADH2,0      A
         ORG         X'1800'
A        DATA,2,2    X'8000'
         END
