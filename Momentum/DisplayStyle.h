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
#define UI_TRACK 0x2146 // #262B31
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
  // Value-less corners (Back, Cancel, Save...) show their label only. Bank and patch select
  // have no value text, but their bars show where you are.
  if (e.Range == 0 || (!e.ShowValue && e.Parameter != CCbankselectLSB && e.Parameter != patchselect))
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
  case CCbankselectLSB: // Value 0..Range-1
    b.style = BarStyle::Steps;
    b.steps = e.Range;
    b.index = min(e.Value, (uint8_t)(e.Range - 1));
    return b;
  case patchselect: // Value 0..Range-1: the last patch fills the bar
    b.style = BarStyle::Continuous;
    b.frac = min(1.0f, (e.Value + 1.0f) / e.Range);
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
  tft.fillRect(280, 78, 10, 88 - lvlH, 0x18C0); // #1A1A00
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

#endif
