* p. 198: the illustration of STTM. The masks are 1011, and the
* instruction selects 1101.
*
* The masks of the overflow traps: DS=1 DD=1 DB=1

         CSECT
         ORG         X'1000'
         STTM,13     A
         ORG         X'1800'
A        DATA        0
         END
