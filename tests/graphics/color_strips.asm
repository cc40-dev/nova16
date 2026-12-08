# draws an 8 color striped pattern in each display bank, then spins forever.
# row order: red, green, blue, white, yellow, cyan, magenta, gray.
.skip 0x0800

# fill bank 0 (rows 0-63)
CLR A
ST 0x001b
JL fill_screen

# fill bank 1 (rows 64-127)
CLR A
ADDI 1
ST 0x001b
JL fill_screen

# fill bank 2 (rows 128-191)
CLR A
ADDI 2
ST 0x001b
JL fill_screen

hang:
JMP hang

################################################################################
fill_screen:
# fills the selected display bank with 8 horizontal stripes of 8 rows each
################################################################################

CLR I
INC -1 # move I to the end of memory, aka first display pixel

# red (0xf800)
CLR A
ADDI 31
SHL 11
MV A D
JL fill_stripe

# green (0x07e0)
CLR A
ADDI 63
SHL 5
MV A D
JL fill_stripe

# blue (0x001f)
CLR A
ADDI 31
MV A D
JL fill_stripe

# white (0xffff)
CLR A
NOT A
MV A D
JL fill_stripe

# make cmy colors by OR-ing other colors

# yellow
CLR A
ADDI 63
SHL 5
MV A B # B = green
CLR A
ADDI 31
SHL 11
OR A B
MV A D
JL fill_stripe

# cyan
CLR A
ADDI 63
SHL 5
MV A B # B = green
CLR A
ADDI 31
OR A B
MV A D
JL fill_stripe

# magenta
CLR A
ADDI 31
MV A B # B = blue
CLR A
ADDI 31
SHL 11
OR A B
MV A D
JL fill_stripe

# gray (0x8410)
CLR A
ADDI 16
SHL 11
ADDI 1040 # 0x0410, so A = 0x8410
MV A D
JL fill_stripe

RET

################################################################################
fill_stripe:
# fills the next 8 rows (2560 pixels) with the color in D
# params:
# 1 - color (in D)
################################################################################

CLR A
ADDI 5
SHL 9 # A = 2560
MV A B # B = pixel counter
stripe_loop:
# "i = 2560; i != 0; i--"
MV D A
STR A I
INC -1
MV B A
ADDI -1
MV A B
JANZ stripe_loop
RET
