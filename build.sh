g++ -std=c++20 assembler/assembler.cpp -o assembler/assembler
g++ -std=c++20 emulator/emulator.cpp -o emulator/emulator
python system/bios_gen.py
assembler/assembler system/noni_bios.novasm
