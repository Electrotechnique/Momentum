// Shared drawing for the redesigned pages: colours, the encoder corners, the header band
// (status chips, title, page pips, voice dots), the graphic panel, and line and fill helpers.
// Included from Display.h, after tft, encTriColour and colourPriority.
//
// Screen grid (320x240):
//   corners   label/value/bar at the top (y 2-42) and bottom (y 194-238)
//   header    y 49-60: chips (left), title and page pips (centre), voice dots (right)
//   panel     x 4-316, y 64-190
//
// Colour rule: each graphic element uses the colour of the encoder that changes it
// (TL white, TR light blue, BL orange, BR yellow, as encTriColour).
//
// Fonts: the ILI9341_t3n Arial fonts are named by cap height, so Arial_14 is the mockups'
// 20px value. Corner labels are Arial_13_Bold, 1.6 times the mockups' label size.

#ifndef MOMENTUM_DISPLAY_STYLE_H
#define MOMENTUM_DISPLAY_STYLE_H

// Colours (RGB565)
#define UI_BG 0x0000
#define UI_PANEL 0x0862 // #0A0D11
#define UI_EDGE 0x1905  // #1C232C
#define UI_GRID 0x10E4  // #161C23
#define UI_TRACK 0x4AAC // #4E5761: unlit pips, bar segments, bar tracks and voice dots
#define UI_DIM 0x7C32   // #7C8691
#define UI_TITLE 0xADB8 // #AEB7C1
#define UI_VALUE 0xF79E // #F2F2F2
#define UI_PIP_ON 0xCE9B // #C8D0D8
#define UI_VOICE_ON 0x4E94 // #4FD1A5
#define UI_SEQ_RED 0xC125  // #C0262D
#define UI_NEUTRAL_FILL 0x18E4 // #1B1F25
#define UI_CAPTION 0xBDD7      // #BBBBBB
#define UI_GHOST 0x5ACB        // #5A5A5A

#define ENC_TL_COLOUR ILI9341_WHITE
#define ENC_TR_COLOUR ILI9341_LIGHTBLUE
#define ENC_BL_COLOUR ILI9341_ORANGE
#define ENC_BR_COLOUR ILI9341_YELLOW
#define ENC_TL_TINT 0x39C7 // #3A3A3A
#define ENC_TR_TINT 0x1928 // #1C2540
#define ENC_BL_TINT 0x3940 // #3F2900
#define ENC_BL_FILL 0x28E0 // #2A1C00, fills under waveforms
#define ENC_BR_TINT 0x39C0 // #3A3A00

// Panel
#define PANEL_X 4
#define PANEL_Y 64
#define PANEL_W 312
#define PANEL_H 126

// Corner value bars
#define CORNER_BAR_W 120
#define CORNER_BAR_H 3

enum TextAlign : uint8_t
{
  ALIGN_LEFT,
  ALIGN_CENTRE,
  ALIGN_RIGHT
};

// ---------- Text ----------

// Draws text with its cap top at y. x is the left edge, centre or right edge.
FLASHMEM int16_t uiText(const char *s, int16_t x, int16_t y, const ILI9341_t3_font_t &font, uint16_t colour, TextAlign align = ALIGN_LEFT)
{
  tft.setFont(font);
  tft.setTextColor(colour);
  int16_t w = tft.strPixelLen(s);
  if (align == ALIGN_CENTRE)
    x -= w / 2;
  else if (align == ALIGN_RIGHT)
    x -= w;
  tft.setCursor(x, y);
  tft.print(s);
  return w;
}

FLASHMEM int16_t uiText(const String &s, int16_t x, int16_t y, const ILI9341_t3_font_t &font, uint16_t colour, TextAlign align = ALIGN_LEFT)
{
  return uiText(s.c_str(), x, y, font, colour, align);
}

// Width of text drawn a character at a time with extra spacing
FLASHMEM int16_t uiSpacedWidth(const char *s, int8_t spacing)
{
  size_t n = strlen(s);
  return tft.strPixelLen(s) + (n > 1 ? spacing * (int16_t)(n - 1) : 0);
}

// Letter-spaced text, left aligned, cap top at y. Set the font first.
FLASHMEM void uiSpacedText(const char *s, int16_t x, int16_t y, uint16_t colour, int8_t spacing)
{
  tft.setTextColor(colour);
  tft.setCursor(x, y);
  for (; *s; s++)
  {
    tft.drawFontChar(*s);
    tft.setCursor(tft.getCursorX() + spacing, y);
  }
}

// Status chip: bold text on a filled rounded rect, 11px high. Returns its width.
FLASHMEM int16_t uiChip(int16_t x, int16_t y, const char *s, uint16_t fg, uint16_t bg)
{
  tft.setFont(Arial_8_Bold);
  int16_t w = tft.strPixelLen(s) + 6;
  tft.fillRoundRect(x, y, w, 11, 2, bg);
  tft.setTextColor(fg);
  tft.setCursor(x + 3, y + 2);
  tft.print(s);
  return w;
}

// ---------- Lines and fills ----------

// 2px line: drawn twice, 1px apart (in y for shallow lines, in x for steep ones)
FLASHMEM void uiThickLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t colour)
{
  tft.drawLine(x0, y0, x1, y1, colour);
  if (abs(x1 - x0) >= abs(y1 - y0))
    tft.drawLine(x0, y0 + 1, x1, y1 + 1, colour);
  else
    tft.drawLine(x0 + 1, y0, x1 + 1, y1, colour);
}

