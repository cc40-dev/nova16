.skip 0x0800
# this test should be tested by using debug mode

LD 0x0080 # should be A = 256 (256/1)
LD 0x017f # should be A = 1 (256/256)
LD 0x008f # should be A = 16 (256/16)

CLR A
ADDI 100
MV A B # B = 100
LD 0x02ad # sin 45 deg
MUL A B
SHR 8 # bit shift due to 8.8 fixed point multiplication
# A should now be 70 ish (100sin45)

HLT
