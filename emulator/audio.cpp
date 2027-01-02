#include "emulator.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <span>
#include <thread>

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
    audio_memory[audio_i].store(memory[i], std::memory_order_release);
  }
  audio_write_counter++;
  return;
}

void AudioCore::read_emu() {
  uint64_t before;
  uint64_t after;
  do {
    before = emu.audio_write_counter.load(std::memory_order_acquire);
    if (before & 1u) {
      continue;
    }
    for (int i = 0; i < AUDIO_MEM_SIZE; i++) {
      emu_memory[i] = emu.audio_memory[i].load(std::memory_order_relaxed);
    }
    after = emu.audio_write_counter.load(std::memory_order_acquire);
  } while (before != after || after & 1u);
  last_write_count = after;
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
      fm_op.atk = (w2 >> 11);
      fm_op.dec = ((w2 >> 6) & 0b11111);

      // word 3
      // feedback for operator 4 done outside
      fm_op.sst = (w3 >> 12) / 15.0;
      fm_op.rls = ((w3 >> 8) & 0b1111);

      // curve atk, dec, rls
      auto curve_time = [](int uncurved, int max) -> int {
        double time = static_cast<double>(uncurved) / max;
        time = 50.0 * std::pow(1920.0, time);
        return std::max(1, static_cast<int>(std::lround(time)));
      };
      fm_op.atk = curve_time(fm_op.atk, 31);
      fm_op.dec = fm_op.atk + curve_time(fm_op.dec, 31);
      fm_op.rls = curve_time(fm_op.rls, 15);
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

float AudioCore::WvTblSynthChannel::move_forward() {
  phase += freq / 3000.0;
  phase = std::fmod(phase, 16.0);
  if (noise) {
    return volume * (static_cast<float>(random.next() % 16) - 8.0f) / 8.0f;
  } else if (smooth) {
    int first = static_cast<int>(phase);
    int second = (first + 1) & 15;
    double split = phase - first;
    return volume *
           (split * wavetable[second] + (1.0 - split) * wavetable[first]);
  } else {
    return volume * (wavetable[static_cast<int>(phase)]);
  }
}

float AudioCore::FmSynthChannel::FmOperator::move_forward(
  float input, double base_freq) {
  using namespace EnvStage;
  if (env_stage != EnvStage::OFF) {
    ++time_from_key;
  }

  // handle env stage progression
  // reset env_level to what it should be once it reaches a stage just in case
  if (env_stage == ATK && time_from_key >= atk) {
    env_level = 1.0;
    env_stage = DEC;
  } else if (env_stage == DEC && time_from_key >= dec) {
    env_level = sst;
    env_stage = SST;
  } else if (env_stage == RLS && time_from_key >= rls) {
    env_stage = OFF;
    env_level = 0.0;
  }

  // handle key flip
  if (key_on && !last_key_on) {
    env_stage = ATK;
    time_from_key = 0;
    phase = 0.0;
  } else if (!key_on && last_key_on && env_stage != OFF) {
    env_stage = RLS;
    time_from_key = 0;
  }
  last_key_on = key_on;

  // move env_level forward.
  if (env_stage == ATK) {
    double time_left = static_cast<double>(atk - time_from_key);
    double increment_left = 1.0 - env_level;
    env_level += increment_left / time_left;
  } else if (env_stage == DEC) {
    double time_left = static_cast<double>(dec - time_from_key);
    double decrement_left = env_level - sst;
    env_level -= decrement_left / time_left;
  } else if (env_stage == RLS) {
    double time_left = static_cast<double>(rls - time_from_key);
    env_level -= env_level / time_left;
  }

  // advance phase in cycles. detune is in cents.
  constexpr double SAMPLE_RATE = 48000.0;
  double detuned_mult = freq_mult * std::pow(2.0, detune / 1200.0);
  phase += base_freq * detuned_mult / SAMPLE_RATE;
  // wrap phase [0, 1)
  phase -= std::floor(phase);

  // 2 pi radians * (phase + input)
  double wave = std::sin(2.0 * std::numbers::pi * (phase + input));
  return static_cast<float>(wave * volume * env_level);
}

float AudioCore::FmSynthChannel::move_forward() {

  // op1 is the first carrier, op4 gets feedback.
  auto& op1 = operators[0];
  auto& op2 = operators[1];
  auto& op3 = operators[2];
  auto& op4 = operators[3];

  // op4 self feedback. last stores op4's previous output.
  float o4 = op4.move_forward(static_cast<float>(last * feedback), freq);
  last = o4;

  // outputs from each op besides op4 (already declared)
  float o3 = 0.0f;
  float o2 = 0.0f;
  float o1 = 0.0f;

  switch (alg) {
  case 0: // 4 -> 3 -> 2 -> 1
    o3 = op3.move_forward(o4, freq);
    o2 = op2.move_forward(o3, freq);
    o1 = op1.move_forward(o2, freq);
    return static_cast<float>(o1 * volume);

  case 1: // 4 -> 2, 3 -> 2, 2 -> 1
    o3 = op3.move_forward(0.0f, freq);
    o2 = op2.move_forward(static_cast<float>(o4 + o3), freq);
    o1 = op1.move_forward(o2, freq);
    return static_cast<float>(o1 * volume);

  case 2: // 4 -> 1, 3 -> 2 -> 1
    o3 = op3.move_forward(0.0f, freq);
    o2 = op2.move_forward(o3, freq);
    o1 = op1.move_forward(static_cast<float>(o2 + o4), freq);
    return static_cast<float>(o1 * volume);

  case 3: // 4 -> 3 -> 1, 2 -> 1
    o3 = op3.move_forward(o4, freq);
    o2 = op2.move_forward(0.0f, freq);
    o1 = op1.move_forward(static_cast<float>(o2 + o3), freq);
    return static_cast<float>(o1 * volume);

  case 4: // 4 -> 1, 3 -> 2, 1 and 2 are carriers
    o3 = op3.move_forward(0.0f, freq);
    o2 = op2.move_forward(o3, freq);
    o1 = op1.move_forward(o4, freq);
    return static_cast<float>((o1 + o2) * volume);

  case 5: // 4 -> all, all but 4 are carriers
    o3 = op3.move_forward(o4, freq);
    o2 = op2.move_forward(o4, freq);
    o1 = op1.move_forward(o4, freq);
    return static_cast<float>((o1 + o2 + o3) * volume);

  case 6: // 4 -> 1, all but 4 are carriers
    o3 = op3.move_forward(0.0f, freq);
    o2 = op2.move_forward(0.0f, freq);
    o1 = op1.move_forward(o4, freq);
    return static_cast<float>((o1 + o2 + o3) * volume);

  default: // its all carriers? always has been.
    o3 = op3.move_forward(0.0f, freq);
    o2 = op2.move_forward(0.0f, freq);
    o1 = op1.move_forward(0.0f, freq);
    return static_cast<float>((o1 + o2 + o3 + o4) * volume);
  }
}

void AudioCore::run() {
  using steady = std::chrono::steady_clock;

  // NOTE:
  // this adds latency on purpose.
  // reason:
  // audio is being computed every 1/240s for each audio frame.
  // each audio frame takes 1/240s to play.
  // if audio frame finishes playing BEFORE next audio frame is computed, sudden
  // momentary silence (bad).
  // to fix this, add latency at the start so that there is some "leeway".
  // this adds 25ms latency ((6 / 240) seconds).
  buf.fill(0.0f);
  for (int i = 0; i < 6; ++i) {
    SDL_PutAudioStreamData(
      audio_stream.get(),
      buf.data(),
      static_cast<int>(buf.size() * sizeof(float)));
  }

  auto next_tick = steady::now();
  constexpr auto tick_len = std::chrono::duration_cast<steady::duration>(
    std::chrono::duration<double>(1.0 / 240.0));

  while (emu.clock) {
    read_emu();
    decode();
    for (int i = 0; i < 200; ++i) {
      float frame = 0.0f;

      for (auto& channel : wvtbl_synth) {
        frame += channel.move_forward();
      }
      for (auto& channel : fm_synth) {
        frame += channel.move_forward();
      }

      frame /= 4.0f;
      frame = std::clamp(frame, -1.0f, 1.0f);

      buf[i] = frame;
    }

    SDL_PutAudioStreamData(
      audio_stream.get(),
      buf.data(),
      static_cast<int>(buf.size() * sizeof(float)));

    next_tick += tick_len;
    std::this_thread::sleep_until(next_tick);
  }
}