// Joins the points (x0 + i, ys[i]) for i = 0..n-1, one point per column: each column is a
// vertical span from the previous point to this one. Thick: 2px, the span is a pixel taller
// where the curve is shallow and a pixel wider where it is steep.
FLASHMEM void uiCurve(int16_t x0, const int16_t *ys, uint16_t n, uint16_t colour, bool thick)
{
  for (uint16_t i = 0; i < n; i++)
  {
    int16_t lo = ys[i], hi = ys[i];
    if (i > 0)
    {
      lo = min(lo, ys[i - 1]);
      hi = max(hi, ys[i - 1]);
    }
    if (!thick)
      tft.drawFastVLine(x0 + i, lo, hi - lo + 1, colour);
    else if (hi - lo <= 1)
      tft.drawFastVLine(x0 + i, lo, hi - lo + 2, colour);
    else
      tft.fillRect(x0 + i, lo, 2, hi - lo + 1, colour);
  }
}

// Fills each column between the curve and the base line
FLASHMEM void uiAreaFill(int16_t x0, const int16_t *ys, uint16_t n, int16_t base, uint16_t colour)
{
  for (uint16_t i = 0; i < n; i++)
  {
    int16_t y = ys[i];
    if (y < base)
      tft.drawFastVLine(x0 + i, y, base - y + 1, colour);
    else if (y > base)
      tft.drawFastVLine(x0 + i, base, y - base + 1, colour);
  }
}

// ---------- Corners ----------

enum class BarStyle : uint8_t
{
  None,
  Continuous,
  Steps,
  Bipolar
};

typedef struct
{
  BarStyle style;
  uint8_t steps; // Steps: number of segments
  uint8_t index; // Steps: the lit segment
  float frac;    // Continuous 0-1, bipolar -1-1
} BarSpec;

// Segment of a value on a waveform encoder, from the value ranges in getWaveformA/B and getLFOWaveform
FLASHMEM uint8_t stepIndex(uint8_t value, const uint8_t *starts, uint8_t n)
{
  uint8_t i = 0;
  while (i + 1 < n && value >= starts[i + 1])
    i++;
  return i;
}

// How a corner's value bar is drawn, from its parameter
FLASHMEM BarSpec cornerBarSpec(const EncoderMappingStruct &e)
{
  static const uint8_t OSC_WAVE_STARTS[8] = {0, 7, 23, 40, 60, 80, 100, 120};
  static const uint8_t LFO_WAVE_STARTS[6] = {0, 8, 30, 63, 92, 111};
  BarSpec b = {BarStyle::None, 0, 0, 0.0f};
  // Value-less corners (Bank, Patch, Back, Cancel, Save...) show their label only
  if (e.Range == 0 || !e.ShowValue)
    return b;
  switch (e.Parameter)
  {
  case CCpitchA:
  case CCpitchB:
    b.style = BarStyle::Bipolar;
    b.frac = PITCH[e.Value & 127] / 24.0f;
    return b;
  case CCfilterenv:
  case CCpitchenv:
  case CCnoiseLevel:
    b.style = BarStyle::Bipolar;
    b.frac = LINEARCENTREZERO[e.Value & 127];
    return b;
  case CCoscwaveformA:
  case CCoscwaveformB:
    b.style = BarStyle::Steps;
    b.steps = 8;
    b.index = stepIndex(e.Value, OSC_WAVE_STARTS, 8);
    return b;
  case CCoscLfoWaveform:
  case CCfilterlfowaveform:
    b.style = BarStyle::Steps;
    b.steps = 6;
    b.index = stepIndex(e.Value, LFO_WAVE_STARTS, 6);
    return b;
  default:
    break;
  }
  if (e.Range <= 11)
  {
    b.style = BarStyle::Steps;
    b.steps = e.Range + 1;
    b.index = min(e.Value, e.Range);
    return b;
  }
  b.style = BarStyle::Continuous;
  b.frac = min(1.0f, (float)e.Value / e.Range);
  return b;
}

FLASHMEM void renderCornerBar(const EncoderMappingStruct &e, int16_t x0, int16_t y, uint16_t colour)
{
  BarSpec b = cornerBarSpec(e);
  switch (b.style)
  {
  case BarStyle::None:
    return;
  case BarStyle::Continuous:
  {
    int16_t w = (int16_t)(CORNER_BAR_W * b.frac + 0.5f);
    tft.fillRect(x0, y, CORNER_BAR_W, CORNER_BAR_H, UI_TRACK);
    if (w > 0)
      tft.fillRect(x0, y, w, CORNER_BAR_H, colour);
    return;
  }
  case BarStyle::Bipolar:
  {
    const int16_t mid = x0 + CORNER_BAR_W / 2;
    int16_t w = (int16_t)(CORNER_BAR_W / 2 * fabsf(b.frac) + 0.5f);
    tft.fillRect(x0, y, CORNER_BAR_W, CORNER_BAR_H, UI_TRACK);
    if (w > 0)
      tft.fillRect(b.frac >= 0 ? mid : mid - w, y, w, CORNER_BAR_H, colour);
    tft.fillRect(mid - 1, y - 2, 2, 7, UI_DIM);
    return;
  }
  case BarStyle::Steps:
  {
    const int16_t gap = 2;
    const int16_t span = CORNER_BAR_W + gap; // n segments and n-1 gaps fill the bar
    for (uint8_t i = 0; i < b.steps; i++)
    {
      int16_t sx = x0 + (i * span) / b.steps;
      int16_t ex = x0 + ((i + 1) * span) / b.steps - gap;
      tft.fillRect(sx, y, max(1, ex - sx), CORNER_BAR_H, i == b.index ? colour : UI_TRACK);
    }
    return;
  }
  }
}

