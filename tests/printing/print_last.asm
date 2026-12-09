.skip 0x0800
loop:
JL clear_screen
LD 0x0004 # last key pressed
ST 0x0404
CLR A
NOT A
ST 0x0403
CLR A
ADDI 10
ST 0x0401
ST 0x0402
JL call_print_char
JL wait_next_frame
JMP loop


clear_screen:
# set param to color black and then call fill display with color
CLR A
ST 0x0401
ADDI 0x48
SHL 8
ADDI 0x0c
JLR A
RET

call_print_char:
CLR A
ADDI 0x48
SHL 8
ADDI 0x27
JLR A
RET

wait_next_frame:
CLR A
ADDI 4
MV A B

wf_poll:
LD 0x0009
MV A I
LD 0x0506
SUB A I
JAZ wf_poll
MV I A
ST 0x0506
MV B A
ADDI -1
MV A B
JANZ wf_poll
RET
