#include "emulator.hpp"

// undo the conversion done by Emu::rgb565_to_u32, so display reads hand back a
// normal 16 bit RGB565 color
static uint16_t rgb565_from_u32(uint32_t color) {
  const uint32_t red = (color >> 24) & 0xff;
  const uint32_t green = (color >> 16) & 0xff;
  const uint32_t blue = (color >> 8) & 0xff;
  return static_cast<uint16_t>(
    ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3));
}

void Emu::load(uint16_t& reg, uint16_t addr) {
  // reading the random location gives a fresh number instead of stale memory
  if (addr == MemPositions::Rand) {
    reg = random.next();
    return;
  }

  // get display loads from the disp buffer rather than memory
  if (addr >= 0xb000) {
    constexpr uint32_t DISP_BANK_PIXELS = 320 * 64;
    // display addresses are the bitwise not of the in-bank offset. the cast
    // keeps the result in 0..20479 instead of a negative promoted int.
    const uint16_t offset = static_cast<uint16_t>(~addr);
    const uint32_t index =
      memory[MemPositions::DispBswitch] * DISP_BANK_PIXELS + offset;
    reg = index < DISP_SIZE ? rgb565_from_u32(disp_buffer[index]) : 0;
    return;
  }

  reg = memory[addr];
}

void Emu::store(uint16_t value, uint16_t addr) {

  // readonly
  if (addr <= 0x000f) {
    return;
  }
  if (addr >= 0x0080 && addr <= 0x0400) {
    return;
  }
  if (addr >= 0x4800 && addr <= 0x67ff) {
    return;
  }

  // bank switching
  if (addr == MemPositions::CartBswitch) {
    cart_bswitch(value);
    return;
  }
  if (addr == MemPositions::FontBswitch) {
    font_bswitch(value);
    return;
  }

  if (addr >= 0xb000) {
    constexpr uint32_t DISP_BANK_PIXELS = 320 * 64;
    const uint16_t offset = static_cast<uint16_t>(~addr);
    const uint32_t index =
      memory[MemPositions::DispBswitch] * DISP_BANK_PIXELS + offset;
    if (index < DISP_SIZE) {
      disp_buffer[index] = rgb565_to_u32(value);
    }
    return;
  }

  if (addr == MemPositions::SfxTrigger) {
    sfx_written = true;
  }

  memory[addr] = value;
}
