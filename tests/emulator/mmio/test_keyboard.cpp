#include "../emulator/emulator.hpp"
#include <SDL3/SDL.h>
#include <iostream>
#include <cassert>

int main() {
    Emu emu{};
    SDL_Init(SDL_INIT_VIDEO);
    emu.window.reset(SDL_CreateWindow("Test", 320, 192, SDL_WINDOW_HIDDEN));

    emu.tick_io();
    assert(emu.memory[0x0000] == 0);
    assert(emu.memory[0x0001] == 0);
    assert(emu.memory[0x0002] == 0);
    assert(emu.memory[0x0003] == 0);

    SDL_Quit();
    std::cout << "Keyboard test passed!\n";
    return 0;
}
