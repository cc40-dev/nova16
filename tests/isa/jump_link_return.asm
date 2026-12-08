.skip 2048
# we have to write the instruction RET to 2047
ADDI 0b00101000
SHL 8
ST 2047
JL 2000 # just go somewhere before the RET
CLR A
ADDI 100 # if everything went right A should be 100 by the end
HLT
