#include "../emulator/emulator.hpp"
#include <iostream>
#include <cassert>

int main() {
    Emu emu{};
    assert(emu.memory[0x0009] == 0);
    emu.tick_io();
    assert(emu.memory[0x0009] == 1);
    emu.tick_io();
    assert(emu.memory[0x0009] == 2);
    std::cout << "Time test passed!\n";
    return 0;
}