// One corner: triangle, label (encoder colour), value and value bar
FLASHMEM void renderCorner(uint8_t enc, const ILI9341_t3_font_t &labelFont)
{
  const EncoderMappingStruct &e = encMap[enc];
  if (!e.active)
    return;
  const uint16_t colour = encTriColour[enc];
  const bool top = enc == ENC_TL || enc == ENC_TR;
  const bool left = enc == ENC_TL || enc == ENC_BL;
  switch (enc)
  {
  case ENC_TL:
    tft.fillTriangle(0, 0, 11, 0, 0, 11, colour);
    break;
  case ENC_TR:
    tft.fillTriangle(319, 0, 308, 0, 319, 11, colour);
    break;
  case ENC_BL:
    tft.fillTriangle(0, 239, 11, 239, 0, 228, colour);
    break;
  default:
    tft.fillTriangle(319, 239, 308, 239, 319, 228, colour);
    break;
  }
  // Label 13px caps (the descenders of the bottom labels still fit above y=240), value 14px
  const int16_t labelY = top ? 2 : 223;
  const int16_t valueY = top ? 20 : 199;
  const int16_t barY = top ? 40 : 194;
  uiText(e.ParameterStr, left ? 14 : 306, labelY, labelFont, colour, left ? ALIGN_LEFT : ALIGN_RIGHT);
  if (e.ShowValue)
    uiText(e.ValueStr, left ? 4 : 316, valueY, Arial_14, UI_VALUE, left ? ALIGN_LEFT : ALIGN_RIGHT);
  renderCornerBar(e, left ? 4 : 196, barY, colour);
}

// Label font for a row of two corners: 13px bold, or smaller when the two labels would
// meet in the middle (such as Reverb Damping and Reverb Bass Cut)
FLASHMEM const ILI9341_t3_font_t &cornerLabelFont(uint8_t left, uint8_t right)
{
  static const ILI9341_t3_font_t *const FONTS[3] = {&Arial_13_Bold, &Arial_12_Bold, &Arial_11_Bold};
  const int16_t space = 306 - 14 - 10; // between the label edges, less a 10px gap
  for (uint8_t i = 0; i < 2; i++)
  {
    tft.setFont(*FONTS[i]);
    int16_t w = 0;
    if (encMap[left].active)
      w += tft.strPixelLen(encMap[left].ParameterStr.c_str());
    if (encMap[right].active)
      w += tft.strPixelLen(encMap[right].ParameterStr.c_str());
    if (w <= space)
      return *FONTS[i];
  }
  return *FONTS[2];
}

FLASHMEM void renderCorners()
{
  const ILI9341_t3_font_t &topFont = cornerLabelFont(ENC_TL, ENC_TR);
  const ILI9341_t3_font_t &bottomFont = cornerLabelFont(ENC_BL, ENC_BR);
  renderCorner(ENC_TL, topFont);
  renderCorner(ENC_TR, topFont);
  renderCorner(ENC_BL, bottomFont);
  renderCorner(ENC_BR, bottomFont);
}

// ---------- Header band ----------

// 12 voice dots, 4x4 on a 6px pitch. In multi-timbral performances a sounding voice takes
// its group's colour.
FLASHMEM void renderVoiceDots(int16_t x0, int16_t y)
{
  const bool multi = groupvec.size() > 1;
  size_t i = 0;
  for (size_t group = 0; group < groupvec.size(); group++)
  {
    for (size_t voice = 0; voice < groupvec[group]->size() && i < (size_t)global.maxVoices(); voice++, i++)
    {
      uint16_t c = UI_TRACK;
      if ((*groupvec[group])[voice]->on())
        c = multi ? colourPriority[(group + 1) % 5] : UI_VOICE_ON;
      tft.fillRect(x0 + i * 6, y, 4, 4, c);
    }
  }
  for (; i < (size_t)global.maxVoices(); i++)
    tft.fillRect(x0 + i * 6, y, 4, 4, UI_TRACK);
}

// Status chips, left to right from x. Returns the x after the last one.
FLASHMEM int16_t renderStatusChips(int16_t x, int16_t y, bool perf)
{
  if (perf)
    x += uiChip(x, y, "PER", ILI9341_BLACK, ILI9341_PINK) + 3;
  if (arpRunning)
    x += uiChip(x, y, "ARP", ILI9341_BLACK, ENC_TR_COLOUR) + 3;
  if (currentSequence.running)
    x += uiChip(x, y, "SEQ", ILI9341_WHITE, UI_SEQ_RED) + 3;
  if (keyboardActive)
    x += uiChip(x, y, "KEY", ILI9341_BLACK, UI_PIP_ON) + 3;
  if (MIDIClkSignal)
    x += uiChip(x, y, "CLK", ILI9341_BLACK, UI_VOICE_ON) + 3;
  return x;
}

// Header band: chips (left), title with page pips (centred on x=160), voice dots (right).
// pages < 2 draws no pips.
FLASHMEM void renderHeader(const char *title, uint8_t pages, uint8_t current, bool perf = false)
{
  const int8_t spacing = 1;
  renderStatusChips(4, 50, perf);
  tft.setFont(Arial_8_Bold);
  const int16_t titleW = uiSpacedWidth(title, spacing);
  const int16_t pipsW = pages > 1 ? 7 + pages * 10 - 3 : 0;
  const int16_t x = 160 - (titleW + pipsW) / 2;
  uiSpacedText(title, x, 51, UI_TITLE, spacing);
  if (pages > 1)
  {
    const int16_t px = x + titleW + 7;
    for (uint8_t i = 0; i < pages; i++)
      tft.fillRect(px + i * 10, 53, 7, 4, i + 1 == current ? UI_PIP_ON : UI_TRACK);
  }
  renderVoiceDots(245, 53);
}

