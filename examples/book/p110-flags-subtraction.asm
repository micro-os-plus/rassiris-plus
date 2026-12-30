* p. 110: the flags after the subtraction 07F2 - 40FF.
*
* Initial value: R0 = 07F20000

         CSECT
         ORG         X'1000'
         SBH2,0      A
         ORG         X'1800'
A        DATA,2,2    X'40FF'
         END
