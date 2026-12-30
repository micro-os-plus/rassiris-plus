* p. 308, example 4: checks if the answer of the operator is DA. The
* answer is in MESOP, after its length, and is chosen. The book prints
* LD4I,2 2, but the length must be in R1. The monitor calls are left
* out: the way followed is shown by R7.

         CSECT
         ORG         X'1000'
TESMEOP  LD4I,0      MESOP+1
         LD4I,1      2
         CPSR,0      AFIRM
         BZ          RESTART
         LD4I,7      1                 stop the program
         BRU         FIN
RESTART  LD4I,7      2                 continue
FIN      EQU         *
         ORG         X'1800'
MESOP    TEXTC       'DA'              the answer
AFIRM    TEXT        'DA'
         END