// ---------- Panel ----------

FLASHMEM void renderPanel()
{
  tft.fillRoundRect(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, 5, UI_PANEL);
  tft.drawRoundRect(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, 5, UI_EDGE);
}

// Clears the screen and draws the header band and an empty panel. Every pixel is written
// once: the background around the panel, then the panel.
FLASHMEM void renderEditFrame(const char *title, uint8_t pages, uint8_t current, bool perf = false)
{
  const int16_t r = 5; // panel corner radius: fillRoundRect leaves the box's corners as they were
  tft.fillRect(0, 0, 320, PANEL_Y, UI_BG);
  tft.fillRect(0, PANEL_Y + PANEL_H, 320, 240 - PANEL_Y - PANEL_H, UI_BG);
  tft.fillRect(0, PANEL_Y, PANEL_X, PANEL_H, UI_BG);
  tft.fillRect(PANEL_X + PANEL_W, PANEL_Y, 320 - PANEL_X - PANEL_W, PANEL_H, UI_BG);
  tft.fillRect(PANEL_X, PANEL_Y, r, r, UI_BG);
  tft.fillRect(PANEL_X + PANEL_W - r, PANEL_Y, r, r, UI_BG);
  tft.fillRect(PANEL_X, PANEL_Y + PANEL_H - r, r, r, UI_BG);
  tft.fillRect(PANEL_X + PANEL_W - r, PANEL_Y + PANEL_H - r, r, r, UI_BG);
  renderHeader(title, pages, current, perf);
  renderPanel();
}

// ---------- Oscillator 1 / 2 page ----------
// Two cycles of the waveform (BL, orange) filled to the centre line, a thin grey copy shifted
// by the detune (TL), a pitch ruler -24..+24 semitones with a light blue pointer (TR), and the
// level as a yellow bar (BR).

#define OSCW_X0 14  // waveform columns x 14..232
#define OSCW_N 219
#define OSCW_MID 122 // centre line
#define OSCW_AMP 40
#define OSCW_CYCLE 109 // pixels per cycle
#define OSCW_PHASE 14  // start part way into the cycle, as the mockup

// Waveform value (-1..1, positive up) at phase 0..1. pw is the pulse width (-1..1).
FLASHMEM float oscWaveValue(uint32_t wave, float ph, float pw)
{
  static const float SH_STEPS[8] = {0.55f, -0.35f, 0.9f, -0.8f, 0.15f, -0.55f, 0.75f, -0.1f};
  const float duty = constrain(0.5f + 0.5f * pw, 0.03f, 0.97f);
  switch (wave)
  {
  case WAVEFORM_SILENT:
    return 0.0f;
  case WAVEFORM_SINE:
    return sinf(TWO_PI * ph);
  case WAVEFORM_TRIANGLE:
    return 1.0f - 4.0f * fabsf(ph - 0.5f);
  case WAVEFORM_BANDLIMIT_SQUARE:
  case WAVEFORM_SQUARE:
    return ph < 0.5f ? 1.0f : -1.0f;
  case WAVEFORM_BANDLIMIT_PULSE:
  case WAVEFORM_PULSE:
    return ph < duty ? 1.0f : -1.0f;
  case WAVEFORM_TRIANGLE_VARIABLE:
    return ph < duty ? -1.0f + 2.0f * ph / duty : 1.0f - 2.0f * (ph - duty) / (1.0f - duty);
  case WAVEFORM_BANDLIMIT_SAWTOOTH_REVERSE:
  case WAVEFORM_SAWTOOTH_REVERSE:
    return 1.0f - 2.0f * ph;
  case WAVEFORM_PARABOLIC:
    return PARABOLIC_WAVE[(uint8_t)(ph * 256.0f)] / 28000.0f;
  case WAVEFORM_HARMONIC:
    return HARMONIC_WAVE[(uint8_t)(ph * 256.0f)] / 26276.0f;
  case WAVEFORM_SAMPLE_HOLD:
    return SH_STEPS[(uint8_t)(ph * 8.0f) & 7];
  case WAVEFORM_BANDLIMIT_SAWTOOTH:
  case WAVEFORM_SAWTOOTH:
  default:
    return -1.0f + 2.0f * ph;
  }
}

FLASHMEM void oscWaveColumns(int16_t *ys, uint32_t wave, float pw, uint16_t offset)
{
  for (uint16_t i = 0; i < OSCW_N; i++)
  {
    float ph = (float)((i + offset) % OSCW_CYCLE) / OSCW_CYCLE;
    ys[i] = OSCW_MID - (int16_t)lroundf(OSCW_AMP * oscWaveValue(wave, ph, pw));
  }
}

// Recomputed only when the waveform, pulse width or detune changes
struct OscWaveCache
{
  bool valid = false;
  uint32_t wave = 0;
  float pw = 0.0f;
  uint8_t detuneValue = 0;
  bool chord = false;
  int16_t main[OSCW_N];
  int16_t ghost[OSCW_N];
  String waveStr;   // caption, BL
  String detuneStr; // caption, TL
} oscWaveCache;

