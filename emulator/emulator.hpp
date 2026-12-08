#include "SDL3/SDL_video.h"
#include <SDL3/SDL.h>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

constexpr int MEM_SIZE = 65536;
constexpr int CART_SIZE = 16384;
constexpr int DISP_SIZE = 320 * 192;

struct SdlWindowDeleter {
  void operator()(SDL_Window* window) const noexcept {
    if (window) {
      SDL_DestroyWindow(window);
    }
  }
};

struct SdlRendererDeleter {
  void operator()(SDL_Renderer* renderer) const noexcept {
    if (renderer) {
      SDL_DestroyRenderer(renderer);
    }
  }
};

struct SdlTextureDeleter {
  void operator()(SDL_Texture* texture) const noexcept {
    if (texture) {
      SDL_DestroyTexture(texture);
    }
  }
};

struct Random {
  uint32_t state = 1;

  void seed(uint32_t s) {
    // xorshift must never have an all-zero state, so fall back to a non-zero
    // constant (just an arbitrary odd number)
    state = s == 0 ? 0x6d2b79f5u : s;
  }

  uint16_t next() {
    // xorshift32: fast and keeps its state in this struct
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return static_cast<uint16_t>(state);
  }
};

struct Emu {

  std::array<std::array<uint16_t, 128>, 10> font;

  // memory
  std::array<uint16_t, MEM_SIZE> memory;
  std::array<uint16_t, 8> registers;
  Random random;
  std::vector<std::array<uint16_t, CART_SIZE>> cartridge;
  bool sfx_written; // used to check if a value was stored to the sfx area for
                    // audio recently

  // graphics
  std::unique_ptr<SDL_Window, SdlWindowDeleter> window;
  std::unique_ptr<SDL_Renderer, SdlRendererDeleter> renderer;
  std::unique_ptr<SDL_Texture, SdlTextureDeleter> disp_texture;
  std::array<uint32_t, DISP_SIZE> disp_buffer;
  static uint32_t rgb565_to_u32(uint16_t color);

  std::vector<uint16_t> returns;
  uint16_t program_counter = 0x0800; // cartridge starts at 0x0800
  bool clock = true; // decides if the computer is running or not

  bool carry = false; // carry flag

  bool init();
  bool load_bios();
  bool load_cart(std::string cart_file_path);

  void load(uint16_t& reg, uint16_t addr);
  void store(uint16_t value, uint16_t addr);

  void cart_bswitch(uint16_t banknum);
  void font_bswitch(uint16_t banknum);

  void jump(uint16_t addr);
  void emu_return();

  void cycle();
  void tick_io();
  void tick_audio();
  void render();

  void run_normal();
  void run_debug();
};

namespace Op {
enum : uint16_t {
  NOP = 0b00000,
  JMP = 0b00001,
  JZ = 0b00010,
  JC = 0b00011,
  JL = 0b00100,
  RET = 0b00101,
  JLR = 0b00110,
  JR = 0b00111,
  MV = 0b01000,
  SWP = 0b01001,
  CMP = 0b01010,
  ST = 0b01011,
  LD = 0b01100,
  STR = 0b01101,
  LDR = 0b01110,
  CLR = 0b01111,
  INC = 0b10000,
  ADD = 0b10010,
  SUB = 0b10011,
  AND = 0b10100,
  OR = 0b10101,
  XOR = 0b10110,
  NOT = 0b10111,
  SHL = 0b11000,
  SHR = 0b11001,
  MUL = 0b11010,
  ADDI = 0b11011,
  JANZ = 0b11100,
  JAZ = 0b11101,
  HLT = 0b11110,
};
} // namespace Op

namespace Reg {
enum : uint16_t { A = 0, B = 1, C = 2, D = 3, E = 4, F = 5, G = 6, I = 7 };
}

namespace MemPositions {
enum : uint16_t {
  KeyboardBits = 0x0000,
  LastCharPressed = 0x0004,
  LastCharReleased = 0x0005,
  MouseX = 0x0006,
  MouseY = 0x0007,
  MouseButtons = 0x0008,
  Time = 0x0009,
  Rand = 0x000a,
  CartBswitch = 0x001a,
  DispBswitch = 0x001b,
  FontBswitch = 0x001c,
  SfxTrigger = 0x001d,
  WaveTableAudio = 0x001e,
  FmSynthAudio = 0x0032,
  ReciprocalTable = 0x0080,
  SqrtTable = 0x0180,
  SinTable = 0x0280,
  TanTable = 0x02db,
  FirmwareJumpTable = 0x0309,
  FontTable = 0x381,
  Params = 0x0400,
  Returns = 0x0410,
  Scratchpad = 0x0420,
  Cartridge = 0x0800,
  Firmware = 0x4800,
};
} // namespace MemPositions

namespace Firmware {
void bswitch(Emu& emu);
void bswitch_to(Emu& emu);
void bswitch_dyn(Emu& emu);
void disp_goto_xy(Emu& emu);
void fill_disp(Emu& emu);
void render_pixel(Emu& emu);
void render_hori_line(Emu& emu);
void render_hori_given_addr(Emu& emu);
void render_line(Emu& emu);
void render_tri(Emu& emu);
void render_rect(Emu& emu);
void render_circle(Emu& emu);
void render_sprite(Emu& emu);
void print_char(Emu& emu);
void print_str(Emu& emu);
void print_fancy(Emu& emu);
void int_to_str(Emu& emu);
void hex_to_str(Emu& emu);
void point3d_to_point2d(Emu& emu);
void point3d_rot(Emu& emu);
void div_mod(Emu& emu);
void sin_fancy(Emu& emu);
void cos_fancy(Emu& emu);
void tan_fancy(Emu& emu);
void asin(Emu& emu);
void acos(Emu& emu);
void atan(Emu& emu);
void mem_copy(Emu& emu);
void mem_fill(Emu& emu);
} // namespace Firmware
