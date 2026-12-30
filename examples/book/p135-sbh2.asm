* p. 135: the illustration of SBH2. The book prints 0010100010001110,
* 288E, but 67AC - 3F9E is 280E: one bit is wrong.
*
* Initial value: R0 = 67AC0000

         CSECT
         ORG         X'1000'
         SBH2,0      A
         ORG         X'1800'
A        DATA,2,2    X'3F9E'
         END
