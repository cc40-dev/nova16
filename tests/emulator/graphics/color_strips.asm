# Draws an 8-color striped pattern in each display bank, then spins forever.
# Row order: red, green, blue, white, yellow, cyan, magenta, gray.
.skip 0x0800

# --- bank 0 (rows 0-63) ---
CLR A
ST 0x001b
JL fill_screen

# --- bank 1 (rows 64-127) ---
CLR A
ADDI 1
ST 0x001b
JL fill_screen

# --- bank 2 (rows 128-191) ---
CLR A
ADDI 2
ST 0x001b
JL fill_screen

hang:
JMP hang

# Fills the selected display bank with 8 horizontal stripes of 8 rows each.
fill_screen:
CLR I
INC -1         # I = 0xFFFF (first pixel of the bank). NOT always writes A,
               # so NOT I would not work here.

# red (0xF800)
CLR A
ADDI 31
SHL 11
MV A D
JL fill_stripe

# green (0x07E0)
CLR A
ADDI 63
SHL 5
MV A D
JL fill_stripe

# blue (0x001F)
CLR A
ADDI 31
MV A D
JL fill_stripe

# white (0xFFFF)
CLR A
NOT A
MV A D
JL fill_stripe

# yellow (0xFFE0 = red | green)
CLR A
ADDI 63
SHL 5
MV A B         # B = green
CLR A
ADDI 31
SHL 11
OR A B
MV A D
JL fill_stripe

# cyan (0x07FF = green | blue)
CLR A
ADDI 63
SHL 5
MV A B         # B = green
CLR A
ADDI 31
OR A B
MV A D
JL fill_stripe

# magenta (0xF81F = red | blue)
CLR A
ADDI 31
MV A B         # B = blue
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
ADDI 1040      # 0x0410, so A = 0x8410
MV A D
JL fill_stripe

RET

# Fills the next 2560 pixels (8 rows) with the color in D.
fill_stripe:
CLR A
ADDI 5
SHL 9          # A = 2560
MV A B         # B = pixel counter
stripe_loop:
MV D A
STR A I
INC -1
MV B A
ADDI -1
MV A B
JANZ stripe_loop
RET
