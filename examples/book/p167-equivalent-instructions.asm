* p. 167: the observation on the program on p. 166. LD4I,0 TAB2,0 can
* replace AD4I,0 TAB2, and each of the last two instructions can
* replace ST4,0 10.0.
*
* Initial value: R0 = 00000028, the relative address, from LDL2,0
* TAB2,1
* Initial value: R10 = 00001840, the address of the result

         CSECT
         ORG         X'1000'
         LD4I,0      TAB2,0
         ST4,0       0,10
         ST4,0       *4*10
         ORG         X'1800'
TAB2     DATA,2,2    X'0028'           the table
         ORG         X'1840'
W        DATA,4,4    X'00000000'       the result
         END
