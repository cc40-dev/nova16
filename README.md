# Nova16

Nova16 is a fully custom 16 bit computer architecture with its own
assembly language, memory mappings, BIOS, and emulator.

Further documentation is in the docs directory (currently messy)

## Demos

https://github.com/user-attachments/assets/13e49769-b320-472f-a1f7-a19844dfc8f8

## How to install/build

### Prerequisites

- C++ compiler (either g++ or clang++)

- Python 3

- CMake 3.24 or newer

- SDL3 (fetched automatically by CMake)

### Linux/macOS

```sh
git clone https://github.com/cc40-dev/nova-16.git
cd nova-16
cmake -B build && cmake --build build -j
```

### Windows

No current support, planned for future

## Usage

### Emulation

The emulator runs .rom files, which for nova16 are several assembled .bin files
packaged together with the cartridge creator (accessible via CLI).

Run a .rom file using:

```sh
./build/nova16-cli emulate <input.rom> [-d]
```

### Creating programs

Programs are written in the nova16 assembly language, assembled, and then
packaged together using the cartridge creator.

```sh
# to use the assembler
./build/nova16-cli assemble <input.asm> [-o output.bin]

# to use the cartridge creator
./build/nova16-cli cartbuild <input_1.bin ... input_n.bin> [-o output.rom]
# (n is at most 65536, number doesn't need to be in file name)
```

## Planned

- Add audio
- Add downloadable release builds
- Add UI to make this more accessible
- Add Windows support
- Add better testing system
- Switch from yxz to xyz coordinate system

## Operators, Registers, and Instructions

### Registers

| Reg | Num | Description |
| --- | --- | ----------- |
| A   | 000 | Accumulator |
| B   | 001 | General     |
| C   | 010 | General     |
| D   | 011 | General     |
| E   | 100 | General     |
| F   | 101 | General     |
| G   | 110 | General     |
| I   | 111 | Index       |

### Instruction formats

Each instruction takes in one of 4 formats:

- 5 bits opcode, 11 bits immediate/address (imm instruction)
- 5 bits opcode, last 3 bits 1 register (unop instruction)
- 5 bits opcode, 2nd last 3 bits register 1, last 3 bits register 2 (binop instruction)
- 5 bits opcode, the other 11 bits dont matter (oponly)

### Operators

| Operators | Opcode | Description                  | Format |
| --------- | ------ | ---------------------------- | ------ |
| NOP       | 00000  | Do nothing                   | oponly |
| JMP       | 00001  | Jmp, relative and signed     | imm    |
| JZ        | 00010  | JMP only if index is zero    | imm    |
| JC        | 00011  | JMP only if carry flag true  | imm    |
| JL        | 00100  | Jump and link, relative      | imm    |
| RET       | 00101  | Return to link               | oponly |
| JLR       | 00110  | JL but uses address in reg   | unop   |
| JR        | 00111  | JLR but no link              | unop   |
| MV        | 01000  | copy data in reg1 to reg2    | binop  |
| SWP       | 01001  | swap reg1 and reg2 data      | binop  |
| CMP       | 01010  | if reg1 < reg2, carry        | binop  |
| ST        | 01011  | store A in immediate address | imm    |
| LD        | 01100  | load contents of addr to A   | imm    |
| STR       | 01101  | store reg1 to addr in reg2   | binop  |
| LDR       | 01110  | load addr in reg2 to reg1    | binop  |
| CLR       | 01111  | clear chosen register to 0   | unop   |
| INC       | 10000  | increment index by signed    | imm    |
| NOP       | 10001  | Do nothing (gap)             | oponly |
| ADD       | 10010  | A = reg1 + reg2              | binop  |
| SUB       | 10011  | A = reg1 - reg2              | binop  |
| AND       | 10100  | A = reg1 AND reg2            | binop  |
| OR        | 10101  | A = reg1 OR reg2             | binop  |
| XOR       | 10110  | A = reg1 XOR reg2            | binop  |
| NOT       | 10111  | A = not reg1                 | unop   |
| SHL       | 11000  | shift A left by imm, logical | imm    |
| SHR       | 11001  | SHL but right side           | imm    |
| MUL       | 11010  | A = reg1 * reg2              | binop  |
| ADDI      | 11011  | A += imm (signed)            | imm    |
| JANZ      | 11100  | JMP if A != 0                | imm    |
| JAZ       | 11101  | JMP if A == 0                | imm    |
| HLT       | 11110  | stop clock, stop everything  | oponly |
| NOP       | 11111  | Do nothing (gap)             | oponly |

## Memory Mappings

### Immediate Addressable (0x0000 - 0x07ff)

#### Input (all external factors, not just user input)

- 0x0000 - 0x0003 : Keyboard input bits (1 bit per key), in order of chars
  (char 1 starting at bit 1)

- 0x0004 - 0x0005 : Last char pressed and last key released (read char docs for
  format of this)

- 0x0006 - 0x0007 : Mouse X and Y position

- 0x0008 : Mouse clicks left, right, and middle as bits 0, 1, and 2

- 0x0009 : Time in 1/240th of second intervals

- 0x000a : Random number (used for randomness)

- 0x000b - 0x000f : Unused for future use

#### Bank Switching

- 0x001a : Cartridge bank switching

- 0x001b : Display bank switching

- 0x001c : Font bank switching

#### Output

- 0x001d : Sound effect trigger, read audio docs for more info

- 0x001e - 0x0031 : 4 wavetable audio channels, read audio docs for more info

- 0x0032 - 0x0069 : 4 FM synthesis channels, read audio docs for more info

- 0x0070 - 0x007f : Unused for future use

#### BIOS

- 0x0080 - 0x017f : 256 * reciprocal of 1 to 256

- 0x0180 - 0x027f : 256 * sqrt of 0 through 255

- 0x0280 - 0x02da : 256 * sine of 0 to 90 deg

- 0x02db - 0x0308 : 256 * tangent of o to 45 deg

- 0x0309 - 0x0380 : jump table to non imm bios functions

#### Other

- 0x0381 - 0x0400 : Font for characters 0 to 63 (2 words per char)

- 0x0401 - 0x0410 : Parameters

- 0x0411 - 0x0420 : Return values

- 0x0421 - 0x0440 : Scratchpad, can be modified at any time by firmware functions
  so this is very unpredictable

- 0x0441 - 0x07ff : Free to use memory, use this to store variables

### Non Immediate Addressable (0x0800 - 0xffff)

- 0x0800 - 0x47ff : Cartridge, can be banked

- 0x4800 - 0x67ff : Firmware, holds funcs

- 0x6800 - 0xa000 : Non immediate free to use memory

- 0xb000 - 0xffff : Display, can be banked
