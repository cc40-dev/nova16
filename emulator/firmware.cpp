#include "emulator.hpp"
#include <cstdint>
#include <cstdlib>

inline uint16_t param(Emu& emu, uint16_t n) {
  return emu.memory[MemPositions::Params + n];
}

inline void set_return(Emu& emu, uint16_t n, uint16_t value) {
  emu.memory[MemPositions::Returns + n] = value;
}

// firmware.cpp is the only large file that does lots of different completely
// unrelated things in ./emulator/, so it needs sections.
// not big enough for multiple files.

// =============================================================================
// sections:
// bswitches
// graphics
// strings/printing
// 3d
// math
// memory
// =============================================================================

// =============================================================================
// bswitches
// =============================================================================

void Firmware::bswitch(Emu& emu) { emu.cart_bswitch(param(emu, 1)); }

void Firmware::bswitch_to(Emu& emu) {
  emu.cart_bswitch(emu.memory[param(emu, 1)]);
  emu.jump(param(emu, 2));
}

void Firmware::bswitch_dyn(Emu& emu) {
  emu.cart_bswitch(emu.memory[param(emu, 1)]);
  emu.jump(emu.memory[param(emu, 2)]);
}

// =============================================================================
// graphics
// =============================================================================

// start of helper functions for graphics, look for comment "end" below
inline void disp_setpixel(Emu& emu, uint16_t x, uint16_t y, uint32_t color) {
  emu.disp_buffer[y * 320 + x] = color;
}

inline uint16_t disp_gotopixel(uint16_t x, uint16_t y) { return y * 320 + x; }

void Firmware::disp_goto_xy(Emu& emu) {
  // seperate logic it works differently
  emu.registers[Reg::A] = ~((param(emu, 1) % 64) * 320 + param(emu, 2));
  emu.memory[MemPositions::DispBswitch] = param(emu, 1) / 64;
}

uint32_t Emu::rgb565_to_u32(uint16_t color) {
  // extract rgb
  uint32_t red = (color >> 11) & 0b11111;
  uint32_t green = (color >> 5) & 0b111111;
  uint32_t blue = color & 0b11111;

  // convert to 8 bit channels
  red = (red << 3) | (red >> 2);
  green = (green << 2) | (green >> 4);
  blue = (blue << 3) | (blue >> 2);

  // RGBA, make A opaque (0xFF)
  return (red << 24) | (green << 16) | (blue << 8) | 0xFF;
}
// end

void Firmware::fill_disp(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(param(emu, 1));
  // compiler optimizes this
  for (uint32_t& pixel : emu.disp_buffer) {
    pixel = color;
  }
}

void Firmware::render_pixel(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(param(emu, 3));
  disp_setpixel(emu, param(emu, 1), param(emu, 2), color);
}

void Firmware::render_hori_line(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(param(emu, 3));
  // we dont want the emulator to crash if the program being emulated itself has
  // a bug, thus just clamp it
  uint16_t start = disp_gotopixel(param(emu, 1), param(emu, 2));
  uint16_t end = std::min(
    start + param(emu, 4),
    emu.memory[MemPositions::DispBswitch] * (64 * 320) - 1);
  for (uint16_t i = start; i < end; ++i) {
    emu.disp_buffer[i] = color;
  }
}

void Firmware::render_hori_given_addr(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(param(emu, 2));
  uint16_t start = std::min(
    ~param(emu, 1) + (emu.memory[MemPositions::DispBswitch] * (64 * 320)),
    DISP_SIZE);
  uint16_t end = std::min(
    start + param(emu, 4),
    emu.memory[MemPositions::DispBswitch] * (64 * 320) - 1);
  for (uint16_t i = start; i < end; ++i) {
    emu.disp_buffer[i] = color;
  }
}

void Firmware::render_line(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(param(emu, 3));

  int x = param(emu, 2);
  int y = param(emu, 1);
  const int end_x = param(emu, 5);
  const int end_y = param(emu, 4);

  // bresenham needs the distance and stepping direction for each axis
  const int dx = std::abs(end_x - x);
  const int dy = -std::abs(end_y - y);
  const int sx = x < end_x ? 1 : -1;
  const int sy = y < end_y ? 1 : -1;
  int err = dx + dy;

  while (true) {
    disp_setpixel(emu, x, y, color);

    if (x == end_x && y == end_y) {
      break;
    }

    const int err2 = 2 * err;
    if (err2 >= dy) {
      err += dy;
      x += sx;
    }
    if (err2 <= dx) {
      err += dx;
      y += sy;
    }
  }
}
