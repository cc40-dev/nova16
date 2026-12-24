#include "emulator.hpp"
#include <cstddef>
#include <cstdint>
#include <span>

constexpr int AUDIO_MEM_SIZE = 77;

// seqlock system from emulator and audio side
// counter is atomic and emu.audio_memory is an array of atomics

void Emu::tick_audio() {
  constexpr int audio_start = MemPositions::SfxTrigger;
  // counter goes up both before and after
  // odd meaning currently busy even meaning not busy
  audio_write_counter++;
  for (int i = audio_start; i < audio_start + AUDIO_MEM_SIZE; i++) {
    int audio_i = i - audio_start;
    audio_memory[audio_i] = memory[i];
  }
  audio_write_counter++;
  return;
}

void AudioCore::read_emu() {
  while (last_write_count != emu.audio_write_counter ||
         last_write_count % 2 == 1) {
    last_write_count = emu.audio_write_counter;
    for (int i = 0; i < AUDIO_MEM_SIZE; i++) {
      emu_memory[i] = emu.audio_memory[i];
    }
  }
}

// decode after seqlock
void AudioCore::decode() {
  // sfx
  sfx.written = emu.sfx_written;
  sfx.pitch = emu_memory[0] >> 10;
  sfx.id = (emu_memory[0] & 0x1111110000) >> 4;
  sfx.volume = emu_memory[0] & 0b1111;

  // lambdas, these are for per channel
  // they return void, and mutate a ref
  auto get_wvtbl =
    [](std::span<const uint16_t> emu_wvtbl, WvTblSynthChannel& channel) {
      // get the numbers extracted to the wavetable
      for (std::size_t i = 0; i < 4; ++i) {
        channel.wavetable[4 * i] = emu_wvtbl[i] >> 12;
        channel.wavetable[4 * i + 1] = (emu_wvtbl[i] & 0x0f00) >> 8;
        channel.wavetable[4 * i + 2] = (emu_wvtbl[i] & 0x00f0) >> 4;
        channel.wavetable[4 * i + 3] = emu_wvtbl[i] & 0xf;
      }
      // fix wavetable to be -1 to 1 (or -1 to 0.875 more accurately)
      for (auto& item : channel.wavetable) {
        item -= 8;
        item /= 8;
      }
      // other things for the wavetable channel besides wavetable
      channel.freq = emu_wvtbl[4] >> 8;
      channel.freq *= 16; // freq 0 to 4096 hz
      channel.volume = (emu_wvtbl[4] & 0x00f0) >> 4;
      channel.volume /= 15; // volume 0 to 1
      channel.smoothness = emu_wvtbl[4] & 0xf;
      channel.smoothness /= 15; // smoothness 0 to 1
    };

  auto get_fm = [](std::span<const uint16_t> emu_fm, FmSynthChannel& channel) {
    // decode each fm operator
    auto get_fm_op = [](
                       std::span<const uint16_t> emu_fm_op,
                       FmSynthChannel::FmOperator fm_op) {
      // word 1
      float freq_mult_temp = emu_fm_op[0] >> 12;
      fm_op.freq_mult = freq_mult_temp == 0 ? 0.5 : freq_mult_temp;
      fm_op.detune = (emu_fm_op[0] & 0b11100000000) >> 9;
      fm_op.detune -= 4; // detune -4 to 3 hz
      fm_op.volume = (emu_fm_op[0] & 0b11111110) >> 1;
      fm_op.volume /= 128; // volume 0 to 1
      fm_op.key_on = emu_fm_op[0] & 0b1;
      // word 2
      fm_op.atk = emu_fm_op[1] >> 11;
      fm_op.dec = (emu_fm_op[1] & 0b0000011111000000) >> 6;
      // word 3
      fm_op.sst = emu_fm_op[2] >> 12;
      fm_op.rls = emu_fm_op[2] & 0x0f00;
      // TODO:
      // later i will adjust these to be the actual values they should be,
      // rather than the raw values from the uint16_t.
      // also i should check if i did the bitmasking correctly.
    };
    for (int i = 0; i < 4; ++i) {
      get_fm_op(std::span(emu_fm).subspan(3 * i, 3), channel.operators[i]);
    }
    // decode the rest for the fm channel
  };

  // get wvtbl and fm channels
  for (int i = 0; i < 4; ++i) {
    get_wvtbl(std::span(emu_memory).subspan(1 + 5 * i, 5), wvtbl_synth[i]);
    get_fm(std::span(emu_memory).subspan(21 + 14 * i, 14), fm_synth[i]);
  }
}

void AudioCore::run() {
  while (emu.clock) {
    read_emu();
    decode();
    // TODO:
    // finish this
  }
}
