# Note: There WILL be a lot more commenting here. This is because I find
# assembly a lot more confusing to keep track of, and also because most people
# would as far as I'd know be confused by assembly to.

# A lot of the comments are a lot like pseudocode in a way.

################################################################################
bswitch:
# switch banks, use JL for this bank function but not others.
# params:
# 1 - bank_num
################################################################################

LD 0x0401
ST 0x001a # load param1 and store to bank switch
RET

################################################################################
bswitch_to:
# switch banks as well as jump somewhere, dont use JL to call this, use JMP
# params:
# 1 - bank_num
# 2 - destination
################################################################################

JL bswitch
LD 0x0402 # bank switch and then load and jump to address
JR A

################################################################################
bswitch_dyn:
# switch banks, reads an address stored in an address, and jumps there.
# dont use JL to call this, use JMP
# params:
# 1 - bank_num
# 2 - address
################################################################################

JL bswitch
LD 0x0402
LDR A A
# bank switch and then load the address and load from that one, then jump
JR A

################################################################################
disp_goto_xy:
# calculate display address for (x, y), also banking display while at it.
# assumes y is between 0 and 191, and x is between 0 and 319.
# params:
# 1 - y_position
# 2 - x_position
# results:
# display banked accordingly
# display address in A
################################################################################

# set display bank accordingly
LD 0x0401
SHR 6
ST 0x001b
# set B to 320
CLR A
ADDI 320
SWP A B
# get 320 * (y // 64)
LD 0x0401
MUL A B
SWP A C
# get (320 * (y // 64)) + x
LD 0x0402
ADD A C
# the not of (320 * (y // 64)) + x is the display address
NOT A
RET

################################################################################
fill_display:
# fills a display with a color
# param:
# 1 - color
################################################################################

CLR A
ST 0x001b
ADDI 3
SWP A F # counter of 3 in F
fdsp_outer_loop:
SWP F I
INC -1
JZ fdsp_end
SWP F I  # F is now 1 less

CLR A
ADDI 320
SHL 6
SWP A I
CLR A
NOT A
SWP A B
LD 0x0401
SWP I B
SWP A B
# update to keep track, A holds repetitions, I holds address, and B holds color
fdsp_inner_loop:
LDR B I
INC -1
ADDI -1
JANZ fdsp_inner_loop

LD 0x001b
ADDI 1
ST 0x001b
JMP fdsp_outer_loop

fdsp_end:
RET


################################################################################
render_pixel:
# renders a single pixel
# params:
# 1 - y_position
# 2 - x_position
# 3 - color
#
################################################################################

JL disp_goto_xy
SWP A B
LD 0x0403
STR A B
RET # return

################################################################################
render_hori_line:
# renders a 1 pixel thick horizontal line
# params:
# 1 - y_position
# 2 - x_position
# 3 - color
# 4 - length
################################################################################

# set I to length, B to color and A to address
JL disp_goto_xy
SWP A I
LD 0x0404
SWP B I
SWP A B
LD 0x0403
SWP A B

render_hori_line_loop:
# "i = length; i != 0; i--"
JZ render_hori_line_loop_end
INC -1

LDR B A # set pixel to color in B
ADDI -1 # move forward to next pixel

render_hori_line_loop_end:
RET

################################################################################
render_line:
# renders a 1 pixel thick line using bresenhams line algorithm
#
# goes to render_line_shallow or render_line_steep depending on if its steep or
# shallow, making the choice for you.
# params:
# 1 - y1_position
# 2 - x1_position
# 3 - color
# 4 - y2_position
# 5 - x2_position
################################################################################

# first determine whether or not to swap point 1 and 2, the first point should
# be the one with the smaller x value.
#
LD 0x0402
SWP A B
LD 0x0405
CMP B A # if (!(x2 > x1)) aka if (x2 <= x1)
JC render_line_swpoint_done # skip forward if the condition isnt true

LD 0x0401
MV A D # D = y1
LD 0x0402
MV A C # C = x1
LD 0x0404
MV A B # B = y2
LD 0x0405 # A = x2

ST 0x0402 # store x2 in place of x1
SWP A C
ST 0x0405 # store x1 in place of x2
SWP A D
ST 0x0404 # store y1 in place of y2
SWP A B
ST 0x0401 # store y2 in place of y1

render_line_swpoint_done:

# the next job is to get the y direction (x direction is now known forward)

LD 0x0401
SWP A B
LD 0x0404

SUB B A
SHR 15 # isolate the sign bit
SHL 1 # if negative 2, if positive 0
NOT A
ADDI 2 # 2s comp + 1, so 2 becomes -1 and 0 becomes 1

