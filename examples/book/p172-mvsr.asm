* p. 172: the example of MVSR. The addresses are printed; the
* registers are chosen.
*
* Initial value: R0 = 00005800, the address of the string
* Initial value: R1 = 00000004, its length

         CSECT
         ORG         X'1000'
         MVSR,0      REC
         ORG         X'5800'
EMI      TEXT        'ABCDEF'          the source
         ORG         X'5900'
REC      TEXT        '123456'          the destination
         END
