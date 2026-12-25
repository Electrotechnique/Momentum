#ifndef MOMENTUM_PINGPONG_DELAY_H
#define MOMENTUM_PINGPONG_DELAY_H

// Ping-pong delay, the signal processing only (no Arduino code, so it can be tested on a PC).
// AudioEffectDelayPingPong in effect_delay_pingpong.h is the audio library object.
//
// The echoes run at half the sample rate, which doubles the delay time the RAM gives: 96KB is
// 1.11s a side. The input is summed to mono, filtered and halved in rate, and the echoes are
// brought back to the full rate with the same half-band filter (flat to about 9kHz). The dry
// signal is not resampled. The filters add 0.7ms to the first echo only, not to each repeat.
//
//   input -> (+) -> tone -> line L -+-> left out
//             ^                     | x feedback
//             |                     v
//             +-- x feedback -+- line R <- tone
//                             +-> right out
//
// Every echo is the feedback amount quieter than the one before: left, right, left...
// Changes of delay time crossfade between two taps, so there are no clicks or pitch swoops.

#include <stdint.h>
#include <math.h>

class PingPongDelay
{
public:
  static constexpr uint32_t LINE_SIZE = 24576; // samples a side, at half rate
  static constexpr uint32_t XFADE = 662;       // 30ms, at half rate
  static constexpr uint32_t FADE_IN = 64;      // samples, when the lines start from empty

  // Two buffers of LINE_SIZE samples. They needn't be cleared: only what has been written is read.
  void init(int16_t *left, int16_t *right)
  {
    lineL = left;
    lineR = right;
    // Half-band low-pass: 31 taps, Kaiser window. Every other coefficient is 0, the centre 0.5
    const float beta = 5.0f;
    float sum = 0.0f;
    for (int i = 0; i < 8; i++)
    {
      const float n = 2 * i + 1;
      const float r = n / 16.0f;
      hb[i] = sinf((float)M_PI * n / 2.0f) / ((float)M_PI * n) * bessel(beta * sqrtf(1.0f - r * r)) / bessel(beta);
      sum += 2.0f * hb[i];
    }
    for (int i = 0; i < 8; i++)
      hb[i] *= 0.5f / sum; // Exactly unity gain at DC
    reset();
  }

  // Forget the echoes. Cheap: the lines aren't cleared.
  void reset()
  {
    filled = 0;
    writeIdx = 0;
    fade = 0;
    current = wantedDelay;
    lpL = lpR = 0.0f;
    pos = 0;
    for (int i = 0; i < 32; i++)
      decA[i] = decB[i] = upL[i] = upR[i] = 0.0f;
  }

  // Delay of one hop (left to right) in samples at the half rate
  void setDelay(uint32_t samples)
  {
    wantedDelay = samples < 1 ? 1 : (samples > LINE_SIZE ? LINE_SIZE : samples);
  }
  void setFeedback(float f) { feedback = f; } // 0.0 - 0.95
  void setTone(float k) { tone = k; }         // one-pole low-pass coefficient, 1.0 = open
  void setMix(float dry, float wet)
  {
    wantedDry = dry;
    wantedWet = wet;
  }
  // True once the wet signal has faded out completely
  bool silent() const { return wet == 0.0f && wantedWet == 0.0f && dry == wantedDry; }