MV A G # move y direction to G

SHR 15 # get sign bit again
MV A F
LD 0x0401
SWP A B
LD 0x0404
SUB A B
SWP A F
JZ render_line_negatend
SWP A F
NOT A # twos comp if delta y is negative
ADDI 1
SWP A F
render_line_negatend:
# F now holds delta y absolute value

LD 0x0402
SWP A B
LD 0x0405
SUB A B # A = x2 - x1 or delta x

CMP A F # carry if delta x < delta y (if steep)
MV A B # dx in B, abs(dy) in F
LD 0x0401
MV A E # E = y pos
LD 0x0402
MV A D # D = x pos
LD 0x0403
MV A C # color in E
JL disp_goto_xy # both start needing the starting address, put in A

# To keep track:
# dx in B
# abs(dy) in F
# current ypos in E
# current xpos in D
# color in C
# address in A
# y direction in G

STR C A # set the first pixel

JC render_line_steep

# for both, scratchpad memory is required. 0x0421 for ADDR 0x0422 for addr.

render_line_shallow:

MV B I # index start at dx
ST 0x0421 # addr
CLR A
ST 0x0422 # err
LD 0x0421

render_line_shallow_loop: # ( i = dx; i != 0; i-- )
JZ render_line_shallow_loop_end
INC -1

# increment x pos by 1 and move addr forward by 1, every time.
SWP A E
ADDI 1
SWP A E
ADDI -1

ST 0x0421 # store in addr
LD 0x0422 # load from err

ADD A F # err += abs(dy)

CMP A B
ST 0x0422
JC renline_shal_conditional_end # skip if err < dx
renline_shal_conditional:
SUB A B # err -= dx
ST 0x0422
SWP A B # store B in 0x0423
ST 0x0423
SWP A C # same with C, to 0x024
ST 0x0424
SWP A E # get the ypos, increase it by 1, and make it param 1
ADD A G
ST 0x0401
SWP A E
SWP A D # make xpos param2
ST 0x0402
SWP A D
JL disp_goto_xy # A is new addr, B and C are garbage data
ST 0x0421 # store addr
LD 0x0423 # get old B and store it back to B
MV A B
LD 0x0424 # get old C and store it back to C
MV A C
renline_shal_conditional_end:
LD 0x0421 # load addr
STR C A # store color at addr

JMP render_line_shallow_loop
render_line_shallow_loop_end:
RET

render_line_steep:

MV F I # index start at abs(dy)

CLR A
ST 0x0422 # err

render_line_steep_loop: # ( i = abs(dy); i != 0; i-- )
JZ render_line_steep_loop_end
INC -1

SWP E A # change y by y direction
ADD A G
SWP E A

LD 0x0422 # load err
ADD A B # increment err by dx
CMP A F
JC renline_steep_conditional_end # skip conditional if err < abs(dy)
renline_steep_conditional:
SWP A D # increment xpos by 1
ADDI 1
SWP A D
renline_steep_conditional_end:

ST 0x0422 # store A, B, and C
SWP A B
ST 0x0423
SWP A C
ST 0x0424
JL disp_goto_xy # get addr

SWP A C # color the display and get back B and C
LD 0x424
SWP A C
STR C A
LD 0x0423
MV A B
JMP render_line_steep_loop
render_line_steep_loop_end:
RET

################################################################################
render_tri_hollow:
# renders a hollow triangle
# params:
# 1 - y1_position
# 2 - x1_position
# 3 - color
# 4 - y2_position
# 5 - x2_position
# 6 - y3_position
# 7 - x3_position
################################################################################

# render point 1 to point 2
JL render_line

# switch point 2 and point 3
LD 0x0404
MV A D
LD 0x0405
MV A C
LD 0x0406
MV A B
LD 0x0407
ST 0x0405
MV B A
ST 0x0404
MV D A
ST 0x0406
MV C A
ST 0x0407
# render point 1 to point 3
JL render_line

# move point 2 to point 1
LD 0x0406
MV A B
LD 0x0407
ST 0x0405
MV B A
ST 0x0404
# render point 2 to point 3
JL render_line

RET

################################################################################
render_rect_hollow:
# renders a hollow rectangle
# params:
# 1 - y_position
# 2 - x_position
# 3 - color
# 4 - y_size
# 5 - x_size
################################################################################

JL disp_goto_xy # go to starting position of rect

SWP I A
LD 0x0405 # set I to x size
SWP I A

SWP C A
LD 0x0403 # set C to color
SWP C A


