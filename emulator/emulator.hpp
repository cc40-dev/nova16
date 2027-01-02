#pragma once

#include <SDL3/SDL.h>
#include <array>
#include <atomic>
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

struct SdlAudioStreamDeleter {
  void operator()(SDL_AudioStream* audio_stream) const noexcept {
    if (audio_stream) {
      SDL_DestroyAudioStream(audio_stream);
    }
  }
};

struct Random {
  uint32_t state = 1;

  void seed(uint32_t s) {
    // go to defaulty seed if 0
    state = s == 0 ? 0x6d2b79f5u : s;
  }

  uint16_t next() {
    // xorshift32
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

  // graphics
  std::unique_ptr<SDL_Window, SdlWindowDeleter> window;
  std::unique_ptr<SDL_Renderer, SdlRendererDeleter> renderer;
  std::unique_ptr<SDL_Texture, SdlTextureDeleter> disp_texture;
  std::array<uint32_t, DISP_SIZE> disp_buffer;
  static uint32_t rgb565_to_u32(uint16_t color);

  std::vector<uint16_t> returns;
  uint16_t program_counter = 0x0800; // cartridge starts at 0x0800
  std::atomic<bool> clock = true; // decides if the computer is running or not

  bool carry = false;

  bool init();
  bool load_bios();
  bool load_font();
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

  bool run_normal();
  bool run_debug();

  // the core for audio reads this portion
  std::atomic<uint64_t> audio_write_counter;
  std::array<std::atomic<uint16_t>, 76> audio_memory;
};

namespace EnvStage {
// used in AudioCore::FmSynthChannel::FmOperator struct
enum : int { OFF, ATK, DEC, SST, RLS };
} // namespace EnvStage

struct AudioCore {

  const Emu& emu;
  std::array<uint16_t, 76> emu_memory;
  uint64_t last_write_count = 0;

  // constructor and initialization
  AudioCore(const Emu& emu) : emu(emu) {};
  bool init();

  struct WvTblSynthChannel {
    std::array<float, 16> wavetable{};
    double volume = 0.0;
    double freq = 0.0;
    bool noise = false;
    bool smooth = false;

    // where in the wavetable it left off
    double phase = 0.0;

    float move_forward();

    Random random;
  };

  struct FmSynthChannel {
    struct FmOperator {
      // everything from emu memory
      double freq_mult = 0.5;
      double detune = 0.0;
      double volume = 0.0;
      int atk = 0;
      int dec = 0;
      double sst = 0.0;
      int rls = 0;
      bool key_on = false;
      bool last_key_on = false; // detect if key_on is newly on for atk

      double phase = 0.0;         // where in the sine wave it left off (cycles)
      uint64_t time_from_key = 0; // the time passed since key_on flipped
      double env_level = 0.0;     // volume modifier from atk/dec/sst/rls
      int env_stage = EnvStage::OFF;

      float move_forward(float input, double base_freq);
    };

    std::array<FmOperator, 4> operators{};

    double feedback = 0.0; // only for operator 4
    double last = 0.0;     // only for operator 4

    double freq = 0.0;
    int alg = 0;
    double volume = 0.0;

    float move_forward();
  };

  std::array<WvTblSynthChannel, 4> wvtbl_synth;
  std::array<FmSynthChannel, 4> fm_synth;

  std::unique_ptr<SDL_AudioStream, SdlAudioStreamDeleter> audio_stream;

  std::array<float, 200> buf;

  void read_emu(); // read from emulator core
  void decode();   // decode after reading

  void run();
};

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
