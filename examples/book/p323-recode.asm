* p. 322 to 324, example 14: translates from the FRIDEN code to
* EBCDIC, up to the character STOP, which becomes @; the characters
* without a translation become $. Reading the tape is left out; the
* text is chosen, FELIX 256. Two mistakes of the book are corrected.
* COMAN is there X'0805FF0B', which compares the translated character
* with the code of STOP, so it never stops. The first line of TRAD has
* only 31 characters, without a $ before the 3, and the last one 33;
* all the codes must have an odd number of bits 1.

         CSECT
         ORG         X'1000'
MAIN     LD4I,2      LISTA
         BAL,8       START
         BRU         FIN
START    LD4,7       *R2               the address of the result
         LD4,0       TAMP              the address of the text
         LD4I,1      100               the number of the characters
         LD4I,2      TRAD              the table
         TRTR,2      COMAN
         MVSR,0      *4*7
         BRU         0,8
FIN      EQU         *
R2       EQU         4*2
         ORG         X'1800'
TAMP     DATA,4,4    T1
COMAN    DATA,4,4    X'0804FF0B'       searches for STOP
LISTA    DATA,4,4    REC               the parameters
T1       DATA,10     X'7675437937000215160B'  the text read
         RES         90
REC      RES         100               the result
TRAD     TEXT        '$12$4$$78$$@$$$$$$$3$56$$9$$$$$$'
         TEXT        '0$$T$VW$$Z$$$$$$$$S$U$$XY$$$$$$$'
         TEXT        '$$$L$NO$$R$$$$$$$JK$M$$PQ$$$$$$$'
         TEXT        '$AB$D$$GH$$$$$$$$$$C$EF$$I$$$$$$'
         END         MAIN
