# fill_disp test: fills the entire framebuffer with one color.
# result: the whole screen is solid green.
.skip 0x0800

CLR A
ADDI 63
SHL 5 # green (0x07e0)
ST 0x0401 # param 1 = color

JL call_fill_disp

hang:
JMP hang

################################################################################
call_fill_disp:
# call fill_disp through HLE, then return
################################################################################
CLR A
ADDI 18
SHL 10 # 0x4800
ADDI 12 # 0x480c = fill_disp
MV A I
JLR I
RET
