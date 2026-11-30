#include "../emulator/emulator.hpp"
#include <SDL3/SDL.h>
#include <iostream>
#include <chrono>
#include <thread>
#include <vector>
#include <string>
#include <bitset>

static std::string to_binary_16(uint16_t val) {
    return std::bitset<16>(val).to_string();
}

int main() {
    Emu emu{};
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL Init failed: " << SDL_GetError() << "\n";
        return 1;
    }

    emu.window.reset(SDL_CreateWindow("Nova16 Realtime Input Monitor", 640, 480, SDL_WINDOW_RESIZABLE));
    emu.renderer.reset(SDL_CreateRenderer(emu.window.get(), nullptr));

    std::cout << "=== Nova16 Realtime Input Monitor ===\n";
    std::cout << "A window has opened. Press keys, move mouse, and view binary register values in console!\n";

    std::vector<std::string> key_labels = {
        "1","2","3","4","5","6","7","8","9","0",
        "a","b","c","d","e","f","g","h","i","j","k","l","m",
        "n","o","p","q","r","s","t","u","v","w","x","y","z",
        "-","=","\\",";","'",",",".","/","Ret","Spc","Shf"
    };

    while (emu.clock) {
        auto start = std::chrono::steady_clock::now();
        
        emu.tick_io();

        // Console update showing binary values for 0x0004 and 0x0005
        static int print_counter = 0;
        if (++print_counter >= 24) {
            print_counter = 0;
            uint16_t k_pressed = emu.memory[0x0004];
            uint16_t k_released = emu.memory[0x0005];

            std::cout << "\r[Time: " << emu.memory[0x0009] 
                      << "] [X:" << emu.memory[0x0006] 
                      << ", Y:" << emu.memory[0x0007] 
                      << ", Clicks:" << emu.memory[0x0008] 
                      << "] | [0x0004 (Pressed): " << to_binary_16(k_pressed) 
                      << "] [0x0005 (Released): " << to_binary_16(k_released) << "]   " << std::flush;
        }

        // Render background
        SDL_SetRenderDrawColor(emu.renderer.get(), 20, 20, 30, 255);
        SDL_RenderClear(emu.renderer.get());

        // Render keyboard grid
        int cols = 10;
        int box_w = 48;
        int box_h = 40;
        int start_x = 40;
        int start_y = 40;

        for (size_t i = 0; i < key_labels.size(); ++i) {
            int r = i / cols;
            int c = i % cols;
            int x = start_x + c * (box_w + 6);
            int y = start_y + r * (box_h + 6);

            int word_idx = i / 16;
            int bit_offset = i % 16;
            bool pressed = (emu.memory[0x0000 + word_idx] & (1 << bit_offset)) != 0;

            if (pressed) {
                SDL_SetRenderDrawColor(emu.renderer.get(), 40, 200, 80, 255); // Green
            } else {
                SDL_SetRenderDrawColor(emu.renderer.get(), 200, 50, 50, 255); // Red
            }

            SDL_FRect rect{static_cast<float>(x), static_cast<float>(y), static_cast<float>(box_w), static_cast<float>(box_h)};
            SDL_RenderFillRect(emu.renderer.get(), &rect);

            SDL_SetRenderDrawColor(emu.renderer.get(), 255, 255, 255, 255);
            SDL_RenderRect(emu.renderer.get(), &rect);
        }

        SDL_RenderPresent(emu.renderer.get());

        auto duration = std::chrono::duration<double, std::milli>(1000.0 / 240.0);
        auto elapsed = std::chrono::steady_clock::now() - start;
        if (elapsed < duration) {
            std::this_thread::sleep_for(duration - elapsed);
        }
    }

    SDL_Quit();
    std::cout << "\nTest exited cleanly.\n";
    return 0;
}
