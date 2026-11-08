# ToBeNamed

ToBeNamed is a 16 bit fully custom 16 bit computer architecture with its own
assembly language.

For proper documentation on the architecture details, go to the docs directory
in the repo, primarily the "MANUAL".It contains details about the architecture.
This README.md is meant to be an overview of what this repo contains and
a front page for demos.

## This repo is WIP
  
Checklist to release:

- Custom ISA (complete)
- Assembler (complete, just realised I need to change this related to jumps and
  labels)
- Labels and raw data insertion features for assembler (complete)
- Immediate BIOS (complete..? no jump table for NonImm BIOS because NonImm BIOS
  is prereq)
- NonImm BIOS functions, will take a while
- Cartridge Creator (complete, not yet committed)
- Add instruction computation to emulator
- Add display, audio, and other I/O to emulator

## Operators, Registers, and Instructions

### Registers

| Reg  | Num | Description |
| -----|-----|-------------|
| A    | 000 | Accumulator |
| B    | 001 | General     |
| C    | 010 | General     |
| D    | 011 | General     |
| E    | 100 | General     |
| F    | 101 | General     |
| G    | 110 | General     |
| I    | 111 | Index       |

### Instruction formats

Each instruction takes in one of 4 formats:

- 5 bits opcode, 11 bits immediate/address (imm instruction)
- 5 bits opcode, last 3 bits 1 register (unop instruction)
- 5 bits opcode, 2nd last 3 bits register 1, last 3 bits register 2 (binop instruction)
- 5 bits opcode, the other 11 bits dont matter (oponly)

### Operators

| Operators | Opcode | Description                 | Format |
|-----------|--------|-----------------------------|--------|
| NOP       | 00000  | Do nothing                  | oponly |
| JMP       | 00001  | Jump, relative and signed   | imm    |
| JZ        | 00010  | JMP only if index is zero   | imm    |
| JC        | 00011  | JMP only if carry flag true | imm    |
| JL        | 00100  | Jump and link, non relative | imm    |
| RET       | 00101  | Return to link              | oponly |
| JLR       | 00110  | JL but uses address in reg  | unop   |
| JR        | 00111  | JLR but no link             | unop   |
| MV        | 01000  | copy data in reg1 to reg2   | binop  |
| SWP       | 01001  | swap reg1 and reg2 data     | binop  |
| CMP       | 01010  | if reg1 < reg2, carry       | binop  |
| ST        | 01011  | store A in immediate address| imm    |
| LD        | 01100  | load contents of addr to A  | imm    |
| STR       | 01101  | store reg1 to addr in reg2  | binop  |
| LDR       | 01110  | load addr in reg2 to reg1   | binop  |
| CLR       | 01111  | clear chosen register to 0  | unop   |
| INC       | 10000  | increment index by signed   | imm    |
| ADD       | 10010  | A = reg1 + reg2             | binop  |
| SUB       | 10011  | A = reg1 - reg2             | binop  |
| AND       | 10100  | A = reg1 AND reg2           | binop  |
| OR        | 10101  | A = reg1 OR reg2            | binop  |
| XOR       | 10110  | A = reg1 XOR reg2           | binop  |
| NOT       | 10111  | A = not reg1                | unop   |
| SHL       | 11000  | shift A left by imm, logical| imm    |
| SHR       | 11001  | SHL but right side          | imm    |
| MUL       | 11010  | A = reg1 * reg2             | binop  |
| ADDI      | 11011  | A += imm (signed)           | imm    |
| JANZ      | 11100  | JMP if A != 0               | imm    |
| JAZ       | 11101  | JMP if A == 0               | imm    |
| HLT       | 11110  | stop clock, stop everything | oponly |
