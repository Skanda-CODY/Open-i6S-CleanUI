/*
 * Copyright (C) OpenTX
 *
 * Based on code named
 *   th9x - http://code.google.com/p/th9x
 *   er9x - http://code.google.com/p/er9x
 *   gruvin9x - http://code.google.com/p/gruvin9x
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "opentx.h"

void drawStick(coord_t centrex, int16_t xval, int16_t yval)
{
#define BOX_CENTERY   (LCD_H-9-BOX_WIDTH/2)
#define MARKER_WIDTH  5
  lcdDrawSquare(centrex-BOX_WIDTH/2, BOX_CENTERY-BOX_WIDTH/2, BOX_WIDTH);
  lcdDrawSolidVerticalLine(centrex, BOX_CENTERY-1, 3);
  lcdDrawSolidHorizontalLine(centrex-1, BOX_CENTERY, 3);
  lcdDrawSquare(centrex + (xval/((2*RESX)/(BOX_WIDTH-MARKER_WIDTH))) - MARKER_WIDTH/2, BOX_CENTERY - (yval/((2*RESX)/(BOX_WIDTH-MARKER_WIDTH))) - MARKER_WIDTH/2, MARKER_WIDTH, ROUND);
#undef BOX_CENTERY
#undef MARKER_WIDTH
}

void drawCheckBox(coord_t x, coord_t y, uint8_t value, LcdFlags attr)
{
  if (value)
    lcdDrawChar(x+1, y, '#');
  if (attr)
    lcdDrawSolidFilledRect(x, y, 7, 7);
  else
    lcdDrawSquare(x, y, 7);
}

// drawScreenIndex(): the "1/10" page indicator in the top-right corner of the
// header bar.
//   index = 0-based page number (printed as index+1)
//   count = total number of pages
//   attr  = legacy attribute, unused here: the indicator is always drawn
//           with INVERS (light glyphs on the dark title bar) so it stays
//           readable there.
//   ty    = 0: text row, same row as the title (bar is 8 px tall: rows 0..7)
void drawScreenIndex(uint8_t index, uint8_t count, uint8_t attr)
{
  // draws in the dark header bar: always light text (INVERS) there
  const coord_t ty = 0;
  lcdDrawNumber(LCD_W, ty, count, RIGHT | INVERS);   // right-aligned at x=128 (clipped at 127)
  coord_t x = 1+LCD_W-FW*(count>9 ? 3 : 2);
  lcdDrawChar(x, ty, '/', INVERS);
  lcdDrawNumber(x, ty, index+1, RIGHT | INVERS);
}

void drawVerticalScrollbar(coord_t x, coord_t y, coord_t h, uint16_t offset, uint16_t count, uint8_t visible)
{
  lcdDrawVerticalLine(x, y, h, DOTTED);
  coord_t yofs = (h * offset) / count;
  coord_t yhgt = (h * visible) / count;
  if (yhgt + yofs > h)
    yhgt = h - yofs;
  lcdDrawVerticalLine(x, y + yofs, yhgt, SOLID, FORCE);
}

void drawGauge(coord_t x, coord_t y, coord_t w, coord_t h, int32_t val, int32_t max)
{
#if defined(PCBX7) || defined(PCBX9LITES) || defined(PCBI6X) // X7 LCD doesn't like too many horizontal lines
  h++;
#else
  lcdDrawRect(x, y, w+1, h);
#endif
  lcdDrawFilledRect(x+1, y+1, w-1, 4, SOLID, ERASE);
  coord_t len = limit((uint8_t)1, uint8_t((abs(val) * w/2 + max/2) / max), uint8_t(w/2));
  coord_t x0 = (val>0) ? x+w/2 : x+1+w/2-len;
  for (coord_t i=h-2; i>0; i--) {
    lcdDrawSolidHorizontalLine(x0, y+i, len);
  }
}

// OpenI6S skin: full-width dark header bar with a light back-arrow on the
// left and the (centred) title in light text - same language as the stock
// FlySky screens (dark title strip, boxed content below).
// title(): the dark header bar drawn at the top of every menu page.
//   s = title text (e.g. STR_MENUSETUP -> "SETUP"), centred horizontally.
// Geometry (pixels; the screen is 128 x 64, origin = top-left):
//   bar  : x 0..127, y 0..7 (FH = 8 rows) filled dark.  Keep it 8 rows:
//          with a 9-row bar the text would be at y=1..7 and the top border
//          of the first option row (at y-2 = 7) would overwrite the bottom
//          glyph row -> the title gets clipped.
//   arrow: light left-pointing triangle, x = 3..6, y = 1..7.
//          dp = -3..3 = row offset from centre row 4; len = 3-|dp| = number
//          of pixels to the right of the triangle's left edge (x=3).
//   text : drawn INVERS (= light glyph, dark background) at centred x.
void title(const char * s)
{
  // 8-px dark bar; the glyphs sit at y=0..6 so the first option row's top
  // border (drawn at row 7) does not cut into the title glyphs.
  lcdDrawFilledRect(0, 0, LCD_W, FH, SOLID, FORCE);   // FORCE = set pixels (ink)
  // small left-pointing back arrow (vertically centred in the bar)
  for (coord_t dp = -3; dp <= 3; dp++) {
    coord_t len = 3 - (dp < 0 ? -dp : dp);
    for (coord_t dx = 0; dx <= len; dx++)
      lcdDrawPoint(3 + dx, 4 + dp, ERASE);
  }
  uint8_t w = getTextWidth(s);
  coord_t tx = (LCD_W - (coord_t)w) / 2;
  // Long titles (LOGICAL SWITCHES, GLOBAL FUNCTIONS, SPECIAL FUNCTIONS ...)
  // centred would reach under the page index checked/drawn at the top-right
  // (x ~105..127 by drawScreenIndex) -> reserve the right 25 px for it and
  // shift the title left when needed (never closer than x=2).
  const coord_t titleRightLimit = LCD_W - 25 + 1;   // 104: keep x+w <= 103
  if (tx + (coord_t)w > titleRightLimit - 1) tx = titleRightLimit - 1 - (coord_t)w;
  if (tx < 2) tx = 2;
  lcdDrawText(tx, 0, s, INVERS);
}

// uiSectionHeader(): a group-label row (e.g. "Preflight Checks", "Internal RF")
// drawn as a slim dark band with light text, matching the title bar.
//   y = top of the 7-px text row (row y of the normal loop: 9 + i*8 or 9+12*i)
// The band is FH+1 = 9 rows tall, from y-1 to y+7:
//   row y-1    : top padding  (spare bottom pixel row of the line above)
//   rows y..y+6: the 7-px glyphs
//   row y+7    : bottom padding
// => 1-px margin above and below the text inside the band.
// x=2 leaves a 2-px left margin; INVERS on the filled band keeps the
// background dark and erases the glyph pixels (light) -> light-on-dark text.
// Replace a caller's lcdDrawTextAlignedLeft(y, LABEL) with
// uiSectionHeader(y, LABEL) to restyle another label row the same way.
void uiSectionHeader(coord_t y, const char * s)
{
  // The band starts one pixel above the text row and is FH+1 pixels tall,
  // so the 7-pixel glyphs keep a 1-pixel margin inside the band top and
  // bottom (the extra row uses the unused bottom pixel row of the line above).
  lcdDrawFilledRect(0, y - 1, LCD_W, FH + 1, SOLID, FORCE);
  lcdDrawText(2, y, s, INVERS);
}

// uiRowSeparator(): a solid horizontal separator line under an option row.
//   y + FH - 1 = y+7 = spare bottom pixel row of an 8-px text row.
// (Only pages still on the compact 8-px row pitch need this; the card layout
//  draws its own bottom border.)
void uiRowSeparator(coord_t y)
{
  lcdDrawSolidHorizontalLine(0, y + FH - 1, LCD_W);   // att defaults to 0 = XOR paint
}

// uiRowFillSelected(): invert (XOR) the whole selected option row into a
// dark highlight bar with light text.
//   y = top of the text row; rows y..y+6 (FH-1 = 7 glyph rows) are inverted.
// Call AFTER the row content is drawn: plain labels (drawn without the
// INVERS attribute) then become light-on-dark; text drawn with
// attr=INVERS flips back to dark-on-light (reads as a white value box).
// This is the 8-px compact style (see radio_setup).  The row-card layout
// fills only its inside (x 1..126, rows y-1..y+7) and also fills rows y-1
// and y+7, see the card code in radio_setup.cpp / model_setup.cpp.
void uiRowFillSelected(coord_t y)
{
  for (coord_t r = 0; r < FH - 1; ++r)
    lcdDrawSolidHorizontalLine(0, y + r, LCD_W);   // XOR paint over the row
}

choice_t editChoice(coord_t x, coord_t y, const char * label, const char *values, choice_t value, choice_t min, choice_t max, LcdFlags attr, event_t event, coord_t lblX, IsValueAvailable isValueAvailable)
{
  if (label) {
    // OpenI6S skin: default labels are inset 2 px from the row card border.
    // lblX == 0 (editChoice / editCheckBox / ON_OFF_MENU_ITEM default) ->
    // draw at x=2; an explicit lblX (e.g. INDENT_WIDTH=3 for indented rows)
    // is used unchanged.
    lcdDrawText(lblX ? lblX : 2, y, label);
  }
  if (values) lcdDrawTextAtIndex(x, y, values, value-min, attr);
  if (attr & (~RIGHT)) value = checkIncDec(event, value, min, max, (menuVerticalPositions[0] == 0) ? EE_MODEL : EE_GENERAL, isValueAvailable);
  return value;
}

choice_t editChoice(coord_t x, coord_t y, const char * label, const char *values, choice_t value, choice_t min, choice_t max, LcdFlags attr, event_t event, coord_t lblX)
{
  return editChoice(x, y, label, values, value, min, max, attr, event, lblX, nullptr);
}

choice_t editChoice(coord_t x, coord_t y, const char * label, const char *values, choice_t value, choice_t min, choice_t max, LcdFlags attr, event_t event)
{
  return editChoice(x, y, label, values, value, min, max, attr, event, 0, nullptr);
}

uint8_t editCheckBox(uint8_t value, coord_t x, coord_t y, const char *label, LcdFlags attr, event_t event, coord_t lblX)
{
  drawCheckBox(x, y, value, attr);
  return editChoice(x, y, label, nullptr, value, 0, 1, attr, event, lblX);
}

uint8_t editCheckBox(uint8_t value, coord_t x, coord_t y, const char *label, LcdFlags attr, event_t event)
{
  return editCheckBox(value, x, y, label, attr, event, 0);
}

int8_t editSwitch(coord_t x, coord_t y, int8_t value, LcdFlags attr, event_t event)
{
  lcdDrawTextAlignedLeft(y, STR_SWITCH);
  drawSwitch(x,  y, value, attr);
  if (attr & (~RIGHT)) CHECK_INCDEC_MODELSWITCH(event, value, SWSRC_FIRST_IN_MIXES, SWSRC_LAST_IN_MIXES, isSwitchAvailableInMixes);
  return value;
}

void drawSlider(coord_t x, coord_t y, uint8_t width, uint8_t value, uint8_t max, uint8_t attr)
{
  lcdDrawChar(x + (value * (width - FWNUM)) / max, y, '$');
  lcdDrawSolidHorizontalLine(x, y + 3, width, FORCE);
  if (attr && (!(attr & BLINK) || !BLINK_ON_PHASE)) {
    lcdDrawSolidFilledRect(x, y, width, FH - 1);
  }
}

void drawSlider(coord_t x, coord_t y, uint8_t value, uint8_t max, uint8_t attr)
{
  drawSlider(x, y, 5*FW - 1, value, max, attr);
}

#if defined(GVARS)
void drawGVarValue(coord_t x, coord_t y, uint8_t gvar, gvar_t value, LcdFlags flags)
{
  uint8_t prec = g_model.gvars[gvar].prec;
  if (prec > 0) {
    flags |= (prec == 1 ? PREC1 : PREC2);
  }
  drawValueWithUnit(x, y, value, g_model.gvars[gvar].unit ? UNIT_PERCENT : UNIT_RAW, flags);
}

int16_t editGVarFieldValue(coord_t x, coord_t y, int16_t value, int16_t min, int16_t max, LcdFlags attr, uint8_t editflags, event_t event)
{
  uint16_t delta = GV_GET_GV1_VALUE(max);
  bool invers = (attr & INVERS);

  // TRACE("editGVarFieldValue(val=%d min=%d max=%d)", value, min, max);

  if (invers && event == EVT_KEY_LONG(KEY_ENTER)) {
    s_editMode = !s_editMode;
    if (attr & PREC1)
      value = (GV_IS_GV_VALUE(value, min, max) ? GET_GVAR(value, min, max, mixerCurrentFlightMode)*10 : delta);
    else
      value = (GV_IS_GV_VALUE(value, min, max) ? GET_GVAR(value, min, max, mixerCurrentFlightMode) : delta);
    storageDirty(EE_MODEL);
  }

  if (GV_IS_GV_VALUE(value, min, max)) {
    attr &= ~PREC1;
    int8_t idx = (int16_t)GV_INDEX_CALC_DELTA(value, delta);
    if (invers) {
      CHECK_INCDEC_MODELVAR(event, idx, -MAX_GVARS, MAX_GVARS-1);
    }
    if (idx < 0) {
      value = (int16_t)GV_CALC_VALUE_IDX_NEG(idx, delta);
    }
    else {
      value = (int16_t)GV_CALC_VALUE_IDX_POS(idx, delta);
    }
    drawGVarName(x, y, idx, attr);
  }
  else {
    lcdDrawNumber(x, y, value, attr);
    if (invers) value = checkIncDec(event, value, min, max, EE_MODEL | editflags);
  }
  return value;
}
#elif defined(GVARS)
int16_t editGVarFieldValue(coord_t x, coord_t y, int16_t value, int16_t min, int16_t max, LcdFlags attr, event_t event)
{
  uint16_t delta = GV_GET_GV1_VALUE(max);
  bool invers = (attr & INVERS);

  // TRACE("editGVarFieldValue(val=%d min=%d max=%d)", value, min, max);

  if (invers && event == EVT_KEY_LONG(KEY_ENTER)) {
    s_editMode = !s_editMode;
    value = (GV_IS_GV_VALUE(value, min, max) ? GET_GVAR(value, min, max, mixerCurrentFlightMode) : delta);
    storageDirty(EE_MODEL);
  }
  if (GV_IS_GV_VALUE(value, min, max)) {
    if (attr & LEFT)
      attr -= LEFT; /* because of ZCHAR */
    else
      x -= 2*FW+FWNUM;

    int8_t idx = (int16_t) GV_INDEX_CALC_DELTA(value, delta);
    if (invers) {
      idx = checkIncDec(event, idx, -MAX_GVARS, MAX_GVARS-1, EE_MODEL|NO_DBLKEYS);   // disable double keys
    }
    if (idx < 0) {
      value = (int16_t) GV_CALC_VALUE_IDX_NEG(idx, delta);
      idx = -idx;
      lcdDrawChar(x-6, y, '-', attr);
    }
    else {
      value = (int16_t) GV_CALC_VALUE_IDX_POS(idx, delta);
      idx++;
    }
    drawStringWithIndex(x, y, STR_GV, idx, attr);
  }
  else {
    lcdDrawNumber(x, y, value, attr);
    if (invers) value = checkIncDec(event, value, min, max, EE_MODEL);
  }
  return value;
}
#else
int16_t editGVarFieldValue(coord_t x, coord_t y, int16_t value, int16_t min, int16_t max, LcdFlags attr, event_t event)
{
  lcdDrawNumber(x, y, value, attr);
  if (attr&INVERS) value = checkIncDec(event, value, min, max, EE_MODEL);
  return value;
}
#endif

