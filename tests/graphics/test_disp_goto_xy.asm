# disp_goto_xy (HLE 0x4809) + render_hori_given_addr (HLE 0x4815) test.
# disp_goto_xy computes the negated in bank address in A and selects the bank,
# render_hori_given_addr consumes that address from param 1.
# result: red line in bank 0, blue line in bank 1, green line in bank 2.
.skip 0x0800

# bank 0: y=20 x=40, red, length 100
CLR A
ADDI 20
ST 0x0401 # y
CLR A
ADDI 40
ST 0x0402 # x
JL call_goto
ST 0x0401 # param 1 = addr from disp_goto_xy
CLR A
ADDI 31
SHL 11
ST 0x0402 # red
CLR A
ADDI 100
ST 0x0403 # length
JL call_hori_given

# bank 1: y=70 x=200, blue, length 80
CLR A
ADDI 70
ST 0x0401
CLR A
ADDI 200
ST 0x0402
JL call_goto
ST 0x0401
CLR A
ADDI 31
ST 0x0402 # blue
CLR A
ADDI 80
ST 0x0403
JL call_hori_given

# bank 2: y=140 x=10, green, length 120
CLR A
ADDI 140
ST 0x0401
CLR A
ADDI 10
ST 0x0402
JL call_goto
ST 0x0401
CLR A
ADDI 63
SHL 5
ST 0x0402 # green
CLR A
ADDI 120
ST 0x0403
JL call_hori_given

hang:
JMP hang

################################################################################
call_goto:
# call disp_goto_xy through HLE, then return
################################################################################
CLR A
ADDI 18
SHL 10 # 0x4800
ADDI 9 # 0x4809 = disp_goto_xy
MV A I
JLR I
RET

################################################################################
call_hori_given:
# call render_hori_given_addr through HLE, then return
################################################################################
CLR A
ADDI 18
SHL 10 # 0x4800
ADDI 21 # 0x4815 = render_hori_given_addr
MV A I
JLR I
RET
