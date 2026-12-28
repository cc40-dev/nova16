#include "emulator.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>

constexpr int AUDIO_MEM_SIZE = 76;

// seqlock system from emulator and audio side
// counter is atomic and emu.audio_memory is an array of atomics

void Emu::tick_audio() {
  constexpr int audio_start = MemPositions::WaveTableAudio;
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
  // lambdas, these are for per channel
  // they return void, and mutate a ref
  auto get_wvtbl =
    [](std::span<const uint16_t> emu_wvtbl, WvTblSynthChannel& channel) {
      // get the numbers extracted to the wavetable
      for (std::size_t i = 0; i < 4; ++i) {
        channel.wavetable[4 * i] = emu_wvtbl[i] >> 12;
        channel.wavetable[4 * i + 1] = (emu_wvtbl[i] & 0x0f00) >> 8;
        channel.wavetable[4 * i + 2] = (emu_wvtbl[i] & 0x00f0) >> 4;
        channel.wavetable[4 * i + 3] = emu_wvtbl[i] & 0x000f;
      }
      // fix wavetable to be -1 to 1 (or -1 to 0.875 more accurately)
      for (auto& item : channel.wavetable) {
        item -= 8.0;
        item /= 8.0;
      }
      // other things for the wavetable channel besides wavetable

      // use MIDI formula for freq to actual frequency
      // divide n by 2 compared to normal MIDI since we have an extra bit
      // compared to normal MIDI
      channel.freq = emu_wvtbl[4] >> 8;
      channel.freq = 440 * std::pow(2.0, ((channel.freq / 2.0) - 69.0) / 12.0);

      // volume 0 to 1 scale
      channel.volume = ((emu_wvtbl[4] & 0x00fc) >> 2) / 63.0;

      channel.smooth = emu_wvtbl[4] & 0b01;
      channel.noise = emu_wvtbl[4] & 0b10;
    };

  auto get_fm = [](std::span<const uint16_t> emu_fm, FmSynthChannel& channel) {
    // decode each fm operator
    auto get_fm_op = [](
                       std::span<const uint16_t> emu_fm_op,
                       FmSynthChannel::FmOperator& fm_op) {
      const uint16_t w1 = emu_fm_op[0];
      const uint16_t w2 = emu_fm_op[1];
      const uint16_t w3 = emu_fm_op[2];

      // word 1
      const uint16_t freq_mult_raw = w1 >> 12;
      fm_op.freq_mult = freq_mult_raw == 0 ? 0.5 : freq_mult_raw;
      fm_op.detune = ((w1 & 0b111000000000) >> 9) - 4; // -4 to 3
      fm_op.volume = ((w1 & 0b111111100) >> 2) / 127.0;
      fm_op.key_on = (w1 >> 1) & 0b1;

      // word 2
      fm_op.atk = (w2 >> 11) / 31.0;
      fm_op.dec = ((w2 >> 6) & 0b11111) / 31.0;

      // word 3
      // feedback for operator 4 done outside
      fm_op.sst = (w3 >> 12) / 15.0;
      fm_op.rls = ((w3 >> 8) & 0b1111) / 15.0;
    };
    for (int i = 0; i < 4; ++i) {
      get_fm_op(std::span(emu_fm).subspan(3 * i, 3), channel.operators[i]);
    }
    channel.feedback = ((emu_fm[11] >> 5) & 0b111) / 7.0;

    // channel words
    const uint16_t w1 = emu_fm[12];
    const uint16_t w2 = emu_fm[13];
    // same MIDI formula as wavetable but 2^7 steps per MIDI step instead of 2
    channel.freq = w1 >> 2;
    channel.freq = 440 * std::pow(2.0, ((channel.freq / 128.0) - 69.0) / 12.0);
    channel.alg = w2 >> 13 & 0b111;
    channel.volume = (w2 >> 9 & 0b1111) / 15.0; // volume 0 to 1
  };

  // get wvtbl and fm channels
  for (int i = 0; i < 4; ++i) {
    get_wvtbl(std::span(emu_memory).subspan(5 * i, 5), wvtbl_synth[i]);
    get_fm(std::span(emu_memory).subspan(20 + 14 * i, 14), fm_synth[i]);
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