#if defined(SDCARD)
char statusLineMsg[STATUS_LINE_LENGTH];
tmr10ms_t statusLineTime = 0;
uint8_t statusLineHeight = 0;

void showStatusLine()
{
  statusLineTime = get_tmr10ms();
}

#define STATUS_LINE_DELAY (3 * 100) /* 3s */
void drawStatusLine()
{
  if (statusLineTime) {
    if ((tmr10ms_t)(get_tmr10ms() - statusLineTime) <= (tmr10ms_t)STATUS_LINE_DELAY) {
      if (statusLineHeight < FH) statusLineHeight++;
    }
    else if (statusLineHeight) {
      statusLineHeight--;
    }
    else {
      statusLineTime = 0;
    }

    lcdDrawFilledRect(0, LCD_H-statusLineHeight, LCD_W, FH, SOLID, ERASE);
    lcdDrawText(5, LCD_H+1-statusLineHeight, statusLineMsg);
    lcdDrawFilledRect(0, LCD_H-statusLineHeight, LCD_W, FH, SOLID);
  }
}
#endif

void drawProgressBar(const char * label, int num, int den)
{
  lcdClear();
  if (label) {
    lcdDrawTextAlignedLeft(4*FH, label);
  }
  lcdDrawRect(4, 6*FH+4, LCD_W-8, 7);
  if (num > 0 && den > 0) {
    int width = ((LCD_W-12)*num)/den;
    lcdDrawSolidHorizontalLine(6, 6*FH+6, width, FORCE);
    lcdDrawSolidHorizontalLine(6, 6*FH+7, width, FORCE);
    lcdDrawSolidHorizontalLine(6, 6*FH+8, width, FORCE);
  }
  lcdRefresh();
}

