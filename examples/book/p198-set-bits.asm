* p. 198: LDTM and STTM set the first two bits of X to 0 and 1,
* without changing the others. The book has X equal to 0; here its
* first bit, and some of the others, are 1, to show the effect.

         CSECT
         ORG         X'1000'
         LDTM,12     MASCA             the masks 0, 1
         STTM,12     X                 the bits 0 and 1
         ORG         X'1800'
MASCA    DATA        X'70'
X        DATA        X'A5'             in the book, 0
         END
