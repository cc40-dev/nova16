#include "../emulator/emulator.hpp"
#include <SDL3/SDL.h>
#include <iostream>
#include <cassert>

int main() {
    Emu emu{};
    SDL_Init(SDL_INIT_VIDEO);
    emu.window.reset(SDL_CreateWindow("Test", 320, 192, SDL_WINDOW_HIDDEN));
    
    emu.tick_io();
    assert(emu.memory[0x0006] >= 0 && emu.memory[0x0006] <= 319);
    assert(emu.memory[0x0007] >= 0 && emu.memory[0x0007] <= 191);
    
    SDL_Quit();
    std::cout << "Mouse test passed!\n";
    return 0;
}
