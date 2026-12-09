#include "emulator.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <numbers>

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
// math
// 3d
// memory
// =============================================================================

// you may notice a lot of these firmware hle implementations just fail silently
// instead of error handling for invalid params, this is because those errors
// are errors that would be from the program the emulator runs, rather than
// anyone using the functions outside.

// =============================================================================
// bswitches
// =============================================================================

void Firmware::bswitch(Emu& emu) {
  const uint16_t bank = get_param(emu, 1);
  emu.store(bank, MemPositions::CartBswitch);
}

void Firmware::bswitch_to(Emu& emu) {
  const uint16_t bank = get_param(emu, 1);
  emu.store(bank, MemPositions::CartBswitch);
  emu.jump(get_param(emu, 2));
}

void Firmware::bswitch_dyn(Emu& emu) {
  const uint16_t bank = get_param(emu, 1);
  emu.store(bank, MemPositions::CartBswitch);
  emu.jump(emu.memory[get_param(emu, 2)]);
}

// =============================================================================
// graphics
// =============================================================================

// shape renders are clipped by disp_setpixel (or by clamping their spans), so
// shapes that are partly off screen simply draw the visible part.

// start of helper functions for graphics, look for comment "end" below

inline bool in_display(int x, int y) {
  return x >= 0 && x < 320 && y >= 0 && y < 192;
}

inline void disp_setpixel(Emu& emu, int x, int y, uint32_t color) {
  if (!in_display(x, y)) {
    return;
  }
  emu.disp_buffer[y * 320 + x] = color;
}

inline uint16_t disp_gotopixel(uint16_t x, uint16_t y) { return y * 320 + x; }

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

void Firmware::disp_goto_xy(Emu& emu) {
  // seperate logic from disp_gotopixel it works differently
  emu.registers[Reg::A] = ~((get_param(emu, 1) % 64) * 320 + get_param(emu, 2));
  emu.memory[MemPositions::DispBswitch] = get_param(emu, 1) / 64;
}

void Firmware::fill_disp(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(get_param(emu, 1));
  // compiler optimizes this
  for (uint32_t& pixel : emu.disp_buffer) {
    pixel = color;
  }
}

void Firmware::render_pixel(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(get_param(emu, 3));
  disp_setpixel(emu, get_param(emu, 2), get_param(emu, 1), color);
}

void Firmware::render_hori_line(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(get_param(emu, 3));
  // disp_buffer is the whole framebuffer, so the address is just y * 320 + x.
  // lines are allowed to wrap onto the next row.
  int start = get_param(emu, 1) * 320 + get_param(emu, 2);

  // the display is 3 banks of 320 * 64 pixels, and a line must not spill over
  // into the next bank. find the bank start that this line begins in.
  constexpr int BANK_PIXELS = 320 * 64;
  const int bank_end = (start / BANK_PIXELS + 1) * BANK_PIXELS;

  int end = std::min({start + get_param(emu, 4), bank_end, DISP_SIZE});
  start = std::max(start, 0);
  for (int i = start; i < end; ++i) {
    emu.disp_buffer[i] = color;
  }
}

