#include "emulator.hpp"

constexpr int AUDIO_MEM_SIZE = 77;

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

void AudioCore::decode() {
  // sfx
  sfx.written = emu.sfx_written;
  sfx.pitch = emu_memory[0] >> 10;
  sfx.id = emu_memory[0] & 0b000000111111 >> 4;
  sfx.volume = emu_memory[0] & 0b1111;
}
