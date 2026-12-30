* p. 192: a sequence that is not executed the first time. BCF,0 (34)
* is an unconditional branch, and is changed to BCT,0 (35), which has
* no effect. The book uses the label BRU for the first instruction.
* The sequence counts here its executions; the two calls and the
* return are not in the book. At a third call, IC2,1 would change the
* code again, to 36.

         CSECT
         ORG         X'1000'
BRU      BCF,0       A                 at first, a branch
         IC4,1       COUNT             the sequence
A        IC2,1       BRU               changes BCF to BCT
         BRU         0,9               return
MAIN     BAL,9       BRU
         BAL,9       BRU
         ORG         X'1800'
COUNT    DATA,4,4    X'00000000'       the executions of the sequence
         END         MAIN
