g++ -std=c++20 assembler/assembler.cpp -o assembler/assembler
g++ -std=c++20 emulator/emulator.cpp -o emulator/emulator
python emulator/bios_gen.py
