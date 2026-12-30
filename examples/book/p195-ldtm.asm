* p. 195 and 196: the illustration of LDTM. The masks 0000 become
* 0010: the instruction selects DD and DB. The STTM is not in the
* book; it stores the masks, to show them.

         CSECT
         ORG         X'1000'
         LDTM,3      A
         STTM,15     B
         ORG         X'1800'
A        DATA        X'60'
B        DATA        0
         END
