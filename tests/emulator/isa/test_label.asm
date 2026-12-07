# Test label jump off-by-1 fix
CLR A
ADDI 10
my_label:
ADDI -1
JANZ my_label
HLT
