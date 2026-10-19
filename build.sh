g++ -std=c++20 assembler/assembler.cpp -o assembler/assembler
g++ -std=c++20 emulator/emulator.cpp -o emulator/emulator
g++ -std=c++20 cartridge_creator/cartridge_creator.cpp -o cartridge_creator/cartridge_creator
python system/bios_gen.py
assembler/assembler system/noni_bios.novasm
