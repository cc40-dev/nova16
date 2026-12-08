# render_circle test: draws hollow, filled and dithered circles.
# params: center_y, center_x, color, radius, mode (0=hollow, 1=filled, 2=dither)
# result: red ring, green disk, blue dotted disk.
.skip 0x0800

# red hollow at (160,96) r=60
CLR A
ADDI 96
ST 0x0401 # center y
CLR A
ADDI 160
ST 0x0402 # center x
CLR A
ADDI 31
SHL 11
ST 0x0403 # color
CLR A
ADDI 60
ST 0x0404 # radius
CLR A
ST 0x0405 # mode 0
JL call_circle

# green filled at (60,96) r=40
CLR A
ADDI 96
ST 0x0401
CLR A
ADDI 60
ST 0x0402
CLR A
ADDI 63
SHL 5
ST 0x0403
CLR A
ADDI 40
ST 0x0404
CLR A
ADDI 1
ST 0x0405 # mode 1
JL call_circle

# blue dithered at (260,96) r=40
CLR A
ADDI 96
ST 0x0401
CLR A
ADDI 260
ST 0x0402
CLR A
ADDI 31
ST 0x0403
CLR A
ADDI 40
ST 0x0404
CLR A
ADDI 2
ST 0x0405 # mode 2
JL call_circle

hang:
JMP hang

################################################################################
call_circle:
# call render_circle through HLE, then return
################################################################################
CLR A
ADDI 18
SHL 10 # 0x4800
ADDI 33 # 0x4821 = render_circle
MV A I
JLR I
RET
