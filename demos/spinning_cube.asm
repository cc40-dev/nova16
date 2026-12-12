.skip 0x0800
# spinning wireframe cube
# variables:
# 0x0501 - 0x0503 : yxz point1
# 0x0504 - 0x0506 : yxz point2
# 0x0507 - 0x0509 : yxz point3
# 0x050a - 0x050c : yxz point4
# 0x050d - 0x050f : yxz point5
# 0x0510 - 0x0512 : yxz point6
# 0x0513 - 0x0515 : yxz point7
# 0x0516 - 0x0518 : yxz point8
# 0x0519 : last saved time + 4, used for frame pacing
# 0x0520 : rotation yaw
# 0x0521: address for point3d to point2d
# 0x0522: address for point3d rotation
# 0x0523 - 0x0524 : current edge's two point indices
# 0x0530 - 0x053f : projected yx for each of the 8 points (2 words each)
# consts (via imm):
# 1408 : z distance offset
# 256 : how far each vertex is in each direction from the center of cube
# 20 : how many degrees the cube is pitched down
# note: all these points are stored cube center relative, but the final render
# has to add 2 to z

# points 1 to 8:
# y x z (directions)
# + + +
# + + -
# + - +
# + - -
# - + +
# - + -
# - - +
# - - -
# edges only exist between 2 points with only 1 differing axis
# edges with z differing:
#   {1,2}, {3,4}, {5,6}, {7,8}
# edges with x differing:
#   {1,3}, {2,4}, {5,7}, {6,8}
# edges with y differing:
#   {1,5}, {2,6}, {3,7}, {4,8}

# setting 0x0521, 0x0522
CLR A
ADDI 0x48
SHL 8
ADDI 0x36
ST 0x0521
ADDI 3
ST 0x0522

main_loop:
# save the current time
LD 0x0009
ADDI 4
ST 0x0519

# rotate and clamp rotation
LD 0x0520
ADDI 1
JL clamp_rotation_yaw # this modifies A, not memory
ST 0x0520
JL calculate_points
JL draw_edges
JL wait_frame
JMP main_loop

clamp_rotation_yaw:
# rotation can only reach up to 360, so ask if its >= 360
SWP A B
ADDI 360
SWP A B

# skip subtraction if A < 360
CMP A B
JC clamp_end
ADDI -360
clamp_end:
RET

calculate_points:

# set all the coordinates to what they should be pre rotation and then rotate
# them accordingly

# start of storing points
CLR A
ADDI 256
ST 0x0501
ST 0x0502
ST 0x0503
ST 0x0504
ST 0x0505
ST 0x0508
ST 0x0509
ST 0x050b
ST 0x050d
ST 0x050f
ST 0x0510
ST 0x0515
ADDI -512
ST 0x0506
ST 0x0507
ST 0x050a
ST 0x050c
ST 0x050e
ST 0x0511
ST 0x0512
ST 0x0513
ST 0x0514
ST 0x0516
ST 0x0517
ST 0x0518
# end of point initial

# rotate all 8 points by 20 deg down in pitch and current rotation degrees yaw
CLR A
ADDI 8
MV A F # F = points left to rotate

# create pointer to point address
# ADDI is signed so it takes 2 ADDI and a bitshift rather than just 1
CLR A
ADDI 5
SHL 8
ADDI 1
MV A I # I = 0x0501, current point's y coordinate address

rotate_points_loop:
# load y, x, z into the firmware params
LDR A I
ST 0x0401
INC 1
LDR A I
ST 0x0402
INC 1
LDR A I
ST 0x0403
# I now points at z. pitch first, with yaw and roll zeroed.
CLR A
ST 0x0404
ADDI 20
ST 0x0405
CLR A
ST 0x0406
LD 0x0522
JLR A

# feed the pitched point into the yaw rotation
LD 0x0411
ST 0x0401
LD 0x0412
ST 0x0402
LD 0x0413
ST 0x0403
LD 0x0520
ST 0x0404
CLR A
ST 0x0405
ST 0x0406
LD 0x0522
JLR A

