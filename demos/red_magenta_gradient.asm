.skip 0x0800

# vars:
# 0x0500 = 0xf800 : pure red
# 0x0502 = current color
# 0x0503 = 10 : width of each color strip
# 0x0504 = 5 : width of each dither color strip
# 0x0506 = current rect x, start at 0

# initialize vars
ADDI 0xf8
SHL 8
ST 0x0500
ST 0x0502
CLR A
ST 0x0501
ST 0x0506
ADDI 5
ST 0x0504
ADDI 5
ST 0x0503

CLR A

# loop 32 times
# how this works:
# each loop we draw a rect filled 10 px wide, 5 pixels left we draw a dithered
# one that overlaps with previous one.
#
# gradually color gets incremented and thus becomes bluer

INC 32
# loop 32 times
main_loop:

JL draw_current_rect

LD 0x0502
ADDI 1
ST 0x0502 # increment color, make it a bit bluer
LD 0x0506
ADDI 10
ST 0x0506

INC -1
MV I A
JANZ main_loop

hang:
JMP hang

draw_current_rect:
# does the rectangle and dithered rectangle drawing stuff

# filled rect
CLR A
ST 0x0401 # y pos = 0
ADDI 1
ST 0x0406 # mode = 1, filled
ADDI 9
ST 0x0405 # width = 10
ADDI 182
ST 0x0404 # height = 192
LD 0x0502
ST 0x0403 # give current color
LD 0x0506
ST 0x0402 # give current x pos

CLR A
ADDI 0x48
SHL 8
ADDI 0x1e
MV A G
JLR G # call the firmware draw rect func for filled

# dithered
LD 0x0402
ADDI -5
ST 0x0402 # move x 5 back
LD 0x0406
ADDI 1
ST 0x0406 # change to mode 2 dithered
LD 0x0405
ADDI -5
ST 0x0405 # change width to 5
# G was predetermined to be the addr for draw rect func from earlier
JLR G

# return
RET