  // In place, n even
  void process(int16_t *left, int16_t *right, int n)
  {
    const float dryStep = (wantedDry - dry) / n;
    const float wetStep = (wantedWet - wet) / n;
    const float fb = feedback;
    const float k = tone;
    for (int i = 0; i < n; i += 2)
    {
      const float x = decimate(0.5f * (left[i] + right[i]), 0.5f * (left[i + 1] + right[i + 1]));

      // Echoes
      float echoL, echoR;
      if (fade == 0 && wantedDelay != current)
      {
        next = wantedDelay;
        fade = XFADE;
      }
      if (fade > 0)
      {
        const float g = (float)fade / XFADE;
        echoL = read(lineL, current) * g + read(lineL, next) * (1.0f - g);
        echoR = read(lineR, current) * g + read(lineR, next) * (1.0f - g);
        if (--fade == 0)
          current = next;
      }
      else
      {
        echoL = read(lineL, current);
        echoR = read(lineR, current);
      }
      const float in = filled < FADE_IN ? x * filled / FADE_IN : x;
      lpL += k * (in + fb * echoR - lpL);
      lpR += k * (fb * echoL - lpR);
      // The conversion rounds towards zero, so echoes die away completely
      lineL[writeIdx] = (int16_t)softClip(lpL);
      lineR[writeIdx] = (int16_t)softClip(lpR);
      if (++writeIdx >= LINE_SIZE)
        writeIdx = 0;
      if (filled < LINE_SIZE)
        filled++;

      // Back to the full rate, and the mix
      float l0, l1, r0, r1;
      interpolate(upL, echoL, l0, l1);
      interpolate(upR, echoR, r0, r1);
      pos = (pos + 1) & 15;
      dry += dryStep;
      wet += wetStep;
      left[i] = saturate(left[i] * dry + l0 * wet);
      right[i] = saturate(right[i] * dry + r0 * wet);
      dry += dryStep;
      wet += wetStep;
      left[i + 1] = saturate(left[i + 1] * dry + l1 * wet);
      right[i + 1] = saturate(right[i + 1] * dry + r1 * wet);
    }
    dry = wantedDry; // No rounding error left over
    wet = wantedWet;
  }

private:
  int16_t *lineL = nullptr, *lineR = nullptr;
  uint32_t writeIdx = 0, filled = 0;
  uint32_t current = 1, next = 1, fade = 0;
  volatile uint32_t wantedDelay = 1;
  volatile float feedback = 0.0f, tone = 1.0f, wantedDry = 1.0f, wantedWet = 0.0f;
  float dry = 1.0f, wet = 0.0f;
  float lpL = 0.0f, lpR = 0.0f;
  // Filter histories of 16, each written twice so that the latest 16 are always contiguous
  float hb[8];
  float decA[32], decB[32], upL[32], upR[32];
  uint32_t pos = 0;

  static float bessel(float x) // I0
  {
    float sum = 1.0f, term = 1.0f;
    for (int i = 1; i < 20; i++)
    {
      term *= (x / (2.0f * i)) * (x / (2.0f * i));
      sum += term;
    }
    return sum;
  }

  inline float read(const int16_t *line, uint32_t delay) const
  {
    if (delay > filled)
      return 0.0f; // Not written yet
    return line[writeIdx >= delay ? writeIdx - delay : writeIdx + LINE_SIZE - delay];
  }

  static inline int16_t saturate(float v)
  {
    return v > 32767.0f ? 32767 : (v < -32768.0f ? -32768 : (int16_t)lrintf(v));
  }

  // Straight up to half scale, then bends smoothly towards full scale: long feedback
  // saturates rather than clips
  static inline float softClip(float v)
  {
    const float a = fabsf(v);
    if (a <= 16384.0f)
      return v;
    const float t = (a - 16384.0f) * (1.0f / 16383.0f);
    const float y = 16384.0f + 16383.0f * t / (1.0f + t);
    return v < 0.0f ? -y : y;
  }

  // The 16 outer taps of the half-band filter, h[0] the newest sample
  inline float outerTaps(const float *h) const
  {
    float acc = 0.0f;
    for (int i = 0; i < 8; i++)
      acc += hb[i] * (h[7 - i] + h[8 + i]);
    return acc;
  }

  inline void push(float *h, float v)
  {
    // Newest first: the write position moves down
    const uint32_t p = 15 - pos;
    h[p] = h[p + 16] = v;
  }

  inline float decimate(float first, float second)
  {
    push(decA, second);
    push(decB, first);
    const uint32_t p = 15 - pos;
    return outerTaps(decA + p) + 0.5f * decB[p + 7];
  }

  inline void interpolate(float *h, float v, float &first, float &second)
  {
    push(h, v);
    const uint32_t p = 15 - pos;
    first = 2.0f * outerTaps(h + p);
    second = h[p + 7];
  }
};

#endif
