# render_hori_line test: draws three horizontal lines.
# result:
# red row at y=20 from x=10, green row at y=60 from x=40,
# blue row at y=120 from x=0.
.skip 0x0800

# red: y=20 x=10 len=100
CLR A
ADDI 20
ST 0x0401 # y
CLR A
ADDI 10
ST 0x0402 # x
CLR A
ADDI 31
SHL 11
ST 0x0403 # color
CLR A
ADDI 100
ST 0x0404 # length
JL call_hori_line

# green: y=60 x=40 len=200
CLR A
ADDI 60
ST 0x0401
CLR A
ADDI 40
ST 0x0402
CLR A
ADDI 63
SHL 5
ST 0x0403
CLR A
ADDI 200
ST 0x0404
JL call_hori_line

# blue: y=120 x=0 len=320
CLR A
ADDI 120
ST 0x0401
CLR A
ST 0x0402
CLR A
ADDI 31
ST 0x0403
CLR A
ADDI 320
ST 0x0404
JL call_hori_line

hang:
JMP hang

################################################################################
call_hori_line:
# call render_hori_line through HLE, then return
################################################################################
CLR A
ADDI 18
SHL 10 # 0x4800
ADDI 18 # 0x4812 = render_hori_line
MV A I
JLR I
RET
