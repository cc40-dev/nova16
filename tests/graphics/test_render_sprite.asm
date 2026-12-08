# render_sprite (HLE 0x4824) test.
# params: start_y, start_x, pointer, width, height
# a red 4x4 sprite with a green 2x2 center is drawn at (30,30). a second 2x2
# sprite at (100,30) contains the transparency key 0xf81f.
.skip 0x0800

# build the 4x4 sprite in scratchpad at 0x0420
CLR A
ADDI 33
SHL 5 # A = 0x0420
MV A I # I = sprite cursor

CLR A
ADDI 31
SHL 11
MV A D # D = red
STR D I
INC 1
STR D I
INC 1
STR D I
INC 1
STR D I
INC 1
STR D I
INC 1

CLR A
ADDI 63
SHL 5
MV A D # D = green
STR D I
INC 1
STR D I
INC 1

CLR A
ADDI 31
SHL 11
MV A D # D = red
STR D I
INC 1
STR D I
INC 1

CLR A
ADDI 63
SHL 5
MV A D # D = green
STR D I
INC 1
STR D I
INC 1

CLR A
ADDI 31
SHL 11
MV A D # D = red
STR D I
INC 1
STR D I
INC 1
STR D I
INC 1
STR D I
INC 1
STR D I

# draw it at x=30 y=30
CLR A
ADDI 30
ST 0x0401 # start y
CLR A
ADDI 30
ST 0x0402 # start x
CLR A
ADDI 33
SHL 5 # pointer = 0x0420
ST 0x0403
CLR A
ADDI 4
ST 0x0404 # width
CLR A
ADDI 4
ST 0x0405 # height
JL call_sprite

# build a 2x2 sprite with one transparent pixel at 0x0440
CLR A
ADDI 34
SHL 5 # A = 0x0440
MV A I

CLR A
ADDI 31
SHL 11
MV A D # red
STR D I
INC 1

CLR A
ADDI 31
SHL 11
ADDI 31
MV A D # 0xf81f transparency key
STR D I
INC 1

CLR A
ADDI 63
SHL 5
MV A D # green
STR D I
INC 1

CLR A
NOT A
MV A D # white
STR D I

# draw it at x=100 y=30
CLR A
ADDI 30
ST 0x0401
CLR A
ADDI 100
ST 0x0402
CLR A
ADDI 34
SHL 5 # pointer = 0x0440
ST 0x0403
CLR A
ADDI 2
ST 0x0404
CLR A
ADDI 2
ST 0x0405
JL call_sprite

hang:
JMP hang

################################################################################
call_sprite:
# call render_sprite through HLE, then return
################################################################################
CLR A
ADDI 18
SHL 10 # 0x4800
ADDI 36 # 0x4824 = render_sprite
MV A I
JLR I
RET
