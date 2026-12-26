// Development tools over USB serial, compiled only in the teensymm_dev environment
// (MOMENTUM_DEV_SERIAL), so the release firmware is unchanged. tools/dev_serial.py sends them:
//   'S'                      screenshot: "SCREEN320x240\n" then 320 x 240 RGB565 pixels,
//                            little endian (tools/dev_serial.py saves a PNG)
//   'P' and a byte           go to that page (State value)
//   'E', encoder, signed byte turn an encoder (0 TR, 1 BR, 2 TL, 3 BL, as ENC_*) that many steps
//   'U' and a byte           push that encoder
//   'N', note, velocity      play a note (velocity 0 releases it), as if from MIDI
//   'C', control, value      send a MIDI CC, as if from MIDI
//   'K'                      toggle keyboard mode, as holding Vol Up and Vol Down does
//   'R'                      toggle sequence recording, as holding the Length encoder does
//   'T'                      print the frame drawing times and audio CPU since the last 'T'
//   'X'                      toggle timing the drawing alone (the scheduler is stopped during it)
//   'A'                      start or stop the arpeggiator, as holding Button 2 does (from Main
//                            to start it, from an arp page to stop it)

#ifndef MOMENTUM_DEV_SERIAL_H
#define MOMENTUM_DEV_SERIAL_H
#ifdef MOMENTUM_DEV_SERIAL

FLASHMEM void devPrintTiming(const char *name, DevTiming &t)
{
  if (t.count == 0)
    Serial.printf("%s: no frames\n", name);
  else
    Serial.printf("%s: %lu frames, min %lu us, mean %lu us, max %lu us\n", name, t.count, t.min, t.sum / t.count, t.max);
  t = DevTiming();
}

FLASHMEM void devSendScreen()
{
  uint16_t *fb = tft.getFrameBuffer();
  if (!fb)
    return;
  LockGuard lock(displayLock); // Not while a frame is being drawn
  Serial.print("SCREEN320x240\n");
  // In pieces, each once there's room for it: Teensy drops what doesn't fit when the PC is slow
  const uint8_t *p = (const uint8_t *)fb;
  uint32_t left = 320 * 240 * 2;
  elapsedMillis waited;
  while (left > 0 && waited < 3000)
  {
    uint32_t n = min(left, (uint32_t)Serial.availableForWrite());
    if (n == 0)
    {
      yield();
      continue;
    }
    n = min(n, (uint32_t)512);
    Serial.write(p, n);
    p += n;
    left -= n;
    waited = 0;
  }
  Serial.flush();
}

FLASHMEM void serviceDevSerial()
{
  if (!Serial.available())
    return;
  int cmd = Serial.read();
  if (cmd == 'P' || cmd == 'E' || cmd == 'U' || cmd == 'N' || cmd == 'C')
  {
    uint8_t arg[2] = {0, 0};
    uint8_t need = (cmd == 'E' || cmd == 'N' || cmd == 'C') ? 2 : 1;
    elapsedMillis waited;
    for (uint8_t i = 0; i < need && waited < 200;)
      if (Serial.available())
        arg[i++] = Serial.read();
    if (cmd == 'P')
    {
      state = (State)arg[0];
      setEncodersState(state);
    }
    else if (cmd == 'N')
    {
      const byte ch = midiChannel == MIDI_CHANNEL_OMNI ? 1 : midiChannel;
      if (arg[1] > 0)
        myNoteOn(ch, arg[0] & 127, arg[1] & 127);
      else
        myNoteOff(ch, arg[0] & 127, 0);
    }
    else if (cmd == 'C')
      myControlChange(midiChannel, arg[0] & 127, arg[1] & 127);
    else if (arg[0] < 4 && cmd == 'E')
      encoderCallback(arg[0] + 4, 0, (int8_t)arg[1]);
    else if (arg[0] < 4)
      encoderButtonCallback(arg[0] + 4, HIGH);
    return;
  }
  if (cmd == 'R')
  {
    currentSequence.recording = !currentSequence.recording;
    return;
  }
  if (cmd == 'A')
  {
    buttonCallback(BUTTON_2, HELD);
    Serial.printf("ARP %s\n", arpRunning ? "on" : "off");
    return;
  }
  if (cmd == 'K')
  {
    keyboardActive = !keyboardActive;
    setEncodersState(state);
    return;
  }
  if (cmd == 'T')
  {
    Serial.printf("TIMING state %d\n", (int)state);
    {
      LockGuard lock(displayLock);
      devPrintTiming("render", devRender);
      devPrintTiming("scope", devScope);
      devPrintTiming("flush", devFlush);
    }
    Serial.printf("audio CPU %.1f%% max %.1f%%\n", AudioProcessorUsage(), AudioProcessorUsageMax());
    AudioProcessorUsageMaxReset();
    Serial.println("END");
    return;
  }
  if (cmd == 'V')
  {
    // Encoder values and counters, TR BR TL BL
    Serial.printf("VALUES %d %d %d %d COUNTERS %d %d %d %d\n", encMap[0].Value, encMap[1].Value, encMap[2].Value,
                  encMap[3].Value, encMap[0].Counter, encMap[1].Counter, encMap[2].Counter, encMap[3].Counter);
    Serial.printf("SETTING %d %s\n", settings::current_index(), settings::current_setting_value());
    return;
  }
  if (cmd == 'X')
  {
    devExclusive = !devExclusive;
    Serial.printf("exclusive timing %s\n", devExclusive ? "on" : "off");
    return;
  }
  if (cmd == 'S')
    devSendScreen();
}

#endif
#endif
