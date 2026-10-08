NOVA 16
================================================================================

  _
>(.)__  <- This is Duckinson. He will be a friendly point of reference at times.
 (___/     if I say "Go meet Duckinson ahead" this is the duck I mean.

They are sort of like a bookmark in a sense.

--------------------------------------------------------------------------------


It is basically assumed that the number being focused on is register A, the accumulator,
along with its sidekick register B. things like ADD A B will add A and B, then output to A.
This reduces the number of instructions needed and also reduces the number of operands needed.
It also simplifies things (not making things easier, just simple).

Note that there is more registers than just A and B, they are just the main focus.

Registers
Note that the "Num" is not written in assembly but it is the actual
number that corresponds to it.

Name Num  Description
A    0x00 Accumulator, the main register in focus
B    0x01 Secondary register,

Operators
--------------------------------------------------------------------------------

Opcode Name Description

00000  NOP   do nothing

00001  J    jump to address
00010  JZ   jump if zero
00011  JC   jump if carry
00100  JL   jump and link
00101  RET  return to link

00110  MVO  copies A to reg
00111  MVI  copies reg to A
01000  SWP  swaps reg and A

01001  STR  store A to address
01010  LD   set A to address
01000  ADD  set output to input 1 + input 2
01001  SUB  set output to input 1 - input 2
01010  MUL  set output to input 1 * input 2
01011  DIV  set output to input 1 / input 2
01100  ADDI set output to input 1 + immediate input 2
01101  SUBI set output to input 1 - immediate input 2