# write the fully rotated point back. I still points at z.
LD 0x0413
STR A I
INC -1
LD 0x0412
STR A I
INC -1
LD 0x0411
STR A I
# move I from this point's y to the next point's y
INC 3

# loop until all 8 points are rotated
MV F A
ADDI -1
MV A F

# end of rotating points
JANZ rotate_points_loop
RET

draw_edges:
# clear the display to black so the previous frame does not leave trails
CLR A
ST 0x0401
CLR A
ADDI 0x48
SHL 8
ADDI 0x0c
JLR A

# project every point, then draw the 12 edges between the projected points
CLR A
ADDI 8
MV A F # F = points left to project
# ADDI is signed 11-bit, so build the addresses with shifts
CLR A
ADDI 5
SHL 8
ADDI 1
MV A I # I = 0x0501, current point's y coordinate address
CLR A
ADDI 5
SHL 8
ADDI 0x30
MV A G # G = 0x0530, current point's projected y address
# point 1 lives at 0x0530, so draw_edge uses 0x052e + 2*index
ADDI -2
MV A C

project_points_loop:
LDR A I
ST 0x0401
INC 1
LDR A I
ST 0x0402
INC 1
# move the cube forward by 1408, needs 2 seperate ADDI
LDR A I
ADDI 1000
ADDI 408
ST 0x0403
LD 0x0521
JLR A

# save the projected y and x, advance G by 2 words
LD 0x0411
STR A G
MV G A
ADDI 1
MV A G
LD 0x0412
STR A G
MV G A
ADDI 1
MV A G

# move to the next point (I is on z, next y is I + 1)
INC 1
MV F A
ADDI -1
MV A F
JANZ project_points_loop

# white lines, NOT 0x0000 is 0xFFFF
CLR A
NOT A
ST 0x0403

# {1,2}, {3,4}, {5,6}, {7,8}
CLR A
ADDI 1
ST 0x0523
ADDI 1
ST 0x0524
JL draw_edge
CLR A
ADDI 3
ST 0x0523
ADDI 1
ST 0x0524
JL draw_edge
CLR A
ADDI 5
ST 0x0523
ADDI 1
ST 0x0524
JL draw_edge
CLR A
ADDI 7
ST 0x0523
ADDI 1
ST 0x0524
JL draw_edge

# {1,3}, {2,4}, {5,7}, {6,8}
CLR A
ADDI 1
ST 0x0523
ADDI 2
ST 0x0524
JL draw_edge
CLR A
ADDI 2
ST 0x0523
ADDI 2
ST 0x0524
JL draw_edge
CLR A
ADDI 5
ST 0x0523
ADDI 2
ST 0x0524
JL draw_edge
CLR A
ADDI 6
ST 0x0523
ADDI 2
ST 0x0524
JL draw_edge

# {1,5}, {2,6}, {3,7}, {4,8}
CLR A
ADDI 1
ST 0x0523
ADDI 4
ST 0x0524
JL draw_edge
CLR A
ADDI 2
ST 0x0523
ADDI 4
ST 0x0524
JL draw_edge
CLR A
ADDI 3
ST 0x0523
ADDI 4
ST 0x0524
JL draw_edge
CLR A
ADDI 4
ST 0x0523
ADDI 4
ST 0x0524
JL draw_edge

RET

draw_edge:
# draw the edge between projected points p (0x0523) and q (0x0524)
# C is 0x052e, so address = C + 2*index points at 0x0530 for point 1
LD 0x0523
SHL 1
MV A B
MV C A
ADD A B
MV A I
LDR A I
ST 0x0401
INC 1
LDR A I
ST 0x0402

LD 0x0524
SHL 1
MV A B
MV C A
ADD A B
MV A I
LDR A I
ST 0x0404
INC 1
LDR A I
ST 0x0405

# call render_line (0x4818)
CLR A
ADDI 0x48
SHL 8
ADDI 0x18
JLR A
RET

wait_frame:
# 0x0519 already holds the current time + 4 (one display frame)
LD 0x0519
SWP A B # B = target time
LD 0x0009
CMP A B # carry if current time < target time
JC wait_frame
RET