void Firmware::render_hori_given_addr(Emu& emu) {
  uint32_t color = Emu::rgb565_to_u32(get_param(emu, 2));
  // disp_goto_xy stores the negated in-bank address, so negate it back and
  // add the selected bank to get the framebuffer address.
  const uint16_t addr = static_cast<uint16_t>(~get_param(emu, 1));
  int start = addr + emu.memory[MemPositions::DispBswitch] * (64 * 320);
  int end = std::min(start + static_cast<int>(get_param(emu, 3)), DISP_SIZE);
  start = std::max(start, 0);
  for (int i = start; i < end; ++i) {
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

  // this just finds out where x would be on a mathematical function defining
  // line point a to b, at a y value
  auto edge_x = [](int ax, int ay, int bx, int by, int y) {
    const int dy = by - ay;
    if (dy == 0) {
      return ax;
    }
    return ax + (bx - ax) * (y - ay) / dy;
  };

  // clip only the scanline range; the x span is clipped per row below. this
  // keeps triangles that are partly off screen visible.
  const int top = std::max(p1.y, 0);
  const int bottom = std::min(p3.y, 191);
  if (top > bottom) { // offscreen tri
    return;
  }

  // walk all the way to p3, covering both the top and bottom halves
  for (int y = top; y <= bottom; ++y) {

    // xa runs along the always known long (tall) edge
    const int xa = edge_x(p1.x, p1.y, p3.x, p3.y, y);
    // xb runs along the 2 edges that have p2 in between them
    const int xb = (y < p2.y) ? edge_x(p1.x, p1.y, p2.x, p2.y, y)
                              : edge_x(p2.x, p2.y, p3.x, p3.y, y);

    const int start = std::max(std::min(xa, xb), 0);
    const int end = std::min(std::max(xa, xb), 319);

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

  const int width = get_param(emu, 5);
  const int height = get_param(emu, 4);
  if (width <= 0 || height <= 0) {
    return;
  }

  int x1 = get_param(emu, 2);
  int y1 = get_param(emu, 1);
  // the span is inclusive, so the last pixel is start + size - 1
  int x2 = x1 + width - 1;
  int y2 = y1 + height - 1;

  // reorder if necessary
  if (x1 > x2) {
    std::swap(x1, x2);
  }
  if (y1 > y2) {
    std::swap(y1, y2);
  }

  const int xlo = std::max(x1, 0);
  const int xhi = std::min(x2, 319);
  const int ylo = std::max(y1, 0);
  const int yhi = std::min(y2, 191);

  uint16_t mode = get_param(emu, 6);

  bool dithered;

  switch (mode) {
  case 0: {
    for (int x = xlo; x <= xhi; ++x) {
      disp_setpixel(emu, x, y1, color);
      disp_setpixel(emu, x, y2, color);
    }
    for (int y = ylo; y <= yhi; ++y) {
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
  default:
    // return if invalid mode
    return;
  }

  for (int y = ylo; y <= yhi; ++y) {
    for (int x = xlo; x <= xhi; ++x) {
      if (dithered && ((x + y) & 1)) {
        continue;
      }
      disp_setpixel(emu, x, y, color);
    }
  }
}

void Firmware::render_circle(Emu& emu) {
  const int center_x = get_param(emu, 2);
  const int center_y = get_param(emu, 1);
  const int radius = get_param(emu, 4);

  uint16_t mode = get_param(emu, 5);
  bool dithered = mode == 2;
  uint32_t color = Emu::rgb565_to_u32(get_param(emu, 3));

  const int64_t radius_sq = static_cast<int64_t>(radius) * radius;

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
      // for filled and dithered use 4 scanlines, clipped to the display
      const int span_x0 = std::max(center_x - x, 0);
      const int span_x1 = std::min(center_x + x, 319);
      for (int i = span_x0; i <= span_x1; ++i) {
        if (!dithered || !((i + center_y + y) & 1)) {
          disp_setpixel(emu, i, center_y + y, color);
        }
        if (!dithered || !((i + center_y - y) & 1)) {
          disp_setpixel(emu, i, center_y - y, color);
        }
      }
      const int span_y0 = std::max(center_x - y, 0);
      const int span_y1 = std::min(center_x + y, 319);
      for (int i = span_y0; i <= span_y1; ++i) {
        if (!dithered || !((i + center_y + x) & 1)) {
          disp_setpixel(emu, i, center_y + x, color);
        }
        if (!dithered || !((i + center_y - x) & 1)) {
          disp_setpixel(emu, i, center_y - x, color);
        }
      }
    }
    ++x;
    if (radius_sq < static_cast<int64_t>(x) * x + static_cast<int64_t>(y) * y) {
      --y;
    }
  }
}

void Firmware::render_sprite(Emu& emu) {
  const int start_x = get_param(emu, 2);
  const int start_y = get_param(emu, 1);
  const int pointer = get_param(emu, 3);
  const int width = get_param(emu, 4);
  const int height = get_param(emu, 5);

  // clip the destination to the display instead of rejecting the sprite
  const int xlo = std::max(start_x, 0);
  const int xhi = std::min(start_x + width, 320);
  const int ylo = std::max(start_y, 0);
  const int yhi = std::min(start_y + height, 192);

  // sadly cannot use mem_cpy for this because transparency key and
  // rgb565_to_u32 for each pixel

  for (int y = ylo; y < yhi; ++y) {
    for (int x = xlo; x < xhi; ++x) {
      // width * (y - start_y) can never be more than 65535 * 191 here
      // because the rows are clipped, so int is safe for the source index.
      const int src = pointer + width * (y - start_y) + (x - start_x);
      // ignore pixels whose source data is outside memory
      if (src < 0 || src >= MEM_SIZE) {
        continue;
      }
      if (emu.memory[src] != 0xF81F) {
        uint32_t color = Emu::rgb565_to_u32(emu.memory[src]);
        disp_setpixel(emu, x, y, color);
      }
    }
  }
}

// =============================================================================
// printing/strings
// =============================================================================

uint16_t ascii_to_novachar(char c) {
  // nova16 characters live in two 64-slot banks (see docs/character_order).
  // bank 1 is codes 0x00-0x3f and bank 2 is codes 0x40-0x7f.
  constexpr uint16_t BANK2 = 64;
  const uint8_t ch = static_cast<uint8_t>(c);

  if (ch >= '1' && ch <= '9') {
    return ch - '0'; // '1' -> 1 ... '9' -> 9
  }
  if (ch == '0') {
    return 10; // 0 comes after 9 in bank 1
  }
  if (ch >= 'a' && ch <= 'z') {
    return 11 + (ch - 'a'); // a -> 11 ... z -> 36
  }
  if (ch >= 'A' && ch <= 'Z') {
    // uppercase is in bank 2, in the same slot as the lowercase letters
    return BANK2 + 11 + (ch - 'A'); // A -> 75 ... Z -> 100
  }

  switch (ch) {
  // bank 1 punctuation and controls
  case '-':
    return 37;
  case '=':
    return 38;
  case '\\':
    return 39;
  case ';':
    return 40;
  case '\'':
    return 41;
  case ',':
    return 42;
  case '.':
    return 43;
  case '/':
    return 44;
  case '\n':
    return 45;
  case ' ':
    return 46;

  // bank 2 punctuation, in the order from docs/character_order
  case '!':
    return BANK2 + 1;
  case '@':
    return BANK2 + 2;
  case '#':
    return BANK2 + 3;
  case '$':
    return BANK2 + 4;
  case '%':
    return BANK2 + 5;
  case '^':
    return BANK2 + 6;
  case '&':
    return BANK2 + 7;
  case '*':
    return BANK2 + 8;
  case '(':
    return BANK2 + 9;
  case ')':
    return BANK2 + 10;
  case '_':
    return BANK2 + 37;
  case '+':
    return BANK2 + 38;
  case '|':
    return BANK2 + 39;
  case ':':
    return BANK2 + 40;
  case '"':
    return BANK2 + 41;
  case '<':
    return BANK2 + 42;
  case '>':
    return BANK2 + 43;
  case '?':
    return BANK2 + 44;
  default:
    return 0; // not representable; bank 1 slot 0 is the null char
  }
}

void Firmware::print_char(Emu& emu) {
  int x_pos = get_param(emu, 2);
  int y_pos = get_param(emu, 1);
  uint32_t color = Emu::rgb565_to_u32(get_param(emu, 3));

  bool has_tail; // 2px lower if tail

  // 6 rows 5 cols, in order of bits (rows first, least to greatest)
  uint32_t bitmap;

  { // extract data from and bank according to param 4 (character)

    const uint16_t char_code = get_param(emu, 4);
    // the upper bits select the font bank, the lower 6 bits are the slot
    emu.store(char_code >> 6, MemPositions::FontBswitch);
    const uint16_t font_addr =
      MemPositions::FontTable + 2 * (char_code & 0b111111);

    const uint16_t word1 = emu.memory[font_addr];
    const uint16_t word2 = emu.memory[font_addr + 1];

    // has_tail is a flag stored in the most significant bit of word 1
    has_tail = word1 >> 15;

    // each word holds 15 bits of pixels (3 rows of 5). drop the tail flag and
    // put word 2 (rows 4 to 6) above word 1 (rows 1 to 3) to form one bitmap.
    bitmap = (word1 & 0x7fff) | (static_cast<uint32_t>(word2 & 0x7fff) << 15);
  }

  if (has_tail) {
    y_pos += 2;
  }

  for (int y = y_pos; y < y_pos + 6; ++y) {
    for (int x = x_pos; x < x_pos + 5; ++x) {
      if (bitmap & 1u << (5 * (y - y_pos) + (x - x_pos))) {
        disp_setpixel(emu, x, y, color);
      }
    }
  }
}

void Firmware::print_str(Emu& emu) {
  // all the parameters are already right where they need to be to call
  // print_char over and over, we really dont need to do much here
  uint16_t str_pointer = get_param(emu, 4);
  uint16_t str_len = get_param(emu, 5);

  for (uint16_t i = str_pointer; i < str_pointer + str_len; ++i) {
    // var i points to current char, set param 4 to that for print_char
    set_param(emu, 4, emu.memory[i]);
    print_char(emu);
    // advance x param forward
    set_param(emu, 2, get_param(emu, 2) + 6);
  }
}

void Firmware::print_fancy(Emu& emu) {
  uint16_t str_pointer = get_param(emu, 4);
  uint16_t str_len = get_param(emu, 5);
  int x_pos = get_param(emu, 2);
  int y_pos = get_param(emu, 1);

  // the loop bound must not depend on str_pointer because str_pointer moves
  // forward on every newline; capture the end once up front.
  const uint16_t str_end = str_pointer + str_len;

  // we count how long each line is, call print_str for that line depending on
  // how long it is, and then advance the pointer forward
  uint16_t line_start = str_pointer;
  uint16_t line_len = 0;

  for (uint16_t i = str_pointer; i < str_end; ++i) {
    // 46 is a newline char in novachar format, it is not printed itself
    if (emu.memory[i] == 46) {
      // print current line
      set_param(emu, 4, line_start);
      set_param(emu, 5, line_len);
      print_str(emu);

      // advance to next line
      line_start = i + 1;
      line_len = 0;
      set_param(emu, 2, x_pos);
      y_pos -= 10;
      set_param(emu, 1, y_pos);
    } else {
      ++line_len;
    }
  }
  // print last line
  set_param(emu, 4, line_start);
  set_param(emu, 5, line_len);
  print_str(emu);
}

void Firmware::int_to_str(Emu& emu) {
  const uint16_t num = get_param(emu, 1);
  const bool is_signed = get_param(emu, 2) != 0;

  int32_t value = is_signed ? static_cast<int16_t>(num) : num;
  const bool negative = value < 0;
  uint32_t magnitude = negative ? static_cast<uint32_t>(-value) : value;

  uint16_t chars[6];
  uint16_t length = 0;

  if (negative) {
    chars[length++] = ascii_to_novachar('-');
  }

  uint16_t digits[5];
  uint16_t digit_count = 0;
  do {
    digits[digit_count++] = ascii_to_novachar('0' + magnitude % 10);
    magnitude /= 10;
  } while (magnitude != 0);

  while (digit_count > 0) {
    chars[length++] = digits[--digit_count];
  }

  set_return(emu, 1, length);
  for (uint16_t i = 0; i < length; ++i) {
    set_return(emu, 2 + i, chars[i]);
  }
}

void Firmware::hex_to_str(Emu& emu) {
  const uint16_t num = get_param(emu, 1);

  // always writes 4 padded hex digits, most significant first.
  constexpr uint16_t DIGITS = 4;
  for (uint16_t i = 0; i < DIGITS; ++i) {
    const uint16_t nibble = (num >> (4 * (DIGITS - 1 - i))) & 0xf;
    const char c = nibble < 10 ? '0' + nibble : 'a' + (nibble - 10);
    set_return(emu, 1 + i, ascii_to_novachar(c));
  }
}

// =============================================================================
// math
// =============================================================================

void Firmware::div_mod(Emu& emu) {
  // divide and give remainder
  int16_t numerator = get_param(emu, 1);
  int16_t denominator = get_param(emu, 2);
  if (denominator == 0) {
    // same as the other firmware functions: invalid params fail silently
    set_return(emu, 1, 0);
    set_return(emu, 2, 0);
    return;
  }
  set_return(emu, 1, numerator / denominator);
  set_return(emu, 2, numerator % denominator);
}

void Firmware::sin_fancy(Emu& emu) {
  // lookup table only supports 0 to 90, this extends capability to be any angle
  // as well as having things like sin(270deg) be -1 instead of just 1

  // returns 8.8 format

  constexpr uint16_t sin_lookup = MemPositions::SinTable;
  int16_t angle = get_param(emu, 1);

  // get the angle to be 0 to 359
  angle %= 360;
  if (angle < 0) {
    angle += 360;
  }

  bool negative = angle > 180;

  angle %= 180;

  if (angle > 90) {
    angle = 180 - angle;
  }

  int16_t result = emu.memory[sin_lookup + angle];

  if (negative) {
    result *= -1;
  }

  set_return(emu, 1, result);
}

void Firmware::cos_fancy(Emu& emu) {
  // reuse sin_fancy logic
  int16_t angle = get_param(emu, 1);

  // do this logic here to prevent overflow
  angle %= 360;
  if (angle < 0) {
    angle += 360;
  }

  int16_t sin_angle = 90 - angle;

  set_param(emu, 1, sin_angle);
  sin_fancy(emu);
  set_param(emu, 1, angle);
}

void Firmware::tan_fancy(Emu& emu) {
  // the lookup table only covers 0 to 45 degrees, this extends it to any angle
  // tan repeats every 180 degrees and is odd around 90, so 0 to 179 is enough

  // returns 8.8 format

  constexpr uint16_t tan_lookup = MemPositions::TanTable;
  int16_t angle = get_param(emu, 1);

  // get the angle to be 0 to 179
  angle %= 180;
  if (angle < 0) {
    angle += 180;
  }

  // tan(180 - a) is -tan(a)
  const bool negative = angle > 90;
  if (negative) {
    angle = 180 - angle;
  }

  int16_t result;
  if (angle > 45) {
    // tan(a) = 1 / tan(90 - a). both are 8.8, so 256 * (256 / t) = 65536 / t
    const uint16_t t = emu.memory[tan_lookup + (90 - angle)];
    // tan(90) is undefined and its entry is 0, avoid dividing by zero
    result = t == 0 ? 0 : static_cast<int16_t>(65536 / t);
  } else {
    result = emu.memory[tan_lookup + angle];
  }

  if (negative) {
    result *= -1;
  }

  set_return(emu, 1, result);
}

// asin, acos, atan are meant to approximate rather than use lookup

void Firmware::asin(Emu& emu) {
  double sin_theta = static_cast<int16_t>(get_param(emu, 1)) / 256.0;
  // anything outside -1..1 is invalid, clamp instead of returning NaN
  sin_theta = std::clamp(sin_theta, -1.0, 1.0);

  const int16_t angle = static_cast<int16_t>(
    std::lround(std::asin(sin_theta) * 180.0 / std::numbers::pi));
  set_return(emu, 1, angle);
}

void Firmware::acos(Emu& emu) {
  double cos_theta = static_cast<int16_t>(get_param(emu, 1)) / 256.0;
  cos_theta = std::clamp(cos_theta, -1.0, 1.0);

  const int16_t angle = static_cast<int16_t>(
    std::lround(std::acos(cos_theta) * 180.0 / std::numbers::pi));
  set_return(emu, 1, angle);
}

void Firmware::atan(Emu& emu) {
  const double tan_theta = static_cast<int16_t>(get_param(emu, 1)) / 256.0;

  const int16_t angle = static_cast<int16_t>(
    std::lround(std::atan(tan_theta) * 180.0 / std::numbers::pi));
  set_return(emu, 1, angle);
}

// =============================================================================
// 3d
// =============================================================================

void Firmware::point3d_to_point2d(Emu& emu) {
  int16_t x_3d = get_param(emu, 2);
  int16_t y_3d = get_param(emu, 1);
  int16_t z_3d = get_param(emu, 3);
  // 3d coordinates are stored in 8.8

  if (z_3d <= 0) {
    // point is behind the camera, flag it and do not project
    set_return(emu, 3, 1);
    return;
  }

  int16_t x = (static_cast<int32_t>(x_3d) * 160 / z_3d) + 160;
  int16_t y = (static_cast<int32_t>(y_3d) * 160 / z_3d) + 96;

  set_return(emu, 1, y);
  set_return(emu, 2, x);
  // clear the behind-camera flag from any previous call
  set_return(emu, 3, 0);
}

void Firmware::point3d_rot(Emu& emu) {
  double x = static_cast<int16_t>(get_param(emu, 2));
  double y = static_cast<int16_t>(get_param(emu, 1));
  double z = static_cast<int16_t>(get_param(emu, 3));

  // deg to rad
  const double yaw =
    static_cast<int16_t>(get_param(emu, 4)) * std::numbers::pi / 180.0;
  const double pitch =
    static_cast<int16_t>(get_param(emu, 5)) * std::numbers::pi / 180.0;
  const double roll =
    static_cast<int16_t>(get_param(emu, 6)) * std::numbers::pi / 180.0;

  // y-up rotation: +x right, +y up, +z into the screen.
  // both outputs of a rotation are computed before anything is written back,
  // otherwise the second line would use the already rotated value.

  // yaw around y
  {
    const double c = std::cos(yaw);
    const double s = std::sin(yaw);
    const double rotated_x = x * c + z * s;
    z = -x * s + z * c;
    x = rotated_x;
  }

  // pitch around x
  {
    const double c = std::cos(pitch);
    const double s = std::sin(pitch);
    const double rotated_y = y * c - z * s;
    z = y * s + z * c;
    y = rotated_y;
  }

  // roll around z
  {
    const double c = std::cos(roll);
    const double s = std::sin(roll);
    const double rotated_x = x * c - y * s;
    y = x * s + y * c;
    x = rotated_x;
  }

  // round
  // convert to int16_t to preserve sign at 16 bit
  // convert to uint16_t
  set_return(
    emu, 1, static_cast<uint16_t>(static_cast<int16_t>(std::lround(y))));
  set_return(
    emu, 2, static_cast<uint16_t>(static_cast<int16_t>(std::lround(x))));
  set_return(
    emu, 3, static_cast<uint16_t>(static_cast<int16_t>(std::lround(z))));
}

// =============================================================================
// memory
// =============================================================================

// it seems intuitive to use std::memmove or other native C++ functions to
// modify memory, but this would bypass readonly and other things, so we have to
// use emu.store for each value

void Firmware::mem_copy(Emu& emu) {
  uint16_t origin = get_param(emu, 1);
  uint16_t dest = get_param(emu, 2);
  uint16_t size = get_param(emu, 3);

  if (size == 0 || origin == dest) {
    return;
  }

  if ((origin > dest) ? false : (dest - origin < size)) {
    // copy from end to start
    for (int i = size - 1; i > -1; --i) {
      emu.store(
        emu.memory[static_cast<uint16_t>(origin + i)],
        static_cast<uint16_t>(dest + i));
    }
  } else {
    // copy from start to end
    for (int i = 0; i < size; ++i) {
      emu.store(
        emu.memory[static_cast<uint16_t>(origin + i)],
        static_cast<uint16_t>(dest + i));
    }
  }
  return;
}

void Firmware::mem_fill(Emu& emu) {
  uint16_t value = get_param(emu, 1);
  uint16_t dest = get_param(emu, 2);
  uint16_t size = get_param(emu, 3);

  for (int i = dest; i < dest + size; i++) {
    emu.store(value, static_cast<uint16_t>(i));
  }
}
