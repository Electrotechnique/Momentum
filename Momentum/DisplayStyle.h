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
// The library draws a glyph as one clipped fillRect per run of pixels. These write the same
// pixels straight into the frame buffer, which takes a fraction of the time.

// Bits index .. index + n - 1 of p, the first bit the most significant (n <= 32)
static inline uint32_t uiFetchBits(const uint8_t *p, uint32_t index, uint32_t n)
{
  const uint8_t *b = p + (index >> 3);
  const uint64_t w = ((uint64_t)b[0] << 32) | ((uint32_t)b[1] << 24) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 8) | b[4];
  return (uint32_t)(w >> (40 - (index & 7) - n)) & (uint32_t)((1ULL << n) - 1);
}

static inline int32_t uiFetchSigned(const uint8_t *p, uint32_t index, uint32_t n)
{
  const uint32_t v = uiFetchBits(p, index, n);
  return (v & (1u << (n - 1))) ? (int32_t)v - (1 << n) : (int32_t)v;
}

// A glyph's data, or nullptr when the font has no such character
static inline const uint8_t *uiGlyph(const ILI9341_t3_font_t &f, uint8_t c)
{
  uint32_t i;
  if (c >= f.index1_first && c <= f.index1_last)
    i = c - f.index1_first;
  else if (c >= f.index2_first && c <= f.index2_last)
    i = c - f.index2_first + f.index1_last - f.index1_first + 1;
  else
    return nullptr;
  const uint8_t *d = f.data + uiFetchBits(f.index, i * f.bits_index, f.bits_index);
  return uiFetchBits(d, 0, 3) == 0 ? d : nullptr;
}

// Width of text, as tft.strPixelLen (the sum of the glyph advances)
FLASHMEM int16_t uiTextWidth(const char *s, const ILI9341_t3_font_t &f)
{
  const uint32_t deltaAt = 3 + f.bits_width + f.bits_height + f.bits_xoffset + f.bits_yoffset;
  int16_t w = 0;
  for (; *s; s++)
  {
    const uint8_t *g = uiGlyph(f, *s);
    if (g)
      w += uiFetchBits(g, deltaAt, f.bits_delta);
  }
  return w;
}

// Draws text from x (left edge) with its cap top at y: the pixels tft.print draws in a
// transparent colour. Returns the x after the text.
FLASHMEM int16_t uiDrawText(const char *s, int16_t x, int16_t y, const ILI9341_t3_font_t &f, uint16_t colour)
{
  uint16_t *fb = tft.getFrameBuffer();
  int32_t cx = x;
  for (; *s; s++)
  {
    const uint8_t *g = uiGlyph(f, *s);
    if (!g)
      continue;
    uint32_t bit = 3;
    const uint32_t width = uiFetchBits(g, bit, f.bits_width);
    bit += f.bits_width;
    const uint32_t height = uiFetchBits(g, bit, f.bits_height);
    bit += f.bits_height;
    const int32_t xoffset = uiFetchSigned(g, bit, f.bits_xoffset);
    bit += f.bits_xoffset;
    const int32_t yoffset = uiFetchSigned(g, bit, f.bits_yoffset);
    bit += f.bits_yoffset;
    const uint32_t delta = uiFetchBits(g, bit, f.bits_delta);
    bit += f.bits_delta;
    // Horizontal placement as the library's
    if (cx < 0)
      cx = 0;
    int32_t ox = cx + xoffset;
    if (ox < 0)
    {
      cx -= xoffset;
      ox = 0;
    }
    if (ox + (int32_t)width > 320)
      continue; // As the library with text wrap off (setupDisplay): skipped, the cursor stays
    // Each line: an optional repeat count, then its pixels
    int32_t row = y + f.cap_height - (int32_t)height - yoffset;
    for (int32_t lines = height; lines > 0;)
    {
      uint32_t n = 1;
      if (uiFetchBits(g, bit++, 1))
      {
        n = uiFetchBits(g, bit, 3) + 2;
        bit += 3;
      }
      for (uint32_t px = 0; px < width;)
      {
        const uint32_t xs = min(width - px, (uint32_t)32);
        const uint32_t bits = uiFetchBits(g, bit, xs);
        bit += xs;
        if (bits)
          for (uint32_t r = 0; r < n; r++)
          {
            const int32_t yy = row + r;
            if (yy < 0 || yy >= 240)
              continue;
            uint16_t *p = fb + yy * 320 + ox + px;
            for (uint32_t k = 0; k < xs; k++)
              if (bits & (1u << (xs - 1 - k)))
                p[k] = colour;
          }
        px += xs;
      }
      row += n;
      lines -= n;
    }
    cx += delta;
  }
  return cx;
}

// Draws text with its cap top at y. x is the left edge, centre or right edge. Returns its width.
FLASHMEM int16_t uiText(const char *s, int16_t x, int16_t y, const ILI9341_t3_font_t &font, uint16_t colour, TextAlign align = ALIGN_LEFT)
{
  tft.setFont(font); // Callers measure with tft.strPixelLen after this
  tft.setTextColor(colour);
  const int16_t w = uiTextWidth(s, font);
  if (align == ALIGN_CENTRE)
    x -= w / 2;
  else if (align == ALIGN_RIGHT)
    x -= w;
  uiDrawText(s, x, y, font, colour);
  return w;
}

FLASHMEM int16_t uiText(const String &s, int16_t x, int16_t y, const ILI9341_t3_font_t &font, uint16_t colour, TextAlign align = ALIGN_LEFT)
{
  return uiText(s.c_str(), x, y, font, colour, align);
}

// Width of text drawn a character at a time with extra spacing
FLASHMEM int16_t uiSpacedWidth(const char *s, const ILI9341_t3_font_t &font, int8_t spacing)
{
  size_t n = strlen(s);
  return uiTextWidth(s, font) + (n > 1 ? spacing * (int16_t)(n - 1) : 0);
}

// Letter-spaced text, left aligned, cap top at y
FLASHMEM void uiSpacedText(const char *s, int16_t x, int16_t y, const ILI9341_t3_font_t &font, uint16_t colour, int8_t spacing)
{
  char one[2] = {0, 0};
  for (; *s; s++)
  {
    one[0] = *s;
    x = uiDrawText(one, x, y, font, colour) + spacing;
  }
}

// Status chip: bold text on a filled rounded rect, 11px high. Returns its width.
FLASHMEM int16_t uiChip(int16_t x, int16_t y, const char *s, uint16_t fg, uint16_t bg)
{
  int16_t w = uiTextWidth(s, Arial_8_Bold) + 6;
  tft.fillRoundRect(x, y, w, 11, 2, bg);
  uiDrawText(s, x + 3, y + 2, Arial_8_Bold, fg);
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
// Fills pixels a .. b - 1 of the frame buffer (its rows are 8 byte aligned)
static inline void uiFill16(uint16_t *p, int32_t a, int32_t b, uint16_t colour)
{
  if (a >= b)
    return;
  // Up to an 8 byte boundary a pixel at a time, then 4 pixels a store
  while ((a & 3) && a < b)
    p[a++] = colour;
  const uint64_t c4 = colour * 0x0001000100010001ULL;
  uint64_t *q = (uint64_t *)(p + a);
  for (int32_t n = (b - a) >> 2; n > 0; n--)
    *q++ = c4;
  for (a += (b - a) & ~3; a < b; a++)
    p[a] = colour;
}

// Pixels y0..y1 of column x, written straight into the frame buffer (clipped to the screen)
static inline void uiVSpan(int16_t x, int16_t y0, int16_t y1, uint16_t colour)
{
  if (x < 0 || x >= 320)
    return;
  y0 = max(y0, (int16_t)0);
  y1 = min(y1, (int16_t)239);
  uint16_t *p = tft.getFrameBuffer() + y0 * 320 + x;
  for (int16_t y = y0; y <= y1; y++, p += 320)
    *p = colour;
}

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
      uiVSpan(x0 + i, lo, hi, colour);
    else if (hi - lo <= 1)
      uiVSpan(x0 + i, lo, hi + 1, colour);
    else
    {
      uiVSpan(x0 + i, lo, hi, colour);
      uiVSpan(x0 + i + 1, lo, hi, colour);
    }
  }
}

// Fills columns x0 + i from row ys[i] to row edge, written a row at a time: in RAM2 a run
// along a row costs a fraction of the same pixels down a column. up: the columns with
// ys[i] < edge (<= when inclusive) fill down to edge; otherwise those with ys[i] > edge
// (>=) fill up to edge.
FLASHMEM void uiFillToEdge(int16_t x0, const int16_t *ys, uint16_t n, int16_t edge, bool up, bool inclusive, uint16_t colour)
{
  static int16_t head[240], next[320]; // the columns that join the fill at each row
  if (n == 0 || n > 320 || x0 < 0 || x0 + n > 320)
    return;
  for (int16_t y = 0; y < 240; y++)
    head[y] = -1;
  int16_t first = up ? 240 : -1; // the row the fill starts at
  for (uint16_t i = 0; i < n; i++)
  {
    const int16_t y = ys[i];
    if (up ? !(y < edge || (inclusive && y == edge)) : !(y > edge || (inclusive && y == edge)))
      continue;
    const int16_t row = constrain(y, (int16_t)0, (int16_t)239);
    next[i] = head[row];
    head[row] = i;
    first = up ? min(first, row) : max(first, row);
  }
  if (up ? first == 240 : first == -1)
    return;
  const int16_t last = constrain(edge, (int16_t)0, (int16_t)239);
  uint32_t bits[10] = {0};
  uint16_t *fb = tft.getFrameBuffer();
  for (int16_t y = first;; y += up ? 1 : -1)
  {
    for (int16_t i = head[y]; i >= 0; i = next[i])
      bits[i >> 5] |= 1u << (i & 31);
    uint16_t *row = fb + y * 320 + x0;
    for (uint16_t w = 0; w < 10; w++)
    {
      uint32_t b = bits[w];
      while (b)
      {
        const uint32_t s = __builtin_ctz(b);
        const uint32_t r = ~(b >> s);
        const uint32_t len = r == 0 ? 32 - s : __builtin_ctz(r);
        uiFill16(row, w * 32 + s, w * 32 + s + len, colour);
        b &= ~((len >= 32 ? 0xFFFFFFFFu : ((1u << len) - 1)) << s);
      }
    }
    if (y == last)
      break;
  }
}

// Fills each column between the curve and the base line
FLASHMEM void uiAreaFill(int16_t x0, const int16_t *ys, uint16_t n, int16_t base, uint16_t colour)
{
  uiFillToEdge(x0, ys, n, base, true, false, colour);
  uiFillToEdge(x0, ys, n, base, false, false, colour);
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
  const int16_t titleW = uiSpacedWidth(title, Arial_8_Bold, spacing);
  const int16_t pipsW = pages > 1 ? 7 + pages * 10 - 3 : 0;
  const int16_t x = 160 - (titleW + pipsW) / 2;
  uiSpacedText(title, x, 51, Arial_8_Bold, UI_TITLE, spacing);
  if (pages > 1)
  {
    const int16_t px = x + titleW + 7;
    for (uint8_t i = 0; i < pages; i++)
      tft.fillRect(px + i * 10, 53, 7, 4, i + 1 == current ? UI_PIP_ON : UI_TRACK);
  }
  renderVoiceDots(245, 53);
}

// ---------- Panel ----------

// A filled rectangle written straight into the frame buffer (clipped to the screen)
static inline void uiFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t colour)
{
  const int16_t x1 = min((int16_t)(x + w), (int16_t)320), y1 = min((int16_t)(y + h), (int16_t)240);
  x = max(x, (int16_t)0);
  y = max(y, (int16_t)0);
  uint16_t *fb = tft.getFrameBuffer();
  for (; y < y1; y++)
    uiFill16(fb + y * 320, x, x1, colour);
}

// Each panel row's first and last pixel: the rounded corners as fillRoundRect draws them
struct PanelRows
{
  bool valid = false;
  int16_t first[PANEL_H], last[PANEL_H];
} panelRows;

// Clears the screen to the background with the panel's fill, in one pass a row at a time
FLASHMEM void uiClearFrameCpu()
{
  uint16_t *fb = tft.getFrameBuffer();
  if (!panelRows.valid)
  {
    // Once: draw the panel with the library and read its corners back
    tft.fillRect(0, PANEL_Y, 320, PANEL_H, UI_BG);
    tft.fillRoundRect(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, 5, UI_PANEL);
    for (int16_t r = 0; r < PANEL_H; r++)
    {
      const uint16_t *row = fb + (PANEL_Y + r) * 320;
      int16_t a = 0, b = 319;
      while (a < 320 && row[a] != UI_PANEL)
        a++;
      while (b >= 0 && row[b] != UI_PANEL)
        b--;
      panelRows.first[r] = a;
      panelRows.last[r] = b;
    }
    panelRows.valid = true;
  }
  uiFill16(fb, 0, 320 * PANEL_Y, UI_BG);
  for (int16_t r = 0; r < PANEL_H; r++)
  {
    uint16_t *row = fb + (PANEL_Y + r) * 320;
    uiFill16(row, 0, panelRows.first[r], UI_BG);
    uiFill16(row, panelRows.first[r], panelRows.last[r] + 1, UI_PANEL);
    uiFill16(row, panelRows.last[r] + 1, 320, UI_BG);
  }
  uiFill16(fb + (PANEL_Y + PANEL_H) * 320, 0, 320 * (240 - PANEL_Y - PANEL_H), UI_BG);
}

// Frames are cleared by the CPU (~270us of CPU a frame, bound by RAM2's bus). Don't clear them
// by a memory to memory DMA: a continuously triggered channel outranks the audio's DMA
// channels, holds them off for the whole copy (~0.5ms) and the audio clicks.
//
// The frame buffer is five 32KB blocks of RAM2 (153.6KB used) that the MPU marks as not
// cached, so cleaning it for the SPI DMA costs less.
#define UI_FRAME_BYTES (320 * 240 * 2)
#define UI_FRAME_BUFFER_BYTES (5 * 32768)
DMAMEM static uint16_t uiFrameBuffer[UI_FRAME_BUFFER_BYTES / 2] __attribute__((aligned(32768)));

// Once, before tft.useFrameBuffer(true): gives the display the uncached frame buffer
FLASHMEM void uiSetupFrameBuffer()
{
  const uint32_t start = (uint32_t)uiFrameBuffer;
  arm_dcache_flush_delete(uiFrameBuffer, UI_FRAME_BUFFER_BYTES); // No cached line may outlive the change
  __disable_irq();
  // RAM2 is two 256KB windows: MPU regions 14 and 15 (the core uses 0-10), each enabling only
  // its 32KB subregions that hold the frame buffer
  for (uint32_t w = 0; w < 2; w++)
  {
    const uint32_t base = 0x20200000 + w * 0x40000;
    uint32_t disabled = 0xFF;
    for (uint32_t k = 0; k < 8; k++)
    {
      const uint32_t block = base + k * 0x8000;
      if (block >= start && block < start + UI_FRAME_BUFFER_BYTES)
        disabled &= ~(1u << k);
    }
    SCB_MPU_RBAR = base | SCB_MPU_RBAR_VALID | SCB_MPU_RBAR_REGION(14 + w);
    // Normal memory, not cached, 256KB
    SCB_MPU_RASR = disabled == 0xFF ? 0 : SCB_MPU_RASR_TEX(1) | SCB_MPU_RASR_AP(3) | SCB_MPU_RASR_XN | SCB_MPU_RASR_SRD(disabled) | SCB_MPU_RASR_SIZE(17) | SCB_MPU_RASR_ENABLE;
  }
  asm volatile("dsb");
  asm volatile("isb");
  __enable_irq();
  memset(uiFrameBuffer, 0, sizeof(uiFrameBuffer));
  tft.setFrameBuffer(uiFrameBuffer);
}

// Clears the whole frame to black
FLASHMEM void uiClearBlack() { uiFill16(tft.getFrameBuffer(), 0, 320 * 240, UI_BG); }

// A filled rounded rect: the library draws the two rounded ends, the middle rows are written
// a row at a time
FLASHMEM void uiFillRoundRectR(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t colour)
{
  tft.fillRoundRect(x, y, w, 2 * r, r, colour);
  tft.fillRoundRect(x, y + h - 2 * r, w, 2 * r, r, colour);
  uiFillRect(x, y + r, w, h - 2 * r, colour);
}

FLASHMEM void uiFillRoundRect5(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t colour) { uiFillRoundRectR(x, y, w, h, 5, colour); }

