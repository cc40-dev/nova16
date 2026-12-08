# render_tri (HLE 0x481b) test: draws hollow, filled and dithered triangles.
.skip 0x0800

# red hollow: (10,10) (100,10) (55,80)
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
ADDI 10
ST 0x0404 # y2
CLR A
ADDI 100
ST 0x0405 # x2
CLR A
ADDI 80
ST 0x0406 # y3
CLR A
ADDI 55
ST 0x0407 # x3
CLR A
ST 0x0408 # mode 0
JL call_tri

# green filled: (120,10) (210,10) (165,80)
CLR A
ADDI 10
ST 0x0401
CLR A
ADDI 120
ST 0x0402
CLR A
ADDI 63
SHL 5
ST 0x0403
CLR A
ADDI 10
ST 0x0404
CLR A
ADDI 210
ST 0x0405
CLR A
ADDI 80
ST 0x0406
CLR A
ADDI 165
ST 0x0407
CLR A
ADDI 1
ST 0x0408 # mode 1
JL call_tri

# blue dithered: (230,10) (310,10) (270,80)
CLR A
ADDI 10
ST 0x0401
CLR A
ADDI 230
ST 0x0402
CLR A
ADDI 31
ST 0x0403
CLR A
ADDI 10
ST 0x0404
CLR A
ADDI 310
ST 0x0405
CLR A
ADDI 80
ST 0x0406
CLR A
ADDI 270
ST 0x0407
CLR A
ADDI 2
ST 0x0408 # mode 2
JL call_tri

hang:
JMP hang

################################################################################
call_tri:
# call render_tri through HLE, then return
################################################################################
CLR A
ADDI 18
SHL 10 # 0x4800
ADDI 27 # 0x481b = render_tri
MV A I
JLR I
RET
