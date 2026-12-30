* p. 146: the illustration of CP2. The book prints the flags 0001. The
* difference, 13557 + 29929 = 43486, does not fit in a halfword, and
* p. 145 says that D is then set, without a trap; so the flags are
* 0011.
*
* Initial value: R0 = 34F50000

         CSECT
         ORG         X'1000'
         CP2,0       A
         ORG         X'1800'
A        DATA,2,2    X'8B17'
         END
