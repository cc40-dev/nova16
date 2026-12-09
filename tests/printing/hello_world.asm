# hello_world_str prints "hello world" with the print_str HLE (0x482a).
# params: 1 = y, 2 = x, 3 = color, 4 = string pointer, 5 = string length
.skip 0x0800

JMP main

# novachar codes from docs/character_order, one word per character.
hello_world_str:
.number 18 # h
.number 15 # e
.number 22 # l
.number 22 # l
.number 25 # o
.number 46 # space
.number 33 # w
.number 25 # o
.number 28 # r
.number 22 # l
.number 14 # d

main:
# white text
CLR A
NOT A
ST 0x0403

# start at (x=10, y=10)
CLR A
ADDI 10
ST 0x0401 # y
ST 0x0402 # x

# param 4 = address of hello_world_str (0x0801)
CLR A
ADDI 8
SHL 8
ADDI 1
ST 0x0404

# param 5 = string length
CLR A
ADDI 11
ST 0x0405

JL call_print_str

done:
JMP done

call_print_str:
CLR A
ADDI 0x48
SHL 8
ADDI 0x2a # 0x482a = print_str
JLR A
RET
