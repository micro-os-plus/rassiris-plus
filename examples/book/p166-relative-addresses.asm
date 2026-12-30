* p. 166, example 2: a table of relative addresses. The address of the
* element number INDEX is stored in the word whose address is in R10.
* The elements are counted from 0. The places of A1, A2, and AN are
* chosen.
*
* Initial value: R10 = 00001840, the address of the result

         CSECT
         ORG         X'1000'
         LD4,1       INDEX
         SLL4,1      1                 its relative address
         LDL2,0      TAB2,1            the element
         AD4I,0      TAB2              the absolute address
         ST4,0       10.0
         ORG         X'1800'
TAB2     DATA,2,2    A1-TAB2
         DATA,2,2    A2-TAB2
         DATA,2,2    AN-TAB2
INDEX    DATA,4,4    X'00000001'       the number of the element
A1       EQU         TAB2+X'20'
A2       EQU         TAB2+X'28'
AN       EQU         TAB2+X'30'
         ORG         X'1840'
W        DATA,4,4    X'00000000'       the result
         END
