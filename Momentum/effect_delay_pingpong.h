#ifndef effect_delay_pingpong_h_
#define effect_delay_pingpong_h_

// Stereo ping-pong delay, in series between the ensemble and the reverb. The signal processing
// is in pingpong_delay.h. The delay lines are malloc'd (RAM2), 96KB. Bypassed at zero mix.

#include <Arduino.h>
#include "AudioStream.h"
#include "pingpong_delay.h"

#define DELAY_HALF_RATE (AUDIO_SAMPLE_RATE_EXACT / 2.0f)
#define DELAY_MAX_MS (PingPongDelay::MAX_DELAY * 1000.0f / DELAY_HALF_RATE) // 1108ms
#define DELAY_MOD_HZ 0.7f

class AudioEffectDelayPingPong : public AudioStream
{
public:
  AudioEffectDelayPingPong() : AudioStream(2, inputQueueArray)
  {
    int16_t *left = (int16_t *)malloc(PingPongDelay::LINE_SIZE * sizeof(int16_t));
    int16_t *right = (int16_t *)malloc(PingPongDelay::LINE_SIZE * sizeof(int16_t));
    if (left && right)
    {
      core.init(left, right);
      core.setModRate(DELAY_MOD_HZ / DELAY_HALF_RATE);
      initialized = true;
    }
    else
    {
      free(left);
      free(right);
    }
  }

  // Time from one echo to the next (left to right)
  void time(float ms) { core.setDelay((uint32_t)(ms * DELAY_HALF_RATE / 1000.0f + 0.5f)); }
  // Level of each echo compared with the one before, 0.0 - 0.99
  void feedback(float f) { core.setFeedback(constrain(f, 0.0f, 0.99f)); }
  // Low-pass on every echo, in Hz. 10kHz and up is open.
  void tone(float hz) { core.setTone(hz >= 10000.0f ? 1.0f : 1.0f - expf(-TWO_PI * hz / DELAY_HALF_RATE)); }
  // High-pass on every echo, in Hz. 0 is off.
  void lowCut(float hz) { core.setLowCut(hz <= 0.0f ? 0.0f : 1.0f - expf(-TWO_PI * hz / DELAY_HALF_RATE)); }
  // Slow movement of the delay time, 0.0 - 1.0 (+/-3ms)
  void modulation(float m) { core.setModDepth(m * PingPongDelay::MAX_MOD); }
  // 0.0 mono - 1.0 full ping-pong
  void width(float w) { core.setWidth(constrain(w, 0.0f, 1.0f)); }
  // Silence the echoes
  void clear() { core.clear(); }
  // 0.0 dry - 1.0 wet
  void mix(float m)
  {
    m = constrain(m, 0.0f, 1.0f);
    core.setMix(1.0f - m, m);
  }

  virtual void update()
  {
    audio_block_t *left = receiveWritable(0);
    audio_block_t *right = receiveWritable(1);
    if (!initialized || core.silent())
    {
      if (running)
      {
        core.reset(); // So old echoes don't come back when the mix is turned up again
        running = false;
      }
      pass(left, 0);
      pass(right, 1);
      return;
    }
    running = true;
    // Missing input is silence: the echoes carry on
    if (!left)
      left = silentBlock();
    if (!right)
      right = silentBlock();
    if (left && right)
      core.process(left->data, right->data, AUDIO_BLOCK_SAMPLES);
    pass(left, 0);
    pass(right, 1);
  }

private:
  audio_block_t *inputQueueArray[2];
  PingPongDelay core;
  bool initialized = false;
  bool running = false;

  void pass(audio_block_t *block, uint8_t channel)
  {
    if (!block)
      return;
    transmit(block, channel);
    release(block);
  }

  audio_block_t *silentBlock()
  {
    audio_block_t *block = allocate();
    if (block)
      memset(block->data, 0, sizeof(block->data));
    return block;
  }
};

#endif
