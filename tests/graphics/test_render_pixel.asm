# render_pixel (HLE 0x480f) test: draws four single pixels.
# result: red at (20,10), green at (40,10), blue at (20,30), white at (40,30).
.skip 0x0800

# red at (20,10)
CLR A
ADDI 10
ST 0x0401 # y
CLR A
ADDI 20
ST 0x0402 # x
CLR A
ADDI 31
SHL 11 # red
ST 0x0403
JL call_pixel

# green at (40,10)
CLR A
ADDI 10
ST 0x0401
CLR A
ADDI 40
ST 0x0402
CLR A
ADDI 63
SHL 5 # green
ST 0x0403
JL call_pixel

# blue at (20,30)
CLR A
ADDI 30
ST 0x0401
CLR A
ADDI 20
ST 0x0402
CLR A
ADDI 31 # blue
ST 0x0403
JL call_pixel

# white at (40,30)
CLR A
ADDI 30
ST 0x0401
CLR A
ADDI 40
ST 0x0402
CLR A
NOT A # white
ST 0x0403
JL call_pixel

hang:
JMP hang

################################################################################
call_pixel:
# call render_pixel through HLE, then return
################################################################################
CLR A
ADDI 18
SHL 10 # 0x4800
ADDI 15 # 0x480f = render_pixel
MV A I
JLR I
RET