// Clears the screen and draws the header band and an empty panel
FLASHMEM void renderEditFrame(const char *title, uint8_t pages, uint8_t current, bool perf = false)
{
  uiClearFrameCpu();
  renderHeader(title, pages, current, perf);
  tft.drawRoundRect(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, 5, UI_EDGE);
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
  if (wave >= WAVEFORM_HARMONIC_SHAPE) // VoiceGroup::getWaveShapeA()
    return harmonicDrawValue(wave - WAVEFORM_HARMONIC_SHAPE, ph);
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
  const uint32_t wave = isA ? g->getWaveShapeA() : g->getWaveShapeB();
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
    uiVSpan(x, FILT_TOP, FILT_BASE, UI_GRID);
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
  {
    const int16_t ends[4] = {c.xA1, c.xD1, ENV_XS1, c.xR1}; // each segment's last column
    int16_t x = ENV_X0;
    for (uint8_t seg = 0; seg < 4; seg++)
    {
      if (ends[seg] >= x)
        uiFillToEdge(x, c.y + (x - ENV_X0), ends[seg] - x + 1, ENV_BASE - 1, true, true, TINT[seg]);
      x = max(x, (int16_t)(ends[seg] + 1));
    }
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
      uiVSpan(x, lo, hi, colour);
    else if (hi - lo <= 1)
      uiVSpan(x, lo, hi + 1, colour);
    else
    {
      uiVSpan(x, lo, hi, colour);
      uiVSpan(x + 1, lo, hi, colour);
    }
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

// ---------- PWM pages (Osc 1 PWM, Osc 2 PWM) ----------
// The pulse, or the variable triangle when the oscillator plays it, in light blue at its pulse
// width (TR). With the LFO or filter envelope as the source (BL: LFO / F.ENV / MANUAL chips) the
// manual width is off, so the pulse sits at 50% and a yellow band shows how far the modulation
// moves its edge (BR). Top right, the LFO and its rate (TL).

#define PWM_X0 18 // two cycles, x 18..237
#define PWM_CYCLE 110
#define PWM_N 220
#define PWM_TOP 94
#define PWM_BASE 156
#define UI_DEPTH_EDGE 0x8C40 // #8A8A00, dashed edges of a depth band and depth guides

FLASHMEM void renderPwmPage(uint8_t osc)
{
  VoiceGroup *g = groupvec[activeGroupIndex];
  const bool isA = osc == 1;
  const uint32_t wave = isA ? g->getWaveformA() : g->getWaveformB();
  const uint8_t source = isA ? g->getPwmSourceA() : g->getPwmSourceB();
  const float amt = constrain(isA ? g->getPwmAmtA() : g->getPwmAmtB(), 0.0f, 1.0f);
  const float pw = source == PWMSOURCEMANUAL ? (isA ? g->getPwA() : g->getPwB()) : 0.0f;
  const bool tri = wave == WAVEFORM_TRIANGLE_VARIABLE;
  const bool applies = tri || wave == WAVEFORM_BANDLIMIT_PULSE;
  const float duty = constrain(0.5f + 0.5f * pw, 0.0f, 1.0f);

  renderEditFrame(isA ? "OSC 1 PWM" : "OSC 2 PWM", 4, osc);

  // Modulation band (BR) around the moving edge: both ways for the LFO, upwards for the envelope
  if (source != PWMSOURCEMANUAL && amt > 0.0f)
  {
    const int16_t reach = (int16_t)lroundf(PWM_CYCLE * 0.5f * amt);
    for (uint8_t c = 0; c < 2; c++)
    {
      const int16_t cx0 = PWM_X0 + c * PWM_CYCLE;
      const int16_t edge = cx0 + (int16_t)lroundf(PWM_CYCLE * duty);
      const int16_t bx0 = max((int16_t)(cx0 + 2), (int16_t)(source == PWMSOURCELFO ? edge - reach : edge));
      const int16_t bx1 = min((int16_t)(cx0 + PWM_CYCLE - 3), (int16_t)(edge + reach));
      if (bx1 <= bx0)
        continue;
      uiFillRect(bx0, PWM_TOP, bx1 - bx0 + 1, PWM_BASE - PWM_TOP + 1, ENC_BR_TINT);
      for (int16_t y = PWM_TOP; y <= PWM_BASE; y += 4)
      {
        tft.drawFastVLine(bx0, y, 2, UI_DEPTH_EDGE);
        tft.drawFastVLine(bx1, y, 2, UI_DEPTH_EDGE);
      }
    }
  }

  // Pulse or variable triangle (TR)
  int16_t ys[PWM_N];
  for (uint16_t i = 0; i < PWM_N; i++)
  {
    const float ph = (float)(i % PWM_CYCLE) / PWM_CYCLE;
    float level; // 0..1
    if (tri)
      level = duty <= 0.0f ? 1.0f - ph : duty >= 1.0f ? ph : ph < duty ? ph / duty : (1.0f - ph) / (1.0f - duty);
    else
      level = ph < duty ? 1.0f : 0.0f;
    ys[i] = PWM_BASE - (int16_t)lroundf(level * (PWM_BASE - PWM_TOP));
  }
  if (tri)
    uiAreaFill(PWM_X0, ys, PWM_N, PWM_BASE, ENC_TR_TINT);
  uiCurve(PWM_X0, ys, PWM_N, applies ? ENC_TR_COLOUR : UI_DIM, true);

  char buf[40];
  if (!applies)
  {
    String w = getWaveformStr(wave);
    w.toUpperCase();
    if (wave == WAVEFORM_SILENT)
      snprintf(buf, sizeof(buf), "OSC %d OFF", osc);
    else
      snprintf(buf, sizeof(buf), "NO PWM ON %s", w.c_str());
    uiText(buf, PWM_X0, 76, Arial_8_Bold, UI_DIM);
  }
  else if (tri)
  {
    snprintf(buf, sizeof(buf), "VAR TRIANGLE  SHAPE %.2f", pw);
    uiText(buf, PWM_X0, 76, Arial_8_Bold, ENC_TR_COLOUR);
  }
  else
  {
    snprintf(buf, sizeof(buf), "PULSE WIDTH %d%%", (int)lroundf(duty * 100.0f));
    uiText(buf, PWM_X0, 76, Arial_8_Bold, ENC_TR_COLOUR);
  }

  // Source (TL picture top right): LFO sine and rate, the filter envelope, or nothing
  const int16_t mx = 254, my = 88;
  if (source == PWMSOURCELFO)
  {
    int16_t py = my;
    for (int16_t i = 1; i <= 50; i++)
    {
      const int16_t y = my - (int16_t)lroundf(8.0f * sinf(i / 50.0f * TWO_PI * 1.2f));
      tft.drawLine(mx + i - 1, py, mx + i, y, ENC_TL_COLOUR);
      py = y;
    }
    snprintf(buf, sizeof(buf), "LFO %s", encMap[ENC_TL].ValueStr.c_str());
    uiText(buf, mx + 25, 102, Arial_8_Bold, UI_CAPTION, ALIGN_CENTRE);
  }
  else if (source == PWMSOURCEFENV)
  {
    tft.drawLine(mx, my + 8, mx + 8, my - 8, UI_DIM);
    tft.drawLine(mx + 8, my - 8, mx + 20, my, UI_DIM);
    tft.drawFastHLine(mx + 20, my, 18, UI_DIM);
    tft.drawLine(mx + 38, my, mx + 50, my + 8, UI_DIM);
    uiText("FILTER ENV", mx + 25, 102, Arial_8_Bold, UI_DIM, ALIGN_CENTRE);
  }
  else
  {
    uiText("NO MOD", mx + 25, 102, Arial_8_Bold, UI_DIM, ALIGN_CENTRE);
  }

  // Source chips (BL) and depth (BR)
  static const char *const SOURCES[3] = {"LFO", "F.ENV", "MANUAL"};
  for (uint8_t i = 0; i < 3; i++)
  {
    const int16_t x = PWM_X0 + i * 56;
    if (i == source)
    {
      tft.fillRoundRect(x, 168, 50, 14, 2, ENC_BL_COLOUR);
      uiText(SOURCES[i], x + 25, 171, Arial_8_Bold, ILI9341_BLACK, ALIGN_CENTRE);
    }
    else
    {
      tft.drawRoundRect(x, 168, 50, 14, 2, 0x7AE6); // #7A5C30
      uiText(SOURCES[i], x + 25, 171, Arial_8_Bold, 0xBC88, ALIGN_CENTRE); // #B89040
    }
  }
  if (source == PWMSOURCEMANUAL)
    uiText("MOD OFF (MANUAL)", 304, 171, Arial_8_Bold, UI_DIM, ALIGN_RIGHT);
  else
  {
    snprintf(buf, sizeof(buf), "DEPTH %s%d%%", source == PWMSOURCELFO ? "+/-" : "+", (int)lroundf(amt * 100.0f));
    uiText(buf, 304, 171, Arial_8_Bold, ENC_BR_COLOUR, ALIGN_RIGHT);
  }

  renderCorners();
}

// ---------- LFO pages (Pitch LFO, Filter LFO 1 and 2) ----------
// The LFO waveform in orange (BL), as many cycles as it makes in about 0.8s at its rate (TL),
// its height and the yellow guides following the depth (BR). Pitch LFO and Filter LFO 1: a
// ruler with a tick at each cycle start, light blue when synced to MIDI clock (TR). Filter LFO
// 2: light blue note-on markers where retrigger restarts the phase (TR).

#define LFO_X0 20 // x 20..300
#define LFO_N 281
#define LFO_MID 124
#define LFO_AMP_MAX 32
#define LFO_WINDOW 0.77f // seconds across the panel

static const int16_t LFO_RETRIG_AT[4] = {20, 90, 134, 226}; // Example note-ons

struct LfoCache
{
  bool valid = false;
  uint32_t wave = 0;
  float cycles = 0.0f;
  int16_t amp = 0;
  bool restarts = false;
  int16_t y[LFO_N];
  String waveStr;
} lfoCache;

// LFO value (-1..1) after t cycles
FLASHMEM float lfoValue(uint32_t wave, float t)
{
  static const float SH[8] = {0.55f, -0.35f, 0.9f, -0.8f, 0.15f, -0.55f, 0.75f, -0.1f};
  const float ph = t - floorf(t);
  switch (wave)
  {
  case WAVEFORM_SAMPLE_HOLD:
    return SH[(int)t & 7];
  case WAVEFORM_TRIANGLE:
    return oscWaveValue(wave, ph < 0.75f ? ph + 0.25f : ph - 0.75f, 0.0f); // from the middle, rising
  default:
    return oscWaveValue(wave, ph, 0.0f);
  }
}

FLASHMEM void renderLfoPage(bool filter, uint8_t page)
{
  VoiceGroup *g = groupvec[activeGroupIndex];
  const uint32_t wave = filter ? g->getFilterLfoWaveform() : g->getPitchLfoWaveform();
  const float rate = filter ? g->getFilterLfoRate() : g->getPitchLfoRate();
  const float depth = constrain(filter ? g->getFilterLfoAmt() : g->getPitchLfoAmount(), 0.0f, 1.0f);
  const bool sync = filter ? g->getFilterLfoMidiClockSync() : g->getPitchLfoMidiClockSync();
  const bool retrig = filter ? g->getFilterLfoRetrig() : g->getPitchLfoRetrig();
  const bool retrigPage = filter && page == 2;
  const bool restarts = retrigPage && retrig;
  const float cycles = constrain(rate * LFO_WINDOW, 0.5f, 16.0f);
  const int16_t amp = depth > 0.0f ? (int16_t)lroundf(6.0f + (LFO_AMP_MAX - 6) * sqrtf(depth)) : 0;
  const float cycleW = LFO_N / cycles;

  LfoCache &c = lfoCache;
  if (!c.valid || c.wave != wave || c.cycles != cycles || c.amp != amp || c.restarts != restarts)
  {
    uint8_t next = 1;
    int16_t start = LFO_X0;
    for (int16_t i = 0; i < LFO_N; i++)
    {
      const int16_t x = LFO_X0 + i;
      if (restarts && next < 4 && x >= LFO_RETRIG_AT[next])
        start = LFO_RETRIG_AT[next++];
      c.y[i] = LFO_MID - (int16_t)lroundf(amp * lfoValue(wave, (x - start) / cycleW));
    }
    c.waveStr = getWaveformStr(wave);
    c.waveStr.toUpperCase();
    c.wave = wave;
    c.cycles = cycles;
    c.amp = amp;
    c.restarts = restarts;
    c.valid = true;
  }

  if (filter)
    renderEditFrame("FILTER LFO", 3, page);
  else
    renderEditFrame("PITCH LFO", 4, 3);

  // Centre line and depth guides (BR)
  tft.drawFastHLine(PANEL_X + 6, LFO_MID, PANEL_W - 12, UI_GRID);
  tft.drawFastHLine(PANEL_X + 6, LFO_MID - amp, PANEL_W - 12, UI_DEPTH_EDGE);
  tft.drawFastHLine(PANEL_X + 6, LFO_MID + amp, PANEL_W - 12, UI_DEPTH_EDGE);

  // Captions: waveform (BL) and depth (BR)
  const int16_t capY = restarts ? 81 : 72;
  char buf[40];
  char pct[8]; // one decimal below 10%
  snprintf(pct, sizeof(pct), depth < 0.0995f && depth > 0.0f ? "%.1f%%" : "%.0f%%", depth * 100.0f);
  if (filter)
    snprintf(buf, sizeof(buf), "CUTOFF +/-%s", pct);
  else
    snprintf(buf, sizeof(buf), "+/-%s  %s", pct, retrig ? "RETRIG" : "FREE RUN");

  // Note-on markers (TR) where retrigger restarts the phase; the dotted
  // lines break where they would cross a caption
  if (restarts)
  {
    tft.setFont(Arial_8_Bold);
    const int16_t leftEnd = LFO_X0 - 2 + tft.strPixelLen(c.waveStr.c_str()) + 3;
    const int16_t rightStart = LFO_X0 + LFO_N - 1 - tft.strPixelLen(buf) - 3;
    for (uint8_t k = 0; k < 4; k++)
    {
      const int16_t x = LFO_RETRIG_AT[k];
      const bool underCaption = x < leftEnd || x > rightStart;
      tft.fillTriangle(x - 4, 69, x + 4, 69, x, 75, ENC_TR_COLOUR);
      for (int16_t y = 77; y < 162; y += 4)
        if (!underCaption || y < capY - 2 || y > capY + 9)
          tft.drawFastVLine(x, y, 2, 0x4ACF); // #4A5878
    }
  }

  // Waveform (BL)
  uiAreaFill(LFO_X0, c.y, LFO_N, LFO_MID, ENC_BL_FILL);
  uiCurve(LFO_X0, c.y, LFO_N, ENC_BL_COLOUR, true);

  uiText(c.waveStr, LFO_X0 - 2, capY, Arial_8_Bold, ENC_BL_COLOUR);
  uiText(buf, LFO_X0 + LFO_N - 1, capY, Arial_8_Bold, ENC_BR_COLOUR, ALIGN_RIGHT);

  // Rate (TL) bottom left
  uiText(encMap[ENC_TL].ValueStr, LFO_X0, 179, Arial_8_Bold, ENC_TL_COLOUR);

  if (retrigPage)
  {
    uiText(retrig ? "RETRIG ON  NOTE-ON" : "RETRIG OFF  FREE RUN", LFO_X0 + LFO_N - 1, 179, Arial_8_Bold, ENC_TR_COLOUR, ALIGN_RIGHT);
  }
  else
  {
    // Ruler: a tick at each cycle start, light blue (with half cycles) when synced to MIDI clock (TR)
    const uint16_t tickColour = sync ? ENC_TR_COLOUR : ENC_TL_COLOUR;
    tft.drawFastHLine(LFO_X0, 171, LFO_N, 0x6B4D); // #6A6A6A
    const float step = sync ? cycleW / 2.0f : cycleW;
    uint8_t k = 0;
    for (float x = LFO_X0; x < LFO_X0 + LFO_N + 0.5f && k < 40; x += step, k++)
    {
      const bool whole = !sync || (k % 2) == 0;
      tft.drawFastVLine((int16_t)lroundf(x), whole ? 167 : 169, whole ? 9 : 5, tickColour);
    }
    if (sync)
      snprintf(buf, sizeof(buf), "SYNC %s  MIDI CLK", encMap[ENC_TL].ValueStr.c_str());
    else
      strcpy(buf, "SYNC OFF");
    uiText(buf, LFO_X0 + LFO_N - 1, 179, Arial_8_Bold, ENC_TR_COLOUR, ALIGN_RIGHT);
  }

  renderCorners();
}

// ---------- Noise & Unison page (Osc 3) ----------
// Left: a noise trace in orange, as tall as the noise level (BL), captioned PINK or WHITE by the
// sign of the level. Right: the unison picture (BR): four held notes, each with its oscillators
// in yellow spread apart by the detune (TL); one block a note when unison is off. In chord mode
// a two octave keyboard lights the chord's notes (TL picks the chord).

#define NOISE_X0 14
#define NOISE_PTS 65 // a point every 2px, x 14..142
#define NOISE_MID 126
#define NOISE_AMP 30
#define UNI_CX 238 // centre of the unison blocks
#define UNI_X0 176
#define UNI_X1 300

struct NoiseTrace
{
  bool valid = false;
  int8_t white[NOISE_PTS];
  int8_t pink[NOISE_PTS];
} noiseTrace;

// Fixed seed so the trace doesn't flicker. Pink: the sum of four random rows held for 1, 2, 4
// and 8 points, so it is smoother than white.
FLASHMEM void noiseTraceInit(NoiseTrace &n)
{
  uint32_t seed = 3;
  auto rnd = [&]() -> float
  {
    seed = seed * 1664525u + 1013904223u;
    return (int32_t)seed / 2147483648.0f;
  };
  float white[NOISE_PTS], pink[NOISE_PTS], rows[4] = {0, 0, 0, 0};
  float wPeak = 0.0f, pPeak = 0.0f;
  for (uint8_t i = 0; i < NOISE_PTS; i++)
  {
    white[i] = rnd();
    for (uint8_t r = 0; r < 4; r++)
      if (i % (1 << r) == 0)
        rows[r] = rnd();
    pink[i] = rows[0] + rows[1] + rows[2] + rows[3];
    wPeak = max(wPeak, fabsf(white[i]));
    pPeak = max(pPeak, fabsf(pink[i]));
  }
  for (uint8_t i = 0; i < NOISE_PTS; i++)
  {
    n.white[i] = (int8_t)lroundf(white[i] / wPeak * 127.0f);
    n.pink[i] = (int8_t)lroundf(pink[i] / pPeak * 127.0f);
  }
  n.valid = true;
}

FLASHMEM void renderNoiseUnisonPage()
{
  VoiceGroup *g = groupvec[activeGroupIndex];
  if (!noiseTrace.valid)
    noiseTraceInit(noiseTrace);

  renderEditFrame("NOISE & UNISON", 4, 3);

  // Noise (BL)
  const float pink = g->getPinkNoiseLevel(), white = g->getWhiteNoiseLevel();
  const float level = constrain(pink > 0.0f ? pink : white, 0.0f, 1.0f);
  tft.drawFastHLine(NOISE_X0, NOISE_MID - NOISE_AMP, 130, 0x59C0); // #5A3B00
  tft.drawFastHLine(NOISE_X0, NOISE_MID + NOISE_AMP, 130, 0x59C0);
  tft.drawFastHLine(NOISE_X0, NOISE_MID, 130, UI_GRID);
  if (level <= 0.0f)
  {
    tft.drawFastHLine(NOISE_X0, NOISE_MID, 129, UI_DIM);
    uiText("NOISE OFF", NOISE_X0, 71, Arial_8_Bold, UI_DIM);
  }
  else
  {
    const int8_t *trace = pink > 0.0f ? noiseTrace.pink : noiseTrace.white;
    const float scale = NOISE_AMP * level / 127.0f;
    int16_t py = NOISE_MID - (int16_t)lroundf(trace[0] * scale);
    for (uint8_t i = 1; i < NOISE_PTS; i++)
    {
      const int16_t y = NOISE_MID - (int16_t)lroundf(trace[i] * scale);
      tft.drawLine(NOISE_X0 + (i - 1) * 2, py, NOISE_X0 + i * 2, y, ENC_BL_COLOUR);
      py = y;
    }
    uiText(pink > 0.0f ? "NOISE  PINK" : "NOISE  WHITE", NOISE_X0, 71, Arial_8_Bold, ENC_BL_COLOUR);
  }

  tft.drawFastVLine(160, 76, 103, UI_EDGE);

  // Unison (BR)
  const uint8_t mode = g->params().unisonMode;
  static const char *const MODES[3] = {"UNISON  OFF", "UNISON  DYNAMIC", "UNISON  CHORD"};
  uiText(MODES[min(mode, (uint8_t)2)], 304, 71, Arial_8_Bold, ENC_BR_COLOUR, ALIGN_RIGHT);

  if (mode == 2)
  {
    // Chord: the notes of the chord on two octaves from C
    const uint8_t chord = g->params().chordDetune & 127;
    uint32_t lit = 0;
    for (uint8_t v = 0; v < 12; v++)
      lit |= 1UL << min(CHORD_DETUNE[v][chord], (uint32_t)23);
    static const uint8_t WHITE_SEMI[7] = {0, 2, 4, 5, 7, 9, 11};
    static const uint8_t BLACK_AFTER[5] = {0, 1, 3, 4, 5}; // white key a black key follows
    static const uint8_t BLACK_SEMI[5] = {1, 3, 6, 8, 10};
    const int16_t kx = 175, ky = 92;
    for (uint8_t o = 0; o < 2; o++)
      for (uint8_t k = 0; k < 7; k++)
      {
        const bool on = lit & (1UL << (o * 12 + WHITE_SEMI[k]));
        tft.fillRect(kx + (o * 7 + k) * 9, ky, 8, 44, on ? ENC_BR_COLOUR : UI_PIP_ON);
      }
    for (uint8_t o = 0; o < 2; o++)
      for (uint8_t k = 0; k < 5; k++)
      {
        const bool on = lit & (1UL << (o * 12 + BLACK_SEMI[k]));
        const int16_t x = kx + (o * 7 + BLACK_AFTER[k]) * 9 + 6; // centred on the gap after the white key
        tft.fillRect(x, ky, 5, 27, UI_PANEL);
        if (on)
          tft.fillRect(x + 1, ky, 3, 26, ENC_BR_COLOUR);
      }
    uiText("C", kx + 1, ky + 48, Arial_8_Bold, UI_DIM);
    uiText("C", kx + 63 + 1, ky + 48, Arial_8_Bold, UI_DIM);
    String name = String("CHORD  ") + CDT_STR[chord];
    name.toUpperCase();
    uiText(name, UNI_CX, 177, Arial_8_Bold, ENC_TL_COLOUR, ALIGN_CENTRE);
  }
  else
  {
    // Four notes (one when monophonic), each with its oscillators: 12 voices x 2 oscillators
    // shared between the notes held
    const bool mono = currentPatch.MonophonicMode != 0;
    const uint8_t rows = mono ? 1 : 4;
    const uint8_t count = mode == 0 ? 1 : (mono ? 24 : 6);
    const int16_t bw = count > 6 ? 2 : 4;
    const float step = mode == 0 ? 0.0f : mono ? 3.0f + (currentPatch.Detune & 127) * 2.0f / 127.0f
                                                : 5.0f + (currentPatch.Detune & 127) * 13.0f / 127.0f;
    const float half = (count - 1) * 0.5f;
    char label[4] = "N1";
    for (uint8_t n = 0; n < rows; n++)
    {
      const int16_t y = mono ? 130 : 100 + n * 20;
      tft.drawFastHLine(UNI_X0, y, UNI_X1 - UNI_X0 + 1, UI_GRID);
      label[1] = '1' + n;
      if (!mono)
        uiText(label, UNI_X0, y - 3, Arial_8_Bold, UI_DIM);
      for (uint8_t k = 0; k < count; k++)
        tft.fillRect(UNI_CX - bw / 2 + (int16_t)lroundf((k - half) * step), y - 4, bw, 8, ENC_BR_COLOUR);
      if (count > 1)
      {
        const int16_t s = (int16_t)lroundf(half * step);
        tft.drawFastHLine(UNI_CX - s, y + 7, 2 * s + 1, UI_CAPTION);
      }
    }
    if (mode == 0)
      uiText("ONE VOICE PER NOTE", UNI_CX, 177, Arial_8_Bold, UI_DIM, ALIGN_CENTRE);
    else
      uiText("SPREAD = DETUNE", UNI_CX, 177, Arial_8_Bold, UI_CAPTION, ALIGN_CENTRE);
  }

  renderCorners();
}

// ---------- Osc Effects page (Osc 4) ----------
// Osc 1 (white) and Osc 2 (light blue) as small waves into the effect box (BL: Off, XOR or
// X Mod) and the result in orange. Level bars along the bottom (TR level 1, BR level 2). In
// X Mod the louder oscillator is the carrier and the other modulates it by 1 - its level.

#define FX_IN_X0 14
#define FX_IN_N 71
#define FX_OUT_X0 178
#define FX_OUT_N 129
#define FX_OUT_MID 124
#define FX_OUT_AMP 34

struct OscFxCache
{
  bool valid = false;
  uint32_t waveA = 0, waveB = 0;
  float pwA = 0, pwB = 0, levelA = 0, levelB = 0;
  uint8_t fx = 0;
  int16_t a[FX_IN_N], b[FX_IN_N], out[FX_OUT_N];
} oscFxCache;

FLASHMEM void oscFxCompute(OscFxCache &c)
{
  for (uint16_t i = 0; i < FX_IN_N; i++)
  {
    const float t = (float)i / (FX_IN_N - 1);
    c.a[i] = 98 - (int16_t)lroundf(12.0f * oscWaveValue(c.waveA, fmodf(2.0f * t, 1.0f), c.pwA));
    c.b[i] = 150 - (int16_t)lroundf(12.0f * oscWaveValue(c.waveB, fmodf(3.0f * t, 1.0f), c.pwB));
  }
  float v[FX_OUT_N];
  float peak = 1.0f;
  const bool carrierA = c.levelA > c.levelB; // as VoiceGroup::applyOscLevels
  for (uint16_t i = 0; i < FX_OUT_N; i++)
  {
    const float t = (float)i / (FX_OUT_N - 1);
    const float pa = fmodf(3.0f * t, 1.0f), pb = fmodf(4.5f * t, 1.0f);
    if (c.fx == OSCFXXMOD)
    {
      const float depth = 1.0f - (carrierA ? c.levelB : c.levelA);
      const float mod = carrierA ? oscWaveValue(c.waveB, pb, c.pwB) : oscWaveValue(c.waveA, pa, c.pwA);
      float ph = (carrierA ? 3.0f : 4.5f) * t + 0.4f * depth * mod;
      ph -= floorf(ph);
      v[i] = carrierA ? oscWaveValue(c.waveA, ph, c.pwA) : oscWaveValue(c.waveB, ph, c.pwB);
    }
    else
    {
      const float a = oscWaveValue(c.waveA, pa, c.pwA), b = oscWaveValue(c.waveB, pb, c.pwB);
      v[i] = c.levelA * a + c.levelB * b;
      if (c.fx == OSCFXXOR && c.waveA != WAVEFORM_SILENT && c.waveB != WAVEFORM_SILENT)
        v[i] += (c.levelA + c.levelB) * 0.5f * ((a >= 0.0f) != (b >= 0.0f) ? 1.0f : -1.0f);
    }
    peak = max(peak, fabsf(v[i]));
  }
  for (uint16_t i = 0; i < FX_OUT_N; i++)
    c.out[i] = FX_OUT_MID - (int16_t)lroundf(FX_OUT_AMP * v[i] / peak);
  c.valid = true;
}

FLASHMEM void renderOscFxPage()
{
  VoiceGroup *g = groupvec[activeGroupIndex];
  OscFxCache &c = oscFxCache;
  const uint32_t waveA = g->getWaveShapeA(), waveB = g->getWaveShapeB();
  const float pwA = g->getPwA(), pwB = g->getPwB();
  const float levelA = constrain(g->getOscLevelA(), 0.0f, 1.0f), levelB = constrain(g->getOscLevelB(), 0.0f, 1.0f);
  const uint8_t fx = g->getOscFX();
  if (!c.valid || c.waveA != waveA || c.waveB != waveB || c.pwA != pwA || c.pwB != pwB ||
      c.levelA != levelA || c.levelB != levelB || c.fx != fx)
  {
    c.waveA = waveA;
    c.waveB = waveB;
    c.pwA = pwA;
    c.pwB = pwB;
    c.levelA = levelA;
    c.levelB = levelB;
    c.fx = fx;
    oscFxCompute(c);
  }

  renderEditFrame("OSC EFFECTS", 4, 4);

  // Inputs
  uiText("OSC 1", FX_IN_X0, 71, Arial_8_Bold, ENC_TL_COLOUR);
  uiCurve(FX_IN_X0, c.a, FX_IN_N, waveA == WAVEFORM_SILENT ? UI_DIM : ENC_TL_COLOUR, true);
  uiText("OSC 2", FX_IN_X0, 123, Arial_8_Bold, ENC_TR_COLOUR);
  uiCurve(FX_IN_X0, c.b, FX_IN_N, waveB == WAVEFORM_SILENT ? UI_DIM : ENC_TR_COLOUR, true);

  // The effect (BL)
  tft.drawLine(88, 98, 108, 120, 0x3A09); // #3A424C
  tft.drawLine(88, 150, 108, 128, 0x3A09);
  const bool on = fx == OSCFXXMOD || fx == OSCFXXOR;
  tft.fillRoundRect(108, 110, 44, 28, 3, on ? ENC_BL_TINT : UI_PANEL);
  tft.drawRoundRect(108, 110, 44, 28, 3, on ? ENC_BL_COLOUR : UI_DIM);
  uiText(fx == OSCFXXMOD ? "X MOD" : fx == OSCFXXOR ? "XOR" : "OFF", 130, 120, Arial_8_Bold,
         on ? ENC_BL_COLOUR : UI_DIM, ALIGN_CENTRE);
  tft.drawFastHLine(152, 124, 16, ENC_BL_COLOUR);
  tft.fillTriangle(168, 120, 174, 124, 168, 128, ENC_BL_COLOUR);

  // Output
  uiText(on ? "OUT" : "OUT  MIX", 306, 71, Arial_8_Bold, ENC_BL_COLOUR, ALIGN_RIGHT);
  uiCurve(FX_OUT_X0, c.out, FX_OUT_N, ENC_BL_COLOUR, true);

  // Levels (TR, BR)
  const int16_t wA = (int16_t)lroundf(140 * levelA), wB = (int16_t)lroundf(140 * levelB);
  tft.fillRect(FX_IN_X0 + wA, 172, 140 - wA, 6, UI_TRACK);
  tft.fillRect(FX_IN_X0, 172, wA, 6, ENC_TR_COLOUR);
  tft.fillRect(166 + wB, 172, 140 - wB, 6, UI_TRACK);
  tft.fillRect(166, 172, wB, 6, ENC_BR_COLOUR);
  uiText("LEVEL 1", FX_IN_X0, 181, Arial_8_Bold, ENC_TR_COLOUR);
  uiText("LEVEL 2", 306, 181, Arial_8_Bold, ENC_BR_COLOUR, ALIGN_RIGHT);

  renderCorners();
}

// ---------- Quadrant pages: shared pieces ----------

// Caption "a -> b" with a drawn arrow (the font has no arrow). x is the left or right edge.
FLASHMEM void uiArrowCaption(const char *a, const char *b, int16_t x, int16_t y, uint16_t colour, TextAlign align = ALIGN_LEFT)
{
  const int16_t wa = uiTextWidth(a, Arial_8_Bold), wb = uiTextWidth(b, Arial_8_Bold);
  if (align == ALIGN_RIGHT)
    x -= wa + 20 + wb;
  uiText(a, x, y, Arial_8_Bold, colour);
  tft.drawFastHLine(x + wa + 4, y + 3, 9, colour);
  tft.fillTriangle(x + wa + 13, y, x + wa + 16, y + 3, x + wa + 13, y + 6, colour);
  uiText(b, x + wa + 20, y, Arial_8_Bold, colour);
}

// A mod wheel: a rounded slot filled from the bottom by frac
FLASHMEM void uiWheel(int16_t x, int16_t y, int16_t w, int16_t h, float frac, uint16_t fill, uint16_t edge, uint16_t colour)
{
  tft.fillRoundRect(x, y, w, h, 4, fill);
  tft.drawRoundRect(x, y, w, h, 4, edge);
  const int16_t fh = (int16_t)lroundf(h * constrain(frac, 0.0f, 1.0f));
  if (fh > 0)
    tft.fillRoundRect(x, y + h - fh, w, fh, min((int16_t)2, (int16_t)(fh / 2)), colour);
}

// Envelope shape: the caption and attack and decay mini curves, top left quadrant
#define AMPS_ATT_X0 18
#define AMPS_DEC_X0 84
#define AMPS_MINI_N 61
#define AMPS_MINI_BASE 120
#define AMPS_MINI_H 34

struct EnvShapeMini
{
  bool valid = false;
  uint8_t idx = 0;
  int16_t att[AMPS_MINI_N], dec[AMPS_MINI_N];
  String str;
} ampShapeMini, filterShapeMini;

FLASHMEM void renderEnvShapeMini(EnvShapeMini &m, uint8_t shapeIdx)
{
  shapeIdx = min(shapeIdx, (uint8_t)17);
  if (!m.valid || m.idx != shapeIdx)
  {
    const int8_t shape = ENVSHAPE[shapeIdx];
    const bool expo = shape >= -8 && shape <= 8;
    for (uint8_t i = 0; i < AMPS_MINI_N; i++)
    {
      const float t = (float)i / (AMPS_MINI_N - 1);
      m.att[i] = AMPS_MINI_BASE - (int16_t)lroundf(AMPS_MINI_H * envAttackLevel(t, shape));
      m.dec[i] = AMPS_MINI_BASE - (int16_t)lroundf(AMPS_MINI_H * (expo ? expf(-3.0f * t) : 1.0f - t));
    }
    m.str = String("ENV SHAPE  ") + EnvShapeStr[shapeIdx];
    m.str.toUpperCase();
    if (!expo)
      m.str = "ENV SHAPE  LINEAR";
    m.idx = shapeIdx;
    m.valid = true;
  }
  uiText(m.str, 16, 73, Arial_8_Bold, ENC_TL_COLOUR);
  uiAreaFill(AMPS_ATT_X0, m.att, AMPS_MINI_N, AMPS_MINI_BASE, ENC_TL_TINT);
  uiCurve(AMPS_ATT_X0, m.att, AMPS_MINI_N, ENC_TL_COLOUR, true);
  uiAreaFill(AMPS_DEC_X0, m.dec, AMPS_MINI_N, AMPS_MINI_BASE, ENC_TL_TINT);
  uiCurve(AMPS_DEC_X0, m.dec, AMPS_MINI_N, ENC_TL_COLOUR, true);
}

// The quadrant dividers
FLASHMEM void renderQuadrants()
{
  tft.drawFastVLine(160, 72, 111, UI_EDGE);
  tft.drawFastHLine(12, 127, 297, UI_EDGE);
}

// ---------- Amplifier page 2 ----------
// Quadrants. TL: the envelope shape, attack and decay. BL: velocity to level, the curve the
// amp uses. BR: voice mode chips in the order the encoder steps through them. TR: unused.

#define AMPS_VEL_X0 18
#define AMPS_VEL_N 133
#define AMPS_VEL_BASE 178

struct AmpVelocityCache
{
  bool valid = false;
  uint8_t velSens = 0;
  int16_t vel[AMPS_VEL_N];
} ampVelocityCache;

FLASHMEM void renderAmpVoicePage()
{
  AmpVelocityCache &c = ampVelocityCache;
  const uint8_t velSens = min(currentPatch.VelocitySensitivity, (uint8_t)4);
  if (!c.valid || c.velSens != velSens)
  {
    for (uint8_t i = 0; i < AMPS_VEL_N; i++)
      c.vel[i] = AMPS_VEL_BASE - (int16_t)lroundf(30.0f * VELOCITY[velSens][i * 127 / (AMPS_VEL_N - 1)]);
    c.velSens = velSens;
    c.valid = true;
  }

  renderEditFrame("AMPLIFIER", 3, 2);
  renderQuadrants();

  // Envelope shape (TL)
  renderEnvShapeMini(ampShapeMini, currentPatch.AmpEnvShape);

  // TR is unused
  tft.drawFastHLine(228, 101, 12, 0x3A09); // #3A424C

  // Velocity to level (BL)
  uiArrowCaption("VELOCITY", "LEVEL", 16, 133, ENC_BL_COLOUR);
  tft.drawFastVLine(AMPS_VEL_X0, AMPS_VEL_BASE - 32, 33, 0x3984); // #3A3020
  tft.drawFastHLine(AMPS_VEL_X0, AMPS_VEL_BASE, AMPS_VEL_N, 0x3984);
  uiCurve(AMPS_VEL_X0, c.vel, AMPS_VEL_N, ENC_BL_COLOUR, true);

  // Voice mode (BR), in MonophonicStr order
  uiText("VOICE MODE", 304, 133, Arial_8_Bold, ENC_BR_COLOUR, ALIGN_RIGHT);
  static const char *const MODES[5] = {"POLY", "LAST", "FIRST", "HIGH", "LOW"};
  const uint8_t mono = min(currentPatch.MonophonicMode, (uint8_t)4);
  // Two rows of chips, x 162..306
  for (uint8_t i = 0; i < 5; i++)
  {
    const int16_t x = 162 + (i % 3) * 49, y = 144 + (i / 3) * 19;
    if (i == mono)
    {
      tft.fillRoundRect(x, y, 46, 15, 2, ENC_BR_COLOUR);
      uiText(MODES[i], x + 23, y + 4, Arial_8_Bold, ILI9341_BLACK, ALIGN_CENTRE);
    }
    else
    {
      tft.drawRoundRect(x, y, 46, 15, 2, 0x5AE0); // #5A5A00
      uiText(MODES[i], x + 23, y + 4, Arial_8_Bold, 0x9CEB, ALIGN_CENTRE); // #9A9A5A
    }
  }

  renderCorners();
}

// ---------- Glide page (Amp 3) ----------
// A step from one note to the next in orange, gliding over a time that follows the glide
// encoder (BL, with a bracket), in the glide shape (BR, also as a small yellow curve).

#define GLIDE_X0 44
#define GLIDE_N 251 // x 44..294
#define GLIDE_START 124
#define GLIDE_LOW 156
#define GLIDE_HIGH 100

struct GlideCache
{
  bool valid = false;
  uint8_t glide = 0, shape = 0;
  int16_t len = 0;
  int16_t y[GLIDE_N];
  int16_t mini[41];
} glideCache;

FLASHMEM void renderGlidePage()
{
  GlideCache &c = glideCache;
  const uint8_t glide = currentPatch.Glide & 127;
  const uint8_t shape = currentPatch.GlideShape ? 1 : 0;
  if (!c.valid || c.glide != glide || c.shape != shape)
  {
    c.len = glide ? 4 + glide * 96 / 127 : 0;
    for (int16_t i = 0; i < GLIDE_N; i++)
    {
      const int16_t x = GLIDE_X0 + i;
      float p; // 0 at the first note, 1 at the second
      if (x <= GLIDE_START)
        p = 0.0f;
      else if (x >= GLIDE_START + c.len)
        p = 1.0f;
      else
      {
        const float t = (float)(x - GLIDE_START) / c.len;
        p = shape ? (1.0f - expf(-5.0f * t)) / (1.0f - expf(-5.0f)) : t;
      }
      c.y[i] = GLIDE_LOW - (int16_t)lroundf(p * (GLIDE_LOW - GLIDE_HIGH));
    }
    for (uint8_t i = 0; i < 41; i++)
      c.mini[i] = 132 - (int16_t)lroundf(22.0f * (shape ? 1.0f - expf(-i / 10.0f) : i / 40.0f));
    c.glide = glide;
    c.shape = shape;
    c.valid = true;
  }

  renderEditFrame("GLIDE", 3, 3);

  // Notes
  tft.drawFastHLine(18, GLIDE_LOW, 287, UI_GRID);
  tft.drawFastHLine(18, GLIDE_HIGH, 287, UI_GRID);
  uiText("C3", 18, GLIDE_LOW - 11, Arial_8_Bold, UI_DIM);
  uiText("G3", 18, GLIDE_HIGH - 11, Arial_8_Bold, UI_DIM);
  tft.fillRect(GLIDE_X0, GLIDE_LOW - 3, GLIDE_START - GLIDE_X0, 6, 0x2966);   // #2A2F36
  tft.fillRect(GLIDE_START, GLIDE_HIGH - 3, 294 - GLIDE_START, 6, 0x2966);

  // Glide (BL)
  uiCurve(GLIDE_X0, c.y, GLIDE_N, ENC_BL_COLOUR, true);
  if (c.len > 0)
  {
    tft.drawFastHLine(GLIDE_START, 168, c.len + 1, ENC_BL_COLOUR);
    tft.drawFastVLine(GLIDE_START, 164, 9, ENC_BL_COLOUR);
    tft.drawFastVLine(GLIDE_START + c.len, 164, 9, ENC_BL_COLOUR);
    const String cap = "GLIDE " + encMap[ENC_BL].ValueStr;
    tft.setFont(Arial_8_Bold);
    const int16_t half = tft.strPixelLen(cap.c_str()) / 2;
    uiText(cap, constrain((int16_t)(GLIDE_START + c.len / 2), (int16_t)(GLIDE_X0 + half), (int16_t)(304 - half)), 175, Arial_8_Bold,
           ENC_BL_COLOUR, ALIGN_CENTRE);
  }
  else
    uiText("GLIDE OFF", GLIDE_START, 175, Arial_8_Bold, UI_DIM, ALIGN_CENTRE);

  // Shape (BR)
  uiText(shape ? "SHAPE  EXPONENTIAL" : "SHAPE  LINEAR", 304, 71, Arial_8_Bold, ENC_BR_COLOUR, ALIGN_RIGHT);
  uiCurve(236, c.mini, 41, ENC_BR_COLOUR, true);

  renderCorners();
}

// ---------- Ensemble page (FX 1) ----------
// Three of the ensemble's modulated delay taps as phase-offset sines in orange shades: as many
// cycles as the slow LFO makes in 10s at the rate (BL), as tall as the depth (TL, white
// bracket), starting after a light blue arrow as long as the delay (TR). The dry/wet bar (BR).

#define ENS_MID 116
#define ENS_X1 300 // last column of the sines
#define ENS_N_MAX 283

struct EnsembleCache
{
  bool valid = false;
  uint8_t rate = 0, depth = 0;
  int16_t start = 0, n = 0, amp = 0;
  int16_t y[3][ENS_N_MAX];
} ensembleCache;

// Dry/wet bar along the bottom of an FX panel: wet (0-1) in yellow from the right
FLASHMEM void renderWetBar(float wet, const char *centre, uint16_t centreColour)
{
  wet = constrain(wet, 0.0f, 1.0f);
  const int16_t w = (int16_t)lroundf(286 * wet);
  uiFillRect(18, 172, 286 - w, 8, UI_TRACK);
  uiFillRect(18 + 286 - w, 172, w, 8, ENC_BR_COLOUR);
  uiText("DRY", 18, 161, Arial_8_Bold, UI_DIM);
  char buf[12];
  snprintf(buf, sizeof(buf), "WET %d%%", (int)lroundf(wet * 100.0f));
  uiText(buf, 304, 161, Arial_8_Bold, ENC_BR_COLOUR, ALIGN_RIGHT);
  if (centre)
    uiText(centre, 161, 161, Arial_8_Bold, centreColour, ALIGN_CENTRE);
}

FLASHMEM void renderEnsemblePage()
{
  VoiceGroup *g = groupvec[activeGroupIndex];
  EnsembleCache &c = ensembleCache;
  const uint8_t rate = currentPatch.EnsembleEffectAmt & 127;
  const uint8_t depthValue = currentPatch.EnsembleEffectDepth & 127;
  const float ms = g->getEnsembleEffectDelayMs();
  // Delay arrow: 2-40ms on a log scale
  const int16_t len = constrain((int16_t)lroundf(8.0f + 62.0f * logf(max(ms, 2.0f) / 2.0f) / logf(20.0f)), (int16_t)8, (int16_t)70);
  const int16_t start = 18 + len + 12;
  if (!c.valid || c.rate != rate || c.depth != depthValue || c.start != start)
  {
    // The slow LFO, as AudioEffectEnsemble::lfoRate
    const float slowHz = AUDIO_SAMPLE_RATE_EXACT / ((300.0f / ENSEMBLE_LFO[rate] + 1.0f) * 5880.0f);
    const float cycles = slowHz * 10.0f;
    c.amp = (int16_t)lroundf(4.0f + 18.0f * min(ensembleDepth(depthValue), 2.0f) / 2.0f);
    c.n = min((int16_t)(ENS_X1 - start + 1), (int16_t)ENS_N_MAX);
    for (uint8_t k = 0; k < 3; k++)
      for (int16_t i = 0; i < c.n; i++)
        c.y[k][i] = ENS_MID - (int16_t)lroundf(c.amp * sinf(TWO_PI * (cycles * i / (ENS_X1 - 18) + k / 3.0f)));
    c.rate = rate;
    c.depth = depthValue;
    c.start = start;
    c.valid = true;
  }

  renderEditFrame("ENSEMBLE", 5, 1);
  tft.drawFastHLine(18, ENS_MID, 287, UI_GRID);

  // Delay (TR)
  uiFillRect(18, 79, len, 2, ENC_TR_COLOUR);
  tft.fillTriangle(18 + len, 76, 25 + len, 80, 18 + len, 84, ENC_TR_COLOUR);
  uiText(String("DELAY ") + encMap[ENC_TR].ValueStr, 18, 87, Arial_8_Bold, ENC_TR_COLOUR);

  // Taps (BL), the dimmer ones behind
  uiCurve(c.start, c.y[2], c.n, 0x7A60, false); // #7A4F00
  uiCurve(c.start, c.y[1], c.n, 0xBBA0, false); // #B87700
  uiCurve(c.start, c.y[0], c.n, ENC_BL_COLOUR, true);

  // Depth (TL)
  tft.drawFastVLine(308, ENS_MID - c.amp, 2 * c.amp + 1, ENC_TL_COLOUR);
  tft.drawFastHLine(304, ENS_MID - c.amp, 9, ENC_TL_COLOUR);
  tft.drawFastHLine(304, ENS_MID + c.amp, 9, ENC_TL_COLOUR);
  uiText(String("DEPTH ") + encMap[ENC_TL].ValueStr, 302, 71, Arial_8_Bold, ENC_TL_COLOUR, ALIGN_RIGHT);

  // Rate (BL) and mix (BR)
  String rateStr = String("RATE ") + encMap[ENC_BL].ValueStr;
  renderWetBar(g->getEnsembleEffectMix(), rateStr.c_str(), ENC_BL_COLOUR);

  renderCorners();
}

// ---------- Reverb page (FX 4) ----------
// The tail as decaying orange bars, more of them for a bigger room (BL); a white dashed curve
// for the treble dying away faster with more damping (TL); an inset high-pass curve for the
// bass cut (TR). The dry/wet bar (BR): the mix goes up to 50:50.

#define REV_BASE 156
#define REV_X0 22
#define REV_MAX_BARS 54

struct ReverbCache
{
  bool valid = false;
  uint8_t size = 0, damp = 0, cut = 0;
  uint8_t n = 0;
  float jitter[REV_MAX_BARS]; // fixed, so the bars don't flicker
  int16_t bar[REV_MAX_BARS], env[REV_MAX_BARS], hp[57];
} reverbCache;

FLASHMEM void renderReverbPage()
{
  VoiceGroup *g = groupvec[activeGroupIndex];
  ReverbCache &c = reverbCache;
  const uint8_t size = currentPatch.ReverbEffectTime & 127;
  const uint8_t damp = currentPatch.ReverbEffectDamping & 127;
  const uint8_t cut = currentPatch.ReverbEffectBassCut & 127;
  if (!c.valid || c.size != size || c.damp != damp || c.cut != cut)
  {
    if (!c.valid)
    {
      uint32_t seed = 7;
      for (uint8_t i = 0; i < REV_MAX_BARS; i++)
      {
        seed = seed * 1664525u + 1013904223u;
        c.jitter[i] = 0.6f + 0.4f * (seed >> 8) / 16777216.0f;
      }
    }
    c.n = (uint8_t)min(6 + (int)lroundf(48.0f * constrain(LINEAR[size], 0.0f, 1.0f)), REV_MAX_BARS);
    const float k = 3.2f + 6.0f * damp / 128.0f; // treble decay
    for (uint8_t i = 0; i < c.n; i++)
    {
      c.bar[i] = (int16_t)lroundf(70.0f * expf(-3.2f * i / c.n) * c.jitter[i]);
      c.env[i] = REV_BASE - (int16_t)lroundf(70.0f * expf(-k * i / c.n));
    }
    const float tau = 2.0f + 20.0f * cut / 128.0f; // a slower rise for more bass cut
    for (uint8_t i = 0; i < 57; i++)
      c.hp[i] = 110 - (int16_t)lroundf(22.0f * (1.0f - expf(-i / tau)));
    c.size = size;
    c.damp = damp;
    c.cut = cut;
    c.valid = true;
  }

  renderEditFrame("REVERB", 5, 4);

  // Tail (BL)
  for (uint8_t i = 0; i < c.n; i++)
    if (c.bar[i] > 0)
      uiFillRect(REV_X0 + i * 5, REV_BASE - c.bar[i], 3, c.bar[i], ENC_BL_COLOUR);
  tft.drawFastHLine(18, REV_BASE, 287, 0x3A09); // #3A424C

  // Treble damping (TL): dashes, 3 of every 5 pixels
  for (uint8_t i = 0; i + 1 < c.n; i++)
  {
    const int16_t x = REV_X0 + i * 5;
    const int16_t y1 = c.env[i] + (c.env[i + 1] - c.env[i]) * 3 / 5;
    tft.drawLine(x, c.env[i], x + 3, y1, ENC_TL_COLOUR);
  }

  // Captions: room (BL) and damping (TL), the damping at the end of the tail
  const String room = String("ROOM ") + encMap[ENC_BL].ValueStr;
  const int16_t roomW = uiText(room, REV_X0, 71, Arial_8_Bold, ENC_BL_COLOUR);
  const String dampStr = String("HF DAMP ") + encMap[ENC_TL].ValueStr;
  tft.setFont(Arial_8_Bold);
  const int16_t dampW = tft.strPixelLen(dampStr.c_str());
  const int16_t dampRight = min(max((int16_t)(REV_X0 + c.n * 5 - 2), (int16_t)(REV_X0 + roomW + 10 + dampW)), (int16_t)232);
  uiText(dampStr, dampRight, 71, Arial_8_Bold, ENC_TL_COLOUR, ALIGN_RIGHT);

  // Bass cut (TR)
  tft.fillRoundRect(240, 80, 64, 36, 3, 0x0883); // #0E131A
  tft.drawRoundRect(240, 80, 64, 36, 3, ENC_TR_TINT);
  uiCurve(244, c.hp, 57, ENC_TR_COLOUR, true);
  uiText(String("BASS CUT ") + encMap[ENC_TR].ValueStr, 272, 120, Arial_8_Bold, ENC_TR_COLOUR, ALIGN_CENTRE);

  // Mix (BR)
  renderWetBar(g->getReverbEffectMix() / 2.0f, nullptr, 0);

  renderCorners();
}

// ---------- Delay page (FX 2) ----------
// The echoes as orange bars, spaced by the delay time (BL), left above the line and right below
// it. A white dashed curve for the feedback (TL). Between DRY and WET: the tempo sync
// (TR). The dry/wet bar (BR): the mix goes up to 50:50.

#define DLY_MID 116
#define DLY_X0 30
#define DLY_X1 300
#define DLY_H 30 // height of the dry signal

FLASHMEM void renderDelayPage()
{
  VoiceGroup *g = groupvec[activeGroupIndex];
  const float ms = g->getDelayEffectTime();
  const float fb = delayFeedback(currentPatch.DelayEffectFeedback);
  // Spacing: 20ms to the longest, on a log scale
  const float step = 9.0f + 51.0f * constrain(logf(max(ms, 20.0f) / 20.0f) / logf(DELAY_MAX_MS / 20.0f), 0.0f, 1.0f);

  renderEditFrame("DELAY", 5, 2);

  tft.drawFastHLine(18, DLY_MID, 287, 0x3A09); // #3A424C
  uiText("L", 18, 96, Arial_8_Bold, UI_DIM);
  uiText("R", 18, 128, Arial_8_Bold, UI_DIM);

  // The note, on both sides
  uiFillRect(DLY_X0, DLY_MID - DLY_H, 4, 2 * DLY_H + 1, ILI9341_WHITE);

  // Echoes (BL) and the feedback curve (TL)
  float level = 1.0f;
  float x = DLY_X0 + step;
  for (uint8_t i = 0; x + 4 <= DLY_X1; i++, x += step)
  {
    const int16_t h = (int16_t)lroundf(DLY_H * level);
    if (h < 1)
      break;
    const int16_t bx = (int16_t)lroundf(x);
    if (i % 2 == 0)
      uiFillRect(bx, DLY_MID - h, 4, h, ENC_BL_COLOUR);
    else
      uiFillRect(bx, DLY_MID + 1, 4, h, ENC_BL_COLOUR);
    const float nextLevel = level * fb;
    // Dashes, a few pixels above the bars
    const int16_t span = (int16_t)step;
    for (int16_t dx = 0; dx + 3 <= span && bx + dx + 3 < DLY_X1; dx += 6)
    {
      const float at = level + (nextLevel - level) * dx / step;
      tft.drawFastHLine(bx + dx, DLY_MID - 4 - (int16_t)lroundf(DLY_H * at), 3, ENC_TL_COLOUR);
    }
    level = nextLevel;
  }

  // Captions: time (BL), with the ms a division comes to, and feedback (TL)
  char buf[32];
  if (currentPatch.DelayEffectSync > 0)
    snprintf(buf, sizeof(buf), "TIME %s  %d ms", encMap[ENC_BL].ValueStr.c_str(), (int)lroundf(ms));
  else
    snprintf(buf, sizeof(buf), "TIME %s", encMap[ENC_BL].ValueStr.c_str());
  uiText(buf, 18, 71, Arial_8_Bold, ENC_BL_COLOUR);
  uiText(String("FEEDBACK ") + encMap[ENC_TL].ValueStr, 304, 71, Arial_8_Bold, ENC_TL_COLOUR, ALIGN_RIGHT);

  // Sync (TR) and mix (BR)
  if (currentPatch.DelayEffectSync > 0)
    snprintf(buf, sizeof(buf), "SYNC %.1f BPM", 60.0f / delayBeatSeconds);
  else
    snprintf(buf, sizeof(buf), "SYNC OFF");
  renderWetBar(g->getDelayEffectMix() / 2.0f, buf, ENC_TR_COLOUR);

  renderCorners();
}

// ---------- Delay page 2 (FX 3) and reverb page 2 (FX 5) ----------
// Quadrants mirroring the encoders.

#define FXQ_N 137     // columns of a quadrant's picture
#define FXQ_XL 16     // first column, left
#define FXQ_XR 168    // first column, right
#define FXQ_TOP 122   // baseline, top quadrants
#define FXQ_BOT 180   // baseline, bottom quadrants

// A one-pole filter's response, 20Hz - 11kHz: low-pass at hz, or high-pass (0 is off).
// floorLevel is what is left of the part cut off (a shelf).
FLASHMEM void renderOnePole(int16_t x0, float hz, bool highPass, float floorLevel, uint16_t colour, uint16_t tint)
{
  int16_t y[FXQ_N];
  for (int16_t i = 0; i < FXQ_N; i++)
  {
    const float f = 20.0f * powf(550.0f, i / (float)(FXQ_N - 1));
    float level = 1.0f;
    if (hz > 0.0f)
    {
      const float r = f / hz;
      level = 1.0f / sqrtf(1.0f + r * r);
      if (highPass)
        level *= r;
      level = floorLevel + (1.0f - floorLevel) * level;
    }
    // 24dB from top to bottom
    const float db = 20.0f * log10f(max(level, 0.001f));
    y[i] = FXQ_TOP - (int16_t)lroundf(30.0f * max(1.0f + db / 24.0f, 0.0f));
  }
  uiAreaFill(x0, y, FXQ_N, FXQ_TOP, tint);
  uiCurve(x0, y, FXQ_N, colour, true);
}

// Two sines a quarter cycle apart (the two sides), as high as the modulation is deep
FLASHMEM void renderModWaves(int16_t x0, float depth, uint16_t dim, uint16_t colour)
{
  const int16_t mid = 162;
  tft.drawFastHLine(x0, mid, FXQ_N, UI_GRID);
  int16_t a[FXQ_N], b[FXQ_N];
  for (int16_t i = 0; i < FXQ_N; i++)
  {
    const float p = 2.0f * TWO_PI * i / (FXQ_N - 1);
    a[i] = mid - (int16_t)lroundf(16.0f * depth * sinf(p));
    b[i] = mid - (int16_t)lroundf(16.0f * depth * cosf(p));
  }
  uiCurve(x0, b, FXQ_N, dim, false);
  uiCurve(x0, a, FXQ_N, colour, true);
}

FLASHMEM void renderDelayPage2()
{
  renderEditFrame("DELAY", 5, 3);
  renderQuadrants();

  // Low cut (TL) and tone (TR) of every echo
  const float cut = delayLowCutHz(currentPatch.DelayEffectLowCut);
  uiText(String("LOW CUT ") + encMap[ENC_TL].ValueStr, 16, 73, Arial_8_Bold, cut > 0.0f ? ENC_TL_COLOUR : UI_DIM);
  renderOnePole(FXQ_XL, cut, true, 0.0f, ENC_TL_COLOUR, ENC_TL_TINT);
  const float hz = delayToneHz(currentPatch.DelayEffectTone);
  uiText(String("TONE ") + encMap[ENC_TR].ValueStr, 304, 73, Arial_8_Bold, ENC_TR_COLOUR, ALIGN_RIGHT);
  renderOnePole(FXQ_XR, hz >= 10000.0f ? 0.0f : hz, false, 0.0f, ENC_TR_COLOUR, ENC_TR_TINT);

  // Modulation (BL)
  const uint8_t mod = currentPatch.DelayEffectMod & 127;
  uiText(String("MOD ") + encMap[ENC_BL].ValueStr, 16, 133, Arial_8_Bold, mod ? ENC_BL_COLOUR : UI_DIM);
  renderModWaves(FXQ_XL, mod / 127.0f, 0x7A60, ENC_BL_COLOUR); // #7A4F00

  // Width (BR): the echoes either side of the centre, getting quieter downwards
  const float width = (currentPatch.DelayEffectWidth & 127) / 127.0f;
  uiText(String("WIDTH ") + encMap[ENC_BR].ValueStr, 304, 133, Arial_8_Bold, ENC_BR_COLOUR, ALIGN_RIGHT);
  const int16_t centre = 236;
  tft.drawFastVLine(centre, 147, 33, UI_DIM);
  uiText("L", 168, 158, Arial_8_Bold, UI_DIM);
  uiText("R", 304, 158, Arial_8_Bold, UI_DIM, ALIGN_RIGHT);
  for (uint8_t i = 0; i < 4; i++)
  {
    const int16_t w = 14 - 3 * i;
    const int16_t x = centre + (int16_t)lroundf((i % 2 ? 44.0f : -44.0f) * width);
    uiFillRect(x - w / 2, 148 + i * 8, w, 5, ENC_BR_COLOUR);
  }

  renderCorners();
}

FLASHMEM void renderReverbPage2()
{
  renderEditFrame("REVERB", 5, 5);
  renderQuadrants();

  // Diffusion (TL): few strong reflections, filling in to a smooth tail
  const float diff = (currentPatch.ReverbEffectDiffusion & 127) / 127.0f;
  uiText(String("DIFFUSION ") + encMap[ENC_TL].ValueStr, 16, 73, Arial_8_Bold, ENC_TL_COLOUR);
  for (uint8_t i = 0; i < 34; i++)
  {
    const float h = 32.0f * expf(-1.8f * i / 34.0f) * (i % 5 == 0 ? 1.0f : 0.9f * diff);
    const int16_t hh = (int16_t)lroundf(h);
    if (hh > 0)
      uiFillRect(FXQ_XL + i * 4, FXQ_TOP - hh, 2, hh, ENC_TL_COLOUR);
  }
  tft.drawFastHLine(FXQ_XL, FXQ_TOP, FXQ_N, UI_GRID);

  // Tone (TR): the shelf of the reverb's output filter, about 740Hz
  uiText(String("TONE ") + encMap[ENC_TR].ValueStr, 304, 73, Arial_8_Bold, ENC_TR_COLOUR, ALIGN_RIGHT);
  renderOnePole(FXQ_XR, 740.0f, false, reverbTone(currentPatch.ReverbEffectTone), ENC_TR_COLOUR, ENC_TR_TINT);

  // Pre-delay (BL): the note, the gap, then the reverb
  const float ms = reverbPreDelayMs(currentPatch.ReverbEffectPreDelay);
  uiText(String("PRE-DELAY ") + encMap[ENC_BL].ValueStr, 16, 133, Arial_8_Bold, ENC_BL_COLOUR);
  uiFillRect(FXQ_XL, FXQ_BOT - 32, 3, 32, ILI9341_WHITE);
  const int16_t start = FXQ_XL + 5 + (int16_t)lroundf(ms * 0.7f);
  if (start > FXQ_XL + 10)
    tft.drawFastHLine(FXQ_XL + 5, FXQ_BOT - 16, start - FXQ_XL - 7, ENC_BL_COLOUR);
  for (int16_t x = start; x + 2 <= FXQ_XL + FXQ_N; x += 4)
  {
    const int16_t h = (int16_t)lroundf(26.0f * expf(-(x - start) / 40.0f));
    if (h > 0)
      uiFillRect(x, FXQ_BOT - h, 2, h, ENC_BL_COLOUR);
  }
  tft.drawFastHLine(FXQ_XL, FXQ_BOT, FXQ_N, UI_GRID);

  // Modulation (BR)
  const uint8_t mod = currentPatch.ReverbEffectMod & 127;
  uiText(String("MOD ") + encMap[ENC_BR].ValueStr, 304, 133, Arial_8_Bold, mod ? ENC_BR_COLOUR : UI_DIM, ALIGN_RIGHT);
  renderModWaves(FXQ_XR, mod / 127.0f, 0x7BC0, ENC_BR_COLOUR); // #7A7A00

  renderCorners();
}

// ---------- Osc Pitch page (Osc Mod 4) ----------
// Quadrants mirroring the encoders. TL: the pitch envelope, which is the filter envelope's
// shape, up or down by the amount. TR: pitch LFO retrigger OFF / ON. BL: the bend range on a
// +/-12 semitone ruler. BR: the mod wheel's depth, which it adds to the pitch LFO (vibrato).

#define PENV_X0 16
#define PENV_N 137 // x 16..152
#define PENV_MID 103
#define PENV_XS1 111 // end of the sustain

struct PitchEnvCache
{
  bool valid = false;
  uint8_t a = 0, d = 0, r = 0, shapeIdx = 0, amount = 0;
  float s = 0.0f;
  int16_t y[PENV_N];
} pitchEnvCache;

FLASHMEM void renderOscPitchPage()
{
  VoiceGroup *g = groupvec[activeGroupIndex];
  PitchEnvCache &c = pitchEnvCache;
  const uint8_t a = currentPatch.FilterAttack & 127, d = currentPatch.FilterDecay & 127, r = currentPatch.FilterRelease & 127;
  const float s = constrain(g->getFilterSustain(), 0.0f, 1.0f);
  const uint8_t shapeIdx = min(currentPatch.FilterEnvShape, (uint8_t)17);
  const uint8_t amount = currentPatch.PitchEnv & 127;
  const float amt = constrain(g->getPitchEnvelope(), -1.0f, 1.0f);
  if (!c.valid || c.a != a || c.d != d || c.r != r || c.s != s || c.shapeIdx != shapeIdx || c.amount != amount)
  {
    // The filter envelope as the Filter Envelope page draws it, in a quarter of the width
    const int8_t shape = ENVSHAPE[shapeIdx];
    const bool expo = shape >= -8 && shape <= 8;
    const int16_t aw = a * 29 / 127, dw = d * 33 / 127, rw = r * 40 / 127;
    const int16_t xA1 = PENV_X0 + aw, xD1 = xA1 + dw, xR1 = PENV_XS1 + rw;
    auto decay = [&](int16_t x) -> float
    {
      if (expo)
        return dw > 0 ? s + (1.0f - s) * expf(-2.0f * (x - xA1) / dw) : s;
      return x < xD1 ? 1.0f - (1.0f - s) * (x - xA1) / dw : s;
    };
    const float relStart = decay(PENV_XS1);
    const float h = 18.0f * sqrtf(fabsf(amt)) * (amt < 0.0f ? -1.0f : 1.0f);
    for (int16_t i = 0; i < PENV_N; i++)
    {
      const int16_t x = PENV_X0 + i;
      float level;
      if (x <= xA1)
        level = aw > 0 ? envAttackLevel((float)(x - PENV_X0) / aw, shape) : 1.0f;
      else if (x <= PENV_XS1)
        level = decay(x);
      else if (expo)
        level = rw > 0 ? relStart * expf(-2.0f * (x - PENV_XS1) / rw) : 0.0f;
      else
        level = x < xR1 ? relStart * (1.0f - (float)(x - PENV_XS1) / rw) : 0.0f;
      c.y[i] = PENV_MID - (int16_t)lroundf(h * constrain(level, 0.0f, 1.0f));
    }
    c.a = a;
    c.d = d;
    c.r = r;
    c.s = s;
    c.shapeIdx = shapeIdx;
    c.amount = amount;
    c.valid = true;
  }

  renderEditFrame("OSC PITCH", 4, 4);
  renderQuadrants();

  // Pitch envelope (TL)
  char buf[32];
  snprintf(buf, sizeof(buf), amt > 0.0f ? "PITCH ENV +%.2f" : "PITCH ENV %.2f", amt);
  uiText(buf, 16, 73, Arial_8_Bold, ENC_TL_COLOUR);
  uiText("F.ENV", 152, 73, Arial_8_Bold, UI_DIM, ALIGN_RIGHT);
  tft.drawFastHLine(PENV_X0, PENV_MID, PENV_N, UI_GRID);
  if (amt == 0.0f)
    tft.drawFastHLine(PENV_X0, PENV_MID, PENV_N, UI_DIM);
  else
  {
    uiAreaFill(PENV_X0, c.y, PENV_N, PENV_MID, ENC_TL_TINT);
    uiCurve(PENV_X0, c.y, PENV_N, ENC_TL_COLOUR, true);
  }

  // Pitch LFO retrigger (TR)
  uiText("PITCH LFO RETRIG", 304, 73, Arial_8_Bold, ENC_TR_COLOUR, ALIGN_RIGHT);
  const bool retrig = g->getPitchLfoRetrig();
  static const char *const STATES[2] = {"OFF", "ON"};
  for (uint8_t i = 0; i < 2; i++)
  {
    const int16_t x = 200 + i * 54;
    if ((i == 1) == retrig)
    {
      tft.fillRoundRect(x, 92, 48, 16, 2, ENC_TR_COLOUR);
      uiText(STATES[i], x + 24, 96, Arial_8_Bold, ILI9341_BLACK, ALIGN_CENTRE);
    }
    else
    {
      tft.drawRoundRect(x, 92, 48, 16, 2, 0x29A9);                     // #2A3448
      uiText(STATES[i], x + 24, 96, Arial_8_Bold, 0x4ACF, ALIGN_CENTRE); // #4A5878
    }
  }

  // Bend range (BL), +/-12 semitones
  const uint8_t bend = min(currentPatch.PitchBend, (uint8_t)12);
  if (bend == 0)
    uiText("PITCH BEND OFF", 16, 133, Arial_8_Bold, UI_DIM);
  else
  {
    snprintf(buf, sizeof(buf), "PITCH BEND +/-%d", bend);
    uiText(buf, 16, 133, Arial_8_Bold, ENC_BL_COLOUR);
  }
  tft.drawFastHLine(16, 162, 137, 0x3984); // #3A3020
  for (int8_t st = -12; st <= 12; st++)
  {
    const int16_t x = 84 + (int16_t)lroundf(st * 5.5f);
    tft.drawFastVLine(x, st % 12 ? 159 : 155, st % 12 ? 7 : 11, 0x49C4); // #4A3B20
  }
  if (bend > 0)
  {
    const int16_t half = (int16_t)lroundf(bend * 5.5f);
    uiFillRect(84 - half, 159, 2 * half, 6, ENC_BL_COLOUR);
  }
  uiFillRect(83, 154, 2, 14, ENC_TL_COLOUR);

  // Mod wheel to the pitch LFO (BR)
  uiArrowCaption("MOD WHEEL", "PITCH LFO", 304, 133, ENC_BR_COLOUR, ALIGN_RIGHT);
  const float depth = g->getPitchModWheelDepth();
  uiWheel(227, 142, 18, 36, depth, 0x18C0, 0x4A40, ENC_BR_COLOUR); // #1A1A00, #4A4A00
  snprintf(buf, sizeof(buf), "%d%%", (int)lroundf(depth * 100.0f));
  uiText(buf, 256, 157, Arial_8_Bold, ENC_BR_COLOUR);

  renderCorners();
}

// ---------- Filter Mod page 3 ----------
// Quadrants. TL: the filter envelope shape. TR: the mod wheel's depth on the cutoff. BL: how
// velocity moves the cutoff (the curve the voices use). BR: key tracking as a slope over a
// keyboard, with full tracking dashed.

#define FVEL_X0 18
#define FVEL_N 133
#define FVEL_MID 162

struct FilterVelocityCache
{
  bool valid = false;
  uint8_t sens = 0;
  int16_t y[FVEL_N];
} filterVelocityCache;

FLASHMEM void renderFilterModPage3()
{
  VoiceGroup *g = groupvec[activeGroupIndex];
  FilterVelocityCache &c = filterVelocityCache;
  const uint8_t sens = min(currentPatch.FilterVelocitySensitivity, (uint8_t)4);
  if (!c.valid || c.sens != sens)
  {
    // As Voice::noteOn: -1..1 from the velocity curve, none when off
    for (uint8_t i = 0; i < FVEL_N; i++)
    {
      const float v = sens ? 2.0f * VELOCITY[sens][i * 127 / (FVEL_N - 1)] - 1.0f : 0.0f;
      c.y[i] = FVEL_MID - (int16_t)lroundf(15.0f * v);
    }
    c.sens = sens;
    c.valid = true;
  }

  renderEditFrame("FILTER MOD", 3, 3);
  renderQuadrants();

  // Envelope shape (TL)
  renderEnvShapeMini(filterShapeMini, currentPatch.FilterEnvShape);

  // Mod wheel to the cutoff (TR)
  uiArrowCaption("MOD WHEEL", "CUTOFF", 304, 73, ENC_TR_COLOUR, ALIGN_RIGHT);
  const float depth = constrain(g->getfilterModWheelDepth(), 0.0f, 1.0f);
  uiWheel(204, 88, 18, 34, depth, 0x0883, ENC_TR_TINT, ENC_TR_COLOUR); // #0E131A
  char buf[24];
  snprintf(buf, sizeof(buf), "%d%%", (int)lroundf(depth * 100.0f));
  uiText(buf, 234, 102, Arial_8_Bold, ENC_TR_COLOUR);

  // Velocity to cutoff (BL)
  uiArrowCaption("VELOCITY", "CUTOFF", 16, 133, sens ? ENC_BL_COLOUR : UI_DIM);
  tft.drawFastVLine(FVEL_X0, 146, 33, 0x3984); // #3A3020
  tft.drawFastHLine(FVEL_X0, 178, FVEL_N, 0x3984);
  uiCurve(FVEL_X0, c.y, FVEL_N, sens ? ENC_BL_COLOUR : UI_DIM, true);
  uiText("VEL", FVEL_X0 + FVEL_N - 1, 170, Arial_8_Bold, 0x6A84, ALIGN_RIGHT); // #6A5320

  // Key tracking (BR) over 14 keys
  const float kt = constrain(LINEAR[currentPatch.KeyTracking & 127], 0.0f, 1.0f);
  snprintf(buf, sizeof(buf), "KEY TRACK %d%%", (int)lroundf(kt * 100.0f));
  uiText(buf, 304, 133, Arial_8_Bold, ENC_BR_COLOUR, ALIGN_RIGHT);
  for (uint8_t i = 0; i < 14; i++)
    uiFillRect(168 + i * 10, 172, 9, 8, 0x2945); // #2A2A2A
  for (int16_t x = 168; x < 308; x += 4) // full tracking, dashed
    tft.drawLine(x, 168 - (x - 168) * 26 / 140, x + 1, 168 - (x + 1 - 168) * 26 / 140, 0x4A40);
  const int16_t yEnd = 168 - (int16_t)lroundf(26.0f * kt);
  uiThickLine(168, 168, 308, yEnd, ENC_BR_COLOUR);

  renderCorners();
}

// ---------- Arpeggiator pages ----------
// Page 1, while the arpeggio plays: the last 16 notes it played (arpHistory), oldest on the
// left, in rows by pitch with their names, the newest (sounding) one white. The beat lines
// scroll with the notes.
// Page 1 otherwise, captioned EXAMPLE: the order the style plays an example chord in (C E G C,
// base octave), 16 steps in light blue, worked out with the arpeggiator's own rules (Up & Down
// repeats the top and bottom notes, Bounce doesn't). The white step moves at the tempo and
// division. Steps after the last cycle are dim.
// Either way, orange ticks mark the beats for the division.
// Page 2: a four octave keyboard with the octaves the arpeggio covers as a white bar (range,
// TL) from the basis octave (light blue pointer, TR), relative to the octave played. While the
// arpeggio has notes, the keys it plays are lit light blue: the notes held, in each octave of
// the range, relative to the octave of the lowest one.

#define ARP_GX0 34 // grid x 34..302, a step every 16.75 px
#define ARP_GX1 302

FLASHMEM int16_t arpStepX(uint8_t s) { return ARP_GX0 + s * 67 / 4; }

// Steps the style plays in one cycle, as noteOnRoutine counts them (4 notes, base octave)
FLASHMEM uint8_t arpCycleSteps(uint8_t style)
{
  switch (style)
  {
  case BOUNCE:
    return 7;
  case UPDOWN:
    return 8;
  default:
    return 4;
  }
}

// Caption for the cycles setting
FLASHMEM const char *arpCyclesCaption(uint8_t cycles)
{
  static const char *const STR[5] = {"REPEAT", "1 CYCLE", "2 CYCLES", "3 CYCLES", "HOLD"};
  return STR[min(cycles, (uint8_t)4)];
}

// Beat lines and the step ticks below the grid. first: the arpeggio step the first column is
FLASHMEM void renderArpBeats(uint32_t first, uint8_t ppq)
{
  for (uint8_t st = 0; st <= 16; st++)
  {
    const bool beat = ((first + st) * ppq) % 24 == 0;
    const int16_t x = st == 16 ? ARP_GX1 : arpStepX(st);
    if (beat && st < 16)
      tft.drawFastVLine(x, 76, 77, 0x1904);
    tft.drawFastVLine(x, 162, beat ? 8 : 4, 0xB3A0);
  }
  tft.drawFastHLine(ARP_GX0, 162, ARP_GX1 - ARP_GX0 + 1, 0xB3A0);
}

// The example chord, in the order the style plays it
FLASHMEM void renderArpExample(uint8_t style, uint8_t ppq)
{
  // Row (0 = C3 .. 3 = C4) of each step
  static const uint8_t BOUNCE_ROWS[6] = {0, 1, 2, 3, 2, 1};
  static const uint8_t UPDOWN_ROWS[8] = {0, 1, 2, 3, 3, 2, 1, 0};
  static const uint8_t ORDER_ROWS[4] = {1, 0, 2, 3}; // played E, C, G, C
  static const uint8_t RANDOM_ROWS[16] = {2, 0, 3, 1, 1, 3, 0, 2, 3, 2, 0, 0, 1, 3, 2, 1};
  static const char *const ROW_STR[4] = {"C3", "E3", "G3", "C4"};

  // Note rows and beat lines
  for (uint8_t r = 0; r < 4; r++)
  {
    const int16_t cy = 144 - r * 18;
    uiFillRect(ARP_GX0, cy - 8, ARP_GX1 - ARP_GX0, 16, 0x0883);
    uiText(ROW_STR[r], 14, cy - 4, Arial_8_Bold, UI_DIM);
  }
  renderArpBeats(0, ppq);
  uiText("EXAMPLE", ARP_GX0, 67, Arial_8_Bold, UI_DIM);

  // Steps: the played ones light blue, the current one white, past the last cycle dim
  const uint8_t played = (arpCycles == ARP_INF || arpCycles == ARP_HOLD) ? 16 : min(16, arpCycleSteps(style) * arpCycles);
  const float stepMs = 60000.0f / max(currentSequence.bpm, 1.0f) * ppq / 24.0f;
  const uint8_t current = (uint8_t)((uint32_t)(millis() / max(stepMs, 1.0f)) % played);
  for (uint8_t st = 0; st < 16; st++)
  {
    uint8_t row;
    switch (style)
    {
    case DOWN:
      row = 3 - st % 4;
      break;
    case BOUNCE:
      row = BOUNCE_ROWS[st % 6];
      break;
    case UPDOWN:
      row = UPDOWN_ROWS[st % 8];
      break;
    case RANDOMPLAY:
      row = RANDOM_ROWS[st];
      break;
    case PLAYORDER:
      row = ORDER_ROWS[st % 4];
      break;
    default:
      row = st % 4;
      break;
    }
    const int16_t x = arpStepX(st) + 3, y = 139 - row * 18;
    const uint16_t colour = st >= played ? ENC_TR_TINT : st == current ? ILI9341_WHITE : ENC_TR_COLOUR;
    tft.fillRoundRect(x, y, 11, 10, 2, colour);
  }
}

// Momentum's name for a MIDI note: note 60 is C3
FLASHMEM void arpNoteName(uint8_t note, char *out)
{
  static const char *const NAMES[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  sprintf(out, "%s%d", NAMES[note % 12], note / 12 - 2);
}

// The notes the arpeggio played last, oldest first, in rows by pitch
FLASHMEM void renderArpLive(uint8_t ppq)
{
  const uint32_t count = arpHistoryCount; // Once: the main loop adds notes meanwhile
  const uint8_t n = (uint8_t)min(count, (uint32_t)ARP_HISTORY);
  uint8_t notes[ARP_HISTORY], pitches[ARP_HISTORY];
  uint8_t k = 0; // different pitches, sorted low to high
  for (uint8_t i = 0; i < n; i++)
  {
    const uint8_t note = arpHistory[(count - n + i) % ARP_HISTORY];
    notes[i] = note;
    uint8_t j = 0;
    while (j < k && pitches[j] < note)
      j++;
    if (j < k && pitches[j] == note)
      continue;
    for (uint8_t m = k; m > j; m--)
      pitches[m] = pitches[m - 1];
    pitches[j] = note;
    k++;
  }

  // Rows evenly spaced, at most 18 px apart, centred in y 90..144 (as the example's four)
  const int16_t pitch = k > 1 ? min(18, 54 / (k - 1)) : 0;
  const int16_t base = 144 - (54 - (k - 1) * pitch) / 2;
  const int16_t gap = k > 1 ? pitch : 18; // room for each row
  const int16_t h = gap >= 12 ? 10 : max((int16_t)2, gap);
  const bool allNames = gap >= 10;
  char name[6];
  for (uint8_t r = 0; r < k; r++)
  {
    const int16_t cy = base - r * pitch;
    if (allNames)
      uiFillRect(ARP_GX0, cy - min(8, gap / 2 - 1), ARP_GX1 - ARP_GX0, min(16, gap - 2), 0x0883);
    if (allNames || r == 0 || r == k - 1)
    {
      arpNoteName(pitches[r], name);
      uiText(name, 14, cy - 4, Arial_8_Bold, UI_DIM);
    }
  }
  renderArpBeats(count - n, ppq);

  // Steps: light blue, the newest (sounding) one white
  for (uint8_t i = 0; i < n; i++)
  {
    uint8_t r = 0;
    while (pitches[r] != notes[i])
      r++;
    const int16_t x = arpStepX(i) + 3, y = base - r * pitch - h / 2;
    const uint16_t colour = i == n - 1 ? ILI9341_WHITE : ENC_TR_COLOUR;
    if (h >= 6)
      tft.fillRoundRect(x, y, 11, h, 2, colour);
    else
      uiFillRect(x, y, 11, h, colour);
  }
}

FLASHMEM void renderArpPage1()
{
  const uint8_t style = min(arpStyle, (uint8_t)5);
  const uint8_t division = min(arpDivision, (uint8_t)9);
  const uint8_t ppq = ARP_DIVISION_24PPQ[division];

  renderEditFrame("ARPEGGIATOR", 2, 1);
  if (arpRunning && getNotesInArp() > 0 && arpHistoryCount > 0)
    renderArpLive(ppq);
  else
    renderArpExample(style, ppq);

  // Captions: division, style, cycles
  uiText(ARP_DIVISION_STR[division], 14, 175, Arial_8_Bold, ENC_BL_COLOUR);
  String styleStr = ARP_STYLES[style];
  styleStr.toUpperCase();
  uiText(styleStr, 160, 175, Arial_8_Bold, ENC_TR_COLOUR, ALIGN_CENTRE);
  uiText(arpCyclesCaption(arpCycles), 302, 175, Arial_8_Bold, ENC_BR_COLOUR, ALIGN_RIGHT);

  renderCorners();
}

#define ARPK_X0 18 // keyboard: 28 white keys of 10 px, x 18..297
#define ARPK_Y 134
#define ARPK_OCT 70

FLASHMEM void renderArpPage2()
{
  const int8_t range = ARP_RANGE[min(arpRange, (uint8_t)6)];
  const int8_t basis = ARP_BASIS[min(arpBasis, (uint8_t)4)];
  // Octaves played, relative to the octave of the keys held: [lo, hi)
  const int8_t lo = basis + min(range, (int8_t)0), hi = basis + max(range, (int8_t)0) + 1;
  // The four octaves shown: from one below the played octave where the range fits
  int8_t w0 = -1;
  if (lo < w0)
    w0 = lo;
  if (hi > w0 + 4)
    w0 = hi - 4;

  renderEditFrame("ARPEGGIATOR", 2, 2);

  // The keys the arpeggio plays: bit octave * 12 + semitone, for the four octaves shown
  uint64_t litKeys = 0;
  const uint8_t held = arpRunning ? getNotesInArp() : 0;
  if (held > 0)
  {
    uint8_t lowest = 127;
    for (uint8_t i = 0; i < held; i++)
      lowest = min(lowest, arpNotes[i]);
    for (uint8_t i = 0; i < held; i++)
      for (int8_t o = lo; o < hi; o++)
      {
        const int8_t col = arpNotes[i] / 12 - lowest / 12 + o - w0;
        if (col >= 0 && col < 4)
          litKeys |= 1ULL << (col * 12 + arpNotes[i] % 12);
      }
  }

  // Keyboard
  static const uint8_t WHITE_SEMI[7] = {0, 2, 4, 5, 7, 9, 11};
  for (uint8_t k = 0; k < 28; k++)
  {
    const bool on = (litKeys >> ((k / 7) * 12 + WHITE_SEMI[k % 7])) & 1;
    uiFillRect(ARPK_X0 + k * 10, ARPK_Y, 9, 26, on ? ENC_TR_COLOUR : UI_PIP_ON);
  }
  static const uint8_t BLACK_AFTER[5] = {0, 1, 3, 4, 5}; // white keys a black key follows
  static const uint8_t BLACK_SEMI[5] = {1, 3, 6, 8, 10};
  for (uint8_t o = 0; o < 4; o++)
    for (uint8_t b = 0; b < 5; b++)
    {
      const bool on = (litKeys >> (o * 12 + BLACK_SEMI[b])) & 1;
      uiFillRect(ARPK_X0 + o * ARPK_OCT + BLACK_AFTER[b] * 10 + 6, ARPK_Y, 6, 15, on ? ENC_TR_COLOUR : UI_PANEL);
    }
  char buf[24];
  for (uint8_t o = 0; o < 4; o++)
  {
    const int8_t rel = w0 + o;
    if (rel == 0)
      strcpy(buf, "PLAYED");
    else
      snprintf(buf, sizeof(buf), "%+d", rel);
    uiText(buf, ARPK_X0 + o * ARPK_OCT + 2, 165, Arial_8_Bold, 0x4A6A);
  }

  // Range bar and caption (white)
  const int16_t bx0 = ARPK_X0 + (lo - w0) * ARPK_OCT, bx1 = ARPK_X0 + (hi - w0) * ARPK_OCT - 1;
  uiFillRect(bx0, 120, bx1 - bx0, 5, ILI9341_WHITE);
  String rangeStr = String("RANGE ") + ARP_RANGE_STR[min(arpRange, (uint8_t)6)];
  rangeStr.toUpperCase();
  const int16_t rw = uiTextWidth(rangeStr.c_str(), Arial_8_Bold);
  const int16_t rx = constrain((bx0 + bx1) / 2, (int16_t)(16 + rw / 2), (int16_t)(304 - rw / 2));
  uiText(rangeStr, rx, 92, Arial_8_Bold, ILI9341_WHITE, ALIGN_CENTRE);

  // Basis pointer and caption (light blue), at the start of the basis octave
  const int16_t px = ARPK_X0 + (basis - w0) * ARPK_OCT;
  tft.fillTriangle(px - 5, 108, px + 5, 108, px, 116, ENC_TR_COLOUR);
  String basisStr = String("BASIS ") + ARP_BASIS_STR[min(arpBasis, (uint8_t)4)];
  basisStr.toUpperCase();
  const int16_t bw = uiTextWidth(basisStr.c_str(), Arial_8_Bold);
  // Beside the pointer, left of it if there's room, under the range caption
  if (px - 9 - bw >= 14)
    uiText(basisStr, px - 9, 108, Arial_8_Bold, ENC_TR_COLOUR, ALIGN_RIGHT);
  else
    uiText(basisStr, px + 9, 108, Arial_8_Bold, ENC_TR_COLOUR);

  // Division (orange) and cycles (yellow, a dot per cycle)
  uiText(ARP_DIVISION_STR[min(arpDivision, (uint8_t)9)], 18, 178, Arial_8_Bold, ENC_BL_COLOUR);
  const uint8_t lit = (arpCycles == ARP_INF || arpCycles == ARP_HOLD) ? 3 : arpCycles;
  for (uint8_t i = 0; i < 3; i++)
    tft.fillCircle(276 + i * 11, 181, 3, i < lit ? ENC_BR_COLOUR : 0x2146);
  uiText(arpCyclesCaption(arpCycles), 266, 178, Arial_8_Bold, ENC_BR_COLOUR, ALIGN_RIGHT);

  renderCorners();
}

// ---------- Main page ----------
// No panel header. Top line: ARP / SEQ / KEY chips (lit when on) and the MIDI channels and
// clock. Bank name, patch number and name. With the scope on, a scope panel (the trace is drawn
// by Oscilloscope::Display() after the page) with the voice dots above it; off, 12 voice cells.
// A peak meter on the right when the VU setting is on. In keyboard mode, when the top corners
// are on, the top line moves into the header band and the patch block below it.

bool uiScopeOn = false; // set by enableScope()

// Chip for the main page: filled when on, outlined when off
FLASHMEM int16_t uiMainChip(int16_t x, int16_t y, int16_t h, const char *s, bool on, uint16_t fg, uint16_t bg)
{
  const int16_t w = uiSpacedWidth(s, Arial_8_Bold, 1) + 8;
  if (on)
    tft.fillRoundRect(x, y, w, h, 2, bg);
  else
    tft.drawRoundRect(x, y, w, h, 2, 0x2987); // #2A3038
  uiSpacedText(s, x + 4, y + (h - 8) / 2, Arial_8_Bold, on ? fg : 0x6BAF, 1); // #6B747E
  return w;
}

// "MIDI IN ALL  OUT 1", worded as the old main page showed it
FLASHMEM void uiMidiCaption(char *buf, size_t n)
{
  char in[8];
  if (midiChannel == MIDI_CHANNEL_OMNI)
    strcpy(in, "ALL");
  else
    snprintf(in, sizeof(in), "%d", midiChannel);
  if (midiOutCh == 0)
    snprintf(buf, n, "MIDI IN %s  OUT OFF", in);
  else
    switch (MIDIThru)
    {
    case midi::Thru::SameChannel:
      snprintf(buf, n, "MIDI IN %s  THRU SAME CH %d", in, midiChannel);
      break;
    case midi::Thru::DifferentChannel:
      snprintf(buf, n, "MIDI IN %s  THRU CH %d", in, midiOutCh);
      break;
    case midi::Thru::Full:
      snprintf(buf, n, "MIDI IN %s  THRU ALL", in);
      break;
    default:
      snprintf(buf, n, "MIDI IN %s  OUT %d", in, midiOutCh);
      break;
    }
}

// 18 segment peak meter, 6x5 segments on a 7 px pitch, the lowest at yBottom. Read as the
// old meter read it (the peak over three frames).
FLASHMEM void renderPeakMeter(int16_t x, int16_t yBottom)
{
  static uint8_t lit = 0, count = 0;
  if (!vuMeter)
    return;
  if (global.peak.available())
  {
    if (count > 1)
    {
      lit = (uint8_t)min(18L, lroundf(global.peak.read() * 18.0f));
      count = 0;
    }
    else
      count++;
  }
  for (uint8_t i = 0; i < 18; i++)
  {
    uint16_t c = 0x10C4; // #161B21
    if (i < lit)
      c = i >= 16 ? UI_SEQ_RED : i >= 13 ? ENC_BL_COLOUR : UI_VOICE_ON;
    uiFillRect(x, yBottom - i * 7, 6, 5, c);
  }
}

// 12 voice cells, 18x10 in two rows of 6. On: by the voice's unison note (green when not in
// unison). The border is the group's colour in multi-timbral performances.
FLASHMEM void renderVoiceCells(int16_t x0, int16_t y0)
{
  static const uint16_t NOTE_COLOUR[4] = {UI_VOICE_ON, ENC_BR_COLOUR, ENC_BL_COLOUR, ENC_TR_COLOUR};
  const bool multi = groupvec.size() > 1;
  const size_t n = min((size_t)12, (size_t)global.maxVoices());
  size_t i = 0;
  for (size_t group = 0; group < groupvec.size(); group++)
    for (size_t voice = 0; voice < groupvec[group]->size() && i < n; voice++, i++)
    {
      Voice *v = (*groupvec[group])[voice];
      const int16_t x = x0 + (i % 6) * 22, y = y0 + (i / 6) * 14;
      tft.fillRoundRect(x, y, 18, 10, 2, v->on() ? NOTE_COLOUR[v->noteId() & 3] : 0x10A3); // #11161C
      tft.drawRoundRect(x, y, 18, 10, 2, multi ? colourPriority[(group + 1) % 5] : 0x2987);
    }
  for (; i < n; i++)
  {
    const int16_t x = x0 + (i % 6) * 22, y = y0 + (i / 6) * 14;
    tft.fillRoundRect(x, y, 18, 10, 2, 0x10A3);
    tft.drawRoundRect(x, y, 18, 10, 2, 0x2987);
  }
}

FLASHMEM void renderMainScreen()
{
  uiClearBlack();
  const bool kbd = keyboardActive && (encMap[ENC_TL].active || encMap[ENC_TR].active);

  // Top line: chips, MIDI and clock
  char midi[40], clk[16];
  uiMidiCaption(midi, sizeof(midi));
  if (MIDIClkSignal)
    strcpy(clk, "MIDI CLK");
  else
    snprintf(clk, sizeof(clk), "BPM %.1f", currentSequence.bpm);
  const uint16_t clkColour = MIDIClkSignal ? UI_VOICE_ON : UI_DIM;
  if (!kbd)
  {
    int16_t x = 6;
    x += uiMainChip(x, 6, 14, "ARP", arpRunning, ILI9341_BLACK, ENC_TR_COLOUR) + 4;
    x += uiMainChip(x, 6, 14, "SEQ", currentSequence.running, ILI9341_WHITE, UI_SEQ_RED) + 4;
    uiMainChip(x, 6, 14, "KEY", keyboardActive, ILI9341_BLACK, UI_PIP_ON);
    uiSpacedText(midi, 312 - uiSpacedWidth(midi, Arial_8_Bold, 1), 7, Arial_8_Bold, UI_DIM, 1);
    uiSpacedText(clk, 312 - uiSpacedWidth(clk, Arial_8_Bold, 1), 20, Arial_8_Bold, clkColour, 1);
  }
  else
  {
    int16_t x = 4;
    x += uiMainChip(x, 49, 11, "ARP", arpRunning, ILI9341_BLACK, ENC_TR_COLOUR) + 3;
    x += uiMainChip(x, 49, 11, "SEQ", currentSequence.running, ILI9341_WHITE, UI_SEQ_RED) + 3;
    uiMainChip(x, 49, 11, "KEY", keyboardActive, ILI9341_BLACK, UI_PIP_ON);
    const int16_t cw = uiTextWidth(clk, Arial_8_Bold);
    uiText(clk, 312, 51, Arial_8_Bold, clkColour, ALIGN_RIGHT);
    uiText(midi, 312 - cw - 10, 51, Arial_8_Bold, UI_DIM, ALIGN_RIGHT);
  }

  // Patch block: bank, number and name, the name on the number's baseline
  const int16_t bankY = kbd ? 64 : uiScopeOn ? 41 : 47;
  const int16_t numY = kbd ? 74 : uiScopeOn ? 58 : 66;
  const ILI9341_t3_font_t &numFont = Arial_28_Bold; // one size, so only one large font is held in RAM
  String bank = cardStatus ? bankNames[currentBankIndex] : String("NO SD CARD");
  bank.toUpperCase();
  uiSpacedText(bank.c_str(), 20, bankY, Arial_8_Bold, ENC_BL_COLOUR, 2);
  char num[8];
  snprintf(num, sizeof(num), "%03d", currentPatchIndex + 1);
  uiSpacedText(num, 18, numY, numFont, ENC_BR_COLOUR, -1);
  const int16_t base = numY + numFont.cap_height;
  const int16_t nameX = 18 + uiSpacedWidth(num, numFont, -1) + 10;
  static const ILI9341_t3_font_t *const NAME_FONTS[5] = {&Arial_18, &Arial_16, &Arial_14, &Arial_12, &Arial_10};
  uint8_t f = kbd ? 1 : 0;
  while (f < 4 && nameX + uiTextWidth(currentPatchName.c_str(), *NAME_FONTS[f]) > 300)
    f++;
  uiText(currentPatchName, nameX, base - NAME_FONTS[f]->cap_height, *NAME_FONTS[f], UI_VALUE);

  if (uiScopeOn)
  {
    renderVoiceDots(228, 97);
    // Scope panel: the trace (x 8..295, y 108..184) is drawn over it after the page
    uiFillRoundRect5(4, 104, 296, 84, UI_PANEL);
    tft.drawRoundRect(4, 104, 296, 84, 5, UI_EDGE);
    tft.drawFastHLine(8, 146, 288, UI_GRID);
    for (uint8_t k = 1; k < 4; k++)
      tft.drawFastVLine(8 + k * 72, 110, 73, UI_GRID);
  }
  else
    renderVoiceCells(20, 118);

  renderPeakMeter(306, 184);
  renderCorners();
}

// ---------- Lists: patch list, settings, recall pages ----------
// A title in caps at the top, rows of 10 px text, the current row highlighted, and a scroll
// bar on the right. The corners are drawn as usual.

FLASHMEM void uiListTitle(const char *title)
{
  uiSpacedText(title, 160 - uiSpacedWidth(title, Arial_8_Bold, 1) / 2, 12, Arial_8_Bold, UI_TITLE, 1);
}

// s, cut with ".." to fit in w pixels
FLASHMEM const char *uiFitText(char *buf, size_t n, const char *s, const ILI9341_t3_font_t &font, int16_t w)
{
  strlcpy(buf, s, n);
  size_t len = strlen(buf);
  while (len > 0 && buf[len - 1] == ' ') // names can be padded with spaces
    buf[--len] = 0;
  if (uiTextWidth(buf, font) <= w)
    return buf;
  while (len > 0)
  {
    buf[--len] = 0;
    if (len + 3 > n)
      continue;
    buf[len] = '.';
    buf[len + 1] = '.';
    buf[len + 2] = 0;
    if (uiTextWidth(buf, font) <= w)
      return buf;
    buf[len] = 0;
  }
  return buf;
}

// Scroll bar: a track with a thumb for the page shown
FLASHMEM void uiScrollBar(int16_t x, int16_t y, int16_t h, int16_t thumb, size_t page, size_t pages, uint16_t colour)
{
  uiFillRect(x, y, 3, h, UI_TRACK);
  const int16_t ty = pages > 1 ? y + (int16_t)((h - thumb) * min(page, pages - 1) / (pages - 1)) : y;
  uiFillRect(x, ty, 3, thumb, colour);
}

// Bank list column: the bank being browsed in orange
FLASHMEM void renderBankColumn()
{
  char buf[48];
  for (uint8_t i = 0; i < 8; i++)
  {
    const int16_t y = 32 + i * 17;
    const bool on = tempBankIndex == i;
    const ILI9341_t3_font_t &f = on ? Arial_10_Bold : Arial_10;
    if (on)
      tft.fillRoundRect(6, y, 78, 15, 2, ENC_BL_COLOUR);
    uiText(uiFitText(buf, sizeof(buf), bankNames[i].c_str(), f, 68), 11, y + 3, f, on ? ILI9341_BLACK : 0xA3C6);
  }
  tft.drawFastVLine(90, 32, 137, UI_EDGE);
}

// Bank list (left) and the bank's patches, 8 a page (the current one in yellow). Recall,
// Save and Delete Patch, and the performance's Choose Patch.
FLASHMEM void renderPatchListScreen(const char *title)
{
  uiClearBlack();
  uiListTitle(title);
  char buf[48], num[8];
  renderBankColumn();

  const size_t total = patches.size();
  const size_t page = (size_t)currentPatchIndex / 8;
  for (uint8_t i = 0; i < 8; i++)
  {
    const size_t idx = page * 8 + i;
    if (idx >= total)
      break;
    const int16_t y = 32 + i * 17;
    const bool on = idx == (size_t)currentPatchIndex;
    const ILI9341_t3_font_t &f = on ? Arial_10_Bold : Arial_10;
    const uint16_t c = on ? ILI9341_BLACK : 0xBDEB; // #BFBF5A
    if (on)
      tft.fillRoundRect(98, y, 200, 15, 2, ENC_BR_COLOUR);
    snprintf(num, sizeof(num), "%03u", (unsigned)(idx + 1));
    uiText(num, 104, y + 3, f, c);
    uiText(uiFitText(buf, sizeof(buf), patches[idx].patchName.c_str(), f, 158), 134, y + 3, f, c);
  }
  uiScrollBar(306, 32, 134, 10, page, (total + 7) / 8, ENC_BR_COLOUR);
  renderCorners();
}

// Global settings: option names on the left, values in yellow on the right, the current one
// in orange (with the value being chosen). The other values are read when the option changes
// and about once a second, not every frame.
FLASHMEM void renderSettingsScreen()
{
  static int cachedSel = -1;
  static uint8_t frames = 0;
  static const char *values[24];
  uiClearBlack();
  uiListTitle("GLOBAL SETTINGS");
  const int n = min(settings::getSettingsOptionsSize(), 24);
  const int sel = settings::current_index();
  if (sel != cachedSel || ++frames >= 25)
  {
    for (int i = 0; i < n; i++)
      values[i] = settings::option_value(i);
    cachedSel = sel;
    frames = 0;
  }
  const int first = sel - sel % 7;
  for (int r = 0; r < 7 && first + r < n; r++)
  {
    const int i = first + r;
    const int16_t y = 34 + r * 21;
    const bool on = i == sel;
    const ILI9341_t3_font_t &f = on ? Arial_10_Bold : Arial_10;
    if (on)
      tft.fillRoundRect(20, y, 280, 18, 2, ENC_BL_COLOUR);
    uiText(settings::option_name(i), 28, y + 4, f, on ? ILI9341_BLACK : 0xAD97); // #A9B2BC
    uiText(on ? settings::current_setting_value() : values[i], 292, y + 4, f, on ? ILI9341_BLACK : ENC_BR_COLOUR, ALIGN_RIGHT);
  }
  if (n > 7)
    uiScrollBar(306, 34, 144, 12, sel / 7, (n + 6) / 7, ENC_BL_COLOUR);
  renderCorners();
}

// Recall Sequence / Recall Performance: "NNN  Name", 8 a page, the current one in yellow
FLASHMEM void renderRecallList(const char *title, const String *names, size_t count, size_t current)
{
  uiClearBlack();
  uiListTitle(title);
  char buf[48], num[8];
  const size_t page = current / 8;
  for (uint8_t i = 0; i < 8; i++)
  {
    const size_t idx = page * 8 + i;
    if (idx >= count)
      break;
    const int16_t y = 34 + i * 19;
    const bool on = idx == current;
    const ILI9341_t3_font_t &f = on ? Arial_10_Bold : Arial_10;
    const uint16_t c = on ? ILI9341_BLACK : 0xBDEB;
    if (on)
      tft.fillRoundRect(20, y, 276, 17, 2, ENC_BR_COLOUR);
    snprintf(num, sizeof(num), "%03u", (unsigned)(idx + 1));
    uiText(num, 28, y + 4, f, c);
    uiText(uiFitText(buf, sizeof(buf), names[idx].c_str(), f, 224), 64, y + 4, f, c);
  }
  uiScrollBar(306, 34, 150, 12, page, (count + 7) / 8, ENC_BR_COLOUR);
  renderCorners();
}

// ---------- Sequencer pages ----------
// Overview: header band with the SEQ chip, the sequence number, name and patch, and the 64
// steps placed by pitch (bar lines every 16, a light blue length marker, an orange playhead
// while running, the step playing in yellow).
// Edit: compact corners so the piano roll keeps its height, a keyboard with octave labels,
// 24 rows x 64 steps, the Note row (BR) and Position column (BL) tinted and yellow where they
// cross, the length marker and the playhead.

// The step sounding: the sequencer plays Notes[step], then moves step on
FLASHMEM uint8_t seqPlayingStep()
{
  const uint8_t len = max(currentSequence.length, (uint8_t)1);
  return (uint8_t)((currentSequence.step + len - 1) % len);
}

FLASHMEM void renderSequencerScreen()
{
  uiClearBlack();
  // Header band: SEQ chip (lit while running), then KEY and CLK as on the other pages
  int16_t x = 4;
  x += uiMainChip(x, 50, 11, "SEQ", currentSequence.running, ILI9341_WHITE, UI_SEQ_RED) + 3;
  if (keyboardActive)
    x += uiChip(x, 50, "KEY", ILI9341_BLACK, UI_PIP_ON) + 3;
  if (MIDIClkSignal)
    uiChip(x, 50, "CLK", ILI9341_BLACK, UI_VOICE_ON);
  uiSpacedText("SEQUENCER", 160 - uiSpacedWidth("SEQUENCER", Arial_8_Bold, 1) / 2, 51, Arial_8_Bold, UI_TITLE, 1);
  renderVoiceDots(245, 53);

  char buf[48];
  snprintf(buf, sizeof(buf), "SEQUENCE %03u", (unsigned)(currentSequenceIndex + 1));
  uiSpacedText(buf, 18, 69, Arial_8_Bold, UI_SEQ_RED, 2);
  uiText(uiFitText(buf, sizeof(buf), currentSequence.SequenceName.c_str(), Arial_18, 284), 18, 84, Arial_18, ENC_BR_COLOUR);
  String patch = (cardStatus ? bankNames[currentBankIndex] : String("NO SD CARD"));
  patch.trim();
  patch += "  ";
  patch += currentPatchName;
  uiText(uiFitText(buf, sizeof(buf), patch.c_str(), Arial_10, 200), 18, 110, Arial_10, 0xAD97);
  if (MIDIClkSignal)
    uiSpacedText("MIDI CLK", 312 - uiSpacedWidth("MIDI CLK", Arial_8_Bold, 1), 111, Arial_8_Bold, UI_VOICE_ON, 1);
  else
  {
    snprintf(buf, sizeof(buf), "BPM %.1f", currentSequence.bpm);
    uiSpacedText(buf, 312 - uiSpacedWidth(buf, Arial_8_Bold, 1), 111, Arial_8_Bold, UI_DIM, 1);
  }

  // Overview panel
  uiFillRoundRect5(4, 128, 312, 60, UI_PANEL);
  tft.drawRoundRect(4, 128, 312, 60, 5, UI_EDGE);
  const uint8_t len = min(currentSequence.length, (uint8_t)64);
  uint8_t lo = 127, hi = 0;
  for (uint8_t s = 0; s < len; s++)
  {
    const uint8_t n = currentSequence.Notes[s];
    if (n > 0 && n != LATCHED_NOTE)
    {
      lo = min(lo, n);
      hi = max(hi, n);
    }
  }
  const bool running = currentSequence.running;
  const uint8_t playing = seqPlayingStep();
  for (uint8_t s = 0; s < 64; s++)
  {
    const int16_t sx = 12 + (s * 23) / 5; // 4.6 px a step
    if (s % 16 == 0)
    {
      tft.drawFastVLine(sx - 1, 134, 41, 0x2987); // #2A323C
      char bar[2] = {(char)('1' + s / 16), 0};
      uiText(bar, sx + 1, 177, Arial_8_Bold, 0x4A8B); // #4A535D
    }
    if (s >= len)
      continue;
    const uint8_t n = currentSequence.Notes[s];
    if (n == 0 || n == LATCHED_NOTE)
      continue;
    const int16_t y = hi > lo ? 170 - (n - lo) * 34 / (hi - lo) : 153;
    uiFillRect(sx, y, 3, 3, running && s == playing ? ENC_BR_COLOUR : UI_VALUE);
  }
  if (running)
    tft.drawFastVLine(12 + (playing * 23) / 5 + 1, 132, 45, ENC_BL_COLOUR);
  const int16_t ex = 12 + (len * 23) / 5 - 1;
  for (int16_t y = 132; y < 177; y += 4)
    tft.drawFastVLine(ex, y, 2, ENC_TR_COLOUR);
  if (running)
  {
    snprintf(buf, sizeof(buf), "PLAYING  %s", SEQPOSSTR[playing].c_str());
    uiText(buf, 299, 177, Arial_8_Bold, ENC_BL_COLOUR, ALIGN_RIGHT);
  }
  else
    uiText("STOPPED", 299, 177, Arial_8_Bold, UI_DIM, ALIGN_RIGHT);

  renderCorners();
}

// Step x on the piano roll: a gap after every beat and a wider one after every bar
static inline int16_t seqStepX(uint8_t s) { return 37 + s * 4 + s / 4 + (s / 16) * 2; }

// Compact corner: triangle, then label (encoder colour) and value on one line
FLASHMEM void renderCompactCorner(uint8_t enc, const String &value)
{
  const EncoderMappingStruct &e = encMap[enc];
  if (!e.active)
    return;
  static const uint16_t COLOUR[4] = {ENC_TR_COLOUR, ENC_BR_COLOUR, ENC_TL_COLOUR, ENC_BL_COLOUR};
  const uint16_t c = COLOUR[enc];
  const bool left = enc == ENC_TL || enc == ENC_BL, top = enc == ENC_TL || enc == ENC_TR;
  const int16_t y = top ? 2 : 222;
  if (enc == ENC_TL)
    tft.fillTriangle(0, 0, 9, 0, 0, 9, c);
  else if (enc == ENC_TR)
    tft.fillTriangle(319, 0, 310, 0, 319, 9, c);
  else if (enc == ENC_BL)
    tft.fillTriangle(0, 239, 9, 239, 0, 230, c);
  else
    tft.fillTriangle(319, 239, 310, 239, 319, 230, c);
  // Label (bold 11) on the value's (13) baseline
  if (left)
  {
    const int16_t w = uiText(e.ParameterStr, 12, y + 2, Arial_11_Bold, c);
    uiText(value, 12 + w + 6, y, Arial_13, UI_VALUE);
  }
  else
  {
    const int16_t w = uiText(e.ParameterStr, 308, y + 2, Arial_11_Bold, c, ALIGN_RIGHT);
    uiText(value, 308 - w - 6, y, Arial_13, UI_VALUE, ALIGN_RIGHT);
  }
}

FLASHMEM void renderSequencerEditScreen()
{
  static const uint16_t KEY_WHITE = 0xDEFC; // #D8DEE4
  static const bool BLACK_KEY[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
  uiClearBlack();
  const int base = (seqCurrentOctPos + 1) * 12; // note of the bottom row
  const uint8_t len = min(currentSequence.length, (uint8_t)64);
  const int noteRow = (int)currentSeqNote - base;
  const uint8_t pos = min(currentSeqPosition, (uint8_t)63);

  // Keyboard: every row a white key, black keys drawn over it, C rows labelled
  char buf[8];
  for (uint8_t r = 0; r < 24; r++)
  {
    const int16_t y = 20 + (23 - r) * 8;
    const int note = base + r;
    uiFillRect(0, y, 28, note % 12 == 0 ? 8 : 7, KEY_WHITE); // C keys fill the gap below, for the label
    if (BLACK_KEY[note % 12])
      uiFillRect(0, y, 17, 7, 0x0021); // #05070A
    if (note % 12 == 0)
    {
      snprintf(buf, sizeof(buf), "C%d", note / 12 - 2);
      uiText(buf, 26, y, Arial_8_Bold, 0x3A09, ALIGN_RIGHT); // #3A424C
    }
  }

  // Cursor bands: Note row (yellow tint) and Position column (orange tint)
  if (noteRow >= 0 && noteRow < 24)
    uiFillRect(35, 20 + (23 - noteRow) * 8 - 1, 282, 8, ENC_BR_TINT);
  uiFillRect(seqStepX(pos) - 1, 19, 5, 194, ENC_BL_TINT);

  // Grid: a row of cell colours, then its 6 pixel lines
  uint16_t *fb = tft.getFrameBuffer();
  int16_t xs[64];
  for (uint8_t s = 0; s < 64; s++)
    xs[s] = seqStepX(s);
  uint16_t colours[64];
  for (uint8_t r = 0; r < 24; r++)
  {
    const int note = base + r;
    const bool black = BLACK_KEY[note % 12];
    for (uint8_t s = 0; s < 64; s++)
    {
      uint16_t c;
      if (s >= len)
        c = 0x0862; // #0C0F13
      else if (black)
        c = 0x10C4; // #141920
      else
        c = s % 4 ? 0x1925 : 0x2987; // #1E252E, first step of a beat #28303A
      if (s < len && currentSequence.Notes[s] == note)
        c = UI_VALUE;
      if (s == pos && r == noteRow)
        c = ENC_BR_COLOUR;
      colours[s] = c;
    }
    const int16_t y = 20 + (23 - r) * 8;
    for (uint8_t line = 0; line < 6; line++)
    {
      uint16_t *row = fb + (y + line) * 320;
      for (uint8_t s = 0; s < 64; s++)
      {
        uint16_t *p = row + xs[s];
        p[0] = p[1] = p[2] = colours[s];
      }
    }
  }

  // Length marker (TR) and playhead
  uiFillRect(seqStepX(len) - 1, 17, 2, 198, ENC_TR_COLOUR);
  if (currentSequence.running)
    tft.drawFastVLine(seqStepX(seqPlayingStep()) + 1, 17, 198, ENC_BL_COLOUR);

  // REC chip while recording
  if (currentSequence.recording)
  {
    tft.fillRoundRect(145, 3, 30, 13, 2, UI_SEQ_RED);
    uiText("REC", 160, 6, Arial_8_Bold, ILI9341_BLACK, ALIGN_CENTRE);
  }

  // Compact corners, values as the old page showed them
  renderCompactCorner(ENC_TL, encMap[ENC_TL].ValueStr);
  renderCompactCorner(ENC_TR, SEQPOSSTR[max(currentSequence.length, (uint8_t)1) - 1] + "-" + String(currentSequence.length));
  renderCompactCorner(ENC_BL, SEQPOSSTR[pos] + "-" + String(pos + 1));
  renderCompactCorner(ENC_BR, NOTENAME[currentSeqNote & 127]);
}

// ---------- Performance pages ----------
// Performance: header band with the PER chip, the performance number (orange) and name, its
// bank and patch, the MIDI and clock line, the voice cells and the peak meter. The corners
// are the performance's assigned parameters.
// Encoder edit: a drawing of the front panel, each encoder ringed in its colour with its
// pointer at the parameter chosen, around a small screen with the performance.
// MIDI edit: header band and the performance block.

// Number and name (on one baseline), then "Bank  Patch" in yellow
FLASHMEM void renderPerformanceBlock(int16_t numY)
{
  char num[8], buf[48];
  snprintf(num, sizeof(num), "%03u", (unsigned)(currentPerformanceIndex + 1));
  uiSpacedText(num, 18, numY, Arial_28_Bold, ENC_BL_COLOUR, -1);
  const int16_t base = numY + Arial_28_Bold.cap_height;
  const int16_t nameX = 18 + uiSpacedWidth(num, Arial_28_Bold, -1) + 10;
  static const ILI9341_t3_font_t *const NAME_FONTS[4] = {&Arial_18, &Arial_16, &Arial_14, &Arial_12};
  uint8_t f = 0;
  while (f < 3 && nameX + uiTextWidth(currentPerformance.performanceName.c_str(), *NAME_FONTS[f]) > 300)
    f++;
  uiText(uiFitText(buf, sizeof(buf), currentPerformance.performanceName.c_str(), *NAME_FONTS[f], 300 - nameX),
         nameX, base - NAME_FONTS[f]->cap_height, *NAME_FONTS[f], UI_VALUE);
  // Multitimbrality isn't supported yet: the first patch
  String bank = bankNames[min(currentPerformance.patches[0].bankIndex, (uint8_t)7)];
  bank.trim();
  String line = bank + "  " + currentPerformance.patches[0].patchName;
  uiText(uiFitText(buf, sizeof(buf), line.c_str(), Arial_10, 280), 20, base + 9, Arial_10, ENC_BR_COLOUR);
}

FLASHMEM void renderPerformanceScreen()
{
  uiClearBlack();
  renderHeader("PERFORMANCE", 0, 0, true);
  renderPerformanceBlock(74);
  // MIDI and clock
  char midi[40], clk[16];
  uiMidiCaption(midi, sizeof(midi));
  if (MIDIClkSignal)
    strcpy(clk, "MIDI CLK");
  else
    snprintf(clk, sizeof(clk), "BPM %.1f", currentSequence.bpm);
  const int16_t x = uiDrawText(midi, 20, 136, Arial_8_Bold, UI_DIM);
  uiText(clk, x + 10, 136, Arial_8_Bold, MIDIClkSignal ? UI_VOICE_ON : UI_DIM);
  renderVoiceCells(20, 152);
  renderPeakMeter(306, 184);
  renderCorners();
}

FLASHMEM void renderPerformanceMidiScreen()
{
  uiClearBlack();
  renderHeader("PERFORMANCE MIDI", 0, 0, true);
  renderPerformanceBlock(74);
  renderCorners();
}

// Corner with a fixed label and the encoder's value, no bar
FLASHMEM void renderLabelledCorner(uint8_t enc, const char *label)
{
  const EncoderMappingStruct &e = encMap[enc];
  if (!e.active)
    return;
  const uint16_t colour = encTriColour[enc];
  const bool top = enc == ENC_TL || enc == ENC_TR, left = enc == ENC_TL || enc == ENC_BL;
  if (enc == ENC_TL)
    tft.fillTriangle(0, 0, 11, 0, 0, 11, colour);
  else if (enc == ENC_TR)
    tft.fillTriangle(319, 0, 308, 0, 319, 11, colour);
  else if (enc == ENC_BL)
    tft.fillTriangle(0, 239, 11, 239, 0, 228, colour);
  else
    tft.fillTriangle(319, 239, 308, 239, 319, 228, colour);
  uiText(label, left ? 14 : 306, top ? 2 : 223, Arial_13_Bold, colour, left ? ALIGN_LEFT : ALIGN_RIGHT);
  if (e.ShowValue)
    uiText(e.ValueStr, left ? 4 : 316, top ? 20 : 199, Arial_14, UI_VALUE, left ? ALIGN_LEFT : ALIGN_RIGHT);
}

FLASHMEM void renderPerformanceEncScreen()
{
  renderEditFrame("EDIT PERFORMANCE", 0, 0, true);
  // Front panel and its screen
  uiFillRoundRectR(60, 78, 200, 98, 8, 0x08A3);   // #0F141B
  tft.drawRoundRect(60, 78, 200, 98, 8, 0x2146);  // #232B35
  tft.fillRoundRect(130, 102, 60, 46, 2, 0x0021); // #05070A
  tft.drawRoundRect(130, 102, 60, 46, 2, 0x2987); // #2A323C
  char buf[32], num[8];
  uiText(uiFitText(buf, sizeof(buf), currentPerformance.performanceName.c_str(), Arial_8_Bold, 54), 160, 114, Arial_8_Bold, UI_VALUE, ALIGN_CENTRE);
  snprintf(num, sizeof(num), "%03u", (unsigned)(currentPerformanceIndex + 1));
  uiText(num, 160, 126, Arial_8_Bold, ENC_BL_COLOUR, ALIGN_CENTRE);
  // Encoders in their places, the pointer turned through 270 degrees by the choice
  static const uint8_t ENCS[4] = {ENC_TL, ENC_TR, ENC_BL, ENC_BR};
  static const int16_t CX[4] = {100, 220, 100, 220}, CY[4] = {100, 100, 154, 154};
  static const uint16_t TINT[4] = {ENC_TL_TINT, ENC_TR_TINT, ENC_BL_TINT, ENC_BR_TINT};
  for (uint8_t i = 0; i < 4; i++)
  {
    const EncoderMappingStruct &e = encMap[ENCS[i]];
    const uint16_t c = encTriColour[ENCS[i]];
    tft.fillCircle(CX[i], CY[i], 12, TINT[i]);
    tft.drawCircle(CX[i], CY[i], 12, c);
    tft.drawCircle(CX[i], CY[i], 11, c);
    const float frac = e.Range > 0 ? (float)e.Value / e.Range : 0.5f;
    const float a = (-135.0f + 270.0f * constrain(frac, 0.0f, 1.0f)) * (float)M_PI / 180.0f;
    const int16_t px = CX[i] + (int16_t)lroundf(9.0f * sinf(a)), py = CY[i] - (int16_t)lroundf(9.0f * cosf(a));
    uiThickLine(CX[i], CY[i], px, py, c);
  }
  uiText("TURN TO ASSIGN  PUSH TO CONFIRM", 160, 179, Arial_8_Bold, UI_DIM, ALIGN_CENTRE);
  for (uint8_t i = 0; i < 4; i++)
    renderLabelledCorner(ENCS[i], "Encoder");
}

// ---------- Pages without a mockup ----------
// Restyled with the list title and colours, their content as it was.

// Message box (saving, deleting, initialising): two centred lines on a panel
FLASHMEM void renderMessageScreen(const char *line1, const char *line2, uint16_t edge)
{
  uiClearBlack();
  uiFillRoundRect5(40, 60, 240, 110, UI_PANEL);
  tft.drawRoundRect(40, 60, 240, 110, 5, edge);
  tft.drawRoundRect(41, 61, 238, 108, 4, edge);
  char buf[40];
  uiText(uiFitText(buf, sizeof(buf), line1, Arial_16, 220), 160, 92, Arial_16, ENC_BR_COLOUR, ALIGN_CENTRE);
  uiText(uiFitText(buf, sizeof(buf), line2, Arial_16, 220), 160, 122, Arial_16, UI_VALUE, ALIGN_CENTRE);
}

// Edit Banks: the bank list, and the bank's patch count and first six patches
FLASHMEM void renderEditBankScreen()
{
  uiClearBlack();
  uiListTitle("EDIT BANKS");
  renderBankColumn();
  char buf[48], num[8];
  const size_t count = patches[0].patchUID == 0 ? 0 : patches.size();
  snprintf(buf, sizeof(buf), "%u PATCHES", (unsigned)count);
  uiSpacedText(buf, 104, 35, Arial_8_Bold, ENC_BR_COLOUR, 1);
  for (size_t i = 0; i < min(count, (size_t)6); i++)
  {
    const int16_t y = 32 + (i + 1) * 17;
    snprintf(num, sizeof(num), "%03u", (unsigned)(i + 1));
    uiText(num, 104, y + 3, Arial_10, 0xBDEB);
    uiText(uiFitText(buf, sizeof(buf), patches[i].patchName.c_str(), Arial_10, 158), 134, y + 3, Arial_10, 0xBDEB);
  }
  renderCorners();
}

#endif
