# render_rect test: draws outline, filled and dithered rects.
.skip 0x0800

# red outline at x=20 y=56 w=80 h=80
CLR A
ADDI 56
ST 0x0401 # y
CLR A
ADDI 20
ST 0x0402 # x
CLR A
ADDI 31
SHL 11
ST 0x0403 # red
CLR A
ADDI 80
ST 0x0404 # height
CLR A
ADDI 80
ST 0x0405 # width
CLR A
ST 0x0406 # mode 0
JL call_rect

# green filled at x=120 y=56 w=80 h=80
CLR A
ADDI 56
ST 0x0401
CLR A
ADDI 120
ST 0x0402
CLR A
ADDI 63
SHL 5
ST 0x0403 # green
CLR A
ADDI 80
ST 0x0404
CLR A
ADDI 80
ST 0x0405
CLR A
ADDI 1
ST 0x0406 # mode 1
JL call_rect

# blue dithered at x=220 y=56 w=80 h=80
CLR A
ADDI 56
ST 0x0401
CLR A
ADDI 220
ST 0x0402
CLR A
ADDI 31
ST 0x0403 # blue
CLR A
ADDI 80
ST 0x0404
CLR A
ADDI 80
ST 0x0405
CLR A
ADDI 2
ST 0x0406 # mode 2
JL call_rect

hang:
JMP hang

################################################################################
call_rect:
# call render_rect through HLE, then return
################################################################################
CLR A
ADDI 18
SHL 10 # 0x4800
ADDI 30 # 0x481e = render_rect
MV A I
JLR I
RET
