#ifndef MOMENTUM_REVERB_PREDELAY_H
#define MOMENTUM_REVERB_PREDELAY_H

// Pre-delay of the reverb: a short delay on one input channel. Changes of time crossfade
// between two taps. No Arduino code, so it can be tested on a PC.

#include <stdint.h>

class ReverbPreDelay
{
public:
  static constexpr uint32_t SIZE = 4480;  // 101ms at 44.1kHz
  static constexpr uint32_t XFADE = 1024; // 23ms

  void init(int16_t *buffer) { line = buffer; }
  void reset()
  {
    filled = 0;
    idx = 0;
    fade = 0;
    current = wanted;
  }
  void set(uint32_t samples) { wanted = samples >= SIZE ? SIZE - 1 : samples; }
  inline int16_t process(int16_t in)
  {
    line[idx] = in;
    if (filled < SIZE)
      filled++;
    if (fade == 0 && wanted != current)
    {
      next = wanted;
      fade = XFADE;
    }
    int16_t out = read(current);
    if (fade > 0)
    {
      out = (int16_t)((read(current) * (int32_t)fade + read(next) * (int32_t)(XFADE - fade)) / (int32_t)XFADE);
      if (--fade == 0)
        current = next;
    }
    if (++idx >= SIZE)
      idx = 0;
    return out;
  }

private:
  int16_t *line = nullptr;
  uint32_t idx = 0, filled = 0, current = 0, next = 0, fade = 0;
  volatile uint32_t wanted = 0;

  inline int32_t read(uint32_t delay) const
  {
    if (delay >= filled)
      return 0; // Not written yet
    return line[idx >= delay ? idx - delay : idx + SIZE - delay];
  }
};

#endif