FLASHMEM void renderOscWavePage(uint8_t osc)
{
  VoiceGroup *g = groupvec[activeGroupIndex];
  const bool isA = osc == 1;
  const uint32_t wave = isA ? g->getWaveformA() : g->getWaveformB();
  const float pw = isA ? g->getPwA() : g->getPwB();
  const float level = constrain(isA ? g->getOscLevelA() : g->getOscLevelB(), 0.0f, 1.0f);
  const int semis = isA ? g->params().oscPitchA : g->params().oscPitchB;
  const bool chord = g->params().unisonMode == 2;
  const uint8_t detuneValue = chord ? currentPatch.ChordDetune : currentPatch.Detune;
  // Ghost shifted by up to a quarter cycle at full detune
  const uint8_t shift = (uint8_t)((detuneValue & 127) * (OSCW_CYCLE / 4) / 127);

  OscWaveCache &c = oscWaveCache;
  if (!c.valid || c.wave != wave || c.pw != pw || c.detuneValue != detuneValue || c.chord != chord)
  {
    oscWaveColumns(c.main, wave, pw, OSCW_PHASE);
    oscWaveColumns(c.ghost, wave, pw, OSCW_PHASE + shift);
    c.waveStr = getWaveformStr(wave);
    c.waveStr.toUpperCase();
    c.detuneStr = chord ? String("CHORD ") + CDT_STR[detuneValue & 127]
                        : String("DETUNE ") + String((1 - g->params().detune) * 100) + "%";
    c.detuneStr.toUpperCase();
    c.wave = wave;
    c.pw = pw;
    c.detuneValue = detuneValue;
    c.chord = chord;
    c.valid = true;
  }

  renderEditFrame(isA ? "OSCILLATOR 1" : "OSCILLATOR 2", 4, osc);

  // Waveform (BL) with the detuned copy (TL)
  tft.drawFastHLine(PANEL_X + 4, OSCW_MID, 222, UI_GRID);
  if (wave == WAVEFORM_SILENT)
  {
    tft.drawFastHLine(OSCW_X0, OSCW_MID, OSCW_N, UI_DIM);
  }
  else
  {
    uiAreaFill(OSCW_X0, c.main, OSCW_N, OSCW_MID, ENC_BL_FILL);
    if (detuneValue > 0)
      uiCurve(OSCW_X0, c.ghost, OSCW_N, UI_GHOST, false);
    uiCurve(OSCW_X0, c.main, OSCW_N, ENC_BL_COLOUR, true);
  }

  // Captions: waveform (BL), detune (TL)
  uiText(c.waveStr, OSCW_X0, 71, Arial_8_Bold, ENC_BL_COLOUR);
  uiText(c.detuneStr, OSCW_X0 + OSCW_N - 1, 71, Arial_8_Bold, UI_CAPTION, ALIGN_RIGHT);

  // Level bar (BR)
  const int16_t lvlH = (int16_t)(88 * level + 0.5f);
  tft.fillRect(280, 78, 10, 88 - lvlH, 0x4A40); // #4A4A00, the empty part
  if (lvlH > 0)
    tft.fillRect(280, 78 + 88 - lvlH, 10, lvlH, ENC_BR_COLOUR);
  uiText("LVL", 285, 175, Arial_8_Bold, ENC_BR_COLOUR, ALIGN_CENTRE);

  // Pitch ruler (TR), -24..+24 semitones
  const int16_t rx0 = OSCW_X0, rx1 = OSCW_X0 + OSCW_N - 1, ry = 176;
  tft.drawFastHLine(rx0, ry, rx1 - rx0 + 1, 0x29A9); // #2A3448
  for (int s = -24; s <= 24; s += 12)
    tft.drawFastVLine(rx0 + (s + 24) * (rx1 - rx0) / 48, ry - 4, 9, 0x4ACF); // #4A5878
  const int clamped = constrain(semis, -24, 24);
  const int16_t px = rx0 + (clamped + 24) * (rx1 - rx0) / 48;
  tft.fillTriangle(px - 5, ry - 9, px + 5, ry - 9, px, ry - 2, ENC_TR_COLOUR);
  char pitchStr[12];
  if (semis == 0)
    strcpy(pitchStr, "0 ST");
  else if (semis % 12 == 0)
    snprintf(pitchStr, sizeof(pitchStr), "%+d OCT", semis / 12);
  else
    snprintf(pitchStr, sizeof(pitchStr), "%+d ST", semis);
  // Keep the caption inside the ruler
  tft.setFont(Arial_8_Bold);
  const int16_t half = tft.strPixelLen(pitchStr) / 2;
  uiText(pitchStr, constrain(px, rx0 + half, rx1 - half), 181, Arial_8_Bold, ENC_TR_COLOUR, ALIGN_CENTRE);

  renderCorners();
}

// ---------- Small helpers for panel pictures ----------

// Circle marker with a ring of panel colour, so it stands off the curve under it
FLASHMEM void uiDot(int16_t x, int16_t y, uint16_t colour)
{
  tft.fillCircle(x, y, 4, UI_PANEL);
  tft.fillCircle(x, y, 3, colour);
}