rrec_hollow_loop1:
# same as "i = x_size; i != 0; i--":
INC -1
JZ rrec_hollow_loop1_end

  # set the pixel to color and then move forward in x by 1 pixel
  STR C A
  ADDI -1

JMP rrec_hollow_loop1
rrec_hollow_loop1_end:

LD 0x0404
SWP A I
INC -1 # I = y_size - 1
LD 0x0405
ADDI -1
SWP A G # G = x_size -1

rrec_hollow_loop2:
# "i = y_size - 1; i != 0; i--"
JZ rrec_hollow_loop2_end
INC -1

  # each time the next area to draw at would be 1 lower
  # this is same as y_position--
  LD 0x0401
  ADDI 1
  ST 0x0401

  # draw a pixel on the left side
  JL render_pixel

  # move to the right side
  LD 0x0402
  ADD A G
  ST 0x0402

  # draw a pixel on the right side
  JL render_pixel

  # move back to the left side
  LD 0x0402
  SUB A G
  ST 0x0402

JMP rrec_hollow_loop2
rrec_hollow_loop2_end:

JL disp_goto_xy # address of bottom of rect start

SWP I A
LD 0x0405 # set I to x size
SWP I A

SWP C A
LD 0x0403 # set C to color
SWP C A

# loop 3 is identical to loop 1
rrec_hollow_loop3:
INC -1
JZ rrec_hollow_loop3_end

  STR C A
  ADDI -1

JMP rrec_hollow_loop1
rrec_hollow_loop3_end:

RET

################################################################################
render_rect_full:
# renders a filled rectangle
# params:
# 1 - y_position
# 2 - x_position
# 3 - color
# 4 - y_size
# 5 - x_size
################################################################################

LD 0x0404
SWP A E # y iterations necessary held in E at start
LD 0x0405
SWP A F  # x iterations necessary held in I at start (because it'd be changed
         # the most)
LD 0x0403
# G holds y iterations done, I holds y iterations done (until they swap)

rrec_full_outer_loop:
CMP G E
JC 1 # skip returning if the necessary y iterations are unfinished
RET # RETURN IS HERE
# increment G
SWP G I
INC 1
SWP G I
# reset I
CLR I
CLR A
# call function disp_goto_xy for (0, y)
LD 0x0402 # x param set to 0
SWP G A
LD 0x0401 # y param set to y
SWP G A
# after calling the function, A will contain the address while B and C will
# become unpredictable.
JL disp_goto_xy
# put color in C
SWP A C
LD 0x0403
SWP A C

# display address in A, x iterations in I, and color in C.
# decrement A by 1 and increment I by 1 each time.
# draw each pixel.
rrec_full_inner_loop:
# first determine if the inner loops over
CMP I F
JC 1
JMP rrec_full_outer_loop
# A is decremented because that moves display address 1 pixel in x direction,
# while I is incremented because thats the counter for the loop.
ADDI -1
INC 1
STR C A
JMP rrec_full_inner_loop # reiterate
# return statement is placed earlier due to how this loop works. return
# is reached.

##############################################################################
print_char:
# prints a single character
# params:
# 1 - char
# 2 - pos X
# 3 - pos Y
# 4 - color
################################################################################


LD 0x0401
SHR 6
ST 0x001c # sets font bank accordingly
LD 0x0401
SHL 10
SHR 10
ADDI 0x0381
SWP A I # get address of bitmap for char in I
LDR E I # word 1 of bitmap in E
INC 1
LDR F I # word 2 in F
MV E A
SHR 14
SHL 15 # isolated  bit of if lower letter (such as p or y) bit
JANZ print_char_render
LD 0x0403
ADDI 2
ST 0x0403 # Y is now 2 more (or 2 pixels down) if lower letter
print_char_render:
LD 0x0402
SWP A B
ADDI 320
SWP A C
LD 0x0403
SHL 10
SHR 10
MUL A C
ADD A B
NOT A
SWP A I # I now holds the correct display address for first pixel
LD 0x0403
SHR 6
ST 0x001b # Display is now banked correctly
# now: A, B, C, D, are free to use while E, F are holding font bitmap
#  TODO: Actually finish this
#
# pseudocode:
# so from here, go through bits 0 to 13 of word 1 and 0 to 15 of word 2, as that is the 5x6 bitmap.
# go through a row of 5 by loading a pixel to the display in index while using another
# register to count that can be swapped between to count from 5 to 0.
# then, go a row down (by re- moving back, calculating new y pos, adjusting new display banks,
# and doing the same again.) repeat this for 6 rows in total, and there should now be a character
# on the screen.
RET

################################################################################
printstr:
