* p. 159: the illustration of SLL2, a logical shift to the left. The
* trace shows SH2, the only instruction for all the shifts of a
* halfword.
*
* Initial value: R7 = 1E710000

         CSECT
         ORG         X'1000'
         SLL2,7      5
         END
