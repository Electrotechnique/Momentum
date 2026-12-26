// The waves of the "Harmonic" oscillator waveform, one chosen per oscillator in each patch.
//
// Each is a single cycle stored as 8 tables, one per octave of pitch. A table has only the
// harmonics that fit below the sample rate in its octave, so high notes don't alias (a single
// table did). The low ones are longer, as the gaps between samples are also heard as aliasing.
// No Arduino code here, so it can be tested on a PC.
#ifndef MOMENTUM_HARMONIC_WAVES_H
#define MOMENTUM_HARMONIC_WAVES_H

#include <stdint.h>
#ifdef ARDUINO
#include <avr/pgmspace.h>
#else
#define PROGMEM
#endif

// Table sizes, and where each starts: must match tools/make_harmonic_waves.py
#define HARMONIC_LEVELS 8
const uint8_t HARMONIC_LEVEL_BITS[HARMONIC_LEVELS] = {10, 10, 10, 9, 8, 8, 8, 8};
const uint16_t HARMONIC_LEVEL_START[HARMONIC_LEVELS] = {0, 1024, 2048, 3072, 3584, 3840, 4096, 4352};
#define HARMONIC_WAVE_SIZE 4608 // samples in all the tables of a wave
#define HARMONIC_DRAW_LEVEL 2   // the table drawn on the display

// Used by patches saved before the wave could be chosen: the original fixed waves
#define HARMONIC_WAVE_DEFAULT_A 0
#define HARMONIC_WAVE_DEFAULT_B 1

extern const uint8_t HARMONIC_WAVE_COUNT;
extern const char *const HARMONIC_WAVE_NAMES[];
extern const int16_t HARMONIC_WAVE_PEAKS[];
extern const int16_t PROGMEM HARMONIC_WAVES[][HARMONIC_WAVE_SIZE];

// The table for a phase step per sample: 0 below 86Hz, then one for each octave
inline uint8_t harmonicLevel(uint32_t inc)
{
  uint8_t level = 0;
  for (inc >>= 23; inc != 0 && level < HARMONIC_LEVELS - 1; inc >>= 1)
    level++;
  return level;
}

// Value at a phase, between the two nearest samples. table and bits are those of the level.
inline int16_t harmonicSample(const int16_t *table, uint8_t bits, uint32_t phase)
{
  const uint32_t index = phase >> (32 - bits);
  const int32_t frac = (phase << bits) >> 16;
  const int32_t a = table[index];
  const int32_t b = table[(index + 1) & ((1u << bits) - 1)];
  return (a * (0x10000 - frac) + b * frac) >> 16;
}

// Value (-1..1) for drawing at phase 0..1
inline float harmonicDrawValue(uint8_t wave, float ph)
{
  const int16_t *table = HARMONIC_WAVES[wave] + HARMONIC_LEVEL_START[HARMONIC_DRAW_LEVEL];
  const uint32_t size = 1u << HARMONIC_LEVEL_BITS[HARMONIC_DRAW_LEVEL];
  return (float)table[(uint32_t)(ph * size) & (size - 1)] / HARMONIC_WAVE_PEAKS[wave];
}

#endif
