; test_wavetable.asm
; A4 triangle wave
; triangle wave shape as 0, 2, 4.. 14, 15, 13, 11, 9.. 1
; no noise, smoothness on.
.skip 0x0800

; wave word 0 @ 0x001e = 0x0246
CLR A
ADDI 0x02
SHL 8
ADDI 0x46
ST 0x001e

; wave word 1 @ 0x001f = 0x8ace
CLR A
ADDI 0x8a
SHL 8
ADDI 0xce
ST 0x001f

; wave word 2 @ 0x0020 = 0xfdb9
CLR A
ADDI 0xfd
SHL 8
ADDI 0xb9
ST 0x0020

; wave word 3 @ 0x0021 = 0x7531
CLR A
ADDI 0x75
SHL 8
ADDI 0x31
ST 0x0021

; control word @ 0x0022 = 0x8afd
CLR A
ADDI 0x8a
SHL 8
ADDI 0xfd
ST 0x0022

hang:
JMP hang