void drawChannelValue(coord_t x, coord_t y, uint8_t ch, int16_t value, LcdFlags flags)
{
  int16_t valueToDisplay;
  if (g_eeGeneral.ppmunit == PPM_US) {
    valueToDisplay = PPM_CH_CENTER(ch) + value / 2;
  } else if (g_eeGeneral.ppmunit == PPM_PERCENT_PREC1) {
    flags |= PREC1;
    valueToDisplay = calcRESXto1000(value);
  } else {
    valueToDisplay = calcRESXto1000(value) / 10;
  }
  lcdDrawNumber(x, y, valueToDisplay, flags);
}

const unsigned char SLEEP_BITMAP[]  = {
#include "sleep.lbm"
};

#define SLEEP_BITMAP_WIDTH             60
#define SLEEP_BITMAP_HEIGHT            60

void drawSleepBitmap()
{
  lcdClear();
#if !defined(PCBI6X)
  lcdDraw1bitBitmap((LCD_W-SLEEP_BITMAP_WIDTH)/2, (LCD_H-SLEEP_BITMAP_HEIGHT)/2, SLEEP_BITMAP, 0);
#else
  lcdDrawText(LCD_W/2, LCD_H/2 - 4, "z z z", CENTERED);
#endif
  lcdRefresh();
}
