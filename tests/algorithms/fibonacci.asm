# B and C = 1. B is previous, C is 2nd previous.

ADDI 1
MV A B
MV A C

INC 15 # 15 iterations

loop_start:
ADD B C
MV B C
MV A B
INC -1
JZ 2
JMP loop_start
HLT
