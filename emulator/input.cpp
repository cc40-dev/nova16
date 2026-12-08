#include "emulator.hpp"
#include <SDL3/SDL.h>
#include <algorithm>

static uint16_t get_key_index_and_shift(SDL_Scancode scancode, bool& out_shift) {
  // exclude shift from key index.
  // bits 0-5: key index (1 to 46)
  // bit 6: shift state (handled externally or returned)
  switch (scancode) {
    case SDL_SCANCODE_1: return 1;
    case SDL_SCANCODE_2: return 2;
    case SDL_SCANCODE_3: return 3;
    case SDL_SCANCODE_4: return 4;
    case SDL_SCANCODE_5: return 5;
    case SDL_SCANCODE_6: return 6;
    case SDL_SCANCODE_7: return 7;
    case SDL_SCANCODE_8: return 8;
    case SDL_SCANCODE_9: return 9;
    case SDL_SCANCODE_0: return 10;
    case SDL_SCANCODE_MINUS: return 37;
    case SDL_SCANCODE_EQUALS: return 38;
    case SDL_SCANCODE_BACKSLASH: return 39;
    case SDL_SCANCODE_SEMICOLON: return 40;
    case SDL_SCANCODE_APOSTROPHE: return 41;
    case SDL_SCANCODE_COMMA: return 42;
    case SDL_SCANCODE_PERIOD: return 43;
    case SDL_SCANCODE_SLASH: return 44;
    case SDL_SCANCODE_RETURN: return 45;
    case SDL_SCANCODE_SPACE: return 46;
    default:
      if (scancode >= SDL_SCANCODE_A && scancode <= SDL_SCANCODE_Z) {
        return 11 + (scancode - SDL_SCANCODE_A);
      }
      return 0;
  }
}

void Emu::tick_io() {
  SDL_Event event;
  const bool* keystate = SDL_GetKeyboardState(nullptr);
  bool shift_pressed = keystate[SDL_SCANCODE_LSHIFT] || keystate[SDL_SCANCODE_RSHIFT];

  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_EVENT_QUIT) {
      clock = false;
    } else if (event.type == SDL_EVENT_KEY_DOWN) {
      // ignore shift itself as a typed key
      if (event.key.scancode != SDL_SCANCODE_LSHIFT && event.key.scancode != SDL_SCANCODE_RSHIFT) {
        uint16_t key_idx = get_key_index_and_shift(event.key.scancode, shift_pressed);
        if (key_idx != 0) {
          // bits 0-5: key index
          // bit 6: shift flag
          // bit 15: 0 if currently pressed
          uint16_t val = (key_idx & 0x3F);
          if (shift_pressed) {
            val |= (1 << 6);
          }
          memory[0x0004] = val & 0x7FFF; // bit 15 = 0
        }
      }
    } else if (event.type == SDL_EVENT_KEY_UP) {
      if (event.key.scancode != SDL_SCANCODE_LSHIFT && event.key.scancode != SDL_SCANCODE_RSHIFT) {
        uint16_t key_idx = get_key_index_and_shift(event.key.scancode, shift_pressed);
        if (key_idx != 0) {
          uint16_t val = (key_idx & 0x3F);
          if (shift_pressed) {
            val |= (1 << 6);
          }
          memory[0x0005] = val;
          memory[0x0004] |= 0x8000; // bit 15 = 1 (no current press)
        }
      }
    }
  }

  // update 0x0000 - 0x0003 with continuous keyboard state (1 bit per key in character order)
  memory[0x0000] = 0;
  memory[0x0001] = 0;
  memory[0x0002] = 0;
  memory[0x0003] = 0;

  auto set_key_bit = [&](int bit_index, SDL_Scancode sc) {
    if (keystate[sc]) {
      int word_idx = bit_index / 16;
      int bit_offset = bit_index % 16;
      if (word_idx >= 0 && word_idx <= 3) {
        memory[0x0000 + word_idx] |= (1 << bit_offset);
      }
    }
  };

  int bit = 0;
  // 1-9, 0
  set_key_bit(bit++, SDL_SCANCODE_1);
  set_key_bit(bit++, SDL_SCANCODE_2);
  set_key_bit(bit++, SDL_SCANCODE_3);
  set_key_bit(bit++, SDL_SCANCODE_4);
  set_key_bit(bit++, SDL_SCANCODE_5);
  set_key_bit(bit++, SDL_SCANCODE_6);
  set_key_bit(bit++, SDL_SCANCODE_7);
  set_key_bit(bit++, SDL_SCANCODE_8);
  set_key_bit(bit++, SDL_SCANCODE_9);
  set_key_bit(bit++, SDL_SCANCODE_0);

  // a-z
  for (int s = SDL_SCANCODE_A; s <= SDL_SCANCODE_Z; ++s) {
    set_key_bit(bit++, static_cast<SDL_Scancode>(s));
  }

  // symbols
  set_key_bit(bit++, SDL_SCANCODE_MINUS);
  set_key_bit(bit++, SDL_SCANCODE_EQUALS);
  set_key_bit(bit++, SDL_SCANCODE_BACKSLASH);
  set_key_bit(bit++, SDL_SCANCODE_SEMICOLON);
  set_key_bit(bit++, SDL_SCANCODE_APOSTROPHE);
  set_key_bit(bit++, SDL_SCANCODE_COMMA);
  set_key_bit(bit++, SDL_SCANCODE_PERIOD);
  set_key_bit(bit++, SDL_SCANCODE_SLASH);

  // newline and space
  set_key_bit(bit++, SDL_SCANCODE_RETURN);
  set_key_bit(bit++, SDL_SCANCODE_SPACE);

  // shift bit
  if (shift_pressed) {
    int word_idx = bit / 16;
    int bit_offset = bit % 16;
    memory[0x0000 + word_idx] |= (1 << bit_offset);
  }

  // update mouse position (0x0006, 0x0007) and clicks (0x0008)
  float mx = 0.0f, my = 0.0f;
  uint32_t buttons = SDL_GetMouseState(&mx, &my);

  // window coords -> logical 320x192 coords, which accounts for scaling and
  // letterbox bars added by the renderer's logical presentation
  float logical_x = 0.0f, logical_y = 0.0f;
  if (!renderer ||
      !SDL_RenderCoordinatesFromWindow(
        renderer.get(), mx, my, &logical_x, &logical_y)) {
    // fall back to a plain stretch if there is no renderer (tests) or the
    // conversion fails
    int win_w = 320, win_h = 192;
    if (window) {
      SDL_GetWindowSize(window.get(), &win_w, &win_h);
    }
    logical_x =
      (mx / std::max(1.0f, static_cast<float>(win_w))) * 320.0f;
    logical_y =
      (my / std::max(1.0f, static_cast<float>(win_h))) * 192.0f;
  }

  uint16_t mapped_x = static_cast<uint16_t>(std::clamp(logical_x, 0.0f, 319.0f));
  uint16_t mapped_y = static_cast<uint16_t>(std::clamp(logical_y, 0.0f, 191.0f));

  memory[0x0006] = mapped_x;
  memory[0x0007] = mapped_y;

  uint16_t mouse_clicks = 0;
  if (buttons & SDL_BUTTON_LMASK) mouse_clicks |= (1 << 0);
  if (buttons & SDL_BUTTON_RMASK) mouse_clicks |= (1 << 1);
  if (buttons & SDL_BUTTON_MMASK) mouse_clicks |= (1 << 2);
  memory[0x0008] = mouse_clicks;

  // update time in 1/240th of second intervals (0x0009)
  memory[0x0009]++;
}