// Places n captions near their centres cx[] without overlapping: returns the left edges in
// left[]. They keep at least gap pixels apart and stay within minX..maxX.
FLASHMEM void uiLayoutCaptions(const int16_t *cx, const int16_t *w, int16_t *left, uint8_t n, int16_t minX, int16_t maxX, int16_t gap)
{
  int16_t edge = minX;
  for (uint8_t i = 0; i < n; i++)
  {
    left[i] = max((int16_t)(cx[i] - w[i] / 2), edge);
    edge = left[i] + w[i] + gap;
  }
  edge = maxX;
  for (int8_t i = n - 1; i >= 0; i--)
  {
    if (left[i] + w[i] > edge)
      left[i] = edge - w[i];
    edge = left[i] - gap;
  }
}

// ---------- Filter page ----------
// Response of the state variable filter (12dB) on a log axis 20Hz-20kHz, morphing with the
// filter type (TL, white curve), the cutoff as a dashed orange line (BL), the resonance as a
// yellow dot on the curve at the cutoff (BR), and the envelope's sweep as a light blue arrow
// from the cutoff (TR: the envelope moves the cutoff by up to +/-5 octaves).

#define FILT_X0 18 // columns x 18..302
#define FILT_N 285
#define FILT_TOP 78
#define FILT_BASE 164

// x of a frequency on the log axis
FLASHMEM int16_t filterX(float f)
{
  return FILT_X0 + (int16_t)lroundf((log10f(f) - 1.30103f) / 3.0f * (FILT_N - 1)); // log10(20) = 1.30103
}

struct FilterCache
{
  bool valid = false;
  float cutoff = 0.0f, res = 0.0f, mix = 0.0f;
  int16_t y[FILT_N];
  String typeStr;   // caption, TL
  String cutoffStr; // caption, BL
} filterCache;

// Response in dB at f/fc = r, with Q and the LP, BP and HP gains of VoiceGroup::setFilterMixer
FLASHMEM float filterResponseDb(float r, float q, float lp, float bp, float hp)
{
  // H = (LP - HP r^2 + j BP r/q) / (1 - r^2 + j r/q)
  const float r2 = r * r;
  const float nRe = lp - hp * r2, nIm = bp * r / q;
  const float dRe = 1.0f - r2, dIm = r / q;
  const float num = nRe * nRe + nIm * nIm, den = dRe * dRe + dIm * dIm;
  return 10.0f * log10f(max(num, 1e-9f) / max(den, 1e-9f));
}

FLASHMEM void renderFilterResponsePage()
{
  VoiceGroup *g = groupvec[activeGroupIndex];
  const float cutoff = g->getCutoff();
  const float res = g->getResonance();
  const float mix = g->getFilterMixer();
  const float env = g->getFilterEnvelope();

  FilterCache &c = filterCache;
  if (!c.valid || c.cutoff != cutoff || c.res != res || c.mix != mix)
  {
    float lp = 1.0f, bp = 0.0f, hp = 0.0f; // as VoiceGroup::setFilterMixer
    if (mix == BANDPASS || mix >= 2.0f)
    {
      lp = 0.0f;
      bp = 1.0f;
    }
    else if (mix > 1.0f)
    {
      lp = 0.0f;
      bp = mix - 1.0f;
      hp = 1.0f - bp;
    }
    else
    {
      lp = mix < 0.5f ? 1.0f : 2.0f * (1.0f - mix);
      hp = mix > 0.5f ? 1.0f : 2.0f * mix;
    }
    const float q = max(res, 0.1f);
    const float step = powf(1000.0f, 1.0f / (FILT_N - 1)); // 20Hz to 20kHz across the columns
    float r = 20.0f / max(cutoff, 1.0f);
    for (uint16_t i = 0; i < FILT_N; i++, r *= step)
    {
      int16_t y = 116 - (int16_t)lroundf(1.6f * filterResponseDb(r, q, lp, bp, hp));
      c.y[i] = constrain(y, FILT_TOP, FILT_BASE);
    }
    c.typeStr = filterMixerStr(mix);
    c.typeStr.toUpperCase();
    c.cutoffStr = String(int(cutoff)) + " Hz";
    c.cutoff = cutoff;
    c.res = res;
    c.mix = mix;
    c.valid = true;
  }

  renderEditFrame("FILTER", 2, 1);

  // Grid: 100Hz, 1kHz, 10kHz
  static const float GRID_F[3] = {100.0f, 1000.0f, 10000.0f};
  static const char *const GRID_STR[3] = {"100", "1k", "10k"};
  for (uint8_t i = 0; i < 3; i++)
  {
    const int16_t x = filterX(GRID_F[i]);
    tft.drawFastVLine(x, FILT_TOP, FILT_BASE - FILT_TOP + 1, UI_GRID);
    uiText(GRID_STR[i], x, 174, Arial_8_Bold, UI_DIM, ALIGN_CENTRE);
  }

  // Response (TL): filled, then a 2px stroke
  uiAreaFill(FILT_X0, c.y, FILT_N, FILT_BASE, UI_NEUTRAL_FILL);
  uiCurve(FILT_X0, c.y, FILT_N, ILI9341_WHITE, true);

  // Type caption (TL), top right
  const int16_t typeW = uiText(c.typeStr, FILT_X0 + FILT_N - 1, 70, Arial_8_Bold, ILI9341_WHITE, ALIGN_RIGHT);

  // Cutoff (BL): dashed line and caption, on the left of the line if it would reach the type caption
  const int16_t cx = constrain(filterX(max(cutoff, 20.0f)), FILT_X0, FILT_X0 + FILT_N - 1);
  for (int16_t y = 74; y <= FILT_BASE; y += 5)
    tft.drawFastVLine(cx, y, min(3, FILT_BASE - y + 1), ENC_BL_COLOUR);
  tft.setFont(Arial_8_Bold);
  const int16_t cutW = tft.strPixelLen(c.cutoffStr.c_str());
  const bool cutRight = cx + 4 + cutW <= FILT_X0 + FILT_N - 1 - typeW - 8;
  uiText(c.cutoffStr, cutRight ? cx + 4 : max((int16_t)(FILT_X0), (int16_t)(cx - 4 - cutW)), 70, Arial_8_Bold, ENC_BL_COLOUR);

  // Envelope sweep (TR): arrow from the cutoff, its length the octaves the envelope moves it
  if (fabsf(env) >= 0.005f)
  {
    const int16_t ay = 94;
    const int16_t ex = constrain(filterX(constrain(cutoff * exp2f(5.0f * env), 20.0f, 20000.0f)), FILT_X0 + 8, FILT_X0 + FILT_N - 9);
    const int8_t dir = env > 0 ? 1 : -1;
    if ((ex - cx) * dir > 0)
    {
      tft.fillRect(min(cx, ex), ay - 1, abs(ex - cx), 2, ENC_TR_COLOUR);
      tft.fillTriangle(ex, ay - 4, ex, ay + 3, ex + 7 * dir, ay, ENC_TR_COLOUR);
    }
    char envStr[16];
    snprintf(envStr, sizeof(envStr), "ENV %+.2f", env);
    tft.setFont(Arial_8_Bold);
    const int16_t w = tft.strPixelLen(envStr);
    int16_t tx = dir > 0 ? ex + 11 : ex - 11 - w;
    if (tx + w > FILT_X0 + FILT_N - 1 || tx < FILT_X0) // No room past the arrow head: other side of the cutoff
      tx = dir > 0 ? cx - 6 - w : cx + 6;
    uiText(envStr, constrain(tx, FILT_X0, FILT_X0 + FILT_N - 1 - w), 90, Arial_8_Bold, ENC_TR_COLOUR);
  }

  // Resonance (BR): dot on the curve at the cutoff
  uiDot(cx, c.y[cx - FILT_X0], ENC_BR_COLOUR);

  renderCorners();
}

