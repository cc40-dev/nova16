#include "emulator.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdlib>

inline uint16_t get_param(Emu& emu, uint16_t n) {
  return emu.memory[MemPositions::Params + n];
}

inline void set_param(Emu& emu, uint16_t n, uint16_t value) {
  emu.memory[MemPositions::Params + n] = value;
}

inline uint16_t get_return(Emu& emu, uint16_t n) {
  return emu.memory[MemPositions::Returns + n];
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

// you may notice a lot of these firmware hle implementations just fail silently
// instead of error handling for invalid params, this is because those errors
// are errors that would be from the program the emulator runs, rather than
// anyone using the functions outside.

// =============================================================================
// bswitches
// =============================================================================

void Firmware::bswitch(Emu& emu) { emu.cart_bswitch(get_param(emu, 1)); }

void Firmware::bswitch_to(Emu& emu) {
  emu.cart_bswitch(emu.memory[get_param(emu, 1)]);
  emu.jump(get_param(emu, 2));
}

void Firmware::bswitch_dyn(Emu& emu) {
  emu.cart_bswitch(emu.memory[get_param(emu, 1)]);
  emu.jump(emu.memory[get_param(emu, 2)]);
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
  // seperate logic from disp_gotopixel it works differently
  emu.registers[Reg::A] = ~((get_param(emu, 1) % 64) * 320 + get_param(emu, 2));
  emu.memory[MemPositions::DispBswitch] = get_param(emu, 1) / 64;
}

uint32_t Emu::rgb565_to_u32(uint16_t color) {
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
// end of helper funcs subsection for graphics

void Firmware::fill_disp(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(get_param(emu, 1));
  // compiler optimizes this
  for (uint32_t& pixel : emu.disp_buffer) {
    pixel = color;
  }
}

void Firmware::render_pixel(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(get_param(emu, 3));
  disp_setpixel(emu, get_param(emu, 1), get_param(emu, 2), color);
}

void Firmware::render_hori_line(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(get_param(emu, 3));
  // we dont want the emulator to crash if the program being emulated itself has
  // a bug, thus just clamp it
  uint16_t start = disp_gotopixel(get_param(emu, 1), get_param(emu, 2));
  uint16_t end = std::min(
    start + get_param(emu, 4),
    emu.memory[MemPositions::DispBswitch] * (64 * 320) - 1);
  for (uint16_t i = start; i < end; ++i) {
    emu.disp_buffer[i] = color;
  }
}

void Firmware::render_hori_given_addr(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(get_param(emu, 2));
  uint16_t start = std::min(
    ~get_param(emu, 1) + (emu.memory[MemPositions::DispBswitch] * (64 * 320)),
    DISP_SIZE);
  uint16_t end = std::min(
    start + get_param(emu, 4),
    emu.memory[MemPositions::DispBswitch] * (64 * 320) - 1);
  for (uint16_t i = start; i < end; ++i) {
    emu.disp_buffer[i] = color;
  }
}

void Firmware::render_line(Emu& emu) {
  // renders a line using bresenhams line algorithm

  uint32_t color = Emu::rgb565_to_u32(get_param(emu, 3));

  int x = get_param(emu, 2);
  int y = get_param(emu, 1);
  const int end_x = get_param(emu, 5);
  const int end_y = get_param(emu, 4);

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

void Firmware::render_tri(Emu& emu) {
  uint16_t mode = get_param(emu, 8);
  bool dithered;
  switch (mode) {
  case 0: {
    // hollow

    // first render the tri
    render_line(emu); // point 1 to 2
    // hold x2 and y2 here
    uint16_t x2 = get_param(emu, 5);
    uint16_t y2 = get_param(emu, 4);
    // move x3 and y3 where x2 and y2 were
    set_param(emu, 5, get_param(emu, 7));
    set_param(emu, 4, get_param(emu, 6));
    render_line(emu); // point 1 to 3
    uint16_t x1 = get_param(emu, 2);
    uint16_t y1 = get_param(emu, 1);
    // move x2 and y2 to x1 and y1
    set_param(emu, 2, x2);
    set_param(emu, 1, y2);
    render_line(emu); // point 2 to 3

    // then restore the params
    // first point 3
    set_param(emu, 7, get_param(emu, 5));
    set_param(emu, 6, get_param(emu, 4));
    // point 1 and point 2
    set_param(emu, 2, x1);
    set_param(emu, 1, y1);
    set_param(emu, 5, x2);
    set_param(emu, 4, y2);
    return;
  }
  case 1:
    // full
    dithered = false;
    break;
  case 2:
    // dither
    dithered = true;
    break;
  default:
    // return if invalid mode
    return;
  }
  // dither is either true or false now,
  // draw with scanlines: the middle vertex splits the tri into a top half and
  // a bottom half, and each scanline is filled between the long edge and the
  // edge of whichever half we are currently in.

  const uint32_t color = Emu::rgb565_to_u32(get_param(emu, 3));

  struct Point {
    int x;
    int y;
  };
  Point p1{get_param(emu, 2), get_param(emu, 1)};
  Point p2{get_param(emu, 5), get_param(emu, 4)};
  Point p3{get_param(emu, 7), get_param(emu, 6)};

  // sort the vertices by y so p1 is the top and p3 is the bottom
  if (p1.y > p2.y)
    std::swap(p1, p2);
  if (p2.y > p3.y)
    std::swap(p2, p3);
  if (p1.y > p2.y)
    std::swap(p1, p2);

  // early exit if the triangle would exit the screen
  if (p1.y < 0 || p3.y > 191) {
    return;
  }
  if (std::min({p1.x, p2.x, p3.x}) < 0 || std::max({p1.x, p2.x, p3.x}) > 319) {
    return;
  }

  // this just finds out where x would be on a mathematical function defining
  // line point a to b, at a y value
  auto edge_x = [](int ax, int ay, int bx, int by, int y) {
    const int dy = by - ay;
    if (dy == 0)
      return ax;
    return ax + (bx - ax) * (y - ay) / dy;
  };

  for (int y = p1.y; y <= p2.y; ++y) {

    // xa runs along the always known long (tall) edge
    const int xa = edge_x(p1.x, p1.y, p3.x, p3.y, y);
    // xb runs along the 2 edges that have p2 in between them
    const int xb = (y < p2.y) ? edge_x(p1.x, p1.y, p2.x, p2.y, y)
                              : edge_x(p2.x, p2.y, p3.x, p3.y, y);

    const int start = std::min(xa, xb);
    const int end = std::max(xa, xb);

    for (int x = start; x <= end; ++x) {
      if (dithered && ((x + y) & 1)) {
        continue;
      }
      disp_setpixel(emu, x, y, color);
    }
  }
}

void Firmware::render_rect(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(get_param(emu, 3));

  uint16_t x1 = get_param(emu, 2);
  uint16_t y1 = get_param(emu, 1);
  uint16_t x2 = x1 + get_param(emu, 5);
  uint16_t y2 = y1 + get_param(emu, 4);

  // early exit if out of range
  if (std::min({x1, y1, x2, y2}) < 0) {
    return;
  }
  if (std::max({x1, x2}) > 319 || std::max({y1, y2}) > 191) {
    return;
  }

  // reorder if necessary
  if (x1 > x2) {
    std::swap(x1, x2);
  }
  if (y1 > y2) {
    std::swap(x1, x2);
  }

  uint16_t mode = get_param(emu, 6);

  bool dithered;

  switch (mode) {
  case 0: {
    for (int x = x1; x <= x2; ++x) {
      disp_setpixel(emu, x, y1, color);
      disp_setpixel(emu, x, y2, color);
    }
    for (int y = y1; y <= y2; ++y) {
      disp_setpixel(emu, x1, y, color);
      disp_setpixel(emu, x2, y, color);
    }
    return;
  }
  case 1:
    dithered = false;
    break;
  case 2:
    dithered = true;
    break;
  }

  for (uint16_t y = y1; y <= y2; ++y) {
    for (uint16_t x = x1; x <= x2; ++x) {
      if (dithered && ((x + y) & 1)) {
        continue;
      }
      emu.disp_buffer[320 * y + x] = color;
    }
  }
}

void Firmware::render_circle(Emu& emu) {
  uint16_t center_x = get_param(emu, 2);
  uint16_t center_y = get_param(emu, 1);
  uint16_t radius = get_param(emu, 4);
  if ( // exit if invalid params
    static_cast<int>(std::min(center_x, center_y)) - radius < 0 || center_x + radius > 319 ||
    center_y + radius > 191) {
    return;
  }

  uint16_t mode = get_param(emu, 5);
  bool dithered = mode == 2;
  uint32_t color = Emu::rgb565_to_u32(get_param(emu, 3));

  // x and y relative to center
  int x = 0;
  int y = radius;

  while (y >= x) {
    if (mode == 0) {
      // draw across all 8 octants for hollow version
      disp_setpixel(emu, center_x + x, center_y + y, color);
      disp_setpixel(emu, center_x - x, center_y + y, color);
      disp_setpixel(emu, center_x + x, center_y - y, color);
      disp_setpixel(emu, center_x - x, center_y - y, color);
      disp_setpixel(emu, center_x + y, center_y + x, color);
      disp_setpixel(emu, center_x - y, center_y + x, color);
      disp_setpixel(emu, center_x + y, center_y - x, color);
      disp_setpixel(emu, center_x - y, center_y - x, color);
    } else {
      // for filled and dithered use 4 scanlines
      for (int i = center_x - x; i <= center_x + x; ++i) {
        if (!dithered || !((i + center_y + y) & 1)) {
          disp_setpixel(emu, i, center_y + y, color);
        }
        if (!dithered || !((i + center_y - y) & 1)) {
          disp_setpixel(emu, i, center_y - y, color);
        }
      }
      for (int i = center_x - y; i <= center_x + y; ++i) {
        if (!dithered || !((i + center_y + x) & 1)) {
          disp_setpixel(emu, i, center_y + x, color);
        }
        if (!dithered || !((i + center_y - x) & 1)) {
          disp_setpixel(emu, i, center_y - x, color);
        }
      }
    }
    ++x;
    if (radius * radius < x * x + y * y) {
      --y;
    }
  }
}

void Firmware::render_sprite(Emu& emu) {
  int start_x = get_param(emu, 2);
  int start_y = get_param(emu, 1);
  int pointer = get_param(emu, 3);
  int width = get_param(emu, 4);
  int height = get_param(emu, 5);

  // early exit if out of bounds of display
  if (start_x + width > 320 || start_y + height > 192) {
    return;
  }

  // sadly cannot use mem_cpy for this because transparency key and
  // rgb565_to_u32 for each pixel

  for (int y = start_y; y < start_y + height; ++y) {
    for (int x = start_x; x < start_x + width; ++x) {
      if (
        emu.memory[pointer + width * (y - start_y) + (x - start_x)] != 0xF81F) {
        uint32_t color = Emu::rgb565_to_u32(
          emu.memory[pointer + width * (y - start_y) + (x - start_x)]);
        disp_setpixel(emu, x, y, color);
      }
    }
  }
}
