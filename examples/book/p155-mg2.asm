* p. 155: the illustration of MG2.
*
* Initial value: R0 = 58A70000

         CSECT
         ORG         X'1000'
         MG2,0       A
         ORG         X'1800'
A        DATA,2,2    X'3649'
         END
