* p. 162: the remainder of the division of (R0) by 8, in the left half
* of R0. The book prints SRL2,0 12, but the remainder has 3 of the 16
* bits, so the shift must be 13. With 12, the result here would be 15
* and not 7. The number is chosen: 1975 = 8 x 246 + 7.
*
* Initial value: R0 = 000007B7, 1975

         CSECT
         ORG         X'1000'
         SRC4,0      3                 the remainder in the bits 0 to
*                                      2
         SRL2,0      13
         END
