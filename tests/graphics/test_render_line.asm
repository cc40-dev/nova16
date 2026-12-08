# render_line test: draws three lines with bresenham.
# result:
# red diagonal top left to bottom right, green diagonal top right to
# bottom left, blue vertical line down the middle.
.skip 0x0800

# red: (10,10) -> (300,180)
CLR A
ADDI 10
ST 0x0401 # y1
CLR A
ADDI 10
ST 0x0402 # x1
CLR A
ADDI 31
SHL 11
ST 0x0403 # color
CLR A
ADDI 180
ST 0x0404 # y2
CLR A
ADDI 300
ST 0x0405 # x2
JL call_line

# green: (300,10) -> (10,180)
CLR A
ADDI 10
ST 0x0401
CLR A
ADDI 300
ST 0x0402
CLR A
ADDI 63
SHL 5
ST 0x0403
CLR A
ADDI 180
ST 0x0404
CLR A
ADDI 10
ST 0x0405
JL call_line

# blue: (160,20) -> (160,170)
CLR A
ADDI 20
ST 0x0401
CLR A
ADDI 160
ST 0x0402
CLR A
ADDI 31
ST 0x0403
CLR A
ADDI 170
ST 0x0404
CLR A
ADDI 160
ST 0x0405
JL call_line

hang:
JMP hang

################################################################################
call_line:
# call render_line through HLE, then return
################################################################################
CLR A
ADDI 18
SHL 10 # 0x4800
ADDI 24 # 0x4818 = render_line
MV A I
JLR I
RET
