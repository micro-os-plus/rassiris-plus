* p. 191 and 192, example 3: a sequence that is executed only the
* first time, because the program changes the code of an instruction,
* from BCT (35) to BRU (38). The sequence counts here its executions;
* the two calls and the return are not in the book.

         CSECT
         ORG         X'1000'
NOP      BCT,0       A                 at first, without effect
         IC4,1       COUNT             the sequence
         IC2,3       NOP               changes NOP to BRU
A        BRU         0,9               return
MAIN     BAL,9       NOP
         BAL,9       NOP
         ORG         X'1800'
COUNT    DATA,4,4    X'00000000'       the executions of the sequence
         END         MAIN