// ---------- Envelope pages (Filter Envelope, Amplifier) ----------
// ADSR with each segment stroked and filled in the colour of its encoder: attack white (TL),
// decay light blue (TR), sustain orange (BL), release yellow (BR), breakpoint dots and the
// times and level underneath. Segment widths follow the encoder positions (the time tables are
// exponential). Shapes as renderEnv(): exponential decay and release fall with a time constant
// of half their time, so the decay keeps approaching the sustain level through the sustain
// segment, and the release reaches its time at about -17dB, where its tail carries on.

float envAttackLevel(float t, int8_t shape); // Display.h

#define ENV_X0 18 // columns x 18..302
#define ENV_N 285
#define ENV_XS1 218 // end of the sustain segment
#define ENV_BASE 168
#define ENV_TOP 80
#define ENV_ATT_W 60 // most pixels for each time
#define ENV_DEC_W 70
#define ENV_REL_W 84

struct EnvCache
{
  bool valid = false;
  uint8_t a = 0, d = 0, r = 0, shapeIdx = 0;
  float s = 0.0f;
  int16_t xA1 = 0, xD1 = 0, xR1 = 0, end = 0; // breakpoints, and the last column drawn
  int16_t yD = 0, yS = 0, yR = 0;              // levels at the decay, sustain and release dots
  int16_t y[ENV_N];
  String cap[4];    // attack, decay, sustain, release
  int16_t capX[4];  // left edges
  String shapeStr;
} filterEnvCache, ampEnvCache;

FLASHMEM void envCompute(EnvCache &c, uint8_t a, uint8_t d, float s, uint8_t r, uint8_t shapeIdx)
{
  const int8_t shape = ENVSHAPE[shapeIdx];
  const bool expo = shape >= -8 && shape <= 8;
  const int16_t aw = a * ENV_ATT_W / 127, dw = d * ENV_DEC_W / 127, rw = r * ENV_REL_W / 127;
  c.xA1 = ENV_X0 + aw;
  c.xD1 = c.xA1 + dw;
  c.xR1 = ENV_XS1 + rw;
  c.end = expo ? ENV_X0 + ENV_N - 1 : c.xR1;
  auto decay = [&](int16_t x) -> float
  {
    if (expo)
      return dw > 0 ? s + (1.0f - s) * expf(-2.0f * (x - c.xA1) / dw) : s;
    return x < c.xD1 ? 1.0f - (1.0f - s) * (x - c.xA1) / dw : s;
  };
  const float relStart = decay(ENV_XS1);
  auto levelY = [](float level) -> int16_t
  { return ENV_BASE - (int16_t)lroundf(constrain(level, 0.0f, 1.0f) * (ENV_BASE - ENV_TOP)); };
  // The dots: where each time ends (an instant decay or release ends at the bottom of its drop)
  c.yD = levelY(dw > 0 ? decay(c.xD1) : s);
  c.yS = levelY(relStart);
  c.yR = levelY(rw == 0 ? 0.0f : expo ? relStart * expf(-2.0f) : 0.0f);
  for (int16_t x = ENV_X0; x <= ENV_X0 + ENV_N - 1; x++)
  {
    float level;
    if (x <= c.xA1)
      level = aw > 0 ? envAttackLevel((float)(x - ENV_X0) / aw, shape) : 1.0f;
    else if (x <= ENV_XS1)
      level = decay(x);
    else if (expo)
      level = rw > 0 ? relStart * expf(-2.0f * (x - ENV_XS1) / rw) : 0.0f;
    else
      level = x < c.xR1 ? relStart * (1.0f - (float)(x - ENV_XS1) / rw) : 0.0f;
    c.y[x - ENV_X0] = levelY(level);
  }
  c.cap[0] = milliToString(ENVTIMES[a]);
  c.cap[1] = milliToString(ENVTIMES[d]);
  c.cap[2] = String(int(s * 100.0f + 0.5f)) + "%";
  c.cap[3] = milliToString(ENVTIMES[r]);
  const int16_t centre[4] = {(int16_t)((ENV_X0 + c.xA1) / 2), (int16_t)((c.xA1 + c.xD1) / 2),
                             (int16_t)((c.xD1 + ENV_XS1) / 2), (int16_t)((ENV_XS1 + c.xR1) / 2)};
  int16_t w[4];
  tft.setFont(Arial_8_Bold);
  for (uint8_t i = 0; i < 4; i++)
    w[i] = tft.strPixelLen(c.cap[i].c_str());
  uiLayoutCaptions(centre, w, c.capX, 4, ENV_X0 - 4, ENV_X0 + ENV_N + 3, 8);
  c.shapeStr = EnvShapeStr[shapeIdx];
  c.shapeStr.toUpperCase();
  if (c.shapeStr == "LIN")
    c.shapeStr = "LINEAR";
  c.a = a;
  c.d = d;
  c.s = s;
  c.r = r;
  c.shapeIdx = shapeIdx;
  c.valid = true;
}

FLASHMEM void renderEnvPage(bool amp)
{
  VoiceGroup *g = groupvec[activeGroupIndex];
  EnvCache &c = amp ? ampEnvCache : filterEnvCache;
  const uint8_t a = (amp ? currentPatch.Attack : currentPatch.FilterAttack) & 127;
  const uint8_t d = (amp ? currentPatch.Decay : currentPatch.FilterDecay) & 127;
  const uint8_t r = (amp ? currentPatch.Release : currentPatch.FilterRelease) & 127;
  const float s = constrain(amp ? g->getAmpSustain() : g->getFilterSustain(), 0.0f, 1.0f);
  const uint8_t shapeIdx = min(amp ? currentPatch.AmpEnvShape : currentPatch.FilterEnvShape, (uint8_t)17);
  if (!c.valid || c.a != a || c.d != d || c.s != s || c.r != r || c.shapeIdx != shapeIdx)
    envCompute(c, a, d, s, r, shapeIdx);

  if (amp)
    renderEditFrame("AMPLIFIER", 3, 1);
  else
    renderEditFrame("FILTER ENVELOPE", 2, 2);

  static const uint16_t TINT[4] = {ENC_TL_TINT, ENC_TR_TINT, ENC_BL_TINT, ENC_BR_TINT};
  static const uint16_t COLOUR[4] = {ENC_TL_COLOUR, ENC_TR_COLOUR, ENC_BL_COLOUR, ENC_BR_COLOUR};
  auto segment = [&](int16_t x) -> uint8_t
  { return x <= c.xA1 ? 0 : x <= c.xD1 ? 1 : x <= ENV_XS1 ? 2 : x <= c.xR1 ? 3 : 4; }; // 4: the release tail

  // Fills, the base line, then the strokes (one span per column, 2px; the tail 1px)
  for (int16_t x = ENV_X0; x <= c.xR1; x++)
  {
    const int16_t y = c.y[x - ENV_X0];
    if (y < ENV_BASE)
      tft.drawFastVLine(x, y, ENV_BASE - y, TINT[segment(x)]);
  }
  tft.drawFastHLine(PANEL_X + 10, ENV_BASE, PANEL_W - 20, 0x3A09); // #3A424C
  int16_t prev = ENV_BASE;
  for (int16_t x = ENV_X0; x <= c.end; x++)
  {
    const int16_t y = c.y[x - ENV_X0];
    const int16_t lo = min(y, prev), hi = max(y, prev);
    uint8_t seg = segment(x);
    // An instant decay or release drops in the next column: it takes that segment's colour
    if (x == c.xA1 + 1 && c.xD1 == c.xA1)
      seg = 1;
    else if (x == ENV_XS1 + 1 && c.xR1 == ENV_XS1)
      seg = 3;
    const uint16_t colour = COLOUR[min(seg, (uint8_t)3)];
    if (seg == 4)
      tft.drawFastVLine(x, lo, hi - lo + 1, colour);
    else if (hi - lo <= 1)
      tft.drawFastVLine(x, lo, hi - lo + 2, colour);
    else
      tft.fillRect(x, lo, 2, hi - lo + 1, colour);
    prev = y;
  }

  // Breakpoints
  uiDot(c.xA1, ENV_TOP, ENC_TL_COLOUR);
  uiDot(c.xD1 + (c.xD1 == c.xA1 ? 1 : 0), c.yD, ENC_TR_COLOUR);
  uiDot(ENV_XS1, c.yS, ENC_BL_COLOUR);
  uiDot(c.xR1 + (c.xR1 == ENV_XS1 ? 1 : 0), c.yR, ENC_BR_COLOUR);

  // Times and level, and the shape
  for (uint8_t i = 0; i < 4; i++)
    uiText(c.cap[i], c.capX[i], 175, Arial_8_Bold, COLOUR[i]);
  uiText(c.shapeStr, ENV_X0 + ENV_N - 1, 70, Arial_8_Bold, UI_DIM, ALIGN_RIGHT);

  renderCorners();
}

#endif
